// LAYERS 2.5 THROUGH 5 — VISCERA, VEINS, GLANDS, NERVES.
//
// The organ layer draws the manifesto's own table (organs.js): every organ is
// the one the audit names, sized by the litres it claims and placed where its
// region says it sits. The vein layer draws the venous tree, the gland layer
// the body's three endocrine views, the nerve layer the trunks the conduction
// model runs — and every vessel, gland and trunk on screen is a Tissue the
// body's tissue list owns: one library, two consumers, the same rule the
// muscle layer lives by.
//
// Nothing here is invented: an organ with no entry in organs.js has no mesh,
// a vessel with no Vein behind it has no tube, and a nerve with no Nerve in
// the body has no cord.
import * as THREE from '../vendor/three.module.js';
import { organ_specs } from './organs.js';
import { SPINAL_FAMILIES } from './tissue.js';
import { compartment_radius } from './muscle.js';
import { frame_of } from './skeleton.js';

const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);
const UP = new THREE.Vector3(0, 1, 0);

// ---- shared geometry helpers ----------------------------------------------

// merge two indexed geometries down to the attributes this body colours: a
// mesh in this game carries position, normal and its own vertex colour, and
// nothing else
function merge(a, b) {
  const pos = new Float32Array(a.getAttribute('position').array.length + b.getAttribute('position').array.length);
  const norm = new Float32Array(a.getAttribute('normal').array.length + b.getAttribute('normal').array.length);
  const idx = new Uint16Array(a.getIndex().array.length + b.getIndex().array.length);
  pos.set(a.getAttribute('position').array, 0);
  pos.set(b.getAttribute('position').array, a.getAttribute('position').array.length);
  norm.set(a.getAttribute('normal').array, 0);
  norm.set(b.getAttribute('normal').array, a.getAttribute('normal').array.length);
  idx.set(a.getIndex().array, 0);
  const off = a.getAttribute('position').count;
  for (let i = 0; i < b.getIndex().array.length; i++) idx[a.getIndex().array.length + i] = b.getIndex().array[i] + off;
  const out = new THREE.BufferGeometry();
  out.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  out.setAttribute('normal', new THREE.BufferAttribute(norm, 3));
  out.setIndex(new THREE.BufferAttribute(idx, 1));
  return out;
}

// colour a geometry by how far each vertex sits from its own midline: the
// belly of an organ reads rounded the way a belly of muscle does — the
// surface tone facing out, the deep tone where the wall turns in
function tint(geo, surface, deep) {
  const pos = geo.getAttribute('position');
  const col = new Float32Array(pos.count * 3);
  const S = new THREE.Color(surface), D = new THREE.Color(deep), c = new THREE.Color();
  for (let i = 0; i < pos.count; i++) {
    const d = clamp(Math.hypot(pos.getX(i), pos.getY(i) - 0.5, pos.getZ(i)) * 1.6, 0, 1);
    c.copy(D).lerp(S, d);
    col[i * 3] = c.r; col[i * 3 + 1] = c.g; col[i * 3 + 2] = c.b;
  }
  geo.setAttribute('color', new THREE.BufferAttribute(col, 3));
  geo.computeVertexNormals();
  return geo;
}

// every closed shape is 0..1 along Y, the way the bellies and the sheaths are:
// the pose hangs 0 on the anchor and 1 on the far end, or the organ just sits
function sphere(surface, deep) {
  const g = new THREE.SphereGeometry(1, 14, 10);
  g.translate(0, 0.5, 0);
  return tint(g, surface, deep);
}

function tube(surface, deep, taper = 0.85) {
  const g = new THREE.CylinderGeometry(taper, 1, 1, 10, 1);
  g.translate(0, 0.5, 0);
  return tint(g, surface, deep);
}

// a wide thin organ: the omentum's apron, the dermis slab
function plate(surface, deep) {
  const g = new THREE.BoxGeometry(1, 1, 0.10, 2, 2, 1);
  g.translate(0, 0.5, 0);
  return tint(g, surface, deep);
}

// paired organs in one mesh: the kidneys are two beans and one tissue entry
function pair(surface, deep) {
  const a = new THREE.SphereGeometry(0.62, 12, 9); a.translate(-0.85, 0.55, 0);
  const b = new THREE.SphereGeometry(0.62, 12, 9); b.translate(0.85, 0.45, 0);
  return tint(merge(a, b), surface, deep);
}

// the solar wings: two angled panels off the back, one mesh, real size baked
function panels(surface, deep) {
  const mk = (tilt) => {
    const g = new THREE.BoxGeometry(2.6, 0.9, 0.08, 3, 2, 1);
    g.rotateZ(tilt);
    g.translate(0, 0.5, 0);
    return g;
  };
  return tint(merge(mk(0.45), mk(-0.45)), surface, deep);
}

const SHAPES = { sphere, tube, plate, pair, panels };

