// Mounting the forged armour on the rig: one GLB per piece, driven every frame
// from the same joints the simulation computed.
//
// The arm is solved here, once, and the chassis and the armour both read it. It
// used to be solved in two places from two different shoulders, which is why the
// upper arm went back into the chest and the fist sat at the waist.
import * as THREE from '../vendor/three.module.js';
import { load_glb } from './glb.js';
import { build_pauldron } from './spectral.js';
import { pelvis_frame } from './skeleton.js';

const VIS = 2.35;
const DEPTH = 0.28;
const BASE = 'assets/armor/';

export const HEAD_LIFT = 0.15;   // body units from the head joint to the helmet
const SHOULDER_OUT = 0.30;       // the pauldron socket, out from the chest centre
const SHOULDER_UP = 0.12;
const UPPER = 0.34;              // authored upper-arm length, body units
const FOREARM = 0.30;            // authored forearm length, body units
const HAND = 0.13;

const BILATERAL = ['shoulder', 'upperarm', 'forearm', 'hand', 'thigh', 'shin', 'foot'];

// Chassis volumes that a forged piece fully replaces. Everything else stays and
// becomes the wireframe armature.
const VOLUMES = ['head', 'face', 'eyes', 'fin', 'antenna', 'chest', 'chest_side', 'chest_v',
  'collar', 'hatch', 'pelvis', 'skirts', 'backpack', 'pauldron', 'pauldron_trim', 'pauldron_lip'];

const up_quat = (d) => new THREE.Quaternion().setFromUnitVectors(new THREE.Vector3(0, 1, 0), d.normalize());

// shoulder → elbow → wrist, in body units. THE ARM IS THE BODY'S OWN CHAIN:
// measure() exposes the physique's honest elbow, wrist and fist — the rods the
// physics itself swings — and every consumer hangs on those when they exist.
// This solve is the fallback for a rig built without a chain (tests): the tip
// distance is clamped to the anatomy's reach (upper 0.34, fore 0.30), the
// elbow sits at the circle intersection of the two bone lengths with the
// fold's perp side, and the wrist is the forearm's END — 0.30 from the elbow
// — never a fraction of the way to a weapon tip that may sit two bone-lengths
// past the hand. The blade still reaches the tip: weapon_solve draws the butt
// back behind the fist to bridge whatever grip-to-tip span remains.
export function arm_joints(chest, arm, side) {
  if (arm.elbow && arm.wrist && arm.handEnd) {
    return { sh: arm.sh, elbow: arm.elbow, wrist: arm.wrist, hand: arm.handEnd };
  }
  const sh = { x: chest.x + side * SHOULDER_OUT, y: chest.y + SHOULDER_UP };
  const L1 = UPPER, L2 = FOREARM;
  const reach = L1 + L2 - 0.015;                    // never quite locked straight
  let dx = arm.tip.x - sh.x, dy = arm.tip.y - sh.y;
  let dist = Math.hypot(dx, dy) || 0.001;
  // clamp the TIP, not the bones: a tip past the arm's reach is solved at the
  // reach's end, in the tip's own direction, and the weapon bridges the rest
  const ux = dx / dist, uy = dy / dist;
  dist = Math.min(dist, reach);
  dist = Math.max(dist, 0.20);                      // the elbow never folds into the chest
  const tx = sh.x + ux * dist, ty = sh.y + uy * dist;
  // the fold picks the bend's side (the tissue elbow's own side), else the
  // geometric guess: the joint bends BACK off the shoulder→tip line, away from
  // the body's centre, so the bend reads on screen. Its SIZE is not chosen —
  // at the circle intersection both bones reach the clamped tip exactly.
  const bendSide = arm.fold && Math.sign(arm.fold.perp) ? Math.sign(arm.fold.perp) : (side < 0 ? -1 : 1);
  const along = Math.max(0, Math.min(1, (L1 * L1 - L2 * L2 + dist * dist) / (2 * dist * dist))) * dist;
  const perp = Math.sqrt(Math.max(0, L1 * L1 - along * along)) * bendSide;
  const elbow = {
    x: sh.x + ux * along - uy * perp,
    y: sh.y + uy * along + ux * perp,
  };
  // the wrist is the FOREARM'S END along the elbow→tip line — full length,
  // not a 72% pin that stretched the bone toward a far tip
  const dx2 = tx - elbow.x, dy2 = ty - elbow.y;
  const l2 = Math.hypot(dx2, dy2) || 0.001;
  const wrist = {
    x: elbow.x + (dx2 / l2) * L2,
    y: elbow.y + (dy2 / l2) * L2,
  };
  return { sh, elbow, wrist };
}

