// The dynamics core is matter, and the tests hold it to that: a pendulum
// swings on its own period, a slack arm sags, a bone's limit stops a joint,
// a sole rests on the floor without sinking or skating, a push slides and
// friction stops it, and the same step run twice lands on the same state to
// the last bit.
import { test } from 'node:test';
import assert from 'node:assert';
import { Segment, Joint, FloorContact, BodyContact, Dynamics, SOLVER, MASS_SHARE } from '../src/dynamics.js';

const DT = 1 / 120;
const G = 9.81;

// a rod pivoted from one end by a pinned anchor: the pivot sits at the rod's
// own end, so the swing's inertia is the parallel-axis I + m(L/2)²
function pivotedRod({ length = 1, mass = 2, angle = 0.3, x = 0, y = 5 }) {
  const rod = new Segment({ mass, length, x, y, angle });
  const pivot = rod.point(-length / 2, 0);   // the rod's near end, world space
  const anchor = new Segment({ mass: 1e9, length: 0.01, x: pivot.x, y: pivot.y, pinned: true });
  const dyn = new Dynamics({ gravity: G });
  dyn.add(anchor); dyn.add(rod);
  const j = dyn.joint({ parent: anchor, child: rod, pLocal: { x: 0, y: 0 }, cLocal: { x: -length / 2, y: 0 }, min: -8, max: 8 });
  return { dyn, rod, anchor, j };
}

test('a pendulum swings on its own physics, not a servo clock', () => {
  // a 1 m rod pivoted at its end, released from 0.3 rad: from horizontal the
  // gravity torque is m·g·(L/2)·cos(θ) ≈ constant over the first degrees, so
  // the fall to zero runs on t = √(2θ₀/α) with α = m·g·(L/2)/(mL²/3) ≈ 14.7
  // → 0.20 s. The servo's clock never enters it.
  const { dyn, rod } = pivotedRod({ length: 1, mass: 2, angle: 0.3 });
  let crossed = null, lastSign = Math.sign(rod.a);
  for (let i = 1; i < 1200 && crossed === null; i++) {
    dyn.step(DT);
    const s = Math.sign(rod.a);
    if (s !== 0 && s !== lastSign) crossed = i * DT;
    if (s !== 0) lastSign = s;
  }
  assert.ok(crossed, 'the rod never swung through zero');
  assert.ok(crossed > 0.15 && crossed < 0.26, `first zero crossing at ${crossed.toFixed(3)} s, expected ~0.20 s`);
});

test('a slack arm sags under its own weight; gravity torque is real', () => {
  // the shoulder holds nothing: the arm falls. The sag's acceleration about
  // the shoulder is m·g·(L/2) / (I + m(L/2)²) — the parallel-axis pendulum —
  // 43 rad/s² for the upper arm's own numbers, not a servo's set-point walk.
  const { dyn, rod } = pivotedRod({ length: 0.34, mass: 2.2, angle: 0, y: 1.5 });
  for (let i = 0; i < 12; i++) dyn.step(DT);
  // 0.1 s of free sag: θ ≈ ½αt² ≈ 0.21 rad
  assert.ok(rod.a < -0.15, `the slack arm did not sag on its own clock (angle ${rod.a.toFixed(3)} after 0.1 s)`);
  assert.ok(rod.a > -0.30, `the sag outran gravity (angle ${rod.a.toFixed(3)})`);
  // and over a full swing the energy stays put: released from horizontal,
  // the arm may reach the bottom (−π/2) and the mirrored top (−π) but never
  // rise above its release on the other side — no pump, no runaway
  let lo = 0, hi = 0;
  for (let i = 0; i < 240; i++) { dyn.step(DT); lo = Math.min(lo, rod.a); hi = Math.max(hi, rod.a); }
  assert.ok(lo < -1.4, `the arm never swung through the hang: lowest ${lo.toFixed(3)}`);
  assert.ok(hi <= 0.01, `the arm rose above its release — the solver pumped energy (max ${hi.toFixed(3)})`);
});

