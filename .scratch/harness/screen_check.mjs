// Throwaway: project the members to screen space with the dump's own camera, so
// "which way does it face in the picture" is a number and not an impression.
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
// the dump's camera, from /tmp/pose3.json
const meta = JSON.parse((await import('node:fs')).readFileSync('/tmp/pose3.json', 'utf8'));
const cam = new THREE.PerspectiveCamera(meta.fov_deg, 1920 / 1080, 0.1, 200);
cam.position.set(...meta.cam_pos);
cam.lookAt(new THREE.Vector3(...meta.cam_target));
cam.updateMatrixWorld(true);
cam.updateProjectionMatrix();
const screen = (v) => { const p = v.clone().project(cam); return { x: (p.x * 0.5 + 0.5) * 1920, y: (0.5 - p.y * 0.5) * 1080 }; };
const at = (g, x, y, z) => new THREE.Vector3(x, y, z).applyMatrix4(g.matrixWorld);
const say = (label, a, b) => {
  const A = screen(a), B = screen(b);
  console.log(label.padEnd(14) + ' A x ' + A.x.toFixed(0) + '  B x ' + B.x.toFixed(0) +
    '   B is ' + (B.x > A.x ? 'RIGHT of' : 'LEFT of') + ' A by ' + Math.abs(B.x - A.x).toFixed(0) + ' px');
};
const wp = (g) => g.getWorldPosition(new THREE.Vector3());
for (let i = 0; i < 2; i++) say('foot' + i + ' toe', at(S.legs[i].foot, 0, -0.086, -0.27), at(S.legs[i].foot, 0, -0.086, 0.42));
say('skull jaw/occip', at(S.head, 0, -0.10, -0.06), at(S.head, 0, -0.05, 0.10));
say('sternum->spine', at(S.torso, 0, 0.05, -0.08), at(S.torso, 0, 0.05, 0.10));
for (let i = 0; i < 2; i++) say('arm' + i + ' sh->wr', wp(S.arms[i].shoulder), wp(S.arms[i].wrist));
console.log('\nfighter facing ' + f.facing + '; the sim moves this fighter toward +x when facing is +1');
