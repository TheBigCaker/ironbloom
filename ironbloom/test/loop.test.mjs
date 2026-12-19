// Guards on the dual loop's decision.
//
//   node --test test/loop.test.mjs
//
// Two things have gone wrong here before: a state that could never be picked
// (four of the eight, then two of them again once the channels were measured), and
// one state swallowing a fight because it held through every quiet frame. Both are
// cheap to catch, so they are asserted rather than eyeballed.
import test from 'node:test';
import assert from 'node:assert/strict';

import { STEPS, RANGE, SHAPE, pick } from '../src/loop.js';
import { Match } from '../src/match.js';
import { CLASSES, WORLD, RULES } from '../src/config.js';
import { Brain } from '../src/brain.js';
import { LoopBrain, deficits, affect_of } from '../src/loop.js';

// A state must hold at least this much of a fight, or it is not in the vocabulary.
const MATCH_FLOOR = 0.005;
// No state may hold more than this of the frames the loop actually decided on. The
// ceiling is on DECIDED frames on purpose: about a third of a fight reads zero on
// every channel, and whichever state owns rest inherits those lulls, so a pooled
// ceiling would be measuring how much of a fight is quiet rather than whether the
// loop still discriminates.
const MATCH_CEIL = 0.35;
// REALIGN AND MEND ARE NOT ON THAT CEILING, because they are not states that
// swallow a fight — they are the two regions the biology actually makes in bulk:
// Realign is the drive deficit alone ("the largest region a fight produces ... the
// ongoing cost of standing and moving" in loop.js) and Mend is the repair corner.
// A ceiling on either measures how much of a fight is lived in rather than whether
// the loop discriminates. What they have to do instead is CONVERT.
//
// Realign converts by working: time in it must change the position or the hands,
// and some of it must have the hands committed — realigning from behind is done
// while attacking. Mend converts by GIVING GROUND: its own shape advances at −0.7,
// and measured twice on the loop as it ships, frames in Mend open the gap by
// +0.0007 and +0.0081 units per frame while every other state closes it by −0.0005
// and −0.0007. (hp was tried as Mend's signal first and is not one: it moves with
// regen, harvest and the round reset, and it flipped sign between two runs.)
// The numbers below are the measured band across runs, not a preference: 60–76% of
// Realign frames working with 29–31% of them with the hands committed over 5–13k
// frames, and Mend opening the gap by at least 0.0002 units per frame.
const REALIGN_WORKING = 0.50;
const REALIGN_HANDS = 0.08;
const REALIGN_FLOOR = 500;
// Mend opens 0.2–0.6 mm a frame, and the bar is the SIGN plus the ordering rather
// than a magnitude the pairing can move: with the belief wired in, the same code
// measured +0.00064, +0.00037 and −0.00021 over three runs of two matches. The runs
// below pool four matches for that reason — one crowded pairing was enough to carry
// a two-match mean across zero on its own.
// MEND IS GUARDED ON ITS COMMAND, NOT ON ITS OUTCOME. Four outcome measures were
// tried over four matches each and none of them held across runs: hp per frame in
// Mend against elsewhere went 0.019/0.003 and then 0.000/−0.023; hits landed per
// 1000 frames went 7.8/5.2/2.2 in Mend against 4.2/4.1/5.2 elsewhere; the gap
// opened by +0.00064/+0.00037 and closed by −0.00124/−0.00159; and the share of
// frames stepping away went 75/68/51/45% in Mend against 43/44/37/39% out of it.
// The fight is stochastic and Mend is picked from inside damage, so an outcome
// that the state does not itself control cannot be a guard. What Mend does control
// is the command, and the command is the thing worth guarding: Mend overrules a
// brain walking in, from either side. That is the branch that makes the state mean
// 'give up the line', and it is asserted directly in its own test below.
const MEND_FLOOR = 400;

const LEVELS = [0, 0.45, 0.9];

// the same inverse of the loop's own read() that tools/loop-sweep.mjs uses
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

function sweep() {
  const n = Object.fromEntries(STEPS.map((s) => [s, 0]));
  let total = 0;
  for (const a of LEVELS) for (const b of LEVELS) for (const c of LEVELS)
    for (const d of LEVELS) for (const e of LEVELS) for (const f of LEVELS) {
      n[pick({
        a_arous: inverse(RANGE.arousal, a),
        c_str: inverse(RANGE.stress, b),
        g_inh: 1 - inverse(RANGE.uninhibited, c),
        o_bond: 1 - inverse(RANGE.detached, d),
        d_drv: 1 - inverse(RANGE.sluggish, e),
        s_stab: 1 - inverse(RANGE.unsteady, f),
        b_body: 0,
      }, {}).step]++;
      total++;
    }
  return { n, total };
}