// ---- the organ table -------------------------------------------------------
// Where an organ sits and how big it reads. The anchor is a joint from the same
// solve the bones use; the offsets are body units (dx is forward, mirrored by
// the fighter's facing; dz is body depth, scaled like the trunk muscles' z).
// The size comes out of the organ's own litres: ∛volume is the side of the
// cube that holds it, in metres of chassis, and the shape factors stretch that
// cube into the organ the name describes.
export const ORGAN_LAYOUT = {
  // head: the recorder deep in the skull, the face plate's sensorium in front
  pineal:    { a: 'skull',  dx: -0.012, dy: 0.012, dz: -0.010, fx: 0.55, fy: 0.55, fz: 0.55, shape: 'sphere', surface: 0xc9b98a, deep: 0x6b5f3a },
  sensorium: { a: 'orbit',  dx: 0.012,  dy: 0.004, dz: 0.030,  fx: 1.15, fy: 0.70, fz: 0.45, shape: 'sphere', surface: 0x8fb6c9, deep: 0x2e4a5a },
  // neck: the intake drum in front, the kiln behind it, the gasifier below
  maw:        { a: 'neck',   dx: 0.018, dy: 0.030, dz: 0.050, fx: 0.95, fy: 1.45, fz: 0.80, shape: 'tube', surface: 0x9aa4ad, deep: 0x3c444c },
  esophagus:  { a: 'neck',   dx: 0.004, dy: 0.035, dz: -0.015, fx: 0.55, fy: 1.55, fz: 0.55, shape: 'tube', surface: 0xb98d6f, deep: 0x5a3f2c },
  stomach_1:  { a: 'neck',   dx: 0.002, dy: -0.030, dz: 0.010, fx: 0.85, fy: 1.30, fz: 0.75, shape: 'tube', surface: 0xb0766a, deep: 0x54302a },
  // thorax: the farm filling the chest, the cistern under it, the governor above
  eden_core:  { a: 'chest',  dx: -0.004, dy: 0.010, dz: 0.000, fx: 1.30, fy: 0.92, fz: 0.78, shape: 'sphere', surface: 0xa8b394, deep: 0x3e4a33 },
  heart:      { a: 'sternum', dx: -0.006, dy: -0.055, dz: 0.028, fx: 1.00, fy: 1.15, fz: 0.85, shape: 'sphere', surface: 0xc4574f, deep: 0x5e1f1c },
  thymus:     { a: 'chest',  dx: 0.012, dy: 0.115, dz: 0.055, fx: 0.95, fy: 0.75, fz: 0.55, shape: 'sphere', surface: 0xc9c2b4, deep: 0x57524a },
  spike:      { a: 'sternum_low', dx: 0.000, dy: 0.030, dz: -0.020, fx: 0.85, fy: 1.35, fz: 0.85, shape: 'sphere', surface: 0xb4bec7, deep: 0x454e57 },
  loom:       { a: 'chest',  dx: 0.000, dy: 0.055, dz: -0.055, fx: 1.10, fy: 0.80, fz: 0.55, shape: 'sphere', surface: 0x9c9aa8, deep: 0x3c3a48 },
  beam:       { a: 'chest',  dx: 0.010, dy: 0.125, dz: 0.000, fx: 0.70, fy: 0.95, fz: 0.70, shape: 'sphere', surface: 0xcfe0ea, deep: 0x4a5a66 },
  // abdomen, reading the real chart: liver right, spleen left, stomach left,
  // cecum right-low, pancreas deep, kidneys against the back wall
  liver:      { a: 'ribs_lower', dx: 0.004, dy: 0.040, dz: 0.048, fx: 1.25, fy: 0.85, fz: 0.62, shape: 'sphere', surface: 0x9c5a4a, deep: 0x3f1e18 },
  stomach_2:  { a: 'ribs_lower', dx: -0.010, dy: -0.010, dz: -0.038, fx: 1.05, fy: 0.80, fz: 0.65, shape: 'sphere', surface: 0xb98a80, deep: 0x4e2c26 },
  spleen:     { a: 'ribs_lower', dx: 0.000, dy: 0.055, dz: -0.052, fx: 0.80, fy: 0.85, fz: 0.55, shape: 'sphere', surface: 0x8e5470, deep: 0x3c1f2c },
  cecum:      { a: 'pelvis', dx: -0.008, dy: 0.055, dz: 0.040, fx: 0.90, fy: 0.85, fz: 0.80, shape: 'sphere', surface: 0xb08770, deep: 0x4a3226 },
  omentum:    { a: 'pelvis', dx: 0.010, dy: 0.090, dz: 0.062, fx: 1.60, fy: 0.55, fz: 0.40, shape: 'plate', surface: 0xc9b8a8, deep: 0x5e5248 },
  pancreas:   { a: 'lumbar', dx: 0.000, dy: 0.075, dz: 0.020, fx: 1.55, fy: 0.50, fz: 0.45, shape: 'sphere', surface: 0xc0a878, deep: 0x55452a },
  kidneys:    { a: 'lumbar', dx: 0.000, dy: 0.030, dz: -0.070, fx: 1.25, fy: 0.85, fz: 0.65, shape: 'pair', surface: 0x8e4440, deep: 0x3a1714 },
  womb:       { a: 'pelvis', dx: 0.000, dy: 0.020, dz: 0.000, fx: 1.00, fy: 0.90, fz: 0.85, shape: 'sphere', surface: 0xb89eb0, deep: 0x4a3a46 },
  // the trunk rail: the artery is a span, drawn like a vessel but it is an organ
  artery:     { a: 'sacrum', to: 'chest', dx: 0.000, dy: 0.000, dz: -0.050, fx: 1.00, fy: 1.00, fz: 1.00, shape: 'span', surface: 0xb04a42, deep: 0x4a1512 },
  // corps extras: the stone over the wall, the array off the back
  slab:       { a: 'chest', to: 'pelvis', dx: 0.000, dy: 0.000, dz: 0.135, fx: 1.00, fy: 1.00, fz: 1.00, shape: 'slab', surface: 0x75797f, deep: 0x2b2e33 },
  wings:      { a: 'chest',  dx: -0.020, dy: 0.130, dz: -0.175, fx: 1.00, fy: 1.00, fz: 1.00, shape: 'wings', surface: 0xc9a86a, deep: 0x54452a },
};

