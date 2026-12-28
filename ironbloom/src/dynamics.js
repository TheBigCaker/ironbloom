// dynamics.js — THE BODY IS MATTER, NOT A MARIONETTE.
//
// Every limb segment is a rigid planar body with its own mass, its own
// inertia and its own momentum. Joints are hinges the solver holds together;
// muscles are torques the driven channels ask for; the floor and the other
// body are contacts the impulses resolve. The grammar — pad, keyboard,
// brains — keeps speaking in the voices it always spoke: it asks a joint for
// a contraction, and the physics answers with the angle the mass actually
// takes. Nothing is posed here. Everything falls, swings, lands and resists.
//
// The plane is the fight's own plane: x the ring axis, y up. The lane (the
// third axis) stays the sidestep's own kinematics — a body sidesteps, it
// does not free-fall across the ring.
//
// The solver is a sequential-impulse rigid-body solver in the planar idiom
// (Featherstone's algebra is what the constraints evaluate; the impulse
// iteration scheme is what keeps them honest): fixed substeps, a fixed
// iteration count, no randomness anywhere — the same match stepped twice
// lands on the same state to the last bit. Determinism is a feature of the
// fight, and the solver may not spend it.

const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);

// Standard anthropometric mass shares (Dempster's segmentation, the same
// table anatomy texts teach): each segment's mass is its share of the whole
// body's. These are the shares the segments are built from — a limb's mass
// is not a tuned number, it is the body's own mass cut at the joints.
export const MASS_SHARE = {
  pelvis: 0.142,
  abdomen: 0.102,      // the lumbar column's share (L1–L5)
  thorax: 0.243,       // the thoracic column's share (T1–T12, with the neck)
  head: 0.081,         // the cervical column carries the skull
  upper_arm: 0.028,
  forearm: 0.016,
  hand: 0.006,
  thigh: 0.105,
  shank: 0.047,
  foot: 0.014,
};

// THE SEGMENT. A rod of the given length, with the rod's inertia about its
// own centre — the honest inertia for a limb whose mass runs down its length
// (I = mL²/12; the parallel-axis work happens in the solver through the
// anchors, where it belongs). A PINNED segment is the world's own stand-in:
// the solver still feels its mass, but no force moves it — that is what a
// body stands on, and what a test pivots from.
export class Segment {
  constructor({ mass, length, x = 0, y = 0, angle = 0, pinned = false }) {
    this.m = mass;
    this.len = length;
    this.I = Math.max(1e-6, (mass * length * length) / 12);
    // centre of mass, planar
    this.x = x; this.y = y; this.a = angle;
    this.vx = 0; this.vy = 0; this.w = 0;
    this.pinned = pinned;
    // accumulators, cleared each substep: forces in units, torque in units·units
    this.fx = 0; this.fy = 0; this.t = 0;
  }

  // a point in the segment's own frame (origin at the centre, x down the rod)
  // read out into the world
  point(lx, ly) {
    const c = Math.cos(this.a), s = Math.sin(this.a);
    return { x: this.x + lx * c - ly * s, y: this.y + lx * s + ly * c };
  }

  // the world velocity of a body-fixed point: v_com + ω × r
  velocityAt(rx, ry) {
    return { x: this.vx - this.w * ry, y: this.vy + this.w * rx };
  }

  applyImpulse(jx, jy, rx, ry) {
    // a pinned segment is the world's own stand-in: no impulse budges it
    if (this.pinned) return;
    this.vx += jx / this.m;
    this.vy += jy / this.m;
    this.w += (rx * jy - ry * jx) / this.I;
  }

  // zero the accumulators — the muscles add their torques afresh every substep
  clearForces() { this.fx = 0; this.fy = 0; this.t = 0; }

  integrateVelocity(g, h) {
    if (this.pinned) { this.vx = 0; this.vy = 0; this.w = 0; return; }
    this.vx += (this.fx / this.m) * h;
    this.vy += (this.fy / this.m - g) * h;
    this.w += (this.t / this.I) * h;
  }

  integratePosition(h) {
    if (this.pinned) return;
    this.x += this.vx * h;
    this.y += this.vy * h;
    this.a += this.w * h;
  }
}

