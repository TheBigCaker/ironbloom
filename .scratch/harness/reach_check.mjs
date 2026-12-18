// Throwaway: does each limb actually point where the body faces?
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
const wp = (g) => g.getWorldPosition(new THREE.Vector3());
const d = (a, b) => { const v = b.clone().sub(a); return 'dx ' + v.x.toFixed(2) + ' dy ' + v.y.toFixed(2) + ' dz ' + v.z.toFixed(2); };
// facing +1, body yawed -0.42: forward is +x. A hand past its shoulder is reaching forward.
for (let i = 0; i < 2; i++) {
  const A = S.arms[i];
  console.log('arm' + i + ' shoulder->wrist ' + d(wp(A.shoulder), wp(A.wrist)));
}
// toe tip vs heel: authored toes sit at z +0.32..0.47, the heel block at z -0.27
for (let i = 0; i < 2; i++) {
  const g = S.legs[i].foot;
  const toe = new THREE.Vector3(0, -0.086, 0.42).applyMatrix4(g.matrixWorld);
  const heel = new THREE.Vector3(0, -0.055, -0.27).applyMatrix4(g.matrixWorld);
  const v = toe.clone().sub(heel);
  console.log('foot' + i + ' heel->toe ' + 'dx ' + v.x.toFixed(2) + ' dy ' + v.y.toFixed(2) + ' dz ' + v.z.toFixed(2) +
    '   ' + (v.x > 0 ? 'FORWARD' : 'BACKWARD'));
}
// and the ankle each foot hangs from, so the toe is past the ankle
for (let i = 0; i < 2; i++) {
  const A = S.legs[i];
  const toe = new THREE.Vector3(0, -0.086, 0.42).applyMatrix4(A.foot.matrixWorld);
  console.log('foot' + i + ' ankle->toe ' + d(A.ankle.getWorldPosition(new THREE.Vector3()), toe));
}