// A default the extras can lean on: any organ the table has no row for still
// draws, as a plain organ at its region's rough address — the layer never
// silently drops a body part.
const REGION_FALLBACK = {
  head: { a: 'skull', dx: 0, dy: 0.005, dz: 0 },
  neck: { a: 'neck', dx: 0, dy: 0.010, dz: 0.020 },
  thorax: { a: 'chest', dx: 0, dy: 0.020, dz: 0 },
  abdomen: { a: 'ribs_lower', dx: 0, dy: -0.010, dz: 0 },
  trunk: { a: 'spine', dx: 0, dy: 0, dz: -0.030 },
};

export function build_organ_layer(cls) {
  const group = new THREE.Group();
  group.name = 'organs';
  group.visible = false;
  const mat = new THREE.MeshStandardMaterial({
    vertexColors: true, metalness: 0.10, roughness: 0.42, side: THREE.DoubleSide,
  });
  const parts = [];
  for (const spec of organ_specs(cls)) {
    const row = ORGAN_LAYOUT[spec.id] || { ...(REGION_FALLBACK[spec.region] || REGION_FALLBACK.trunk), fx: 1, fy: 1, fz: 1, shape: 'sphere', surface: 0xa86a5a, deep: 0x402018 };
    const kind = row.shape === 'span' || row.shape === 'slab' ? 'spanned' : 'placed';
    const geo = row.shape === 'span' ? tube(row.surface, row.deep)
      : row.shape === 'slab' ? plate(row.surface, row.deep)
      : row.shape === 'wings' ? panels(row.surface, row.deep)
      : (SHAPES[row.shape] || sphere)(row.surface, row.deep);
    const mesh = new THREE.Mesh(geo, mat);
    mesh.name = `organ:${spec.id}`;
    mesh.userData.organ = spec.id;
    mesh.visible = true;
    group.add(mesh);
    // the litres decide the size, in metres of chassis: ∛(litres→m³) is the
    // side of the cube that holds the organ, and the shape factors carve it.
    // The cavity is real estate the organ table filled generously — the
    // viscera read at ∛scale with a hand of clearance around each, which is
    // how the real chart sits too.
    const base = Math.cbrt(spec.volume / 1000) * 0.62;
    parts.push({
      m: spec, mesh, kind,
      anchor: row.a, to: row.to || null,
      dx: row.dx || 0, dy: row.dy || 0, dz: row.dz || 0,
      sx: base * (row.fx || 1), sy: base * (row.fy || 1), sz: base * (row.fz || 1),
    });
  }
  return { group, parts, mat };
}

// ---- the venous tree -------------------------------------------------------
// Every drawn vessel is a Vein the tissue list owns (tissue.js Anatomy.veins).
// The trunks mirror the arterial names the organ table feeds by, the limb beds
// run where the limb beds run, and the radius is the flow the bed carries —
// not a number invented for the picture.
export const VASCULAR_TREE = [
  { id: 'vena_cava', from: 'sacrum', to: 'chest', z: -0.052, mode: 'trunk' },
  { id: 'portal', from: 'lumbar', to: 'sternum_low', z: 0.015, mode: 'trunk' },
  { id: 'renal', from: 'lumbar', to: 'ribs_lower', z: 0.026, mode: 'side' },
  { id: 'jugular', from: 'mastoid', to: 'neck_base', z: 0.034, mode: 'side' },
  { id: 'subclavian', from: 'clavicle', to: 'shoulder', z: 0.048, mode: 'side' },
  { id: 'brachial', from: 'shoulder', to: 'elbow', mode: 'limb', share: 0.50 },
  { id: 'iliac', from: 'pelvis', to: 'hip', z: 0.026, mode: 'side' },
  { id: 'femoral', from: 'hip', to: 'knee', mode: 'limb', share: 0.45 },
  { id: 'great_saphenous', from: 'hip', to: 'ankle', mode: 'limb', share: 0.62 },
  { id: 'posterior_tibial', from: 'knee', to: 'ankle', mode: 'limb', share: 0.50 },
];