// THE REVOLUTE JOINT. Two anchors — one on the parent, one on the child —
// are held to the same world point by a two-axis velocity constraint, and
// the relative angle is held inside the bone's limit by a one-axis clamp.
// The accumulated impulses are the joint's reaction forces, warm-started
// across the frame's substeps: a standing chain does not re-derive its own
// support eight times a frame.
export class Joint {
  constructor({ parent, child, pLocal, cLocal, min = -Infinity, max = Infinity }) {
    this.parent = parent;
    this.child = child;
    // anchors default to the rod ends: the parent carries the child from its
    // far end, the child hangs from its near end
    this.pLocal = pLocal || { x: parent.len / 2, y: 0 };
    this.cLocal = cLocal || { x: -child.len / 2, y: 0 };
    this.min = min; this.max = max;
    this.px = 0; this.py = 0;   // accumulated point-constraint impulse
    this.limp = 0;              // accumulated limit impulse
    this.r1x = 0; this.r1y = 0; this.r2x = 0; this.r2y = 0;
  }

  // the relative angle the muscles contract against and the limit guards
  phi() { return this.child.a - this.parent.a; }

  // the muscle's torque: +τ on the child, −τ on the parent — the reaction
  // the pull puts on the body is real, which is why a hard cut rocks the
  // shoulder it was thrown from.
  addTorque(tq) {
    this.child.t += tq;
    this.parent.t -= tq;
  }

  // world anchors and their moment arms about each centre of mass
  anchors() {
    const pc = Math.cos(this.parent.a), ps = Math.sin(this.parent.a);
    const cc = Math.cos(this.child.a), cs = Math.sin(this.child.a);
    const r1x = this.pLocal.x * pc - this.pLocal.y * ps;
    const r1y = this.pLocal.x * ps + this.pLocal.y * pc;
    const r2x = this.cLocal.x * cc - this.cLocal.y * cs;
    const r2y = this.cLocal.x * cs + this.cLocal.y * cc;
    return {
      r1x, r1y, r2x, r2y,
      // the anchor separation: the position error the constraint eats
      ex: this.parent.x + r1x - (this.child.x + r2x),
      ey: this.parent.y + r1y - (this.child.y + r2y),
    };
  }

  // the 2×2 effective mass of the point constraint and its velocity bias,
  // computed once per substep before the iterations run
  presolve(bias_rate) {
    const { r1x, r1y, r2x, r2y, ex, ey } = this.anchors();
    this.r1x = r1x; this.r1y = r1y; this.r2x = r2x; this.r2y = r2y;
    const A = this.parent, B = this.child;
    const im = 1 / A.m + 1 / B.m;
    // the standard planar assembly: mass terms on the diagonal, the lever
    // terms coupling the two axes of the impulse
    this.a11 = im + (r1y * r1y) / A.I + (r2y * r2y) / B.I;
    this.a12 = -(r1x * r1y) / A.I - (r2x * r2y) / B.I;
    this.a22 = im + (r1x * r1x) / A.I + (r2x * r2x) / B.I;
    const det = this.a11 * this.a22 - this.a12 * this.a12;
    this.i11 = this.a22 / det; this.i12 = -this.a12 / det; this.i22 = this.a11 / det;
    // the anchor error is a velocity the iterations should also carry: a
    // joint does not snap closed, it drifts closed at the bias rate — a
    // standing chain is held tight by the iterations, not by a teleport
    this.bx = -bias_rate * ex;
    this.by = -bias_rate * ey;
    // warm start from the reaction the joint carried last substep
    A.applyImpulse(-this.px, -this.py, r1x, r1y);
    B.applyImpulse(this.px, this.py, r2x, r2y);
  }

  // one iteration of the point constraint
  solve() {
    const A = this.parent, B = this.child;
    const v1 = A.velocityAt(this.r1x, this.r1y);
    const v2 = B.velocityAt(this.r2x, this.r2y);
    // the relative anchor velocity plus the share of the position error
    const cdotx = v2.x - v1.x + this.bx;
    const cdoty = v2.y - v1.y + this.by;
    const jx = -(this.i11 * cdotx + this.i12 * cdoty);
    const jy = -(this.i12 * cdotx + this.i22 * cdoty);
    A.applyImpulse(-jx, -jy, this.r1x, this.r1y);
    B.applyImpulse(jx, jy, this.r2x, this.r2y);
    this.px += jx; this.py += jy;
  }

