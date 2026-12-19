// IRONBLOOM — the control scheme as a mapping. docs/CONTROLS.md is the spec.
//
// Two sticks and ten buttons, no menu. The sticks are postures: each one places the
// ground point of one side of the body, and the body reads them every frame. The
// buttons are events: eight of them are limbs — a hand, an elbow, a knee, a foot, on
// each side — and two are the regalia. The stick clicks are the regalia; the d-pad
// duplicates the four face buttons, because a thumb that is already there should not
// have to travel.
//
// Nothing here touches the world. A pad snapshot goes in, the body's channels come
// out, and the grammar can therefore be tested without a browser, a renderer or a
// fight. The keyboard produces the same channels through input.js; a brain produces
// them itself. Downstream does not need to know which of the three it is talking to.

import { HANDS } from './config.js';

// THE SPLIT, CORRECTED BEFORE ANY BODY IS BUILT. HANDS shipped with the FRONT hand
// carrying the power (1.05) and the back hand the speed (0.95), against the config's
// own header and against grip_of(), which calls the back hand the power hand. The
// four numbers are corrected here, once, at import time.
// TODO(config): move these into `HANDS` in config.js and delete this block — it is
// a forward fix, not a home for the numbers.
Object.assign(HANDS, {
  lead: { power: 0.95, slow: 0.93 },   // the front hand: guides, quicker, under-powered
  off: { power: 1.05, slow: 1.06 },    // the back hand: drives, heavier, slower
});

export const DRIVEN = 'driven';
export const CARRIED = 'carried';
export const RELEASED = 'released';

// THE PAD. Two sticks and ten buttons. Every number the spec calls OPEN is marked
// OPEN here, because an open rule with a number in the code is an open rule that has
// quietly been decided.
export const PAD = {
  dead: 0.14,          // stick dead zone: the middle of a column is a body at rest
  gain: 1.30,          // OPEN — radius gain. |stick|^gain: quiet centre, long rim
  cross: 0.62,         // OPEN — how much of the leading hip the opposite shoulder takes
  yaw_per_hip: 1.60,   // OPEN — hip difference → pelvis yaw
  inward: 0.25,        // a column pulled this far back is a hand travelling to an anchor
  crouch: 0.60,        // OPEN — BOTH columns this far back is the body sitting into its stance
  reach: 0.18,         // s across the shortest anchor gap; far anchors scale off it
  double_tap: 0.16,    // OPEN — the grip release window, and whether it exists (§5.2)

  // THE THREE TIMES A BUTTON CAN HAVE. A tap and a hold are different verbs on every
  // limb, so the boundary is one number, not eight.
  tap: 0.20,           // OPEN — s a foot press is a tap: the ball comes up, the foot travels
  hold: 0.26,          // OPEN — s past which a press is a hold (the knee bends, the elbow extends)

  // THE ELBOW. `fold` is the arm given to gravity; `extend` is the arm driven out on
  // the line. Both are the bend the arm takes off the aim, in radians: smaller is
  // straighter. The cam flips which side of the line the elbow breaks to.
  fold: 0.34,
  extend: 0.10,
  thrust: 0.55,        // OPEN — a hand driven this far out along its column is a thrust

  // THE JUMP. There is no jump button: there is a drop and a launch. Loading happens
  // while both knees are held, the launch is armed when they come out of the bend,
  // and a foot tap spends it.
  charge: 1.0,         // OPEN — s of loading at full depth that buys a full charge
  launch: 0.35,        // OPEN — s the launch stays armed after the knees come out
  jump: 4.8,           // OPEN — climb a fully loaded pair of legs buys, units/s
  load_min: 0.15,      // OPEN — below this the legs were never loaded: no jump

  heel: 0.30,          // OPEN — a side below this share of the load is the free one
  pivot: 0.30,         // OPEN — what a locked heel allows before the knee must bend
  // The ten. The triggers are the hands (the two that are always on something); the
  // bumpers are the feet, where a TAP takes the ball of the foot up and a HOLD presses
  // it down and pivots on it; the face buttons are the elbows and the knees, with the
  // d-pad beside them for the same four limbs. The stick clicks are the regalia, in
  // the order the chassis lists them — a pad does not know which titan it is driving.
  buttons: {
    hand:  { left: [6], right: [7] },               // LT / RT
    foot:  { left: [4], right: [5] },               // LB / RB
    elbow: { left: [3, 12], right: [1, 15] },       // Y / d-pad up, B / d-pad right
    knee:  { left: [2, 14], right: [0, 13] },       // X / d-pad left, A / d-pad down
    trinket: [10, 11],                              // L3 / R3: first and second regalia
  },
};

