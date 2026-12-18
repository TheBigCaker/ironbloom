// Dump the real 206-bone Ironbloom endoframe as wash splats, headlessly.
// node dump_node.mjs [fighter] [out.bin]
//
// This runs the app's own code, not a re-implementation: Match steps the sim,
// World3D.build_mech builds the frame, World3D.pose_endoframe poses it from the
// same joints the physics solved. Only the WebGLRenderer is absent (the skeleton
// builder does not need one), and nothing is drawn here — the triangles are
// projected by the native wash bridge afterwards.
//
// Each point carries the bone member that emitted it (`userData.bone`, 1..206),
// written as an int32 sidecar next to the .bin, so membership can be counted
// from the dumped artifact instead of trusted.
import fs from 'node:fs';
import * as THREE from '../../ironbloom/vendor/three.module.js';
import { World3D } from '../../ironbloom/src/world3d.js';
import { Match } from '../../ironbloom/src/match.js';
import { CLASSES } from '../../ironbloom/src/config.js';

const FIGHTER = process.argv[2] || 'jupiter';
const OUT = process.argv[3] || '/tmp/ib-frame.bin';
const BONE_OUT = OUT.replace(/\.bin$/, '.bone.bin');
const zero = () => ({ x: 0, y: 0, sx: 0, yaw: 0, pad: false, roll: false, dodge: false, lh: false, rh: false,
  lh_down: false, rh_down: false, lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false, crown: false, grab: false });

const cls = CLASSES.find((c) => c.id === FIGHTER);
const foe = CLASSES.find((c) => c.id === (FIGHTER === 'jupiter' ? 'susanoo' : 'jupiter'));
if (!cls || !foe) throw new Error('unknown fighter ' + FIGHTER);

const match = new Match(cls, foe, null, { level: 3, player_side: 0 });
for (let i = 0; i < 45; i++) match.step(1 / 60, zero());
const f = match.fighters[0];

// the view object without a renderer: every method used here is pure THREE math
const view = Object.create(World3D.prototype);
view.renderer = null;
view.scene = new THREE.Scene();
view.rigs = new Map();
f.lane = 0; f.roll = null;
// the live rig's own placement: limbs are built relative to the fighter's x
view.root_x = f.x;

const rig = view.build_mech(f.cls, null);
rig.group.position.set(f.x * 2.35, 0, -0.55);
rig.group.rotation.set(0, -0.42, 0);       // the 3/4 turn the live rig uses
view.pose_endoframe(f, rig);
rig.group.updateMatrixWorld(true);

const skel = rig.skel;
const group = skel.group;
// the muscle layer is parented to the frame group; the endoframe is the bones
if (rig.muscles) rig.muscles.group.visible = false;
let meshes = 0, bones = 0, tris = 0, skipped = 0;
const xyz = [], rgb = [], rad = [], boneId = [];
const min = [1e9, 1e9, 1e9], max = [-1e9, -1e9, -1e9];

// visibility is inherited at draw time, so a traverse still sees the children of
// a hidden group: skip the muscle subtree explicitly, bone by bone
const inTree = (o, root) => {
  for (let p = o; p; p = p.parent) if (p === root) return true;
  return false;
};
const skipRoot = rig.muscles ? rig.muscles.group : null;
// the nearest ancestor that is a bone member; the muscle layer owns none
const ownerBone = (o) => {
  for (let p = o; p && p !== group; p = p.parent) if (p.userData && p.userData.bone) return p;
  return null;
};
// the frame names only its joint/segment groups; members are numbered
const namedParent = (o) => {
  for (let p = o.parent; p && p !== group; p = p.parent) if (p.name) return p.name;
  return '(group)';
};