  // THE BONE'S LIMIT. Past it, the relative angular velocity is driven back
  // inside by an impulse pair about the joint axis — an elbow stops at
  // straight because the joint says so, not because a servo clamps the angle.
  // The limit only ever pushes back inside; it never holds a joint out.
  solveLimit(bias_rate) {
    if (this.min === -Infinity && this.max === Infinity) return;
    const phi = this.phi();
    let viol = 0, dir = 0;
    if (phi < this.min) { viol = this.min - phi; dir = -1; }
    else if (phi > this.max) { viol = phi - this.max; dir = 1; }
    else { this.limp = 0; return; }
    const A = this.parent, B = this.child;
    const wRel = B.w - A.w;
    const iEff = 1 / A.I + 1 / B.I;
    // the relative angular velocity that walks the violation back out at the
    // bias rate: dir −1 needs the angle rising, dir +1 needs it falling
    const target = -dir * bias_rate * viol;
    let j = (target - wRel) / iEff;
    if (dir * j > 0) return;   // the correction never pushes further out
    A.w -= j / A.I;
    B.w += j / B.I;
    this.limp += j;
  }
}

// A FLOOR CONTACT. One point of one segment against the ground plane y=0.
// The normal impulse stops the penetration and pushes the point back up at
// the bias rate; the friction impulse is held inside μ times the normal
// impulse — the sole grips the floor, it does not skate on it.
export class FloorContact {
  constructor({ seg, lx, ly, mu = 0.86 }) {
    this.seg = seg;
    this.lx = lx; this.ly = ly;
    this.mu = mu;
    this.jn = 0; this.jt = 0;
    this.active = false;
  }

  point() { return this.seg.point(this.lx, this.ly); }

  presolve(bias_rate) {
    const p = this.point();
    this.rX = p.x - this.seg.x;
    this.rY = p.y - this.seg.y;
    // depth: how far the point sits below the plane (0 when it is above it)
    this.depth = Math.max(0, -p.y);
    this.target = bias_rate * this.depth;
    this.active = this.depth > 0 || p.y < 1e-6;
    if (!this.active) return;
    // the tangential effective mass, for a friction impulse that is scaled
    // by the inertia it actually has to move
    const s = this.seg;
    this.kT = 1 / s.m + (this.rX * this.rX) / s.I;
    this.jn = 0; this.jt = 0;
  }

  solve() {
    if (!this.active) return;
    const s = this.seg;
    // normal: the point's upward velocity is held to the bias target, and
    // the accumulated normal impulse never goes negative — the floor pushes,
    // it does not pull
    const vn = s.velocityAt(this.rX, this.rY).y;
    const want = this.target - vn;
    const acc = Math.max(0, this.jn + want);
    const jn = acc - this.jn;
    if (jn !== 0) s.applyImpulse(0, jn, this.rX, this.rY);
    this.jn = acc;
    // friction: opposed to the tangential velocity, clamped by μ·jn —
    // the classic cone, reading the normal impulse that holds the contact
    const vt = s.velocityAt(this.rX, this.rY).x;
    const maxF = this.mu * this.jn;
    const wantT = -vt / this.kT;
    const accT = clamp(this.jt + wantT, -maxF, maxF);
    const jt = accT - this.jt;
    if (jt !== 0) s.applyImpulse(jt, 0, this.rX, this.rY);
    this.jt = accT;
  }

  // the position pass: lift the segment so the contact point sits on the
  // plane, a share of the depth at a time. A place correction, not a
  // velocity — applied after the positions integrate, before the next
  // substep's velocities are read.
  correct(share) {
    const p = this.point();
    const depth = -p.y;
    if (depth <= 0) return;
    this.seg.y += depth * share;
  }
}

// A BODY-TO-BODY CONTACT: the closest capsule pair between two segments of
// two different fighters. The solver keeps them out of each other, and the
// contact reads back the pressure it spent — the pressure the tissue that
// touches pays for, wherever tissue touches tissue.
export class BodyContact {
  constructor({ a, b, radius = 0.09, mu = 0.4 }) {
    this.a = a; this.b = b; this.radius = radius; this.mu = mu;
    this.jn = 0;
    this.pressure = 0;   // normal impulse per second, read by the tissue exchange
    this.active = false;
  }

