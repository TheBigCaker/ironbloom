// Guards on the control scheme. docs/CONTROLS.md is the spec.
//
//   node --test test/controls.test.mjs
//
// The grammar is pure, so these are cheap: a pad snapshot in, the body's channels
// out. What is asserted is the part that would go wrong silently — the radius gain
// (a body that twitches at the centre), the crossed columns (a body that turns the
// wrong way), and the grip (a hand that holds a haft nobody closed on it).
import test from 'node:test';
import assert from 'node:assert/strict';

import { CLASSES } from '../src/config.js';
import {
  PAD, Rig, GripLatch, stick_gain, columns, roots, chain, channels,
  DRIVEN, CARRIED, RELEASED,
} from '../src/controls.js';
// the pad layer is what gives a body its grip, its sheathe and its regalia
import '../src/pad.js';
import { Fighter } from '../src/body.js';

const pad_state = () => ({ axes: [0, 0, 0, 0], buttons: Array.from({ length: 16 }, () => ({ pressed: false, value: 0 })) });
const press = (p, i, v = true) => { p.buttons[i] = v ? { pressed: true, value: 1 } : { pressed: false, value: 0 }; };
const axes_of = (over = {}) => ({
  x: 0, y: 0, sx: 0, w: 0, yaw: 0, lh: false, rh: false, lh_down: false, rh_down: false,
  lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false,
  silex: false, eagle: false, laurel: false, delphi: false, wing: false, crown: false, grab: false,
  roll: false, dodge: false, reset: false, pad: true,
  aim: [{ x: 1, y: 0 }, { x: 1, y: 0 }], reach: [false, false],
  seg: { hand: [], elbow: [], knee: [], foot: [] },
  trinket: [false, false], double: [false, false],
  // the pad's own channels: the cam, the held foot, the held knee, the hinges, and
  // the charge the legs have already earned
  cam: [1, 1], push: [0, 0], foot_hold: [false, false], knee_hold: [false, false],
  spring: [false, false], hinge_hand: [false, false], hinge_leg: [false, false], jump: 0,
  ...over,
});

// ---------- the sticks -------------------------------------------------------

test('a stick is quiet at the centre and long at the rim', () => {
  assert.equal(stick_gain(0, 0).r, 0);
  assert.equal(stick_gain(PAD.dead * 0.9, 0).r, 0, 'inside the dead zone the column is at rest');
  const half = stick_gain(0.5, 0);
  assert.ok(half.r < 0.5, 'the gain curve is quiet in the middle');
  assert.ok(half.r > 0.30, 'and still moves there');
  const full = stick_gain(1, 0);
  assert.ok(Math.abs(full.r - 1) < 1e-9);
  assert.ok(full.x > 0.99);
  assert.ok(stick_gain(0, 0.5).y > 0, 'direction is preserved');
});

test('each stick places its own column, and the columns cross', () => {
  const one = columns({ x: 0, y: 0 }, { x: 0, y: 1 });
  assert.equal(one.left.y, 0);
  assert.ok(one.right.y > 0.9);

  // the right hip forward turns the pelvis, turns the chest against it, and carries
  // the LEFT shoulder — that is the X
  const r = roots(one);
  assert.ok(r.pelvis > 0);
  assert.ok(r.chest < 0, 'the chest counter-rotates');
  assert.ok(r.shoulders.left > r.shoulders.right, 'the opposite shoulder leads');
  assert.ok(r.load < 0, 'and the trailing hip is the one carrying the weight');
});

test('a segment is driven, carried or released', () => {
  assert.equal(chain(true), DRIVEN);
  assert.equal(chain(false, true), CARRIED);
  assert.equal(chain(false), RELEASED);
});

// ---------- the grip ---------------------------------------------------------

const ANCHOR = { kind: 'haft', slot: 0, dist: 0.25 };
// advance the latch and hand back the first event it raised: a step after the
// arrival clears the event, so reading it after a fixed number of frames would be
// asking about the frame after the thing happened
const spin = (g, s, held = true, n = 40, dt = 1 / 120) => {
  for (let i = 0; i < n; i++) {
    g.step({ press: false, held, anchor: s, dt });
    if (g.event) return g.event;
  }
  return g.event;
};