test('a bone limit stops the joint where the bone says, and only there', () => {
  // the limit is the bone's own: min −0.9, max 0.9, and a muscle forty times
  // the gravity torque pushing past it
  const rod = new Segment({ mass: 1, length: 0.4, x: 0, y: 2, angle: 0 });
  const anchor = new Segment({ mass: 1e9, length: 0.01, x: -0.2, y: 2, pinned: true });
  const dyn = new Dynamics({ gravity: G });
  dyn.add(anchor); dyn.add(rod);
  const j = dyn.joint({ parent: anchor, child: rod, pLocal: { x: 0, y: 0 }, cLocal: { x: -0.2, y: 0 }, min: -0.9, max: 0.9 });
  dyn.muscle(j, { kp: 20, kd: 0, cap: 40, target: () => 3.0 });
  for (let i = 0; i < 480; i++) dyn.step(DT);
  // a sustained 40-unit muscle holds the limit open by the bias's own
  // equilibrium share (τ·h_sub / (bias·I_eff) ≈ 0.003) — softness of the
  // solver, not of the bone, and it is bounded, not creeping
  assert.ok(rod.a <= 0.9 + 0.012, `the limit did not hold: angle ${rod.a.toFixed(3)}`);
  assert.ok(rod.a > 0.85, 'the limit never engaged: the muscle did not reach it');
});

test('a sole rests on the floor: contact holds the mass without sinking or skating', () => {
  const box = new Segment({ mass: 20, length: 0.3, x: 0, y: 0.15, angle: 0 });
  const dyn = new Dynamics({ gravity: G });
  dyn.add(box);
  dyn.contactFloor({ seg: box, lx: 0.1, ly: -0.15, mu: 0.86 });
  dyn.contactFloor({ seg: box, lx: -0.1, ly: -0.15, mu: 0.86 });
  for (let i = 0; i < 480; i++) dyn.step(DT);
  assert.ok(Math.abs(box.y - 0.15) < 0.01, `the body sank/rose to y=${box.y.toFixed(3)}`);
  assert.ok(Math.abs(box.vy) < 0.05, `the body is still moving vertically: vy=${box.vy.toFixed(3)}`);
  assert.ok(Math.abs(box.vx) < 0.05, `the body is skating: vx=${box.vx.toFixed(3)}`);
  assert.ok(Math.abs(box.w) < 0.05, `the body is spinning: w=${box.w.toFixed(3)}`);
});

test('a pushed body slides and friction stops it inside the friction cone', () => {
  const box = new Segment({ mass: 20, length: 0.3, x: 0, y: 0.15, angle: 0 });
  const dyn = new Dynamics({ gravity: G });
  dyn.add(box);
  dyn.contactFloor({ seg: box, lx: 0.1, ly: -0.15, mu: 0.86 });
  dyn.contactFloor({ seg: box, lx: -0.1, ly: -0.15, mu: 0.86 });
  box.vx = 3;
  const x0 = box.x;
  for (let i = 0; i < 240; i++) dyn.step(DT);
  const dist = Math.abs(box.x - x0);
  // v²/(2·μ·g) is the friction stop distance: 9/(2·0.86·9.81) ≈ 0.53 m
  assert.ok(box.vx < 0.3, `friction never stopped the slide: vx=${box.vx.toFixed(3)}`);
  assert.ok(dist < 1.2, `the slide ran ${dist.toFixed(2)} m, well past the friction stop`);
  assert.ok(dist > 0.2, `friction stopped it too hard: ${dist.toFixed(2)} m`);
});

test('two capsules resolve contact: a falling segment comes to rest on another, not through it', () => {
  const lower = new Segment({ mass: 30, length: 0.5, x: 0, y: 0.25, angle: 0, pinned: true, radius: 0.09 });
  const upper = new Segment({ mass: 8, length: 0.4, x: 0.02, y: 1.2, angle: 0, radius: 0.09 });
  upper.vy = -2;
  const dyn = new Dynamics({ gravity: G });
  dyn.add(lower); dyn.add(upper);
  const bc = new BodyContact({ a: lower, b: upper, radius: 0.09 });
  dyn.bodyContacts.push(bc);
  for (let i = 0; i < 240; i++) dyn.step(DT);
  const { c1, c2 } = bc.closestPoints();
  const gap = Math.hypot(c2.x - c1.x, c2.y - c1.y) - 2 * bc.radius;
  assert.ok(gap > -0.02, `the capsules interpenetrated by ${(-gap).toFixed(3)}`);
  assert.ok(Math.abs(upper.vy) < 0.4, `the falling segment never settled: vy=${upper.vy.toFixed(3)}`);
});

