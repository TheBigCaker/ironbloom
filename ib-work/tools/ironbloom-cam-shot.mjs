// Capture a real cam from a live match: let both brains fight, freeze the world on
// the frame a bind resolves, and report where the two blades are on screen.
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const BASE = process.env.BASE || 'http://127.0.0.1:3000';
const OUT = process.argv[2] || 'ironbloom/scene-cam.png';
const A = Number(process.env.A ?? 0);
const B = Number(process.env.B ?? 1);

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--disable-setuid-sandbox', '--font-render-hinting=none'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720, deviceScaleFactor: 1 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });

await page.goto(`${BASE}/`, { waitUntil: 'load' });
await page.waitForFunction('!!window.__ironbloom', { timeout: 15000 });

await page.evaluate((a, b) => {
  const C = window.__ironbloom;
  C.select(a);
  C.fight();
  C.autoplay(1);
  C.lowfx();
  C.fast(0);              // the loop keeps drawing, the sim stops
  C.step(1 / 120);
}, A, B);
await page.waitForFunction('window.__ironbloom.state().match !== null', { timeout: 15000 });

const found = await page.evaluate(() => {
  const C = window.__ironbloom;
  let steps = 0;
  // a single match can go the distance without a bind, so keep fighting until one
  for (let round_up = 0; round_up < 10; round_up++) {
    for (let i = 0; i < 6000; i++) {
      C.step(1 / 120);
      steps++;
      const st = C.state().match;
      if (st.cams > 0) {
        return { step: steps, cams: st.cams, hp: st.hp, round: st.rounds, blades: C.blade_screen(), debug: C.pose_debug() };
      }
      if (st.state === 'done') break;
    }
    C.fight();
    C.autoplay(1);
  }
  return null;
});

if (!found) {
      console.log(JSON.stringify({ ok: false, why: 'no cam in ten matches', errors }));
  await browser.close();
  process.exit(1);
}

await new Promise((r) => setTimeout(r, 400));   // let the frozen pose render
await page.screenshot({ path: OUT, type: 'png' });

// measure the drawn blades after the frozen pose has been rendered once
const fresh = await page.evaluate(() => window.__ironbloom.blade_screen());
const gap = (() => {
  const [p, q] = fresh;
  if (!p || !q || !p.segs.length || !q.segs.length) return null;
  const onSeg = (pt, a, b) => {
    const abx = b[0] - a[0], aby = b[1] - a[1];
    const l2 = abx * abx + aby * aby || 1;
    let t = ((pt[0] - a[0]) * abx + (pt[1] - a[1]) * aby) / l2;
    t = Math.max(0, Math.min(1, t));
    return Math.hypot(pt[0] - (a[0] + abx * t), pt[1] - (a[1] + aby * t));
  };
  let best = Infinity;
  for (const s of p.segs) {
    for (const r of q.segs) {
      for (let k = 0; k <= 24; k++) {
        const t = k / 24;
        best = Math.min(best, onSeg([s.a[0] + (s.b[0] - s.a[0]) * t, s.a[1] + (s.b[1] - s.a[1]) * t], r.a, r.b));
      }
    }
  }
  return +best.toFixed(1);
})();

console.log(JSON.stringify({
  ok: true, path: OUT, cam_step: found.step, cams: found.cams, hp: found.hp.map((v) => +v.toFixed(1)),
  blades: fresh, blade_gap_px: gap, debug: found.debug, errors,
}, null, 2));
await browser.close();
// the blades the rules bound have to be the blades on the screen
if (gap === null) { console.log('FAIL no drawn blade to measure'); process.exit(1); }
if (gap > 60) { console.log(`FAIL the blades are ${gap}px apart at the cam`); process.exit(1); }