test('a press that is still on when the hand arrives is a grip', () => {
  const g = new GripLatch();
  g.step({ press: true, held: true, anchor: ANCHOR, dt: 0 });
  assert.equal(g.event, 'reach');
  assert.equal(g.state, 'reaching');
  assert.equal(spin(g, ANCHOR, true, 10, 1 / 60), 'latch');   // past the 0.135 s a haft costs
  assert.equal(g.state, 'latched');
});

test('letting go of the press before the hand arrives is a miss, not a grip', () => {
  const g = new GripLatch();
  g.step({ press: true, held: true, anchor: ANCHOR, dt: 0 });
  g.step({ press: false, held: false, anchor: ANCHOR, dt: 1 / 60 });
  assert.equal(g.event, 'miss');
  assert.equal(g.state, 'open');
  assert.equal(g.latched, false);
});

test('a press with nothing to close on is a line, and the latch never sees it', () => {
  const g = new GripLatch();
  g.step({ press: true, held: true, anchor: null, dt: 0 });
  assert.equal(g.event, null);
  assert.equal(g.state, 'open');
});

test('a double tap lets go, and a single press does not', () => {
  const g = new GripLatch();
  g.step({ press: true, held: true, anchor: ANCHOR, dt: 0 });
  spin(g, ANCHOR, true, 40);
  assert.equal(g.state, 'latched');

  // a single press on a gripped hand is a cut: the latch stays closed
  g.step({ press: true, held: true, anchor: ANCHOR, dt: 0 });
  assert.equal(g.event, null);
  assert.equal(g.state, 'latched');

  // the second press inside the window lets go
  spin(g, ANCHOR, true, 8);
  g.step({ press: true, held: true, anchor: ANCHOR, dt: 0 });
  assert.equal(g.event, 'release');
  assert.equal(g.state, 'open');
});

test('presses further apart than the window are two cuts, not a release', () => {
  const g = new GripLatch(0.12);
  g.step({ press: true, held: true, anchor: ANCHOR, dt: 0 });
  spin(g, ANCHOR, true, 10, 1 / 60);
  assert.equal(g.state, 'latched');
  g.step({ press: true, held: true, anchor: ANCHOR, dt: 0 });   // a cut
  spin(g, ANCHOR, true, 12, 1 / 60);                            // 0.2 s > the window
  g.step({ press: true, held: true, anchor: ANCHOR, dt: 0 });   // another cut
  assert.equal(g.event, null);
  assert.equal(g.state, 'latched', 'the grip is still on the haft');
});

// ---------- the rig ----------------------------------------------------------

test('the rig turns two sticks and ten buttons into the eight segments', () => {
  const rig = new Rig();
  const p = pad_state();
  p.axes[1] = -1;                      // left stick fully forward
  press(p, PAD.buttons.hand.right[0]);    // RT: the back hand
  press(p, PAD.buttons.knee.left[0]);     // X: the left knee
  press(p, PAD.buttons.trinket[0]);       // L3: the first regalia
  const r = rig.read(p, 1 / 60);

  assert.ok(r.columns.left.y > 0.9, 'the left column is where the left stick is');
  assert.equal(r.columns.right.y, 0, 'and the other stick moved nothing');
  assert.ok(Math.abs(r.roots.fwd - 0.5) < 1e-9, 'the body goes where the mean of the two hips goes');
  assert.equal(r.hands[1].down, true);
  assert.equal(r.hands[1].pressed, true);
  assert.equal(r.hands[0].down, false);
  assert.equal(r.seg.knee[0], DRIVEN);
  assert.equal(r.seg.foot[0], CARRIED, 'the foot is carried by the knee, not driven');
  assert.equal(r.seg.foot[1], RELEASED);
  assert.deepEqual(r.trinket, [true, false]);
  assert.equal(r.reach[0], false, 'a column driven forward is a line, not a reach');

  // and pulling that column back is how the same hand is told to go to an anchor
  p.axes[1] = 1;
  const back = rig.read(p, 1 / 60);
  assert.equal(back.reach[0], true);
  assert.ok(back.aim[0].inward);

  // and it is one flat object for the body
  const ch = channels(r);
  assert.equal(ch.rh, true);
  assert.equal(ch.rh_down, true);
  assert.equal(ch.seg, r.seg);
  assert.equal(ch.trinket[0], true);
});

