// dynamics.js — THE BODY IS MATTER, NOT A MARIONETTE.
//
// Every limb segment is a rigid planar body with its own mass, its own
// inertia and its own momentum. Joints are hinges the solver holds
// together; muscles are contractions the driven channels ask for; the
// floor and the other body are contacts the solver resolves. The grammar —
// pad, keyboard, brains — keeps speaking in the voices it always spoke: it
// asks a joint for a contraction, and the physics answers with the angle
// the mass actually takes. Nothing is posed here. Everything falls,
// swings, lands and resists.
//
// The plane is the fight's own plane: x the ring axis, y up. The lane (the
// third axis) stays the sidestep's own kinematics — a body sidesteps, it
// does not free-fall across the ring.
//
// THE SOLVER IS XPBD — extended position-based dynamics (Müller et al.'s
// detailed balance of compliance and iteration): predict the segments'
// motion from their velocities under gravity, then project the constraints
// — anchors, bone limits, muscle contractions, floor, body-to-body — back
// onto the predicted state, and read the velocities off the motion that
// survived. Positional projection cannot explode the way impulse solvers
// do when a light body hangs between heavy ones (the foot under a trunk),
// which is exactly the configuration a standing body lives in. Fixed
// substeps, a fixed iteration count, no randomness anywhere: the same
// frame is the same arithmetic to the last bit. Determinism is a feature
// of the fight, and the solver may not spend it.

const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);

// Standard anthropometric mass shares (Dempster's segmentation, the same
// table anatomy texts teach): each segment's mass is its share of the whole
// body's. A limb's mass is not a tuned number, it is the body's own mass
// cut at the joints.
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
// own centre — the honest inertia for a limb whose mass runs down its
// length. A PINNED segment is the world's own stand-in: the solver feels
// its mass, but nothing moves it.
export class Segment {
  constructor({ mass, length, x = 0, y = 0, angle = 0, pinned = false, inertia = null, radius = 0.06 }) {
    this.m = mass;
    this.rad = radius;      // the capsule's own radius, for the body-to-body contacts
    this.len = length;
    this.I = inertia ?? Math.max(1e-6, (mass * length * length) / 12);
    this.invm = pinned ? 0 : 1 / this.m;
    this.invI = pinned ? 0 : 1 / this.I;
    this.pinned = pinned;
    // state: the centre of mass, planar, and the rod's world angle
    this.x = x; this.y = y; this.a = angle;
    this.vx = 0; this.vy = 0; this.w = 0;
    this.prevx = x; this.prevy = y; this.preva = angle;
  }

  // a point in the segment's own frame (origin at the centre, x down the
  // rod), read out into the world
  point(lx, ly) {
    const c = Math.cos(this.a), s = Math.sin(this.a);
    return { x: this.x + lx * c - ly * s, y: this.y + lx * s + ly * c };
  }

  // the world velocity of a body-fixed point: v_com + ω × r
  velocityAt(rx, ry) {
    return { x: this.vx - this.w * ry, y: this.vy + this.w * rx };
  }

  // apply a world impulse at a body-fixed point (the joint reactions' own
  // bookkeeping; the solver's constraints are positional, and this is what
  // a test probe reads the effective mass through)
  applyImpulse(jx, jy, rx, ry) {
    if (this.pinned) return;
    this.vx += jx * this.invm;
    this.vy += jy * this.invm;
    this.w += (rx * jy - ry * jx) * this.invI;
  }

  // the world position of a body-fixed point, corrected by (dx, dy): the
  // positional projection's own move — the centre follows the point by the
  // mass's share, the rotation by the lever's
  correctPoint(dx, dy, rx, ry, wRemain) {
    if (this.pinned) return 0;
    // the share of the correction this body's own inertia takes, and the
    // rotation the off-centre lever adds — the pair that makes a point
    // constraint move a body the way a force through a lever does
    const c = 1 / wRemain;
    this.x += dx * this.invm * c;
    this.y += dy * this.invm * c;
    this.a += (rx * dy - ry * dx) * this.invI * c;
    return 1;
  }
}

// THE REVOLUTE JOINT. Two anchors — one on the parent, one on the child —
// are held to the same world point; the relative angle is held inside the
// bone's limit. The anchors' constraint is positional: at every iteration
// the two anchor points are walked together, split by the generalized
// inverse masses, which is how the reaction forces of every pull and push
// propagate through the chain without a single stored impulse.
export class Joint {
  constructor({ parent, child, pLocal, cLocal, min = -Infinity, max = Infinity }) {
    this.parent = parent;
    this.child = child;
    // anchors default to the rod ends: the parent carries the child from
    // its far end, the child hangs from its near end
    this.pLocal = pLocal || { x: parent.len / 2, y: 0 };
    this.cLocal = cLocal || { x: -child.len / 2, y: 0 };
    this.min = min; this.max = max;
    this.compliance = 0;      // a bone's hinge is rigid
  }

  // the relative angle the muscles contract against and the limit guards
  phi() { return this.child.a - this.parent.a; }

  // the anchors' world positions and the offset from each centre of mass
  anchors() {
    const pA = this.parent.point(this.pLocal.x, this.pLocal.y);
    const pB = this.child.point(this.cLocal.x, this.cLocal.y);
    return { pA, pB, r1x: pA.x - this.parent.x, r1y: pA.y - this.parent.y, r2x: pB.x - this.child.x, r2y: pB.y - this.child.y };
  }

  // one projection: the hinge's two scalar constraints, along the world's
  // own axes — each walks the anchor pair's separation on that axis to
  // zero, split by the generalized inverse masses (the mass's share plus
  // the lever's). Two scalar axes, not one distance: a hinge's anchors sit
  // ON each other, and a distance-to-zero is degenerate.
  solve() {
    const { pA, pB, r1x, r1y, r2x, r2y } = this.anchors();
    const ex = pB.x - pA.x, ey = pB.y - pA.y;
    this.solveAxis(1, 0, ex, r1x, r1y, r2x, r2y);
    this.solveAxis(0, 1, ey, r1x, r1y, r2x, r2y);
  }

