// Close-up of a single armour piece, framed from the live rig.
// node tools/ironbloom-piece-shot.mjs [titan] [piece] [out.png]
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const TITAN = process.argv[2] || 'jupiter';
const PIECE = process.argv[3] || 'shoulder';
const OUT = process.argv[4] || `ironbloom/_piece-${TITAN}-${PIECE}.png`;
const PARTNER = TITAN === 'susanoo' ? 'jupiter' : 'susanoo';

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720, deviceScaleFactor: 2 },
});
const page = await browser.newPage();
page.on('pageerror', (e) => console.log('PAGEERROR', e.message));

await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction('window.__ironbloom?.font_ok === true', { timeout: 20000 });
await page.evaluate((a, b) => { window.__ironbloom.duel(a, b); window.__ironbloom.pause(true); }, TITAN, PARTNER);
await page.waitForFunction((id) => {
  const s = window.__ironbloom.scene_debug();
  return s && s.armour.some((a) => a.id === id && a.kit);
}, { timeout: 25000 }, TITAN);
await page.evaluate(() => { for (let i = 0; i < 20; i++) window.__ironbloom.step(1 / 60); });
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));

if (process.env.SOLO !== '0') await page.evaluate((id, name) => window.__ironbloom.solo(id, name), TITAN, PIECE);
const SIDE = process.env.SIDE === undefined ? undefined : Number(process.env.SIDE);
const box = await page.evaluate((id, name, side) => window.__ironbloom.piece_view(id, name, side), TITAN, PIECE, SIDE);
if (!box) { console.log('NO_PIECE', TITAN, PIECE); process.exit(1); }
const [x, y, z] = box.c;
const r = Math.max(0.15, box.r);
const d = (r / Math.tan((36 * Math.PI) / 360)) * Number(process.env.PAD || 1.45);
const dir = (process.env.DIR || '-0.45,0.26,1').split(',').map(Number);
const L = Math.hypot(...dir);
await page.evaluate((a, b, c, tx, ty, tz) => window.__ironbloom.cam(a, b, c, tx, ty, tz),
  x + (dir[0] / L) * d, y + (dir[1] / L) * d, z + (dir[2] / L) * d, x, y, z);
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await sleep(200);
await page.screenshot({ path: OUT });
console.log(JSON.stringify({ piece: `${TITAN}/${PIECE}`, centre: box.c, size: box.size, r: box.r, out: OUT }));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(0);
