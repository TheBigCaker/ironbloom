// The 729-point sweep of the deficit space, run against the module as shipped.
import { STEPS, pick } from '../ironbloom/src/loop.js';

const LEVELS = [0, 0.45, 0.9];
const GRID = [];
for (const a of LEVELS) for (const b of LEVELS) for (const c of LEVELS)
  for (const d of LEVELS) for (const e of LEVELS) for (const f of LEVELS)
    GRID.push({ a_arous: a, c_str: b, g_inh: 1 - c, o_bond: 1 - d, d_drv: 1 - e, s_stab: 1 - f, b_body: 0 });

const n = Object.fromEntries(STEPS.map((s) => [s, 0]));
for (const aff of GRID) n[pick(aff, {}).step]++;

const total = GRID.length;
for (const s of STEPS) {
  const pct = (100 * n[s]) / total;
  console.log(`${s.padEnd(8)} ${String(n[s]).padStart(3)}  ${pct.toFixed(1).padStart(5)}%  ${'#'.repeat(Math.round(pct))}`);
}
const shares = STEPS.map((s) => n[s] / total);
console.log(`min ${(100 * Math.min(...shares)).toFixed(1)}%  max ${(100 * Math.max(...shares)).toFixed(1)}%  reachable ${shares.filter((x) => x > 0).length}/8`);