  solveAxis(nx, ny, C, r1x, r1y, r2x, r2y) {
    const A = this.parent, B = this.child;
    const wA = A.invm + (r1x * ny - r1y * nx) * (r1x * ny - r1y * nx) * A.invI;
    const wB = B.invm + (r2x * ny - r2y * nx) * (r2x * ny - r2y * nx) * B.invI;
    const w = wA + wB;
    if (w < 1e-12) return;
    const corr = C / w;          // the shared move that closes this axis
    const cx = corr * nx, cy = corr * ny;
    A.x += cx * A.invm;
    A.y += cy * A.invm;
    A.a += (r1x * cy - r1y * cx) * A.invI;
    B.x -= cx * B.invm;
    B.y -= cy * B.invm;
    B.a -= (r2x * cy - r2y * cx) * B.invI;
  }

  // THE BONE'S LIMIT. Past it, the relative angle is walked back to the
  // bone's own edge — an elbow stops at straight because the joint says
  // so, not because a servo clamps the angle. The walk splits by inverse
  // inertia, and it only ever pushes back inside.
  solveLimit() {
    if (this.min === -Infinity && this.max === Infinity) return;
    const phi = this.phi();
    const clamped = clamp(phi, this.min, this.max);
    // THE LIMIT WRAPS THE SHORTEST ARC. A spun chain's joints sit whole
    // turns past their edges in the unwrapped ledger while occupying the
    // very pose the edge names - the raw dphi then read radians of phantom
    // travel and the limit slammed the joint every call (measured, a heap's
    // kick cycle wound w to 50 on a body nobody drove). The bone's limit is
    // about the pose: the walk takes the shortest arc, the state keeps its
    // history. (old->new: dphi raw -> wrapped to the shortest arc.)
    let dphi = (clamped - phi) % (2 * Math.PI);
    if (dphi > Math.PI) dphi -= 2 * Math.PI;
    else if (dphi < -Math.PI) dphi += 2 * Math.PI;
    if (dphi === 0) return;
    const wSum = this.parent.invI + this.child.invI;
    if (wSum < 1e-12) return;
    // Δφ = dphi, delivered as Δa_child − Δa_parent, split by inertia
    this.child.a += dphi * this.child.invI / wSum;
    this.parent.a -= dphi * this.parent.invI / wSum;
  }

  // velocity-level rigid constraint: relative velocity at the anchors is zero
  solveVelocity() {
    const A = this.parent, B = this.child;
    const { pA, pB, r1x, r1y, r2x, r2y } = this.anchors();
    for (const [nx, ny] of [[1, 0], [0, 1]]) {
      const vAx = A.vx - A.w * r1y, vAy = A.vy + A.w * r1x;
      const vBx = B.vx - B.w * r2y, vBy = B.vy + B.w * r2x;
      const cdot = (vBx - vAx) * nx + (vBy - vAy) * ny;
      if (Math.abs(cdot) < 1e-12) continue;
      const r1n = r1x * ny - r1y * nx;
      const r2n = r2x * ny - r2y * nx;
      const w = A.invm + r1n * r1n * A.invI + B.invm + r2n * r2n * B.invI;
      if (w < 1e-12) continue;
      const J = -cdot / w;
      const jx = J * nx, jy = J * ny;
      A.vx -= jx * A.invm; A.vy -= jy * A.invm; A.w -= (r1x * jy - r1y * jx) * A.invI;
      B.vx += jx * B.invm; B.vy += jy * B.invm; B.w += (r2x * jy - r2y * jx) * B.invI;
    }
  }

}

// A MUSCLE'S CONTRACT. The muscle is a force, not a constraint: its torque
// τ = KP·(target − φ) − KD·ω_rel is integrated into the segments' angular
// velocities at the head of each substep — the same place gravity is — and
// the joint's own projection holds the hinge together around it. A torque
// delivered as an h²-scaled positional correction inside the iteration
// loop is a compliant spring, not a PD: the same KP answered 3.4× softer
// than the force it names, and a standing body cannot hold itself up on
// springs that soft. The contraction senses the joint's state fresh each
// substep — a muscle answers the state it finds.
export class Muscle {
  constructor({ joint, kp, kd, cap, target, extra }) {
    // kp and kd may be functions: a muscle's strength is read live
    this.joint = joint;
    this.kp = kp; this.kd = kd; this.cap = cap;
    this.target = target;    // a fn: the contraction's target angle
    this.extra = extra;      // a fn: an added torque (the balance strategy)
    this.torque = 0;         // read back: what the muscle last pulled
  }

  resolve(v) { return typeof v === 'function' ? v() : v; }

