// THE PAD LAYER. The control scheme attaches to the body from outside: the grip, the
// sheathe, the regalia, the stability ratio and the anchor lookup live here, and the
// body keeps being a body.
//
//   import './pad.js';   // once, before any Fighter is built
//
// This is deliberately an adapter rather than a set of methods on Fighter: the pad
// is one way of driving a body (the keyboard and the brain are the other two), and a
// fighter should not carry the plumbing of one of them. What it does to the body is
// small and exact: a grip is earned or not, a brace and a press is a sheathe, and the
// two spare buttons are the chassis's own regalia.
//
// See docs/CONTROLS.md §5 for the grip and §3 for the chain states.

import { Fighter } from './body.js';
import { WEAPONS, WORLD } from './config.js';
import { GripLatch, PAD } from './controls.js';

const P = Fighter.prototype;

// per-body pad state, created on first use so a brain-built Fighter pays nothing
function pad_state(f) {
  if (!f.pad_grips) {
    f.pad_grips = [new GripLatch(), new GripLatch()];
    f.pad_grip_manual = false;
  }
  return f.pad_grips;
}

// WHAT THIS HAND CAN CLOSE ON. The anchors are places on the body, and the only
// thing the body does not already know is how far away each one is. A two-handed
// weapon in the other hand is the haft. The belt is not a grip: an empty hand
// reaching for a sheath already has its own verb, and it is the draw.
//
// The second socket on the same haft — the grip's ORIENTATION — is deliberately not
// here: switching grip orientation is OPEN in the spec (§5.3), and an open rule does
// not get an implementation before it gets a price.
P.grip_anchor = function (hand) {
  pad_state(this);
  const other = 1 - hand;
  const h = this.hold[other];
  if (h.state !== 'held' || h.slot < 0) return null;
  const w = WEAPONS[this.slots[h.slot].id];
  if (!w || !w.two_hand) return null;
  if (this.hold[hand].state === 'grip') return null;   // it is already on it
  return { kind: 'haft', slot: h.slot, dist: 0.25 };
};

// The hand arrives with the press still on it. That is the whole condition.
P.close_grip = function (hand, anchor) {
  if (!anchor || anchor.kind !== 'haft') return false;
  const h = this.hold[1 - hand];
  if (h.state !== 'held' || h.slot !== anchor.slot) return false;
  this.hold[hand].slot = anchor.slot;
  this.hold[hand].state = 'grip';
  this.no_grip = false;
  this.last_ability = 'two_hands';
  return true;
};

// A double tap lets go. The first press of the pair was already a cut: if it has
// landed it stays landed, and the hand comes off anyway. Only a cut still in its
// windup is taken back. The release never depends on catching the cut early.
P.release_grip = function (hand) {
  pad_state(this);
  const h = this.hold[hand];
  if (h.state !== 'grip') return false;
  h.slot = -1;
  h.state = 'free';
  this.no_grip = true;          // told to let go: settle_grip must not undo it
  this.last_ability = 'let_go';
  const cut = this.hands[hand];
  if (cut.phase === 'windup' && !cut.hasHit) {
    cut.phase = 'idle';
    cut.t = 0;
    this.last_ability = 'let_go_cancel';
  }
  return true;
};

// One frame of the pad's two hands: the reach, the arrival, the release. A stick
// pulled in towards the body is a hand travelling to an anchor; a stick driven out is
// a line, and the press stays a cut.
P.pad_drive = function (a) {
  const grips = pad_state(this);
  for (let i = 0; i < 2; i++) {
    const latch = grips[i];
    // the steel left the body (sheathed, thrown, spent): there is nothing to hold
    if (latch.latched && this.hold[i].state !== 'grip') latch.clear();
    const press = !!(i === 0 ? a.lh : a.rh);
    const held = !!(i === 0 ? a.lh_down : a.rh_down);
    const inward = !!(a.reach && a.reach[i]);
    latch.step({ press, held, anchor: inward ? this.grip_anchor(i) : null, dt: WORLD.dt });
    if (latch.event === 'latch') this.close_grip(i, latch.anchor);
    else if (latch.event === 'release') this.release_grip(i);
    else if (latch.event === 'miss') latch.clear();
  }
};

