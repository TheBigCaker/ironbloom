// Project both fighters' heel/toe/ankle through the exact camera the shot script
// hands the game (cam(x, 0.75, 2.1, x, 0.16, 0), fov 36, 1600x900).
import * as THREE from '../../ironbloom/vendor/three.module.js';
import { World3D } from '../../ironbloom/src/world3d.js';
import { Match } from '../../ironbloom/src/match.js';
import { CLASSES } from '../../ironbloom/src/config.js';

const YAW = 0.42, VIS = 2.35, W = 1600, H = 900;
const zero = () => ({ x: 0, y: 0, sx: 0, yaw: 0, pad: false, roll: false, dodge: false, lh: false, rh: false,
  lh_down: false, rh_down: false, lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false, crown: false, grab: false });
const match = new Match(CLASSES.find((c) => c.id === 'jupiter'), CLASSES.find((c) => c.id === 'susanoo'),
  null, { level: 3, player_side: 0 });
for (let i = 0; i < 45; i++) match.step(1 / 60, zero());

const view = Object.create(World3D.prototype);
view.renderer = null; view.scene = new THREE.Scene(); view.rigs = new Map();

const px = (cam, v) => {
  const p = v.clone().project(cam);
  return { x: +((p.x + 1) / 2 * W).toFixed(1), y: +((1 - p.y) / 2 * H).toFixed(1) };
};
const at = (g, x, y, z) => new THREE.Vector3(x, y, z).applyMatrix4(g.matrixWorld);
const wp = (g) => g.getWorldPosition(new THREE.Vector3());

match.fighters.forEach((f, idx) => {
  f.lane = 0; f.roll = null;
  view.root_x = f.x;
  const rig = view.build_mech(f.cls, null);
  rig.group.position.set(f.x * VIS, 0, idx === 0 ? -0.55 : 0.55);
  rig.group.rotation.y = -f.facing * YAW;
  view.pose_endoframe(f, rig);
  rig.group.updateMatrixWorld(true);
  const S = rig.skel.parts, gx = f.x * VIS;

  const cam = new THREE.PerspectiveCamera(36, W / H, 0.1, 140);
  cam.position.set(gx, 0.75, 2.1);
  cam.lookAt(gx, 0.16, 0);
  cam.updateMatrixWorld(true);

  console.log('---- fighter ' + idx + ' (' + f.cls.id + ') facing ' + f.facing);
  for (let i = 0; i < 2; i++) {
    const g = S.legs[i].foot;
    const toe = px(cam, at(g, 0, -0.086, 0.42)), heel = px(cam, at(g, 0, -0.055, -0.27));
    const ank = px(cam, wp(S.legs[i].ankle));
    console.log('  foot' + i + '  heel x ' + heel.x + '  ankle x ' + ank.x + '  toe x ' + toe.x +
      '   toe-heel ' + (toe.x - heel.x).toFixed(1) + ' px  ' +
      ((toe.x < heel.x ? 'toes left of heel' : 'toes right of heel') +
        '  ' + (Math.sign(toe.x - heel.x) === Math.sign(f.facing) ? 'OK' : 'WRONG')));
  }
  // head: the jaw must sit on the facing side of the occiput
  const jaw = px(cam, at(S.head, 0, -0.05, 0.16)), occ = px(cam, at(S.head, 0, 0.0, -0.14));
  console.log('  head   occiput x ' + occ.x + '  jaw x ' + jaw.x + '   jaw-occiput ' +
    (jaw.x - occ.x).toFixed(1) + ' px  ' +
    ((jaw.x < occ.x ? 'face points left' : 'face points right') + '  ' +
      (Math.sign(jaw.x - occ.x) === Math.sign(f.facing) ? 'OK' : 'WRONG')));
});
