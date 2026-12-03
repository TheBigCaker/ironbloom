// Guards on the behaviour ⇄ chemistry coupling.
//
//   node --test test/coupling.test.mjs
//
// The failure this file exists to catch is the coupling becoming the driver: at
// eight times the prior weight the loop stopped reading the body and started
// enforcing a belief, and Submit died (0.0% of a fight, against 5–7% before). So
// the numbers here are bounds on the coupling's own voice, measured against what
// the chemistry says without it.
import test from 'node:test';
import assert from 'node:assert/strict';

import { Belief, CORNERS, KEYS, OPPOSITE, PAIR_OF, attach, detach } from '../src/coupling.js';

const CORNER_ORDER = ['engage', 'line', 'round', 'posture'];

test('the corners are equidistant — the only four points you can do that with in three axes', () => {
  const d = (a, b) => Math.hypot(...CORNERS[a].map((v, i) => v - CORNERS[b][i]));
  const seen = [];
  for (let i = 0; i < CORNER_ORDER.length; i++) {
    for (let j = i + 1; j < CORNER_ORDER.length; j++) seen.push(d(CORNER_ORDER[i], CORNER_ORDER[j]));
    assert.equal(Math.hypot(...CORNERS[CORNER_ORDER[i]]), Math.sqrt(3), `${CORNER_ORDER[i]} is not on the unit sphere`);
  }
  for (const v of seen) assert.ok(Math.abs(v - seen[0]) < 1e-9, `corners are not equidistant: ${seen.map((x) => x.toFixed(3)).join(', ')}`);
  for (const k of KEYS) assert.equal(OPPOSITE[OPPOSITE[k]], k);
});

test('every state is in some pair, and each pair holds two of them', () => {
  const pairs = {};
  for (const [step, key] of Object.entries(PAIR_OF)) {
    assert.ok(CORNERS[key], `${step} points at a corner that does not exist: ${key}`);
    pairs[key] = (pairs[key] || 0) + 1;
  }
  assert.equal(Object.keys(PAIR_OF).length, 8, 'the loop has eight states');
  for (const k of KEYS) assert.equal(pairs[k], 2, `${k} holds ${pairs[k]} states, not 2`);
});

test('the posterior lands on the corner whose axes it was given', () => {
  for (const k of KEYS) {
    const b = new Belief();
    const c = CORNERS[k];
    const axes = { heat: c[0] > 0 ? 1 : 0, stress: c[1] > 0 ? 1 : 0, load: c[2] > 0 ? 1 : 0 };
    const post = b.observe(axes, 0);
    assert.equal(Object.keys(post).length, 4);
    const top = KEYS.reduce((m, s) => (post[s] > post[m] ? s : m), KEYS[0]);
    assert.equal(top, k, `${k} was read as ${top} (${JSON.stringify(axes)})`);
    for (const s of KEYS) assert.ok(post[s] >= 0 && post[s] <= 1);
  }
});

test('a body with nothing to say asks for nothing', () => {
  // the failure this catches is the one that cost Submit: a demand that is not
  // centred on zero charges every body in the fight a constant tax.
  const b = new Belief();
  const flat = b.demand();
  for (const k of Object.keys(flat)) assert.ok(Math.abs(flat[k]) < 1e-9, `flat belief demands ${k} ${flat[k]}`);
  const inputs = b.inputs({});
  assert.equal(inputs.Threat, 0, `a flat belief raised Threat to ${inputs.Threat}`);
  assert.equal(inputs.PainLoad, 0, `a flat belief raised PainLoad to ${inputs.PainLoad}`);
  assert.equal(inputs.FocusedTraining, 0, `a flat belief raised FocusedTraining to ${inputs.FocusedTraining}`);
  assert.equal(inputs.SocialSafety, 1);
});

test('holding a corner asks the body for it, and keeps the kernel in bounds', () => {
  const b = new Belief();
  b.reinforce('engage', 'Tend');
  for (let i = 0; i < 60; i++) b.move(1 / 60);
  b.observe({ heat: 1, stress: 1, load: 1 }, 0);
  const d = b.demand();
  assert.ok(d.heat > 0 && d.stress > 0 && d.load > 0, `engage demanded ${JSON.stringify(d)}`);
  const inputs = b.inputs({ Threat: 0.4, PainLoad: 0.2 });
  assert.ok(inputs.Threat > 0.4 && inputs.PainLoad >= 0.2, 'the kernel inputs did not move');
  assert.ok(inputs.Threat - 0.4 < 0.12, `Threat moved too far: ${(inputs.Threat - 0.4).toFixed(3)}`);
  for (const [k, v] of Object.entries(inputs)) assert.ok(v >= 0 && v <= 1.5, `${k} left its bounds: ${v}`);
});

test('a repairing body raises no alarm of its own', () => {
  // Mend sits on the engage corner with Tend, so reading the corner alone had a
  // body in Mend asking its chemistry for heat. The state must not: a threat is
  // something a repairing body has, not something it buys.
  const mend = new Belief();
  mend.reinforce('engage', 'Mend');
  for (let i = 0; i < 60; i++) mend.move(1 / 60);
  mend.observe({ heat: 1, stress: 1, load: 1 }, 0);
  const tend = new Belief();
  tend.reinforce('engage', 'Tend');
  for (let i = 0; i < 60; i++) tend.move(1 / 60);
  tend.observe({ heat: 1, stress: 1, load: 1 }, 0);
  assert.ok(mend.inputs({}).Threat < tend.inputs({}).Threat,
    'Mend raised as much threat as Tend did');
  assert.equal(mend.inputs({}).Threat, 0, 'Mend raised threat at all');
});

test('a reaction crosses the diagonal and flattens the belief', () => {
  const b = new Belief();
  b.reinforce('engage', 'Tend');
  for (let i = 0; i < 120; i++) b.move(1 / 60);
  const before = { ...b.prior };
  const spread = (p) => Math.max(...KEYS.map((k) => p[k])) - Math.min(...KEYS.map((k) => p[k]));
  const peak = KEYS.reduce((m, k) => (before[k] > before[m] ? k : m), KEYS[0]);
  assert.ok(before[peak] > 0.25, `nothing was reinforced: ${JSON.stringify(before)}`);
  b.break(1);
  const after = b.prior;
  assert.ok(spread(after) < spread(before), `break did not flatten: ${JSON.stringify(after)} after ${JSON.stringify(before)}`);
  assert.ok(after[OPPOSITE[peak]] > before[OPPOSITE[peak]], 'no mass crossed the diagonal');
  assert.equal(b.holding, null, 'a broken body is not still holding');
});

test('attaching wraps the kernel once and hands it the demand', () => {
  const chem = {
    steps: 0,
    seen: [],
    step(dt, inputs) { this.steps++; this.seen.push(inputs || {}); return dt; },
  };
  const b = new Belief();
  attach(chem, b);
  attach(chem, b);
  chem.step(0.016, { Threat: 0.05 });
  assert.equal(chem.steps, 1, 'the kernel was wrapped more than once');
  const last = chem.seen[chem.seen.length - 1];
  assert.ok('Threat' in last && 'FocusedTraining' in last, `the kernel did not receive its own inputs: ${JSON.stringify(last)}`);
  detach(chem);
  assert.equal(chem.__belief, undefined, 'detach left the belief attached');
  chem.step(0.016, {});
  assert.equal(chem.steps, 2, 'the kernel stopped stepping after detach');
});
