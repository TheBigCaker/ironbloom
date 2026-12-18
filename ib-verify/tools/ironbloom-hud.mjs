// HUD stills for the hands pass: the draw wheel, the per-slot hand tags, the aura
// readout on an empty-handed Jupiter, and the deliberate one-hand grip.
// node tools/ironbloom-hud.mjs [outdir]
import fs from 'node:fs';
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const OUT = process.argv[2] || 'ironbloom';

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(), headless: 'shell',
  defaultViewport: { width: 1440, height: 900 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });
await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction('window.__ironbloom?.font_ok === true', { timeout: 20000 });

const settle = async () => {
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(220);
};
const duel = async (a, b) => {
  await page.evaluate((x, y) => {
    window.__ironbloom.duel(x, y);
    window.__ironbloom.idle_enemy(true);
    window.__ironbloom.pause(true);
  }, a, b);
  await page.waitForFunction(() => {
    const s = window.__ironbloom.scene_debug();
    return s && s.armour.length === 2 && s.armour.every((x) => x.kit);
  }, { timeout: 25000 });
};
const step = (axes) => page.evaluate((a) => window.__ironbloom.step(1 / 60, a), axes);
const shot = async (file) => {
  await settle();
  const hands = await page.evaluate(() => window.__ironbloom.hands('jupiter'));
  await page.screenshot({ path: `${OUT}/${file}` });
  return hands;
};

const out = [];

// 1. open hands: the aura readout, nothing in a hand, nothing out
await duel('jupiter', 'susanoo');
await step({});
out.push({ file: '_hud-spark.png', hands: await shot('_hud-spark.png') });

// 2. the draw wheel: front hand reaching, yaw pushed to the end of the belt
await step({ lh: true });
await step({ yaw: 1 });
out.push({ file: '_hud-wheel.png', hands: await shot('_hud-wheel.png') });

// 3. the back hand reaching for its own steel
await duel('jupiter', 'susanoo');
await step({ off_draw: true });
await step({ yaw: -1 });
out.push({ file: '_hud-wheel-back.png', hands: await shot('_hud-wheel-back.png') });

// 4. the prime set: board in the front hand, gladius in the back
await duel('jupiter', 'susanoo');
await page.evaluate(() => {
  window.__ironbloom.wield('jupiter', 'aegis');
  window.__ironbloom.wield_off('jupiter', 'gladius');
});
await step({});
out.push({ file: '_hud-tags-board.png', hands: await shot('_hud-tags-board.png') });

// 5. hammer in front, board strapped on the arm: two hands, board on arm
await duel('jupiter', 'susanoo');
await page.evaluate(() => {
  window.__ironbloom.wield_off('jupiter', 'aegis');
  window.__ironbloom.wield('jupiter', 'hammer');
});
for (let k = 0; k < 4; k++) await step({});
out.push({ file: '_hud-tags-two.png', hands: await shot('_hud-tags-two.png') });

// 6. the hammer deliberately held in one hand (`F` takes the back hand off)
await duel('jupiter', 'susanoo');
await page.evaluate(() => window.__ironbloom.wield('jupiter', 'hammer'));
await step({});
await step({ off_draw: true });
out.push({ file: '_hud-one-hand.png', hands: await shot('_hud-one-hand.png') });

const report = { out, errors };
fs.writeFileSync(`${OUT}/_hud-hands.json`, JSON.stringify(report, null, 1));
console.log(JSON.stringify(report, null, 1));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(errors.length ? 1 : 0);
