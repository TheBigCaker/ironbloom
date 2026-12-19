// chem-probe.mjs — does the JS kernel reproduce the Python's 48-chemistry?
//
// The anchors below are the FINAL step of each scenario, taken from
// `tap_somynence_48_sim.py` (Copyright (c) 2026 David Baker (Delta Vector) and
// the Sol Mech R&D team, BSL 1.1) run unmodified under CPython 3.12. The only
// substitution was a two-line shim for its native `cygemm.snumblits.zeros` and
// for `science_constants.PHI`; the ODE code that produced these numbers is the
// original file's, byte for byte. Values are the Python's, to 4 dp exactly as
// its own `round(x, 4)` returns them.
//
// What is checked here, on every run:
//   * all 48 concentrations and all 14 returned fields at the end of all three
//     TAP scenarios, replayed in the Python's own order (one simulator across
//     the three, with its five species resets before each);
//   * the structural spec — species order, baselines, the three golden-ratio
//     rate classes — read off a fresh instance;
//   * that chem.js contains no Math.random call.
//
// During the port the full 3 x 100 x 48 state history was also diffed and came
// back exact (0.000e+0). To redo that: run `run_simulation()`'s scenario order
// from the Python next to this repo and compare `sim.C` each step.
//
// Run: node tools/chem-probe.mjs            (exit 1 on any mismatch)
//      node tools/chem-probe.mjs --state    (also dump the final 48 per scenario)

import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';
import {
  Chem, CHEMICALS, CHEM_INDEX, CHEM_LAYERS,
  PHI_INV2, PHI_INV4, PHI_INV6, PHI_INV8,
} from '../ironbloom/src/chem.js';

// ---------------------------------------------------------------------------
// CPython anchors: [scenario name, inputs, 48 final concentrations, fields]
// ---------------------------------------------------------------------------
const PYTHON_FINAL = [
  {
    name: 'Threat/Combat (The Vicious Cycle)',
    inputs: { Threat: 1.5, PainLoad: 0.8, SocialSafety: 0.0, BreathDrive: 0.05, ActivityDemand: 0.9, FocusedTraining: 0.0 },
    C: [
      0.6971, 0.0000, 0.8857, 62.3565, 0.2663, 1.5210, 0.0000, 2.0213, 2.1223, 0.0000,
      0.0489, 0.0559, 0.0087, 0.0000, 0.0000, 0.3713, 0.4889, 1.4798, 0.0000, 0.0000,
      2.4513, 1.7485, 7.7954, 0.0000, 1.3798, 2.1477, 0.1283, 1.1632, 1.0827, 0.4596,
      0.0000, 0.0000, 1.5959, 2.3053, 0.4205, 0.0000, 2.1786, 1.8766, 96.9659, 3.1032,
      1.4564, 0.2271, 1.0492, 0.5647, 0.3158, 0.0961, 0.0000, 0.0000,
    ],
    m: {
      action_a: 0, c_str: 1, s_stab: 0, b_body: 0, o_axis: -0.35, z_axis: -0.1705,
      y_axis: -0.27, x_axis: -0.1738, e_met: 1, g_inh: 0, o_bond: 0,
      a_arous: 0.8928, d_drv: 0.0924, R: -0.0115,
    },
  },
  {
    name: 'Active Recovery/Ritual (The Reset)',
    inputs: { Threat: 0.0, PainLoad: 0.1, SocialSafety: 1.2, BreathDrive: 1.0, ActivityDemand: 0.1, FocusedTraining: 0.5 },
    C: [
      1.1746, 0.0394, 0.9813, 69.3742, 4.0382, 0.0095, 0.6462, 0.0000, 0.0000, 1.3541,
      1.0485, 1.2590, 5.1960, 2.3732, 5.6307, 1.5155, 3.3447, 0.9535, 2.7232, 0.8758,
      0.8806, 0.0000, 7.4319, 0.0000, 0.8596, 1.3909, 0.3599, 0.4194, 1.2817, 1.8699,
      1.3059, 0.9907, 0.8320, 0.0000, 3.2127, 1.0906, 1.6989, 1.4641, 92.9179, 3.5159,
      1.7185, 0.8605, 1.2238, 0.9460, 1.0386, 0.7042, 0.0000, 0.0000,
    ],
    m: {
      action_a: 1.2417, c_str: 0, s_stab: 1, b_body: 1, o_axis: 0.75, z_axis: 0.79,
      y_axis: 0.5215, x_axis: 0.2159, e_met: 1, g_inh: 0.9122, o_bond: 1,
      a_arous: 0, d_drv: 0.3726, R: 0.0472,
    },
  },
  {
    name: 'Proactive Tensegrity (The Harmonious Loop)',
    inputs: { Threat: 0.0, PainLoad: 0.0, SocialSafety: 1.5, BreathDrive: 1.5, ActivityDemand: 0.5, FocusedTraining: 1.5 },
    C: [
      3.2922, 0.2851, 0.3273, 69.4246, 5.8816, 0.6270, 1.5736, 0.0000, 0.0000, 4.0693,
      1.4497, 1.8593, 6.8973, 3.4335, 7.3845, 2.7588, 4.7356, 1.8778, 4.0192, 1.0308,
      0.7102, 0.0000, 7.6603, 0.0000, 0.9570, 0.8036, 0.8212, 0.0914, 1.8569, 6.4702,
      2.9653, 1.2114, 0.7633, 0.0000, 4.7231, 1.8934, 1.3163, 0.0000, 91.7987, 3.8823,
      1.7686, 0.8835, 1.2113, 0.8242, 1.3071, 0.8088, 0.0000, 0.0000,
    ],
    m: {
      action_a: 9.2504, c_str: 0, s_stab: 1, b_body: 1, o_axis: 0.75, z_axis: 0.85,
      y_axis: 0.56, x_axis: 0.7613, e_met: 1, g_inh: 1, o_bond: 1,
      a_arous: 0, d_drv: 0.9694, R: 0.048,
    },
  },
];