// the 31 spinal pairs as their own cords: each family spans its stretch of
// the spine and each segment's nerve exits at its own level, one a side —
// 8 cervical, 12 thoracic, 5 lumbar, 5 sacral, 1 coccygeal
export const SPINAL_SPANS = {
  cervical: { from: 'skull', to: 'thoracic' },
  thoracic: { from: 'thoracic', to: 'lumbar' },
  lumbar: { from: 'lumbar', to: 'pelvis' },
  sacral: { from: 'pelvis', to: 'coccyx' },
  coccygeal: { from: 'coccyx', to: 'pelvis' },
};

// the flows the tissue list hands each bed; the draw reads the same number
const VEIN_FLOW = {
  vena_cava: 1.0, portal: 0.9, jugular: 0.8, subclavian: 0.85, iliac: 0.9,
  femoral: 1.0, great_saphenous: 0.7, posterior_tibial: 0.6, renal: 0.8, brachial: 0.85,
};

export function build_vein_layer({ VIS = 2.35 } = {}) {
  const group = new THREE.Group();
  group.name = 'veins';
  group.visible = false;
  const mat = new THREE.MeshStandardMaterial({
    vertexColors: true, metalness: 0.08, roughness: 0.46, side: THREE.DoubleSide,
  });
  const parts = [];
  for (const v of VASCULAR_TREE) {
    const flow = v.flow ?? VEIN_FLOW[v.id] ?? 0.8;
    // radius out of the bed's own flow, in body units: the great trunks read
    // as trunks, the calf beds as calf beds — the chassis is metres a side,
    // so a great vessel carries real width to be seen at all
    const r = (0.010 + flow * 0.014) * VIS;
    const proto = new THREE.Mesh(tube(0x5f70a0, 0x232b44, 0.88), mat);
    proto.name = `vein:${v.id}`;
    proto.userData.vein = v.id;
    // bake the radius into the scale: the pose stretches length only
    proto.scale.set(r, 1, r);
    const sided = v.mode === 'side' || v.mode === 'limb';
    for (const side of (sided ? [0, 1] : [null])) {
      const mesh = proto.clone();
      mesh.name = `vein:${v.id}${side === null ? '' : ':' + side}`;
      mesh.visible = true;
      group.add(mesh);
      parts.push({ m: { ...v, flow }, side, mesh });
    }
  }
  return { group, parts, mat };
}

export function pose_vein_layer(layer, joints, { root_x, VIS, depth }) {
  if (!layer) return;
  const at = (name, side) => {
    const j = joints[name];
    if (!j) return null;
    return Array.isArray(j) ? (side === null ? j[0] : j[side]) : j;
  };
  for (const p of layer.parts) {
    const A = at(p.m.from, p.side), B = at(p.m.to, p.side);
    if (!A || !B) { p.mesh.visible = false; continue; }
    const dx = B.x - A.x, dy = B.y - A.y;
    const len = Math.hypot(dx, dy);
    if (len < 1e-4) { p.mesh.visible = false; continue; }
    // trunk veins ride the mid-plane at their own body-unit depth; the limb
    // beds run inside the limb like the deep vessels do, at a share of the
    // limb's near/far separation
    const z = p.m.mode === 'limb'
      ? (p.side ? depth * p.m.share : -depth * p.m.share)
      : (p.m.mode === 'side' ? (p.side ? p.m.z : -p.m.z) : p.m.z) * VIS;
    p.mesh.position.set((A.x - root_x) * VIS, A.y * VIS, z);
    p.mesh.quaternion.setFromUnitVectors(UP, new THREE.Vector3(dx, dy, 0).normalize());
    p.mesh.scale.y = len * VIS;
    p.mesh.visible = true;
  }
}

export function pose_organ_layer(layer, joints, { root_x, VIS, facing = 1 }) {
  if (!layer) return;
  const at = (name) => {
    const j = joints[name];
    if (!j) return null;
    return Array.isArray(j) ? j[0] : j;
  };
  for (const p of layer.parts) {
    const A = at(p.anchor), B = p.to ? at(p.to) : null;
    if (!A || (p.to && !B)) { p.mesh.visible = false; continue; }
    if (p.kind === 'spanned' && B) {
      const dx = B.x - A.x, dy = B.y - A.y;
      const len = Math.hypot(dx, dy);
      if (len < 1e-4) { p.mesh.visible = false; continue; }
      p.mesh.position.set((A.x - root_x) * VIS, A.y * VIS, p.dz * VIS);
      p.mesh.quaternion.setFromUnitVectors(UP, new THREE.Vector3(dx, dy, 0).normalize());
      if (p.m.id === 'artery') {
        // the radius is the organ's own litres spread over its span: a tube
        // that holds 11 litres from sacrum to chest
        const r = Math.sqrt(p.m.volume / 1000 / (Math.PI * len * VIS));
        p.mesh.scale.set(r, len * VIS, r);
      } else {
        // the slab: a plate the torso's own width, hung down the wall of the
        // body, thin as a dermis and no thicker
        p.mesh.scale.set(0.16 * VIS, len * VIS, 0.5);
      }
      p.mesh.visible = true;
      continue;
    }
    const fixed = p.m.id === 'wings';
    p.mesh.position.set(
      (A.x + p.dx * facing - root_x) * VIS,
      (A.y + p.dy) * VIS,
      p.dz * VIS,
    );
    p.mesh.scale.set(
      fixed ? 1 : p.sx, fixed ? 1 : p.sy, fixed ? 1 : p.sz,
    );
    p.mesh.visible = true;
  }
}