  // the closest points of the two rods (standard segment-segment closest
  // point, clamped to the ends), in world space
  closestPoints() {
    const A = this.a, B = this.b;
    const p1 = A.point(-A.len / 2, 0), q1 = A.point(A.len / 2, 0);
    const p2 = B.point(-B.len / 2, 0), q2 = B.point(B.len / 2, 0);
    const d1 = { x: q1.x - p1.x, y: q1.y - p1.y };
    const d2 = { x: q2.x - p2.x, y: q2.y - p2.y };
    const r = { x: p1.x - p2.x, y: p1.y - p2.y };
    const aa = d1.x * d1.x + d1.y * d1.y;
    const e = d2.x * d2.x + d2.y * d2.y;
    const f = d2.x * r.x + d2.y * r.y;
    let s, t;
    if (aa <= 1e-9 && e <= 1e-9) { s = 0; t = 0; }
    else if (aa <= 1e-9) { s = 0; t = clamp(f / e, 0, 1); }
    else {
      const c = d1.x * r.x + d1.y * r.y;
      if (e <= 1e-9) { t = 0; s = clamp(-c / aa, 0, 1); }
      else {
        const b = d1.x * d2.x + d1.y * d2.y;
        const den = aa * e - b * b;
        s = den > 1e-9 ? clamp((b * f - c * e) / den, 0, 1) : 0;
        t = (b * s + f) / e;
        if (t < 0) { t = 0; s = clamp(-c / aa, 0, 1); }
        else if (t > 1) { t = 1; s = clamp((b - c) / aa, 0, 1); }
      }
    }
    const c1 = { x: p1.x + d1.x * s, y: p1.y + d1.y * s };
    const c2 = { x: p2.x + d2.x * t, y: p2.y + d2.y * t };
    return { c1, c2 };
  }

  presolve(bias_rate) {
    const { c1, c2 } = this.closestPoints();
    const dx = c2.x - c1.x, dy = c2.y - c1.y;
    const dist = Math.hypot(dx, dy) || 1e-9;
    const sep = dist - 2 * this.radius;
    this.sep = sep;
    this.active = sep < 0;
    if (!this.active) { this.pressure = 0; return; }
    // the normal points from a's surface to b's: along it, a positive
    // relative velocity is the bodies separating
    this.nx = dx / dist; this.ny = dy / dist;
    this.r1x = c1.x - this.a.x; this.r1y = c1.y - this.a.y;
    this.r2x = c2.x - this.b.x; this.r2y = c2.y - this.b.y;
    const A = this.a, B = this.b;
    const im = 1 / A.m + 1 / B.m;
    const rn1 = this.r1x * this.ny - this.r1y * this.nx;
    const rn2 = this.r2x * this.ny - this.r2y * this.nx;
    this.kN = im + (rn1 * rn1) / A.I + (rn2 * rn2) / B.I;
    this.target = bias_rate * (-sep);
    this.jn = 0;
    // the tangential effective mass, for the friction cone
    const tx = -this.ny, ty = this.nx;
    const rt1 = this.r1x * tx - this.r1y * ty;
    const rt2 = this.r2x * tx - this.r2y * ty;
    this.kT = im + (rt1 * rt1) / A.I + (rt2 * rt2) / B.I;
    this.jt = 0;
  }

  // the position pass: push the two segments apart along the normal, split
  // by inverse mass, a share of the depth at a time — a correction of place,
  // not of momentum. A pinned segment is the world's own stand-in and does
  // not move for it.
  correct(share) {
    if (!this.active) return;
    const depth = -this.sep;
    if (depth <= 0) return;
    const A = this.a, B = this.b;
    const imA = A.pinned ? 0 : 1 / A.m, imB = B.pinned ? 0 : 1 / B.m;
    const sum = imA + imB;
    if (sum <= 0) return;
    const wa = imA / sum, wb = imB / sum;
    A.x -= this.nx * depth * share * wa;
    A.y -= this.ny * depth * share * wa;
    B.x += this.nx * depth * share * wb;
    B.y += this.ny * depth * share * wb;
  }