// the Python's own run_simulation(): 100 steps of 100 ms, same order
const DT = 0.1;
const STEPS = 100;
const TOL = 1e-4; // anchors are the source's 4-dp rounded values
const PAD = (s, n) => String(s).padEnd(n);

const failures = [];
const fail = (what) => { if (failures.length < 24) failures.push(what); };

// ---- structural spec, read off a fresh instance ---------------------------
function spec_checks() {
  const chem = new Chem();
  const eq = (a, b, what) => { if (a !== b) fail(`spec: ${what} = ${a}, expected ${b}`); };

  eq(CHEMICALS.length, 48, 'species count');
  eq(new Set(CHEMICALS).size, 48, 'unique species count');
  eq(CHEMICALS[0], 'Protein', 'C1');
  eq(CHEMICALS[47], 'AngiotensinII', 'C48');
  eq(CHEM_INDEX.Cortisol, 9, 'Cortisol index');
  eq(CHEM_INDEX.Oxytocin, 15, 'Oxytocin index');
  eq(CHEM_INDEX.Sodium, 39, 'Sodium index');
  eq(CHEM_LAYERS.length, 4, 'layer count');

  eq(chem.setpoints[4], 70.0, 'baseline Water');
  eq(chem.setpoints[39], 140.0, 'baseline Sodium');
  eq(chem.setpoints[40], 4.5, 'baseline Potassium');
  eq(chem.setpoints[41], 2.4, 'baseline Calcium');
  eq(chem.setpoints[42], 1.0, 'baseline Magnesium');

  // the three golden-ratio rate classes, exactly as the source assigns them
  for (const i of [8, 9, 22, 28]) {
    eq(chem.alpha[i], PHI_INV2, `alpha C${i} (fast)`);
    eq(chem.delta[i], PHI_INV4, `delta C${i} (fast)`);
  }
  for (const i of [1, 2, 3, 13, 14, 15]) {
    eq(chem.alpha[i], PHI_INV8, `alpha C${i} (slow)`);
    eq(chem.delta[i], PHI_INV8, `delta C${i} (slow)`);
  }
  for (const i of [4, 7, 19, 39, 47, 48]) {
    eq(chem.alpha[i], PHI_INV4, `alpha C${i} (moderate)`);
    eq(chem.delta[i], PHI_INV6, `delta C${i} (moderate)`);
  }
  for (let i = 1; i <= 48; i++) {
    const fast = i === 8 || i === 9 || i === 22 || i === 28;
    const slow = i === 1 || i === 2 || i === 3 || i === 13 || i === 14 || i === 15;
    if (!fast && !slow && (chem.alpha[i] !== PHI_INV4 || chem.delta[i] !== PHI_INV6)) {
      fail(`spec: C${i} is not in the moderate rate class`);
    }
  }

  // no randomness (comments stripped: the file's own rules name Math.random,
  // and that mention is not a call)
  const src = readFileSync(join(dirname(fileURLToPath(import.meta.url)), '..', 'ironbloom', 'src', 'chem.js'), 'utf8');
  const code = src.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/.*$/gm, '');
  if (/Math\.random\s*\(/.test(code)) {
    fail('spec: chem.js calls Math.random — mirrors would stop being mirrors');
  }
}

