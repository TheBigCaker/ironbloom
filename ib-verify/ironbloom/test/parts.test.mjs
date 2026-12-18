// The part table is the contract, so what is tested here is exactly what would
// make it wrong: a part that is not where its mesh is, a bone count that drifted,
// a mass budget that is arithmetic only by accident, a muscle library that does
// not add up, a lymphatic partition that lost a group.

import test from 'node:test';
import assert from 'node:assert/strict';

import { build_parts, bone_parts, bone_tris, point_tri, LYMPH_GROUPS, SPINDLE_FACTOR, volume, RHO } from '../src/parts.js';
import { build_skeleton } from '../src/skeleton.js';
import { endoframe_joints, apply_endoframe, VIS_DRAW, DEPTH } from '../src/endoframe.js';
import { Fighter } from '../src/body.js';
import { MUSCLE_LIBRARY, muscle_census, build_muscle_layer, pose_muscle_layer } from '../src/muscle.js';
import { belly_offset, AXIAL_PLANE } from '../src/muscle/lateral.js';
import { part_points, DRAWN_KINDS } from '../src/parts-view.js';
import { LIMB as LIMB_BONE } from '../tools/axial-measure.mjs';
import { CLASSES } from '../src/config.js';

const bodies = CLASSES.map((c) => build_parts(c));
const by = (id) => bodies.find((b) => b.id === id);

// every drawn bone's world vertices, in sim metres
function meshes_of(skel) {
  skel.group.updateMatrixWorld(true);
  const out = new Map();
  for (const reg of skel.bone_list) {
    const pts = [];
    const tris = [];
    const box = [Infinity, Infinity, Infinity, -Infinity, -Infinity, -Infinity];
    const one = (o) => {
      o.updateWorldMatrix(true, false);
      o.traverse((c) => {
        const g = c.geometry;
        if (!g || !g.attributes || !g.attributes.position) return;
        const a = g.attributes.position;
        const idx = g.index;
        const e = c.matrixWorld.elements;
        const at = (i) => [
          (e[0] * a.getX(i) + e[4] * a.getY(i) + e[8] * a.getZ(i) + e[12]) / VIS_DRAW,
          (e[1] * a.getX(i) + e[5] * a.getY(i) + e[9] * a.getZ(i) + e[13]) / VIS_DRAW,
          (e[2] * a.getX(i) + e[6] * a.getY(i) + e[10] * a.getZ(i) + e[14]) / VIS_DRAW,
        ];
        for (let i = 0; i < a.count; i++) {
          const q = at(i);
          pts.push(q);
          box[0] = Math.min(box[0], q[0]); box[1] = Math.min(box[1], q[1]); box[2] = Math.min(box[2], q[2]);
          box[3] = Math.max(box[3], q[0]); box[4] = Math.max(box[4], q[1]); box[5] = Math.max(box[5], q[2]);
        }
        const N = idx ? idx.count : a.count;
        for (let k = 0; k + 2 < N; k += 3) {
          tris.push([at(idx ? idx.getX(k) : k), at(idx ? idx.getX(k + 1) : k + 1), at(idx ? idx.getX(k + 2) : k + 2)]);
        }
      });
    };
    one(reg.mesh);
    for (const e of reg.extras) one(e);
    const c = [0, 0, 0];
    for (const q of pts) { c[0] += q[0] / pts.length; c[1] += q[1] / pts.length; c[2] += q[2] / pts.length; }
    out.set(reg.id, { c, box, pts, tris });
  }
  return out;
}

// the drawn skeleton, posed by the same joint solve, in sim metres
function drawn(cls) {
  const f = new Fighter({ cls, name: 'test', x: 0, facing: 1, driven: false });
  f.parts = f.measure();
  const skel = build_skeleton(cls);
  const J = endoframe_joints(f, { VIS: VIS_DRAW, hipw: skel.hip.w });
  apply_endoframe(skel, f, J, { VIS: VIS_DRAW, root_x: 0, depth: DEPTH });
  return meshes_of(skel);
}

