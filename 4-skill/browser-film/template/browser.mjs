// Где лежит браузер: обычный Chrome, а если его нет, Edge, он есть в каждой Windows. Свой путь можно задать переменной CHROME.
import fs from 'node:fs';
const E = process.env, DISKS = [E.PROGRAMFILES, E['PROGRAMFILES(X86)'], E.LOCALAPPDATA].filter(Boolean);
const PLACES = {
  win32: ['Google/Chrome/Application/chrome.exe', 'Microsoft/Edge/Application/msedge.exe'].flatMap(p => DISKS.map(d => d + '/' + p)),
  darwin: ['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome', '/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge'],
  linux: ['/usr/bin/google-chrome', '/usr/bin/google-chrome-stable', '/usr/bin/chromium', '/usr/bin/chromium-browser'],
};
export function browserPath() {
  const p = E.CHROME || (PLACES[process.platform] || []).find(p => fs.existsSync(p));
  if (!p) { console.log('не нашёл ни Chrome, ни Edge: поставь Chrome или задай путь к нему в переменной CHROME'); process.exit(1); }
  return p;
}
// Браузер иногда закрывается целую минуту: ждём шесть секунд, потом закрываем его сами
export async function closeBrowser(browser) {
  const child = browser.process(), closed = await Promise.race([browser.close().then(() => true, () => true), new Promise(ok => setTimeout(ok, 6000))]);
  if (!closed) child?.kill();
}
