// Guards on the stance guard: a state that means hold or repair has to put the
// hands up, and the hands up have to be worth something.
//
//   node --test test/guard.test.mjs
//
// The defect this file exists to catch is the one that was there: `shape.guard` in
// loop.js damped the loop's advance and stopped at the edge of the file, so `Mend`
// — advance −0.7, guard 0.8, cut 0.1, the repair state — gave ground with its hands
// at its sides and took every cut full. Measured over four matches, Mend was hit 7.8
// and 5.2 times per thousand frames against 4.2 and 4.1 everywhere else.
import test from 'node:test';
import assert from 'node:assert/strict';

import { Fighter } from '../src/body.js';
import { CLASSES } from '../src/config.js';
import { SHAPE } from '../src/loop.js';

const fresh = () => new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });

// one blow, thrown the same way every time, with nothing else in the fight
const blow = (f, power = 8) =>
  f.take_hit({ power, dir: 1, stun: 0, cut: 'mid', cc: 'blade', from: null, chain: false });

const cost = (f, n = 3) => {
  const before = f.tissue.hp();
  for (let i = 0; i < n; i++) blow(f);
  return before - f.tissue.hp();
};

test('a raised guard covers up: the same blow costs less', () => {
  const open = fresh();
  const guarded = fresh();
  guarded.want_guard = SHAPE.Mend.guard;

  const a = cost(open);
  const b = cost(guarded);
  assert.ok(a > 0, 'the blow did no damage at all, so the test measures nothing');
  assert.ok(b < a * 0.85,
    `a guard of ${SHAPE.Mend.guard} took ${b.toFixed(2)} where an open body took ${a.toFixed(2)}`);
  // and it is a forearm, not a wall: the body is still hurt
  assert.ok(b > a * 0.5, `the stance guard is too strong: ${b.toFixed(2)} against ${a.toFixed(2)}`);
  assert.ok(guarded.guarding > 0.15 && guarded.guarding < 0.45,
    `Mend's guard came out at ${guarded.guarding.toFixed(3)} of the blow`);
});

test('a guard is not an attack: with the hands busy it does not cover', () => {
  const open = fresh();
  const striking = fresh();
  striking.want_guard = SHAPE.Mend.guard;
  striking.hands[0].phase = 'extend';

  const a = cost(open);
  const b = cost(striking);
  assert.ok(Math.abs(a - b) < 0.01,
    `a body mid-cut still guarded: ${b.toFixed(2)} against ${a.toFixed(2)} with the hands free`);
});

test('a guard nobody is asking for is put down', () => {
  const f = fresh();
  f.want_guard = 1;
  for (let i = 0; i < 20; i++) f.update({ x: 0 });
  assert.equal(f.want_guard, 0, `the guard was still up at ${f.want_guard} after a third of a second`);
});

test('every state that says hold or repair asks for a guard, and the press does not', () => {
  // the number in the shape table is a promise; this is the promise being kept
  assert.ok(SHAPE.Mend.guard > 0.5, `Mend asks for ${SHAPE.Mend.guard}`);
  assert.ok(SHAPE.Repose.guard > 0.5, `Repose asks for ${SHAPE.Repose.guard}`);
  assert.ok(SHAPE.Tend.guard < 0.2, `Tend asks for ${SHAPE.Tend.guard}`);
  assert.ok(SHAPE.Rebuke.guard < 0.2, `Rebuke asks for ${SHAPE.Rebuke.guard}`);
});