test('edges are edges: a held button does not fire twice', () => {
  const rig = new Rig();
  const p = pad_state();
  press(p, PAD.buttons.trinket[1]);
  assert.equal(rig.read(p, 1 / 60).trinket[1], true);
  assert.equal(rig.read(p, 1 / 60).trinket[1], false);
});

test('two quick presses of a hand button are a double tap', () => {
  const rig = new Rig();
  const p = pad_state();
  press(p, PAD.buttons.hand.left[0]);
  assert.equal(rig.read(p, 1 / 60).hands[0].double, false);
  press(p, PAD.buttons.hand.left[0], false);
  rig.read(p, 1 / 60);
  press(p, PAD.buttons.hand.left[0]);
  assert.equal(rig.read(p, 1 / 60).hands[0].double, true);
});

test('the four limbs also sit on the d-pad, beside the face buttons', () => {
  const rig = new Rig();
  const p = pad_state();
  press(p, 12);                          // d-pad up is the left elbow
  press(p, 13);                          // d-pad down is the right knee
  const r = rig.read(p, 1 / 60);
  assert.equal(r.elbows[0].down, true);
  assert.equal(r.knees[1].down, true);
  assert.equal(r.seg.elbow[0], DRIVEN);
  assert.equal(r.seg.knee[1], DRIVEN);
  // and the face buttons say exactly the same thing
  const q = pad_state();
  press(q, PAD.buttons.elbow.left[0]);
  press(q, PAD.buttons.knee.right[0]);
  const s = rig.read(q, 1 / 60);
  assert.equal(s.elbows[0].down, r.elbows[0].down);
  assert.equal(s.knees[1].down, r.knees[1].down);
});

test('a foot tap lifts the foot; a foot held down is planted and pivots', () => {
  const rig = new Rig();
  const p = pad_state();
  press(p, PAD.buttons.foot.left[0]);
  assert.equal(channels(rig.read(p, 1 / 60)).lf, true, 'the ball comes up and the foot travels');
  let r = null;
  for (let i = 0; i < 24; i++) r = rig.read(p, 1 / 60);   // 0.4 s > PAD.tap
  const ch = channels(r);
  assert.equal(ch.lf, false, 'held, the foot is not a step');
  assert.equal(ch.foot_hold[0], true, 'it is a press on the ball');
});

test('a knee bends on a hold, and a knee is never a foot command', () => {
  const rig = new Rig();
  const p = pad_state();
  press(p, PAD.buttons.knee.left[0]);
  let r = null;
  for (let i = 0; i < 24; i++) r = rig.read(p, 1 / 60);
  const ch = channels(r);
  assert.equal(ch.knee_hold[0], true);
  assert.equal(ch.lf, false, 'a held knee must not lift the foot and walk the body');
  assert.equal(ch.lk, false, 'and it is not sent as one either');

  // the body takes the knee from the pad's own channel
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  for (let i = 0; i < 20; i++) f.update(axes_of({ knee_hold: [true, false] }));
  assert.ok(f.knees[0] > 0.8, 'the knee is bent');
  assert.equal(f.feet[0].planted, true, 'and the foot is still on the ground');
});

test('a press on the elbow turns the cam over', () => {
  const rig = new Rig();
  const p = pad_state();
  assert.equal(rig.read(p, 1 / 60).cam[0], 1);
  press(p, PAD.buttons.elbow.left[0]);
  assert.equal(rig.read(p, 1 / 60).cam[0], -1, 'the elbow breaks to the other side of the line');
  press(p, PAD.buttons.elbow.left[0], false);
  rig.read(p, 1 / 60);
  press(p, PAD.buttons.elbow.left[0]);
  assert.equal(rig.read(p, 1 / 60).cam[0], 1, 'and back again');
});

