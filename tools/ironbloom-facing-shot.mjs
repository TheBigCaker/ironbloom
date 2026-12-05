// A frame straight out of the game's own renderer (three.js WebGL in headless
// Chromium), not the wash harness: both titans, paused at the same 45 steps the
// dump uses, seen from the side so each one's facing and feet can be judged.
//
//   python3 -m http.server 3000 --bind 127.0.0.1   # in the ironbloom checkout
//   node tools/ironbloom-facing-shot.mjs ../artifacts/skeleton
//
// Chromium needs libnss3 and friends, which the sandbox does not carry; the
// vendored sysroot from fetch-libs.sh supplies them through LD_LIBRARY_PATH.
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const OUT = process.argv[2] || 'ironbloom';
const BASE = process.env.BASE || 'http://127.0.0.1:3000';

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--disable-setuid-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1600, height: 900 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push('pageerror: ' + e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push('console: ' + m.text()); });

await page.goto(BASE + '/', { waitUntil: 'load' });
await page.waitForFunction('window.__ironbloom?.font_ok === true', { timeout: 30000 });
// jupiter is fighter 0 and faces +x, susanoo is fighter 1 and faces -x
await page.evaluate(() => window.__ironbloom.duel('jupiter', 'susanoo'));
await page.waitForFunction(() => {
  const s = window.__ironbloom.state();
  return s && s.match && s.match.meshes === 2;
}, { timeout: 30000 });
await page.evaluate(() => {
  const C = window.__ironbloom;
  C.skeleton(true);        // the endoframe, no armour
  C.layer(1);
  C.pause(true);
  for (let i = 0; i < 45; i++) C.step(1 / 60);
});

// where the two rigs actually stand, so the camera frames them rather than guesses
const where = await page.evaluate(() => {
  const s = window.__ironbloom.pose_debug();
  return { a: s.a.x, b: s.b.x, cams: s.cams };
});
const mid = (where.a + where.b) / 2;

// 1: the game's own fight framing, untouched
await page.evaluate(() => { window.__ironbloom.cam_release(); });
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await sleep(400);
await page.screenshot({ path: OUT + '/game-fight-cam.png' });

// 2: a straight-on side view, camera on +z looking down -z: +x is to the right of
// the picture, so fighter 0 must read face-right and fighter 1 face-left
await page.evaluate((mid) => {
  const C = window.__ironbloom;
  C.cam(mid * 2.35, 2.6, 11.5, mid * 2.35, 1.9, 0);
}, mid);
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await sleep(300);
await page.screenshot({ path: OUT + '/game-side-both.png' });

// 3: the same side view from above, to read the two foot axes against the ground
await page.evaluate((mid) => {
  const C = window.__ironbloom;
  C.cam(mid * 2.35, 9.0, 3.2, mid * 2.35, 1.2, 0);
}, mid);
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await sleep(300);
await page.screenshot({ path: OUT + '/game-top-both.png' });

// 4: each rig alone, close, from the same side view
for (const [i, tag] of [[0, 'a'], [1, 'b']]) {
  await page.evaluate((i) => {
    const C = window.__ironbloom;
    const s = C.pose_debug();
    const x = (i ? s.b.x : s.a.x) * 2.35;
    // frame on the chest height of that fighter, straight down -z
    C.cam(x, 2.7, 7.4, x, 1.85, 0);
    const st = C.skel_view(i ? 'susanoo' : 'jupiter');
    window.__shot_bounds = st;
  }, i);
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(250);
  await page.screenshot({ path: OUT + `/game-${tag}-alone.png` });
}

// 5: each fighter's feet twice: once level with the floor from the side (+x is
// right of the picture), once from above so the two foot axes read against the ring
for (const [i, tag] of [[0, 'a'], [1, 'b']]) {
  const x = await page.evaluate((i) => {
    const C = window.__ironbloom;
    const s = C.pose_debug();
    return (i ? s.b.x : s.a.x) * 2.35;   // the rig meshes live at x * 2.35
  }, i);
  // level camera at shin height, far enough out that both feet and the floor line fit
  await page.evaluate((x) => window.__ironbloom.cam(x, 0.55, 4.2, x, 0.30, 0), x);
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(250);
  await page.screenshot({ path: OUT + `/game-${tag}-feet.png` });

  // looking down on the feet, so each foot's long axis reads against the ring
  await page.evaluate((x) => window.__ironbloom.cam(x, 2.6, 1.1, x, 0.05, 0), x);
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(250);
  await page.screenshot({ path: OUT + `/game-${tag}-feet-above.png` });
}

// 6: the same frame with the armour on: what a player actually sees, so the
// facing check is not resting on the debug view alone
await page.evaluate(() => {
  const C = window.__ironbloom;
  C.skeleton(false);
  C.cam_release();
});
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
await sleep(500);
await page.screenshot({ path: OUT + '/game-fight-armoured.png' });

const report = await page.evaluate(() => ({
  info: window.__ironbloom.render_info(),
  skel: window.__ironbloom.skel_stats(),
  pose: (() => { const s = window.__ironbloom.pose_debug(); return { a: s.a.x, b: s.b.x }; })(),
}));
console.log(JSON.stringify({ errors, where, report }, null, 1));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(errors.length ? 1 : 0);
