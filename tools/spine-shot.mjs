// Capture the spine's articulation: run a bare duel, freeze the frame a body is
// mid-roll (the curl is live), and shoot it.
import { launch } from './browser.mjs';

const BASE = process.env.BASE || 'http://127.0.0.1:3000';
const OUT = process.argv[2] || 'ironbloom/scene-roll.png';

const browser = await launch({
  args: ['--no-sandbox', '--disable-setuid-sandbox', '--font-render-hinting=none'],
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720, deviceScaleFactor: 1 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });

await page.goto(`${BASE}/`, { waitUntil: 'load' });
await page.waitForFunction('!!window.__ironbloom', { timeout: 15000 });

await page.evaluate(() => {
  const C = window.__ironbloom;
  C.select(1);            // jupiter
  C.fight();
  C.autoplay(1);
  C.lowfx();
  C.fast(0);
  C.step(1 / 120);
});
await page.waitForFunction('window.__ironbloom.state().match !== null', { timeout: 15000 });

const info = await page.evaluate(() => {
  const C = window.__ironbloom;
  let steps = 0;
  for (let i = 0; i < 60000; i++) {
    C.step(1 / 120); steps++;
    const st = C.state().match;
    if (st && st.spine && (st.spine.a || st.spine.b)) {
      const tot = (x) => x ? Math.abs(x.c) + Math.abs(x.t) + Math.abs(x.l) : 0;
      if (Math.max(tot(st.spine.a), tot(st.spine.b)) > 0.30) return { steps, spine: st.spine };
    }
  }
  return { steps, found: false };
});
console.log(JSON.stringify(info));

await page.screenshot({ path: OUT, type: 'png' });
console.log('shot', OUT, 'errors:', JSON.stringify(errors));
await browser.close();