// THE REGALIA, BY POSITION. A pad does not know which titan it is driving, so the
// two trinket buttons are the two regalia in the order the chassis lists them. The
// keyboard's named keys still work beside them.
P.use_trinket = function (i) {
  const id = (this.cls.trinkets || [])[i];
  if (!id) return false;
  if (id === 'pomegranate') {
    if (!this.cls.wall) return false;
    this.want_wall = true;
    return true;
  }
  const fn = {
    yata: 'raise_mirror', magatama: 'use_magatama', silex: 'use_silex', eagle: 'use_eagle',
    laurel: 'use_laurel', delphi: 'use_delphi', crown: 'use_crown',
  }[id];
  return fn ? this[fn]() : false;
};

// PER-SIDE STABILITY. The load each foot carries, as a share of the pair: the side
// under its share is the free one. This is the walk/kick selector, and it is why the
// knee button is load-bearing — a locked heel frees when that knee bends.
P.stability = function () {
  const l = this.load(this.feet[0]);
  const r = this.load(this.feet[1]);
  const sum = l + r;
  if (!(sum > 1e-6)) return { left: 0.5, right: 0.5 };
  return { left: l / sum, right: r / sum };
};
P.heel_free = function (i) {
  const s = this.stability();
  if ((i === 0 ? s.left : s.right) < PAD.heel) return true;
  return this.knees[i] > 0.5 || this.knees[1 - i] > 0.5;
};

// A PAD EARNS ITS GRIP. The body puts a free hand on the haft by itself, which is
// right for a brain and wrong for a player: the hand has to go and get it. The
// release half of this method is unchanged — a grip whose steel has left the body is
// not a grip.
const body_settle_grip = P.settle_grip;
P.settle_grip = function () {
  if (this.pad_grip_manual) {
    if (this.drawing || this.sheathe_t > 0) return;
    const s = this.hold[0].slot;
    if (s < 0) return;
    const other = this.hold[1];
    if (other.state === 'grip' && other.slot !== s) { other.slot = -1; other.state = 'free'; }
    return;
  }
  return body_settle_grip.call(this);
};

const body_press_hand = P.press_hand;
P.press_hand = function (i, a, opts = {}) {
  if (!opts.draw) {
    // a press taking the hand to an anchor is not a cut: same button, and the stick
    // says which of the two it is (pad_drive starts the reach)
    if (a.reach && a.reach[i] && this.grip_anchor(i)) return;
    // the second press of a double tap is a release, never a cut or a draw
    if (a.double && a.double[i]) return;
    // a brace and a press is a sheathe: the hand goes to the belt, not to a line
    if (a.sheathe_hand && a.sheathe_hand[i]) return;
  }
  return body_press_hand.call(this, i, a, opts);
};

const body_update = P.update;
P.update = function (a, target) {
  const pad = !!(a && a.seg);
  // the body reads this inside its own update, before it would put a free hand on
  // the haft; a player's hand only goes there if it was sent
  this.pad_grip_manual = pad;
  const out = body_update.call(this, a, target);
  if (!pad) return out;
  pad_state(this);
  // A SHEATHE ON THE PAD: weight down on that side, then that hand. A hand that was
  // only lending weight to the other hand's haft just lets go; a hand holding its own
  // steel puts it away. No menu either way.
  if (a.sheathe_hand) {
    for (let i = 0; i < 2; i++) {
      if (!a.sheathe_hand[i]) continue;
      if (this.hold[i].state === 'grip') this.release_grip(i);
      else this.start_sheathe(i);
    }
  }
  // the pad's two spare buttons are the two regalia, in the chassis's own order
  if (a.trinket) {
    if (a.trinket[0]) this.use_trinket(0);
    if (a.trinket[1]) this.use_trinket(1);
  }
  this.pad_drive(a);
  return out;
};
