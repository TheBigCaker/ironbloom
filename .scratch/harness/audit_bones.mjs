// Per-bone audit of the headless endoframe that dump_node.mjs rasterises.
// node audit_bones.mjs [fighter]
// Prints every bone member (index, path, material), flags members with no
// geometry, no visible triangle, or no splat, and writes the table to JSON.
import fs from 'node:fs';
import * as THREE from '../../ironbloom/vendor/three.module.js';
import { World3D } from '../../ironbloom/src/world3d.js';
import { Match } from '../../ironbloom/src/match.js';
import { CLASSES } from '../../ironbloom/src/config.js';

const FIGHTER = process.argv[2] || 'jupiter';
const OUT = process.argv[3] || '/tmp/ib-bones.json';
const zero = () => ({ x: 0, y: 0, sx: 0, yaw: 0, pad: false, roll: false, dodge: false, lh: false, rh: false,
  lh_down: false, rh_down: false, lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false, crown: false, grab: false });

const cls = CLASSES.find((c) => c.id === FIGHTER);
const foe = CLASSES.find((c) => c.id === (FIGHTER === 'jupiter' ? 'susanoo' : 'jupiter'));
const match = new Match(cls, foe, null, { level: 3, player_side: 0 });
for (let i = 0; i < 45; i++) match.step(1 / 60, zero());
const f = match.fighters[0];

const view = Object.create(World3D.prototype);
view.renderer = null;
view.scene = new THREE.Scene();
view.rigs = new Map();
f.lane = 0; f.roll = null;
view.root_x = f.x;
const rig = view.build_mech(f.cls, null);
rig.group.position.set(f.x * 2.35, 0, -0.55);
rig.group.rotation.set(0, -0.42, 0);
view.pose_endoframe(f, rig);
rig.group.updateMatrixWorld(true);

const skel = rig.skel;
const skipRoot = rig.muscles ? rig.muscles.group : null;
const inTree = (o, root) => { for (let p = o; p; p = p.parent) if (p === root) return true; return false; };

const pathOf = (o) => {
  const parts = [];
  for (let p = o; p && p !== skel.group; p = p.parent) parts.unshift(p.name || `#${p.userData.bone ?? '?'}`);
  return parts.join('/');
};
const ownerBone = (o) => {
  for (let p = o; p && p !== skel.group; p = p.parent) if (p.userData && p.userData.bone) return p;
  return null;
};

const table = new Map(); // bone index -> record
const stray = [];        // meshes inside the frame that are not bone members
skel.group.traverse((o) => {
  if (!o.isMesh) return;
  const owner = ownerBone(o);
  if (!owner) {
    if (!(skipRoot && inTree(o, skipRoot))) stray.push({ path: pathOf(o), tris: o.geometry?.index ? o.geometry.index.count / 3 : 0 });
    return;
  }
  if (skipRoot && inTree(o, skipRoot)) return;
  const id = owner.userData.bone;
  let r = table.get(id);
  if (!r) { r = { bone: id, path: pathOf(owner), material: null, meshes: 0, meshes_visible: 0, tris: 0, tris_area: 0, splats: 0 }; table.set(id, r); }
  const m = o.material || {};
  r.material = m.color ? '#' + m.color.getHexString() : (m.name || '?');
  r.meshes++;
  if (o.visible) r.meshes_visible++;
  const geo = o.geometry, a = geo.attributes.position, idx = geo.index;
  const count = idx ? idx.count : a.count;
  const p0 = new THREE.Vector3(), p1 = new THREE.Vector3(), p2 = new THREE.Vector3();
  const e1 = new THREE.Vector3(), e2 = new THREE.Vector3(), n = new THREE.Vector3();
  for (let i = 0; i + 2 < count; i += 3) {
    const ia = idx ? idx.getX(i) : i, ib = idx ? idx.getX(i + 1) : i + 1, ic = idx ? idx.getX(i + 2) : i + 2;
    p0.fromBufferAttribute(a, ia).applyMatrix4(o.matrixWorld);
    p1.fromBufferAttribute(a, ib).applyMatrix4(o.matrixWorld);
    p2.fromBufferAttribute(a, ic).applyMatrix4(o.matrixWorld);
    e1.copy(p1).sub(p0); e2.copy(p2).sub(p0); n.copy(e1).cross(e2);
    const area = 0.5 * n.length();
    r.tris++;
    if (!(area > 0)) continue;
    r.tris_area++;
    if (o.visible) r.splats++;
  }
});

const ids = [...table.keys()].sort((a, b) => a - b);
const missing = [];
for (let i = 1; i <= skel.bones; i++) if (!table.has(i)) missing.push(i);
const nongeo = ids.filter((i) => table.get(i).splats === 0);
const rows = ids.map((i) => table.get(i));
fs.writeFileSync(OUT, JSON.stringify({
  fighter: FIGHTER, bones_declared: skel.bones, bones_in_dump: ids.length,
  splats_total: rows.reduce((s, r) => s + r.splats, 0),
  missing, zero_splat: nongeo.map((i) => table.get(i)),
  stray_meshes: stray.length,
  bones: rows,
}, null, 1));

console.log(JSON.stringify({
  fighter: FIGHTER, bones_declared: skel.bones, bones_in_dump: ids.length,
  duplicate_ids: ids.length - new Set(ids).size,
  splats_total: rows.reduce((s, r) => s + r.splats, 0),
  missing_ids: missing, zero_splat_bones: nongeo,
  stray_meshes: stray.length, stray,
  min_id: ids[0], max_id: ids[ids.length - 1],
  out: OUT,
}, null, 2));

// the table itself, one line per member
for (const r of rows) {
  console.log(`${String(r.bone).padStart(3)}  ${r.path.padEnd(42)} ${String(r.material).padEnd(8)} meshes ${String(r.meshes).padStart(2)}  tris ${String(r.tris).padStart(4)}  splats ${String(r.splats).padStart(4)}${r.splats === 0 ? '  <-- NO SPLATS' : ''}`);
}
