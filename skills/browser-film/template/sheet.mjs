// node sheet.mjs <папка кадров> <каждый какой> [с кадра] [по кадр]     Пример: node sheet.mjs cubes1 15
// Собирает кадры с номерами на один лист: cubes1-sheet.jpg. Последний кадр на листе есть всегда. Рисует тот же браузер, больше ничего ставить не надо.
import puppeteer from 'puppeteer-core';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { browserPath, closeBrowser } from './browser.mjs';
const ROOT = path.dirname(fileURLToPath(import.meta.url)), [dir, step = 15, a = 0, b = 1e9] = process.argv.slice(2), src = path.resolve(ROOT, dir || '');
const all = dir && fs.existsSync(src) ? fs.readdirSync(src).filter(n => /^f\d+\.png$/.test(n)).map(n => +n.slice(1, -4)).filter(f => f >= +a && f <= +b).sort((p, q) => p - q) : [];
if (!all.length) { console.log('в этой папке нет кадров: node sheet.mjs <папка> <каждый какой>'); process.exit(1); }
const pick = all.filter((f, i) => f % +step === 0 || i === all.length - 1), file = f => 'f' + String(f).padStart(4, '0') + '.png';
const head = fs.readFileSync(path.join(src, file(pick[0]))), tall = head.readUInt32BE(20) > head.readUInt32BE(16), wide = tall ? 190 : 360, cols = Math.min(pick.length, tall ? 8 : 5);
const html = path.join(src, 'sheet.html'), out = path.join(path.dirname(src), path.basename(src) + '-sheet.jpg');
fs.writeFileSync(html, `<!doctype html><meta charset="utf-8"><style>body{margin:0;padding:8px;background:#f4f4f2;font:14px Segoe UI,Arial,sans-serif;color:#222;display:grid;grid-template-columns:repeat(${cols},${wide}px);gap:8px;width:max-content}img{display:block;width:${wide}px;margin-top:3px}</style>` +
  pick.map(f => `<div>F${String(f).padStart(3, '0')} &nbsp; ${(f / 30).toFixed(1)} с<img src="${file(f)}"></div>`).join(''));
const browser = await puppeteer.launch({ executablePath: browserPath(), headless: true, args: ['--no-first-run'] });
try {
  const page = await browser.newPage(); await page.setViewport({ width: cols * (wide + 8) + 8, height: 800 }); await page.goto(pathToFileURL(html).href, { waitUntil: 'load', timeout: 120000 });
  await page.screenshot({ path: out, type: 'jpeg', quality: 90, fullPage: true });
} finally { fs.rmSync(html); await closeBrowser(browser); }
console.log(`лист: ${out}, кадров на нём ${pick.length} из ${all.length}`); process.exit(0);
