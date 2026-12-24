// THE MUSCLE LAYER DRAWS EVERY BELLY THE SIMULATION PULLS WITH. One library,
// two consumers: tissue.js turns each entry into the contractile model, the
// renderer turns the same entry into a body hung between its origin and its
// insertion. These guards run the layer headless — build the bellies, pose
// them against a complete joint table, and count what shows.
import test from 'node:test';
import assert from 'node:assert/strict';
import { MUSCLE_LIBRARY, muscle_spec, build_muscle_layer, pose_muscle_layer, muscle_census } from '../src/muscle.js';
import { frame_of } from '../src/skeleton.js';

const FASCIA_SLEEVES = new Set(['brachial', 'antebrachial', 'lata', 'crural']);

// a joint table with every name the library attaches to, solved the way the
// renderer's own J is: a point per name, one per side where the entry is sided.
// The points are distinct per name, so a belly whose joints resolve still has
// a length to stretch across. The sleeve joints ride along too.
const JOINTS = {};
for (const lib of MUSCLE_LIBRARY) {
  for (const name of [lib.origin, lib.insert]) {
    if (JOINTS[name]) continue;
    const i = Object.keys(JOINTS).length;
    const p = { x: (i % 5) * 0.31 - 0.62, y: (i % 7) * 0.23 };
    JOINTS[name] = lib.side ? [p, { x: -p.x, y: p.y }] : p;
  }
}
for (const name of ['shoulder', 'elbow', 'wrist', 'hip', 'knee', 'ankle', 'sacrum', 'thoracic', 'heel', 'toe']) {
  if (!JOINTS[name]) JOINTS[name] = [{ x: -0.3, y: -0.3 }, { x: 0.3, y: -0.3 }];
}

test('every belly in the library builds, and no two bellies share a shape', () => {
  const layer = build_muscle_layer(frame_of({ id: 'jupiter' }));
  const want = MUSCLE_LIBRARY.reduce((n, x) => n + (x.side ? 2 : 1) * (x.heads || 1), 0);
  assert.equal(layer.parts.length, want, 'the library and the layer disagree on belly count');
  const geos = new Set(layer.parts.map((p) => p.mesh.geometry));
  const wantGeos = MUSCLE_LIBRARY.reduce((n, x) => n + (x.heads || 1), 0);
  assert.equal(geos.size, wantGeos, 'the bellies collapsed back into one shared sausage');
  for (const p of layer.parts) {
    assert.ok(p.mesh.geometry.getAttribute('color'), `${p.m.id}: no vertex colour — tendon and belly cannot read apart`);
  }
});

test('every belly poses visible against a complete joint table', () => {
  const layer = build_muscle_layer(frame_of({ id: 'susanoo' }));
  pose_muscle_layer(layer, JOINTS, { root_x: 0, VIS: 2.35, depth: 0.28 });
  const hidden = layer.parts.filter((p) => !p.mesh.visible).map((p) => `${p.m.origin}->${p.m.insert}`);
  assert.deepEqual(hidden, [], `hidden bellies: ${[...new Set(hidden)].join(', ')}`);
});

test('each limb compartment is wrapped in its fascia sleeve, posed like the bellies', () => {
  const layer = build_muscle_layer(frame_of({ id: 'jupiter' }));
  // brachial, antebrachial, lata, crural — one sleeve a side, plus the flat
  // sheets the fascia class owns: the thoracolumbar down the back of the
  // trunk, the plantar under each foot
  const sleeves = layer.sheaths.parts.filter((s) => FASCIA_SLEEVES.has(s.id));
  assert.equal(sleeves.length, 8, 'a limb compartment lost its wrapper');
  const sheets = layer.sheaths.parts.filter((s) => !FASCIA_SLEEVES.has(s.id));
  assert.deepEqual(sheets.map((s) => s.id).sort(), ['plantar', 'plantar', 'thoracolumbar'],
    'the flat fascia sheets are not all there');
  for (const s of layer.sheaths.parts) {
    assert.ok(JOINTS[s.origin] && JOINTS[s.insert], `${s.id}: the sleeve has no joint to hang on`);
  }
  pose_muscle_layer(layer, JOINTS, { root_x: 0, VIS: 2.35, depth: 0.28 });
  const hidden = layer.sheaths.parts.filter((s) => !s.mesh.visible).length;
  assert.equal(hidden, 0, 'a fascia sleeve failed to pose');
});

test('a belly carries its own tendons: thin cords at the ends, belly between', () => {
  const layer = build_muscle_layer(frame_of({ id: 'jupiter' }));
  const p = layer.parts.find((x) => x.m.id === 'biceps' && x.side === 0);
  const pos = p.mesh.geometry.getAttribute('position');
  const col = p.mesh.geometry.getAttribute('color');
  // rings run 0..1 along Y; the first ring is tendon at the origin, the middle
  // ring is belly. The belly rings must be fatter than the tendon rings.
  let minR = Infinity, maxR = 0;
  const rings = pos.count / 12;
  const ringR = (r) => Math.hypot(pos.getX(r * 12), pos.getZ(r * 12));
  for (let r = 0; r < rings; r++) {
    const x = pos.getX(r * 12), z = pos.getZ(r * 12);
    const d = Math.hypot(x, z / 0.78);
    if (r === 0 || r === rings - 1) minR = Math.min(minR, d);
    maxR = Math.max(maxR, d);
  }
  assert.ok(maxR > minR * 2, 'the belly does not bulge past its own tendon cords');
  assert.ok(col, 'no colours');
});

test('the heads of a compound muscle converge on one insertion', () => {
  const layer = build_muscle_layer(frame_of({ id: 'jupiter' }));
  const heads = layer.parts.filter((p) => p.m.id === 'quadriceps' && p.side === 0);
  assert.equal(heads.length, 4, 'the quadriceps did not build four heads');
  const spreadAt = (u) => {
    const xs = heads.map((h) => {
      const pos = h.mesh.geometry.getAttribute('position');
      // the ring nearest u along the belly, sampled at segment 0
      const rings = pos.count / 14;
      const r = Math.round(u * (rings - 1));
      return pos.getX(r * 14);
    });
    return Math.max(...xs) - Math.min(...xs);
  };
  const atOrigin = spreadAt(0), atInsertion = spreadAt(1);
  assert.ok(atOrigin > atInsertion, 'the heads do not converge: the fan runs the wrong way');
});

test('the frame changes the muscle, as the mass table says it must', () => {
  const male = muscle_census({ id: 'jupiter', frame: { build: 'base' }, S: { female: false } });
  const female = muscle_census({ id: 'persephone', frame: { build: 'base' }, S: { female: true } });
  assert.ok(female.mass < male.mass, 'the frames carried identical contractile mass');
  assert.ok(male.bellies === female.bellies, 'the anatomy itself changed between frames');
});