// THE WINGS, AS GEOMETRY. A wing is solved from the same clocks the physics
// flies on: the stroke that bought the height, the aura's hang at the top of it,
// and the fold a buffet puts in them. Nothing here is an animation on a timer
// that could drift out of step with the fight — the renderer draws what the body
// is actually doing, the way a blade is drawn to the tip the sim resolved.
//
// The body is planar (x, height) and so are the wings: a beat is symmetric, and
// the only difference between the two is that the near wing leads the stroke and
// the far one follows it.

import { WING } from './config.js';

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));
const lerp = (a, b, t) => a + (b - a) * t;
const ease = (t) => { const u = clamp(t, 0, 1); return u * u * (3 - 2 * u); };

// The wing's bone, in the ring's plane. `a` is the angle above straight back: 0 is
// flat out behind the body, π/2 is straight up, negative is below the shoulder,
// and past −π/2 the wing has crossed the body and points forward.
export function wing_dir(facing, a) {
  return { x: -facing * Math.cos(a), y: Math.sin(a) };
}

// What the wings are doing, in five numbers, from the body's own state.
export function wing_pose(f, lead = 0) {
  const chest = f.parts && f.parts.chest ? f.parts.chest : { x: f.x, y: 0.9 };
  const flying = !!f.wing_line && f.wing_line.phase !== 'idle';

  // the stroke: 0.22 s of drive, then the rest of the beat bringing the wings up
  const since = (f.flap_cd > 0 ? WING.beat - f.flap_cd : 9) + lead;
  const drive = since <= 0 ? 0
    : since < 0.22 ? ease(since / 0.22)
      : Math.max(0, 1 - ease((since - 0.22) / Math.max(0.01, WING.beat - 0.22)));

  // the buffet's clock, read backwards from the cooldown it set: 0 is the moment
  // the wings start to draw back, and the tail is the recovery
  const total = WING.buffet.windup + WING.buffet.extend + WING.buffet.recover + WING.buffet.tail;
  const b = flying ? total - f.wing_cd : total + 1;
  let sweep = 0;   // +1 swung forward and down, −1 drawn back and up
  if (b < total) {
    if (b < WING.buffet.windup) sweep = -ease(b / WING.buffet.windup);
    else if (b < WING.buffet.windup + WING.buffet.extend) {
      sweep = lerp(-1, 1, ease((b - WING.buffet.windup) / WING.buffet.extend));
    } else sweep = 1 - ease((b - WING.buffet.windup - WING.buffet.extend) / WING.buffet.recover);
  }

  // how far out the wings are: folded on the back on the ground, full span in the
  // air, open for the half second a stroke lasts and while a buffet is thrown
  const air = clamp((f.lift || 0) / WING.peak, 0, 1);
  const open = clamp(Math.max(air, f.lift_hold > 0 ? 1 : 0, since < WING.beat ? 1 : 0, flying ? 1 : 0), 0, 1);
  // A wing covers the opening a committed cut leaves. Both hands on a haft is
  // exactly when the near wing should come across the body instead of sitting
  // folded on the back — that is what the 20% guard is worth, drawn.
  const guard = !f.hands_idle && (f.lift || 0) < 0.15 && !flying ? 1 : 0;

  return {
    open, drive, sweep, guard,
    // the span is the wing's own length, a little shorter than the line it swings:
    // the reach includes the sweep, the feathers are what you see
    span: lerp(0.40, 0.74, open) * WING.buffet.reach * (1 - 0.28 * guard),
    // worn at the back of the chest, not held
    shoulder: { x: chest.x - f.facing * 0.15, y: chest.y + 0.19 },
  };
}

// The wing's own chain and its feathers, from a pose. Two bones — arm and hand —
// and the primaries fanning off the hand the way a bird's do.
export function wing_chain(f, pose, side = 1) {
  const facing = f.facing;
  const span = pose.span;
  // folded it stands hard up against the pack; open it lies back along the air;
  // the stroke drives it down, a buffet throws it forward and across, and a
  // guard curls it in front of the flank
  const base = lerp(1.35, 0.50, pose.open);
  const angle = base
    - 1.15 * pose.drive
    - 2.60 * Math.max(0, pose.sweep)
    + 0.35 * Math.max(0, -pose.sweep)
    - 3.40 * pose.guard;

  const S = pose.shoulder;
  const d1 = wing_dir(facing, angle);
  const E = { x: S.x + d1.x * span * 0.40, y: S.y + d1.y * span * 0.40 };
  const a2 = angle + 0.20;
  const d2 = wing_dir(facing, a2);
  const W = { x: E.x + d2.x * span * 0.30, y: E.y + d2.y * span * 0.30 };

  // The feathers have to OVERLAP to read as a wing. A handful of narrow slats
  // spread over a metre and a half of arc is a comb, not a vane; six broad
  // primaries off the hand, three shorter ones off the arm, each as wide as the
  // gap to the next, make one surface with a feathered edge.
  const prim = [];
  for (let k = 0; k < 6; k++) {
    const t = k / 5;
    const a = a2 - 0.06 - 1.55 * t;
    const l = span * (0.46 - 0.13 * t);
    const d = wing_dir(facing, a);
    prim.push({ a: W, b: { x: W.x + d.x * l, y: W.y + d.y * l }, w: span * (0.16 - 0.04 * t) });
  }
  const sec = [];
  for (let k = 0; k < 3; k++) {
    const t = k / 2;
    const a = a2 - 0.34 - 0.90 * t;
    const l = span * (0.32 - 0.08 * t);
    const d = wing_dir(facing, a);
    sec.push({ a: E, b: { x: E.x + d.x * l, y: E.y + d.y * l }, w: span * 0.15 });
  }

  return { side, angle, span, shoulder: S, elbow: E, wrist: W, prim, sec };
}
