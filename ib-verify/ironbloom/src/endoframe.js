// THE ENDOFRAME, SOLVED ONCE.
//
// This is the joint solve the chassis is drawn from: the spine stretched to the
// class's own torso, the pelvis on its hips, the legs from acetabulum to foot, the
// arm from shoulder to elbow to wrist. It used to live inside world3d.pose_endoframe,
// which meant the part table had to keep a second copy of the same anatomy. Now the
// renderer and the part table call this one function: a part cannot be built from a
// pose the picture is not in.
//
// Two halves, deliberately:
//   endoframe_joints(f)   pure numbers, in SIM units (metres, +Y up, facing +X)
//   apply_endoframe(...)  writes those numbers onto skeleton.js's groups, in the
//                         drawn scale (VIS metres per body unit)
//
// Every joint that a muscle can name lives in the returned object. The renderer's
// muscle layer and the part table both read it, so a belly's origin cannot land on
// a bone that is somewhere else.
import * as THREE from '../vendor/three.module.js';
import { HEAD_LIFT } from './armor.js';

export const VIS_DRAW = 2.35;   // body units → metres of drawn chassis
export const DEPTH = 0.28;      // near/far limb separation, drawn

const V = (x, y) => ({ x, y });
const avg = (a, b) => V((a.x + b.x) / 2, (a.y + b.y) / 2);
const off = (a, dx, dy) => V(a.x + dx, a.y + dy);

function up_quat(dir) {
  const q = new THREE.Quaternion();
  q.setFromUnitVectors(new THREE.Vector3(0, 1, 0), dir.normalize());
  return q;
}

