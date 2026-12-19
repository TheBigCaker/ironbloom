// Widen Subvert and Realign (and Repose, which they were eating) so every state
// wins a real share of the 729-point sweep, with each row kept to its meaning.
import { PULL, STEPS, pick } from '../ironbloom/src/loop.js';

const CH = ['arousal', 'stress', 'uninhibited', 'detached', 'sluggish', 'unsteady'];
const LEVELS = [0, 0.45, 0.9];
const GRID = [];
for (const a of LEVELS) for (const b of LEVELS) for (const c of LEVELS)
  for (const d of LEVELS) for (const e of LEVELS) for (const f of LEVELS)
    GRID.push({ a_arous: a, c_str: b, g_inh: 1 - c, o_bond: 1 - d, d_drv: 1 - e, s_stab: 1 - f, b_body: 0 });

let seed = 20261203;
const rnd = () => ((seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff);

function tally() {
  const n = Object.fromEntries(STEPS.map((s) => [s, 0]));
  for (const aff of GRID) n[pick(aff, {}).step]++;
  return n;
}
const report = (n) => STEPS.map((s) => `${s} ${(100 * n[s] / GRID.length).toFixed(1)}`).join(' ');
const unit = (r) => Math.sqrt(CH.reduce((s, k) => s + r[k] * r[k], 0));
function max_pair_cos() {
  let worst = 0;
  for (let i = 0; i < STEPS.length; i++) for (let j = i + 1; j < STEPS.length; j++) {
    const A = PULL[STEPS[i]], B = PULL[STEPS[j]];
    worst = Math.max(worst, CH.reduce((s, k) => s + A[k] * B[k], 0) / (unit(A) * unit(B)));
  }
  return worst;
}
function objective(n) {
  const sh = STEPS.map((s) => n[s] / GRID.length);
  return Math.min(...sh) - 0.5 * Math.max(0, Math.max(...sh) - 0.28) - 0.4 * Math.max(0, max_pair_cos() - 0.88);
}

// the sign each channel is allowed to take for each row: this is the state's
// meaning, not a tuning knob
const OPTS = {
  Subvert: { arousal: [-0.6, -0.3, 0], stress: [-0.6, -0.3, 0], uninhibited: [-0.9, -0.6, -0.3, 0], detached: [0, 0.3, 0.6, 0.9, 1.2], sluggish: [-0.3, 0, 0.3, 0.6], unsteady: [0.7, 1.0, 1.3, 1.6] },
  Realign: { arousal: [-0.9, -0.6, -0.3, 0], stress: [-0.3, 0, 0.3, 0.6], uninhibited: [-0.6, -0.3, 0], detached: [0.6, 0.9, 1.2, 1.6], sluggish: [0, 0.3, 0.6, 0.9], unsteady: [-0.9, -0.6, -0.3, 0] },
  Repose: { arousal: [-0.9, -0.6, -0.3], stress: [-0.6, -0.3, 0, 0.3], uninhibited: [0.6, 0.9, 1.2, 1.6], detached: [-0.3, 0, 0.3], sluggish: [-0.9, -0.6, -0.3, 0], unsteady: [-0.6, -0.3, 0] },
};
const ROWS = ['Subvert', 'Realign', 'Repose'];
const start0 = Object.fromEntries(ROWS.map((r) => [r, { ...PULL[r] }]));

let best = null, bestObj = -Infinity;
for (let start = 0; start < 20; start++) {
  const rows = Object.fromEntries(ROWS.map((r) =>
    [r, start === 0 ? { ...start0[r] } : Object.fromEntries(CH.map((k) => [k, OPTS[r][k][Math.floor(rnd() * OPTS[r][k].length)]]))]));
  for (const r of ROWS) PULL[r] = rows[r];
  let cur = objective(tally());
  for (let pass = 0; pass < 5; pass++) {
    let moved = false;
    for (const r of ROWS) for (const ch of CH) {
      const keep = PULL[r][ch];
      for (const v of OPTS[r][ch]) {
        if (v === keep) continue;
        PULL[r][ch] = v;
        const o = objective(tally());
        if (o > cur + 1e-9) { cur = o; moved = true; } else PULL[r][ch] = keep;
      }
    }
    if (!moved) break;
  }
  if (cur > bestObj) { bestObj = cur; best = Object.fromEntries(ROWS.map((r) => [r, { ...PULL[r] }])); }
}

for (const r of ROWS) PULL[r] = best[r];
const n = tally();
console.log('BEST', bestObj.toFixed(4), report(n));
for (const r of ROWS) console.log(r.padEnd(8), JSON.stringify(best[r]));