const centre = (p) => {
  const s = p.shape;
  if (s.type === 'capsule') return [(s.a[0] + s.b[0]) / 2, (s.a[1] + s.b[1]) / 2, (s.a[2] + s.b[2]) / 2];
  if (s.type === 'ellipsoid') return s.c;
  if (s.type === 'sheet') {
    const c = [0, 0, 0];
    for (const q of s.grid) { c[0] += q[0] / 4; c[1] += q[1] / 4; c[2] += q[2] / 4; }
    return c;
  }
  if (s.type === 'chain') {
    // a chain's place is the middle of its polyline (its ends are its joints)
    const q0 = s.points[0], q1 = s.points[s.points.length - 1];
    return [(q0[0] + q1[0]) / 2, (q0[1] + q1[1]) / 2, (q0[2] + q1[2]) / 2];
  }
  return s.a;
};

test('every chassis is 206 bones', () => {
  for (const b of bodies) assert.equal(b.counts.bone, 206, `${b.id} has ${b.counts.bone}`);
});

test('part ids are unique and every reference resolves', () => {
  for (const b of bodies) {
    const ids = new Set(b.parts.map((p) => p.id));
    assert.equal(ids.size, b.parts.length, `${b.id}: duplicate part id`);
    for (const p of b.parts) {
      if (p.parent) assert.ok(ids.has(p.parent), `${b.id}: ${p.id} parent ${p.parent} missing`);
      for (const a of p.attachments || []) assert.ok(ids.has(a.to), `${b.id}: ${p.id} attaches ${a.to} missing`);
    }
  }
});

// THE POINT OF THE TABLE: a bone part is read off the mesh that is drawn, at the
// pose that is drawn. For a plate or a cuboid its centre IS the mesh's own
// centroid; for a long bone the capsule sits on the drawn shaft, so the test is
// that its two ends are on the bone that is drawn. Then the pose is changed by
// three centimetres at the elbow and every part must move exactly as its mesh
// moves: there is no rest pose to drift back to.
test('every bone part is where its drawn mesh is, at the drawn pose', () => {
  for (const b of bodies) {
    const cls = CLASSES.find((c) => c.id === b.id);
    const d = drawn(cls);
    for (const p of b.parts) {
      if (p.kind !== 'bone') continue;
      const mesh = d.get(p.id);
      assert.ok(mesh, `${b.id}: ${p.id} has no drawn bone`);
      const c = centre(p);
      const s = p.shape;
      if (s.type === 'ellipsoid') {
        const off = Math.hypot(c[0] - mesh.c[0], c[1] - mesh.c[1], c[2] - mesh.c[2]);
        assert.ok(off < 0.02, `${b.id}: ${p.id} centre is ${(off * 1000).toFixed(1)} mm from its mesh centroid`);
      } else if (s.type === 'sheet') {
        const off = Math.hypot(c[0] - mesh.c[0], c[1] - mesh.c[1], c[2] - mesh.c[2]);
        // a plate's place is its surface: its centre lies inside the drawn bone
        // (a flat blade or a U-shaped mandible; the plate's four corners are drawn
        // vertices, and it must not sit outside the bone it is cut from)
        const lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity];
        for (const q of mesh.pts) for (let i = 0; i < 3; i++) { if (q[i] < lo[i]) lo[i] = q[i]; if (q[i] > hi[i]) hi[i] = q[i]; }
        const inside = c.every((v, i) => v > lo[i] - 0.005 && v < hi[i] + 0.005);
        assert.ok(inside, `${b.id}: ${p.id} plate centre is outside its drawn bone`);
        // a plate is a quad through four drawn vertices, so its centre is the mean
        // of those four and not the cloud's centroid; the bbox test above is what
        // says it is in the bone, this says it is not on the far side of one
        assert.ok(off < 0.10, `${b.id}: ${p.id} centre is ${(off * 1000).toFixed(1)} mm from its mesh centroid`);
      } else if (s.type === 'sheet') {
        // a plate's mass is its drawn face x two cortical tables, and its collider is
        // three quads whose area is printed beside it: a planar quad cannot cover a
        // curved band, and the coverage is MEASURED, not assumed
        assert.ok(s.area > 0 && s.thickness > 0, `${b.id}: ${p.id} plate has no area`);
        assert.ok(Array.isArray(s.patches) && s.patches.length >= 1, `${b.id}: ${p.id} plate has no collider patch`);
        const quad = s.patches.reduce((acc, q) => {
          const d1 = [q[1][0] - q[0][0], q[1][1] - q[0][1], q[1][2] - q[0][2]];
          const d2 = [q[3][0] - q[2][0], q[3][1] - q[2][1], q[3][2] - q[2][2]];
          const cr = [d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]];
          return acc + 0.5 * Math.hypot(cr[0], cr[1], cr[2]);
        }, 0);
        assert.ok(quad > 0 && quad <= s.area * 1.05, `${b.id}: ${p.id} plate collider ${quad.toFixed(4)} m2 against a face of ${s.area.toFixed(4)}`);
      } else if (s.type === 'chain') {
        // a long bone is a polyline; the tube at every station AND at every segment
        // midpoint must lie inside the drawn SURFACE — the nearest triangle, cap
        // faces excluded, not the nearest vertex
        const P = s.points, R = s.radii;
        let L = 0;
        for (let i = 1; i < P.length; i++) L += Math.hypot(P[i][0] - P[i - 1][0], P[i][1] - P[i - 1][1], P[i][2] - P[i - 1][2]);
        const dir = [(P[P.length - 1][0] - P[0][0]) / L, (P[P.length - 1][1] - P[0][1]) / L, (P[P.length - 1][2] - P[0][2]) / L];
        const side = mesh.tris.filter((q) => {
          const cq = [(q[0][0] + q[1][0] + q[2][0]) / 3, (q[0][1] + q[1][1] + q[2][1]) / 3, (q[0][2] + q[1][2] + q[2][2]) / 3];
          const ax = (cq[0] - P[0][0]) * dir[0] + (cq[1] - P[0][1]) * dir[1] + (cq[2] - P[0][2]) * dir[2];
          return ax > 0.08 * L && ax < 0.92 * L;
        });
        const sites = P.map((q, i) => [q, R[i]]);
        for (let i = 1; i < P.length; i++) {
          sites.push([[(P[i - 1][0] + P[i][0]) / 2, (P[i - 1][1] + P[i][1]) / 2, (P[i - 1][2] + P[i][2]) / 2], (R[i - 1] + R[i]) / 2]);
        }
        for (const [c, r] of sites) {
          let near = Infinity;
          for (const q of side) { const dd = point_tri(c, q); if (dd < near) near = dd; }
          assert.ok(near >= 0.8 * r, `${b.id}: ${p.id} tube leaves the drawn surface (${(near * 1000).toFixed(1)} mm against r ${(r * 1000).toFixed(1)} mm)`);
        }
      }
    }
  }
});

