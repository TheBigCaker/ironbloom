// Capture a match with Persephone's wall and Apollo's hover both on screen.
// node tools/ironbloom-wall-shot.mjs [pick]
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const PICK = Number(process.argv[2] ?? 2);
const A = process.argv[4] || 'persephone';
const B = process.argv[5] || 'apollo';
const OUT = process.argv[3] || 'ironbloom';

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720 },
});
const page = await browser.newPage();
page.on('pageerror', (e) => console.log('PAGEERROR', e.message));
page.on('console', (m) => { if (m.type() === 'warning' || m.type() === 'error') console.log('CONSOLE', m.text()); });

await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction('window.__ironbloom?.font_ok === true', { timeout: 15000 });
await page.evaluate((p) => window.__ironbloom.select(p), PICK);
await page.evaluate((a, b) => { window.__ironbloom.duel(a, b); }, A, B);
await sleep(600);
// the shot is only honest if both kits are on: wait for the forge to land
await page.waitForFunction(() => {
  const s = window.__ironbloom.scene_debug();
  return s && s.armour.length === 2 && s.armour.every((a) => a.kit);
}, { timeout: 25000 }).catch(() => console.log('KIT_TIMEOUT'));
// headless software GL runs ~2 fps, so advance the sim deterministically
await page.evaluate(() => {
  window.__ironbloom.pause(true);
  window.__ironbloom.trigger('persephone');
  for (let i = 0; i < 40; i++) window.__ironbloom.step(1 / 60);
  window.__ironbloom.trigger('apollo');
  for (let i = 0; i < 50; i++) window.__ironbloom.step(1 / 60);
});
console.log('after-steps', JSON.stringify(await page.evaluate(() => window.__ironbloom.scene_debug())));
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await page.screenshot({ path: `${OUT}/scene-kits.png` });
console.log(JSON.stringify(await page.evaluate(() => ({
  state: window.__ironbloom.state(),
  scene: window.__ironbloom.scene_debug(),
}))));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(0);
