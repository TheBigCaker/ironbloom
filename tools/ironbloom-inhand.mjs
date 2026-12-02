// The canon weapons actually in a hand: the Mizuchi bow, The Harvest naginata and
// The Bloom fan drawn through the same state a real draw leaves behind, plus the
// kusanagi/wakizashi pair that proves the off hand is really armed.
// node tools/ironbloom-inhand.mjs [outdir]
import fs from 'node:fs';
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const OUT = process.argv[2] || 'ironbloom';

const SHOTS = [
  { id: 'susanoo', foe: 'jupiter', weapon: 'mizuchi', hand: 1, file: '_hand-mizuchi.png' },
  { id: 'susanoo', foe: 'jupiter', weapon: 'kusanagi', hand: 1, file: '_hand-dual.png', wide: true },
  { id: 'persephone', foe: 'apollo', weapon: 'harvest', hand: 1, file: '_hand-harvest.png', swing: true },
  { id: 'persephone', foe: 'apollo', weapon: 'bloom', hand: 1, file: '_hand-bloom.png' },
];

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(), headless: 'shell',
  defaultViewport: { width: 1280, height: 720 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });
await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction('window.__ironbloom?.font_ok === true', { timeout: 20000 });

// Frame one weapon: the camera sits on the steel, not on the mannequin.
const frame = async (c, r, file, wide) => {
  // Far enough back that the titan reading the weapon is in frame: a still of the
  // blade alone says nothing about whether it is in the hand.
  const dist = ((wide ? Math.max(1.9, r * 1.15) : Math.max(2.2, r * 0.9)) /
    Math.tan((36 * Math.PI) / 360)) * 1.05;
  const dir = [0.6, 0.16, 0.78];
  const L = Math.hypot(...dir);
  await page.evaluate((a, b, d, tx, ty, tz) => window.__ironbloom.cam(a, b, d, tx, ty, tz),
    c[0] + (dir[0] / L) * dist, c[1] + (dir[1] / L) * dist, c[2] + (dir[2] / L) * dist,
    c[0], c[1], c[2]);
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(220);
  await page.screenshot({ path: `${OUT}/${file}` });
};

const out = [];
let current = null;
for (const shot of SHOTS) {
  if (current !== shot.id) {
    await page.evaluate((a, b) => { window.__ironbloom.duel(a, b); window.__ironbloom.pause(true); }, shot.id, shot.foe);
    await page.waitForFunction(() => {
      const s = window.__ironbloom.scene_debug();
      return s && s.armour.length === 2 && s.armour.every((a) => a.kit);
    }, { timeout: 25000 });
    current = shot.id;
  }
  const held = await page.evaluate((id, w) => window.__ironbloom.wield(id, w), shot.id, shot.weapon);
  const strike = shot.swing
    ? await page.evaluate((id, h) => window.__ironbloom.swing(id, h), shot.id, shot.hand)
    : null;
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(150);
  const b = await page.evaluate((id, h) => window.__ironbloom.weapon_view(id, h), shot.id, shot.hand);
  const row = {
    titan: shot.id, weapon: shot.weapon, hand: shot.hand,
    held, strike, view: b, file: shot.file,
  };
  if (!held || !b) { out.push(row); continue; }
  await frame(b.c, b.r, shot.file, shot.wide);
  const debug = await page.evaluate(() => window.__ironbloom.weapon_debug());
  row.drawn_m = debug.filter((d) => d.id === shot.id && d.hand === shot.hand).map((d) => d.drawn_m);
  out.push(row);
}

const report = { out, errors };
fs.writeFileSync(`${OUT}/_hand-weapons.json`, JSON.stringify(report, null, 1));
console.log(JSON.stringify(report, null, 1));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(errors.length || out.some((r) => !r.view) ? 1 : 0);
