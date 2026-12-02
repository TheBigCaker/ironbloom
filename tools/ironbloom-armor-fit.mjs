// Does the forged kit still sit on the new proportions? Apollo is the tall/skinny
// extreme, Jupiter the short/stout one: if the armour survives both, it survives
// Susanoo. Also reports the hip fit and renders layer two (muscle over bone).
// node tools/ironbloom-armor-fit.mjs [outdir] [a] [b]
import fs from 'node:fs';
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const OUT = process.argv[2] || 'ironbloom';
const PAIR = [process.argv[3] || 'apollo', process.argv[4] || 'jupiter'];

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

await page.evaluate((a, b) => { window.__ironbloom.duel(a, b); }, PAIR[0], PAIR[1]);
await page.waitForFunction(() => {
  const s = window.__ironbloom.scene_debug();
  return s && s.armour.length === 2 && s.armour.every((a) => a.kit);
}, { timeout: 25000 });

await page.evaluate(() => {
  const C = window.__ironbloom;
  C.skeleton(false);
  C.pause(true);
  for (let i = 0; i < 45; i++) C.step(1 / 60);
});
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await sleep(350);
await page.screenshot({ path: `${OUT}/scene-armor-${PAIR[0]}-${PAIR[1]}.png` });

const frame = async (target, r, file, dir = [0.70, 0.16, 0.90]) => {
  const [x, y, z] = target;
  const d = (r / Math.tan((36 * Math.PI) / 360)) * 1.05;
  const L = Math.hypot(...dir);
  await page.evaluate((a, b, c, tx, ty, tz) => window.__ironbloom.cam(a, b, c, tx, ty, tz),
    x + (dir[0] / L) * d, y + (dir[1] / L) * d, z + (dir[2] / L) * d, x, y, z);
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(200);
  await page.screenshot({ path: `${OUT}/${file}` });
};

const out = {};
// how the pelvis is built, and how wide the hips piece ended up against it
const fits = {};
for (const id of PAIR) {
  const f = await page.evaluate((x) => window.__ironbloom.kit_fit(x), id);
  if (!f) { fits[id] = null; continue; }
  const hips = f.pieces.find((p) => p.n === 'hips');
  const chairs = f.pieces.filter((p) => p.n === 'thigh');
  fits[id] = {
    frame: f.frame, hip: f.hip,
    hips_piece: hips ? { w: hips.w, h: hips.h, d: hips.d, c: hips.c } : null,
    thigh_pieces: chairs.map((p) => ({ c: p.c, w: p.w })),
  };
}
for (const id of PAIR) {
  const b = await page.evaluate((x) => window.__ironbloom.skel_view(x), id);
  if (!b) { out[id] = null; continue; }
  const h = b.max[1] - b.min[1];
  out[id] = { top: +b.max[1].toFixed(2), floor: +b.min[1].toFixed(2), height: +h.toFixed(2) };
  await frame(b.c, h * 0.58, `_armor-${id}.png`);
  // hips and thighs: where the pelvis rework and the changed hip height meet the kit
  await frame([b.c[0], b.min[1] + h * 0.42, b.c[2]], h * 0.26, `_armor-${id}-hips.png`, [0.55, 0.10, 0.83]);
  await frame([b.c[0], b.min[1] + h * 0.46, b.c[2]], h * 0.36, `_armor-${id}-waist.png`, [0.42, 0.10, 0.90]);
  // shoulders and chest: the girdle moved with the stature
  await frame([b.c[0], b.min[1] + h * 0.72, b.c[2]], h * 0.22, `_armor-${id}-chest.png`, [0.24, 0.08, 0.97]);
}

// layer two: the same two chassis with the muscle over the bone
const stats = await page.evaluate(() => ({
  skel: window.__ironbloom.skel_stats(),
  muscle: window.__ironbloom.muscle_stats(),
}));
await page.evaluate(() => { window.__ironbloom.skeleton(true); window.__ironbloom.layer(2); });
for (const id of PAIR) {
  const b = await page.evaluate((x) => window.__ironbloom.skel_view(x), id);
  if (!b) continue;
  const h = b.max[1] - b.min[1];
  await frame([b.c[0], b.min[1] + h * 0.64, b.c[2]], h * 0.52, `_muscles-${id}.png`);
}

const report = { out, fits, stats, errors };
fs.writeFileSync(`${OUT}/_armor-fit.json`, JSON.stringify(report, null, 1));
console.log(JSON.stringify({ out, fits, errors }, null, 1));
await browser.close();
