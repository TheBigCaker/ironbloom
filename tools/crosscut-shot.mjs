// Quick visual capture: select, draw, and a fight a moment into the first exchange.
// node tools/crosscut-shot.mjs [outdir]
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const OUT = process.argv[2] || 'crosscut';

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720 },
});
const page = await browser.newPage();
page.on('pageerror', (e) => console.log('PAGEERROR', e.message));

await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction('window.__crosscut?.font_ok === true', { timeout: 15000 });
await sleep(400);
await page.screenshot({ path: `${OUT}/scene-select.png` });

await page.evaluate(() => window.__crosscut.select(0));
await sleep(400);
await page.screenshot({ path: `${OUT}/scene-bracket.png` });

await page.evaluate(() => { window.__crosscut.fight(); window.__crosscut.fast(1); });
await page.waitForFunction(() => {
  const s = window.__crosscut.scene_debug();
  return s && s.armour.length === 2 && s.armour.every((a) => a.kit);
}, { timeout: 25000 }).catch(() => console.log('KIT_TIMEOUT'));
await sleep(2600);
await page.screenshot({ path: `${OUT}/scene-fight.png` });
console.log(JSON.stringify(await page.evaluate(() => window.__crosscut.state())));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(0);