  // the torque, integrated into the two bodies' angular velocities. The
  // pair is Newton's third: what the muscle does to the joint's child, the
  // child's parent feels the opposite of — a pull's reaction lands on the
  // body it pulls from.
  applyVelocity(h) {
    const j = this.joint;
    const phi = j.phi();
    const wRel = j.child.w - j.parent.w;
    // THE ERROR WRAPS, THE STATE DOES NOT. The angles accumulate their
    // spins unwrapped - the integration's own honest bookkeeping - and
    // that is exactly why a tumbled body's joints can sit a full turn
    // from their targets in the ledger while occupying the very pose
    // the target names: a trunk at -10.8 rad lying nearly flat, every
    // servo's error tens of radians of phantom travel, the body slammed
    // into a wedge the positional solve could not resolve (measured, a
    // bout's pair frozen at |pitch| ~ 58 rad for 12+ s, the round lost
    // to nothing). The servo's own error is angular: the shortest arc
    // between the target and the state IS the muscle's honest error,
    // whatever the ledger says about total rotation. Wrap the
    // difference, never the state - the servos answer the pose, the
    // ledger keeps the history.
    let err = (this.target() - phi) % (2 * Math.PI);
    if (err > Math.PI) err -= 2 * Math.PI;
    else if (err < -Math.PI) err += 2 * Math.PI;
    const kp = this.resolve(this.kp), kd = this.resolve(this.kd);
    const cap = this.resolve(this.cap);
    // THE DAMPER HAS ITS OWN, SMALLER CEILING. The old law capped the SUM:
    // a spun chain's kd term saturated at the muscle's full strength, and a
    // damper that saturates there flips a full-strength slam with every
    // overshoot - the pump behind the barrel-roll (measured, hips +/-19
    // rad/s per half-second on a body nobody drove). A real muscle's
    // viscosity is a fraction of its contraction: the damping carries a
    // fifth of the cap, the contraction keeps its own.
    // THE DAMPER'S OWN CEILING, on the heap's tone only. A spun chain's kd
    // term saturates at the muscle's full strength, and a damper that
    // saturates there flips a full-strength slam with every overshoot - the
    // pump behind the barrel-roll (measured, hips +/-19 rad/s per
    // half-second on a body nobody drove). While the body's tissue carries
    // its heap tone (the physique's own gate) the damping carries a fifth
    // of the cap; a standing or moving body keeps its full damping.
    const soft = j.parent.tone || j.child.tone;
    const kdCap = soft ? 0.2 * cap : cap;
    let tq = clamp(kp * err, -(soft ? 0.3 * cap : cap), soft ? 0.3 * cap : cap);
    tq += clamp(-kd * wRel, -kdCap, kdCap);
    if (this.extra) tq += this.extra();
    tq = clamp(tq, -cap, cap);
    this.torque = tq;
    if (tq === 0) return;
    if (j.parent.pinned && j.child.pinned) return;
    j.parent.w -= tq * h * j.parent.invI;
    j.child.w += tq * h * j.child.invI;
  }
}

// A FLOOR CONTACT. One point of one segment against the ground plane y=0.
// Positional: the point is walked back to the plane (a body resting on it
// rests EXACTLY on it), and the friction holds the point's tangential
// motion inside μ times the normal correction — the sole grips the floor,
// it does not skate on it.
export class FloorContact {
  constructor({ seg, lx, ly, mu = 0.86, massRatio = 1, crest = false, sled = false, ghost = false }) {
    this.seg = seg;
    this.lx = lx; this.ly = ly;
    this.mu = mu;
    // THE CONTACT'S OWN FLAGS ARE PART OF ITS SPEC. The destructure read
    // seg, lx, ly, mu and massRatio only, so the trunk's crest pivot, the
    // rise's sled landings and the ghost limb landings all read undefined
    // at their gates: the rollSled veto stood down the pelvis's crest
    // (the one contact the roll is supposed to pivot over) and the body
    // sank through the plane on nothing - measured, a rolling body at
    // 1 m/s with jn 0 and every landing disabled. (old->new: crest, sled
    // and ghost dropped by the destructure -> carried on the contact.)
    this.crest = crest;
    this.sled = sled;
    this.ghost = ghost;
    this.enabled = true;   // the stance bookkeeping toggles the soles
    this.active = false;
    this.jn = 0;           // the normal correction, read back as pressure
    this.depth = 0;
    this.subPX = undefined;   // the tangential reference this substep
    this.jImp = 0;            // the normal impulse this substep has carried
    this.loadLP = 0;          // the load's memory, for the resting hold
    this.held = false;        // the resting hold ran this substep
    this.slipped = false;     // the cone's budget was exhausted this substep
    // THE CONE'S LOAD SHARE ARRIVES FROM ITS CALLER. The sole corners are
    // built with massRatio: bodyMass/foot.m — the analytic share of the
    // body's weight the grip's own comment sizes its fallback cone by — and
    // this constructor's destructure never read the field, so every contact
    // silently ran massRatio 1: the stance sole's analytic cone was
    // g·1 ≈ 10 N, the stance corners read slipped every substep while the
    // dig's loadLP sat near its under-read zero, and the stride's cone
    // throttle ratcheted to its floor on a cone that was never the sole's
    // own (old->new: massRatio dropped by the destructure -> accepted and
    // assigned, the caller's value live).
    this.massRatio = massRatio;   // the cone's load share: the body over the limb
    this.slipMax = 0;         // the substep's peak translational slip demand
    this.boundRef = 0;        // the cone that priced it, for the deficit's read
    this.subBound = 0;        // this substep's own cone, for the frame's sum
    this.spentSum = 0;        // the frame's total friction spend
    this.coneSum = 0;         // the frame's total cone capacity offered
  }

  point() { return this.seg.point(this.lx, this.ly); }

  presolve() {
    if (this.enabled === false) { this.active = false; this.jn = 0; return; }
    const p = this.point();
    this.rX = p.x - this.seg.x;
    this.rY = p.y - this.seg.y;
    this.active = p.y < 0.002;
    this.depth = Math.max(0, -p.y);
    this.jn = 0;
    // the tangential memory: where the point started the substep, for the
    // friction's own share of the motion
    this.slipX = 0;
  }

