// IRONBLOOM — the control scheme as a mapping. docs/CONTROLS.md is the spec.
//
// Two sticks and ten buttons, no menu. The sticks are postures: each one places the
// ground point of one side of the body, and the body reads them every frame. The
// buttons are events: eight of them are limbs — a hand, an elbow, a knee, a foot, on
// each side — and two are the regalia.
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

// THE PAD. Two sticks and ten buttons: docs/CONTROLS.md is the spec, and every
// number here that the spec calls OPEN is marked OPEN, because an open rule with a
// number in the code is an open rule that has quietly been decided.
export const PAD = {
  dead: 0.14,          // stick dead zone: the middle of a column is a body at rest
  gain: 1.30,          // OPEN — radius gain. |stick|^gain: quiet centre, long rim
  cross: 0.62,         // OPEN — how much of the leading hip the opposite shoulder takes
  yaw_per_hip: 1.60,   // OPEN — hip difference → pelvis yaw
  inward: 0.25,        // a column pulled this far back is a hand travelling to an anchor
  crouch: 0.60,        // OPEN — BOTH columns this far back is the body sitting into its stance
  reach: 0.18,         // s across the shortest anchor gap; far anchors scale off it
  double_tap: 0.16,    // OPEN — the grip release window, and whether it exists (§5.2)
  heel: 0.30,          // OPEN — a side below this share of the load is the free one
  pivot: 0.30,         // OPEN — what a locked heel allows before the knee must bend
  // The ten. The triggers are the hands (the two that are always on something), the
  // bumpers are the feet (press = release), the face buttons are the elbows and the
  // knees, and the two spare buttons are the regalia, in the order the chassis
  // lists them — a pad does not know which titan it is driving. The stick clicks are
  // the brace, because a click is a commitment and not an axis.
  buttons: {
    hand:  { left: 6, right: 7 },    // LT / RT
    foot:  { left: 4, right: 5 },    // LB / RB
    elbow: { left: 3, right: 1 },    // Y / B
    knee:  { left: 2, right: 0 },    // X / A
    trinket: [12, 13],               // d-pad up / down: first and second regalia
    brace: { left: 10, right: 11 },  // L3 / R3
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
// The double tap is OPEN in the spec (§5.2): this class implements the leaning, and
// the window is the number the leaning has to be priced at before it is a rule.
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
export class Rig {
  constructor({ tap = PAD.double_tap } = {}) {
    this.tap = tap;
    this.t = 0;
    this.prev = [];
    this.last_press = [-99, -99];
  }
  read(pad, dt = 1 / 60) {
    this.t += Math.min(0.1, dt > 0 ? dt : 0);
    const ax = (pad && pad.axes) || [];
    // a pad reports "up" as negative: the sticks here are forward-positive
    const l = { x: clamp(ax[0] || 0, -1, 1), y: clamp(-(ax[1] || 0), -1, 1) };
    const r = { x: clamp(ax[2] || 0, -1, 1), y: clamp(-(ax[3] || 0), -1, 1) };
    const btn = (i) => {
      const b = pad && pad.buttons ? pad.buttons[i] : null;
      if (!b) return false;
      return !!(b.pressed || (b.value ?? 0) > 0.5);
    };
    const edge = (i) => btn(i) && !this.prev[i];
    const rel = (i) => !btn(i) && !!this.prev[i];
    const pair = (codes) => [0, 1].map((i) => {
      const c = codes[SIDES[i]];
      return { down: btn(c), pressed: edge(c), released: rel(c) };
    });

    const hands = pair(PAD.buttons.hand);
    const feet = pair(PAD.buttons.foot);
    const elbows = pair(PAD.buttons.elbow);
    const knees = pair(PAD.buttons.knee);
    const brace = pair(PAD.buttons.brace);
    hands.forEach((h, i) => {
      h.double = false;
      if (h.pressed) {
        if (this.t - this.last_press[i] <= this.tap) h.double = true;
        this.last_press[i] = this.t;
      }
    });
    // the regalia are positional: the pad does not know which chassis it is driving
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
    // A SHEATHE IS A BRACE AND A PRESS. The weight goes down, then the hand puts the
    // steel away: no menu, and no button that exists only to open one.
    const sheathe_hand = hands.map((h, i) => h.pressed && brace[i].down);

    const seg = {
      hand: [chain(hands[0].down, elbows[0].down), chain(hands[1].down, elbows[1].down)],
      elbow: [chain(elbows[0].down), chain(elbows[1].down)],
      knee: [chain(knees[0].down, feet[0].down), chain(knees[1].down, feet[1].down)],
      foot: [chain(feet[0].down, knees[0].down), chain(feet[1].down, knees[1].down)],
    };

    this.prev = ((pad && pad.buttons) || []).map((b) => !!(b && (b.pressed || (b.value ?? 0) > 0.5)));
    return {
      sticks, columns: cols, roots: rt, hands, feet, elbows, knees, brace, trinket,
      reach, aim, seg, crouch, sheathe_hand, t: this.t,
    };
  }
}

// THE SAME FLAT OBJECT EVERYTHING ELSE READS. A pad is a way of producing the
// channels, not a different game: the simulation, the keyboard and the brain all
// talk this shape, so nothing downstream has to know where the numbers came from.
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
    seg: read.seg,
    trinket: read.trinket.slice(),
    sheathe_hand: read.sheathe_hand.slice(),
    double: read.hands.map((b) => !!b.double),
    brace: [!!read.brace[0].down, !!read.brace[1].down],
    pad: true,
    lh: !!h(0).pressed, rh: !!h(1).pressed,
    lh_down: !!h(0).down, rh_down: !!h(1).down,
    lf: !!read.feet[0].down, rf: !!read.feet[1].down,
    lk: !!read.knees[0].down, rk: !!read.knees[1].down,
    le: !!read.elbows[0].down, re: !!read.elbows[1].down,
  };
}
