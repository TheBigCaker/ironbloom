// Guards on the stance getter: the number the ?chem overlay prints, the trial
// measures, and take_hit applies is one number, 0.30 of the command.
//
//   node --test test/stance-guard.test.mjs
//
// The defect this file exists to catch: take_hit computed the stance inline, so the
// readout had nothing to read and the trial kept its own copy of 0.30 - two numbers
// that could drift apart with nothing to say so. This pins the getter's branches and
// the damage path that reads it.
import test from 'node:test';
import assert from 'node:assert/strict';

import { Fighter } from '../src/body.js';
import { CLASSES, WEAPONS } from '../src/config.js';
import { SHAPE } from '../src/loop.js';

const cls = (id) => CLASSES.find((c) => c.id === id);

const fresh = () => new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
const blow = (f, power = 8) =>
  f.take_hit({ power, dir: 1, stun: 0, cut: 'mid', cc: 'blade', from: null, chain: false });
const cost = (f, n = 1) => {
  const before = f.tissue.hp();
  for (let i = 0; i < n; i++) blow(f);
  return before - f.tissue.hp();
};

test('the stance is 0.30 of the command with the hands free', () => {
  const f = fresh();
  f.want_guard = SHAPE.Mend.guard;
  assert.ok(f.hands_idle, 'the fresh body does not start with its hands free');
  assert.equal(f.stance_guard, 0.30 * SHAPE.Mend.guard);
});

test('the stance is nothing with a hand busy', () => {
  const f = fresh();
  f.want_guard = SHAPE.Mend.guard;
  f.hands[0].phase = 'cut';
  assert.ok(!f.hands_idle, 'a hand in a cut still reads as idle');
  assert.equal(f.stance_guard, 0);
});

test('the stance is nothing while drawing', () => {
  const f = fresh();
  f.want_guard = SHAPE.Mend.guard;
  f.drawing = { t: 0, total: 0.2, dir: 0, dist: 0 };
  assert.ok(f.hands_idle, 'drawing made the hands busy instead of the frame');
  assert.equal(f.stance_guard, 0);
});

test('the damage taken is the damage the printed guard leaves', () => {
  const open = fresh();
  const guarded = fresh();
  guarded.want_guard = SHAPE.Mend.guard;

  const open_hit = cost(open);
  const guarded_hit = cost(guarded);
  assert.ok(open_hit > 0, 'the blow did no damage at all, so nothing was measured');

  // the same blow, and only the guard is different
  assert.equal(guarded.stance_guard, 0.30 * SHAPE.Mend.guard);
  // the guard it prints is the guard the blow met, and the blow met what it says
  assert.equal(guarded.guarding, guarded.stance_guard);
  assert.equal(guarded.guard_from, 'stance');
  const left = open_hit * (1 - guarded.stance_guard);
  // hp() reads at a hundredth of a point, so two rounded reads can disagree by
  // that grain even when the invariant is exact. Measure the invariant unrounded
  // at full precision, and hold the rounded reads to the readout's own grain.
  const exact = (f) => {
    const t = f.tissue.tissues();
    const sum = t.reduce((n, x) => n + Math.min(1, Math.max(0, x.integrity)), 0);
    return (sum / t.length) * 100;
  };
  const open2 = fresh();
  const guarded2 = fresh();
  guarded2.want_guard = SHAPE.Mend.guard;
  const oExact = (f) => { const b = exact(f); blow(f); return b - exact(f); };
  const openExact = oExact(open2), guardedExact = oExact(guarded2);
  assert.ok(Math.abs(guardedExact - openExact * (1 - guarded2.stance_guard)) < 1e-9,
    `the exact damage left the printed guard: ${guardedExact} against ${openExact * (1 - guarded2.stance_guard)}`);
  assert.ok(Math.abs(guarded_hit - left) < 0.011,
    `took ${guarded_hit.toFixed(3)} where the printed guard leaves ${left.toFixed(3)}`);
});

test('the readout names the guard that held the blow: board, wing, stance', () => {
  // the board in a hand is the biggest of the three, and it is not the stance
  const jupiter = new Fighter({ cls: cls('jupiter'), x: 0, facing: 1 });
  const k = jupiter.shield_slot;
  assert.ok(k >= 0, 'jupiter has no board slot to hold');
  jupiter.hold[0] = { slot: k, state: 'held' };
  jupiter.slots[k].on = 'hand';
  blow(jupiter);
  assert.equal(jupiter.guard_from, 'board');
  assert.equal(jupiter.guarding, WEAPONS[jupiter.slots[k].id].guard);

  // a spread wing covers the opening a busy hand leaves, and is never the stance
  const apollo = new Fighter({ cls: cls('apollo'), x: 0, facing: 1 });
  apollo.hands[0].phase = 'cut';
  blow(apollo);
  assert.equal(apollo.guard_from, 'wing');
  assert.ok(apollo.guarding > 0, 'the wing covered nothing, so the label is untested');

  // and the forearm, with no steel and no wing in front of it
  const susanoo = fresh();
  susanoo.want_guard = SHAPE.Mend.guard;
  blow(susanoo);
  assert.equal(susanoo.guard_from, 'stance');
});

test('a busy hand takes the unguarded damage, and the readout says no guard', () => {
  const open = fresh();
  const busy = fresh();
  busy.want_guard = SHAPE.Mend.guard;
  busy.hands[0].phase = 'cut';

  const open_hit = cost(open);
  const busy_hit = cost(busy);
  assert.equal(busy.guarding, 0);
  assert.equal(busy.guard_from, 'none');
  assert.ok(Math.abs(busy_hit - open_hit) < 1e-3,
    `took ${busy_hit.toFixed(3)} where an open body took ${open_hit.toFixed(3)}`);
});
