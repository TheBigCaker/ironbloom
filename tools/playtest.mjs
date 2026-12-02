// Play the game headlessly: run the real step() loop with pseudo-random inputs for the
// equivalent of several matches, and check that rounds and a whole duel actually finish.
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const BASE = process.env.BASE || 'http://127.0.0.1:8080';

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--disable-setuid-sandbox'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(`pageerror: ${e.message}`));
page.on('console', (m) => { if (m.type() === 'error') errors.push(`console: ${m.text()}`); });

await page.goto(`${BASE}/`, { waitUntil: 'load' });
await page.waitForFunction('window.__match !== undefined', { timeout: 8000 });

const report = await page.evaluate(() => {
  const m = window.__match;
  m.begin_round(1);
  m.p1.rounds = 0;
  m.p2.rounds = 0;
  m.match_winner = null;

  const keys = ['light', 'heavy', 'low', 'throw', 'special', 'super'];
  const blank = { left: false, right: false, up: false, down: false, dash_left: false, dash_right: false,
    light: false, heavy: false, low: false, throw: false, special: false, super: false };
  let rounds_ended = 0;
  let kos = 0;
  let last_phase = m.phase;
  let frames = 0;
  let seed = 12345;
  const rnd = () => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed / 0x7fffffff; };

  const input = () => {
    const p = { ...blank };
    const r = rnd();
    if (r < 0.16) p.left = true; else if (r < 0.32) p.right = true;
    else if (r < 0.38) p.up = true; else if (r < 0.44) p.down = true;
    if (rnd() < 0.3) p[keys[Math.floor(rnd() * keys.length)]] = true;
    return p;
  };

  for (let i = 0; i < 60 * 60 * 6; i += 1) {
    m.p1.meter = Math.min(100, m.p1.meter + 0.05);
    m.p2.meter = Math.min(100, m.p2.meter + 0.05);
    m.step({ p1: input(), p2: input() });
    frames += 1;
    if (m.phase !== last_phase) {
      if (m.phase === 'ko') kos += 1;
      if (m.phase === 'match_end') rounds_ended += 1;
      last_phase = m.phase;
    }
    if (m.match_winner) break;
  }

  return {
    frames,
    completed: Boolean(m.match_winner),
    winner: m.match_winner ? m.match_winner.palette.name : null,
    rounds: [m.p1.rounds, m.p2.rounds],
    kos,
    phase: m.phase,
    p1_hp: m.p1.hp,
    p2_hp: m.p2.hp,
  };
});

console.log(JSON.stringify(report, null, 2));
console.log('errors:', errors.length ? errors.join('\n') : 'none');
await browser.close();
if (!report.completed) process.exitCode = 1;