// ---- the glands (layer 4) --------------------------------------------------
// Three views onto the chemistry, at their own addresses: the pituitary under
// the skull, the thyroid over the windpipe, the adrenals sitting on the
// kidneys. The adrenal pair is one tissue entry and one mesh, the way the
// kidneys are.
const ENDOCRINE_LAYOUT = [
  { id: 'pituitary', a: 'skull', dx: 0, dy: -0.020, dz: 0.000, r: 0.011, shape: 'sphere', surface: 0xd4c48e, deep: 0x5c5228 },
  { id: 'thyroid', a: 'neck', dx: 0.006, dy: -0.020, dz: 0.046, r: 0.020, shape: 'pair', surface: 0xb8624e, deep: 0x4e201a },
  { id: 'adrenal', a: 'lumbar', dx: 0, dy: 0.095, dz: -0.062, r: 0.020, shape: 'pair', surface: 0xc9b06a, deep: 0x544418 },
  // the parathyroids: four beads on the thyroid's back wall, two an entry
  { id: 'parathyroid', a: 'neck', dx: 0.006, dy: -0.028, dz: 0.040, r: 0.007, shape: 'sphere', surface: 0xd8b08e, deep: 0x5c4028, dz2: 0.052 },
];

export function build_endocrine_layer() {
  const group = new THREE.Group();
  group.name = 'endocrine';
  group.visible = false;
  const mat = new THREE.MeshStandardMaterial({
    vertexColors: true, metalness: 0.10, roughness: 0.40, side: THREE.DoubleSide,
  });
  const parts = [];
  for (const row of ENDOCRINE_LAYOUT) {
    // the parathyroid entry is a pair of beads on the thyroid's back wall:
    // two meshes, one tissue entry, the way the kidneys draw
    const zees = row.id === 'parathyroid' ? [row.dz, row.dz2] : [row.dz];
    for (const dz of zees) {
      const geo = row.shape === 'pair' ? pair(row.surface, row.deep) : sphere(row.surface, row.deep);
      const mesh = new THREE.Mesh(geo, mat);
      mesh.name = `endocrine:${row.id}${zees.length > 1 ? ':' + zees.indexOf(dz) : ''}`;
      mesh.userData.endocrine = row.id;
      mesh.scale.set(row.r, row.r, row.r);
      mesh.visible = true;
      group.add(mesh);
      // the gland's read comes off the chemistry, not off a size of its own —
      // the volumes in the tissue list are the body's claim, so the draw keeps
      // the gland at the size a gland reads, not a size the litres dictate
      parts.push({ m: { id: row.id }, mesh, kind: 'placed', anchor: row.a, dx: row.dx, dy: row.dy, dz, sx: 0.028, sy: 0.028, sz: 0.028 });
    }
  }
  return { group, parts, mat };
}

export function pose_endocrine_layer(layer, joints, { root_x, VIS, facing = 1 }) {
  if (!layer) return;
  const at = (name) => {
    const j = joints[name];
    if (!j) return null;
    return Array.isArray(j) ? j[0] : j;
  };
  for (const p of layer.parts) {
    const A = at(p.anchor);
    if (!A) { p.mesh.visible = false; continue; }
    p.mesh.position.set((A.x + p.dx * facing - root_x) * VIS, (A.y + p.dy) * VIS, p.dz * VIS);
    p.mesh.visible = true;
  }
}