// The body's own frame: positions in sim metres, facing +X, +Y up. `arm` and `leg`
// carry the three joints of each limb in the same index order the chassis is built
// in (index 0 = the far limb, side −1; index 1 = the near limb, side +1).
export function endoframe_joints(f, { VIS = VIS_DRAW, hipw = 1 } = {}) {
  const p = f && f.parts;
  if (!p) return null;
  const root_x = 0;
  const arm = [];
  const leg = [];

  for (let i = 0; i < 2; i++) {
    const lg = p.legs[i];
    const hip = { x: p.hips.x + (i === 0 ? -1 : 1) * 0.11 * hipw, y: p.hips.y };
    const ankle = { x: lg.foot.x, y: lg.foot.y + 0.055 };
    leg.push({ hip, knee: lg.knee, ankle, foot: lg.foot, z: i === 0 ? -DEPTH : DEPTH });
  }

  for (let i = 0; i < 2; i++) {
    const arm_i = p.arms[i];
    const side = i === 0 ? -1 : 1;
    const sh = { x: p.chest.x + side * 0.335, y: p.chest.y + 0.26 };
    let dx = arm_i.tip.x - sh.x, dy = arm_i.tip.y - sh.y;
    const L2 = Math.hypot(dx, dy) || 1;
    dx /= L2;
    dy /= L2;
    // The tip is the end of a weapon, not the hand: blend toward a hanging arm as
    // it goes out of reach, so the frame keeps human proportions and only leans at
    // the cut.
    const aim = Math.min(1, L2 / 1.45);
    const hx = side * 0.30, hy = -0.96;
    const hl = Math.hypot(hx, hy) || 1;
    dx = dx * aim + (hx / hl) * (1 - aim);
    dy = dy * aim + (hy / hl) * (1 - aim);
    const dl = Math.hypot(dx, dy) || 1;
    dx /= dl;
    dy /= dl;
    const UPPER = 0.40, FORE = 0.36;
    const elbow = { x: sh.x + dx * UPPER - dy * 0.035 * side, y: sh.y + dy * UPPER + dx * 0.035 * side };
    const wrist = { x: elbow.x + dx * FORE, y: elbow.y + dy * FORE };
    arm.push({ sh, elbow, wrist, side, hand_end: { x: wrist.x + dx * 0.21, y: wrist.y + dy * 0.21 }, z: i === 0 ? -DEPTH : DEPTH });
  }

  // The column is authored 0.755 long inside a 1.5-scaled torso, pivoting at C1
  // (local 0.335). Stretch it so the lumbar reaches the pelvis of this chassis.
  const trunk_K = (0.335 + ((f.body.torso || 0.50) * VIS) / 1.5) / 0.755;
  const torso_run = (f.body && f.body.torso) || 0.50;

  const armJ = arm;
  const legJ = leg;

  const J = {
    // the frame the skeleton is posed on
    trunk_K,
    // head and neck
    head: { x: p.head.x, y: p.head.y + HEAD_LIFT },
    skull: { x: p.head.x, y: p.head.y + HEAD_LIFT + 0.05 },
    jaw: { x: p.head.x, y: p.head.y + HEAD_LIFT - 0.10 },
    mastoid: { x: p.head.x - f.facing * 0.02, y: p.head.y + HEAD_LIFT - 0.08 },
    orbit: { x: p.head.x + f.facing * 0.050, y: p.head.y + HEAD_LIFT + 0.005 },
    eye: { x: p.head.x + f.facing * 0.072, y: p.head.y + HEAD_LIFT + 0.005 },
    hyoid: { x: p.head.x + f.facing * 0.010, y: p.head.y + HEAD_LIFT - 0.135 },
    neck: { x: p.chest.x, y: p.chest.y + 0.15 },
    neck_base: { x: p.chest.x, y: p.chest.y + 0.21 },
    chest: { x: p.chest.x, y: p.chest.y },
    sternum: { x: p.chest.x + f.facing * 0.09, y: p.chest.y - 0.02 },
    sternum_low: { x: p.chest.x + f.facing * 0.08, y: p.chest.y - torso_run * 0.30 },
    ribs: { x: p.chest.x, y: p.chest.y - torso_run * 0.16 },
    ribs_upper: { x: p.chest.x, y: p.chest.y - torso_run * 0.10 },
    ribs_lower: { x: p.chest.x, y: p.chest.y - torso_run * 0.34 },
    thoracic: { x: p.chest.x, y: p.chest.y - torso_run * 0.22 },
    spine: avg(p.chest, p.hips),
    lumbar: { x: p.chest.x, y: p.chest.y - torso_run * 0.36 },
    pelvis: { x: p.hips.x, y: p.hips.y },
    pubis: { x: p.hips.x + f.facing * 0.05, y: p.hips.y - 0.07 },
    sacrum: { x: p.hips.x - f.facing * 0.05, y: p.hips.y + 0.02 },
    ischium: { x: p.hips.x - f.facing * 0.04, y: p.hips.y - 0.06 },
    coccyx: { x: p.hips.x - f.facing * 0.055, y: p.hips.y - 0.045 },
    clavicle: armJ.map((A, i) => ({ x: p.chest.x + (i ? 0.16 : -0.16), y: p.chest.y + 0.21 })),
    acromion: armJ.map((A) => ({ x: A.sh.x, y: A.sh.y + 0.05 })),
    scapula: armJ.map((A, i) => ({ x: p.chest.x + (i ? 0.19 : -0.19), y: p.chest.y + 0.10 })),
    scapula_spine: armJ.map((A, i) => ({ x: p.chest.x + (i ? 0.17 : -0.17), y: p.chest.y + 0.02 })),
    shoulder: armJ.map((A) => A.sh),
    humerus: armJ.map((A) => avg(A.sh, A.elbow)),
    elbow: armJ.map((A) => A.elbow),
    olecranon: armJ.map((A) => off(A.elbow, -f.facing * 0.05, -0.02)),
    radius: armJ.map((A) => avg(A.elbow, A.wrist)),
    wrist: armJ.map((A) => A.wrist),
    palm: armJ.map((A) => off(A.wrist, f.facing * 0.04, -0.01)),
    hand: armJ.map((A) => ({ x: A.wrist.x + (A.wrist.x - A.elbow.x) * 0.35, y: A.wrist.y + (A.wrist.y - A.elbow.y) * 0.35 })),
    fingers: armJ.map((A) => ({ x: A.wrist.x + (A.hand_end.x - A.wrist.x) * 1.18, y: A.wrist.y + (A.hand_end.y - A.wrist.y) * 1.18 })),
    hip: legJ.map((L) => L.hip),
    hip_back: legJ.map((L) => off(L.hip, -f.facing * 0.05, -0.01)),
    // the greater trochanter is lateral to the hip joint: an anchor needs its z
    gt: legJ.map((L) => ({ ...off(L.hip, f.facing * 0.045, -0.025), z: L.z })),
    femur: legJ.map((L) => avg(L.hip, L.knee)),
    femur_med: legJ.map((L) => ({ x: L.hip.x + (L.knee.x - L.hip.x) * 0.30, y: L.hip.y + (L.knee.y - L.hip.y) * 0.30 })),
    femur_low: legJ.map((L) => ({ x: L.hip.x + (L.knee.x - L.hip.x) * 0.72, y: L.hip.y + (L.knee.y - L.hip.y) * 0.72 })),
    knee: legJ.map((L) => L.knee),
    knee_back: legJ.map((L) => off(L.knee, -f.facing * 0.05, 0.0)),
    tibia: legJ.map((L) => avg(L.knee, L.ankle)),
    tibia_low: legJ.map((L) => ({ x: L.knee.x + (L.ankle.x - L.knee.x) * 0.70, y: L.knee.y + (L.ankle.y - L.knee.y) * 0.70 })),
    fibula: legJ.map((L) => off(avg(L.knee, L.ankle), f.facing * 0.02, 0.0)),
    ankle: legJ.map((L) => L.ankle),
    heel: legJ.map((L) => ({ x: L.ankle.x - f.facing * 0.06, y: L.ankle.y - 0.05 })),
    midfoot: legJ.map((L) => ({ x: L.foot.x + f.facing * 0.04, y: L.foot.y + 0.03 })),
    toe: legJ.map((L) => ({ x: L.foot.x + f.facing * 0.13, y: L.foot.y + 0.02 })),
    // the two limbs themselves, for the pose writer
    arm: armJ,
    leg: legJ,
  };

  // entheses the library names that the coarse frame does not carry: each is on
  // the bone it belongs to, offset from the joint that bone already has
  J.epicondyle_lat = armJ.map((A) => off(A.elbow, f.facing * 0.012, 0.012));
  J.epicondyle_med = armJ.map((A) => off(A.elbow, -f.facing * 0.012, 0.010));
  J.coronoid = armJ.map((A) => off(A.elbow, f.facing * 0.020, -0.018));
  J.radial_tuberosity = armJ.map((A) => ({ x: A.elbow.x + (A.wrist.x - A.elbow.x) * 0.14, y: A.elbow.y + (A.wrist.y - A.elbow.y) * 0.14 }));
  J.wrist_radial = armJ.map((A) => off(A.wrist, f.facing * 0.012, 0.0));
  J.wrist_ulnar = armJ.map((A) => off(A.wrist, -f.facing * 0.012, 0.0));
  J.metacarpal_heads = armJ.map((A) => ({ x: A.wrist.x + (A.hand_end.x - A.wrist.x) * 0.55, y: A.wrist.y + (A.hand_end.y - A.wrist.y) * 0.55 }));
  J.iliac_crest = legJ.map((L) => off(L.hip, -f.facing * 0.010, 0.085));
  J.pubic_crest = legJ.map((L) => off(L.hip, f.facing * 0.050, -0.070));
  J.ischial_tuberosity = legJ.map((L) => off(L.hip, -f.facing * 0.045, -0.075));
  J.adductor_tubercle = legJ.map((L) => off(L.hip, f.facing * 0.020, -0.060));
  J.linea_aspera = legJ.map((L) => ({ x: L.hip.x + (L.knee.x - L.hip.x) * 0.45 - f.facing * 0.012, y: L.hip.y + (L.knee.y - L.hip.y) * 0.45 }));
  J.tibial_tuberosity = legJ.map((L) => off(L.knee, f.facing * 0.015, -0.035));
  J.gerdy = legJ.map((L) => off(L.knee, f.facing * 0.030, -0.020));
  J.fibular_head = legJ.map((L) => off(L.knee, -f.facing * 0.030, -0.030));
  J.calcaneal_tuberosity = legJ.map((L) => ({ x: L.ankle.x - f.facing * 0.055, y: L.ankle.y - 0.055 }));
  J.navicular = legJ.map((L) => ({ x: L.foot.x + f.facing * 0.035, y: L.foot.y + 0.020 }));
  J.hallux = legJ.map((L) => ({ x: L.foot.x + f.facing * 0.135, y: L.foot.y + 0.010 }));
  J.rib_1 = { x: p.chest.x + f.facing * 0.02, y: p.chest.y - torso_run * 0.05 };
  J.rib_12 = { x: p.chest.x, y: p.chest.y - torso_run * 0.40 };
  J.nuchal_line = { x: p.head.x - f.facing * 0.045, y: p.head.y + HEAD_LIFT + 0.030 };
  J.angle_mandible = { x: p.head.x - f.facing * 0.040, y: p.head.y + HEAD_LIFT - 0.115 };
  J.zygomatic_arch = { x: p.head.x + f.facing * 0.030, y: p.head.y + HEAD_LIFT - 0.045 };
  J.xiphoid = { x: p.chest.x + f.facing * 0.070, y: p.chest.y - torso_run * 0.40 };
  J.costal_margin = { x: p.chest.x + f.facing * 0.060, y: p.chest.y - torso_run * 0.34 };
  J.symphysis = { x: p.hips.x + f.facing * 0.045, y: p.hips.y - 0.060 };
  J.sacral_crest = { x: p.hips.x - f.facing * 0.060, y: p.hips.y + 0.010, z: 0 };
  J.navel = { x: p.hips.x + f.facing * 0.075, y: p.hips.y + 0.125 };

  return J;
}

