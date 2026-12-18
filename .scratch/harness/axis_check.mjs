// Throwaway: where does each member's authored basis land in world space?
// The rig is authored front = +z, up = +y, its own left = -x (skeleton.js).
import * as THREE from '../../ironbloom/vendor/three.module.js';
import { World3D } from '../../ironbloom/src/world3d.js';
import { Match } from '../../ironbloom/src/match.js';
import { CLASSES } from '../../ironbloom/src/config.js';

const zero = () => ({ x: 0, y: 0, sx: 0, yaw: 0, pad: false, roll: false, dodge: false, lh: false, rh: false,
  lh_down: false, rh_down: false, lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false, crown: false, grab: false });
const cls = CLASSES.find((c) => c.id === 'jupiter');
const match = new Match(cls, CLASSES.find((c) => c.id === 'susanoo'), null, { level: 3, player_side: 0 });
for (let i = 0; i < 45; i++) match.step(1 / 60, zero());
const f = match.fighters[0];
const view = Object.create(World3D.prototype);
view.renderer = null; view.scene = new THREE.Scene(); view.rigs = new Map();
f.lane = 0; f.roll = null; view.root_x = f.x;
const rig = view.build_mech(f.cls, null);
rig.group.position.set(f.x * 2.35, 0, -0.55);
rig.group.rotation.set(0, -0.42, 0);
view.pose_endoframe(f, rig);
rig.group.updateMatrixWorld(true);
const S = rig.skel.parts;
const fmt = (v) => '[' + v.x.toFixed(2) + ' ' + v.y.toFixed(2) + ' ' + v.z.toFixed(2) + ']';
const basis = (g, label) => {
  g.matrixWorld.decompose(new THREE.Vector3(), g.quaternion, new THREE.Vector3());
  const z = new THREE.Vector3(0, 0, 1).applyQuaternion(g.quaternion);   // authored front
  const y = new THREE.Vector3(0, 1, 0).applyQuaternion(g.quaternion);   // authored up / bone axis
  const x = new THREE.Vector3(1, 0, 0).applyQuaternion(g.quaternion);   // authored right
  console.log(label.padEnd(9) + ' front' + fmt(z) + '  up' + fmt(y) + '  right' + fmt(x) +
    '   front.x ' + (z.x >= 0 ? '>' : '<') + ' 0 ' + (Math.abs(z.x) > 0.3 ? 'OK' : 'SIDEWAYS'));
};
console.log('fighter facing ' + f.facing + ', body yaw -0.42, so world front should be about [' +
  (Math.cos(0.42) * f.facing).toFixed(2) + ' 0 ' + (Math.sin(0.42) * f.facing).toFixed(2) + ']');
basis(S.torso, 'torso');
basis(S.pelvis, 'pelvis');
basis(S.head, 'head');
for (let i = 0; i < 2; i++) basis(S.legs[i].foot, 'foot' + i);
for (let i = 0; i < 2; i++) basis(S.arms[i].upper, 'upper' + i);
for (let i = 0; i < 2; i++) basis(S.arms[i].hand, 'hand' + i);
