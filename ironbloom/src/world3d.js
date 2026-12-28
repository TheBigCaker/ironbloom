// The 3D view. The simulation stays planar (x, height); the chassis are real 3D
// geometry driven from the same joints the physics computed.
//
// Each mech is built in its OWN root space: the group sits at the mech's x and is
// yawed 3/4 toward the camera, while the parts are positioned relative to that
// root. That is what turns a side-on silhouette into a mech you read as a mech.

import * as THREE from '../vendor/three.module.js';
import { WEAPONS, UNARMED } from './config.js';
import { load_kit, mount, pose_kit, arm_joints, weapon_solve, HEAD_LIFT } from './armor.js';
import { wing_pose, wing_chain, wing_dir } from './wings.js';
import { build_skeleton } from './skeleton.js';
import { build_muscle_layer, pose_muscle_layer, muscle_census, muscle_table } from './muscle.js';
import { build_organ_layer, pose_organ_layer, build_vein_layer, pose_vein_layer, build_endocrine_layer, pose_endocrine_layer, build_nerve_layer, pose_nerve_layer, build_shared_layer, pose_shared_layer } from './viscera.js';
import { organ_report } from './organs.js';

const VIS = 2.35;          // body units → metres of chassis
const DEPTH = 0.28;        // near/far limb separation
const Z_ENV = 0.35;        // widest drawn depth offset (wing plane + plate), the roll lift envelope
const YAW = 0.42;          // radians of 3/4 turn toward the camera

function norm2(x, y, fallback = 1) {
  const l = Math.hypot(x, y);
  if (l < 1e-4) return { x: fallback, y: 0 };
  return { x: x / l, y: y / l };
}

// Where the steel rests when the hand is idle: the same guard the simulation's
// tip_now() holds, measured with the weapon actually in that hand rather than a
// stale `h.weapon` left over from the last cut.
function rest_tip(f, h, w) {
  const chest = f.chest;
  const sh = { x: chest.x + f.facing * 0.12, y: chest.y - 0.05 };
  const guard = norm2(f.facing * 0.7, 0.34);
  const reach = (w.reach ?? 0.55) * 1.05 * (h.reach_scale ?? 1);
  const r = Math.min(reach * 0.46, 0.62);
  return { x: sh.x + guard.x * r, y: sh.y + guard.y * r };
}

// A box with chamfered corners: a 4-sided frustum, squared up to the same
// footprint as a unit box. Cheaper than a rounded-box and it reads as armour.
function bevelled(taper = 0.85) {
  const g = new THREE.CylinderGeometry(1, taper, 1, 4, 1);
  g.rotateY(Math.PI / 4);
  g.scale(0.5 * Math.SQRT2, 1, 0.5 * Math.SQRT2);
  return g;
}

const box = () => new THREE.BoxGeometry(1, 1, 1);

// One 32x16 equirect: sky, horizon band, warm key blob, dark ground. Enough for
// metal to have a gradient to reflect; far cheaper than a real environment.
let ENV_TEX = null;
function env_texture() {
  if (ENV_TEX) return ENV_TEX;
  const W = 32, H = 16;
  const data = new Uint8Array(W * H * 4);
  for (let y = 0; y < H; y++) {
    const v = y / (H - 1);
    for (let x = 0; x < W; x++) {
      const horizon = Math.exp(-Math.pow((v - 0.55) * 7, 2));
      const key = Math.exp(-Math.pow((x / W - 0.72) * 9, 2)) * Math.exp(-Math.pow((v - 0.28) * 6, 2));
      const i = (y * W + x) * 4;
      data[i] = Math.min(255, 24 + 110 * horizon + 190 * key);
      data[i + 1] = Math.min(255, 36 + 145 * horizon + 180 * key);
      data[i + 2] = Math.min(255, 54 + 165 * horizon + 140 * key);
      data[i + 3] = 255;
    }
  }
  const tex = new THREE.DataTexture(data, W, H, THREE.RGBAFormat);
  tex.mapping = THREE.EquirectangularReflectionMapping;
  tex.colorSpace = THREE.SRGBColorSpace;
  tex.magFilter = THREE.LinearFilter;
  tex.minFilter = THREE.LinearFilter;
  tex.needsUpdate = true;
  ENV_TEX = tex;
  return tex;
}

// Soft radial falloff, so a lift pool is light on the floor and not a hard disc.
let GLOW_TEX = null;
function glow_texture() {
  if (GLOW_TEX) return GLOW_TEX;
  const c = document.createElement('canvas');
  c.width = c.height = 64;
  const g = c.getContext('2d');
  const rad = g.createRadialGradient(32, 32, 0, 32, 32, 32);
  rad.addColorStop(0, 'rgba(255,255,255,1)');
  rad.addColorStop(0.35, 'rgba(255,255,255,0.5)');
  rad.addColorStop(1, 'rgba(255,255,255,0)');
  g.fillStyle = rad;
  g.fillRect(0, 0, 64, 64);
  GLOW_TEX = new THREE.CanvasTexture(c);
  GLOW_TEX.colorSpace = THREE.SRGBColorSpace;
  return GLOW_TEX;
}
const cyl = () => new THREE.CylinderGeometry(1, 1, 1, 8);
const sphere = () => new THREE.SphereGeometry(1, 10, 8);

function up_quat(dir) {
  const q = new THREE.Quaternion();
  q.setFromUnitVectors(new THREE.Vector3(0, 1, 0), dir.normalize());
  return q;
}