group.traverse((o) => {
  if (!o.isMesh) return;
  if (!o.geometry || !o.geometry.attributes.position) return;
  if (!o.visible) { skipped++; return; }
  if (skipRoot && inTree(o, skipRoot)) { skipped++; return; }
  const owner = ownerBone(o);
  meshes++;
  if (owner) bones++;
  const geo = o.geometry, a = geo.attributes.position, idx = geo.index;
  const count = idx ? idx.count : a.count;
  const m = o.material || {};
  const c = m.color || { r: 0.8, g: 0.8, b: 0.85 };
  const p0 = new THREE.Vector3(), p1 = new THREE.Vector3(), p2 = new THREE.Vector3();
  const e1 = new THREE.Vector3(), e2 = new THREE.Vector3(), n = new THREE.Vector3();
  for (let i = 0; i + 2 < count; i += 3) {
    const ia = idx ? idx.getX(i) : i, ib = idx ? idx.getX(i + 1) : i + 1, ic = idx ? idx.getX(i + 2) : i + 2;
    p0.fromBufferAttribute(a, ia).applyMatrix4(o.matrixWorld);
    p1.fromBufferAttribute(a, ib).applyMatrix4(o.matrixWorld);
    p2.fromBufferAttribute(a, ic).applyMatrix4(o.matrixWorld);
    e1.copy(p1).sub(p0); e2.copy(p2).sub(p0); n.copy(e1).cross(e2);
    const area = 0.5 * n.length();
    if (!(area > 0)) continue;
    const cx = (p0.x + p1.x + p2.x) / 3, cy = (p0.y + p1.y + p2.y) / 3, cz = (p0.z + p1.z + p2.z) / 3;
    xyz.push(cx, cy, cz);
    rgb.push(c.r, c.g, c.b);
    // one splat per triangle, radius covering that triangle's area plus 25%
    rad.push(Math.max(0.0035, Math.sqrt(area / Math.PI) * 1.25));
    boneId.push(owner ? owner.userData.bone : 0);
    tris++;
    if (cx < min[0]) min[0] = cx; if (cx > max[0]) max[0] = cx;
    if (cy < min[1]) min[1] = cy; if (cy > max[1]) max[1] = cy;
    if (cz < min[2]) min[2] = cz; if (cz > max[2]) max[2] = cz;
  }
});

const fov = 36;
const cc = [0, 1, 2].map((k) => (min[k] + max[k]) / 2);
const half = Math.hypot(max[0] - min[0], max[1] - min[1], max[2] - min[2]) / 2;
const dir = [0.05, 0.10, 0.99];
const L = Math.hypot(...dir);
const dist = (half / Math.tan((fov * Math.PI) / 360)) * 1.15;
const cam = [cc[0] + (dir[0] / L) * dist, cc[1] + (dir[1] / L) * dist, cc[2] + (dir[2] / L) * dist];

const n = tris;
const head = Buffer.alloc(4);
head.writeInt32LE(n, 0);
// structure of arrays: xyz block, rgb block, radius block (the cloud ABI)
const body = Buffer.alloc(n * 28);
let o = 0;
const put = (v) => { body.writeFloatLE(v, o); o += 4; };
for (let i = 0; i < n * 3; i++) put(xyz[i]);
for (let i = 0; i < n * 3; i++) put(rgb[i]);
for (let i = 0; i < n; i++) put(rad[i]);
fs.writeFileSync(OUT, Buffer.concat([head, body]));

// the sidecar: one int32 per point, the bone member that emitted it (0 = frame
// hardware that is not one of the 206 members)
const side = Buffer.alloc(n * 4);
for (let i = 0; i < n; i++) side.writeInt32LE(boneId[i], i * 4);
fs.writeFileSync(BONE_OUT, side);

// per-member accounting read back out of the arrays just written
const perBone = new Map();
for (let i = 0; i < n; i++) perBone.set(boneId[i], (perBone.get(boneId[i]) || 0) + 1);
const declared = skel.bones;
const members = [];
for (let b = 1; b <= declared; b++) {
  const mesh = (() => { let hit = null; group.traverse((x) => { if (!hit && x.userData && x.userData.bone === b) hit = x; }); return hit; })();
  members.push({
    bone: b,
    parent: mesh ? namedParent(mesh) : null,
    // the material is what the frame is made of at that member
    material: mesh && mesh.material && mesh.material.color ? '#' + mesh.material.color.getHexString() : null,
    points: perBone.get(b) || 0,
  });
}
const missing = members.filter((m) => !m.parent).map((m) => m.bone);
const empty = members.filter((m) => m.points === 0).map((m) => m.bone);
const groups = {};
for (const m of members) groups[m.parent || '(missing)'] = (groups[m.parent || '(missing)'] || 0) + 1;
const nonBone = perBone.get(0) || 0;

fs.writeFileSync(OUT.replace(/\.bin$/, '.json'), JSON.stringify({
  fighter: FIGHTER, points: n, bones, meshes, tris, skipped,
  bones_declared: declared, bone_points_total: n - nonBone, non_bone_points: nonBone,
  missing_bones: missing, zero_point_bones: empty,
  named_groups: groups, members,
  min: min.map((v) => +v.toFixed(4)), max: max.map((v) => +v.toFixed(4)),
  cam_pos: cam, cam_target: cc, fov_deg: fov,
}, null, 2));

console.log(JSON.stringify({
  out: OUT, bone_sidecar: BONE_OUT, points: n, bones, meshes, skipped, tris,
  bones_declared: declared, bone_points_total: n - nonBone, non_bone_points: nonBone,
  missing_bones: missing, zero_point_bones: empty, named_groups: groups,
  min: min.map((v) => +v.toFixed(3)), max: max.map((v) => +v.toFixed(3)),
  cam: cam.map((v) => +v.toFixed(3)), target: cc.map((v) => +v.toFixed(3)),
}, null, 2));