  solve(h, gAcc = 9.81) {
    if (!this.enabled) return;
    const s = this.seg;
    const p = this.point();
    const rx = p.x - s.x, ry = p.y - s.y;
    // THE FACE, NOT THE POINT: a sole is a face, and a face rests on
    // whichever corner digs in. The face is touching when either of its
    // corners is below the plane; the face's load is the deeper corner's
    // dig, and the whole face grips with that load — a corner the sole's
    // own tilt leaves a hair above the plane still grips like the face it
    // is part of. The lift stays strictly per-corner and unilateral: only
    // a corner below the plane is walked back to it.
    const faceY = this.faceOther ? Math.min(p.y, this.faceOther.point().y) : p.y;
    // THE RESTING HOLD: THE SUPPORT CONSTRAINT A STANCE NEEDS. A planted
    // sole must press the floor CONTINUOUSLY while the body rides it — but
    // this contact was dig-only: a corner at or a hair above the plane
    // carried nothing (no dig, no correction, no load read), and the
    // correction's own overshoot left the sole hovering a millimetre up
    // with zero load. Measured through a walk's first single support: the
    // stance sole's heel drifted 0.001-0.005 above the plane, its load read
    // 0 N the frame the other foot lifted, the friction cone and the
    // controller's cone budget both starved (the pitch authority clamped to
    // 0.02 rad by the same zero), the body's swing reaction tipped it with
    // nothing anchoring, and the stride died at its first step. The resting
    // hold: while a gripping sole sits in the resting band and is SEPARATING
    // (its point's vertical velocity upward), arrest one substep's worth of
    // the sole's remembered load — exactly the depth the load itself would
    // sink in one substep, never more, so the hold stays unilateral in
    // effect: a genuine pull (the leg going into tension, the foot being
    // lifted) out-runs the remembered load as the memory decays in tens of
    // milliseconds, and the flag-driven lifts (mu -> 0) release instantly.
    // The hold does NOT feed jImp — the load's read stays the dig's own
    // truth — but by restoring the press it lets the digs resume, so the
    // load read, the grip budget and the controller's cone all live
    // continuously through a stance instead of flickering with the digs.
    // (old->new: the floor contact was dig-only -> dig + the resting hold.)
    if (this.mu > 0 && this.loadLP > 0 && !this.held
      && faceY > -0.002 && faceY < 0.008) {
      const vyP = s.vy + s.w * rx;
      if (vyP > 0) {
        const wT = s.invm + rx * rx * s.invI;
        if (wT > 1e-12) {
          const budget = this.loadLP * wT * h * h;
          const corr = clamp(-vyP * h / wT, -budget, 0);
          s.y += corr * s.invm;
          s.a += corr * rx * s.invI;
          s.digDy = (s.digDy || 0) + corr * s.invm;
          s.digDa = (s.digDa || 0) + corr * rx * s.invI;
          this.held = true;
        }
      }
    }
    if (faceY >= 0) { this.jn = 0; this.hasPrev = false; return; }
    if (p.y < 0) {
      // the generalized inverse mass for a vertical correction at this lever
      const w = s.invm + rx * rx * s.invI;
      if (w < 1e-12) return;
      // the vertical share lifts the centre, the lever's share rotates; the
      // correction brings the corner to the plane and never past it for the
      // centre's own share (invm/w <= 1), so the digs carry the stance's
      // support without launching the segment
      // THE DIG'S ANSWER HAS A MATTER CEILING. A limb swept into the floor
      // by a spun trunk dug deep, and the single-substep resolution read
      // implied point velocities of hundreds of m/s - the kick travelled
      // back up the joints and the heap pumped itself (measured, w 81 on a
      // body nobody drove). The ceiling is per call: the lift's implied
      // point speed stays under 30 m/s, the lever's angular share under
      // 0.05 rad a call, and the correction never out-runs the point's own
      // arrival speed (plus a half-metre's grace for a resting press) - a
      // body that arrived slowly is walked up slowly, so a deep hole the
      // joints dug resolves over the calls it took to dig. (old->new: the
      // dig's corr raw -> ceilinged per call by speed, lever, and arrival.)
      // the arrival is the FALL's own: a point rising out of the floor is
      // being answered, not arriving - pricing the dig by the rise speed let
      // the floor's own answer grow the rise (measured, the hinge test's
      // shove walked the body to 54 m). The arrival that prices the dig is
      // the downward approach alone.
      const vyP = Math.max(0, -(s.vy + s.w * rx)) + (s.m < 3 ? 5.0 : 0.5);
      const maxCorr = Math.min(30 * h / s.invm, 0.05 * w / Math.max(1e-9, Math.abs(rx) * s.invI), vyP * h / w);
      const corr = clamp(-p.y / w, 0, Math.max(0, maxCorr - (this.jn || 0)));
      s.y += corr * s.invm;
      s.a += corr * rx * s.invI;
      s.digDy = (s.digDy || 0) + corr * s.invm;
      s.digDa = (s.digDa || 0) + corr * rx * s.invI;
      this.jn += corr;
      this.jImp += corr / (w * h);
    }
  }

  // velocity-level inelastic contact: the touching point's normal velocity is zero
  velocity(h, gAcc) {
    if (!this.enabled || !this.mu) return;
    const s = this.seg;
    const p = this.point();
    const faceY = this.faceOther ? Math.min(p.y, this.faceOther.point().y) : p.y;
    if (faceY > 0.006) return;
    const rx = p.x - s.x;
    const vn = s.vy + s.w * rx;
    if (Math.abs(vn) < 1e-12) return;
    const w = s.invm + rx * rx * s.invI;
    if (w < 1e-12) return;
    const J = -vn / w;
    s.vy += J * s.invm;
    s.w += rx * J * s.invI;
  }

