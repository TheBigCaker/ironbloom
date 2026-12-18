// Where AXIAL_PLANE comes from: the drawn chassis's own |z|, per axial region.
// node tools/axial-measure.mjs [chassis]
//
// The part table puts a sided belly that states no offset on its region's plane,
// and that plane is the one geometry in the muscle library that is not a measured
// mass. This prints it against the bone: for every axial bone (a limb hangs away
// from the midline and would inflate the half-width), its vertices' |z| in sim
// metres, banded by the bone's own centroid height against the joint solve.
import * as THREE from '../vendor/three.module.js';
import { build_skeleton } from '../src/skeleton.js';
import { CLASSES } from '../src/config.js';
import { endoframe_joints, apply_endoframe, VIS_DRAW, DEPTH } from '../src/endoframe.js';
import { Fighter } from '../src/body.js';
import { AXIAL_PLANE } from '../src/muscle/lateral.js';

export const LIMB = /^(femur|tibia|fibula|tarsal|metatarsal|phalang|humerus|radius|ulna|metacarpal|clavicle|scapula|hip)/;

export function axial_z(cls) {
  const f = new Fighter({ cls, name: cls.id, x: 0, facing: 1, driven: false });
  f.parts = f.measure();
  const skel = build_skeleton(cls);
  const J = endoframe_joints(f, { VIS: VIS_DRAW, hipw: skel.hip.w });
  apply_endoframe(skel, f, J, { VIS: VIS_DRAW, root_x: 0, depth: DEPTH });
  skel.group.updateMatrixWorld(true);
  const region = (y) => (y > (J.head.y + J.neck.y) / 2 ? 'head'
    : y > (J.neck.y + J.chest.y) / 2 ? 'neck' : 'trunk');
  const z = { head: [], neck: [], trunk: [] };
  const v = new THREE.Vector3();
  for (const reg of skel.bone_list) {
    if (LIMB.test(reg.id)) continue;
    const push = (o) => {
      const g = o.geometry;
      if (!g || !g.attributes || !g.attributes.position) return;
      const a = g.attributes.position;
      for (let i = 0; i < a.count; i++) {
        v.fromBufferAttribute(a, i).applyMatrix4(o.matrixWorld);
        z[region(v.y / VIS_DRAW)].push(Math.abs(v.z) / VIS_DRAW);
      }
    };
    push(reg.mesh);
    for (const e of reg.extras) push(e);
  }
  return z;
}

const pct = (arr, p) => {
  const s = arr.slice().sort((x, y) => x - y);
  return s.length ? s[Math.min(s.length - 1, Math.floor((p / 100) * s.length))] : NaN;
};

if (import.meta.url === `file://${process.argv[1]}`) {
  const cls = CLASSES.find((c) => c.id === (process.argv[2] || 'susanoo')) || CLASSES[0];
  const z = axial_z(cls);
  const out = {};
  for (const name of Object.keys(z)) {
    const a = z[name];
    out[name] = {
      n: a.length,
      p25: +pct(a, 25).toFixed(4), p50: +pct(a, 50).toFixed(4), p90: +pct(a, 90).toFixed(4),
      plane: AXIAL_PLANE[name],
    };
  }
  console.log(cls.id, JSON.stringify(out, null, 2));
}