const SIDES = ['left', 'right'];
const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);

// THE STICKS ARE PLUMB LINES, NOT AXES. Each one places the ground point of one
// side's hip-to-shoulder line: forward/back is weight, lateral is sway. The gain is
// the OPEN rule in §4.1 — |stick|^gain keeps the middle of a column quiet, because a
// body under a body must not twitch, and still reaches at the rim.
export function stick_gain(x = 0, y = 0, gain = PAD.gain) {
  const r = Math.min(1, Math.hypot(x, y));
  if (r <= PAD.dead) return { x: 0, y: 0, r: 0 };
  const k = Math.pow(r, gain - 1);   // |(x, y)| * k === r^gain, direction kept
  return { x: x * k, y: y * k, r: Math.pow(r, gain) };
}

export function columns(l = {}, r = {}) {
  return {
    left: { ...stick_gain(l.x, l.y), side: -1 },
    right: { ...stick_gain(r.x, r.y), side: 1 },
  };
}

// THE COLUMNS CROSS IN AN X. A hip pushed forward carries the OPPOSITE shoulder with
// it, so the body turns without being told to: yaw is derived and there is no axis
// for it. The pelvis turns with the leading hip, the chest turns against the pelvis,
// and the shoulder line is mostly the other hip's work — hips give as much as they
// take. The trailing hip is the one carrying the load: a hip cannot go forward and
// hold the weight at the same time.
export function roots(cols, cross = PAD.cross) {
  const fwd = (cols.left.y + cols.right.y) / 2;
  const sway = (cols.left.x + cols.right.x) / 2;
  const hip = (cols.right.y - cols.left.y) / 2;
  const pelvis = clamp(hip * PAD.yaw_per_hip, -1, 1);
  return {
    fwd, sway, pelvis,
    chest: clamp(-pelvis * cross, -1, 1),
    load: clamp(-hip * 2, -1, 1),
    shoulders: {
      left: fwd * (1 - cross) + cols.right.y * cross,
      right: fwd * (1 - cross) + cols.left.y * cross,
    },
  };
}

// THREE STATES. Driven by its own button; carried when something further out in the
// chain is working and this segment is keeping up; released when nothing owns it —
// and released means gravity, not a return to a rest pose.
export function chain(driven, carried = false) {
  return driven ? DRIVEN : carried ? CARRIED : RELEASED;
}