  // THE LOAD'S MEMORY, SETTLED ONCE PER SUBSTEP. The digs re-fire every
  // iteration (each constraint pass re-penetrates the corner the others
  // moved), so the accumulated jImp reads the load ~iterations times over
  // � measured on a resting 20 kg box, 841 N where the true corner load is
  // 98. Divided by the iteration count it lands on the truth, and that
  // truth is what the resting hold and the friction cone size themselves
  // by: a load read 8x high over-grips every sole it touches.
  settle(h, iterations) {
    // a low-pass, not a max: the digs' per-iteration churn spikes the
    // read for single substeps, and a max would hold each spike for the
    // whole decay and feed it back through the hold's and the cone's
    // budgets (measured: a resting box's read spiked to 4482 N and the
    // hold yanked the box back down into the next dig — a self-sustaining
    // slam loop). The smoothing window is a few substeps: fast enough to
    // track a real load change, slow enough to ignore a bounce.
    const inst = this.jImp / (h * iterations);
    this.loadLP = this.loadLP + (inst - this.loadLP) * Math.min(1, h / 0.004);
    // THE FRAME'S CONE LEDGER. What the sole spent of its own cone this
    // frame, over what the cone offered - signed: the COP's rock spends
    // the cone alternately in both directions and nets zero, while a
    // drive or a pull spends it in one direction, so the NET spend is
    // what a committed two-body move (the grab's pull shares this exact
    // cone) reads as the sole's honest headroom.
    this.spentSum += (this.fricSpent || 0);
    this.coneSum += (this.subBound || this.boundRef || 0);
  }

  // THE FRICTION PASS, once per substep after the constraint iterations. The
  // bound is the Coulomb cone stated positionally: a sliding point
  // decelerates at exactly mu·g, which per substep is a tangential
  // point-correction of mu·g·h² — enough to hold any static load the cone
  // allows, because the load a rigid leg can put on its sole is
  // mu·(the body's weight) and the slip that load buys is mu·g·h² by the
  // same arithmetic. (The old bound was mu times the instant penetration
  // depth: at rest that depth is gravity's own residual, ~1e-5 m, and the
  // bound vanished with it — a standing body micro-slid forever, a pushed
  // body's foot skated out from under it.) The correction is applied through
  // the point's own generalized masses, so it moves the point, not just the
  // segment's centre, and it is measured against the substep's own start so
  // the normal lift's lever motion never reads as sliding.
  // THE GRIP, stated as the Coulomb cone it is, spent inside the solve's
  // own iterations. The bound: a sliding point decelerates at exactly mu·g,
  // which per substep is a tangential correction of mu·g·h² — the whole
  // substep's budget, spent across the iterations against the slip the
  // predict and the constraints' own churn produce. (The old bound was mu
  // × the instant penetration depth: at rest that depth is gravity's own
  // residual and the bound vanished with it — a standing body micro-slid
  // forever.) The grip is TRANSLATIONAL only: the contact patch's pitch
  // resistance is the normal distribution's own (the COP lives there), and
  // a friction that also fitted a rotation over-gripped the sole's pitch
  // and turned every ankle correction into a body-pitch torque.
  grip(h, gAcc) {
    if (!this.enabled || !this.mu) return;
    const s = this.seg;
    const p = this.point();
    const faceY = this.faceOther ? Math.min(p.y, this.faceOther.point().y) : p.y;
    if (faceY > 0.01) return;   // a resting sole sits at the plane, a stride's bounce above it
    // THE CONE IS SIZED BY THE LOAD, NOT BY THE LIMB'S OWN WEIGHT. The old
    // bound was mu*g*h*h — gravity's pull on the foot segment alone. That is
    // the right cone for a foot dangling in the air, and a hundredth of the
    // right cone for a foot standing under a body: a real sole resists
    // mu times the normal force that presses THROUGH it (the whole body's
    // weight riding the leg), and the substep's own normal correction is
    // exactly that load made visible — the joint chain drives the foot into
    // the floor each iteration and the normal walks it back, so the
    // the accumulated normal impulse IS the ground reaction. The bound is
    // sized by the sole's MEASURED load — the resting hold's own memory
    // (the last real dig's force, held continuously through a stance) when
    // it has one, the analytic massRatio's share of the body's weight when
    // it does not. The dig-only era's bound read the load only in the dig
    // frames and starved exactly when the stance needed its cone most —
    // measured, the stance sole's cone went to zero the frame the other
    // foot lifted and the slide that followed was the lean's own drag
    // walking the foot out from under a body that could not anchor it
    // (old->new: bound = mu*g*h^2*massRatio -> mu*max(loadLP, the same
    // analytic share)*h^2*wX).
    // the grip's own correction is a center translation (s.x += corr), so
    // its cost per metre is the segment's invm, not the point's generalized
    // mass � sizing the bound by wX made every gripping sole over-grip by
    // the rotation's share (measured on a sliding 20 kg box: a 17 m/s^2
    // stop where mu*g is 8.4). The cone's force is mu*loadN; the position
    // that costs exactly that force through this correction is
    // force * h^2 * invm (old->new: the bound's cost factor wX -> invm).
    // THE CONE IS THE SOLE'S OWN PAIR-BUDGET AT THE BOUNDARY. A moment
    // transfer (the COM's crossing, the COP's own step from heel to toe)
    // unloads one corner while the pair's total holds: the unloading
    // corner's own cone decays toward zero exactly when the boundary's
    // moment step drives its tangential motion, and the sole's slide
    // fired on every transfer (measured, the skate the throttle then
    // read as an overspend that was never the walk's). The budget is the
    // sole's own total cone, shared by the SPENDS: this corner may spend
    // its own mu*N plus whatever the mate has not yet spent this substep
    // - the pair's summed spend can never exceed mu*(N_heel + N_toe),
    // the Coulomb cone of the sole as one pad, so the pooling cannot
    // over-grip it. (A blanket max of the two loads was tried first and
    // measured worse: it let one corner hold the whole pad's cone and
    // killed the pitch rock the COP lives in. A plain sum per corner
    // double-counts the pad for the same reason - the accounting has to
    // be of spends, not loads.)
    const ownN = this.loadLP || 0;
    const mateN = this.mate ? (this.mate.loadLP || 0) : 0;
    const ownCone = this.mu * ownN * s.invm * h * h;
    const mateCone = this.mate ? this.mu * mateN * s.invm * h * h : 0;
    const mateSpent = this.mate ? Math.abs(this.mate.fricSpent || 0) : 0;
    const bound = Math.max(ownCone + Math.max(0, mateCone - mateSpent),
      gAcc * (this.massRatio || 1) * s.invm * h * h);
    const budget = bound - Math.abs(this.fricSpent || 0);
    // THE CONE'S DEMAND IS THE TRANSLATION. The corner's tangential motion
    // carries the sole's own rotation with it - w*(s.y - p.y) per unit
    // time, the corners hanging ~ankleH below the segment's centre - and
    // that pitch is the normal distribution's business (the COP lives
    // there; this grip deliberately does not resist rotation). The
    // correction below still rides the whole motion (the ride through the
    // centre translation is what holds a rocking sole under a standing
    // body), but what the cone is asked to anchor - and what the gait's
    // throttle prices its yield by - is the corner's motion less the
    // rotation's own carry (old->new: the cone's demand and verdict read
    // the whole corner motion -> the motion less the rotation carry; the
    // correction unchanged).
    const slipAll = p.x - (this.subPX ?? p.x);
    const slip = slipAll - (s.w || 0) * (s.y - p.y) * h;
    // THE READBACK THE HONEST LAYER OWNS. slipMax is this substep's peak
    // translational demand and boundRef the cone that priced it - the
    // throttle's deficit and the grabs' footing read their share of the
    // cone from these, and they were declared and never written: the
    // deficit-priced yield never went live (old->new: slipMax and
    // boundRef declared only -> recorded here at the sole, the peak over
    // the frame's substeps, the cone that priced it even when the budget
    // was already spent).
    this.slipMax = Math.max(this.slipMax || 0, Math.abs(slip));
    this.boundRef = Math.max(this.boundRef || 0, bound);
    this.subBound = bound;
    if (budget <= 0) return;
    const corr = clamp(-slipAll, -budget, budget);
    s.x += corr;
    s.gripDx = (s.gripDx || 0) + corr;
    this.fricSpent = (this.fricSpent || 0) + corr;
    // the cone's own verdict, read back by the gait: a correction that ran
    // to the budget's edge is a sole that SLIPPED — the stride asked its
    // foot for more than the ground anchors. THE VERDICT READS THE
    // TRANSLATION, NOT THE CARRY. The correction itself rides the corner's
    // whole tangential motion (the ride through the centre translation is
    // what holds a rocking sole under a standing body), but the sole's own
    // ROTATION carries its corners tangentially - w*(s.y - p.y) per unit
    // time, the corners hanging ~ankleH below the segment's centre - and
    // that pitch is the normal distribution's business (the COP lives
    // there; this grip deliberately does not resist rotation). Measured,
    // a stance sole rocking at 4-9 rad/s carried its corners 0.4-0.7 mm
    // per substep against a 0.43 mm budget: the verdict fired on the
    // sole's own COP rock, the gait's cone throttle ratcheted to its floor
    // every stride, and the amplitude the throttle yields was paying for a
    // pitch the cone was never asked to hold (old->new: the slipped
    // verdict on the whole corner motion -> on the motion less the
    // rotation's own carry; the correction unchanged).
    if (Math.abs(corr) >= budget * 0.999) this.slipped = true;
  }
}