// ---- the nerves (layer 5) --------------------------------------------------
// Every cord on screen is a Nerve the tissue list owns, and the radius is the
// trunk's own calibre — the sciatic is the widest cord in the body and the
// draw says so. The autonomic and cranial lines the organ table names run
// where the organ table puts them.
export const NERVE_TREE = [
  // the 12 cranial pairs, out of the skull to the face and down the trunk
  { id: 'olfactory', from: 'skull', to: 'orbit', mode: 'side', z: 0.008, r: 0.003 },
  { id: 'optic', from: 'orbit', to: 'skull', mode: 'side', z: 0.014, r: 0.004 },
  { id: 'oculomotor', from: 'skull', to: 'orbit', mode: 'side', z: 0.000, r: 0.003 },
  { id: 'trochlear', from: 'skull', to: 'orbit', mode: 'side', z: 0.010, r: 0.002 },
  { id: 'abducens', from: 'skull', to: 'orbit', mode: 'side', z: -0.006, r: 0.003 },
  { id: 'trigeminal', from: 'jaw', to: 'mastoid', mode: 'side', z: 0.026, r: 0.005 },
  { id: 'facial', from: 'mastoid', to: 'jaw', mode: 'side', z: 0.014, r: 0.003 },
  { id: 'vestibulocochlear', from: 'mastoid', to: 'skull', mode: 'side', z: 0.010, r: 0.003 },
  { id: 'glossopharyngeal', from: 'hyoid', to: 'mastoid', mode: 'side', z: 0.006, r: 0.003 },
  { id: 'vagus', from: 'neck_base', to: 'sternum_low', mode: 'side', z: 0.028, r: 0.006 },
  { id: 'accessory', from: 'neck', to: 'mastoid', mode: 'side', z: -0.010, r: 0.004 },
  { id: 'hypoglossal', from: 'neck', to: 'jaw', mode: 'side', z: 0.008, r: 0.004 },
  // the limb trunks the release chain reads
  { id: 'sciatic', from: 'sacrum', to: 'knee', mode: 'limb', share: 0.55, r: 0.013 },
  { id: 'tibial', from: 'knee', to: 'ankle', mode: 'limb', share: 0.55, r: 0.007 },
  { id: 'femoral', from: 'lumbar', to: 'femur_low', mode: 'limb', share: 0.40, r: 0.007 },
  { id: 'brachial', from: 'clavicle', to: 'elbow', mode: 'limb', share: 0.35, r: 0.007 },
  { id: 'radial', from: 'elbow', to: 'wrist', mode: 'limb', share: 0.45, r: 0.005 },
  { id: 'median', from: 'elbow', to: 'wrist', mode: 'limb', share: 0.30, r: 0.005 },
  // the wall of the chest and the diaphragm it pumps
  { id: 'phrenic', from: 'neck_base', to: 'ribs', mode: 'side', z: 0.020, r: 0.005 },
  // the autonomic line the heart's own spec names — the one trunk beyond
  // the 43 pairs, because the heart's entry asks for it by name
  { id: 'cardiac', from: 'sternum', to: 'chest', mode: 'trunk', z: 0.018, r: 0.005 },
];

export function build_nerve_layer({ VIS = 2.35 } = {}) {
  const group = new THREE.Group();
  group.name = 'nerves';
  group.visible = false;
  const mat = new THREE.MeshStandardMaterial({
    vertexColors: true, metalness: 0.05, roughness: 0.44, side: THREE.DoubleSide,
  });
  const parts = [];
  for (const n of NERVE_TREE) {
    const proto = new THREE.Mesh(tube(0xd8c86a, 0x6a5c1e, 0.90), mat);
    proto.name = `nerve:${n.id}`;
    proto.userData.nerve = n.id;
    const r = n.r * VIS;
    proto.scale.set(r, 1, r);
    const sided = n.mode === 'side' || n.mode === 'limb';
    for (const side of (sided ? [0, 1] : [null])) {
      const mesh = proto.clone();
      mesh.name = `nerve:${n.id}${side === null ? '' : ':' + side}`;
      mesh.visible = true;
      group.add(mesh);
      parts.push({ m: { ...n }, side, mesh });
    }
  }
  // the spine's own output: a cord a segment a side, out of the spine at its
  // own level — 8 cervical, 12 thoracic, 5 lumbar, 5 sacral, 1 coccygeal,
  // the count the body is built to
  for (const [family, count] of SPINAL_FAMILIES) {
    for (const side of [0, 1]) {
      for (let i = 0; i < count; i++) {
        const mesh = new THREE.Mesh(tube(0xd8c86a, 0x6a5c1e, 0.90), mat);
        mesh.name = `nerve:${family}_spinal:${side}:${i + 1}`;
        mesh.userData.nerve = `${family}_spinal`;
        mesh.scale.set(0.005 * VIS, 1, 0.005 * VIS);
        mesh.visible = true;
        group.add(mesh);
        parts.push({
          m: { id: `${family}_spinal`, mode: 'spinal', count, index: i },
          side, mesh,
        });
      }
    }
  }
  return { group, parts, mat };
}