// THE GRIP. A press that is still on when the hand arrives is a grip; that is the
// whole machine. `anchor` is what the hand is travelling towards — only the body
// knows how far an anchor is, so it is handed in, and the travel time is scaled off
// it. Letting go of the press before arrival is a miss and the hand falls. Two
// presses inside the window let go — and the release never depends on what the first
// press's cut did: a landed line stays landed, the hand comes off anyway.
//
// The same double tap does the sheathe: a hand that is NOT on someone else's haft,
// holding its own steel, with its column taken to the body, lets the latch hand the
// press back to the body, which moves the weapon to its own anchor. One gesture, and
// which of the two it is depends only on what the hand was holding.
export class GripLatch {
  constructor(tap = PAD.double_tap) {
    this.tap = tap;
    this.state = 'open';       // open | reaching | latched
    this.anchor = null;
    this.rt = 0;               // s into the reach
    this.total = 0;            // s the reach takes, off the anchor's distance
    this.t = 0;                // the latch's own clock, for the double tap
    this.last = -99;
    this.event = null;         // reach | latch | release | miss | null
  }
  get latched() { return this.state === 'latched'; }
  // One frame. `press` is the button's edge, `held` its state, `anchor` what the
  // hand could close on (null: nothing), `dt` the frame.
  step({ press = false, held = false, anchor = null, dt = 0 } = {}) {
    this.event = null;
    this.t += dt;
    if (press) {
      const was = this.state === 'latched';
      // the window is between two presses made WHILE gripped. The press that opened
      // the reach is not half of a double tap: the hand had nothing to let go of yet,
      // and a grip would otherwise be releasable by the very press that made it.
      const twice = was && this.t - this.last <= this.tap;
      if (was) this.last = this.t;
      if (was) {
        if (twice) { this.state = 'open'; this.anchor = null; this.event = 'release'; }
        // a single press on a gripped hand is a cut, not a release: the body does
        // that part, and the latch stays closed
      } else if (this.state === 'open' && anchor) {
        this.state = 'reaching';
        this.anchor = anchor;
        this.rt = 0;
        this.total = PAD.reach * (0.5 + (anchor.dist ?? 0.25));
        this.event = 'reach';
      }
      // no anchor and no grip: the press is a line, and the latch never sees it
    }
    if (this.state === 'reaching') {
      this.rt += dt;
      if (!held) { this.state = 'open'; this.anchor = null; this.event = 'miss'; }
      else if (this.rt >= this.total) { this.state = 'latched'; this.event = 'latch'; }
    }
    return this;
  }
  // the grip left the body (sheathed, thrown, spent): the latch is open again, and
  // it is not a miss
  clear() { this.state = 'open'; this.anchor = null; this.rt = 0; this.event = null; }
}