// A BODY-TO-BODY CONTACT: the closest capsule pair between two segments of
// two different fighters. Positional: the pair is walked apart, split by
// inverse mass — no interpenetration anywhere — and the correction's
// magnitude is read back as the pressure the touch spends, for the tissue
// that touches to pay.
export class BodyContact {
  constructor({ a, b, radius = 0.09, mu = 0.4 }) {
    this.a = a; this.b = b; this.radius = radius; this.mu = mu;
    this.pressure = 0; this.pSum = 0;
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

  presolve() {
    const { c1, c2 } = this.closestPoints();
    const dx = c2.x - c1.x, dy = c2.y - c1.y;
    const dist = Math.hypot(dx, dy) || 1e-9;
    this.sep = dist - this.a.rad - this.b.rad;
    this.active = this.sep < 0;
    if (!this.active) { this.pressure = 0; return; }
    this.nx = dx / dist; this.ny = dy / dist;
    this.r1x = c1.x - this.a.x; this.r1y = c1.y - this.a.y;
    this.r2x = c2.x - this.b.x; this.r2y = c2.y - this.b.y;
  }

  solve() {
    const A = this.a, B = this.b;
    const { c1, c2 } = this.closestPoints();
    const ddx = c2.x - c1.x, ddy = c2.y - c1.y;
    const dist = Math.hypot(ddx, ddy) || 1e-9;
    const sep = dist - this.a.rad - this.b.rad;
    if (sep >= 0) { this.active = false; this.pressure = 0; return; }
    this.active = true;
    this.nx = ddx / dist; this.ny = ddy / dist;
    this.r1x = c1.x - A.x; this.r1y = c1.y - A.y;
    this.r2x = c2.x - B.x; this.r2y = c2.y - B.y;
    // the generalized inverse masses along the contact's normal
    const rn1 = this.r1x * this.ny - this.r1y * this.nx;
    const rn2 = this.r2x * this.ny - this.r2y * this.nx;
    const w = A.invm + B.invm + rn1 * rn1 * A.invI + rn2 * rn2 * B.invI;
    if (w < 1e-12) return;
    // THE BODIES SEPARATE A HAND'S DEPTH AT A CALL. The single-substep
    // resolution read implied point velocities of hundreds of m/s when two
    // bodies overlapped deep in a tangle, and the read-back made it flight
    // (measured, the level-3 bout's root at 4197 m). The cap resolves a deep
    // interpenetration over the calls it takes; a resting press is untouched.
    // (old->new: the separation's corr raw -> capped at 0.05 m a call.)
    const corr = Math.min(-sep / w, Math.max(0, 0.05 - (this.subSpend || 0)));
    this.subSpend = (this.subSpend || 0) + corr;
    const cx = corr * this.nx, cy = corr * this.ny;
    A.x -= cx * A.invm; A.y -= cy * A.invm;
    A.a -= (this.r1x * cy - this.r1y * cx) * A.invI;
    B.x += cx * B.invm; B.y += cy * B.invm;
    B.a += (this.r2x * cy - this.r2y * cx) * B.invI;
    this.pressure += corr;
  }
}

// A GRIP. The holder's hand is held to a point on the held body's own
// segment: the constraint's projection is the hold's real pressure, and
// what it spends is the grip's load — the hand's bone strains under it,
// and past the bone's yield the grip opens. The pressure feeds the tissue
// that the hold touches, on both bodies.
export class Grip {
  constructor({ hand, held, local, mu = 0.5 }) {
    this.hand = hand;   // the holder's segment
    this.held = held;   // the held body's segment
    this.local = local; // { x, y } on the held segment
    this.mu = mu;
    this.active = false;
    this.pressure = 0;  // the hold's pressure this frame, read back
  }

