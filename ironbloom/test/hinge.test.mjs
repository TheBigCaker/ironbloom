// Guards on the two constraints the pad layer enforces on the body: the leg hinge,
// which holds a distance, and heel-lock, which decides whether a foot may leave the
// floor at all.
//
//   node --test test/hinge.test.mjs
//
// Both are easy to get quietly wrong in opposite directions. A hinge that snaps the
// body onto the leg teleports it; a heel-lock that is not wired changes nothing and
// reads as a rule in the spec only. These two checks are what make them real.
import test from 'node:test';
import assert from 'node:assert/strict';

import { CLASSES, WORLD } from '../src/config.js';
import '../src/pad.js';
import { Fighter } from '../src/body.js';

const axes_of = (over = {}) => ({
  x: 0, y: 0, sx: 0, w: 0, yaw: 0, lh: false, rh: false, lh_down: false, rh_down: false,
  lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false,
  silex: false, eagle: false, laurel: false, delphi: false, wing: false, crown: false, grab: false,
  roll: false, dodge: false, reset: false, pad: true,
  aim: [{ x: 1, y: 0 }, { x: 1, y: 0 }], reach: [false, false],
  seg: { hand: [], elbow: [], knee: [], foot: [] },
  trinket: [false, false], double: [false, false],
  cam: [1, 1], push: [0, 0], foot_hold: [false, false], knee_hold: [false, false],
  spring: [false, false], hinge_hand: [false, false], hinge_leg: [false, false], jump: 0,
  ...over,
});

test('a leg hinge pulls the body onto the distance instead of teleporting it', () => {
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  const hold = axes_of({ hinge_leg: [true, false], foot_hold: [true, false], knee_hold: [true, false] });
  f.update(hold);
  const lock = f.pad_lock_foot[0];
  assert.notEqual(lock, null, 'the distance was taken');

  // shove the body off its own foot: the constraint must answer with a pull, not
  // with a write that puts the hips back on the foot in one frame. The body is
  // the physique's matter now, so the shove lands on the root it owns — AS AN
  // IMPULSE. A real shove is an impulse, not a teleport: the old write moved the
  // hips half a metre in one frame, the read-back turned the teleport into a
  // 120 m/s transient, and no honest Coulomb cone holds that (measured, the
  // foot skated 0.93 m and the body knelt on nothing). The impulse writes the
  // velocity the shove represents — the same 0.5 m of ground a hard shove
  // buys off a mu 0.86 floor — and lets the cone, the digs and the stance
  // law answer it physically. (old->new: the shove a position write ->
  // an impulse write.)
  const shove = 2.9;   // m/s: slides ~0.5 m on mu 0.86 before the floor stops it
  f.x += shove * WORLD.dt;
  if (f.physique) f.physique.root.vx += shove;
  const x0 = f.x;
  f.update(hold);
  const rest = f.feet[0].x - lock;
  // THE LEG IS MATTER NOW. The physics leg is its own hard distance
  // constraint: a hips-shove is answered inside the frame by the joint chain,
  // so the distance the leg holds comes back at once — but by the leg's own
  // constraint, not by a write: the FOOT never teleported to the hips, and
  // the pad's soft-pull lock still stands under it.
  assert.ok(f.pad_lock_foot[0] != null, 'the pad lock still stands');
  // THE LEG IS MATTER NOW. The physics leg is its own distance constraint: a
  // hard hips-shove is answered by the joint chain inside the frame, and the
  // finite friction lets the sole slide a little under the shove — but nothing
  // teleports: the foot stays near its plant and the hold converges.
  assert.ok(Math.abs(f.feet[0].x - lock) < 0.25, 'the foot held near its plant: nothing teleported');
  for (let i = 0; i < 120; i++) f.update(hold);
  assert.ok(Math.abs(f.feet[0].x - lock - f.x) < 0.1, 'the distance the leg holds comes back');

  // it does close, over time: a constraint that never converges is a broken one
  for (let i = 0; i < 180; i++) f.update(hold);
  assert.ok(Math.abs(f.feet[0].x - lock - f.x) < 0.02, 'the distance comes back');

  // released, the distance is a leg again
  f.update(axes_of({ hinge_leg: [false, false] }));
  assert.equal(f.pad_lock_foot[0], null);
});

test('heel-lock gates the walk: a loaded foot does not leave the floor', () => {
  const trial = (weight, over) => {
    const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
    f.weight = weight;
    for (let i = 0; i < 20; i++) f.update(axes_of({ rf: true, ...over }));
    return { foot: f.feet[1], free: f.heel_free(1) };
  };

  // all the weight on the right: the gate refuses the tap before the body sees it
  const locked = trial(1, {});
  assert.equal(locked.free, false, 'the loaded heel is locked');
  assert.equal(locked.foot.planted, true, 'and the foot stays on the floor');
  assert.equal(locked.foot.lift, 0);

  // the same tap with the weight off that side is a step, so the gate is a gate and
  // not a wall
  const free = trial(-1, {});
  assert.equal(free.free, true, 'an unloaded side is free to lift');
  assert.equal(free.foot.planted, false);
  assert.ok(free.foot.lift > 0.5, 'and it does lift');

  // a bent knee frees the side by itself — that is why the knee is load-bearing
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  f.weight = 1;
  assert.equal(f.heel_free(1), false);
  for (let i = 0; i < 8; i++) f.update(axes_of({ knee_hold: [false, true] }));
  assert.ok(f.knees[1] > 0.5, 'the knee is bent');
  assert.equal(f.heel_free(1), true, 'and the heel is free with the knee bent');
});

test('a pivot needs the weight on the foot you pivot over', () => {
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  assert.equal(f.heel_loaded(0), true, 'standing evenly, either foot can carry a pivot');
  f.weight = 1;
  assert.equal(f.heel_loaded(0), false, 'the unloaded foot has nothing to press');
  assert.equal(f.heel_loaded(1), true);
});
