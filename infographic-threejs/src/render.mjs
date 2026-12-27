// Renders a frame range in our own headless Chrome: node src/render.mjs <from> <to> <width> <height> <quality> <out folder>
// Optional environment: FRAMES="0,40,72" (a list instead of the range), STEP=6, KIND=test|keys|draft|final, BACKEND=vulkan|d3d11, OPTS='{"json":1}'
import puppeteer from 'puppeteer-core';
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..').replaceAll('\\', '/');
const DATA = path.resolve(ROOT, '../data').replaceAll('\\', '/'), BUSY = ROOT + '/BUSY.txt';
const CHROME = process.env.CHROME || 'C:/Program Files/Google/Chrome/Application/chrome.exe';
const [from = '0', to = '449', W = '480', H = '270', quality = 'test', outArg = 'out'] = process.argv.slice(2);
const width = +W, height = +H, out = path.isAbsolute(outArg) ? outArg : path.join(ROOT, outArg);
let frames = process.env.FRAMES ? process.env.FRAMES.split(',').map(Number) : [];
if (!frames.length) for (let f = +from; f <= +to; f += +(process.env.STEP || 1)) frames.push(f);
const kind = process.env.KIND || (quality === 'final' ? 'final' : 'test');
const backend = process.env.BACKEND || 'vulkan';
fs.mkdirSync(out, { recursive: true });
const name = f => path.join(out, 'f' + String(f).padStart(4, '0') + '.png');
const todo = frames.filter(f => !(fs.existsSync(name(f)) && fs.statSync(name(f)).size > 0));
const sleep = ms => new Promise(r => setTimeout(r, ms));
const stamp = d => new Date(d - new Date().getTimezoneOffset() * 60000).toISOString().slice(0, 19).replace('T', ' ');

// ---------------------------------------------------------------- small file server for the page (localhost only)
const MIME = { '.html': 'text/html', '.js': 'text/javascript', '.mjs': 'text/javascript', '.glsl': 'text/plain', '.csv': 'text/plain', '.json': 'application/json', '.ttf': 'font/ttf' };
const server = http.createServer((q, r) => {
  const u = decodeURIComponent(new URL(q.url, 'http://x').pathname);
  if (q.method === 'POST' && u.startsWith('/save/')) {
    const parts = []; q.on('data', c => parts.push(c)); q.on('end', () => {
      const f = path.join(out, path.basename(u)); fs.writeFileSync(f + '.part', Buffer.concat(parts)); fs.renameSync(f + '.part', f); r.end('ok');
    }); return;
  }
  const file = u.startsWith('/data/') ? DATA + u.slice(5) : u.startsWith('/nm/') ? ROOT + '/node_modules' + u.slice(3) : ROOT + '/src' + (u === '/' ? '/page.html' : u);
  if (file.includes('..') || !fs.existsSync(file) || fs.statSync(file).isDirectory()) { r.statusCode = 404; return r.end(); }
  r.setHeader('Content-Type', MIME[path.extname(file)] || 'application/octet-stream'); r.setHeader('Cache-Control', 'no-store');
  fs.createReadStream(file).pipe(r);
});
await new Promise(r => server.listen(0, '127.0.0.1', r));
const port = server.address().port;

// ---------------------------------------------------------------- browser
let browser = null, page = null, device = '?';
async function open() {
  browser = await puppeteer.launch({
    executablePath: CHROME, headless: true, userDataDir: ROOT + '/.chrome', protocolTimeout: 900000, dumpio: !!process.env.DUMP,
    args: ['--use-gl=angle', '--use-angle=' + backend, '--disable-gpu-compositing', '--enable-gpu', '--ignore-gpu-blocklist', '--force_high_performance_gpu', '--disable-gpu-watchdog', '--no-first-run', '--no-default-browser-check',
      '--disable-extensions', '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--js-flags=--max-old-space-size=900'],
  });
  page = await browser.newPage();
  page.on('console', m => { const t = m.text(); if (!t.startsWith('[quiet]')) console.log('  page:', t.slice(0, 3000)); });
  page.on('pageerror', e => console.log('  page error:', String(e.stack || e).slice(0, 2000)));
  await page.setViewport({ width: 640, height: 360 });
  await page.goto(`http://127.0.0.1:${port}/`, { waitUntil: 'load' });
  await page.waitForFunction('window.api', { timeout: 60000 });
  device = await page.evaluate((o) => window.api.init(o), { width, height, quality, opts: JSON.parse(process.env.OPTS || '{}'), frames: todo });
  if (/SwiftShader|Basic Render/.test(device)) throw new Error('no video card: ' + device);
}
async function close() { if (browser) { const b = browser; browser = null; page = null; await b.close().catch(() => { }); } }

// ---------------------------------------------------------------- the work
const t0 = Date.now(); let done = 0, busy = 0, spent = 0;
const log = () => {
  const csv = ROOT + '/runs.csv';
  if (!fs.existsSync(csv)) fs.writeFileSync(csv, 'start,kind,width,height,quality,first,last,frames,seconds,device,threads\n');
  fs.appendFileSync(csv, [stamp(t0), kind, width, height, quality, frames[0], frames.at(-1), done, ((Date.now() - t0 - busy) / 1000).toFixed(1), '"' + device.replaceAll('"', "'") + '"', 1].join(',') + '\n');
};
let stopping = false; process.on('SIGINT', () => { stopping = true; });
try {
  for (const f of todo) {
    if (stopping) break;
    if (fs.existsSync(BUSY)) {                                     // put a file BUSY.txt here to pause the render
      console.log('BUSY.txt is there: waiting'); await close(); const w = Date.now();
      while (fs.existsSync(BUSY)) await sleep(5000);
      busy += Date.now() - w;
    }
    for (let attempt = 0; ; attempt++) {
      try {
        if (!page) await open();
        const s = Date.now();
        const info = await page.evaluate(async (f, n) => {
          const r = await window.api.render(f); const res = await fetch('/save/' + n, { method: 'POST', body: r.blob }); if (!res.ok) throw new Error('save'); return r.info || '';
        }, f, path.basename(name(f)));
        const sec = (Date.now() - s) / 1000; spent += sec; done++;
        const fc = path.join(out, 'frames.csv'); if (!fs.existsSync(fc)) fs.writeFileSync(fc, 'frame,seconds\n'); fs.appendFileSync(fc, `${f},${sec.toFixed(2)}\n`);
        if (todo.length <= 24 || done % 25 === 0) console.log(`f${f} ${sec.toFixed(2)} s ${info}`);
        break;
      } catch (e) {
        console.log('frame', f, 'failed:', String(e.message || e).slice(0, 1500)); await close(); if (attempt >= 3) throw e; await sleep(2000 + 3000 * attempt);
      }
    }
  }
} finally {
  await close(); server.close(); log();
  console.log(`${done} frames, ${(spent / Math.max(1, done)).toFixed(2)} s per frame, ${((Date.now() - t0) / 1000).toFixed(1)} s in all, ${device}`);
}
process.exit(done === todo.length || stopping ? 0 : 1);