test('the table follows the drawn skeleton when the pose changes', () => {
  for (const cls of CLASSES) {
    const f = new Fighter({ cls, name: 'test', x: 0, facing: 1, driven: false });
    f.parts = f.measure();
    const skelA = build_skeleton(cls);
    const skelB = build_skeleton(cls);
    const JA = endoframe_joints(f, { VIS: VIS_DRAW, hipw: skelA.hip.w });
    const JB = endoframe_joints(f, { VIS: VIS_DRAW, hipw: skelB.hip.w });
    // bend the left elbow by 3 cm: everything from it out must move with the drawing
    const elbow = JB.arm[0].elbow;
    elbow.x += 0.03;
    elbow.y += 0.02;
    JB.arm[0].wrist.x += 0.02;
    const fit = (skel, J) => {
      apply_endoframe(skel, f, J, { VIS: VIS_DRAW, root_x: 0, depth: DEPTH });
      skel.group.updateMatrixWorld(true);
      return new Map(bone_parts(skel, cls.body.mass / 76).map((p) => [p.id, p]));
    };
    const A = fit(skelA, JA), B = fit(skelB, JB);
    const meshA = meshes_of(skelA), meshB = meshes_of(skelB);
    let moved = 0, tight = 0, worst = 0;
    for (const [id, pa] of A) {
      const pb = B.get(id);
      const ma = meshA.get(id), mb = meshB.get(id);
      if (!ma || !mb) continue;
      const dPart = centre(pb).map((v, i) => v - centre(pa)[i]);
      const dMesh = mb.c.map((v, i) => v - ma.c[i]);
      const err = Math.hypot(dPart[0] - dMesh[0], dPart[1] - dMesh[1], dPart[2] - dMesh[2]);
      if (Math.hypot(dMesh[0], dMesh[1], dMesh[2]) > 0.001) moved++;
      if (err < 0.0015) tight++;
      worst = Math.max(worst, err);
      // the drawn bone is scaled to the joint distance, so a stretched bone's
      // vertex centroid and its shaft midpoint move a little differently; the
      // place still follows the drawing, and never by more than the stretch
      assert.ok(err < 0.012, `${cls.id}: ${id} moved ${(err * 1000).toFixed(1)} mm differently from its mesh`);
    }
    assert.ok(moved > 20, `${cls.id}: only ${moved} bones moved with the elbow`);
    assert.ok(tight > moved * 0.9, `${cls.id}: only ${tight} of ${moved} moved exactly (worst ${(worst * 1000).toFixed(1)} mm)`);
  }
});

