// Browser test: the page must load clean, the bundled font must actually render,
// the draw must cost its time and lock the hands, the 3D chassis must be in the
// scene, and a full AI match must resolve and hand control back to the draw.
// State-driven waits; headless runs at ~10 fps so wall-clock sleeps are not a clock.
import { launch } from './browser.mjs';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const BASE = process.env.BASE || 'http://127.0.0.1:3000';
const SHOTS = process.argv[2] || '../ironbloom';

const browser = await launch({
  args: ['--no-sandbox', '--disable-setuid-sandbox', '--font-render-hinting=none'],
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720, deviceScaleFactor: 1 },
});

const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(`pageerror: ${e.message}`));
page.on('console', (m) => { if (m.type() === 'error') errors.push(`console: ${m.text()}`); });
page.on('requestfailed', (r) => errors.push(`request failed: ${r.url()} ${r.failure()?.errorText}`));

await page.goto(`${BASE}/`, { waitUntil: 'load' });
await page.waitForFunction('!!window.__ironbloom', { timeout: 15000 }).catch(() => errors.push('no __ironbloom hook'));

const state = () => page.evaluate(() => window.__ironbloom.state());
const press = (code) => page.evaluate((c) => window.__ironbloom.press(c), code);
const call = (fn, ...args) => page.evaluate((f, a) => window.__ironbloom[f](...a), fn, args);
const waitFor = (expr, timeout = 10000) => page.waitForFunction(expr, { timeout, polling: 24 });
const out = {};
const fail = (m) => { out.failures = (out.failures || []).concat(m); };

// ---- 1. the title, with the bundled font actually loaded
await waitFor('window.__ironbloom.font_ok === true', 8000).catch(() => {});
const s0 = await state();
out.boot = { scene: s0.scene, font_ok: s0.font_ok, draws: s0.draws };
out.font = await page.evaluate(() => ({
  ...window.__ironbloom.font_check(),
  files: [...document.fonts].filter((f) => f.family.includes('Plex')).map((f) => `${f.weight}:${f.status}`),
  system: (() => { const g = document.createElement('canvas').getContext('2d'); g.font = '700 40px monospace'; return g.measureText('SUSANOO').width; })(),
}));
if (s0.scene !== 'select') fail(`booted into ${s0.scene}, not select`);
if (!s0.font_ok) fail('the bundled font never finished loading');
if (!out.font.check) fail('document.fonts.check fails for the HUD face');
if (!(out.font.width > 100)) fail(`the HUD face measured ${out.font.width}px for SUSANOO: the bundle did not take`);
if (out.font.files.length < 3) fail(`only ${out.font.files.length} Plex faces registered`);
if (out.font.files.some((f) => !f.endsWith('loaded'))) fail(`a bundled face failed to load: ${out.font.files.join(', ')}`);
await page.screenshot({ path: `${SHOTS}/scene-select.png`, type: 'png' });

// ---- 2. a real keypress takes a chassis: 1-4 moves the cursor, ENTER commits
await press('Digit3');
await sleep(500);
const sel = await state();
out.keySelect = { scene: sel.scene, pick: sel.pick };
if (sel.scene !== 'select') fail(`pressing 3 left the menu without committing (${sel.scene})`);
if (sel.pick !== 2) fail(`pressing 3 picked chassis ${sel.pick}`);

await press('Enter');
await waitFor('window.__ironbloom.state.scene === "bracket"', 8000).catch(() => {});
const br0 = await state();
out.bracket = { scene: br0.scene, alive: br0.tour?.alive.length, opponent: br0.tour?.opponent };
if (br0.scene !== 'bracket') fail(`ENTER did not open the draw (${br0.scene})`);
if (br0.tour?.alive.length !== 4) fail(`draw has ${br0.tour?.alive.length} chassis, not 4`);
if (br0.tour?.opponent === null || br0.tour?.opponent === 2) fail('drew themselves in the first round');
// ---- 2b. the mouse path: hovering picks, clicking launches
await call('menu');
await waitFor('window.__ironbloom.state.scene === "select"', 6000).catch(() => {});
await sleep(300);
const rect = await page.evaluate(() => window.__ironbloom.hits().cards[1]);
out.clickTarget = rect ? { x: Math.round(rect.x), y: Math.round(rect.y), w: Math.round(rect.w), h: Math.round(rect.h) } : null;
if (!rect) fail('the selection cards are not hit-testable');
else {
  await page.mouse.move(rect.x + rect.w / 2, rect.y + rect.h / 2);
  await sleep(300);
  const hovered = await state();
  if (hovered.pick !== 1) fail(`hovering the second card left the pick at ${hovered.pick}`);
  await page.mouse.click(rect.x + rect.w / 2, rect.y + rect.h / 2);
  await waitFor('window.__ironbloom.state.scene === "bracket"', 6000).catch(() => {});
  const clicked = await state();
  out.clickSelect = { scene: clicked.scene, pick: clicked.pick };
  if (clicked.scene !== 'bracket') fail('clicking a chassis did not open the draw');
  if (clicked.pick !== 1) fail(`clicking the second card chose chassis ${clicked.pick}`);
}
await page.screenshot({ path: `${SHOTS}/scene-bracket.png`, type: 'png' });

// ---- 3. into the ring: two 3D chassis, and the renderer is actually drawing
await press('Enter');
await waitFor('window.__ironbloom.state.match !== null', 8000).catch(() => {});
await call('idle_enemy', true);
await call('lowfx');
await sleep(500);
const f0 = await state();
out.ring = { scene: f0.scene, meshes: f0.match.meshes, draws: f0.draws };
if (f0.scene !== 'fight') fail(`Enter did not start the fight (${f0.scene})`);
if (f0.match.meshes !== 2) fail(`${f0.match.meshes} mechs in the scene, expected 2`);
if (f0.match.bare !== true) fail('the working frame is not the bare grapple');
if (!(f0.draws > 10)) fail(`the WebGL renderer issued ${f0.draws} draw calls`);
await page.screenshot({ path: `${SHOTS}/scene-fight.png`, type: 'png' });

