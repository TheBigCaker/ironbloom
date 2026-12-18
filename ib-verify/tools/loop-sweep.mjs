// The 729-point sweep of the deficit space, run against the module as shipped.
//
// The grid is built in the loop's own units and inverted through the measured
// decile table: a level of 0.9 on a channel is "further into this channel than 90%
// of a fight's frames", not 0.9 of an absolute. Without that inversion most of the
// sweep would sit at values no body produces.
import { STEPS, RANGE, pick } from '../ironbloom/src/loop.js';

const LEVELS = [0, 0.45, 0.9];

const quantile = (q, x) => {
  if (x <= q[0]) return 0;
  for (let i = 1; i < q.length; i++) {
    if (x <= q[i]) {
      const span = q[i] - q[i - 1];
      return (i - 1 + (span > 1e-9 ? (x - q[i - 1]) / span : 1)) / (q.length - 1);
    }
  }
  return 1;
};
const inverse = (q, lv) => {
  const base = quantile(q, 0);
  const target = base + lv * (1 - base);
  for (let i = 1; i < q.length; i++) {
    if (target <= i / (q.length - 1)) {
      const f = target * (q.length - 1) - (i - 1);
      return q[i - 1] + f * (q[i] - q[i - 1]);
    }
  }
  return q[q.length - 1];
};

const GRID = [];
for (const a of LEVELS) for (const b of LEVELS) for (const c of LEVELS)
  for (const d of LEVELS) for (const e of LEVELS) for (const f of LEVELS) {
    GRID.push({
      a_arous: inverse(RANGE.arousal, a),
      c_str: inverse(RANGE.stress, b),
      g_inh: 1 - inverse(RANGE.uninhibited, c),
      o_bond: 1 - inverse(RANGE.detached, d),
      d_drv: 1 - inverse(RANGE.sluggish, e),
      s_stab: 1 - inverse(RANGE.unsteady, f),
      b_body: 0,
    });
  }

const n = Object.fromEntries(STEPS.map((s) => [s, 0]));
for (const aff of GRID) n[pick(aff, {}).step]++;

const total = GRID.length;
for (const s of STEPS) {
  const pct = (100 * n[s]) / total;
  console.log(`${s.padEnd(8)} ${String(n[s]).padStart(3)}  ${pct.toFixed(1).padStart(5)}%  ${'#'.repeat(Math.round(pct))}`);
}
const shares = STEPS.map((s) => n[s] / total);
console.log(`min ${(100 * Math.min(...shares)).toFixed(1)}%  max ${(100 * Math.max(...shares)).toFixed(1)}%  reachable ${shares.filter((x) => x > 0).length}/8`);