export function pose_nerve_layer(layer, joints, { root_x, VIS, depth }) {
  if (!layer) return;
  const at = (name, side) => {
    const j = joints[name];
    if (!j) return null;
    return Array.isArray(j) ? (side === null ? j[0] : j[side]) : j;
  };
  for (const p of layer.parts) {
    if (p.m.mode === 'spinal') {
      // a segment's nerve exits at its own level of the family's stretch of
      // the spine, angled out and down, a short cord the same either side
      const A = at(SPINAL_SPANS[p.m.id.replace('_spinal', '')].from, null);
      const B = at(SPINAL_SPANS[p.m.id.replace('_spinal', '')].to, null);
      if (!A || !B) { p.mesh.visible = false; continue; }
      const u = (p.m.index + 0.5) / p.m.count;
      const px = A.x + (B.x - A.x) * u, py = A.y + (B.y - A.y) * u;
      const dir = new THREE.Vector3(0, -0.35, p.side ? 1 : -1).normalize();
      p.mesh.position.set((px - root_x) * VIS, py * VIS, 0);
      p.mesh.quaternion.setFromUnitVectors(UP, dir);
      p.mesh.scale.y = 0.085 * VIS;
      p.mesh.visible = true;
      continue;
    }
    const A = at(p.m.from, p.side), B = at(p.m.to, p.side);
    if (!A || !B) { p.mesh.visible = false; continue; }
    const dx = B.x - A.x, dy = B.y - A.y;
    const len = Math.hypot(dx, dy);
    if (len < 1e-4) { p.mesh.visible = false; continue; }
    // trunk nerves ride the mid-plane at their own body-unit depth; the limb
    // trunks run inside the limb, at a share of the limb's near/far separation
    const z = p.m.mode === 'limb'
      ? (p.side ? depth * p.m.share : -depth * p.m.share)
      : (p.m.mode === 'side' ? (p.side ? p.m.z : -p.m.z) : p.m.z) * VIS;
    p.mesh.position.set((A.x - root_x) * VIS, A.y * VIS, z);
    p.mesh.quaternion.setFromUnitVectors(UP, new THREE.Vector3(dx, dy, 0).normalize());
    p.mesh.scale.y = len * VIS;
    p.mesh.visible = true;
  }
}

// ---- the shared rung (layer 7) ---------------------------------------------
// Tendon, cartilage, capsule, ligament, skin: the parts each body already
// owns, drawn where they sit. A tendon is the cord its muscle already says it
// has; the cartilage and the capsule are the joint's own padding and sleeve;
// the skin is the limb's outer envelope — the same number the fascia wraps,
// read once more, because the skin is exactly as big as what is under it.
const SHARED_TENDONS = [
  { id: 'glute', from: 'gt', to: 'femur_med', r: 0.010 },
  { id: 'quad', from: 'femur_low', to: 'knee', r: 0.010 },
  { id: 'gastroc', from: 'femur_low', to: 'heel', r: 0.009 },
  { id: 'biceps', from: 'elbow', to: 'radius', r: 0.006 },
  { id: 'flexor', from: 'wrist', to: 'fingers', r: 0.005 },
];
const SHARED_LIGAMENTS = [
  { id: 'knee', from: 'femur_low', to: 'tibia_low', r: 0.006 },
];
const SHARED_CARTILAGE = [
  { id: 'knee', a: 'knee', sx: 0.055, sy: 0.012, sz: 0.055 },
  { id: 'hip', a: 'hip', sx: 0.045, sy: 0.012, sz: 0.045 },
];
const SHARED_CAPSULES = [
  { id: 'knee', a: 'knee', sx: 0.080, sy: 0.060, sz: 0.080 },
  { id: 'elbow', a: 'elbow', sx: 0.062, sy: 0.052, sz: 0.062 },
];
const SHARED_SKIN = [
  { id: 'leg', from: 'hip', to: 'ankle', top: 'thigh', bottom: 'shin' },
  { id: 'arm', from: 'shoulder', to: 'wrist', top: 'arm', bottom: 'forearm' },
];

