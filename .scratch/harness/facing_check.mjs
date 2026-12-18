// Throwaway: where does each posed member's authored front (+z) and up (+y)
// point in world space after pose_endoframe?
import * as THREE from '../../ironbloom/vendor/three.module.js';
import { World3D } from '../../ironbloom/src/world3d.js';
import { Match } from '../../ironbloom/src/match.js';
import { CLASSES } from '../../ironbloom/src/config.js';

const zero = () => ({ x: 0, y: 0, sx: 0, yaw: 0, pad: false, roll: false, dodge: false, lh: false, rh: false,
  lh_down: false, rh_down: false, lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false, crown: false, grab: false });

const cls = CLASSES.find((c) => c.id === 'jupiter');
const foe = CLASSES.find((c) => c.id === 'susanoo');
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

const S = rig.skel.parts;
const fmt = (v) => '[' + v.toArray().map((x) => x.toFixed(2)).join(', ') + ']';
const gp = new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0, 1, 0), -0.42);
const probe = (label, g) => {
  const q = new THREE.Quaternion().copy(gp).multiply(g.quaternion);
  const front = new THREE.Vector3(0, 0, 1).applyQuaternion(q);
  const up = new THREE.Vector3(0, 1, 0).applyQuaternion(q);
  console.log(label.padEnd(9) + ' pos ' + fmt(g.position) + '  q ' + fmt(new THREE.Vector3(...q.toArray().slice(0, 3))) + '  front ' + fmt(front) + '  up ' + fmt(up));
};

console.log('facing %d  f.x %.3f  root_x %.3f', f.facing, f.x, view.root_x);
probe('torso', S.torso);
probe('pelvis', S.pelvis);
probe('head', S.head);
probe('neck', S.neck);
for (let i = 0; i < 2; i++) {
  probe('thigh' + i, S.legs[i].thigh);
  probe('shin' + i, S.legs[i].shin);
  probe('foot' + i, S.legs[i].foot);
  probe('upper' + i, S.arms[i].upper);
  probe('fore' + i, S.arms[i].fore);
  probe('hand' + i, S.arms[i].hand);
}

// where do the toes and the heel of each foot actually land, in world x?
const raw = (obj) => {
  obj.updateWorldMatrix(true, true);
  const out = [];
  obj.traverse((o) => {
    if (!o.isMesh || !o.geometry?.attributes?.position) return;
    const a = o.geometry.attributes.position;
    const v = new THREE.Vector3();
    for (let i = 0; i < a.count; i++) {
      v.fromBufferAttribute(a, i).applyMatrix4(o.matrixWorld);
      out.push(v.x);
    }
  });
  return out;
};
for (let i = 0; i < 2; i++) {
  const xs = raw(S.legs[i].foot);
  const base = S.legs[i].foot.getWorldPosition(new THREE.Vector3()).x;
  console.log('foot' + i + ' ankle x %s  geometry x %s..%s  (toes %s)',
    base.toFixed(3), Math.min(...xs).toFixed(3), Math.max(...xs).toFixed(3),
    (Math.max(...xs) - base) > (base - Math.min(...xs)) ? 'FORWARD of the ankle' : 'BEHIND the ankle');
}