// Write the solve onto the skeleton. Same arithmetic as the renderer always did,
// only now it is the shared one.
export function apply_endoframe(skel, f, J, { VIS = VIS_DRAW, root_x = 0, depth = DEPTH } = {}) {
  const p = f && f.parts;
  if (!p || !skel || !J) return;
  const S = skel.parts;
  const W = (c, z) => new THREE.Vector3((c.x - root_x) * VIS, c.y * VIS, z);
  const lean = (a, b) => -Math.atan2(a.x - b.x, a.y - b.y);
  const bone_to = (g, a, b, z) => {
    const A = new THREE.Vector3((a.x - root_x) * VIS, a.y * VIS, z);
    const B = new THREE.Vector3((b.x - root_x) * VIS, b.y * VIS, z);
    const len = A.distanceTo(B) || 1e-3;
    g.position.copy(A);
    g.quaternion.copy(up_quat(new THREE.Vector3().subVectors(B, A)));
    g.scale.set(1, len, 1);
    g.visible = true;
  };

  S.torso.position.copy(W(p.chest, 0));
  S.torso.rotation.z = lean(p.chest, p.hips);
  S.trunk.scale.y = J.trunk_K;
  S.trunk.position.y = (1 - J.trunk_K) * 0.335;
  S.pelvis.position.copy(W(p.hips, 0));
  S.pelvis.rotation.z = lean(p.hips, p.chest) * 0.5;
  S.head.position.copy(W({ x: p.head.x, y: p.head.y + HEAD_LIFT }, 0));
  S.head.rotation.z = lean(p.head, p.chest) * 0.85;
  bone_to(S.neck, { x: p.chest.x, y: p.chest.y + 0.21 }, { x: p.head.x, y: p.head.y + 0.01 }, 0);

  for (let i = 0; i < 2; i++) {
    const L = S.legs[i];
    const j = J.leg[i];
    bone_to(L.thigh, j.hip, j.knee, j.z);
    bone_to(L.shin, j.knee, j.ankle, j.z);
    L.knee.position.copy(W(j.knee, j.z));
    L.ankle.position.copy(W(j.ankle, j.z));
    L.foot.position.set((j.foot.x - root_x) * VIS, j.foot.y * VIS, j.z);
    L.foot.rotation.y = 0;
  }
  for (let i = 0; i < 2; i++) {
    const A = S.arms[i];
    const j = J.arm[i];
    bone_to(A.upper, j.sh, j.elbow, j.z);
    bone_to(A.fore, j.elbow, j.wrist, j.z);
    bone_to(A.hand, j.wrist, j.hand_end, j.z);
    A.shoulder.position.copy(W(j.sh, j.z));
    A.elbow.position.copy(W(j.elbow, j.z));
    A.wrist.position.copy(W(j.wrist, j.z));
  }
}