// ---- 4. the draw costs its full time and locks the hands
// the working frame is the bare grapple now; the draw is steel, so this asks
// the steel back for the weapon probes and returns the working frame after
await call('duel', 'susanoo', 'jupiter', false);
await call('idle_enemy', true);
await call('lowfx');
await sleep(500);
const m0 = await state();
out.belt = { slots: m0.match.player.slots, hand: m0.match.player.hand_slot, joules: m0.match.player.joules };
if (m0.match.player.slots.length < 3) fail('susanoo carries fewer than three blades');

const drawProbe = await page.evaluate(async () => {
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  const start = performance.now();
  const pre = window.__ironbloom.state();
  // a keypress during hitstun is correctly ignored, so keep pressing until the
  // body is free rather than betting the whole probe on one press. The draw is a
  // hand reach (the cycle key went out with the anchor redesign), so this presses
  // the right hand onto its point.
  window.__ironbloom.press('KeyE');
  let seen = null, cutWhileDrawing = false, done = null, lastPress = performance.now();
  while (performance.now() - start < 14000) {
    const st = window.__ironbloom.state().match;
    if (!seen && st.state === 'fight' && performance.now() - lastPress > 500) {
      window.__ironbloom.press('KeyE');
      lastPress = performance.now();
    }
    if (!seen && st.player.drawing) {
      seen = st.player.drawing;
      window.__ironbloom.press('KeyE');
    }
    if (seen && st.player.drawing && st.player.phases.some((p) => p !== 'idle')) cutWhileDrawing = true;
    // the key draws with the hand it presses (KeyE is the right hand), so the
    // done hand is the hand that drew, not always the main hand
    const hd = seen && st.player.hold && st.player.hold[seen.hand];
    if (hd && !st.player.drawing && hd.state === 'held' && hd.slot >= 0) { done = performance.now() - start; break; }
    await wait(16);
  }
  return {
    expected: seen ? seen.total : null, real: done ? +(done / 1000).toFixed(2) : null, cutWhileDrawing,
    pre: { scene: pre.scene, battle: pre.match && pre.match.state, hand: pre.match && pre.match.player.hand_slot, hp: pre.match && pre.match.hp },
  };
});
out.draw = drawProbe;
if (!drawProbe.expected) fail('the draw never began');
if (drawProbe.cutWhileDrawing) fail('a cut fired during a draw');
if (drawProbe.real === null) fail('the draw never completed');
else if (drawProbe.real < drawProbe.expected * 0.85) fail(`draw finished in ${drawProbe.real}s against a ${drawProbe.expected}s cost`);

// ---- 5. the UI overlay puts ink on the canvas and keeps its margin
out.ink = await page.evaluate(() => {
  const c = document.getElementById('ui');
  const g = c.getContext('2d');
  const d = g.getImageData(0, 0, c.width, c.height).data;
  let lit = 0;
  for (let i = 3; i < d.length; i += 4 * 3) if (d[i] > 12) lit++;
  return lit;
});
if (!(out.ink > 800)) fail(`the UI overlay only lit ${out.ink} sampled pixels`);

// rightmost ink column in the HUD, in CSS pixels
out.edge = await page.evaluate(() => {
  const c = document.getElementById('ui');
  const g = c.getContext('2d');
  const dpr = c.width / innerWidth;
  const d = g.getImageData(0, 0, c.width, c.height).data;
  let rightmost = 0;
  for (let y = 0; y < c.height; y += 1) {
    for (let x = c.width - 1; x > rightmost; x--) {
      if (d[(y * c.width + x) * 4 + 3] > 20) { if (x > rightmost) rightmost = x; break; }
    }
  }
  return +( (c.width - 1 - rightmost) / dpr ).toFixed(1);
});
if (out.edge < 8) fail(`HUD ink reaches ${out.edge}px from the right edge: something is clipping`);

// ---- 6. a whole match runs, resolves, and returns to the draw
await call('idle_enemy', false);
const fast = await call('fast', 90);
out.aiMatch = {
  state: fast.match.state, wins: fast.match.wins, hp: fast.match.hp,
  strikes: fast.match.strikes, cams: fast.match.cams, shots: fast.match.shots, rounds: fast.match.rounds,
};
if (!(fast.match.strikes[0] + fast.match.strikes[1] > 0)) fail('the AI match produced no strikes at all');
if (fast.match.state !== 'done') fail(`match did not finish in 90 s (state ${fast.match.state})`);

await waitFor('window.__ironbloom.state.scene === "result"', 10000).catch(() => {});
const res = await state();
out.result = { scene: res.scene, wins: res.match?.wins };
if (res.scene !== 'result') fail(`match end did not reach the result screen (${res.scene})`);
await page.screenshot({ path: `${SHOTS}/scene-result.png`, type: 'png' });

// ---- 7. leaving the result advances the draw
await press('Enter');
await sleep(700);
const after = await state();
out.advance = { scene: after.scene, round: after.tour?.round, alive: after.tour?.alive.length };
if (!['bracket', 'champion', 'defeat'].includes(after.scene)) fail(`result did not advance to a draw screen (${after.scene})`);

out.errors = errors;
const code = errors.length || out.failures ? 1 : 0;
console.log(JSON.stringify(out, null, 2));
await Promise.race([browser.close(), sleep(4000)]);
process.exit(code);