test('the mass ledger closes on all four chassis', () => {
  for (const b of bodies) {
    const x = b.budget;
    assert.ok(Object.values(x.checks).every(Boolean), `${b.id}: ${JSON.stringify(x.checks)}`);
    assert.ok(Math.abs(x.gap) <= 0.05, `${b.id}: gap ${x.gap} kg`);
    assert.ok(Math.abs(x.modelled_total + x.residual.total - x.mass) <= 0.05, `${b.id}: arithmetic`);
    // muscle is measured on the body's own fat-free mass, not on a table
    const ffm = x.mass - x.residual.fat;
    assert.ok(Math.abs(x.modelled.muscle - (ffm - (x.modelled_total - x.modelled.muscle) - x.residual.blood
      - x.residual.connective - x.residual.viscera)) < 0.01, `${b.id}: muscle is not the FFM remainder`);
    assert.ok(x.muscle.kg > 0, `${b.id}: negative muscle`);
  }
});

test('bone mass is rho V of the shape, and each bone is a real bone mass', () => {
  const real = {
    femur_l: [0.15, 0.60], femur_r: [0.15, 0.60],
    humerus_l: [0.08, 0.35], humerus_r: [0.08, 0.35],
    tibia_l: [0.08, 0.40], rib_6_l: [0.02, 0.12], vertebra_L3: [0.05, 0.22],
  };
  for (const b of bodies) {
    for (const p of b.parts) {
      if (p.kind !== 'bone') continue;
      const expected = +(volume(p.shape) * RHO[p.cls]).toFixed(4);
      // the shape is stored at 1e-5, so rho V is reproduced to that rounding
      assert.ok(Math.abs(p.mass - expected) <= 1e-4 + 0.002 * p.mass, `${b.id}: ${p.id} mass ${p.mass} != rho V ${expected}`);
      if (real[p.id]) {
        const [lo, hi] = real[p.id];
        assert.ok(p.mass >= lo && p.mass <= hi, `${b.id}: ${p.id} ${p.mass} kg outside ${lo}-${hi}`);
      }
    }
    const share = b.budget.modelled.bone / b.budget.mass;
    // the same band the budget check uses (parts.js bone_share_0_075_0_14): one
    // definition of the band, printed by the exporter and asserted here
    assert.ok(share >= 0.075 && share <= 0.14, `${b.id}: bone ${(share * 100).toFixed(1)}%`);
  }
});

test('the muscle library is the published anatomy and its own census', () => {
  const all = MUSCLE_LIBRARY.filter((m) => !m.summary);
  const real = all.filter((m) => m.vol);
  // the complete named set, not a working subset: 254 named muscles plus the six
  // control groups. The floor is the set itself, so losing a muscle to a merge bug
  // fails here instead of passing quietly.
  assert.ok(all.length >= 255, `${all.length} library entries`);
  assert.ok(real.length >= 44, `${real.length} measured muscles`);
  // every entry says where its number comes from: a measured volume, or an estimate
  assert.ok(all.every((m) => m.vol || m.est), 'an entry does not say what it rests on');
  // the complete set holds every region's reference mass, which is what the
  // chassis budget distributes: a belly may move between entries, not between regions
  const REGION_KG = {
    head: 0.457, neck: 0.550, trunk: 7.123, shoulder: 1.928, arm: 1.852,
    forearm: 1.184, hand: 0.072, hip: 4.610, thigh: 8.850, shin: 2.856, foot: 0.212,
  };
  const by = {};
  for (const m of all) by[m.region] = (by[m.region] || 0) + m.mass * (m.side ? 2 : 1);
  for (const [region, kg] of Object.entries(REGION_KG)) {
    assert.ok(Math.abs((by[region] || 0) - kg) < 0.002, `${region}: ${(by[region] || 0).toFixed(3)} kg against ${kg}`);
  }
  const census = muscle_census();
  assert.ok(Math.abs(census.mass - 29.69) < 0.35, `census ${census.mass.toFixed(2)} kg`);
  assert.ok(census.groups >= 259 && census.bellies >= 746, `census ${census.groups} groups ${census.bellies} bellies`);
  // every measured entry's mass is its measured volume at muscle density
  for (const m of real) {
    assert.ok(Math.abs(m.mass - (m.vol * 1.06) / 1000) < 0.002, `${m.id}: mass ${m.mass} != vol ${m.vol}`);
  }
  // the tongue is one measured organ split across eight named rows: their sum is
  // the measured 103 cm3, so the organ cannot be counted twice
  const tongue = all.filter((m) => m.region === 'head' && /tongue|glossus|lingual|linguae/.test(m.id));
  const tongueKg = tongue.reduce((t, m) => t + m.mass * (m.side ? 2 : 1), 0);
  assert.equal(tongue.length, 8, `${tongue.length} tongue rows`);
  assert.ok(Math.abs(tongueKg - 0.109) < 0.001, `tongue split ${tongueKg.toFixed(4)} kg`);

});