export async function load_kit(titan) {
  const man = await (await fetch(`${BASE}manifest.json`)).json();
  const entry = man.titans?.[titan];
  // v1 manifests were a bare name→file map; v2 carries per-piece tri counts too
  const files = entry?.files || entry;
  if (!files) throw new Error(`no armour for ${titan}`);
  const kit = {};
  await Promise.all(Object.entries(files).map(async ([name, file]) => {
    kit[name] = await load_glb(`${BASE}${titan}/${file}`);
  }));
  return kit;
}

export function mount(rig, kit) {
  rig.pieces = {};
  for (const [name, obj] of Object.entries(kit)) {
    if (name === 'shoulder') {
      // The pauldron is mounted twice over: the forged mesh, and the spectral
      // build of the same shape. One wrapper per side holds both, so pose_kit
      // transforms them together and a capture can swap between them on one
      // frozen frame.
      // the spectral build is authored in body units like the forge, so it needs
      // the same metre scale the GLBs were baked with
      // The spectrum is the same 437 bytes at every density, so density is a
      // free choice per frame: three builds, one asset. The mesh would need three
      // separate files to offer the same.
      const LOD = [{ sides: 26, rings: 9 }, { sides: 16, rings: 6 }, { sides: 10, rings: 4 }];
      const lods = LOD.map((o) => {
        const b = build_pauldron(rig.cls || {}, o);
        b.group.scale.setScalar(VIS);
        return b;
      });
      const wrap = (glb) => {
        const w = new THREE.Group();
        w.add(glb);
        for (const l of lods) {
          const g = l.group.clone(true);
          // the forged mesh is the default look, so the spectral builds start
          // hidden: left visible they stack as three extra shells on one
          // shoulder, which is what the A/B hook was meant to avoid
          g.visible = false;
          w.add(g);
        }
        return w;
      };
      const a = wrap(obj), b = wrap(obj.clone(true));
      rig.group.add(a, b);
      rig.pieces[name] = [a, b];
      // children[0] is the forged mesh, children[1..] the spectral LODs
      rig.spectral_pauldron = {
        mesh: [a.children[0], b.children[0]],
        lods: lods.map((_, i) => [a.children[i + 1], b.children[i + 1]]),
        // the forged mesh stays the default until the spectral look is signed
        // off; the A/B hook switches modes on a frozen frame
        mode: 'mesh',
        radius: (lods[0].stats.radius || 0.21) * VIS,
        active: 0,
        stats: lods[0].stats,
        lod_stats: lods.map((l) => l.stats),
      };
    } else if (BILATERAL.includes(name)) {
      const a = obj.clone(true), b = obj.clone(true);
      rig.group.add(a, b);
      rig.pieces[name] = [a, b];
    } else {
      rig.group.add(obj);
      rig.pieces[name] = obj;
    }
  }
  // The chassis stops being surface and becomes the hologram under the plates.
  // The volumes an armour piece already covers are dropped — a second wireframe
  // of the same chest just muddies the plate — while the armature (neck, waist,
  // arms, legs) keeps glowing through every gap.
  for (const k of VOLUMES) {
    const v = rig[k];
    if (Array.isArray(v)) v.forEach((m) => { m.visible = false; });
    else if (v) v.visible = false;
  }
  for (const m of rig.body || []) {
    if (!m.visible) continue;
    m.material = rig.wire;
    m.castShadow = false;
  }
  rig.kit = true;
}