export class World3D {
  constructor(canvas) {
    this.renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: false });
    this.renderer.setPixelRatio(Math.min(devicePixelRatio || 1, 2));
    this.renderer.shadowMap.enabled = true;
    this.renderer.shadowMap.type = THREE.PCFSoftShadowMap;
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.renderer.toneMappingExposure = 1.15;

    this.scene = new THREE.Scene();
    this.scene.fog = new THREE.Fog(0x05070a, 16, 40);
    // A cheap equirect environment. Metal with nothing to reflect is the main
    // reason the forged kit read as flat paint, so give it a horizon.
    this.scene.environment = env_texture();
    this.scene.environmentIntensity = 0.55;

    this.camera = new THREE.PerspectiveCamera(36, 16 / 9, 0.1, 140);
    this.camera.position.set(0, 2.75, 11.7);
    this.camera.lookAt(0, 2.55, 0);

    this.hemi = new THREE.HemisphereLight(0xa8c2dc, 0x1b222a, 1.25);
    this.scene.add(this.hemi);

    this.key = new THREE.DirectionalLight(0xfff2df, 2.4);
    this.key.position.set(-5, 9, 7);
    this.key.castShadow = true;
    this.key.shadow.mapSize.set(1024, 1024);
    // thin armour plates acne badly across an 18-unit frustum: tighten it and
    // push the sample off the surface
    this.key.shadow.bias = -0.0004;
    this.key.shadow.normalBias = 0.035;
    const sc = this.key.shadow.camera;
    sc.left = -6.5; sc.right = 6.5; sc.top = 6.5; sc.bottom = -6.5; sc.near = 1; sc.far = 30;
    this.scene.add(this.key);

    this.rim = new THREE.DirectionalLight(0x6fd8ff, 1.5);
    this.rim.position.set(6, 5, -5);
    this.scene.add(this.rim);

    this.fill = new THREE.DirectionalLight(0xbfd4ea, 0.7);
    this.fill.position.set(0, 3, 11);
    this.scene.add(this.fill);

    this.floor_mat = new THREE.MeshStandardMaterial({ color: 0x0b0f14, roughness: 0.92, metalness: 0.08 });
    this.floor = new THREE.Mesh(new THREE.PlaneGeometry(90, 60), this.floor_mat);
    this.floor.rotation.x = -Math.PI / 2;
    this.floor.receiveShadow = true;
    this.scene.add(this.floor);

    this.grid = new THREE.GridHelper(60, 60, 0x1b2530, 0x121a22);
    this.grid.position.y = 0.005;
    this.scene.add(this.grid);

    this.decor = new THREE.Group();
    this.scene.add(this.decor);

    this.rigs = new Map();
    this.proj = [];
    this.t = 0;
    this.root_x = 0;
    // THE FRAME IS THE WORKING VIEW. The armour mounts under it but draws over
    // nothing until it is asked back (?armor): the tissue work needs the bare
    // endoframe, and the kit is deferred until the tissue layers are done.
    this.skel_only = true;
    // which interior layer the skeleton view shows, on the tissue stack's own
    // dial: 1 bone, 2 bone + muscle, 2.5 the organs under the muscle, then
    // vessel, gland, nerve, fascia, shared (tissue.js LAYER_ORDER). A layer
    // shows at its own rung, so the next tissue drawn appears as the dial
    // climbs past it.
    this.layer = 1;
  }

  // Sample count from how big the shoulder actually is on screen. Same spectrum
  // every time: this is the LOD, not a second asset.
  pick_pauldron_lod() {
    for (const [, r] of this.rigs || []) {
      const sp = r.spectral_pauldron;
      if (!sp || sp.mode !== 'spectral') continue;
      const o = r.pieces && r.pieces.shoulder && r.pieces.shoulder[0];
      if (!o) continue;
      const p = o.position.clone();
      o.getWorldPosition(p);
      const d = Math.max(0.01, this.camera.position.distanceTo(p));
      // LOD from how many pixels the pauldron actually covers, not from raw
      // distance: the fight camera sits at ~11.7 m and still wants the fine
      // build, which a fixed metre threshold got wrong.
      const vh = this.renderer.domElement.clientHeight || 720;
      const half = d * Math.tan((this.camera.fov * Math.PI) / 360);
      const px = ((sp.radius || 0.5) / half) * vh;   // half-height in pixels
      const lod = px > 38 ? 0 : px > 16 ? 1 : 2;
      for (let i = 0; i < sp.lods.length; i++) {
        for (const g of sp.lods[i]) g.visible = i === lod;
      }
      sp.active = lod;
    }
  }

  resize(w, h) {
    this.renderer.setSize(w, h, false);
    this.camera.aspect = w / Math.max(1, h);
    this.camera.updateProjectionMatrix();
  }

  set_stage(stage) {
    if (!stage) return;
    this.scene.fog.color.set(stage.sky[1]);
    this.renderer.setClearColor(stage.sky[1]);
    this.floor_mat.color.set(stage.floor);
    this.grid.material.color = new THREE.Color(stage.line);
    this.build_decor(stage);
  }

  build_decor(stage) {
    while (this.decor.children.length) {
      const c = this.decor.children.pop();
      c.geometry?.dispose?.();
      c.material?.dispose?.();
      this.decor.remove(c);
    }
    const accent = new THREE.Color(stage.accent);
    const mat = new THREE.MeshStandardMaterial({
      color: 0x111820, emissive: accent, emissiveIntensity: 0.25, roughness: 0.8, metalness: 0.3,
    });
    const add = (w, h, d, x, y, z) => {
      const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), mat);
      m.position.set(x, y, z);
      this.decor.add(m);
      return m;
    };

    if (stage.decor === 'torii') {
      for (const x of [-6.4, 6.4]) {
        add(0.5, 6.2, 0.5, x, 3.1, -7.5);
        add(7.4, 0.34, 0.5, x * 0.86, 6.0, -7.5);
        add(5.2, 0.22, 0.5, x * 0.9, 5.2, -7.5);
      }
    } else if (stage.decor === 'arches') {
      for (let i = -1; i <= 1; i++) {
        add(0.6, 4.6, 0.6, i * 5.2 - 1.6, 2.3, -8);
        add(0.6, 4.6, 0.6, i * 5.2 + 1.6, 2.3, -8);
        add(4.0, 0.6, 0.6, i * 5.2, 4.5, -8);
      }
    } else {
      for (const x of [-7, 7]) {
        const mast = new THREE.Mesh(new THREE.CylinderGeometry(0.16, 0.2, 8, 8), mat);
        mast.position.set(x, 4, -8);
        this.decor.add(mast);
        add(6.4, 0.12, 0.12, x * 0.6, 6.2, -8).rotation.z = x > 0 ? -0.35 : 0.35;
      }
    }
  }

  // ---- the chassis --------------------------------------------------------
  build_mech(cls, tissue = null) {
    const accent = new THREE.Color(cls.accent);
    const hull = new THREE.MeshStandardMaterial({ color: new THREE.Color(cls.hull), metalness: 0.34, roughness: 0.42 });
    const panel = new THREE.MeshStandardMaterial({ color: new THREE.Color(cls.panel), metalness: 0.45, roughness: 0.44 });
    const frame = new THREE.MeshStandardMaterial({ color: 0x252c35, metalness: 0.78, roughness: 0.4 });
    const line = new THREE.MeshStandardMaterial({ color: 0x0e1319, metalness: 0.5, roughness: 0.6 });
    const trim = new THREE.MeshStandardMaterial({
      color: accent, emissive: accent, emissiveIntensity: 1.15, metalness: 0.5, roughness: 0.3,
    });
    const glow = new THREE.MeshStandardMaterial({
      color: 0xffffff, emissive: accent, emissiveIntensity: 3.4, toneMapped: false,
    });
    // The chassis is structure, not surface: once the kit is on it draws as an
    // additive wireframe, so the plates read as objects on a lit skeleton.
    const wire = new THREE.MeshBasicMaterial({
      color: accent, wireframe: true, transparent: true, opacity: 0.16,
      blending: THREE.AdditiveBlending, depthWrite: false, toneMapped: false,
    });

    const group = new THREE.Group();
    this.scene.add(group);
    const body = [];

    const mesh = (geo, mat, shadow = false) => {
      const m = new THREE.Mesh(geo, mat);
      m.castShadow = shadow;
      group.add(m);
      body.push(m);
      return m;
    };
    // A mesh that is NOT chassis. Everything in `body` is repainted as the
    // additive wireframe when the kit mounts (armor.js), which is right for the
    // frame under the plates and wrong for feathers: a wing drawn as wire is not
    // a wing, it is a diagram of one.
    const plain = (geo, mat, shadow = false) => {
      const m = new THREE.Mesh(geo, mat);
      m.castShadow = shadow;
      group.add(m);
      return m;
    };

    const rig = {
      group, cls, wire, body,
      head: mesh(bevelled(0.86), hull, true),
      face: mesh(box(), frame),
      eyes: [mesh(box(), glow), mesh(box(), glow)],
      fin: [mesh(box(), trim), mesh(box(), trim)],
      antenna: mesh(box(), trim),
      chest: mesh(bevelled(0.82), hull, true),
      chest_side: [mesh(box(), panel), mesh(box(), panel)],
      chest_v: [mesh(box(), trim), mesh(box(), trim)],
      collar: mesh(bevelled(0.9), panel),
      hatch: mesh(box(), trim),
      abdomen: mesh(bevelled(0.9), frame),
      pelvis: mesh(bevelled(0.88), hull, true),
      skirts: [mesh(box(), panel), mesh(box(), panel), mesh(box(), panel)],
      backpack: mesh(box(), frame),
      thrusters: [mesh(cyl(), frame), mesh(cyl(), frame)],
      exhaust: [mesh(cyl(), glow), mesh(cyl(), glow)],
      neck: mesh(cyl(), frame),
      pauldron: [mesh(bevelled(1.12), hull, true), mesh(bevelled(1.12), hull, true)],
      pauldron_trim: [mesh(box(), trim), mesh(box(), trim)],
      pauldron_lip: [mesh(box(), panel), mesh(box(), panel)],
      arms: [0, 1].map(() => ({
        upper: mesh(cyl(), frame), fore: mesh(bevelled(0.9), hull, true),
        hand: mesh(box(), frame), elbow: mesh(sphere(), frame),
      })),
      legs: [0, 1].map(() => ({
        thigh: mesh(cyl(), frame), thigh_armor: mesh(bevelled(0.92), hull, true),
        knee: mesh(sphere(), frame), knee_guard: mesh(bevelled(0.9), panel),
        shin: mesh(cyl(), frame), shin_armor: mesh(bevelled(1.08), hull, true),
        foot: mesh(bevelled(0.94), hull, true), toe: mesh(box(), panel), ankle: mesh(box(), frame),
      })),
      // panel lines: thin dark strips laid on the armour faces
      lines: Array.from({ length: 8 }, () => mesh(box(), line)),
      // every weapon the chassis owns rides on it, not in a pocket dimension
      sheaths: Array.from({ length: 6 }, () => mesh(box(), panel)),
      // one weapon per hand: the steel that binds has to be the steel on screen
      blade: [0, 1].map(() => mesh(box(), new THREE.MeshStandardMaterial({
        color: 0xf4f9ff, emissive: accent, emissiveIntensity: 1.5, metalness: 0.85, roughness: 0.18,
      }))),
      shaft: [0, 1].map(() => mesh(cyl(), frame)),
      bow: [0, 1].map(() => mesh(new THREE.TorusGeometry(1, 0.07, 8, 22, Math.PI), trim)),
      // The Bloom: one mesh per rib, so the fan opens as a fan and not a paddle
      fan_ribs: [0, 1].map(() => Array.from({ length: 5 }, () => mesh(box(), trim))),
      // THE WINGS. Not a jet and not a lift effect: two limbs worn on the back,
      // with a two-bone arm and a fan of feathers on each. They are built for the
      // one chassis that has them and drawn from the wing the rules fly on.
      wings: cls.wings ? [0, 1].map(() => ({
        arm: [plain(cyl(), trim), plain(cyl(), trim)],
        membrane: plain(box(), hull),
        prim: Array.from({ length: 6 }, () => plain(box(), hull, true)),
        sec: Array.from({ length: 3 }, () => plain(box(), panel, true)),
      })) : null,
    };
    // the endoframe: the thing the armour is bolted to, not an effect. Every bone
    // it draws is bound into the fighter's bone tissue class as it is built.
    rig.skel = build_skeleton(cls, this.renderer, tissue && tissue.classes);
    rig.group.add(rig.skel.group);
    // layer two: muscle over bone, built from the library the contractile model
    // reads — the belly on screen and the tissue pulling the joint share one id.
    rig.muscles = build_muscle_layer(cls);
    if (tissue && tissue.classes) {
      for (const p of rig.muscles.parts) tissue.classes.muscle.bind(p.mesh);
      for (const s of rig.muscles.sheaths.parts) tissue.classes.fascia.bind(s.mesh);
    }
    rig.skel.group.add(rig.muscles.group);
    // layer 2.5: the viscera the manifesto's audit names, drawn from the same
    // specs the tissue list adopts; layer 3: the venous tree, one tube per bed
    rig.organs = build_organ_layer(cls);
    rig.veins = build_vein_layer({ VIS });
    rig.endocrine = build_endocrine_layer();
    rig.nerves = build_nerve_layer({ VIS });
    rig.shared = build_shared_layer(cls, { VIS });
    if (tissue && tissue.classes) {
      for (const p of rig.organs.parts) tissue.classes.organ.bind(p.mesh);
      for (const v of rig.veins.parts) tissue.classes.vein.bind(v.mesh);
      for (const p of rig.endocrine.parts) tissue.classes.endocrine.bind(p.mesh);
      for (const n of rig.nerves.parts) tissue.classes.nerve.bind(n.mesh);
      for (const s of rig.shared.parts) tissue.classes.shared.bind(s.mesh);
    }
    rig.skel.group.add(rig.organs.group);
    rig.skel.group.add(rig.veins.group);
    rig.skel.group.add(rig.endocrine.group);
    rig.skel.group.add(rig.nerves.group);
    rig.skel.group.add(rig.shared.group);
    // steel stays solid: a holographic sword would be a lie about where the edge is
    for (const m of [...rig.blade, ...rig.shaft, ...rig.bow, ...rig.fan_ribs.flat()]) {
      const i = body.indexOf(m);
      if (i >= 0) body.splice(i, 1);
    }
    return rig;
  }

  sync(match) {
    match.fighters.forEach((f, idx) => {
      if (!this.rigs.has(f)) {
        const rig = this.build_mech(f.cls, f.tissue);
        rig.group.position.z = idx === 0 ? -0.55 : 0.55;
        // turn the chassis 3/4 toward the camera: the fighters still face each
        // other in the simulation, but we read their fronts
        rig.group.rotation.y = -f.facing * YAW;
        this.rigs.set(f, rig);
        // forge-load this titan's armour and swap it onto the chassis
        load_kit(f.cls.id)
          .then((kit) => { if (this.rigs.get(f) === rig) mount(rig, kit); })
          .catch((e) => console.warn('armour', f.cls.id, e.message));
      }
      const rig = this.rigs.get(f);
      rig.group.position.x = f.x * VIS;
      // the lane is the third axis: a sidestep moves the chassis across the ring
      rig.group.position.z = (idx === 0 ? -0.55 : 0.55) + (f.lane || 0) * 1.05;
    });
    for (const [f, rig] of this.rigs) {
      if (!match.fighters.includes(f)) {
        rig.group.traverse((o) => { if (o.isMesh) o.geometry?.dispose?.(); });
        this.scene.remove(rig.group);
        this.rigs.delete(f);
      }
    }
  }

  // positions are body units relative to the mech's own root
  seg(mesh, a, b, radius, z = 0) {
    const A = new THREE.Vector3((a.x - this.root_x) * VIS, a.y * VIS, z);
    const B = new THREE.Vector3((b.x - this.root_x) * VIS, b.y * VIS, z);
    const len = A.distanceTo(B) || 0.001;
    mesh.position.copy(A).add(B).multiplyScalar(0.5);
    mesh.quaternion.copy(up_quat(new THREE.Vector3().subVectors(B, A)));
    mesh.scale.set(radius, len, radius);
    mesh.visible = true;
  }

  plate(mesh, a, b, w, d, z = 0, frac = 0.86) {
    const A = new THREE.Vector3((a.x - this.root_x) * VIS, a.y * VIS, z);
    const B = new THREE.Vector3((b.x - this.root_x) * VIS, b.y * VIS, z);
    const len = A.distanceTo(B) || 0.001;
    mesh.position.copy(A).add(B).multiplyScalar(0.5);
    mesh.quaternion.copy(up_quat(new THREE.Vector3().subVectors(B, A)));
    mesh.scale.set(w, len * frac, d);
    mesh.visible = true;
  }

  // a unit bone group authored 0..1 along +Y, stretched to the joint distance:
  // that is what lets its rams slide instead of the whole limb being redrawn
  // the frame's bounds in world space, for framing a shot on it
  skel_bounds(id) {
    for (const [f, r] of this.rigs) {
      if (id && f.cls.id !== id) continue;
      if (!r.skel) continue;
      const b = new THREE.Box3().setFromObject(r.skel.group);
      const c = b.getCenter(new THREE.Vector3());
      const s = b.getSize(new THREE.Vector3());
      return {
        id: f.cls.id, c: [c.x, c.y, c.z], size: [s.x, s.y, s.z],
        min: [b.min.x, b.min.y, b.min.z], max: [b.max.x, b.max.y, b.max.z],
        r: Math.max(s.x, s.y, s.z) * 0.5,
      };
    }
    return null;
  }

  // every mesh in the frame, longest first: where a bone went wrong shows up here
  skel_dump(id) {
    const out = [];
    for (const [f, r] of this.rigs) {
      if (id && f.cls.id !== id) continue;
      if (!r.skel) continue;
      r.skel.group.updateWorldMatrix(true, true);
      r.skel.group.traverse((o) => {
        if (!o.geometry) return;
        const b = new THREE.Box3().setFromObject(o);
        const s = b.getSize(new THREE.Vector3());
        const c = b.getCenter(new THREE.Vector3());
        out.push({ fighter: f.cls.id, type: o.type, len: +Math.max(s.x, s.y, s.z).toFixed(2), x: +c.x.toFixed(2), y: +c.y.toFixed(2) });
      });
    }
    return out.sort((a, b) => b.len - a.len).slice(0, 10);
  }

  // every named bone: where it is and how far it was stretched
  rig_dump(id) {
    const out = [];
    for (const [f, r] of this.rigs) {
      if (id && f.cls.id !== id) continue;
      if (!r.skel) continue;
      r.skel.group.updateWorldMatrix(true, true);
      r.skel.group.traverse((o) => {
        if (!o.name) return;
        const p = new THREE.Vector3();
        o.getWorldPosition(p);
        out.push({
          f: f.cls.id, n: o.name, x: +p.x.toFixed(2), y: +p.y.toFixed(2), z: +p.z.toFixed(2),
          lz: +o.position.z.toFixed(2), sy: +o.scale.y.toFixed(2), vis: o.visible,
        });
      });
    }
    return out;
  }

  // Where every forged piece sits against the joint it hangs from, in the same
  // units pose_kit places them with: body units from the mech's own root (z is
  // in metres, as the kit's depth offsets are). Numbers, not eyeballing.
  kit_fit(id) {
    for (const [f, r] of this.rigs) {
      if (id && f.cls.id !== id) continue;
      if (!r.kit || !r.pieces) continue;
      r.group.updateWorldMatrix(true, true);
      const gp = r.group.position;
      const toRoot = (v) => [+((v.x - gp.x) / VIS).toFixed(3), +((v.y - gp.y) / VIS).toFixed(3), +((v.z - gp.z) / VIS).toFixed(3)];
      const P = f.parts;
      const pieces = [];
      // Measured in the RIG'S OWN space, not world: the group is yawed 3/4 toward
      // the camera, and a world-space box would report cos·width + sin·depth and
      // call it "width". Vertex positions are the only honest answer here.
      const inv = new THREE.Matrix4().copy(r.group.matrixWorld).invert();
      const v = new THREE.Vector3();
      const extent = (o) => {
        const min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
        o.updateWorldMatrix(true, true);
        o.traverse((c) => {
          const g = c.geometry;
          if (!g || !g.attributes.position) return;
          const a = g.attributes.position;
          for (let i = 0; i < a.count; i++) {
            v.fromBufferAttribute(a, i).applyMatrix4(c.matrixWorld).applyMatrix4(inv);
            if (v.x < min[0]) min[0] = v.x;
            if (v.y < min[1]) min[1] = v.y;
            if (v.z < min[2]) min[2] = v.z;
            if (v.x > max[0]) max[0] = v.x;
            if (v.y > max[1]) max[1] = v.y;
            if (v.z > max[2]) max[2] = v.z;
          }
        });
        if (!isFinite(min[0])) return null;
        return { c: min.map((m, k) => (m + max[k]) / 2), size: max.map((m, k) => m - min[k]) };
      };
      for (const [name, obj] of Object.entries(r.pieces)) {
        const list = Array.isArray(obj) ? obj : [obj];
        list.forEach((o, i) => {
          const e = extent(o);
          if (!e) return;
          pieces.push({
            n: name, i, vis: o.visible, c: e.c.map((n) => +(n / VIS).toFixed(3)),
            h: +(e.size[1] / VIS).toFixed(3), w: +(e.size[0] / VIS).toFixed(3), d: +(e.size[2] / VIS).toFixed(3),
          });
        });
      }
      const j = (v) => [+(v.x - this.root_x).toFixed(3), +v.y.toFixed(3)];
      return {
        id: f.cls.id,
        body: { torso: f.body.torso, neck: f.body.neck, head_r: f.body.head_r },
        frame: r.skel?.frame,
        hip: r.skel?.hip,
        joints: { chest: j(P.chest), hips: j(P.hips), head: j(P.head) },
        pieces,
      };
    }
    return null;
  }

  // what is actually under a pixel, with the chain it hangs from
  pick_at(nx, ny) {
    const ray = new THREE.Raycaster();
    ray.setFromCamera(new THREE.Vector2(nx, ny), this.camera);
    const hits = ray.intersectObjects(this.scene.children, true);
    const h = hits[0];
    if (!h) return null;
    const chain = [];
    for (let p = h.object; p; p = p.parent) chain.push(p.name || p.type);
    return {
      chain: chain.slice(0, 6).join('<'),
      dist: +h.distance.toFixed(2),
      mat: h.object.material?.color?.getHexString?.(),
      scale: h.object.getWorldScale(new THREE.Vector3()).toArray().map((v) => +v.toFixed(2)),
    };
  }

  // anything in the scene that is implausibly big, with where it came from
  scene_dump() {
    const out = [];
    this.scene.updateWorldMatrix(true, true);
    this.scene.traverse((o) => {
      if (!o.geometry || !o.visible) return;
      const b = new THREE.Box3().setFromObject(o);
      const s = b.getSize(new THREE.Vector3());
      const len = Math.max(s.x, s.y, s.z);
      if (len < 2.5) return;
      const chain = [];
      for (let p = o; p; p = p.parent) chain.push(p.name || p.type);
      out.push({ len: +len.toFixed(2), chain: chain.slice(0, 4).join('<'), mat: o.material?.color?.getHexString?.() });
    });
    return out.sort((a, b) => b.len - a.len).slice(0, 8);
  }

  bone_to(g, a, b, z = 0) {
    const A = new THREE.Vector3((a.x - this.root_x) * VIS, a.y * VIS, z);
    const B = new THREE.Vector3((b.x - this.root_x) * VIS, b.y * VIS, z);
    const len = A.distanceTo(B) || 1e-3;
    g.position.copy(A);
    g.quaternion.copy(up_quat(new THREE.Vector3().subVectors(B, A)));
    g.scale.set(1, len, 1);
    g.visible = true;
  }

  box(mesh, c, size, z = 0, z_world = false) {
    mesh.position.set((c.x - this.root_x) * VIS, c.y * VIS, z_world ? z : z * VIS);
    mesh.scale.set(size.x * VIS, size.y * VIS, size.z * VIS);
    mesh.visible = true;
  }

  pose_endoframe(f, rig) {
    const p = f.parts;
    if (!p || !rig.skel) return;
    const S = rig.skel.parts;
    const near = DEPTH;
    const far = -DEPTH;
    const W = (c, z) => new THREE.Vector3((c.x - this.root_x) * VIS, c.y * VIS, z);
    const lean = (a, b) => -Math.atan2(a.x - b.x, a.y - b.y);

    const armJ = [], legJ = [];

    S.torso.position.copy(W(p.chest, 0));
    S.torso.rotation.z = lean(p.chest, p.hips);
    // The column is authored 0.755 long inside a 1.5-scaled torso, pivoting at C1
    // (local 0.335). Stretch it so the lumbar reaches the pelvis of this chassis:
    // chest-to-hips is the class's own torso, in sim units.
    const K = (0.335 + (f.body.torso * VIS) / 1.5) / 0.755;
    S.trunk.scale.y = K;
    S.trunk.position.y = (1 - K) * 0.335;
    // THE COLUMN CURLS SEGMENT BY SEGMENT. Three pivoted regions — lumbar,
    // thoracic, cervical — each flexed inside its own limit by the pose's
    // spine state: the roll tucks and unrolls it, the slam arc carries it,
    // the sprawl folds it. The ribcage rides the thoracic pivot, the neck's
    // vertebrae the cervical one, and the head rides the pose's own curl.
    const sp = p.curl || f.spine || { c: 0, t: 0, l: 0 };
    S.spine_l.rotation.x = sp.l;
    S.spine_t.rotation.x = sp.t;
    S.spine_c.rotation.x = sp.c;
    S.pelvis.position.copy(W(p.hips, 0));
    S.pelvis.rotation.z = lean(p.hips, p.chest) * 0.5;
    S.head.position.copy(W({ x: p.head.x, y: p.head.y + HEAD_LIFT }, 0));
    S.head.rotation.z = lean(p.head, p.chest) * 0.85;
    this.bone_to(S.neck, { x: p.chest.x, y: p.chest.y + 0.21 }, { x: p.head.x, y: p.head.y + 0.01 }, 0);

    for (let i = 0; i < 2; i++) {
      const z = i === 0 ? far : near;
      const leg = p.legs[i];
      const L = S.legs[i];
      // the femur hangs from the acetabulum: a wider female pelvis puts the hip
      // joints further apart, which is what gives her the Q-angle instead of a
      // male stance with different armour on it
      const hipw = (rig.skel.hip && rig.skel.hip.w) || 1;
      const hip = { x: p.hips.x + (i === 0 ? -1 : 1) * 0.11 * hipw, y: p.hips.y };
      const ankle = { x: leg.foot.x, y: leg.foot.y + 0.055 };
      legJ.push({ hip, knee: leg.knee, ankle, foot: leg.foot });
      this.bone_to(L.thigh, hip, leg.knee, z);
      this.bone_to(L.shin, leg.knee, ankle, z);
      L.knee.position.copy(W(leg.knee, z));
      L.ankle.position.copy(W(ankle, z));
      // THE FOOT IS BONES, NOT A PAD. It hangs from the ankle ball — the ankle
      // is where its own geometry puts it, sole down on the ground — and the
      // toes point where the body faces. Left unposed, the group sat at ground
      // level with every bone under the floor and its long axis down the
      // camera's depth: a flat pad where seven tarsals, five metatarsals and
      // fourteen phalanges were drawn all along.
      L.foot.position.copy(L.ankle.position);
      L.foot.rotation.y = f.facing * Math.PI / 2;

      // The chassis arm reaches along the weapon tip; a skeleton cannot, because a
      // femur-length forearm is not an arm. The frame keeps human proportions and
      // only uses the tip for direction — and the ELBOW is the body's own hinge
      // now: measure() decomposes the tissue chain's pendulum elbow along/perp of
      // the shoulder->tip line, and the skeleton hangs its forearm on the same
      // fold the rig and the armour do, instead of a 0.035 decal on a straight rod.
      const arm = p.arms[i];
      const A = S.arms[i];
      const side = i === 0 ? -1 : 1;
      const sh = { x: p.chest.x + side * 0.335, y: p.chest.y + 0.26 };
      let dx = arm.tip.x - sh.x, dy = arm.tip.y - sh.y;
      const L2 = Math.hypot(dx, dy) || 1;
      dx /= L2;
      dy /= L2;
      const along = arm.fold ? arm.fold.along : 0.5 * Math.min(L2, 0.62);
      const perp = arm.fold ? arm.fold.perp : 0.035 * side;
      const elbow = { x: sh.x + dx * along - dy * perp, y: sh.y + dy * along + dx * perp };
      const wrist = { x: elbow.x + (arm.tip.x - elbow.x) * 0.72, y: elbow.y + (arm.tip.y - elbow.y) * 0.72 };
      this.bone_to(A.upper, sh, elbow, z);
      this.bone_to(A.fore, elbow, wrist, z);
      // the hand is a bone like the rest: 0..1 with fingertips past the end
      this.bone_to(A.hand, wrist, { x: wrist.x + dx * 0.21, y: wrist.y + dy * 0.21 }, z);
      A.shoulder.position.copy(W(sh, z));
      A.elbow.position.copy(W(elbow, z));
      A.wrist.position.copy(W(wrist, z));
      armJ.push({ sh, elbow, wrist });
    }

    // THE WINGS POSE LIKE EVERY OTHER LIMB. The same chain the plain feathers
    // read drives the wing's own bones: two bones and a manus, the quills
    // fanning off the hand and the elbow — the frame the feathers hang on,
    // drawn just behind the vane, and alone on the bare working frame.
    if (S.wings) {
      for (let i = 0; i < 2; i++) {
        const pose = wing_pose(f, i === 0 ? -0.035 : 0);
        const chain = wing_chain(f, pose, i === 0 ? -1 : 1);
        const Wg = S.wings[i];
        const z = (i === 0 ? far : near) - 0.075;
        this.bone_to(Wg.upper, chain.shoulder, chain.elbow, z);
        this.bone_to(Wg.fore, chain.elbow, chain.wrist, z);
        const md = wing_dir(f.facing, chain.angle + 0.14);
        this.bone_to(Wg.hand, chain.wrist, {
          x: chain.wrist.x + md.x * chain.span * 0.16,
          y: chain.wrist.y + md.y * chain.span * 0.16,
        }, z);
        Wg.shoulder.position.copy(W(chain.shoulder, z));
        Wg.elbow.position.copy(W(chain.elbow, z));
        Wg.wrist.position.copy(W(chain.wrist, z));
        chain.prim.forEach((q, k) => this.bone_to(Wg.quills[k], q.a, q.b, z));
        chain.sec.forEach((q, k) => this.bone_to(Wg.sec[k], q.a, q.b, z));
      }
    }

    // The muscle layer asks for joints, so hand it the same solve the bones just
    // used. No muscle can end on a bone that is not where the body thinks it is.
    const torso_run = f.body.torso || 0.50;
    const avg = (a, b) => ({ x: (a.x + b.x) / 2, y: (a.y + b.y) / 2 });
    const off = (a, dx, dy) => ({ x: a.x + dx, y: a.y + dy });
    const J = {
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
      fingers: armJ.map((A) => ({ x: A.wrist.x + (A.wrist.x - A.elbow.x) * 0.42, y: A.wrist.y + (A.wrist.y - A.elbow.y) * 0.42 })),
      hand: armJ.map((A) => ({ x: A.wrist.x + (A.wrist.x - A.elbow.x) * 0.35, y: A.wrist.y + (A.wrist.y - A.elbow.y) * 0.35 })),
      hip: legJ.map((L) => L.hip),
      hip_back: legJ.map((L) => off(L.hip, -f.facing * 0.05, -0.01)),
      gt: legJ.map((L) => off(L.hip, f.facing * 0.045, -0.025)),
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
    };
    pose_muscle_layer(rig.muscles, J, { root_x: this.root_x, VIS, depth: DEPTH });
    // the viscera and the vessels hang off the same solve: an organ cannot sit
    // where the body is not
    pose_organ_layer(rig.organs, J, { root_x: this.root_x, VIS, facing: f.facing });
    pose_vein_layer(rig.veins, J, { root_x: this.root_x, VIS, depth: DEPTH });
    pose_endocrine_layer(rig.endocrine, J, { root_x: this.root_x, VIS, facing: f.facing });
    pose_nerve_layer(rig.nerves, J, { root_x: this.root_x, VIS, depth: DEPTH });
    pose_shared_layer(rig.shared, J, { root_x: this.root_x, VIS, depth: DEPTH });
  }

  pose_mech(f, rig) {
    const p = f.parts;
    if (!p) return;
    this.root_x = f.x;
    // a roll is a tumble over the feet, not a slide: the chassis turns end over end.
    // THE PIVOT IS THE BODY'S OWN MIDDLE, NOT THE FLOOR. Spinning the group about
    // its floor-level origin (sync never raises position.y) swept the whole
    // chassis through the ring floor on the half turn — head measured 3.6–5.3
    // world units under at mid-roll. The pivot now rides the pose (mid-height
    // between hips and chest, which the roll's arc already lifts) and the
    // group's position is compensated so that pivot point stays put:
    //   pos = pivot − R·pivot  ⇒  y += pivot·(1−cosθ), z −= pivot·sinθ.
    // Z_ENV lifts the group by the drawn chassis' widest depth offset (the wing
    // plane): a limb hung at z=+0.35 couples −z·sinθ into world y the moment the
    // tumble starts, and the lift — zero at the contact moments (sinθ = 0 at the
    // take and the land), maximal at the airborne apex — holds every drawn
    // segment at or above the floor through the whole turn.
    // (Pivot: ground-level group origin → pose mid-torso with position
    // compensation + depth-envelope lift; documented old → new.)
    const spin = f.roll ? Math.min(1, f.roll.t / f.roll.total) : 0;
    const th = spin * Math.PI * 2 * ((f.roll && f.roll.dir) || 1);
    rig.group.rotation.x = th;
    if (f.roll) {
      const pivot = (p.hips.y + p.chest.y) * 0.5 * VIS;
      rig.group.position.y = pivot * (1 - Math.cos(th)) + Z_ENV * Math.abs(Math.sin(th));
      rig.group.position.z -= pivot * Math.sin(th);
    } else {
      rig.group.position.y = 0;
    }
    const facing = f.facing;
    const near = DEPTH;
    const far = -DEPTH;
    const front = 0.2;

    // ---- head -------------------------------------------------------------
    const head_y = p.head.y + HEAD_LIFT;
    this.box(rig.head, { x: p.head.x, y: head_y }, { x: 0.19, y: 0.17, z: 0.2 }, 0.05);
    this.box(rig.face, { x: p.head.x, y: head_y - 0.05 }, { x: 0.15, y: 0.08, z: 0.03 }, 0.15);
    this.box(rig.eyes[0], { x: p.head.x, y: head_y + 0.012 }, { x: 0.135, y: 0.024, z: 0.02 }, 0.155);
    this.box(rig.eyes[1], { x: p.head.x + facing * 0.1, y: head_y + 0.012 }, { x: 0.02, y: 0.026, z: 0.12 }, 0.05);
    const fin_y = head_y + 0.1;
    this.box(rig.fin[0], { x: p.head.x - 0.08, y: fin_y }, { x: 0.15, y: 0.024, z: 0.03 }, 0.1);
    this.box(rig.fin[1], { x: p.head.x + 0.08, y: fin_y }, { x: 0.15, y: 0.024, z: 0.03 }, 0.1);
    rig.fin[0].rotation.z = 0.72;
    rig.fin[1].rotation.z = -0.72;
    this.box(rig.antenna, { x: p.head.x, y: fin_y + 0.055 }, { x: 0.014, y: 0.12, z: 0.014 }, 0.07);
    this.box(rig.neck, { x: p.chest.x, y: p.chest.y + 0.3 }, { x: 0.085, y: 0.12, z: 0.085 }, 0);

    // ---- torso ------------------------------------------------------------
    this.box(rig.chest, p.chest, { x: 0.44, y: 0.42, z: 0.36 });
    this.box(rig.collar, { x: p.chest.x, y: p.chest.y + 0.22 }, { x: 0.24, y: 0.05, z: 0.22 }, 0.02);
    // colour blocking: the side panels are the titan's secondary colour
    this.box(rig.chest_side[0], { x: p.chest.x - 0.21, y: p.chest.y - 0.04 }, { x: 0.07, y: 0.3, z: 0.34 });
    this.box(rig.chest_side[1], { x: p.chest.x + 0.21, y: p.chest.y - 0.04 }, { x: 0.07, y: 0.3, z: 0.34 });
    this.box(rig.chest_v[0], { x: p.chest.x - 0.07, y: p.chest.y + 0.1 }, { x: 0.18, y: 0.04, z: 0.03 }, 0.2);
    this.box(rig.chest_v[1], { x: p.chest.x + 0.07, y: p.chest.y + 0.1 }, { x: 0.18, y: 0.04, z: 0.03 }, 0.2);
    rig.chest_v[0].rotation.z = 0.55;
    rig.chest_v[1].rotation.z = -0.55;
    this.box(rig.hatch, { x: p.chest.x, y: p.chest.y - 0.1 }, { x: 0.15, y: 0.035, z: 0.03 }, 0.205);
    this.box(rig.abdomen, { x: p.chest.x, y: p.chest.y - 0.26 }, { x: 0.2, y: 0.18, z: 0.2 });
    this.box(rig.pelvis, { x: p.hips.x, y: p.hips.y + 0.02 }, { x: 0.32, y: 0.2, z: 0.28 });

    this.box(rig.skirts[0], { x: p.hips.x, y: p.hips.y - 0.11 }, { x: 0.22, y: 0.17, z: 0.05 }, front);
    this.box(rig.skirts[1], { x: p.hips.x - 0.17, y: p.hips.y - 0.1 }, { x: 0.08, y: 0.2, z: 0.24 });
    this.box(rig.skirts[2], { x: p.hips.x + 0.17, y: p.hips.y - 0.1 }, { x: 0.08, y: 0.2, z: 0.24 });
    rig.skirts[1].rotation.z = 0.3;
    rig.skirts[2].rotation.z = -0.3;

    this.box(rig.backpack, { x: p.chest.x, y: p.chest.y + 0.02 }, { x: 0.32, y: 0.28, z: 0.16 }, -0.26);
    for (let i = 0; i < 2; i++) {
      const tx = p.chest.x + (i === 0 ? -0.1 : 0.1);
      rig.thrusters[i].position.set((tx - this.root_x) * VIS, (p.chest.y - 0.02) * VIS, -0.78);
      rig.thrusters[i].rotation.set(Math.PI / 2, 0, 0);
      rig.thrusters[i].scale.set(0.05, 0.26, 0.05);
      rig.thrusters[i].visible = true;
      rig.exhaust[i].position.set((tx - this.root_x) * VIS, (p.chest.y - 0.16) * VIS, -0.84);
      rig.exhaust[i].rotation.set(Math.PI / 2, 0, 0);
      rig.exhaust[i].scale.set(0.042, 0.02, 0.042);
      rig.exhaust[i].visible = true;
    }

    // ---- legs -------------------------------------------------------------
    for (let i = 0; i < 2; i++) {
      const leg = p.legs[i];
      const z = i === 0 ? far : near;
      const hip = { x: p.hips.x + (i === 0 ? -0.11 : 0.11), y: p.hips.y };
      const L = rig.legs[i];
      this.seg(L.thigh, hip, leg.knee, 0.07 * VIS, z);
      this.plate(L.thigh_armor, hip, leg.knee, 0.15 * VIS, 0.17 * VIS, z, 0.7);
      this.seg(L.knee, leg.knee, leg.knee, 0.078 * VIS, z);
      this.box(L.knee_guard, { x: leg.knee.x + facing * 0.015, y: leg.knee.y }, { x: 0.14, y: 0.12, z: 0.15 }, z + facing * 0.02, true);
      this.seg(L.shin, leg.knee, leg.foot, 0.055 * VIS, z);
      this.plate(L.shin_armor, leg.knee, leg.foot, 0.135 * VIS, 0.16 * VIS, z, 0.78);
      this.box(L.ankle, { x: leg.foot.x, y: leg.foot.y + 0.06 }, { x: 0.085, y: 0.07, z: 0.1 }, z, true);
      this.box(L.foot, { x: leg.foot.x + facing * 0.03, y: leg.foot.y + 0.02 }, { x: 0.27, y: 0.08, z: 0.26 }, z, true);
      this.box(L.toe, { x: leg.foot.x + facing * 0.16, y: leg.foot.y + 0.01 }, { x: 0.09, y: 0.05, z: 0.2 }, z, true);
    }

    // ---- the wings ---------------------------------------------------------
    // Feathers are on the back of the body, so both wings sit behind their own
    // arm: the near one behind the near arm, the far one behind the far arm.
    if (rig.wings) {
      for (let i = 0; i < 2; i++) {
        // the near wing leads the beat by a hair; the far one follows it
        const pose = wing_pose(f, i === 0 ? -0.035 : 0);
        const chain = wing_chain(f, pose, i === 0 ? -1 : 1);
        const W = rig.wings[i];
        const z = (i === 0 ? far : near) - 0.06;
        this.seg(W.arm[0], chain.shoulder, chain.elbow, 0.026 * VIS, z);
        this.seg(W.arm[1], chain.elbow, chain.wrist, 0.020 * VIS, z);
        this.plate(W.membrane, chain.shoulder, chain.wrist, chain.span * 0.13 * VIS, 0.010 * VIS, z, 0.9);
        chain.prim.forEach((q, k) => this.plate(W.prim[k], q.a, q.b, q.w * VIS, 0.012 * VIS, z, 0.94));
        chain.sec.forEach((q, k) => this.plate(W.sec[k], q.a, q.b, q.w * VIS, 0.010 * VIS, z - 0.012, 0.9));
      }
    }
    // the frame under the armour, posed from the same joints the sim solved
    if (rig.skel) this.pose_endoframe(f, rig);

    // forged armour sits on the joints, not beside them
    if (rig.kit) pose_kit(this, rig, f, p);

    // ---- arms -------------------------------------------------------------
    for (let i = 0; i < 2; i++) {
      const arm = p.arms[i];
      const z = i === 0 ? far : near;
      const A = rig.arms[i];
      const side = i === 0 ? -1 : 1;
      // the same solved arm the armour uses: no second opinion about the elbow
      const J = arm_joints(p.chest, arm, side);
      this.seg(A.upper, J.sh, J.elbow, 0.072 * VIS, z);
      this.seg(A.elbow, J.elbow, J.elbow, 0.068 * VIS, z);
      this.plate(A.fore, J.elbow, J.wrist, 0.12 * VIS, 0.135 * VIS, z, 1.0);
      this.box(A.hand, J.wrist, { x: 0.125, y: 0.13, z: 0.125 }, z, true);

      this.box(rig.pauldron[i], { x: J.sh.x + side * 0.02, y: J.sh.y + 0.015 }, { x: 0.20, y: 0.16, z: 0.26 }, z + 0.02, true);
      rig.pauldron[i].rotation.z = side * 0.2;
      this.box(rig.pauldron_trim[i], { x: J.sh.x + side * 0.02, y: J.sh.y + 0.115 }, { x: 0.20, y: 0.028, z: 0.255 }, z + 0.02, true);
      this.box(rig.pauldron_lip[i], { x: J.sh.x + side * 0.02, y: J.sh.y - 0.075 }, { x: 0.18, y: 0.032, z: 0.235 }, z + 0.02, true);
    }

    // ---- panel lines ------------------------------------------------------
    const lines = rig.lines;
    const put = (m, c, size, z) => this.box(m, c, size, z);
    put(lines[0], { x: p.chest.x, y: p.chest.y - 0.02 }, { x: 0.012, y: 0.3, z: 0.012 }, 0.2);   // chest seam
    put(lines[1], { x: p.chest.x, y: p.chest.y - 0.22 }, { x: 0.3, y: 0.012, z: 0.012 }, 0.2);   // chest lower
    put(lines[2], { x: p.hips.x, y: p.hips.y - 0.02 }, { x: 0.012, y: 0.14, z: 0.012 }, 0.16);   // pelvis
    put(lines[3], { x: p.chest.x - 0.12, y: p.chest.y + 0.16 }, { x: 0.14, y: 0.012, z: 0.012 }, 0.2);
    put(lines[4], { x: p.chest.x + 0.12, y: p.chest.y + 0.16 }, { x: 0.14, y: 0.012, z: 0.012 }, 0.2);
    const lk = p.legs[1].knee, lf = p.legs[1].foot;
    put(lines[5], { x: lk.x, y: (lk.y + lf.y) / 2 }, { x: 0.1, y: 0.012, z: 0.012 }, near + 0.09);
    put(lines[6], { x: p.legs[0].knee.x, y: p.legs[0].knee.y - 0.08 }, { x: 0.1, y: 0.012, z: 0.012 }, far + 0.09);
    put(lines[7], { x: p.chest.x, y: p.chest.y + 0.36 }, { x: 0.12, y: 0.012, z: 0.012 }, 0.02);

    // ---- what is not in a hand is still carried ----------------------------
    // a polearm or a bow owns both hands, so the second blade is not "out" while
    // it is held: it belongs back on the back, which is where the rules put it
    // whatever the back hand actually drew is out, whether the front hand is also
    // holding something or not: a grip is not a second weapon, so off_slot is -1
    const off_live = f.off_slot >= 0;
    for (const m of rig.sheaths) m.visible = false;
    let carried = 0;
    for (let k = 0; k < f.slots.length; k++) {
      const s = f.slots[k];
      // the main hand and a dual wielder's off hand are holding their steel; the
      // board is carried in the arm, not sheathed on the back
      if (k === f.hand_slot || (k === f.off_slot && off_live) || s.spent) continue;
      const m = rig.sheaths[carried++];
      if (!m) break;
      const w = WEAPONS[s.id];
      const side = k % 2 === 0 ? -1 : 1;
      const len = (w && w.reach > 1.55) ? 0.68 : 0.46;
      m.visible = true;
      this.box(m, { x: p.chest.x + side * 0.17, y: p.chest.y + (k >= 2 ? -0.18 : 0.12) }, { x: 0.035, y: len, z: 0.05 }, -0.34, true);
      m.rotation.set(0.16, 0, side * 0.5);
    }

    // ---- the weapons ------------------------------------------------------
    // Each hand draws its own weapon and reaches exactly to the tip the simulation
    // reports. A blade that is not where the rules think it is cannot be trusted
    // to bind, so the renderer draws what the physics uses, not a pose of its own.
    for (const set of rig.fan_ribs) for (const rb of set) rb.visible = false;
    for (let i = 0; i < 2; i++) {
      const arm = p.arms[i];
      const h = f.hands[i];
      const z = i === 0 ? far : near;
      const blade = rig.blade[i];
      const shaft = rig.shaft[i];
      const bow = rig.bow[i];
      blade.visible = false;
      shaft.visible = false;
      bow.visible = false;

      const idle = h.phase === 'idle';
      // At rest the near hand carries the drawn weapon. A dual wielder also keeps
      // the second blade out in the far hand: the steel that binds has to be the
      // steel on screen, both of it.
      const off_idle = idle && i === 0 && off_live ? f.slots[f.off_slot] : null;
      const off_w = off_idle ? WEAPONS[off_idle.id] : null;
      const wid = idle ? (off_idle ? off_idle.id : f.weapon_id) : h.weapon;
      const w = WEAPONS[wid];
      if (!w || (idle && w.shield)) continue;
      if (idle && !(off_idle || (i === 1 && f.hand_slot >= 0))) continue;

      const J_arm = arm_joints(p.chest, arm, i === 0 ? -1 : 1);
      const wrist = J_arm.wrist;
      const tip = idle ? rest_tip(f, h, w) : f.tip_now(h);
      const W = weapon_solve(w, wrist, tip, J_arm.sh);
      const butt = W.butt;

      if (w.type === 'bow') {
        // A bow hangs from its grip: the arc's middle sits in the fist, the chord
        // (and so the string) runs vertical behind the hand, the limbs curve
        // forward. S is the limb length in metres.
        const S = Math.max(0.3, w.reach * VIS * 0.55);
        bow.visible = true;
        bow.position.set((wrist.x - this.root_x) * VIS - f.facing * S, wrist.y * VIS, z);
        bow.scale.setScalar(S);
        bow.quaternion.setFromRotationMatrix(new THREE.Matrix4().makeBasis(
          new THREE.Vector3(0, 1, 0),
          new THREE.Vector3(f.facing, 0, 0),
          new THREE.Vector3(0, 0, -f.facing),
        ));
        // the string, tip to tip, behind the fist
        const sx = wrist.x - (f.facing * S) / VIS;
        const sy = S / VIS;
        shaft.visible = true;
        this.seg(shaft, { x: sx, y: wrist.y + sy }, { x: sx, y: wrist.y - sy }, 0.006 * VIS, z);
        continue;
      }

      const len = W.len;
      const dir = norm2(tip.x - butt.x, tip.y - butt.y, facing);
      if (w.shape === 'nagamaki' || w.shape === 'scythe' || w.shape === 'spear_long') {
        shaft.visible = true;
        this.seg(shaft, butt, { x: butt.x + dir.x * len * 0.74, y: butt.y + dir.y * len * 0.74 }, 0.022 * VIS, z);
        blade.visible = true;
        this.plate(blade, { x: butt.x + dir.x * len * 0.68, y: butt.y + dir.y * len * 0.68 }, tip, 0.075 * VIS, 0.014 * VIS, z, 1.0);
      } else if (w.shape === 'fan') {
        // The Bloom: a short membrane carried on five ribs that open from the
        // fist. A single wide plate read as a shield on a stick.
        blade.visible = true;
        this.plate(blade, butt, tip, 0.30 * VIS, 0.008 * VIS, z, 0.56);
        const ribs = rig.fan_ribs[i];
        const base = Math.atan2(dir.y, dir.x);
        const spread = 0.55;
        for (let k = 0; k < ribs.length; k++) {
          const a = base - spread + (2 * spread * k) / (ribs.length - 1);
          const rr = len * 0.86;
          this.plate(ribs[k], butt,
            { x: butt.x + Math.cos(a) * rr, y: butt.y + Math.sin(a) * rr },
            0.014 * VIS, 0.006 * VIS, z, 1.0);
        }
      } else {
        blade.visible = true;
        const bw = Math.min(0.085, 0.03 + (w.mass || 1) * 0.018);
        this.plate(blade, butt, tip, bw * VIS, 0.014 * VIS, z, 1.0);
      }
    }

    // the frame is the working view: the armour is mounted but draws over
    // nothing, and ?armor is what asks the kit back onto the body
    if (this.skel_only === true) this.hide_to_skeleton(rig);
  }

  // Skeleton view: the armour comes off, the frame stays, and the interior
  // layer asked for is drawn over it. The dial is the tissue stack's own order
  // (tissue.js LAYER_ORDER, plus the organ rung at 2.5), and each drawn layer
  // appears at its own rung — so the rest of the tissue, as it gets drawn,
  // needs no new switch. The rung below the dial's top goes to glass so the
  // layer the dial is asking about is the one the eye reads.
  set_layer(rig, dial) {
    const skel = this.skel_only === true;
    // [layer key, the rung it appears at, its opacity once a higher rung is
    // on top]. The top drawn layer at the dial is solid; every drawn layer
    // under it goes to glass. The fascia sleeves ride the muscle layer in and
    // keep their own translucent wall — at the fascia rung everything under
    // them has gone to glass and they become the subject.
    const RUNGS = [
      ['muscles', 2, 0.14],
      ['organs', 2.5, 0.30],
      ['veins', 3, 0.30],
      ['endocrine', 4, 0.30],
      ['nerves', 5, 0.30],
      // the fascia rung is not its own group — the sleeves ride the muscle
      // layer in — but it is the top at dial 6, and what is under it knows
      ['fascia', 6, 0],
      ['shared', 7, 0],
    ];
    for (const [key, rung, glass] of RUNGS) {
      const layer = rig[key];
      if (!layer) continue;
      layer.group.visible = skel && dial >= rung;
      if (!layer.mat) continue;   // the shared rung carries its own materials
      const next = RUNGS.filter(([, r]) => r > rung).map(([, r]) => r)[0];
      const onTop = next === undefined || dial < next;
      layer.mat.transparent = !onTop;
      layer.mat.opacity = onTop ? 1 : glass;
      layer.mat.depthWrite = onTop;
    }
    // the frame itself is the rung under the organs: at 2.5 and up it goes to
    // glass too, or the viscera draw inside a closed bone box and the eye
    // never sees them
    if (rig.skel && rig.skel.mats) {
      const glass = skel && dial >= 2.5;
      for (const m of Object.values(rig.skel.mats)) {
        m.transparent = glass;
        m.opacity = glass ? 0.16 : 1;
        m.depthWrite = !glass;
      }
    }
    // the shared rung carries its own materials — cords solid, pads and the
    // skin translucent by design — so the dial only asks it on and off
    if (rig.shared) rig.shared.group.visible = skel && dial >= 7;
  }

  hide_to_skeleton(rig) {
    // THE STEEL STAYS ON THE LIVE FRAME. The working view strips the armour,
    // not the weapons: what each hand holds, what hangs on the body, the bow
    // and the fan — pose_endoframe already set every one of their visible
    // flags from the same state the rules read, so the hide leaves them as
    // the frame left them. The armour itself comes off.
    const steel = new Set([
      ...rig.blade, ...rig.shaft, ...rig.bow,
      ...(rig.fan_ribs || []).flat(), ...(rig.sheaths || []),
    ]);
    for (const c of rig.group.children) {
      if (c === rig.skel?.group || c.isLight) c.visible = true;
      else if (steel.has(c)) continue;
      else c.visible = false;
    }
    this.set_layer(rig, this.layer || 1);
  }

  // what a layer is made of, counted rather than asserted
  muscle_stats(id) {
    const out = [];
    for (const [f, r] of this.rigs) {
      if (id && f.cls.id !== id) continue;
      const rep = f.tissue ? f.tissue.report() : null;
      out.push({
        fighter: f.cls.id,
        frame: r.skel?.frame,
        bellies: r.muscles ? r.muscles.parts.length : 0,
        tris: r.muscles?.tris || 0,
        census: muscle_census(f.cls),
        table: muscle_table(f.cls),
        organs: f.tissue ? organ_report(f.tissue.organs) : null,
        veins: r.veins ? { drawn: r.veins.parts.length, beds: f.tissue ? Object.values(f.tissue.veins).flat().length : 0 } : null,
        physics: f.tissue ? f.tissue.physics_report() : null,
        tissue: rep ? { muscles: rep.muscles, fascicles: rep.fascicles, fibres: rep.fibres, myofibrils: rep.myofibrils, sarcomeres: rep.sarcomeres } : null,
        classes: f.tissue ? f.tissue.classes.all.map((c) => ({ id: c.id, children: c.count, drawn: c.parts.length })) : null,
        layer: f.tissue ? f.tissue.layer('muscle') : null,
      });
    }
    return out;
  }

  // Where each fighter's weapon actually is on screen, in CSS pixels. This is how
  // a test can say "the blades meet on screen" instead of assuming it.
  // ---- the plant wall ------------------------------------------------------ 
  // Persephone's bramble: stems, leaves and thorns in her accent colour, as
  // tall as a mech's chest so it reads on screen and it blocks the lane.
  build_wall(cls) {
    const accent = new THREE.Color(cls.accent);
    const stem = new THREE.MeshStandardMaterial({ color: 0x1c2a20, metalness: 0.15, roughness: 0.9 });
    const leaf = new THREE.MeshStandardMaterial({
      color: accent.clone().multiplyScalar(0.55), emissive: accent, emissiveIntensity: 0.5, roughness: 0.65,
    });
    const thorn = new THREE.MeshStandardMaterial({
      color: 0xeafff6, emissive: accent, emissiveIntensity: 1.6, toneMapped: false, roughness: 0.3,
    });
    const g = new THREE.Group();
    const H = 2.3;
    for (let i = 0; i < 11; i++) {
      const sx = Math.sin(i * 2.1) * 0.46, sz = Math.cos(i * 1.7) * 0.3;
      const h = H * (0.62 + 0.38 * ((i * 2) % 3) / 2);
      const stalk = new THREE.Mesh(new THREE.CylinderGeometry(0.02, 0.045, h, 7), stem);
      stalk.position.set(sx, h / 2, sz);
      stalk.rotation.z = sx * 0.35;
      stalk.castShadow = true;
      g.add(stalk);
      for (let k = 0; k < 5; k++) {
        const y = h * (0.3 + k * 0.17);
        const lx = sx + Math.sin(i + k * 1.3) * 0.28;
        const lz = sz + Math.cos(i*0.7 + k) * 0.2;
        const l = new THREE.Mesh(new THREE.SphereGeometry(1, 6, 5), leaf);
        l.position.set(lx, y, lz);
        l.scale.set(0.2, 0.07, 0.15);
        l.rotation.set(0, i*0.6 + k, (i + k) * 0.4);
        g.add(l);
      }
      const spike = new THREE.Mesh(new THREE.ConeGeometry(0.045, 0.17, 5), thorn);
      spike.position.set(sx * 0.8, h * 0.85, 0.08);
      spike.rotation.z = sx * 0.7;
      g.add(spike);
    }
    const base = new THREE.Mesh(new THREE.TorusGeometry(0.5, 0.022, 6, 22), thorn);
    base.rotation.x = -Math.PI / 2;
    base.position.y = 0.02;
    g.add(base);
    return g;
  }

  sync_walls(match) {
    const walls = match.walls || [];
    this.walls_seen ||= new Map();
    for (const w of walls) {
      if (this.walls_seen.has(w)) continue;
      const g = this.build_wall(w.owner.cls);
      this.scene.add(g);
      this.walls_seen.set(w, g);
    }
    for (const [w, g] of this.walls_seen) {
      if (walls.includes(w)) continue;
      this.scene.remove(g);
      this.walls_seen.delete(w);
    }
    for (const [w, g] of this.walls_seen) {
      const rig = [...this.rigs].find(([f]) => f === w.owner)?.[1];
      const k = Math.max(0.15, Math.min(1, w.hp / (w.max || 55)));
      g.position.set(w.x * VIS, 0, (rig ? rig.group.position.z : 0) + 0.12);
      g.scale.set(0.85 + 0.15 * k, 0.5 + 0.5 * k, 0.85 + 0.15 * k);
      g.rotation.y = 0.12 * Math.sin(this.t * 1.4 + w.x * 3);
    }
  }

  // Where the steel in one hand actually is in the world, for framing a still on
  // it. Meshes only: no simulation state is touched.
  weapon_view(id, hand = 1) {
    for (const [f, r] of this.rigs) {
      if (id && f.cls.id !== id) continue;
      const meshes = [r.blade[hand], r.shaft[hand], r.bow[hand]].filter((m) => m && m.visible);
      if (!meshes.length) return null;
      const box = new THREE.Box3();
      for (const m of meshes) { m.updateWorldMatrix(true, false); box.expandByObject(m); }
      const c = box.getCenter(new THREE.Vector3());
      const s = box.getSize(new THREE.Vector3());
      return {
        id: f.cls.id, hand,
        c: [+c.x.toFixed(2), +c.y.toFixed(2), +c.z.toFixed(2)],
        size: [+s.x.toFixed(2), +s.y.toFixed(2), +s.z.toFixed(2)],
        r: +Math.max(s.x, s.y, s.z).toFixed(2),
      };
    }
    return null;
  }

  weapon_screen(match) {
    const w = this.renderer.domElement.clientWidth || 1;
    const h = this.renderer.domElement.clientHeight || 1;
    const out = [];
    for (const [f, rig] of this.rigs) {
      const segs = [];
      for (const m of rig.blade) {
        if (!m.visible) continue;
        m.updateWorldMatrix(true, false);
        const pt = (y) => {
          const v = new THREE.Vector3(0, y, 0).applyMatrix4(m.matrixWorld).project(this.camera);
          return [+((v.x * 0.5 + 0.5) * w).toFixed(1), +((0.5 - v.y * 0.5) * h).toFixed(1)];
        };
        segs.push({ a: pt(-0.5), b: pt(0.5) });
      }
      out.push({ id: f.cls.id, segs });
    }
    return out;
  }

  update(match, dt, camx) {
    this.t += dt;
    this.sync(match);
    this.sync_walls(match);
    for (const [f, rig] of this.rigs) this.pose_mech(f, rig);

    while (this.proj.length < match.shots.length) {
      const m = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.03, 0.9, 6),
        new THREE.MeshStandardMaterial({ color: 0xdfe9f4, emissive: 0x9fd8ff, emissiveIntensity: 1.2 }));
      this.scene.add(m);
      this.proj.push(m);
    }
    for (let i = 0; i < this.proj.length; i++) {
      const p = match.shots[i];
      const m = this.proj[i];
      if (!p) { m.visible = false; continue; }
      m.visible = true;
      m.position.set(p.x * VIS, p.y * VIS, 0);
      m.quaternion.copy(up_quat(new THREE.Vector3(p.vx, p.vy, 0)));
    }

    const mid = camx * VIS;
    if (!this.cam_lock) {
      if (this.orbit != null) {
        // work view: the camera walks a ring around the mid, so a layer can be
        // read from the front, the back and the flanks without a player camera
        const r = 11.7;
        this.camera.position.set(mid + Math.sin(this.orbit) * r, 2.75, Math.cos(this.orbit) * r);
      } else {
        this.camera.position.set(mid, 2.75, 11.7);
      }
      this.camera.lookAt(mid, 2.55, 0);
    }
    this.pick_pauldron_lod();
    this.renderer.render(this.scene, this.camera);
  }
}