  solve() {
    if (!this.active) return;
    const A = this.a, B = this.b;
    const v1 = A.velocityAt(this.r1x, this.r1y);
    const v2 = B.velocityAt(this.r2x, this.r2y);
    const vn = (v2.x - v1.x) * this.nx + (v2.y - v1.y) * this.ny;
    const want = this.target - vn;
    const acc = Math.max(0, this.jn + want);
    const jn = acc - this.jn;
    if (jn !== 0) {
      A.applyImpulse(-jn * this.nx, -jn * this.ny, this.r1x, this.r1y);
      B.applyImpulse(jn * this.nx, jn * this.ny, this.r2x, this.r2y);
      this.jn = acc;
    }
    // friction along the tangent, inside the cone
    const tx = -this.ny, ty = this.nx;
    const w1 = A.velocityAt(this.r1x, this.r1y);
    const w2 = B.velocityAt(this.r2x, this.r2y);
    const vt = (w2.x - w1.x) * tx + (w2.y - w1.y) * ty;
    const maxF = this.mu * this.jn;
    const wantT = -vt / this.kT;
    const accT = clamp(this.jt + wantT, -maxF, maxF);
    const jt = accT - this.jt;
    if (jt !== 0) {
      A.applyImpulse(-jt * tx, -jt * ty, this.r1x, this.r1y);
      B.applyImpulse(jt * tx, jt * ty, this.r2x, this.r2y);
      this.jt = accT;
    }
  }
}

// THE SOLVER. Fixed substeps, fixed iterations, warm-started joints: the
// numbers that decide the step's cost and its stability are constants, and
// the same frame is the same arithmetic every time it runs.
export const SOLVER = {
  substeps: 8,          // 8 × 1/960 s: the stiffest muscle spring (34 rad/s) sits
                        // far from its stability edge at this substep
  iterations: 8,        // impulse iterations per substep
  bias_rate: 0.18,      // Baumgarte: the share of an error eaten per second
};

export class Dynamics {
  constructor({ gravity = 9.81, substeps = SOLVER.substeps, iterations = SOLVER.iterations, bias_rate = SOLVER.bias_rate } = {}) {
    this.g = gravity;
    this.substeps = substeps;
    this.iterations = iterations;
    this.bias_rate = bias_rate;
    this.segments = [];
    this.joints = [];
    this.floorContacts = [];
    this.bodyContacts = [];   // refreshed by the match: segment-vs-segment between fighters
    this.torques = [];        // { joint, fn } — the muscles, sensed fresh each substep
  }

  add(seg) { this.segments.push(seg); return seg; }

  joint(spec) {
    const j = new Joint(spec);
    this.joints.push(j);
    return j;
  }

  contactFloor(spec) {
    const c = new FloorContact(spec);
    this.floorContacts.push(c);
    return c;
  }

  // a muscle: a torque function over a joint, sensed fresh every substep so
  // the contraction reads the angle it is turning
  muscle(joint, fn) { this.torques.push({ joint, fn }); return this; }

  step(dt) {
    const N = this.substeps, h = dt / N;
    // the frame's warm start starts cold: the accumulators carry one frame
    for (const j of this.joints) { j.px = 0; j.py = 0; j.limp = 0; }
    for (let sub = 0; sub < N; sub++) {
      // 1. the muscles sense and pull; gravity and any applied forces land
      for (const s of this.segments) s.clearForces();
      for (const m of this.torques) {
        const tq = m.fn(h);
        if (tq) m.joint.addTorque(tq);
      }
      for (const s of this.segments) s.integrateVelocity(this.g, h);

      // 2. presolve: anchors, biases, warm starts
      for (const j of this.joints) j.presolve(this.bias_rate);
      for (const c of this.floorContacts) c.presolve(this.bias_rate);
      for (const c of this.bodyContacts) c.presolve(this.bias_rate);

      // 3. iterate: joints hold, limits clamp, contacts push
      for (let it = 0; it < this.iterations; it++) {
        for (const j of this.joints) j.solve();
        for (const j of this.joints) j.solveLimit(this.bias_rate);
        for (const c of this.floorContacts) c.solve();
        for (const c of this.bodyContacts) c.solve();
      }

      // 4. positions carry the velocities the constraints settled
      for (const s of this.segments) s.integratePosition(h);

      // 5. the floor's position pass: the velocity bias alone leaves a body
      // resting at the depth where bias·depth cancels gravity's substep —
      // centimetres of quiet sink. The position pass lifts the contact point
      // the rest of the way (a share of the depth, relaxed across the
      // contacts), which is a correction of place, not of momentum: nothing
      // bounces, nothing pumps, and a sole rests where it stands.
      for (const c of this.floorContacts) c.correct(0.5);
      for (const c of this.bodyContacts) c.correct(0.5);

      // the contact pressure this frame spends, for the tissue that touches
      for (const c of this.bodyContacts) c.pressure += c.jn / h;
    }
    for (const c of this.bodyContacts) c.pressure /= N;
  }
}
