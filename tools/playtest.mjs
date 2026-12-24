// Play the game headlessly: run the real step() loop with pseudo-random inputs for the
// equivalent of several matches, and check that rounds and a whole duel actually finish.
import { launch } from './browser.mjs';

const BASE = process.env.BASE || 'http://127.0.0.1:3000';

const browser = await launch({
  args: ['--no-sandbox', '--disable-setuid-sandbox'],
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(`pageerror: ${e.message}`));
page.on('console', (m) => { if (m.type() === 'error') errors.push(`console: ${m.text()}`); });

await page.goto(`${BASE}/`, { waitUntil: 'load' });
await page.waitForFunction('!!window.__ironbloom', { timeout: 15000 });

// The real loop, real rules, noise for hands: every channel the body reads is
// flipped by the same pseudo-random stream, so the run is repeatable.
const report = await page.evaluate(() => {
  const IB = window.__ironbloom;
  IB.lowfx();
  IB.duel('susanoo', 'jupiter');
  let seed = 12345;
  const rnd = () => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed / 0x7fffffff; };
  const coin = () => rnd() < 0.5;
  const axis = () => ({
    x: [-1, 0, 1][Math.floor(rnd() * 3)],
    y: coin() ? -1 : 0,
    sx: coin() ? 1 : 0,
    yaw: [-1, 0, 1][Math.floor(rnd() * 3)],
    lh: coin(), rh: coin(), lf: coin(), rf: coin(),
    lk: coin(), rk: coin(), le: coin(), re: coin(),
    sheathe: coin(), off_draw: coin(), strafe: coin(), grab: coin(),
  });
  let frames = 0, rounds_seen = 0, done = false, wins = null, state = null;
  while (frames < 60 * 60 * 10 && !done) {
    IB.step(1 / 60, axis());
    frames += 1;
    state = IB.state();
    if (state.match) rounds_seen = Math.max(rounds_seen, state.match.rounds);
    if (state.match && state.match.state === 'done'
        && state.match.wins[0] + state.match.wins[1] >= 2) {
      done = true;
      wins = [...state.match.wins];
    }
  }
  return {
    frames,
    completed: done,
    rounds: rounds_seen,
    wins,
    timer: state.match ? state.match.timer : null,
    scene: state.scene,
  };
});

console.log(JSON.stringify(report, null, 2));
console.log('errors:', errors.length ? errors.join('\n') : 'none');
await browser.close();
if (!report.completed || errors.length) process.exitCode = 1;