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

// THE FULL RACK OF A BODY. Every point a hand can take on another fighter,
// head to foot, both sides. `body` marks the grapple points — the places a
// hold can land, offered on the bare body and the armed one alike; the rest
// of the table (the belt) is where weapons hang. Levers are grappling-honest:
// the hips and the belt line throw, the collar and the shoulder steer the
// posture, a wrist or an ankle is a handle on a limb, the head is control
// that never throws.
export const ANCHORS = {
  // ---- the head and the neck: control, not leverage -----------------------
  skull: {
    label: 'HEAD', f: 0.02, r: 0, u: 0.66, grab: 0.14, body: true,
    // a hand on the head steers the whole spine and throws nothing by
    // itself — control, not leverage (the first pass had it at 0.95 and the
    // head took 43% of all holds; 0.70 is what control is worth)
    lever: 0.70,
  },
  jaw: {
    label: 'JAW', f: 0.10, r: 0, u: 0.60, grab: 0.12, body: true,
    // the chin: the snap-down handle
    lever: 0.65,
  },
  neck: {
    label: 'COLLAR', f: 0.06, r: 0, u: 0.54, grab: 0.16, body: true,
    // the collar tie: the strongest control grip there is
    lever: 1.02,
  },
  trap_r: {
    label: 'TRAPS R', f: -0.02, r: 0.15, u: 0.52, grab: 0.15, body: true,
    lever: 0.96,
  },
  trap_l: {
    label: 'TRAPS L', f: -0.02, r: -0.15, u: 0.52, grab: 0.15, body: true,
    lever: 0.96,
  },
  // ---- the shoulders and the arms: handles on the steering limbs -----------
  shoulder_r: {
    label: 'SHOULDER R', f: -0.02, r: 0.22, u: 0.48, grab: 0.26, body: true,
    lever: 1.18,
  },
  bicep_r: {
    label: 'BICEPS R', f: 0.04, r: 0.24, u: 0.36, grab: 0.14, body: true,
    lever: 0.78,
  },
  bicep_l: {
    label: 'BICEPS L', f: 0.04, r: -0.24, u: 0.36, grab: 0.14, body: true,
    lever: 0.78,
  },
  elbow_r: {
    label: 'ELBOW R', f: 0.10, r: 0.25, u: 0.26, grab: 0.12, body: true,
    lever: 0.72,
  },
  elbow_l: {
    label: 'ELBOW L', f: 0.10, r: -0.25, u: 0.26, grab: 0.12, body: true,
    lever: 0.72,
  },
  fore_r: {
    label: 'FOREARM R', f: 0.14, r: 0.24, u: 0.16, grab: 0.11, body: true,
    lever: 0.62,
  },
  fore_l: {
    label: 'FOREARM L', f: 0.14, r: -0.24, u: 0.16, grab: 0.11, body: true,
    lever: 0.62,
  },
  wrist_r: {
    label: 'WRIST R', f: 0.18, r: 0.24, u: 0.08, grab: 0.10, body: true,
    // a wrist is a handle: it rides and steers an arm, it throws nobody
    lever: 0.55,
  },
  wrist_l: {
    label: 'WRIST L', f: 0.18, r: -0.24, u: 0.08, grab: 0.10, body: true,
    lever: 0.55,
  },
  // ---- the torso: the throw lives between the belt and the chest -----------
  chest: {
    label: 'CHEST', f: 0.16, r: 0, u: 0.44, grab: 0.20, body: true,
    // the sternum tie: chest-to-chest control, the collar-and-elbow post
    lever: 1.02,
  },
  rib_r: {
    label: 'RIBS R', f: 0.08, r: 0.16, u: 0.30, grab: 0.18, body: true,
    lever: 0.92,
  },
  rib_l: {
    label: 'RIBS L', f: 0.08, r: -0.16, u: 0.30, grab: 0.18, body: true,
    lever: 0.92,
  },
  belly: {
    label: 'BELLY', f: 0.14, r: 0, u: 0.20, grab: 0.20, body: true,
    lever: 0.98,
  },
  waist_r: {
    label: 'WAIST R', f: 0.10, r: 0.16, u: 0.12, grab: 0.22, body: true,
    // the belt line: the body lock a hip throw lives on
    lever: 1.06,
  },
  waist_l: {
    label: 'WAIST L', f: 0.10, r: -0.16, u: 0.12, grab: 0.22, body: true,
    lever: 1.06,
  },
  spine: {
    label: 'SPINE', f: -0.22, r: 0, u: 0.30, grab: 0.18, body: true,
    lever: 0.85,
  },
  lumb: {
    label: 'LUMBAR', f: -0.16, r: 0, u: 0.16, grab: 0.20, body: true,
    // a hand on the lumbar owns the hips behind it
    lever: 0.98,
  },
  // ---- the hips and the legs: the base of the body -------------------------
  hip_r: {
    label: 'RIGHT HIP', f: 0.05, r: 0.18, u: 0.02, grab: 0.30, body: true,
    // the base of the body: the strongest place to hold a person from
    lever: 1.00,
  },
  hip_l: {
    label: 'LEFT HIP', f: 0.02, r: -0.17, u: 0.04, grab: 0.30, body: true,
    lever: 0.98,
  },
  glute_r: {
    label: 'GLUTE R', f: -0.10, r: 0.14, u: 0.00, grab: 0.24, body: true,
    lever: 0.94,
  },
  glute_l: {
    label: 'GLUTE L', f: -0.10, r: -0.14, u: 0.00, grab: 0.24, body: true,
    lever: 0.94,
  },
  thigh_r: {
    label: 'THIGH R', f: 0.10, r: 0.14, u: -0.28, grab: 0.22, body: true,
    // the pick: a leg owned is a base gone
    lever: 0.96,
  },
  thigh_l: {
    label: 'THIGH L', f: 0.10, r: -0.14, u: -0.28, grab: 0.22, body: true,
    lever: 0.96,
  },
  thigh_in: {
    label: 'THIGH INNER', f: 0.02, r: 0, u: -0.28, grab: 0.18, body: true,
    lever: 0.90,
  },
  knee_r: {
    label: 'KNEE R', f: 0.08, r: 0.12, u: -0.48, grab: 0.14, body: true,
    lever: 0.80,
  },
  knee_l: {
    label: 'KNEE L', f: 0.08, r: -0.12, u: -0.48, grab: 0.14, body: true,
    lever: 0.80,
  },
  shin_r: {
    label: 'SHIN R', f: 0.06, r: 0.11, u: -0.68, grab: 0.12, body: true,
    lever: 0.62,
  },
  shin_l: {
    label: 'SHIN L', f: 0.06, r: -0.11, u: -0.68, grab: 0.12, body: true,
    lever: 0.62,
  },
  ankle_r: {
    label: 'ANKLE R', f: 0.04, r: 0.10, u: -0.86, grab: 0.11, body: true,
    lever: 0.58,
  },
  ankle_l: {
    label: 'ANKLE L', f: 0.04, r: -0.10, u: -0.86, grab: 0.11, body: true,
    lever: 0.58,
  },
  foot_r: {
    label: 'FOOT R', f: 0.10, r: 0.10, u: -0.92, grab: 0.10, body: true,
    lever: 0.52,
  },
  foot_l: {
    label: 'FOOT L', f: 0.10, r: -0.10, u: -0.92, grab: 0.10, body: true,
    lever: 0.52,
  },
  // ---- the wings: a limb is takeable like any limb -------------------------
  // The wing points exist only on a chassis that wears wings (grab_point asks
  // the body), and a wing taken at its root is a wing that cannot beat — the
  // hold pins the limb the way a wrist hold pins an arm.
  wing_r: {
    label: 'WING R', f: -0.14, r: 0.20, u: 0.50, grab: 0.20, body: true, wing: true,
    // the wing's root: a big lever once taken — the limb stops working
    lever: 0.85,
  },
  wing_l: {
    label: 'WING L', f: -0.14, r: -0.20, u: 0.50, grab: 0.20, body: true, wing: true,
    lever: 0.85,
  },
  // ---- the back: the rack side, behind the body ----------------------------
  back: {
    label: 'BACK', f: -0.20, r: 0.10, u: 0.26, grab: 0.32, body: true,
    // a hand behind a body is a hand it can turn out of: the worst grip there is
    lever: 0.82,
  },
  back_l: {
    label: 'LOWER BACK', f: -0.17, r: -0.15, u: 0.42, grab: 0.30, body: true,
    lever: 0.88,
  },
  shoulder: {
    label: 'SHOULDER', f: -0.02, r: -0.22, u: 0.48, grab: 0.26, body: true,
    // a handle on the posture: the head and the balance come with it
    lever: 1.18,
  },
};