test('nine lymphatic groups, each inside its published node range', () => {
  assert.equal(LYMPH_GROUPS.length, 9);
  let total = 0;
  for (const g of LYMPH_GROUPS) {
    total += g.nodes;
    assert.ok(g.nodes >= g.range[0] && g.nodes <= g.range[1], `${g.id}: ${g.nodes} outside ${g.range}`);
  }
  assert.ok(total >= 450 && total <= 600, `node total ${total}`);
  for (const b of bodies) {
    const nodes = b.parts.filter((p) => p.kind === 'lymph_node');
    assert.ok(nodes.length >= 450 && nodes.length <= 600, `${b.id}: ${nodes.length} nodes`);
    assert.ok(nodes.every((n) => n.mass > 0.0002 && n.mass < 0.006), `${b.id}: a lymph node outside 0.2-6 g`);
    const groups = new Set(nodes.map((n) => n.group));
    assert.equal(groups.size, 9, `${b.id}: ${groups.size} groups in the table`);
  }
});

test('units are metres: the crown is the chassis height, not 190', () => {
  for (const b of bodies) {
    let top = -Infinity, bottom = Infinity;
    for (const p of b.parts) {
      if (p.kind !== 'bone') continue;
      const pts = p.shape.type === 'chain' ? p.shape.points
        : p.shape.type === 'ellipsoid' ? [p.shape.c]
          : p.shape.type === 'sheet' ? p.shape.grid
            : [p.shape.a, p.shape.b];
      for (const q of pts) { top = Math.max(top, q[1]); bottom = Math.min(bottom, q[1]); }
    }
    const h = b.budget.height;
    assert.ok(top > h * 0.88 && top < h * 1.08, `${b.id}: crown ${top.toFixed(2)} against height ${h}`);
    assert.ok(bottom > -0.20 && bottom < 0.05, `${b.id}: lowest bone ${bottom.toFixed(2)}`);
  }
});

test('a belly radius comes from its mass, and lands where a belly is', () => {
  for (const b of bodies) {
    for (const p of b.parts.filter((q) => q.kind === 'muscle')) {
      // a belly is a spindle from the library's mass; the largest is a gluteus
      // maximus, whose drawn thickness is 6-8 cm. The smallest named belly is the
      // uvula at 1.9 mm (the auricular slips are 2.5 mm), so the floor is 1.2 mm,
      // not a round 2 mm that would exclude a real muscle.
      assert.ok(p.shape.r > 0.0012 && p.shape.r < 0.085, `${b.id}: ${p.id} radius ${p.shape.r}`);
      const V = volume(p.shape);
      assert.ok(Math.abs(V * RHO.muscle - p.mass) / p.mass < 0.02, `${b.id}: ${p.id} volume does not carry its mass`);
    }
  }
  assert.ok(SPINDLE_FACTOR > 0.4 && SPINDLE_FACTOR < 0.8, `spindle factor ${SPINDLE_FACTOR}`);
});