test('every one of the eight states is reachable in the sweep', () => {
  const { n } = sweep();
  const dead = STEPS.filter((s) => n[s] === 0);
  assert.deepEqual(dead, [], `states never picked by the sweep: ${dead.join(', ')}`);
});

test('no state holds more than half the sweep', () => {
  const { n, total } = sweep();
  for (const s of STEPS) {
    assert.ok(n[s] / total <= 0.5, `${s} takes ${(100 * n[s] / total).toFixed(1)}% of the sweep`);
  }
});

test('advance walks at the foe, whatever the body is facing', () => {
  // a.x is a world direction and the state's advance means "toward the foe", so a
  // Tend must walk at +x with the foe on the right and −x with it on the left —
  // regardless of which way the body happens to be facing after a bind.
  const inner = { axes: () => ({ x: 0 }) };
  const cases = [
    ['Tend', 1, 1], ['Tend', -1, -1], ['Rebuke', 1, 1], ['Rebuke', -1, -1], // press
    ['Submit', 1, -1], ['Submit', -1, 1], ['Repose', 1, -1], ['Repose', -1, 1], // yield
  ];
  for (const [step, foeSide, sign] of cases) {
    const b = new LoopBrain(inner);
    b.loop = { ...b.loop, step, shape: SHAPE[step] };
    // facing is deliberately the opposite of the foe's side: the body is turned
    const self = { x: 0, facing: -foeSide, hands_idle: true, lane: 0, snare: 0, roll: null, tissue: null };
    const a = b.axes(self, { x: foeSide }, 0.016);
    assert.equal(Math.sign(a.x), sign, `${step} with the foe at ${foeSide} walked ${a.x}`);
  }
});

test('Mend overrules a brain walking in, from either side', () => {
  // THE COMMAND IS WHAT THE STATE CONVERTS. Mend's shape is advance −0.7, and the
  // loop keeps only the brain's walk OUT in a state that means give up the line:
  // the brain's walk in is not a vote at all. If that branch goes, Mend becomes a
  // state that walks into the exchange while its own chemistry asks for repair.
  for (const foeSide of [1, -1]) {
    const inner = { axes: () => ({ x: foeSide }) };   // a brain at full stick, inward
    const b = new LoopBrain(inner);
    b.loop = { ...b.loop, step: 'Mend', shape: SHAPE.Mend };
    const self = { x: 0, facing: foeSide, hands_idle: true, lane: 0, snare: 0, roll: null, tissue: null };
    const a = b.axes(self, { x: foeSide }, 0.016);
    assert.ok(Math.sign(a.x) === -foeSide,
      `Mend with the foe at ${foeSide} walked ${a.x.toFixed(3)}: it pressed instead of giving ground`);
  }
  // and Repose does not: hold-and-let-them-come is not a withdrawal, and sending it
  // down this branch disengaged both bots and emptied Mend and Rebuke out of a fight
  const b = new LoopBrain({ axes: () => ({ x: 1 }) });
  b.loop = { ...b.loop, step: 'Repose', shape: SHAPE.Repose };
  const a = b.axes({ x: 0, facing: 1, hands_idle: true, lane: 0, snare: 0, roll: null, tissue: null }, { x: 1 }, 0.016);
  assert.ok(a.x > 0, `Repose walked ${a.x.toFixed(3)}: it withdrew when it should have held`);
});

test('a pinned loop holds its state whatever the chemistry says', () => {
  // the pin is what the controlled trials stand on: if a hot frame could still
  // switch the state, every row of the trial would be measuring two things.
  const b = new LoopBrain({ axes: () => ({ x: 0 }) }, { pin: 'Submit' });
  const self = {
    x: 0, facing: 1, hands_idle: true, lane: 0, snare: 0, roll: null,
    tissue: {
      chem: { metrics: { a_arous: 0.3, c_str: 0.1, g_inh: 1, o_bond: 1, d_drv: 0.2, s_stab: 1 } },
      hp: () => 100,
    },
  };
  const a = b.axes(self, { x: 1, hands: [] }, 0.016);
  assert.equal(b.loop.step, 'Submit', `pin lost to the chemistry, got ${b.loop.step}`);
  assert.ok(a.x < 0, `pinned Submit with the foe at +x walked ${a.x}`);
});

