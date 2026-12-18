import { readFileSync, writeFileSync } from 'node:fs';
const full = JSON.parse(readFileSync('ref/state_ref.json', 'utf8'));
const KEYS = ['action_a','e_met','d_drv','g_inh','s_stab','o_bond','c_str','a_arous','b_body',
  'o_axis','z_axis','y_axis','x_axis','R'];
const r6 = (v) => +v.toFixed(6);
const r9 = (v) => +v.toPrecision(9);
const results = {}, final = {}, reported = {};
for (const [name] of full.scenarios) {
  const hist = full.results[name];
  const rows = {};
  for (let s = 0; s < hist.length; s += 5) {
    if (!hist[s]) break;
    const m = {};
    for (const k of KEYS) m[k] = r6(hist[s].m[k]);
    rows[s] = { m };
  }
  results[name] = rows;
  const last = hist[hist.length - 1];
  final[name] = {
    C: last.C.map(r9),
    m: Object.fromEntries(KEYS.map((k) => [k, r6(last.m[k])])),
  };
  reported[name] = { cortisol: last.C[8], serotonin: last.C[12], action_a: last.m.action_a, z_axis: last.m.z_axis };
}
const out = {
  source: 'tap_somynence_48_sim.py (Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team, BSL 1.1) run unmodified under CPython 3.12; shim only for cygemm.snumblits.zeros and science_constants.PHI',
  note: 'sampled reference: every 5th step carries the returned metrics; the final step carries all 48 species. Regenerate the full per-step 48-species dump with ref/dump_state.py next to the Python source.',
  dt: full.dt, steps: full.steps, sampledEvery: 5,
  scenarios: full.scenarios,
  results, final, reported,
};
writeFileSync('ib-clone/tools/chem-ref.json', JSON.stringify(out, null, 1) + '\n');
console.log('bytes', JSON.stringify(out).length);