// ---- replay the Python's scenario sequence -------------------------------
function run() {
  const sim = new Chem();
  const rows = [];

  for (const ref of PYTHON_FINAL) {
    // The Python resets exactly these five species before each scenario and
    // carries one simulator through all three. Same order, same instance.
    sim.C[9] = 1.0; sim.C[13] = 1.0; sim.C[14] = 1.0; sim.C[15] = 1.0; sim.C[7] = 1.0;

    let collapses = 0;
    for (let s = 0; s < STEPS; s++) {
      const m = sim.step(DT, ref.inputs);
      if (m.collapsed) collapses++;
    }

    let maxState = 0, maxStateAt = '';
    for (let i = 1; i <= 48; i++) {
      const d = Math.abs(sim.C[i] - ref.C[i - 1]);
      if (d > maxState) { maxState = d; maxStateAt = `C${i} ${CHEMICALS[i - 1]}`; }
      if (d > TOL) fail(`${ref.name}: C${i} ${CHEMICALS[i - 1]} js=${sim.C[i].toFixed(6)} py=${ref.C[i - 1]}`);
    }
    let maxMetric = 0, maxMetricAt = '';
    for (const [k, want] of Object.entries(ref.m)) {
      const d = Math.abs(sim.metrics[k] - want);
      if (d > maxMetric) { maxMetric = d; maxMetricAt = k; }
      if (d > TOL) fail(`${ref.name}: ${k} js=${sim.metrics[k].toFixed(6)} py=${want}`);
    }

    rows.push({
      name: ref.name,
      maxState, maxStateAt, maxMetric, maxMetricAt, collapses,
      js: {
        cortisol: sim.C[9], serotonin: sim.C[13], atp: sim.C[19],
        action_a: sim.metrics.action_a, z_axis: sim.metrics.z_axis,
        denominator: sim.metrics.denominator,
      },
      py: {
        cortisol: ref.C[8], serotonin: ref.C[12], atp: ref.C[18],
        action_a: ref.m.action_a, z_axis: ref.m.z_axis,
      },
      state: Array.from(sim.C).slice(1),
    });
  }
  return rows;
}

// ---- report ---------------------------------------------------------------
spec_checks();
const rows = run();

console.log('='.repeat(78));
console.log('  SOMYNENCE 48 — JS kernel vs the Python reference');
console.log('='.repeat(78));
for (const r of rows) {
  console.log(`\n  ${r.name}`);
  console.log(`    48 species   max |js - py| = ${r.maxState.toExponential(2)}  (${r.maxStateAt || 'exact'})`);
  console.log(`    14 fields    max |js - py| = ${r.maxMetric.toExponential(2)}  (${r.maxMetricAt || 'exact'})`);
  console.log(`    cortisol   js ${r.js.cortisol.toFixed(4)}   py ${r.py.cortisol.toFixed(4)}`);
  console.log(`    serotonin  js ${r.js.serotonin.toFixed(4)}   py ${r.py.serotonin.toFixed(4)}`);
  console.log(`    ATP        js ${r.js.atp.toFixed(4)}   py ${r.py.atp.toFixed(4)}`);
  console.log(`    action A   js ${r.js.action_a.toFixed(4)}   py ${r.py.action_a.toFixed(4)}`);
  console.log(`    z-axis     js ${r.js.z_axis.toFixed(4)}   py ${r.py.z_axis.toFixed(4)}`);
  console.log(`    master equation denominator ${r.js.denominator.toFixed(4)}; collapse branch on ${r.collapses}/${STEPS} steps (flag only)`);
  if (process.argv.includes('--state')) {
    console.log('    final state (all 48):');
    for (let i = 0; i < 48; i += 6) {
      const chunk = r.state.slice(i, i + 6)
        .map((v, j) => `${PAD(CHEMICALS[i + j], 16)}${v.toFixed(4).padStart(10)}`);
      console.log(`      ${chunk.join('')}`);
    }
  }
}

console.log('\n' + '-'.repeat(78));
if (failures.length) {
  console.log(`FAIL — ${failures.length} mismatch(es):`);
  for (const f of failures) console.log('  * ' + f);
  process.exit(1);
}
console.log(`PASS — 3 TAP scenarios x ${STEPS} steps, ${rows.length * 48} concentrations and ${rows.length * Object.keys(PYTHON_FINAL[0].m).length} returned fields land on the Python's numbers.`);
console.log('       structural spec: 48 species, 4 layers, 5 baselines, 3 rate classes, no Math.random');