// THE RIG. One per player. Reads a pad snapshot and produces the eight segments,
// the two columns, and the edges the body's channels are made of.
//
// A button has three readings and the rig keeps all three: the edge (a cam flips, a
// hand presses), the tap (the foot comes up and travels), and the hold (the knee
// bends, the elbow extends). Which one a frame is in is the whole of the timing
// grammar, and it is why no menu is needed to say "put it away" or "jump".
export class Rig {
  constructor({ tap = PAD.double_tap } = {}) {
    this.tap = tap;
    this.t = 0;
    this.prev = [];
    this.last_press = [-99, -99];
    this.cam = [1, 1];          // which side of the line each elbow breaks to
    this.down = [0, 0];         // s each foot has been held
    this.load = 0;              // the legs' charge, 0..1
    this.armed = 0;             // the charge waiting for a foot tap
    this.arm_t = 0;             // s that charge stays armed
    this.knee_down = [0, 0];    // s each knee has been held
  }
  read(pad, dt = 1 / 60) {
    this.t += Math.min(0.1, dt > 0 ? dt : 0);
    const ax = (pad && pad.axes) || [];
    // a pad reports "up" as negative: the sticks here are forward-positive
    const l = { x: clamp(ax[0] || 0, -1, 1), y: clamp(-(ax[1] || 0), -1, 1) };
    const r = { x: clamp(ax[2] || 0, -1, 1), y: clamp(-(ax[3] || 0), -1, 1) };
    const raw = (i) => {
      const b = pad && pad.buttons ? pad.buttons[i] : null;
      if (!b) return false;
      return !!(b.pressed || (b.value ?? 0) > 0.5);
    };
    // a limb may be on a face button or on the d-pad beside it: one limb, two places
    const btn = (codes) => (Array.isArray(codes) ? codes : [codes]).some(raw);
    const edge = (codes) => btn(codes) && !(Array.isArray(codes) ? codes : [codes]).some((c) => this.prev[c]);
    const rel = (codes) => !btn(codes) && (Array.isArray(codes) ? codes : [codes]).some((c) => this.prev[c]);
    const pair = (codes) => [0, 1].map((i) => {
      const c = codes[SIDES[i]];
      return { down: btn(c), pressed: edge(c), released: rel(c) };
    });

    const hands = pair(PAD.buttons.hand);
    const feet = pair(PAD.buttons.foot);
    const elbows = pair(PAD.buttons.elbow);
    const knees = pair(PAD.buttons.knee);
    hands.forEach((h, i) => {
      h.double = false;
      if (h.pressed) {
        if (this.t - this.last_press[i] <= this.tap) h.double = true;
        this.last_press[i] = this.t;
      }
    });
    // THE ELBOW'S CAM. A press does not move the arm, it turns the elbow over: the
    // forearm breaks to the other side of the line and the next cut comes off the
    // other face of the steel. Which side is state, not an axis.
    elbows.forEach((e, i) => { if (e.pressed) this.cam[i] = -this.cam[i]; });
    // THE FOOT. A tap takes the ball of the foot up and the foot travels; a hold
    // presses the foot down, lifts the heel and the toes, and turns the body on the
    // ball — the hip opens in place and the knee may engage or not.
    const ft = [0, 1].map((i) => {
      if (feet[i].down) this.down[i] += dt;
      else this.down[i] = 0;
      return { tap: feet[i].down && this.down[i] <= PAD.tap, hold: feet[i].down && this.down[i] > PAD.tap };
    });
    // THE KNEE. A tap springs it; a hold bends it. The knee is not a foot command:
    // holding a knee must not lift the foot, or a crouch would walk the body.
    const kn = [0, 1].map((i) => {
      if (knees[i].down) this.knee_down[i] += dt;
      else this.knee_down[i] = 0;
      return { spring: knees[i].pressed, hold: knees[i].down && this.knee_down[i] > PAD.hold };
    });
    const trinket = PAD.buttons.trinket.map((c) => edge(c));

    const sticks = [l, r];
    const cols = columns(l, r);
    const rt = roots(cols);
    // THE CROUCH. Both columns pulled behind the hips at once is a body sitting into
    // its own stance — a crouch, and not a menu. One column back is a hand going to
    // an anchor; both is the hips, because a hand cannot do both at the same time.
    const crouch = l.y < -PAD.crouch && r.y < -PAD.crouch;
    // each hand's line comes off its own column: a column driven forward puts that
    // hand through the low line, one pulled back rides up. The inward pull is also
    // how a hand is told to travel to an anchor instead of throwing a line.
    const reach = sticks.map((s) => !crouch && s.y < -PAD.inward);
    const aim = sticks.map((s, i) => ({ x: 1, y: clamp(-s.y, -1, 1), inward: reach[i] }));
    // A SHEATHE IS THE SAME DOUBLE TAP, ON A HAND THAT IS HOLDING ITS OWN STEEL.
    // The column has to be at the body: the weapon goes to its own anchor, and the
    // hand has to take it there.
    const sheathe_hand = hands.map((h, i) => h.double && reach[i]);
    // A HINGE IS TWO SEGMENTS HELD AT ONCE. The distal one keeps the distance and the
    // proximal one may still rotate: the shoulder is pinned off the hand, the hips are
    // pinned off the foot. One rule, both ends of the body.
    const hinge_hand = hands.map((h, i) => h.down && elbows[i].down);
    const hinge_leg = feet.map((f, i) => ft[i].hold && knees[i].down);

    // THE JUMP. Not a button: a drop and a launch. Both knees held is the drop, and
    // its depth is what the legs have to give back; the knees coming out of the bend
    // arms the launch; a foot tap spends it. A body that never dropped has nothing to
    // spring from, so the charge has to be earned before it can be spent.
    const both_held = kn[0].hold && kn[1].hold;
    const both_out = !knees[0].down && !knees[1].down;
    if (both_held) {
      const depth = 0.55 + (crouch ? 0.45 : 0);   // a body that also sits back is loading more
      this.load = Math.min(1, this.load + (dt / PAD.charge) * depth);
    }
    if (this.armed <= 0 && both_out && this.load > PAD.load_min) {
      this.armed = this.load;
      this.arm_t = PAD.launch;
      this.load = 0;
    }
    if (this.armed > 0) {
      this.arm_t -= dt;
      if (this.arm_t <= 0 || both_held) { this.armed = 0; this.load = 0; }
    }
    // the tap that spends the launch: the legs are already loaded, so the foot only
    // has to leave the ground to spend it
    let jump = 0;
    if (this.armed > 0 && (feet[0].pressed || feet[1].pressed)) {
      jump = this.armed; this.armed = 0; this.arm_t = 0;
    }

    const seg = {
      hand: [chain(hands[0].down, elbows[0].down), chain(hands[1].down, elbows[1].down)],
      elbow: [chain(elbows[0].down), chain(elbows[1].down)],
      knee: [chain(knees[0].down, feet[0].down), chain(knees[1].down, feet[1].down)],
      foot: [chain(feet[0].down, knees[0].down), chain(feet[1].down, knees[1].down)],
    };

    this.prev = ((pad && pad.buttons) || []).map((b) => !!(b && (b.pressed || (b.value ?? 0) > 0.5)));
    return {
      sticks, columns: cols, roots: rt, hands, feet, elbows, knees, trinket,
      reach, aim, seg, crouch, sheathe_hand,
      cam: this.cam.slice(),
      foot_tap: ft.map((f) => f.tap),
      foot_hold: ft.map((f) => f.hold),
      knee_hold: kn.map((k) => k.hold),
      spring: kn.map((k) => k.spring),
      hinge_hand, hinge_leg,
      load: this.load, armed: this.armed, jump,
      t: this.t,
    };
  }
}