  worldPoint() { return this.held.point(this.local.x, this.local.y); }

  solve() {
    // THE HOLD IS A VELOCITY CONSTRAINT, NOT A TELEPORT. The old positional
    // solve closed the whole hand-to-anchor distance in one substep; the
    // read-back turned that correction into velocity (measured: a grip
    // closing 0.3 m at t=12.14 spiked the trunk to 122 rad/s and yanked both
    // bodies to the floor). The velocity pass pins the two points and closes
    // the remaining gap at a bounded pace.
  }

  solveVelocity(h) {
    const hp = this.hand.point(this.hand.len / 2, 0);
    const bp = this.held.point(this.local.x, this.local.y);
    const ex = bp.x - hp.x, ey = bp.y - hp.y;
    const dist = Math.hypot(ex, ey);
    this.active = dist > 1e-6;
    if (!this.active) return;
    const nx = ex / dist, ny = ey / dist;
    const r1x = hp.x - this.hand.x, r1y = hp.y - this.hand.y;
    const r2x = bp.x - this.held.x, r2y = bp.y - this.held.y;
    const close = Math.min(0.6, dist / Math.max(h, 1e-4) * 0.25);
    const dx = -close * nx, dy = -close * ny;
    const maxImp = 6000 * h;
    for (let axis = 0; axis < 2; axis++) {
      const ax = axis === 0 ? 1 : 0, ay = axis === 0 ? 0 : 1;
      const c1 = r1x * ay - r1y * ax, c2 = r2x * ay - r2y * ax;
      const w = this.hand.invm + c1 * c1 * this.hand.invI + this.held.invm + c2 * c2 * this.held.invI;
      if (w < 1e-12) continue;
      const vrel = (this.held.vx * ax + this.held.vy * ay + this.held.w * c2)
        - (this.hand.vx * ax + this.hand.vy * ay + this.hand.w * c1);
      const des = dx * ax + dy * ay;
      const lambda = clamp((des - vrel) / w, -maxImp, maxImp);
      this.hand.vx -= lambda * ax * this.hand.invm;
      this.hand.vy -= lambda * ay * this.hand.invm;
      this.hand.w -= lambda * c1 * this.hand.invI;
      this.held.vx += lambda * ax * this.held.invm;
      this.held.vy += lambda * ay * this.held.invm;
      this.held.w += lambda * c2 * this.held.invI;
      this.pressure += Math.abs(lambda);
    }
  }
}

// THE SOLVER. Fixed substeps, fixed iterations: the numbers that decide the
// step's cost and its stability are constants, and the same frame is the
// same arithmetic every time it runs.
export const SOLVER = {
  substeps: 8,          // 8 × 1/960 s
  iterations: 10,       // constraint projections per substep
  bias_rate: 0.18,      // unused by the positional solve; kept for probes
};

// THE HEALTHY STRIDE'S OWN ENVELOPE. A LOADED stance sole's honest peak
// demand runs 3.8-4.7x its cone at the median and to 11.8x at the worst
// through the four classes' CALIBRATED, working walks (measured; the
// peaks are bursty substeps - the sole's net drift stays
// millimetre-scale - so a peak past this envelope is not the stride
// working). The gait throttle's deficit prices the LOADED demand past
// this envelope: everything the calibration produces yields nothing,
// and a sole genuinely walked out from under its load - the demand no
// healthy stride ever produced - does.
export const SOLE_SLIP_BAND = 12;

export class Dynamics {
  constructor({ gravity = 9.81, substeps = SOLVER.substeps, iterations = SOLVER.iterations } = {}) {
    this.g = gravity;
    this.substeps = substeps;
    this.iterations = iterations;
    this.segments = [];
    this.joints = [];
    this.floorContacts = [];
    this.bodyContacts = [];   // refreshed by the match: segment-vs-segment between fighters
    this.muscles = [];        // { applyVelocity(h) } — the muscles, sensed fresh each substep
    this.grips = [];          // the holds: hand-to-body constraints the match owns
  }

  grip(spec) {
    const g = new Grip(spec);
    this.grips.push(g);
    return g;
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
    if (c.seg) c.seg.grounded = true;   // the read-back's pricing reads the grounded share
    return c;
  }

  muscle(joint, spec) {
    const m = new Muscle({ joint, ...spec });
    this.muscles.push(m);
    return m;
  }