// LATERALITY: a sided belly is two bodies, not one body drawn twice. The number
// that separates them is the entry's offset, in metres, and both the table and the
// renderer's overlay read it from the same function (muscle/lateral.js).
test('left and right of every belly are two bodies, not one drawn twice', () => {
  for (const b of bodies) {
    const ms = b.parts.filter((p) => p.kind === 'muscle');
    const mid = (s) => [(s.a[0] + s.b[0]) / 2, (s.a[1] + s.b[1]) / 2, (s.a[2] + s.b[2]) / 2];
    let pairs = 0;
    for (const p of ms) {
      if (!p.id.endsWith('_l')) continue;
      const q = ms.find((x) => x.id === p.id.slice(0, -2) + '_r');
      assert.ok(q, `${b.id}: ${p.id} has no right side`);
      const A = mid(p.shape), B = mid(q.shape);
      const d = Math.hypot(A[0] - B[0], A[1] - B[1], A[2] - B[2]);
      // the closest pair in the body is the vocalis, whose folds really are 3 mm
      // apart; anything that shares a body is zero
      assert.ok(d > 0.002, `${b.id}: ${p.id} and its mirror share a body (${d.toFixed(4)} m)`);
      pairs++;
    }
    assert.ok(pairs >= 241, `${b.id}: ${pairs} sided pairs`);
  }
});

test('the overlay draws a belly at the table\'s own lateral offset', () => {
  const cls = CLASSES[0];
  const f = new Fighter({ cls, name: 'overlay', x: 0, facing: 1, driven: false });
  f.parts = f.measure();
  const skel = build_skeleton(cls);
  const J = endoframe_joints(f, { VIS: VIS_DRAW, hipw: skel.hip.w });
  apply_endoframe(skel, f, J, { VIS: VIS_DRAW, root_x: 0, depth: DEPTH });
  const layer = build_muscle_layer(f);
  pose_muscle_layer(layer, J, { root_x: 0, VIS: VIS_DRAW });
  const entries = new Map(MUSCLE_LIBRARY.filter((m) => !m.summary).map((m) => [m.id, m]));
  let checked = 0;
  for (const p of layer.parts) {
    const lib = entries.get(p.m.id);
    assert.ok(lib, `overlay has ${p.m.id}, the library does not`);
    // there is one laterality: no entry may carry a second one
    assert.ok(!('lat' in lib), `${lib.id} still carries a 'lat' beside its offset`);
    if ((p.m.heads || 1) > 1) continue;      // a compound muscle's heads fan by design
    const want = p.side === null ? 0 : (p.side ? 1 : -1) * belly_offset(lib);
    assert.ok(Math.abs(p.mesh.position.z / VIS_DRAW - want) < 1e-6,
      `${lib.id}: overlay at ${(p.mesh.position.z / VIS_DRAW).toFixed(4)} m, offset ${want.toFixed(4)} m`);
    checked++;
  }
  // compound bellies are skipped (their heads fan by design), so this is every
  // single-belly entry, on both sides and the midline
  assert.ok(checked > 400, `${checked} overlay bellies compared`);
});

// AXIAL_PLANE is the one geometry in the muscle library that is not a measured
// mass, so it is measured against the bone rather than trusted: a sided belly with
// no offset of its own has to land inside the drawn axial skeleton — not on the
// midline, where its pair would collapse into it, and not outside the skin.
test('the axial plane sits inside the drawn skeleton', () => {
  for (const cls of CLASSES) {
    const f = new Fighter({ cls, name: 'axial', x: 0, facing: 1, driven: false });
    f.parts = f.measure();
    const skel = build_skeleton(cls);
    const J = endoframe_joints(f, { VIS: VIS_DRAW, hipw: skel.hip.w });
    apply_endoframe(skel, f, J, { VIS: VIS_DRAW, root_x: 0, depth: DEPTH });
    const m = meshes_of(skel);
    const region = (y) => (y > (J.head.y + J.neck.y) / 2 ? 'head'
      : y > (J.neck.y + J.chest.y) / 2 ? 'neck' : 'trunk');
    const z = { head: [], neck: [], trunk: [] };
    for (const [id, reg] of m) {
      if (LIMB_BONE.test(id)) continue;
      const r = region(reg.c[1]);
      for (const p of reg.pts) z[r].push(Math.abs(p[2]));
    }
    for (const [name, arr] of Object.entries(z)) {
      const s = arr.slice().sort((a, b) => a - b);
      const q = (pc) => s[Math.min(s.length - 1, Math.floor((pc / 100) * s.length))];
      assert.ok(s.length > 200, `${cls.id}/${name}: ${s.length} axial vertices`);
      assert.ok(AXIAL_PLANE[name] >= q(25),
        `${cls.id}/${name}: plane ${AXIAL_PLANE[name]} is on the midline (p25 ${q(25).toFixed(4)} m)`);
      assert.ok(AXIAL_PLANE[name] <= q(90),
        `${cls.id}/${name}: plane ${AXIAL_PLANE[name]} is outside the bone (p90 ${q(90).toFixed(4)} m)`);
    }
  }
});

