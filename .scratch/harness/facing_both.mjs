// Throwaway: both fighters, placed exactly as World3D.sync places them
// (z = idx ? +0.55 : -0.55, group yaw = -f.facing * YAW), then measured.
import * as THREE from '../../ironbloom/vendor/three.module.js';
import { World3D } from '../../ironbloom/src/world3d.js';
import { Match } from '../../ironbloom/src/match.js';
import { CLASSES } from '../../ironbloom/src/config.js';

const YAW = 0.42, VIS = 2.35;
const zero = () => ({ x: 0, y: 0, sx: 0, yaw: 0, pad: false, roll: false, dodge: false, lh: false, rh: false,
  lh_down: false, rh_down: false, lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false, crown: false, grab: false });
const cls = CLASSES.find((c) => c.id === 'jupiter');
const match = new Match(cls, CLASSES.find((c) => c.id === 'susanoo'), null, { level: 3, player_side: 0 });
for (let i = 0; i < 45; i++) match.step(1 / 60, zero());

const view = Object.create(World3D.prototype);
view.renderer = null; view.scene = new THREE.Scene(); view.rigs = new Map();

const fmt = (v) => '[' + v.x.toFixed(2) + ' ' + v.y.toFixed(2) + ' ' + v.z.toFixed(2) + ']';
const basis = (g) => {
  const q = new THREE.Quaternion(); g.matrixWorld.decompose(new THREE.Vector3(), q, new THREE.Vector3());
  return {
    front: new THREE.Vector3(0, 0, 1).applyQuaternion(q),
    up: new THREE.Vector3(0, 1, 0).applyQuaternion(q),
    right: new THREE.Vector3(1, 0, 0).applyQuaternion(q),
  };
};
const at = (g, x, y, z) => new THREE.Vector3(x, y, z).applyMatrix4(g.matrixWorld);
const wp = (g) => g.getWorldPosition(new THREE.Vector3());

match.fighters.forEach((f, idx) => {
  f.lane = 0; f.roll = null;
  view.root_x = f.x;
  const rig = view.build_mech(f.cls, null);
  // exactly World3D.sync's placement
  rig.group.position.set(f.x * VIS, 0, idx === 0 ? -0.55 : 0.55);
  rig.group.rotation.y = -f.facing * YAW;
  view.pose_endoframe(f, rig);
  rig.group.updateMatrixWorld(true);
  const S = rig.skel.parts;

  console.log('---- fighter ' + idx + ' (' + f.cls.id + ')  facing ' + f.facing +
    '   x ' + f.x.toFixed(2) + '  group yaw ' + (-f.facing * YAW).toFixed(2));
  const want = f.facing > 0 ? 1 : -1;
  const ok = (a) => (Math.sign(a.x) === want && Math.abs(a.x) > 0.3) ? 'OK' : 'WRONG';
  for (const [label, g] of [['torso', S.torso], ['pelvis', S.pelvis], ['head', S.head],
    ['foot0', S.legs[0].foot], ['foot1', S.legs[1].foot]]) {
    const b = basis(g);
    console.log('  ' + label.padEnd(7) + ' front' + fmt(b.front) + '  up' + fmt(b.up) + '  right' + fmt(b.right) +
      '   front.x ' + ok(b.front));
  }
  for (let i = 0; i < 2; i++) {
    const g = S.legs[i].foot;
    const toe = at(g, 0, -0.086, 0.42), heel = at(g, 0, -0.055, -0.27);
    const ankle = wp(S.legs[i].ankle);
    const v = toe.clone().sub(heel), a = toe.clone().sub(ankle);
    console.log('  foot' + i + ' heel->toe dx ' + v.x.toFixed(2) + ' dz ' + v.z.toFixed(2) +
      '  ankle->toe dx ' + a.x.toFixed(2) +
      '   ' + (Math.sign(v.x) === want ? 'TOES FORWARD' : 'TOES BACKWARD'));
  }
  for (let i = 0; i < 2; i++) {
    const A = S.arms[i];
    const v = wp(A.wrist).sub(wp(A.shoulder));
    console.log('  arm' + i + '  shoulder->wrist dx ' + v.x.toFixed(2) + ' dy ' + v.y.toFixed(2) +
      '   ' + (Math.sign(v.x) === want ? 'REACHES FORWARD' : 'REACHES BACKWARD'));
  }
  console.log('  rig x in world ' + rig.group.position.x.toFixed(2) + ' z ' + rig.group.position.z.toFixed(2));
});
console.log('\nseparation: fighter0 x ' + match.fighters[0].x.toFixed(2) +
  '  fighter1 x ' + match.fighters[1].x.toFixed(2) + '  (they must face each other)');