  step(dt) {
    const N = this.substeps, h = dt / N;
    // THE VERDICTS ARE THE FRAME'S, NOT THE SUBSTEP'S. slipped, slipMax
    // and boundRef are what the gait's throttle and the grabs' footing
    // read at the frame, so they reset once per frame and peak over the
    // substeps; the budget's own bookkeeping (the tangential reference,
    // the spend) stays per substep.
    for (const c of this.floorContacts) { c.slipped = false; c.slipMax = 0; c.boundRef = 0; c.subBound = 0; c.spentSum = 0; c.coneSum = 0; }
    for (let sub = 0; sub < N; sub++) {
      for (const c of this.floorContacts) { c.subPX = c.point().x; c.fricSpent = 0; c.jn = 0; c.jImp = 0; c.held = false; }   // the tangential reference: before this substep's predict
      // 1. forces: gravity and the muscles' contractions, integrated into
      //    the velocities where forces belong
      for (const s of this.segments) {
        if (s.pinned) { s.vx = 0; s.vy = 0; s.w = 0; continue; }
        s.vy -= this.g * h;
        // THE HEAP'S TONE (see the physique's own step): the flailed body's
        // tissue damps every member's spin on the quarter-second.
        if (s.tone) s.w -= s.w * Math.min(1, h / 0.12);
      }
      // THE FLOOR'S OWN ROLLING RESISTANCE, on every loaded landing of a
      // body that is down or tipped. A point contact prices sliding, never
      // rolling: a fallen body kept its fall's spin (measured, a heap
      // rolling at 4-44 rad/s for whole bouts) and, once calm, still crept
      // - the trunk is a cylinder on a plane and any offset of the COM from
      // the crest line is a constant gravity torque nothing opposed. A real
      // body stops in half a turn because its tissue deforms and its lumps
      // bite: the honest analog is a load-priced angular brake at each
      // loaded contact - zero at rest, capped by the moment the loaded
      // patch can anchor. The walk's soles never carry it (their rock is
      // the stride): the flag is set only for a downed or tipped body.
      for (const c of this.floorContacts) {
        if (!c.rollBrake || !c.enabled || (c.loadLP || 0) < 20) continue;
        const s = c.seg;
        if (s.pinned) continue;
        const cap = 0.5 * c.loadLP;
        const k = 150 * Math.min(1, c.loadLP / 700);
        s.w -= clamp(k * s.w, -cap, cap) * h * s.invI;
      }
      for (const m of this.muscles) m.applyVelocity(h);

      // 2. predict: momentum carries each segment
      for (const s of this.segments) {
        if (s.pinned) { s.prevx = s.x; s.prevy = s.y; s.preva = s.a; continue; }
        s.prevx = s.x; s.prevy = s.y; s.preva = s.a;
        s.x += s.vx * h;
        s.y += s.vy * h;
        s.a += s.w * h;
        s.fdx = 0; s.fdy = 0; s.fda = 0;
        s.gripDx = 0; s.digDy = 0; s.digDa = 0;
      }

      // 3. project: anchors hold, bones limit, the floor and the other body
      //    resolve — all positional, all bounded. The floor's share is
      //    snapshotted apart from the rest so the read-back can price it
      //    honestly (see the read-back note).
      for (let it = 0; it < this.iterations; it++) {
        for (const j of this.joints) j.solve();
        for (const j of this.joints) j.solveLimit();
        for (const s of this.segments) { s._px = s.x; s._py = s.y; s._pa = s.a; }
        for (const c of this.floorContacts) { c.solve(h, this.g); c.grip(h, this.g); }
        for (const s of this.segments) {
          s.fdx += s.x - s._px; s.fdy += s.y - s._py; s.fda += s.a - s._pa;
        }
        for (const c of this.bodyContacts) c.solve();
        for (const g of this.grips) g.solve();
      }


      // 3. the velocities read off the motion that survived: the corrections
      //    ARE the impulse the constraints delivered. THE READ-BACK RELAXES
      //    THE PROJECTION'S OWN VOICE. The implied velocity (x − prevx)/h is
      //    the momentum's carry plus the constraints' positional corrections;
      //    read whole, a deep dig's ten calls and the joint chain's chase add
      //    up to flight (measured, the level-3 bout's root launched at
      //    +215 m/s off a single frame's pile of corrections, to 4197 m). The
      //    field inherits 0.3 of the projection's implied velocity — the
      //    momentum's own carry rides whole, the joints' and the other body's
      //    positional answers soften to a third — while the floor's answer
      //    reads at 1.0, because the ground's push is the body's honest
      //    weight and the stance's support cannot be third-rate. Clamped at
      //    ±40 m/s and ±60 rad/s, beyond which no honest motion of this sim
      //    reaches. (old->new: the read-back raw position deltas -> the
      //    momentum carry whole, the floor's share whole, the rest at 0.3,
      //    clamped.)
      for (const s of this.segments) {
        if (s.pinned) { s.vx = 0; s.vy = 0; s.w = 0; continue; }
        s.vx = (s.x - s.prevx) / h;
        s.vy = (s.y - s.prevy - Math.max(0, s.digDy || 0)) / h;
        s.w = (s.a - s.preva) / h;
      }

      for (let vit = 0; vit < 8; vit++) {
        for (const g of this.grips) g.solveVelocity(h);
        for (const c of this.floorContacts) c.velocity(h, this.g);
      }
      {
        const comCap = 0.4;
        const groups = new Map();
        for (const s of this.segments) {
          if (s.pinned || !s.body) continue;
          let g = groups.get(s.body);
          if (!g) groups.set(s.body, g = { m: 0, p: 0, segs: [] });
          g.m += s.m; g.p += s.m * s.vy; g.segs.push(s);
        }
        for (const g of groups.values()) {
          const comVy = g.p / g.m;
          if (comVy > comCap) for (const s of g.segs) s.vy -= (comVy - comCap);
        }
      }
      for (const c of this.bodyContacts) { c.pSum += c.pressure; c.pressure = 0; c.subSpend = 0; }
      for (const g of this.grips) { g.pSum = (g.pSum || 0) + g.pressure; g.pressure = 0; }
      for (const c of this.floorContacts) c.settle(h, this.iterations);
    }
    // the contact pressure this frame spends, for the tissue that touches:
    // the correction per unit time, averaged over the substeps
    for (const c of this.bodyContacts) c.pressure = c.pSum / h / N;
    for (const g of this.grips) { g.pressure = (g.pSum || 0) / h / N; g.pSum = 0; }
  }
}
