// THE BODY IS THE RACK. A weapon is worn at a point on the body, and a hand takes it
// by travelling to that point and closing on what is there. The same point is what a
// hand can take hold of a BODY by: the hip, the shoulder, the back. One table, two
// uses — what hangs there, and what can be grabbed there.
//
// There is no belt and no menu in this file. A class names the point each of its
// weapons hangs at (`worn`), and the hand that reaches gets whatever is at the point
// it can actually reach. Which point that is comes from the direction control, not
// from a list on screen: push forward and the hand goes to the hip, pull back and it
// goes behind you, and with the stick centred it goes to the nearest point it can
// find.
//
// Offsets are metres in the body's own frame:
//   f — forward of the pelvis (+f is in front of the body)
//   r — to the body's right (+r is the right side)
//   u — up from the pelvis
// and `grab` is how wide the point is: a hand inside that radius has something to
// close on, whether it is a haft or a haft's owner.

export const ANCHORS = {
  hip: {
    label: 'HIP', f: 0.05, r: 0.15, u: 0.02, grab: 0.34,
    // the base of the body: the strongest place to hold a person from
    lever: 1.00,
  },
  back: {
    label: 'BACK', f: -0.20, r: 0.00, u: 0.26, grab: 0.32,
    // a hand behind a body is a hand it can turn out of: the worst grip there is
    lever: 0.82,
  },
  shoulder: {
    label: 'SHOULDER', f: -0.02, r: -0.24, u: 0.58, grab: 0.30,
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

export function anchor_of(name) { return ANCHORS[name] || ANCHORS.hip; }

// The point in the body's own frame.
export function local_point(name) {
  const a = anchor_of(name);
  return { f: a.f, r: a.r, u: a.u };
}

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

// The point on `other` that a hand coming from `me` lands on: the nearest one, by the
// same distance a hand travels. This is the point a grapple takes hold of, so the
// hold is at the hip, the back or the shoulder — never "the body" in general.
export function grab_point(me, other) {
  const names = other.anchors ? other.anchors() : anchor_names();
  let best = null;
  let best_d = Infinity;
  for (const name of names) {
    const p = world_point(other, name);
    const h = world_point(me, 'hip');   // the reaching hand is out in front of the pelvis
    const d = Math.hypot(p.x - h.x, p.y - h.y);
    if (d < best_d) { best_d = d; best = name; }
  }
  return { name: best, dist: best_d };
}
