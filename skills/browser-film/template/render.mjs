// node render.mjs <с кадра> <по кадр> <ширина> <высота> <папка> [шаг] [d3d11 | vulkan]     Пример: node render.mjs 0 449 480 270 check 15
// Открывает Chrome без окна, рисует кадры по одному на видеокарте и пишет f0000.png, f0001.png … Шаг 15 берёт каждый 15-й кадр и последний.
// Отдельные кадры списком: node render.mjs 0,60,120 - 960 540 key1
// Готовые кадры пропускает, поэтому рендер можно остановить и продолжить той же командой. Изменил фильм и нужны все кадры: бери новую папку.
import puppeteer from 'puppeteer-core';
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { browserPath, closeBrowser } from './browser.mjs';
const ROOT = path.dirname(fileURLToPath(import.meta.url)), [a = 0, b = 449, W = 480, H = 270, dir = 'check', step = 1, backend = ''] = process.argv.slice(2), out = path.resolve(ROOT, dir);
const name = f => path.join(out, 'f' + String(f).padStart(4, '0') + '.png'), want = []; fs.mkdirSync(out, { recursive: true });
if (String(a).includes(',')) want.push(...a.split(',').map(Number)); else { for (let f = +a; f <= +b; f += +step) want.push(f); if (want.at(-1) !== +b) want.push(+b); }
const old = want.filter(f => fs.existsSync(name(f))), todo = want.filter(f => !old.includes(f));
// старые кадры в папке: другой размер останавливает, снятые до правки фильма называем вслух
const size = f => { const h = fs.readFileSync(name(f)).subarray(16, 24); return h.readUInt32BE(0) + '×' + h.readUInt32BE(4); }, odd = old.find(f => size(f) !== `${+W}×${+H}`);
if (odd !== undefined) { console.log(`в папке ${dir} уже лежат кадры ${size(odd)}, а ты просишь ${W}×${H}: возьми новую папку`); process.exit(1); }
const edited = d => Math.max(0, ...fs.readdirSync(d, { withFileTypes: true }).map(e => { const p = path.join(d, e.name); return e.isDirectory() ? (/^\.|^node_modules$/.test(e.name) || fs.existsSync(path.join(p, 'frames.csv')) ? 0 : edited(p)) : /\.(js|glsl|html)$|^camera\.csv$/.test(e.name) ? fs.statSync(p).mtimeMs : 0; }));
const when = edited(ROOT), stale = old.filter(f => fs.statSync(name(f)).mtimeMs < when);
if (stale.length) console.log(`внимание: в папке ${dir} остаются старые кадры, снятые до последней правки фильма: ${stale.length}, первый ${stale[0]}. Нужен весь фильм в новом виде: возьми новую папку`);
if (!todo.length) { console.log(`новых кадров нет: все ${want.length} уже лежат в папке ${dir}`); process.exit(0); }
// страница и файлы видны только этому компьютеру
const MIME = { '.html': 'text/html', '.js': 'text/javascript', '.mjs': 'text/javascript', '.json': 'application/json', '.csv': 'text/plain', '.glsl': 'text/plain', '.png': 'image/png', '.jpg': 'image/jpeg' };
const server = http.createServer((q, r) => {
  const u = decodeURIComponent(new URL(q.url, 'http://x').pathname);
  if (q.method === 'POST' && /^\/save\/\d+$/.test(u)) { const p = []; q.on('data', c => p.push(c)); q.on('end', () => { const n = name(u.slice(6)); fs.writeFileSync(n + '.part', Buffer.concat(p)); fs.renameSync(n + '.part', n); r.end('ok'); }); return; }
  const file = path.join(ROOT, u === '/' ? 'page.html' : u);
  if (!file.startsWith(ROOT) || !fs.existsSync(file) || fs.statSync(file).isDirectory()) { r.statusCode = 404; return r.end(); }
  r.setHeader('Content-Type', MIME[path.extname(file)] || 'application/octet-stream'); r.setHeader('Cache-Control', 'no-store'); fs.createReadStream(file).pipe(r);
});
await new Promise(ok => server.listen(0, '127.0.0.1', ok));
const t0 = Date.now(), browser = await puppeteer.launch({
  executablePath: browserPath(), headless: true, userDataDir: path.join(ROOT, '.chrome'), protocolTimeout: 900000,
  args: [...(backend ? ['--use-angle=' + backend] : []), ...(backend === 'vulkan' ? ['--disable-gpu-compositing'] : []),          // без второго ключа Vulkan теряет картинку
    '--enable-gpu', '--ignore-gpu-blocklist', '--force_high_performance_gpu', '--disable-gpu-watchdog', '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--no-first-run'],
});
let done = 0, card = '?';
try {
  const page = await browser.newPage(); page.on('console', m => { if (!/GL Driver Message/.test(m.text())) console.log('  страница:', m.text().slice(0, 1500)); }); page.on('pageerror', e => console.log('  ошибка на странице:', String(e.stack || e).slice(0, 1500)));
  await page.goto(`http://127.0.0.1:${server.address().port}/`); await page.waitForFunction('window.api', { timeout: 60000 });
  card = await page.evaluate(o => window.api.init(o), { width: +W, height: +H }); console.log('рисует:', card);
  if (/SwiftShader|llvmpipe|Basic Render/i.test(card)) throw new Error('рисует процессор, а не видеокарта: добавь в конец команды d3d11 или vulkan и обнови драйвер видеокарты');
  const csv = path.join(out, 'frames.csv'); if (!fs.existsSync(csv)) fs.writeFileSync(csv, 'frame,seconds\n');
  for (const f of todo) {
    const s = Date.now(); await page.evaluate(async f => { const r = await fetch('/save/' + f, { method: 'POST', body: await window.api.render(f) }); if (!r.ok) throw new Error('кадр не записан'); }, f);
    fs.appendFileSync(csv, `${f},${((Date.now() - s) / 1000).toFixed(2)}\n`); if (++done % 30 === 0) console.log(`${done} из ${todo.length}`);
  }
} finally {
  await closeBrowser(browser); server.close(); const runs = path.join(ROOT, 'runs.csv'), t = new Date(t0); if (!fs.existsSync(runs)) fs.writeFileSync(runs, 'start,width,height,first,last,frames,seconds,card\n');
  fs.appendFileSync(runs, [new Date(t0 - t.getTimezoneOffset() * 60000).toISOString().slice(0, 19).replace('T', ' '), W, H, todo[0], todo.at(-1), done, ((Date.now() - t0) / 1000).toFixed(1), '"' + card.replaceAll('"', "'") + '"'].join(',') + '\n');
}
console.log(`готово кадров: ${done}, всего ${((Date.now() - t0) / 1000).toFixed(1)} с, папка ${dir}`); process.exit(0);