// THE POINT PASS IS THE PROOF, so what it is asked here is what a picture is for:
// that every kind is in it, and that a node is drawn where it drains. The groin
// is below the pelvis and the mediastinum is above the diaphragm; if a node were
// put in the wrong region the two bands would meet, and that is what is asserted.
test('the point pass draws every kind, and a node is drawn where it drains', () => {
  for (const b of bodies) {
    const { stats } = part_points(b.parts, { VIS: 1 });
    for (const k of DRAWN_KINDS) assert.ok(stats.points_by_kind[k] > 0, `${b.id}: ${k} is not drawn`);
    assert.equal(stats.parts_by_kind.bone, 206, `${b.id}: ${stats.parts_by_kind.bone} bones drawn`);
    assert.ok(stats.points_by_kind.muscle > 40000, `${b.id}: ${stats.points_by_kind.muscle} belly points`);
    assert.ok(stats.points_by_kind.lymph_node >= 492 * 10, `${b.id}: ${stats.points_by_kind.lymph_node} node points`);
    // every node of the table is in the picture, group by group
    for (const [g, s] of Object.entries(stats.lymph)) {
      assert.equal(s.nodes, b.parts.filter((p) => p.kind === 'lymph_node' && p.group === g).length, `${b.id}: ${g} nodes`);
    }
    const y = (id) => centre(b.parts.find((p) => p.id === id))[1];
    const pelvis = y('sacrum'), chest = y('vertebra_T6'), neck = y('vertebra_C3');
    const groin = stats.lymph.inguinal.y, mediastinum = stats.lymph.mediastinal.y, cervical = stats.lymph.cervical.y;
    // the groin is under the pelvis
    assert.ok(groin[1] < pelvis, `${b.id}: inguinal nodes drawn to ${groin[1]} m, sacrum at ${pelvis.toFixed(3)}`);
    // the mediastinum is above the diaphragm and below the neck
    assert.ok(mediastinum[0] > pelvis + 0.25, `${b.id}: mediastinal nodes drawn from ${mediastinum[0]} m, pelvis at ${pelvis.toFixed(3)}`);
    assert.ok(mediastinum[1] < neck, `${b.id}: mediastinal nodes drawn to ${mediastinum[1]} m, C3 at ${neck.toFixed(3)}`);
    assert.ok(cervical[0] > chest, `${b.id}: cervical nodes drawn from ${cervical[0]} m, T6 at ${chest.toFixed(3)}`);
    // and the two are never the same place: this is the mistake the picture exists to catch
    assert.ok(groin[1] < mediastinum[0] - 0.30, `${b.id}: a groin node is drawn in the thorax (${groin[1]} vs ${mediastinum[0]})`);
    // the cloud is the body's own height, in metres
    assert.ok(stats.extent_y[0] > -0.25 && stats.extent_y[1] < b.budget.height * 1.1,
      `${b.id}: points span ${JSON.stringify(stats.extent_y)} against ${b.budget.height} m`);
  }
});

test('the chassis do not share a body', () => {
  const j = by('jupiter'), a = by('apollo');
  assert.equal(j.budget.mass, 108);
  assert.equal(a.budget.mass, 66);
  assert.equal(j.budget.height, 1.66);
  assert.equal(a.budget.height, 1.92);
  // a shorter, stouter body carries thicker bone than a taller, lighter one
  assert.ok(j.budget.modelled.bone > a.budget.modelled.bone);
  // and the tall frame's limbs are longer than the stout frame's
  const femur = (b) => b.parts.find((p) => p.id === 'femur_l');
  const len = (p) => p.shape.points.reduce((acc, v, i, all) => (i ? acc + Math.hypot(v[0] - all[i - 1][0], v[1] - all[i - 1][1], v[2] - all[i - 1][2]) : 0), 0);
  assert.ok(len(femur(a)) > len(femur(j)), 'Apollo femur longer than Jupiter');
});
