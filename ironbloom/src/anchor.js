// THE BODY IS THE RACK. A weapon is worn at a point on the body, and a hand takes it
// by travelling to that point and closing on what is there. The same point is what a
// hand can take hold of a BODY by: the hip, the shoulder, the back. One table, two
// uses — what hangs there, and what can be grabbed there.
//
// There is no belt and no menu in this file, and no point holds more than one
// weapon: every point is a place, and reaching a place gives you the weapon that
// hangs there. Which place the hand goes to is the direction control's answer — it
// points the hand, and the point nearest that direction is the one it reaches.
//
// Offsets are metres in the body's own frame:
//   f — forward of the pelvis (+f is in front of the body)
//   r — to the body's right (+r is the right side)
//   u — up from the pelvis
// and `grab` is how wide the point is: a hand within that width of it has something
// to close on, whether it is a haft or a haft's owner.

export const ANCHORS = {
  hip_r: {
    label: 'RIGHT HIP', f: 0.05, r: 0.18, u: 0.02, grab: 0.30,
    // the base of the body: the strongest place to hold a person from
    lever: 1.00,
  },
  hip_l: {
    label: 'LEFT HIP', f: 0.02, r: -0.17, u: 0.04, grab: 0.30,
    lever: 0.98,
  },
  back: {
    label: 'BACK', f: -0.20, r: 0.10, u: 0.26, grab: 0.32,
    // a hand behind a body is a hand it can turn out of: the worst grip there is
    lever: 0.82,
  },
  back_l: {
    label: 'LOWER BACK', f: -0.17, r: -0.15, u: 0.42, grab: 0.30,
    lever: 0.88,
  },
  shoulder: {
    label: 'SHOULDER', f: -0.02, r: -0.22, u: 0.48, grab: 0.26,
    // a handle on the posture: the head and the balance come with it
    lever: 1.18,
  },
};

// HOW LONG A HAND TAKES TO GET SOMEWHERE. It is a speed, not a timer: the hand
// travels at REACH.speed and the time falls out of the distance, floored so nothing
// is instant and capped so nothing is a wait.
export const REACH = {
  speed: 2.6,   // m/s
  min: 0.10,    // s
  max: 0.42,    // s
};

// Where each hand rests when it is doing nothing. A hand is not at the point it last
// took something from: it hangs at the side, which is why the hip is a short reach
// and the far shoulder is not.
export const HAND = [
  { f: 0.18, r: 0.18, u: 0.20 },   // the front hand, hanging at the hip
  { f: 0.10, r: -0.18, u: 0.18 },  // the back hand, hanging at the other hip
];

const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);

export function anchor_names() { return Object.keys(ANCHORS); }

export function anchor_of(name) { return ANCHORS[name] || ANCHORS.hip_r; }

// The point in the world. The body's own x is the pelvis, `facing` turns `f`, and
// `lift` is the wings' height. `u` is measured from the pelvis: hip_h of the chassis.
export function world_point(b, name) {
  const a = anchor_of(name);
  const facing = b.facing < 0 ? -1 : 1;
  const py = (b.lift || 0) + (b.hip_h ?? b.body?.hip_h ?? 0.94);
  return { x: b.x + a.f * facing, y: py + a.u };
}

// How far a hand has to travel to a point, in the body's frame — facing cancels
// because both ends are on the same body.
export function reach_distance(hand, name) {
  const h = HAND[hand === 1 ? 1 : 0];
  const a = anchor_of(name);
  return Math.hypot(h.f - a.f, h.r - a.r, h.u - a.u);
}

export function reach_time(hand, name) {
  return clamp(reach_distance(hand, name) / REACH.speed, REACH.min, REACH.max);
}

// WHICH POINT THE HAND IS POINTING AT. The direction control is a vector in the
// body's frame — forward/back and left/right — and the point whose direction from
// the hand best matches it is the one the hand reaches. A centred control has no
// direction to give, so the hand goes to the nearest point instead.
export function point_in_direction(hand, names, dir) {
  const mag = Math.hypot(dir.f || 0, dir.r || 0);
  if (mag < 0.25 || !names.length) {
    return names.slice().sort((x, y) => reach_time(hand, x) - reach_time(hand, y))[0] || null;
  }
  const fx = dir.f / mag, fy = dir.r / mag;
  let best = null, best_s = -Infinity;
  for (const name of names) {
    const p = anchor_of(name);
    // the point's place on the BODY, not its distance from the hand: pointing left
    // is pointing at the left side of the body, not at whatever is nearest the wrist
    const vl = Math.hypot(p.f, p.r) || 1;
    const s = (p.f / vl) * fx + (p.r / vl) * fy;
    if (s > best_s) { best_s = s; best = name; }
  }
  return best;
}

// The point on `other` that this hand lands on: the one nearest the hand, and (when
// the hand is pointed) the one in the direction it is pointed. The hand is the one
// that reached — the point is a point of the hold, not a property of the body.
export function grab_point(me, other, hand = 0, dir = null) {
  const names = other.anchors ? other.anchors() : anchor_names();
  if (!names.length) return { name: null, dist: Infinity };
  const f = me.facing < 0 ? -1 : 1;
  const hy = (me.lift || 0) + (me.hip_h ?? me.body?.hip_h ?? 0.94) + HAND[hand === 1 ? 1 : 0].u;
  const hx = me.x + HAND[hand === 1 ? 1 : 0].f * f;
  // THE DIRECTION IS THE BARE BODY'S OWN. `reach_dir` arrives in world axes —
  // it is the walk axis — and the point table it is scored against is
  // body-local, so a facing-−1 body pressing TOWARD its foe was being read as
  // pressing toward its own back: in a bare pair the far seat always took the
  // back (lever 0.82) while the near seat took the hip (1.00), and the seat
  // decided every hold. For a bare body — whose rack is its own hide — walking
  // toward the foe is pointing forward, whatever way the body faces. The armed
  // grapple keeps its existing mapping on purpose: its holds were calibrated
  // around it, and re-aiming them is a balance decision that belongs with the
  // weapons coming back, not hidden inside this mode. The yaw keeps its sense.
  const local = dir && me.bare ? { f: (dir.f || 0) * f, r: dir.r || 0 } : dir;
  const name = local && (Math.abs(local.f || 0) + Math.abs(local.r || 0)) > 0.25
    ? point_in_direction(hand, names, local)
    : null;
  if (name) {
    const p = world_point(other, name);
    return { name, dist: Math.hypot(p.x - hx, p.y - hy) };
  }
  let best = null, best_d = Infinity;
  for (const n of names) {
    const p = world_point(other, n);
    const d = Math.hypot(p.x - hx, p.y - hy);
    if (d < best_d) { best_d = d; best = n; }
  }
  return { name: best, dist: best_d };
}