// THE BODY'S OWN GRAPPLE POINTS, bare or armed: the rack is where weapons
// hang, this is where a hold can land.
export function body_anchors() {
  return Object.keys(ANCHORS).filter((n) => ANCHORS[n].body);
}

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
  // THE POINT IS THE MATTER'S OWN. A physics body's points are its segments'
  // points: the physique binds the anchor to the segment the hold actually
  // lands on, so a crouched, tipped or dragged body's points are where its
  // matter put them. (bindAnchor needs ANCHORS, so the binding lives on the
  // physique and is read from here duck-typed.)
  if (b.physique && b.physique.bindAnchor) {
    const bind = b.physique.bindAnchor(name);
    if (bind) return bind.seg.point(bind.local.x, bind.local.y);
  }
  // the points ride the body's LIVE pelvis: a crouched body's belt and jaw
  // are where the crouch put them, not where standing puts them
  const py = (b.lift || 0) + (b.hip_h ?? b.body?.hip_h ?? 0.94) - (b.crouch || 0);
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
  // THE VERTICAL JOINS WHEN THE CONTROL CARRIES IT. A direction with height
  // (a grab pressed up or down) scores the table in three axes; a u-less one —
  // the draw's pointing, which was calibrated in the body's f/r plane — scores
  // exactly as it always did.
  const has_u = Math.abs(dir.u || 0) > 0.01;
  const mag = has_u ? Math.hypot(dir.f || 0, dir.r || 0, dir.u || 0) : Math.hypot(dir.f || 0, dir.r || 0);
  if (mag < 0.25 || !names.length) {
    return names.slice().sort((x, y) => reach_time(hand, x) - reach_time(hand, y))[0] || null;
  }
  const fx = (dir.f || 0) / mag, fy = (dir.r || 0) / mag, fz = (dir.u || 0) / mag;
  let best = null, best_s = -Infinity;
  for (const name of names) {
    const p = anchor_of(name);
    // the point's place on the BODY, not its distance from the hand: pointing left
    // is pointing at the left side of the body, not at whatever is nearest the wrist
    const vl = has_u ? (Math.hypot(p.f, p.r, p.u) || 1) : (Math.hypot(p.f, p.r) || 1);
    const s = (p.f / vl) * fx + (p.r / vl) * fy + (has_u ? (p.u / vl) * fz : 0);
    if (s > best_s) { best_s = s; best = name; }
  }
  return best;
}