test('the solver is deterministic: the same frame is the same arithmetic', () => {
  const build = () => {
    const dyn = new Dynamics({ gravity: G });
    const a = new Segment({ mass: 3, length: 0.4, x: 0, y: 1.0, angle: 0.1 });
    const b = new Segment({ mass: 2, length: 0.3, x: 0.4, y: 1.0, angle: 0.1 });
    const anchor = new Segment({ mass: 1e9, length: 0.01, x: -0.2, y: 1.0, pinned: true });
    dyn.add(anchor); dyn.add(a); dyn.add(b);
    const j = dyn.joint({ parent: anchor, child: a, pLocal: { x: 0, y: 0 }, cLocal: { x: -0.2, y: 0 }, min: -3, max: 3 });
    dyn.joint({ parent: a, child: b, pLocal: { x: 0.2, y: 0 }, cLocal: { x: -0.15, y: 0 }, min: -3, max: 3 });
    dyn.muscle(j, { kp: 900, kd: 0, cap: 1e6, target: () => Math.sin(1.3) });
    dyn.contactFloor({ seg: b, lx: 0.15, ly: 0, mu: 0.86 });
    return { dyn, a, b };
  };
  const A = build(), B = build();
  for (let i = 0; i < 600; i++) { A.dyn.step(DT); B.dyn.step(DT); }
  assert.equal(A.a.x, B.a.x);
  assert.equal(A.a.a, B.a.a);
  assert.equal(A.b.w, B.b.w);
  assert.equal(A.a.vx, B.a.vx);
});

test('a muscle spring at the codebase rate is stable on the solver substep', () => {
  // the arm chain's stiffest servo is 34 rad/s; the muscle's k = rate². The
  // PD inside the solver's substeps must not ring: it settles onto the aim.
  const rod = new Segment({ mass: 2.2, length: 0.34, x: 0, y: 1.5, angle: 1.2 });
  const anchor = new Segment({ mass: 1e9, length: 0.01, x: -0.17, y: 1.5, pinned: true });
  const dyn = new Dynamics({ gravity: G });
  dyn.add(anchor); dyn.add(rod);
  const j = dyn.joint({ parent: anchor, child: rod, pLocal: { x: 0, y: 0 }, cLocal: { x: -0.17, y: 0 }, min: -8, max: 8 });
  // the same PD shape the arm servo ran: k = rate², damping 0.9·rate
  const rate = 34;
  dyn.muscle(j, { kp: rate * rate, kd: 0.9 * rate, cap: 1e6, target: () => 0.6 });
  let endW = 0;
  for (let i = 0; i < 480; i++) { dyn.step(DT); endW = Math.abs(rod.w); }
  assert.ok(Math.abs(rod.a - 0.6) < 0.06, `the muscle did not settle on its aim: angle ${rod.a.toFixed(3)}`);
  assert.ok(endW < 0.5, `the muscle never stilled: end ω ${endW.toFixed(2)}`);
});

test('the solver constants are the constants the fight runs on', () => {
  assert.equal(SOLVER.substeps, 8);
  assert.equal(SOLVER.iterations, 10);
  // the mass shares are the anatomy texts': the whole body is the sum
  const s = MASS_SHARE.pelvis + MASS_SHARE.abdomen + MASS_SHARE.thorax + MASS_SHARE.head
    + 2 * (MASS_SHARE.upper_arm + MASS_SHARE.forearm + MASS_SHARE.hand)
    + 2 * (MASS_SHARE.thigh + MASS_SHARE.shank + MASS_SHARE.foot);
  assert.ok(Math.abs(s - 1) < 0.005, `the mass shares sum to ${s.toFixed(3)}, not a body`);
});
