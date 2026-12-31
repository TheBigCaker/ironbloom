// THE PAD LAYER. The control scheme attaches to the body from outside: the grip, the
// sheathe, the regalia, the elbow's cam, the two hinges, the loaded jump and the
// stability ratio live here, and the body keeps being a body.
//
//   import './pad.js';   // once, before any Fighter is built
//
// This is deliberately an adapter rather than a set of methods on Fighter: the pad
// is one way of driving a body (the keyboard and the brain are the other two), and a
// fighter should not carry the plumbing of one of them. What it does to the body is
// small and exact, and every change is behind `pad` — a brain-driven fighter takes
// the original code path and pays nothing.
//
// See docs/CONTROLS.md §5 for the grip, §6 for the sheathe and §7 for the hinges.

import { Fighter } from './body.js';
import { WEAPONS, WORLD } from './config.js';
import { GripLatch, PAD } from './controls.js';

const P = Fighter.prototype;
const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);
const lerp = (a, b, t) => a + (b - a) * t;
// OPEN — how fast a hinge pulls the body back onto the distance it is holding, in
// units/s. The number lives in `PAD` (hinge_pull) beside the pad's other numbers:
// the pad's verbs say "hold", and the rate the body answers with belongs beside
// them. A hinge is a constraint, not a snap, so the body is dragged onto it at a
// finite rate and the refusal is visible instead of a teleport.
const swing = (v, w, target, rate, g, dt) => {
  const k = rate * rate;
  w += (k * (target - v) - 0.9 * rate * w + g) * dt;
  v += w * dt;
  return [v, w];
};

