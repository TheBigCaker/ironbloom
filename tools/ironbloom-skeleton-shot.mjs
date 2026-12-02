// The endoframe on its own: fight camera, then framed on the frame itself.
// node tools/ironbloom-skeleton-shot.mjs [outdir]
import fs from 'node:fs';
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const OUT = process.argv[2] || 'ironbloom';

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });

await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction('window.__ironbloom?.font_ok === true', { timeout: 20000 });
await page.evaluate(() => { window.__ironbloom.duel('jupiter', 'susanoo'); });
await page.waitForFunction(() => {
  const s = window.__ironbloom.scene_debug();
  return s && s.armour.length === 2 && s.armour.every((a) => a.kit);
}, { timeout: 25000 });

await page.evaluate(() => {
  const C = window.__ironbloom;
  C.skeleton(true);
  C.pause(true);
  for (let i = 0; i < 45; i++) C.step(1 / 60);
});
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await sleep(300);

const stats = await page.evaluate(() => ({
  skel: window.__ironbloom.skel_stats(),
  info: window.__ironbloom.render_info(),
  frame_ms: window.__ironbloom.render_time(15),
}));
await page.screenshot({ path: `${OUT}/scene-skeleton.png` });

const frame = async (box, target, r, file, dir = [0.72, 0.18, 0.88]) => {
  if (!box) return null;
  const [x, y, z] = target;
  const d = (r / Math.tan((36 * Math.PI) / 360)) * 1.05;
  const L = Math.hypot(...dir);
  await page.evaluate((a, b, c, tx, ty, tz) => window.__ironbloom.cam(a, b, c, tx, ty, tz),
    x + (dir[0] / L) * d, y + (dir[1] / L) * d, z + (dir[2] / L) * d, x, y, z);
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(200);
  await page.screenshot({ path: `${OUT}/${file}` });
  return null;
};

const b = await page.evaluate(() => window.__ironbloom.skel_view('jupiter'));
if (b) {
  const h = b.max[1] - b.min[1];
  await frame(b, b.c, h * 0.56, '_skeleton-close.png');
  await frame(b, [b.c[0], b.min[1] + h * 0.74, b.c[2]], h * 0.19, '_skeleton-torso.png', [0.22, 0.06, 0.97]);
  await frame(b, [b.c[0], b.min[1] + h * 0.72, b.c[2]], h * 0.19, '_skeleton-torso-side.png', [0.97, 0.05, 0.24]);
  await frame(b, [b.c[0], b.min[1] + h * 0.30, b.c[2]], h * 0.30, '_skeleton-legs.png', [0.30, -0.02, 0.95]);
  const feet = await page.evaluate(() => window.__ironbloom.rig_dump('jupiter'));
  const fy = feet.find((x) => x.n === 'foot');
  const px = fy ? fy.x : b.c[0], pz = fy ? fy.z : b.c[2];
  await frame(b, [px, b.min[1] + h * 0.40, pz], 1.05, '_skeleton-pelvis.png', [0.30, 0.14, 0.94]);
  await frame(b, [px, b.min[1] + h * 0.40, pz], 1.05, '_skeleton-pelvis-side.png', [0.96, 0.06, 0.26]);
  await frame(b, [b.c[0], b.min[1] + h * 0.70, b.c[2]], h * 0.26, '_skeleton-arm.png', [0.45, 0.08, 0.89]);
  await frame(b, [b.c[0], b.min[1] + h * 0.70, b.c[2]], h * 0.16, '_skeleton-chest.png', [0.20, 0.10, 0.97]);
  // frame the hand and the foot from where the bones actually are
  const bones = await page.evaluate(() => window.__ironbloom.rig_dump('jupiter'));
  const at = (n, k = 0) => bones.filter((x) => x.n === n)[k];
  const hand = at('hand', 0);
  const foot = at('foot', 0);
  const hd = at('head');
  if (hd) await frame(b, [hd.x, hd.y + 0.08, hd.z], 0.80, '_skeleton-head.png', [0.30, 0.12, 0.95]);
  if (hand) await frame(b, [hand.x, hand.y - 0.25, hand.z], 1.30, '_skeleton-hand.png', [0.60, 0.10, 0.79]);
  if (foot) await frame(b, [foot.x, foot.y + 0.05, foot.z], 1.50, '_skeleton-foot.png', [0.50, 0.22, 0.84]);
}
const whole = b;

// bone counts for every titan, including Persephone's own distribution
const counts = {};
counts.jvss = await page.evaluate(() => window.__ironbloom.skel_stats());
for (const [a, b2] of [['persephone', 'apollo']]) {
  await page.evaluate((x, y) => window.__ironbloom.duel(x, y), a, b2);
  await new Promise((r) => setTimeout(r, 1500));
  counts[`${a}v${b2}`] = await page.evaluate(() => window.__ironbloom.skel_stats());
}

// Persephone's frame on its own: the female pelvis, ribcage and shoulders
await page.evaluate(() => { const C = window.__ironbloom; C.pause(true); C.skeleton(true); C.cam_release(); for (let i = 0; i < 30; i++) C.step(1 / 60); });
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await sleep(250);
await page.screenshot({ path: `${OUT}/scene-skeleton-persephone.png` });
const pb = await page.evaluate(() => window.__ironbloom.skel_view('persephone'));
if (pb) {
  const ph = pb.max[1] - pb.min[1];
  await frame(pb, [pb.c[0], pb.min[1] + ph * 0.64, pb.c[2]], ph * 0.26, '_persephone-frame.png', [0.32, 0.08, 0.94]);
}

const bytes = fs.statSync('ironbloom/src/skeleton.js').size;
console.log(JSON.stringify({ stats, counts, whole, skel_src_bytes: bytes, errors }, null, 2));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(errors.length ? 1 : 0);