export function build_shared_layer(cls, { VIS = 2.35 } = {}) {
  const f = frame_of(cls);
  const group = new THREE.Group();
  group.name = 'shared';
  group.visible = false;
  const cord = new THREE.MeshStandardMaterial({
    vertexColors: true, metalness: 0.04, roughness: 0.55, side: THREE.DoubleSide,
  });
  const disc = new THREE.MeshStandardMaterial({
    vertexColors: true, metalness: 0.04, roughness: 0.5, side: THREE.DoubleSide,
    transparent: true, opacity: 0.45, depthWrite: false,
  });
  const capsule = new THREE.MeshStandardMaterial({
    vertexColors: true, metalness: 0.04, roughness: 0.5, side: THREE.DoubleSide,
    transparent: true, opacity: 0.25, depthWrite: false,
  });
  const skinMat = new THREE.MeshStandardMaterial({
    color: 0xd8c2ae, metalness: 0.02, roughness: 0.62, side: THREE.DoubleSide,
    transparent: true, opacity: 0.16, depthWrite: false,
  });
  const parts = [];
  for (const t of SHARED_TENDONS) {
    for (const side of [0, 1]) {
      const mesh = new THREE.Mesh(tube(0xe6dfc8, 0x6b6350, 0.85), cord);
      mesh.name = `shared:tendon-${t.id}:${side}`;
      mesh.userData.shared = `tendon-${t.id}`;
      mesh.scale.set(t.r * VIS, 1, t.r * VIS);
      mesh.visible = true;
      group.add(mesh);
      parts.push({ m: { ...t, mode: 'limb', share: 0.5 }, side, mesh });
    }
  }
  for (const l of SHARED_LIGAMENTS) {
    for (const side of [0, 1]) {
      const mesh = new THREE.Mesh(tube(0xe6dfc8, 0x6b6350, 0.85), cord);
      mesh.name = `shared:ligament-${l.id}:${side}`;
      mesh.userData.shared = `ligament-${l.id}`;
      mesh.scale.set(l.r * VIS, 1, l.r * VIS);
      mesh.visible = true;
      group.add(mesh);
      parts.push({ m: { ...l, mode: 'limb', share: 0.5 }, side, mesh });
    }
  }
  for (const c of SHARED_CARTILAGE) {
    for (const side of [0, 1]) {
      const mesh = new THREE.Mesh(sphere(0xeef0f2, 0x8a94a0), disc);
      mesh.name = `shared:cartilage-${c.id}:${side}`;
      mesh.userData.shared = `cartilage-${c.id}`;
      mesh.scale.set(c.sx, c.sy, c.sz);
      mesh.visible = true;
      group.add(mesh);
      parts.push({ m: { ...c, mode: 'pad' }, side, mesh });
    }
  }
  for (const c of SHARED_CAPSULES) {
    for (const side of [0, 1]) {
      const mesh = new THREE.Mesh(sphere(0xd4dde6, 0x6a7885), capsule);
      mesh.name = `shared:capsule-${c.id}:${side}`;
      mesh.userData.shared = `capsule-${c.id}`;
      mesh.scale.set(c.sx, c.sy, c.sz);
      mesh.visible = true;
      group.add(mesh);
      parts.push({ m: { ...c, mode: 'pad' }, side, mesh });
    }
  }
  for (const sk of SHARED_SKIN) {
    // the skin is the limb's outer envelope: the same number the fascia
    // wraps, tapered from the thigh's read to the shin's, nothing invented
    const rTop = compartment_radius(sk.top, f) * 1.04;
    const rBottom = compartment_radius(sk.bottom, f) * 1.04;
    const geo = skin_envelope(rTop, rBottom);
    for (const side of [0, 1]) {
      const mesh = new THREE.Mesh(geo, skinMat);
      mesh.name = `shared:skin-${sk.id}:${side}`;
      mesh.userData.shared = `skin-${sk.id}`;
      mesh.visible = true;
      group.add(mesh);
      parts.push({ m: { ...sk, mode: 'limb', share: 1.0 }, side, mesh });
    }
  }
  return { group, parts, mats: { cord, disc, capsule, skin: skinMat } };
}

// a tapered sleeve, the radius read at each end and a body's smooth swell
// between: 0..1 along Y like every span in this body
function skin_envelope(rTop, rBottom) {
  const rings = 12, seg = 16;
  const pos = [], idx = [];
  for (let i = 0; i < rings; i++) {
    const u = i / (rings - 1);
    const r = (rTop + (rBottom - rTop) * u) * (0.90 + 0.10 * Math.sin(Math.PI * u));
    for (let j = 0; j < seg; j++) {
      const a = (j / seg) * Math.PI * 2;
      pos.push(Math.cos(a) * r, u, Math.sin(a) * r * 0.9);
    }
  }
  for (let i = 0; i < rings - 1; i++) {
    for (let j = 0; j < seg; j++) {
      const a = i * seg + j, b = i * seg + ((j + 1) % seg);
      const cc = (i + 1) * seg + j, d = (i + 1) * seg + ((j + 1) % seg);
      idx.push(a, cc, d, a, d, b);
    }
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
  g.setIndex(idx);
  g.computeVertexNormals();
  return g;
}

export function pose_shared_layer(layer, joints, { root_x, VIS, depth }) {
  if (!layer) return;
  const at = (name, side) => {
    const j = joints[name];
    if (!j) return null;
    return Array.isArray(j) ? (side === null ? j[0] : j[side]) : j;
  };
  for (const p of layer.parts) {
    if (p.m.mode === 'pad') {
      const A = at(p.m.a, p.side);
      if (!A) { p.mesh.visible = false; continue; }
      p.mesh.position.set((A.x - root_x) * VIS, A.y * VIS, (p.side ? depth * 0.5 : -depth * 0.5));
      p.mesh.visible = true;
      continue;
    }
    const A = at(p.m.from, p.side), B = at(p.m.to, p.side);
    if (!A || !B) { p.mesh.visible = false; continue; }
    const dx = B.x - A.x, dy = B.y - A.y;
    const len = Math.hypot(dx, dy);
    if (len < 1e-4) { p.mesh.visible = false; continue; }
    p.mesh.position.set((A.x - root_x) * VIS, A.y * VIS, p.side ? depth * p.m.share : -depth * p.m.share);
    p.mesh.quaternion.setFromUnitVectors(UP, new THREE.Vector3(dx, dy, 0).normalize());
    p.mesh.scale.y = len * VIS;
    p.mesh.visible = true;
  }
}