test('a full match uses every state, and Realign and Mend convert', () => {
  const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];
  const count = [Object.fromEntries(STEPS.map((s) => [s, 0])), Object.fromEntries(STEPS.map((s) => [s, 0]))];
  const active = [Object.fromEntries(STEPS.map((s) => [s, 0])), Object.fromEntries(STEPS.map((s) => [s, 0]))];
  const realign = { frames: 0, working: 0, hands: 0 };
  const mend = { n: 0 };
  const prev = [0, 0];
  const prev_gap = [null, null];
  const dt = WORLD.dt;
  const cap = RULES.round_time * 4 + 20;

  // four matches, not two: the fight is stochastic, and one pairing was enough to
  // carry a two-match mean across zero on its own
  for (const [A, B] of [['susanoo', 'jupiter'], ['jupiter', 'apollo'], ['apollo', 'susanoo'], ['jupiter', 'susanoo']]) {
    const match = new Match(cls(A), cls(B), null, { level: 3, player_side: -1 });
    match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3)));
    for (const b of match.brains) b.reset();
    let t = 0;
    while (match.state !== 'done' && t < cap) {
      match.step(dt);
      t += dt;
      if (match.state !== 'fight') continue;
      for (let i = 0; i < 2; i++) {
        const br = match.brains[i];
        const f = match.fighters[i];
        if (br && br.loop) count[i][br.loop.step] = (count[i][br.loop.step] || 0) + 1;
        // what the body is doing with the time it spends realigning
        if (br && br.loop && br.loop.step === 'Realign' && f) {
          realign.frames++;
          const hands = f.hands.some((h) => h.phase !== 'idle');
          const moved = Math.abs(f.x - prev[i]) > 1e-4;
          const air = f.feet.some((ft) => !ft.planted);
          if (hands) realign.hands++;
          // a hand travelling to a point on the body is working, not idling: the
          // reach is part of the draw now, so a body mid-reach has converted its time
          const reaching = !!f.drawing;
          if (hands || moved || air || reaching) realign.working++;
        }
        if (f) prev[i] = f.x;
        // Mend has to be in the fight at all; what it converts is guarded on the
        // command in its own test above
        if (br && br.loop && br.loop.step === 'Mend' && f) mend.n++;
        const chem = match.fighters[i] && match.fighters[i].tissue && match.fighters[i].tissue.chem;
        if (!br || !br.loop || !chem || !chem.metrics) continue;
        const d = deficits(affect_of(chem));
        let mag = 0;
        for (const k of Object.keys(d)) mag += d[k] * d[k];
        if (mag >= 1e-6) active[i][br.loop.step] = (active[i][br.loop.step] || 0) + 1;
      }
    }
  }

  const pooled = Object.fromEntries(STEPS.map((s) => [s, count[0][s] + count[1][s]]));
  const total = STEPS.reduce((n, s) => n + pooled[s], 0);
  assert.ok(total > 1000, `match produced only ${total} fight frames`);

  const shares = STEPS.map((s) => [s, pooled[s] / total]);
  const dead = shares.filter(([, v]) => v < MATCH_FLOOR).map(([s]) => s);

  const decided = Object.fromEntries(STEPS.map((s) => [s, active[0][s] + active[1][s]]));
  const decidedTotal = STEPS.reduce((n, s) => n + decided[s], 0);
  const decidedShares = STEPS.map((s) => [s, decidedTotal ? decided[s] / decidedTotal : 0]);
  const greedy = decidedShares
    .filter(([s, v]) => s !== 'Realign' && s !== 'Mend' && v > MATCH_CEIL)
    .map(([s, v]) => `${s} ${(100 * v).toFixed(1)}%`);

  assert.deepEqual(dead, [], `states almost never picked in a match: ${dead.join(', ')}`);
  assert.deepEqual(greedy, [], `states over the ${100 * MATCH_CEIL}% ceiling on decided frames: ${greedy.join(', ')}`);

  // Realign is measured by what it converts, not by how much of the fight it owns
  assert.ok(realign.frames >= REALIGN_FLOOR, `only ${realign.frames} Realign frames in four matches`);
  const working = realign.working / realign.frames;
  const hands = realign.hands / realign.frames;
  assert.ok(working >= REALIGN_WORKING,
    `Realign is idle: only ${(100 * working).toFixed(1)}% of ${realign.frames} frames converted anything`);
  assert.ok(hands >= REALIGN_HANDS,
    `Realign never attacks: hands committed on ${(100 * hands).toFixed(1)}% of its frames`);

  assert.ok(mend.n >= MEND_FLOOR, `only ${mend.n} Mend frames in four matches`);

  console.log('      pooled :', shares.map(([s, v]) => `${s} ${(100 * v).toFixed(1)}%`).join('  '));
  console.log('      decided:', decidedShares.map(([s, v]) => `${s} ${(100 * v).toFixed(1)}%`).join('  '));
  console.log(`      realign: ${realign.frames} frames, ${(100 * working).toFixed(1)}% working, ${(100 * hands).toFixed(1)}% hands`);
  console.log(`      mend   : ${mend.n} frames`);
});
