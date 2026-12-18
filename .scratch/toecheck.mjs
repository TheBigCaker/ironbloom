// throwaway: where do each side's toe and heel land on the wash camera the dump wrote?
// projects the posed foot points through wash_cam_build/wash_project's own math.
import fs from 'node:fs';
import { pathToFileURL } from 'node:url';

const IRON = '/workspace/chats/8fb3092fac3b51b14e813c17/ironbloom';
const load = (r) => import(pathToFileURL(IRON + '/' + r).href);
const THREE = await load('vendor/three.module.js');
const { World3D } = await load('src/world3d.js');
const { Match } = await load('src/match.js');
const { CLASSES } = await load('src/config.js');

const zero = () => ({ x: 0, y: 0, sx: 0, yaw: 0, pad: false, roll: false, dodge: false, lh: false, rh: false,
  lh_down: false, rh_down: false, lf: false, rf: false, lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false, crown: false, grab: false });

const cls = CLASSES.find((c) => c.id === 'jupiter');
const foe = CLASSES.find((c) => c.id === 'susanoo');
const match = new Match(cls, foe, null, { level: 3, player_side: 0 });
for (let i = 0; i < 45; i++) match.step(1 / 60, zero());

const W = 3840, H = 2160;
const project = (cam, p) => {
  const fwd = new THREE.Vector3(cam[1][0] - cam[0][0], cam[1][1] - cam[0][1], cam[1][2] - cam[0][2]).normalize();
  const right = new THREE.Vector3().crossVectors(fwd, new THREE.Vector3(0, 1, 0)).normalize();
  const focal = (H * 0.5) / Math.tan((cam[2] * 0.5 * Math.PI) / 180);
  const rel = new THREE.Vector3(p[0] - cam[0][0], p[1] - cam[0][1], p[2] - cam[0][2]);
  return +((W / 2 + right.dot(rel) * focal / fwd.dot(rel))).toFixed(1);
};

for (const side of [0, 1]) {
  const meta = JSON.parse(fs.readFileSync(side === 0 ? '/tmp/ib-a.json' : '/tmp/ib-b.json', 'utf8'));
  const cam = [meta.cam_pos, meta.cam_target, meta.fov_deg];
  const f = match.fighters[side];
  f.lane = 0;
  const view = Object.create(World3D.prototype);
  view.renderer = null; view.scene = new THREE.Scene(); view.rigs = new Map();
  view.root_x = f.x;
  const rig = view.build_mech(f.cls, null);
  rig.group.position.set(f.x * 2.35, 0, side === 0 ? -0.55 : 0.55);
  rig.group.rotation.set(0, -f.facing * 0.42, 0);
  view.pose_endoframe(f, rig);
  rig.group.updateMatrixWorld(true);
  const S = rig.skel.parts;
  const at = (g, x, y, z) => new THREE.Vector3(x, y, z).applyMatrix4(g.matrixWorld).toArray();
  console.log('side ' + side + '  ' + f.cls.id + '  facing ' + f.facing +
    '  meta.facing ' + meta.facing);
  for (let i = 0; i < 2; i++) {
    const g = S.legs[i].foot;
    const toe = at(g, 0, -0.086, 0.42), heel = at(g, 0, -0.055, -0.27);
    const tx = project(cam, toe), hx = project(cam, heel);
    console.log('  foot' + i + '  toe world x ' + toe[0].toFixed(2) + ' -> screen ' + tx +
      '   heel world x ' + heel[0].toFixed(2) + ' -> screen ' + hx +
      '   toe ' + (tx > hx ? 'right of heel ' : 'left of heel ') + (tx - hx).toFixed(1) + ' px');
  }
}