// How much steel to draw for a hand. The tip is the simulation's tip — that is
// not negotiable. What the last pass got wrong is the other end: with the fist
// out on the wrist, tip − wrist collapses at idle and the blade shrank to a nub.
// A hand grips a weapon near its butt, so the blade runs back behind the fist by
// the difference, and the point stays exactly where the rules think it is.
export function weapon_solve(w, wrist, tip, sh) {
  const dx = tip.x - wrist.x, dy = tip.y - wrist.y;
  const gut = Math.hypot(dx, dy) || 0.001;
  const want = Math.min((w?.reach || 1) * 0.85, 1.15);
  const back = Math.min(Math.max(0, want - gut), 0.55);
  const ux = dx / gut, uy = dy / gut;
  return {
    gut, back, len: gut + back,
    butt: { x: wrist.x - ux * back, y: wrist.y - uy * back },
  };
}

function seg(m, a, b, baseLen, side, z, rx) {
  const A = new THREE.Vector3((a.x - rx) * VIS, a.y * VIS, z);
  const B = new THREE.Vector3((b.x - rx) * VIS, b.y * VIS, z);
  const len = A.distanceTo(B) || 0.001;
  m.position.copy(A).add(B).multiplyScalar(0.5);
  m.quaternion.copy(up_quat(new THREE.Vector3().subVectors(B, A)));
  m.scale.set(side, len / (baseLen * VIS), 1);
}

export function pose_kit(w, rig, f, p) {
  const S = rig.pieces;
  if (!S) return;
  const rx = w.root_x;
  const put = (m, x, y, z = 0) => { if (m) m.position.set((x - rx) * VIS, y * VIS, z); };
  // The kit is forged on the reference frame (torso 0.50, head_r 0.105). The
  // pieces hang off the joints, so the only offsets that need this chassis's
  // numbers are the ones that sit between two joints: the abdomen is hung on
  // its own chest→hip run, and the helmet clears a skull of its own radius.
  const torso = p.chest.y - p.hips.y || f.body?.torso || 0.50;

  const head_r = f.body?.head_r ?? 0.105;
  put(S.helmet, p.head.x, p.head.y + HEAD_LIFT * (head_r / 0.105), 0.05 * VIS);
  put(S.gorget, p.chest.x, p.chest.y + 0.19, 0);
  put(S.chest, p.chest.x, p.chest.y, 0);
  put(S.abdomen, p.chest.x, p.chest.y - torso * 0.52, 0);
  // The hips piece is forged on the reference pelvis. A titan's basin is wider or
  // narrower and deeper or shallower than that, so the belt and the skirt plates
  // are scaled onto its own ring — left unscaled they hang in the air beside it.
  const hip = pelvis_frame(f.cls || {});
  put(S.hips, p.hips.x, p.hips.y + 0.02, 0);
  if (S.hips) S.hips.scale.set(hip.w, 1, hip.d);
  put(S.pack, p.chest.x, p.chest.y + 0.02, 0);

  for (let i = 0; i < 2; i++) {
    const side = i === 0 ? -1 : 1;
    const z = i === 0 ? -DEPTH : DEPTH;
    const arm = p.arms[i], leg = p.legs[i];
    const J = arm_joints(p.chest, arm, side);

    put(S.shoulder[i], J.sh.x + side * 0.02, J.sh.y + 0.015, z + 0.02);
    S.shoulder[i].scale.set(side, 1, 1);
    S.shoulder[i].rotation.set(0, 0, side * 0.2);

    // bicep: shoulder → elbow, exactly the segment the chassis would draw
    seg(S.upperarm[i], J.sh, J.elbow, UPPER, side, z, rx);
    // forearm: elbow → wrist, and the fist on its own far end
    seg(S.forearm[i], J.elbow, J.wrist, 0.30, side, z, rx);
    const fist = J.hand || J.wrist;
    put(S.hand[i], fist.x, fist.y, z);

    // the thigh socket rides on the hip bone, so its offset is the hip's own width
    seg(S.thigh[i], { x: p.hips.x + side * 0.11 * hip.w, y: p.hips.y }, leg.knee, 0.36, side, z, rx);
    seg(S.shin[i], leg.knee, leg.foot, 0.32, side, z, rx);
    put(S.foot[i], leg.foot.x + f.facing * 0.03, leg.foot.y + 0.02, z);
  }
}