// THE SAME FLAT OBJECT EVERYTHING ELSE READS. A pad is a way of producing the
// channels, not a different game: the simulation, the keyboard and the brain all
// talk this shape, so nothing downstream has to know where the numbers came from.
//
// TWO CHANNELS ARE DELIBERATELY SILENT. `lk`/`rk` are never raised, because the body
// reads a knee as a foot command (`want = lf || lk`) and a held knee would then lift
// the foot and walk the body out of its own crouch; the pad carries the knee on
// `knee_hold` instead and the body layer writes `knees[]` from it. `lf`/`rf` are the
// TAP only, for the same reason in reverse: a foot held down is planted, not striding.
export function channels(read) {
  const f = read.roots;
  const h = (i) => read.hands[i] || {};
  return {
    x: clamp(f.fwd, -1, 1),
    // both columns back is the crouch; there is no separate vertical axis
    y: read.crouch ? -1 : 0,
    sx: clamp(f.sway, -1, 1),
    w: clamp(f.load, -1, 1),
    yaw: f.chest,
    aim: read.aim.map((a) => ({ x: a.x, y: a.y })),
    reach: read.reach.slice(),
    push: read.sticks.map((s) => s.r),
    seg: read.seg,
    trinket: read.trinket.slice(),
    sheathe_hand: read.sheathe_hand.slice(),
    double: read.hands.map((b) => !!b.double),
    cam: read.cam.slice(),
    foot_hold: read.foot_hold.slice(),
    knee_hold: read.knee_hold.slice(),
    spring: read.spring.slice(),
    hinge_hand: read.hinge_hand.slice(),
    hinge_leg: read.hinge_leg.slice(),
    jump: read.jump,
    pad: true,
    lh: !!h(0).pressed, rh: !!h(1).pressed,
    lh_down: !!h(0).down, rh_down: !!h(1).down,
    lf: !!read.foot_tap[0], rf: !!read.foot_tap[1],
    lk: false, rk: false,
    le: !!read.elbows[0].down, re: !!read.elbows[1].down,
  };
}