test('two limbs held at once is a hinge, and it keeps the distance', () => {
  const rig = new Rig();
  const p = pad_state();
  press(p, PAD.buttons.hand.left[0]);
  press(p, PAD.buttons.elbow.left[0]);
  assert.equal(rig.read(p, 1 / 60).hinge_hand[0], true, 'the shoulder is pinned off the hand');

  const q = pad_state();
  press(q, PAD.buttons.knee.left[0]);
  press(q, PAD.buttons.foot.left[0]);
  let r = null;
  for (let i = 0; i < 24; i++) r = rig.read(q, 1 / 60);
  assert.equal(r.hinge_leg[0], true, 'and the hips are pinned off the foot');

  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  f.update(axes_of({ hinge_leg: [true, false], knee_hold: [true, false], foot_hold: [true, false] }));
  assert.notEqual(f.pad_lock_foot[0], null, 'the distance was taken');
  f.update(axes_of({ hinge_leg: [false, false] }));
  assert.equal(f.pad_lock_foot[0], null, 'and given back when the limb is released');
});

test('a jump is a drop and a launch, and it has to be earned', () => {
  const rig = new Rig();
  const p = pad_state();
  press(p, PAD.buttons.knee.left[0]);
  press(p, PAD.buttons.knee.right[0]);
  for (let i = 0; i < 80; i++) rig.read(p, 1 / 60);      // both knees held: the drop
  press(p, PAD.buttons.knee.left[0], false);
  press(p, PAD.buttons.knee.right[0], false);
  const armed = rig.read(p, 1 / 60);
  assert.ok(armed.armed > 0, 'the knees coming out of the bend arms the launch');
  press(p, PAD.buttons.foot.left[0]);
  const out = rig.read(p, 1 / 60);
  assert.ok(out.jump > 0, 'and a foot tap spends it');
  assert.equal(channels(out).jump, out.jump);

  // nothing loaded, nothing to spend
  const cold = new Rig();
  const q = pad_state();
  press(q, PAD.buttons.foot.left[0]);
  assert.equal(cold.read(q, 1 / 60).jump, 0);
});

test('a hand driven out along its column is a thrust', () => {
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  f.pad_hand = 0;
  const seg = { hand: [], elbow: [], knee: [], foot: [] };
  assert.equal(f.cut_for(axes_of({ push: [0.9, 0], seg }), false, false), 'thrust');
  assert.equal(f.cut_for(axes_of({ push: [0, 0], seg }), false, false), 'mid');
  assert.equal(f.cut_for(axes_of({ push: [0, 0], y: -0.8, seg }), false, false), 'low');
  // a brain has no column and no segments, so it keeps the body's own reading
  assert.equal(f.cut_for({ x: 0, y: 0 }, true, false), 'thrust');
});

// ---------- the body ---------------------------------------------------------

const two_handed = () => {
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  const slot = f.slots.findIndex((s) => s.id === 'kusanagi');
  f.hold[0] = { slot, state: 'held' };
  f.slots[slot].on = 'hand';
  return f;
};

test('a grip closed on the haft makes the back hand the power hand', () => {
  const f = two_handed();
  const anchor = f.grip_anchor(1);
  assert.ok(anchor && anchor.kind === 'haft');
  assert.equal(f.hands_on(f.hold[0].slot), 1);
  assert.equal(f.close_grip(1, anchor), true);
  assert.equal(f.hold[1].state, 'grip');
  assert.equal(f.hands_on(f.hold[0].slot), 2);
  assert.equal(f.grip_of(f.hold[0].slot).power, 1, 'two hands on one lever');
});

test('letting go of a grip costs the cut its power hand, and does not come back on its own', () => {
  const f = two_handed();
  f.close_grip(1, f.grip_anchor(1));
  assert.equal(f.release_grip(1), true);
  assert.equal(f.hold[1].state, 'free');
  assert.equal(f.no_grip, true, 'a hand told to let go stays off');
  assert.ok(f.grip_of(f.hold[0].slot).power < 0.9, 'the steering hand alone');
  // the body's own settle must not put it back: the hand was told
  f.grip_manual = false;
  f.settle_grip();
  assert.equal(f.hold[1].state, 'free');
});