// The point on `other` that this hand lands on: the one nearest the hand, and (when
// the hand is pointed) the one in the direction it is pointed. The hand is the one
// that reached — the point is a point of the hold, not a property of the body.
export function grab_point(me, other, hand = 0, dir = null, max = Infinity) {
  // THE HOLD LANDS ON THE BODY, NOT ON THE BELT: the candidates are the body's
  // own grapple points, the full table, on the bare frame and the armed one
  // alike. A weapon on the belt is a thing to draw, not a thing to hold.
  const names = body_anchors();
  if (!names.length) return { name: null, dist: Infinity };
  const f = me.facing < 0 ? -1 : 1;
  // the hand hangs off the body's live pelvis: a crouched body reaches from
  // where its crouch put it
  const hy = (me.lift || 0) + (me.hip_h ?? me.body?.hip_h ?? 0.94) - (me.crouch || 0)
    + HAND[hand === 1 ? 1 : 0].u;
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
  // ONE MAPPING, BOTH MODES. The armed grapple used to keep a seat-quirk
  // mapping (the bare body's corrected one was withheld from it), which is the
  // half-measure the anchor-table pass retires: walking toward the foe is
  // pointing forward on a bare body and on an armed one, and the vertical
  // control now carries too — press down for the belt and the hip, up for the
  // collar and the jaw.
  const local = dir ? { f: (dir.f || 0) * f, r: dir.r || 0, u: dir.u || 0 } : null;
  // THE POINT HAS TO BE TAKEABLE. A direction aim that scores the ankle
  // from standing (out of the arm's reach) used to whiff the whole hold on
  // a point no hand could close on: the direction is scored over the points
  // inside the arm's reach plus their own width, and the hand takes the
  // best of those. Nothing takeable in the pointed direction — the hand
  // lands on the nearest thing that is there, the way a real reach does.
  // the wing points exist only on a body that wears wings
  let takeable = names;
  if (!other.wings) takeable = takeable.filter((nm) => !ANCHORS[nm].wing);
  if (max < Infinity) {
    const in_reach = names.filter((nm) => {
      const p = world_point(other, nm);
      return Math.hypot(p.x - hx, p.y - hy) <= max + ANCHORS[nm].grab;
    });
    if (in_reach.length) takeable = in_reach;
  }
  const name = local && (Math.abs(local.f || 0) + Math.abs(local.r || 0) + Math.abs(local.u || 0)) > 0.25
    ? point_in_direction(hand, takeable, local)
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