// per-body pad state, created on first use so a brain-built Fighter pays nothing
function pad_state(f) {
  if (!f.pad_grips) {
    f.pad_grips = [new GripLatch(), new GripLatch()];
    f.pad_grip_manual = false;
    f.pad_cam = [1, 1];          // which side of the line each elbow breaks to
    f.pad_push = [0, 0];         // how far each hand is driven out along its column
    f.pad_lock_reach = [null, null];   // the shoulder-to-hand distance a hinge holds
    f.pad_lock_foot = [null, null];    // the hips-to-foot distance a hinge holds
    f.pad_jump = { y: 0, vy: 0, air: false };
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

// SHEATHE: the weapon goes to its own anchor on the body, and the hand has to take
// it there. The press that says so is the same double tap that lets a grip go; a
// hand that was only on the other hand's haft lets go instead of putting anything
// away, because it was holding nothing of its own.
P.pad_sheathe = function (i) {
  if (this.hold[i].state === 'grip') return false;
  return this.start_sheathe(i);
};

// One frame of the pad's two hands: the reach, the arrival, the release.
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
// WHICH SIDE MAY LIFT. A side carrying no more than its half of the load may take
// its foot off the ground; a side carrying more is locked, and the only key that
// frees it is bending that knee — which is why the knee is load-bearing and not a
// decoration. A body standing evenly is free on both sides: it is the weight that
// locks a heel, not the pose.
P.heel_free = function (i) {
  const s = this.stability();
  const share = i === 0 ? s.left : s.right;
  if (share <= 0.5 + 1e-6) return true;
  return this.knees[i] > 0.5;
};
// A foot you are not standing on cannot be pivoted on: the ball takes the weight or
// there is nothing to turn over. This is the other half of the same rule.
P.heel_loaded = function (i) {
  const s = this.stability();
  return (i === 0 ? s.left : s.right) >= PAD.heel;
};

// THE ARM, WITH THE CAM AND THE EXTENSION. The body's own arm solver bends the elbow
// by a fixed amount and adds that bend to the line; the pad takes that one number
// over. A cam flips which side of the line the elbow breaks to, and a held elbow
// straightens the arm out along the column instead of folding it: the hand is driven
// off the stick, and the elbow's relationship to that drive is the whole cut.
//
// The shoulder, the wrist, the alignment and the reach are still the body's own
// formulas — only `bend` changes — so a pad arm is the same arm with one law replaced.
function pad_arm_state(f, orig, i, target, held, dt) {
  const st = f.tissue.arm[i];
  const tgt = Math.atan2(target.y, target.x);
  const before = { shoulder: st.shoulder, elbow: st.elbow, wrist: st.wrist, w_elbow: st.w_elbow, w_wrist: st.w_wrist };
  const out = orig.call(f.tissue, i, target, held, dt);

  const cam = f.pad_cam[i] || 1;
  const push = clamp(f.pad_push[i] || 0, 0, 1);
  // a held elbow is an arm driven out: the bend falls off as the hand goes out along
  // the column, and a released elbow gives the arm back to gravity
  const bend = cam * (held ? lerp(PAD.fold, PAD.extend, Math.max(0.35, push)) : PAD.fold);
  const eff = out.eff ?? 1;
  const tri = f.tissue.muscles.triceps[i].activation;
  const flex = f.tissue.muscles.forearm_flexor[i].activation;
  const el_rate = 24 * (0.3 + 0.7 * tri) * eff;
  const wr_rate = 30 * (0.3 + 0.7 * flex) * eff;

  // the pad's own law for the elbow and the wrist, swinging like the body's
  [st.elbow, st.w_elbow] = swing(st.elbow, before.w_elbow, tgt + bend, el_rate, -4 * Math.cos(before.elbow), dt);
  [st.wrist, st.w_wrist] = swing(st.wrist, before.w_wrist, tgt, wr_rate, -1.5 * Math.cos(before.wrist), dt);
  const align = 1 - clamp(Math.abs(out.wrist - tgt) / 1.2, 0, 1);
  out.aligned = +align.toFixed(3);
  // THE HINGE ON THE ARM: the shoulder keeps its distance from the hand and the arm
  // is still free to rotate about it. The distance is what the two hands together
  // hold; the angle is still the player's.
  const lock = f.pad_lock_reach[i];
  out.reach = lock != null ? lock : 0.72 + 0.28 * align;
  out.dir = { x: Math.cos(out.wrist), y: Math.sin(out.wrist) };
  return out;
}

// WHICH LINE THIS HAND THROWS. On the pad the elbow no longer selects a cut by being
// held: a hand driven out along its column IS the thrust, because a thrust is the arm
// out with the elbow behind it. The rest follow the body's own reading of the aim.
const body_cut_for = P.cut_for;
P.cut_for = function (a, elbow_held, knee_held) {
  if (!a || !a.seg) return body_cut_for.call(this, a, elbow_held, knee_held);
  const i = this.pad_hand || 0;
  if ((a.push ? a.push[i] : 0) > PAD.thrust) return 'thrust';
  if (knee_held) return 'overhead';
  if (a.y < -0.35) return 'low';
  if (a.y > 0.35) return 'rising';
  if (a.x < -0.35) return 'overhead';
  return 'mid';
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
    // the press that says "put it away" is not a cut either
    if (a.sheathe_hand && a.sheathe_hand[i]) return;
    // the side of the body matters to the cut selector, which has no hand index
    this.pad_hand = i;
  }
  return body_press_hand.call(this, i, a, opts);
};

const body_update = P.update;
P.update = function (a, target) {
  const pad = !!(a && a.seg);
  // HEEL-LOCK GATES THE WALK. The body takes any raised foot key as "that foot is
  // wanted", so a locked heel has to be refused before the body sees it: the tap is
  // handed over only on a side that is free to lift. Bending that knee is the key.
  let axes = a;
  if (pad) {
    pad_state(this);
    const free = [this.heel_free(0), this.heel_free(1)];
    if (!free[0] || !free[1]) {
      axes = { ...a };
      if (!free[0]) axes.lf = false;
      if (!free[1]) axes.rf = false;
    }
  }
  // the body reads this inside its own update, before it would put a free hand on
  // the haft; a player's hand only goes there if it was sent. It is set AFTER
  // `pad_state`, because creating the state is what puts the flag at its default.
  this.pad_grip_manual = pad;
  const out = body_update.call(this, axes, target);
  if (!pad) return out;
  pad_state(this);

  // THE ELBOW. The cam is state and the extension is the column, so both are handed
  // to the arm solver rather than written over the arm.
  this.pad_cam = (a.cam || this.pad_cam).slice();
  this.pad_push = (a.push || [0, 0]).slice();
  if (this.tissue && !this.tissue.pad_arm) {
    this.tissue.pad_arm = true;
    const orig = this.tissue.arm_state.bind(this.tissue);
    this.tissue.arm_state = (i, target2, held, dt) => pad_arm_state(this, orig, i, target2, held, dt);
  }

  // THE KNEE IS THE PAD'S, NOT THE FOOT'S. It bends on a hold, and it never raises a
  // foot: a knee held for a crouch must not walk the body.
  //
  // The body's own smoothing has already run on this frame, pulling every knee toward
  // `a.lk` — which the pad never raises, so it has pulled toward zero. This write is
  // therefore the floor under it, and the engage rate is the faster of the two so a
  // held knee reaches the bend instead of settling somewhere between the two laws.
  if (a.knee_hold) {
    for (let i = 0; i < 2; i++) {
      this.knees[i] = lerp(this.knees[i], a.knee_hold[i] ? 1 : 0, a.knee_hold[i] ? 0.9 : 0.32);
    }
  }

  // THE FOOT HELD DOWN. The ball is pressed, the heel and the toes come up, and the
  // body may turn on it: the foot stays put while the hips open over it. A foot that
  // is not carrying the weight has nothing to press, so it is not a pivot.
  for (let i = 0; i < 2; i++) {
    if (!a.foot_hold || !a.foot_hold[i]) continue;
    if (!this.heel_loaded(i)) continue;
    const f = this.feet[i];
    f.planted = true;
    f.lift = 0;
    f.y = 0;
    this.knees[i] = Math.max(this.knees[i], 0.12);   // the ball is pressed, not locked
  }

  // THE HINGE ON THE LEG: the hips keep their distance from the foot and the leg is
  // free to rotate about it. Held is a lock, released is a leg again.
  //
  // The constraint is solved by PULLING the body at a finite rate, never by writing
  // `this.x` from the foot. A plant is a hard write — the hips go where the foot is
  // — and that is exactly what a hinge is not: a hinge holds a distance, so a body
  // shoved away from its foot is dragged back over a few frames and the strain is
  // what the player sees, instead of the body teleporting onto the leg in one frame.
  for (let i = 0; i < 2; i++) {
    const want = !!(a.hinge_leg && a.hinge_leg[i]);
    if (want && this.pad_lock_foot[i] == null) {
      this.pad_lock_foot[i] = this.feet[i].x - this.x;
    } else if (!want) {
      this.pad_lock_foot[i] = null;
    }
    if (this.pad_lock_foot[i] != null) {
      const f = this.feet[i];
      f.planted = true;
      f.lift = 0;
      f.y = 0;
      // where the hips have to be for the distance to hold, and the pull towards it
      const rest = f.x - this.pad_lock_foot[i];
      const err = rest - this.x;
      if (Math.abs(err) > 1e-9) {
        // THE PULL IS REAL MOTION, NOT A WRITE. The body's position is the
        // physique's matter, and a positional write to the root is erased by
        // the leg chain's own solve before the frame ends - the chain reads
        // the displaced root as an error against its servo-held pose and
        // resolves it back (measured, the pull's own step came out the other
        // end as the foot's drift: the body never moved, the distance never
        // closed, and the convergence test stood red from the day the body
        // became matter). The pull is a VELOCITY the chain carries: the root
        // glides toward the rest position, the planted sole's friction
        // anchors the foot, and the strain is what shows.
        //
        // THE PULL RIDES THE SOLE'S OWN CONE. The pull's demand lands on the
        // foot's friction, and the friction is a Coulomb cone: a pull faster
        // than the cone can anchor does not close the distance, it skates
        // the foot after the body (measured, the hinge's 2.4 units/s against
        // a 0.75 units/s cone - the foot slid at the cone's own rate and the
        // rest distance receded with the slide). The pull's rate is the
        // cone the planted sole actually offered and has not spent - the
        // constraint pulls exactly as fast as its anchor can honestly hold.
        const sole = this.physique ? this.physique.soles[i] : null;
        const cone = sole ? (sole[0].coneSum || 0) + (sole[1].coneSum || 0) : 0;
        const spent = sole ? Math.abs((sole[0].spentSum || 0) + (sole[1].spentSum || 0)) : 0;
        const anchorV = Math.max(0, cone - spent) / WORLD.dt;
        const vDes = clamp(err * 30, -PAD.hinge_pull, PAD.hinge_pull);
        const vPull = Math.sign(vDes) * Math.min(Math.abs(vDes), anchorV);
        if (this.physique) this.physique.root.vx += vPull - this.physique.root.vx;
        this.x += vPull * WORLD.dt;
      }
    }
    const hand = !!(a.hinge_hand && a.hinge_hand[i]);
    if (!hand) this.pad_lock_reach[i] = null;
    else if (this.pad_lock_reach[i] == null) {
      this.pad_lock_reach[i] = this.tissue.arm[i].reach;
    }
  }

  // A SHEATHE ON THE PAD: the column at the body, then the double tap. A hand that was
  // only lending weight to the other hand's haft just lets go; a hand holding its own
  // steel puts it away. No menu either way.
  if (a.sheathe_hand) {
    for (let i = 0; i < 2; i++) {
      if (!a.sheathe_hand[i]) continue;
      if (this.hold[i].state === 'grip') this.release_grip(i);
      else this.pad_sheathe(i);
    }
  }
  // the pad's two spare buttons are the two regalia, in the chassis's own order
  if (a.trinket) {
    if (a.trinket[0]) this.use_trinket(0);
    if (a.trinket[1]) this.use_trinket(1);
  }

  this.pad_drive(a);

  // THE JUMP. The legs did the loading; this only spends it. A body with wings is
  // flown, not jumped, and its height is the stroke's — the pad stays out of it.
  const j = this.pad_jump;
  if (a.jump > 0 && !this.wings) {
    j.vy = PAD.jump * a.jump;
    j.air = true;
    this.last_ability = 'jump';
  }
  if (j.air && !this.wings) {
    j.y = Math.max(0, j.y + j.vy * WORLD.dt);
    j.vy -= 9.81 * WORLD.dt;
    this.lift = j.y;               // the body's own height, which is what gets drawn
    if (j.y <= 0) { j.air = false; j.vy = 0; j.y = 0; this.lift = 0; }
  }
  return out;
};