test('the pad holds a grip through arrival, and a double tap lets go', () => {
  const f = two_handed();
  const seg = { hand: [], elbow: [], knee: [], foot: [] };
  // press, with the column pulled in: the hand travels to the haft
  f.update(axes_of({ rh: true, rh_down: true, reach: [false, true], seg }));
  assert.equal(f.hold[1].state, 'free', 'not there yet');
  for (let i = 0; i < 30; i++) f.update(axes_of({ rh_down: true, reach: [false, true], seg }));
  assert.equal(f.hold[1].state, 'grip');

  // a single press is a cut, and the grip survives it
  f.update(axes_of({ rh: true, rh_down: true, seg }));
  assert.equal(f.hold[1].state, 'grip');
  // a quick pair, and the hand comes off
  for (let i = 0; i < 6; i++) f.update(axes_of({ rh_down: true, seg }));
  f.update(axes_of({ rh: true, rh_down: true, double: [false, true], seg }));
  assert.equal(f.hold[1].state, 'free');
});

test('heel-lock frees the side that is not carrying the load', () => {
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  const s = f.stability();
  assert.ok(Math.abs(s.left + s.right - 1) < 1e-9);
  f.weight = 1;                                  // all the weight on the right
  assert.equal(f.heel_free(0), true, 'the unloaded side is free');
  assert.equal(f.heel_free(1), false, 'the loaded heel is locked');
  f.knees[1] = 1;                                // and the knee is the key
  assert.equal(f.heel_free(1), true);
});

test('both columns back is a crouch, and neither hand is reaching', () => {
  const rig = new Rig();
  const p = pad_state();
  p.axes[1] = 1;                       // both sticks pulled back
  p.axes[3] = 1;
  const r = rig.read(p, 1 / 60);
  assert.equal(r.crouch, true);
  assert.deepEqual(r.reach, [false, false], 'a crouch is the hips, not two reaches');
  assert.equal(channels(r).y, -1);
});

test('the sheathe is the double tap, on a hand whose column is at the body', () => {
  const rig = new Rig();
  const p = pad_state();
  p.axes[3] = 1;                        // the right column taken in to the body
  press(p, PAD.buttons.hand.right[0]);
  assert.equal(rig.read(p, 1 / 60).sheathe_hand[1], false, 'one press is a line');
  press(p, PAD.buttons.hand.right[0], false);
  rig.read(p, 1 / 60);
  press(p, PAD.buttons.hand.right[0]);
  const r = rig.read(p, 1 / 60);
  assert.equal(r.hands[1].double, true);
  assert.equal(r.sheathe_hand[1], true);
  assert.equal(channels(r).sheathe_hand[1], true);

  // the same double tap with the column driven OUT takes the hand nowhere: the
  // weapon goes to an anchor the hand has to reach, so the hand has to be at it
  const q = pad_state();
  q.axes[3] = -1;
  press(q, PAD.buttons.hand.right[0]);
  rig.read(q, 1 / 60);
  press(q, PAD.buttons.hand.right[0], false);
  rig.read(q, 1 / 60);
  press(q, PAD.buttons.hand.right[0]);
  assert.equal(rig.read(q, 1 / 60).sheathe_hand[1], false);

  const seg = { hand: [], elbow: [], knee: [], foot: [] };
  const f = two_handed();
  f.close_grip(1, f.grip_anchor(1));
  f.update(axes_of({ sheathe_hand: [false, true], rh: true, rh_down: true, seg }));
  assert.equal(f.hold[1].state, 'free', 'the hand came off the haft');
  assert.equal(f.sheathe_t, 0, 'and it put nothing away: it was holding nothing of its own');

  const g = two_handed();
  g.update(axes_of({ sheathe_hand: [true, false], lh: true, lh_down: true, seg }));
  assert.ok(g.sheathe_t > 0, 'the hand holding its own steel takes it to its anchor');
});

test('a landed first press still lets the grip go', () => {
  const f = two_handed();
  f.close_grip(1, f.grip_anchor(1));
  // the line has been thrown and has landed: the release must not depend on catching
  // it inside its windup
  f.hands[1].phase = 'recover';
  f.hands[1].hasHit = true;
  assert.equal(f.release_grip(1), true);
  assert.equal(f.hold[1].state, 'free');
  assert.equal(f.hands[1].hasHit, true, 'a landed cut stays landed');
  assert.equal(f.hands[1].phase, 'recover', 'and is not taken back');
});

test('the two trinket buttons are the chassis own regalia, in order', () => {
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
  assert.deepEqual(f.cls.trinkets, ['yata', 'magatama']);
  assert.equal(f.use_trinket(0), true);
  assert.ok(f.reflect > 0, 'the first press is the mirror');
});
