// The endoframe: the full human skeleton, read as hardware.
//
// 206 bones per titan by construction, not by eyeball:
//   skull 22 + ear ossicles 6 + hyoid 1 = 29
//   spine 24 (7 cervical, 12 thoracic, 5 lumbar) + sacrum 1 + coccyx 1 = 26
//   ribs 24 + sternum 1 = 25
//   clavicles 2 + scapulae 2 = 4
//   arms 2x(humerus, radius, ulna, 8 carpals, 5 metacarpals, 14 phalanges) = 60
//   hip bones 2
//   legs 2x(femur, patella, tibia, fibula, 7 tarsals, 5 metatarsals, 14 phalanges) = 60
// Persephone varies: 13 rib pairs, six cervical and six lumbar — 208 bones.
//
// Every member is a loft (a swept profile with its own width, depth, offset and
// section shape at each point), or a faceted prism for the small bones. Nothing
// here is a cylinder except the hydraulic hardware, which is meant to be.
import * as THREE from '../vendor/three.module.js';

let ENV = null;
function studio_env(renderer) {
  if (ENV || !renderer || typeof document === 'undefined') return ENV;
  const c = document.createElement('canvas');
  c.width = 256; c.height = 128;
  const g = c.getContext('2d');
  const grd = g.createLinearGradient(0, 0, 0, 128);
  grd.addColorStop(0, '#dbe4ee');
  grd.addColorStop(0.42, '#8e9aa8');
  grd.addColorStop(0.56, '#333b44');
  grd.addColorStop(1, '#101418');
  g.fillStyle = grd;
  g.fillRect(0, 0, 256, 128);
  g.fillStyle = 'rgba(255,255,255,0.95)';
  g.fillRect(26, 6, 62, 26);
  g.fillStyle = 'rgba(170,225,255,0.55)';
  g.fillRect(168, 12, 72, 32);
  g.fillStyle = 'rgba(255,240,215,0.35)';
  g.fillRect(96, 34, 30, 8);
  const tex = new THREE.CanvasTexture(c);
  tex.mapping = THREE.EquirectangularReflectionMapping;
  const pm = new THREE.PMREMGenerator(renderer);
  const rt = pm.fromEquirectangular(tex);
  pm.dispose();
  tex.dispose();
  ENV = rt.texture;
  return ENV;
}

// THE FRAME IS TWO AXES, NOT A NAME.
//
// Sex sets the bone distribution (vertebrae, rib pairs, coccyx) and the ring the
// pelvis, ribcage and skull are drawn on. Build sets the stature. Every titan is
// a point on that grid, so a new fighter is a line of config rather than a second
// skeleton: Susanoo and Persephone are the two bases, Apollo is the tall male and
// Jupiter the short one. The two female builds are declared now and authored when
// their fighters exist — the frame is ready for them.
export const FRAMES = {
  male_base:    { id: 'male_base',    sex: 'male',   build: 'base',  label: 'male · medium' },
  male_tall:    { id: 'male_tall',    sex: 'male',   build: 'tall',  label: 'male · tall and skinny' },
  male_stout:   { id: 'male_stout',   sex: 'male',   build: 'stout', label: 'male · short and stout' },
  female_base:  { id: 'female_base',  sex: 'female', build: 'base',  label: 'female · medium' },
  female_tall:  { id: 'female_tall',  sex: 'female', build: 'tall',  label: 'female · tall (declared)' },
  female_stout: { id: 'female_stout', sex: 'female', build: 'stout', label: 'female · stout (declared)' },
};

// The male frame: 24 presacral vertebrae, 12 rib pairs, a separate coccyx —
// 24 + 24 ribs + sacrum + coccyx + 1 = 206 with the skull, girdles and limbs.
// The female frame moves two bones instead of adding them: one cervical becomes a
// thirteenth rib pair, and the coccyx fuses into the sacrum, so she is 206 too.
const SEX = {
  male: {
    female: false, cervical: 7, thoracic: 12, lumbar: 5, ribs: 12, coccyx: true,
    pelvis_w: 1.00, pelvis_d: 1.00, rib_span: 0.60, jaw: 1.00, sacrum: 1.00, sternum: 0.30,
  },
  female: {
    female: true, cervical: 6, thoracic: 12, lumbar: 5, ribs: 13, coccyx: false,
    // wider across, deeper front to back, a shorter jaw, a broader sacrum
    pelvis_w: 1.18, pelvis_d: 1.06, rib_span: 0.54, jaw: 0.92, sacrum: 1.18, sternum: 0.26,
  },
};

// Stature, not scale: girth is bone thickness, chest/depth are the barrel, pelvis
// and shoulder carry the width, head the skull. Height itself comes from the sim's
// body proportions, so the joints and the armour follow.
const BUILD = {
  base:  { girth: 1.00, chest: 1.00, depth: 1.00, pelvis: 1.00, head: 1.00, shoulder: 1.00 },
  tall:  { girth: 0.82, chest: 0.87, depth: 0.90, pelvis: 0.90, head: 0.93, shoulder: 0.97 },
  stout: { girth: 1.22, chest: 1.14, depth: 1.18, pelvis: 1.12, head: 1.12, shoulder: 1.05 },
};

export function frame_of(cls = {}) {
  const frame = FRAMES[cls.frame] || FRAMES.male_base;
  return { frame, S: SEX[frame.sex], B: BUILD[frame.build] };
}

// The hip ring this chassis is built on: the armour that sits round the pelvis
// asks for this instead of guessing a width of its own.
export function pelvis_frame(cls = {}) {
  const { S, B } = frame_of(cls);
  return { w: B.pelvis * S.pelvis_w, d: B.pelvis * S.pelvis_d };
}

export function build_skeleton(cls = {}, renderer = null, tissue = null) {
  const accent = new THREE.Color(cls.accent || '#7fd8e8');
  const env = studio_env(renderer);
  const mats = {
    carbide: new THREE.MeshStandardMaterial({ color: 0x39424d, metalness: 0.88, roughness: 0.34, envMap: env, envMapIntensity: 1.0 }),
    steel: new THREE.MeshStandardMaterial({ color: 0xa9b3bd, metalness: 0.95, roughness: 0.24, envMap: env, envMapIntensity: 1.15, side: THREE.DoubleSide }),
    dark: new THREE.MeshStandardMaterial({ color: 0x1a2128, metalness: 0.80, roughness: 0.5, envMap: env, envMapIntensity: 0.7 }),
    chrome: new THREE.MeshStandardMaterial({ color: 0xdfe7ef, metalness: 1.0, roughness: 0.08, envMap: env, envMapIntensity: 1.5 }),
    rubber: new THREE.MeshStandardMaterial({ color: 0x0d1116, metalness: 0.15, roughness: 0.9, envMap: env, envMapIntensity: 0.35 }),
    accent: new THREE.MeshStandardMaterial({ color: accent, metalness: 0.7, roughness: 0.3, emissive: accent, emissiveIntensity: 0.3, envMap: env, envMapIntensity: 0.9 }),
    glow: new THREE.MeshStandardMaterial({ color: 0xffffff, emissive: accent, emissiveIntensity: 2.6, toneMapped: false }),
  };

  const { frame: FRAME, S: SEXF, B: BUILD_F } = frame_of(cls);
  const P = { cervical: SEXF.cervical, thoracic: SEXF.thoracic, lumbar: SEXF.lumbar, ribs: SEXF.ribs, coccyx: SEXF.coccyx };
  // the long-bone loft still reads ST.girth / ST.depth / ST.shoulder below
  const ST = { ...BUILD_F, female: SEXF.female };
  const SPINE_N = P.cervical + P.thoracic + P.lumbar;

  let tris = 0;
  let bones = 0;
  const add = (parent, geo, mat, x = 0, y = 0, z = 0) => {
    const m = new THREE.Mesh(geo, mat);
    m.position.set(x, y, z);
    parent.add(m);
    tris += geo.index ? geo.index.count / 3 : geo.attributes.position.count / 3;
    return m;
  };
  // Every anatomical element goes through here, so the count is exact — and each
  // one is bound into the bone tissue class, because the frame is 206 members of
  // a body tissue, not a pile of meshes that happen to be near each other.
  const bone_class = tissue?.bone || null;
  // THE PART TABLE READS THIS REGISTRY. Every bone is named at the moment it is
  // built, with the anatomical parent it hangs from, so the table does not keep a
  // second list of bones that could drift from the one on screen. `anat` is the
  // bone this one articulates with; the THREE parent is only where it is drawn.
  const bone_regs = [];
  const B = (id, anat, parent, geo, mat, x = 0, y = 0, z = 0, cls = 'bone_long') => {
    bones++;
    const m = add(parent, geo, mat, x, y, z);
    m.name = id;
    m.userData.bone = bones;
    m.userData.id = id;
    m.userData.cls = cls;
    bone_class?.bind(m);
    bone_regs.push({ id, anat, mesh: m, cls, extras: [] });
    return m;
  };
  const last = () => bone_regs[bone_regs.length - 1];
  const block = (parent, w, h, d, mat, x, y, z) => add(parent, new THREE.BoxGeometry(w, h, d), mat, x, y, z);
  const ball = (parent, r, mat, x, y, z) => add(parent, new THREE.SphereGeometry(r, 14, 10), mat, x, y, z);
  const prism = (parent, r0, r1, len, sides, mat, x, y, z, rz = 0, rx = 0) => {
    const m = add(parent, new THREE.CylinderGeometry(r1, r0, len, sides), mat, x, y, z);
    m.rotation.set(rx, 0, rz);
    return m;
  };

  // ---- loft: a swept profile, not a tube ------------------------------------
  const loft = (profile, seg = 12) => {
    const pos = [], idx = [];
    const rings = profile.length;
    for (const [u, rx, rz, ox = 0, oz = 0, ex = 2.6] of profile) {
      for (let j = 0; j < seg; j++) {
        const a = (j / seg) * Math.PI * 2;
        const ca = Math.cos(a), sa = Math.sin(a);
        const k = 1 / Math.pow(Math.pow(Math.abs(ca), ex) + Math.pow(Math.abs(sa), ex), 1 / ex);
        pos.push(ox + ca * rx * k, u, oz + sa * rz * k);
      }
    }
    for (let r = 0; r < rings - 1; r++) {
      for (let j = 0; j < seg; j++) {
        const a = r * seg + j, b = r * seg + ((j + 1) % seg);
        const c = (r + 1) * seg + j, d = (r + 1) * seg + ((j + 1) % seg);
        idx.push(a, c, d, a, d, b);
      }
    }
    const capA = pos.length / 3;
    const p0 = profile[0];
    pos.push(p0[3] || 0, p0[0], p0[4] || 0);
    for (let j = 0; j < seg; j++) idx.push(capA, (j + 1) % seg, j);
    const capB = pos.length / 3;
    const pN = profile[rings - 1];
    pos.push(pN[3] || 0, pN[0], pN[4] || 0);
    const base = (rings - 1) * seg;
    for (let j = 0; j < seg; j++) idx.push(capB, base + j, base + ((j + 1) % seg));
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
    g.setIndex(idx);
    g.computeVertexNormals();
    return g;
  };

  // a flat blade swept with a fixed up axis, so a stack of ribs never twists
  const UP = new THREE.Vector3(0, 1, 0);
  const ribbon = (curve, wfn, tfn, seg = 18) => {
    const pos = [], idx = [];
    for (let i = 0; i <= seg; i++) {
      const u = i / seg;
      const p = curve.getPointAt(u);
      const T = curve.getTangentAt(u).normalize();
      const Bd = new THREE.Vector3().crossVectors(UP, T).normalize();
      const w = wfn(u), t = tfn(u);
      for (const [sb, sn] of [[1, 1], [1, -1], [-1, -1], [-1, 1]]) {
        pos.push(p.x + Bd.x * w * sb, p.y + UP.y * t * sn, p.z + Bd.z * w * sb);
      }
    }
    for (let i = 0; i < seg; i++) {
      const a = i * 4, b = (i + 1) * 4;
      for (let k = 0; k < 4; k++) {
        const k2 = (k + 1) % 4;
        idx.push(a + k, b + k, b + k2, a + k, b + k2, a + k2);
      }
    }
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
    g.setIndex(idx);
    g.computeVertexNormals();
    return g;
  };

  // ---- hardware (not bone, not counted) ------------------------------------
  const collar = (parent, r, y, mat = mats.steel) => {
    const t = add(parent, new THREE.TorusGeometry(r, r * 0.16, 6, 14), mat, 0, y, 0);
    t.rotation.x = Math.PI / 2;
    return t;
  };
  const clevis = (parent, r, y) => {
    for (const s of [-1, 1]) block(parent, 0.016, r * 2.6, r * 2.2, mats.carbide, s * r * 1.5, y, 0);
    const pin = add(parent, new THREE.CylinderGeometry(r * 0.30, r * 0.30, r * 3.4, 10), mats.steel);
    pin.rotation.z = Math.PI / 2;
    pin.position.y = y;
  };
  const ram = (parent, r, x, z, y0 = 0.12, y1 = 0.92) => {
    const h = y1 - y0;
    const sleeve = add(parent, new THREE.CylinderGeometry(r * 0.46, r * 0.46, h * 0.52, 9), mats.carbide, x, y0 + h * 0.26, z);
    sleeve.scale.z = 0.85;
    add(parent, new THREE.CylinderGeometry(r * 0.17, r * 0.17, h * 0.62, 9), mats.steel, x, y0 + h * 0.68, z);
    add(parent, new THREE.CylinderGeometry(r * 0.32, r * 0.32, h * 0.05, 10), mats.dark, x, y0 + h * 0.50, z);
    ball(parent, r * 0.22, mats.chrome, x, y0, z);
    ball(parent, r * 0.20, mats.steel, x, y1, z);
  };

  // ---- long bones ----------------------------------------------------------
  const LONG = {
    humerus: [
      [0.00, 0.030, 0.030, -0.030, 0, 2.4],
      [0.035, 0.062, 0.060, -0.030, 0.004, 2.4],
      [0.09, 0.044, 0.046, -0.012, 0.006, 2.6],
      [0.20, 0.038, 0.042, 0, 0.012, 2.6],
      [0.40, 0.033, 0.038, 0, 0.014, 2.8],
      [0.62, 0.040, 0.040, 0, 0.008, 2.8],
      [0.82, 0.055, 0.048, 0, 0.004, 3.0],
      [0.94, 0.070, 0.056, 0, 0, 3.0],
      [1.00, 0.062, 0.050, 0, 0, 3.0],
    ],
    femur: [
      [0.00, 0.026, 0.026, 0.052, 0, 2.4],
      [0.045, 0.058, 0.056, 0.048, 0, 2.4],
      [0.10, 0.042, 0.042, 0.024, -0.004, 2.6],
      [0.17, 0.072, 0.058, 0.004, -0.010, 2.8],
      [0.24, 0.050, 0.046, 0, -0.014, 2.8],
      [0.42, 0.044, 0.042, 0, -0.018, 3.0],
      [0.64, 0.048, 0.045, 0, -0.014, 3.0],
      [0.84, 0.066, 0.055, 0, -0.006, 3.0],
      [1.00, 0.092, 0.066, 0, 0, 3.0],
    ],
    tibia: [
      [0.00, 0.086, 0.062, 0, 0, 3.4],
      [0.05, 0.076, 0.055, 0, 0.004, 3.4],
      [0.18, 0.048, 0.042, 0, 0.012, 3.2],
      [0.40, 0.040, 0.038, 0, 0.014, 3.2],
      [0.70, 0.038, 0.036, 0, 0.008, 3.2],
      [0.90, 0.048, 0.042, 0, 0, 3.2],
      [1.00, 0.040, 0.036, 0, 0, 3.2],
    ],
    radius: [
      [0.00, 0.038, 0.034, 0, 0, 2.4],
      [0.06, 0.040, 0.036, 0, 0, 2.4],
      [0.16, 0.026, 0.024, 0.006, 0.004, 2.6],
      [0.55, 0.024, 0.022, 0.010, 0.008, 2.6],
      [0.86, 0.038, 0.030, 0.004, 0.004, 2.8],
      [1.00, 0.044, 0.032, 0, 0, 2.8],
    ],
    ulna: [
      [0.00, 0.048, 0.042, 0, -0.012, 2.6],
      [0.05, 0.040, 0.036, 0, 0, 2.6],
      [0.14, 0.028, 0.026, 0, 0.004, 2.8],
      [0.55, 0.024, 0.022, 0, 0.006, 2.8],
      [0.90, 0.016, 0.016, 0, 0.004, 2.8],
      [1.00, 0.014, 0.014, 0, 0, 2.8],
    ],
    fibula: [
      [0.04, 0.030, 0.026, 0.086, 0.004, 3.0],
      [0.14, 0.024, 0.021, 0.092, 0.010, 3.0],
      [0.40, 0.019, 0.017, 0.098, 0.014, 3.2],
      [0.70, 0.021, 0.018, 0.100, 0.010, 3.2],
      [0.92, 0.030, 0.024, 0.094, 0.0, 2.8],
      [0.99, 0.034, 0.028, 0.090, -0.004, 2.8],
    ],
  };

  // Stature lives here: the member is authored once, then its cross-section is
  // scaled by the titan's girth while its length stays whatever the joints say.
  const long_bone = ({ kind = 'humerus', r = 0.05, rams = 2, twin = false, secondary = null, tag = '', anat = null, anat2 = null } = {}) => {
    const g = new THREE.Group();
    const inner = new THREE.Group();
    inner.scale.set(ST.girth, 1, ST.girth);
    g.add(inner);
    const m = inner;
    B(`${kind}_${tag}`, anat, m, loft(LONG[kind], 12), mats.steel, 0, 0, 0, 'bone_long');
    const head = LONG[kind][1];
    ball(m, Math.max(head[1], head[2]) * 1.05, mats.chrome, head[3] || 0, head[0], head[4] || 0);
    const end = LONG[kind][LONG[kind].length - 1];
    for (const s of [-1, 1]) {
      const k = ball(m, end[1] * 0.62, mats.steel, s * end[1] * 0.55, 1.0, 0);
      k.scale.set(1, 0.85, 1.15);
    }
    if (secondary) {
      // the paired bone of the forearm or lower leg: its own member, its own head
      B(`${secondary}_${tag}`, anat2 || anat, m, loft(LONG[secondary], 10), mats.steel, 0, 0, 0, 'bone_long');
      const sec = LONG[secondary];
      ball(m, sec[1][1] * 1.1, mats.chrome, sec[1][3] || 0, sec[1][0], sec[1][4] || 0);
      ball(m, sec[sec.length - 1][1] * 1.05, mats.chrome, sec[sec.length - 1][3] || 0, 0.985, sec[sec.length - 1][4] || 0);
    }
    if (kind === 'femur') {
      const gt = block(m, 0.075, 0.11, 0.065, mats.steel, -0.085, 0.145, -0.015);
      gt.rotation.z = -0.18;
      block(m, 0.05, 0.06, 0.045, mats.steel, 0.055, 0.115, 0.035);
      block(m, 0.03, 0.16, 0.03, mats.carbide, 0, 0.62, 0.036);
    } else if (kind === 'tibia') {
      block(m, 0.075, 0.09, 0.05, mats.steel, 0, 0.10, 0.062);
      block(m, 0.045, 0.10, 0.035, mats.carbide, -0.055, 0.86, 0);
    } else if (kind === 'humerus') {
      block(m, 0.055, 0.10, 0.05, mats.steel, 0.055, 0.28, 0.02);
      if (twin) block(m, 0.05, 0.10, 0.06, mats.steel, 0.09, 0.03, -0.045);
    }
    collar(m, LONG[kind][2][1] * 1.35, 0.14);
    collar(m, LONG[kind][5][1] * 1.2, 0.88);
    if (rams) {
      for (let i = 0; i < rams; i++) {
        const s = rams === 1 ? 1 : i === 0 ? -1 : 1;
        ram(m, r, s * (r * 1.35), -r * 1.05, rams === 1 ? 0.14 : 0.16, 0.9);
      }
    }
    clevis(m, r, 0.0);
    clevis(m, r, 1.0);
    return g;
  };

  // ---- torso: 24 vertebrae, 12 rib pairs, sternum, girdles ------------------
  const torso = new THREE.Group();
  // The vertebral column and the ribs hang in their own group, pivoted at C1, so
  // the trunk can be stretched down to the real hip distance for a tall titan
  // without dragging the shoulder girdle away from the arms.
  const trunk = new THREE.Group();
  torso.add(trunk);
  const VERT = [];
  for (let i = 0; i < SPINE_N; i++) {
    const u = i / (SPINE_N - 1);
    const y = 0.335 - u * 0.755;
    // cervical lordosis forward, thoracic kyphosis back, lumbar lordosis forward
    const zc = -0.018 + (ST.female ? 0.064 : 0.052) * Math.sin(u * Math.PI * 2.05 - 0.55);
    const r = 0.030 + 0.028 * u + 0.006 * Math.sin(u * Math.PI);
    VERT.push({ y, zc, r, region: i < P.cervical ? 'c' : i < P.cervical + P.thoracic ? 't' : 'l' });
  }
  // the column's names, top down: C1..C7, T1..T12, L1..L5. The chain is anatomical
  // (each body carries the one above it) and the skull carries C1.
  const vert_ids = VERT.map((v, i) => {
    const n = v.region === 'c' ? i + 1 : v.region === 't' ? i - P.cervical + 1 : i - P.cervical - P.thoracic + 1;
    return `vertebra_${v.region === 'c' ? 'C' : v.region === 't' ? 'T' : 'L'}${n}`;
  });
  VERT.forEach((v, i) => {
    // the chain runs down: the sacrum carries L5, L5 carries L4, ... C2 carries C1,
    // and the skull is bolted to the atlas. One root (the sacrum), no cycles.
    const anat = i === VERT.length - 1 ? 'sacrum' : vert_ids[i + 1];
    const body = B(vert_ids[i], anat, trunk, loft([
      [0, v.r, v.r * 0.78, 0, 0, 3.4],
      [0.5, v.r * 0.94, v.r * 0.74, 0, 0, 3.4],
      [1, v.r * 0.97, v.r * 0.76, 0, 0, 3.4],
    ], 10), mats.carbide, 0, 0, 0, 'bone_cuboid');
    body.scale.set(1, 0.030, 1);
    body.position.set(0, v.y, v.zc);
    // the centrum, the spinous process and the transverse processes are ONE bone:
    // they are folded into this part's fit rather than drawn as loose hardware
    const reg = last();
    const cent = block(trunk, 0.070, 0.040, 0.040, mats.dark, 0, v.y, v.zc - 0.045);
    const sp = block(trunk, 0.022, 0.024, 0.085, mats.carbide, 0, v.y - 0.014, v.zc - 0.082);
    sp.rotation.x = 0.34;
    const wings = [-1, 1].map((s) => block(trunk, 0.050, 0.016, 0.020, mats.steel, s * 0.062, v.y + 0.004, v.zc - 0.028));
    reg.extras.push(cent, sp, ...wings);
  });
  {
    const curve = new THREE.CatmullRomCurve3(VERT.map((v) => new THREE.Vector3(0, v.y + 0.016, v.zc - 0.006)));
    add(trunk, new THREE.TubeGeometry(curve, 40, 0.016, 7, false), mats.glow);
  }

  // 12 (or 13) pairs: seven true, three false, the last two floating
  const RIB_N = P.ribs;
  for (let i = 0; i < RIB_N; i++) {
    const f = (i + 1) / (RIB_N + 1);
    // a fixed per-rib hash: the cage must not change between builds
    const j = ((Math.sin((i + 1) * 12.9898) * 43758.5453) % 1 + 1) % 1;
    const span = SEXF.rib_span;
    const y = 0.302 - i * (span / RIB_N) - j * 0.005;
    const up = i < 2 ? 0.84 : 1;                       // the first ribs are small
    const w = (0.145 + 0.20 * Math.sin(Math.PI * f)) * ST.chest * up * (0.95 + 0.09 * j);
    const d = (0.062 + 0.062 * Math.sin(Math.PI * f)) * ST.depth * (0.93 + 0.11 * j);
    const floating = i >= RIB_N - 2;
    // the costal angle: the rib runs out nearly level, turns down hard, then runs
    // in to the sternum or floats free. That corner is what a coil cannot do.
    const drop = 0.030 + 0.075 * f;
    const tipx = 0.082 + 0.030 * f;                    // the costal margin slants
    for (const s of [-1, 1]) {
      const close = [s * 0.055, y + 0.004 * j, -0.058 + 0.014 * j];
      const side = [s * w * 0.86, y - drop * 0.06, -0.026];
      const turn = [s * w, y - drop * 0.16, 0.026];
      const angle = [s * w * 0.84, y - drop * 0.54, d * 0.60];
      const front = [s * w * 0.52, y - drop * 0.90, d * (0.78 + 0.12 * j)];
      const tip = floating
        ? [s * w * 0.42, y - drop * 1.06, d * (0.50 + 0.06 * j)]
        : [s * tipx, y - drop, d - 0.016];
      const curve = new THREE.CatmullRomCurve3([
        close, side, turn, angle, front, tip,
      ].map((q) => new THREE.Vector3(...q)));
      // a rib is a flat blade widest at the side, thinning to the cartilage end
      // rib n articulates with Tn; the female thirteenth pair rides T12
      B(`rib_${i + 1}_${s > 0 ? 'l' : 'r'}`, `vertebra_T${Math.min(i + 1, P.thoracic)}`,
        trunk, ribbon(curve, (u) => (0.021 - 0.016 * u) * (0.90 + 0.16 * j), (u) => 0.0060 - 0.0030 * u, 18), mats.steel, 0, 0, 0, 'bone_flat');
      if (!floating) {
        // costal cartilage, longer on the false ribs where it rises to the sternum
        const rise = i >= 7 ? 0.045 : 0;
        const stub = add(trunk, new THREE.CylinderGeometry(0.009, 0.011, 0.075, 7), mats.rubber);
        stub.position.set(s * tipx * 0.9, y - drop + rise * 0.5, (d - 0.016 + 0.104) / 2);
        stub.rotation.set(Math.PI / 2, 0, s * (0.55 - rise));
      } else {
        ball(trunk, 0.013, mats.chrome, ...tip);
      }
    }
  }
  // sternum, manubrium to xiphoid
  const stern = B('sternum', 'vertebra_T1', trunk, loft([
    [0, 0.086, 0.017, 0, 0, 3.0], [0.18, 0.076, 0.016, 0, 0, 3.0],
    [0.62, 0.058, 0.014, 0, 0, 3.2], [0.90, 0.038, 0.012, 0, 0, 3.2], [1, 0.018, 0.009, 0, 0, 3.0],
  ], 10), mats.steel, 0, 0, 0, 'bone_flat');
  stern.scale.set(1, SEXF.sternum, 1);
  stern.position.set(0, 0.120, 0.096);
  block(trunk, 0.020, 0.24, 0.022, mats.carbide, 0, 0.105, 0.112);

  // clavicles and scapulae
  for (const s of [-1, 1]) {
    const cl = B(`clavicle_${s > 0 ? 'l' : 'r'}`, 'sternum', torso, loft([[0, 0.030, 0.028, 0, 0, 2.8], [0.5, 0.026, 0.024, 0, 0, 2.8], [1, 0.034, 0.030, 0, 0, 2.8]], 8), mats.carbide, 0, 0, 0, 'bone_long');
    cl.scale.set(1, 0.40, 1);
    cl.position.set(s * 0.22, 0.235, 0.02);
    cl.rotation.z = s * (Math.PI / 2) * 0.94;
    const sc = B(`scapula_${s > 0 ? 'l' : 'r'}`, `clavicle_${s > 0 ? 'l' : 'r'}`, torso, loft([
      [0, 0.050, 0.012, 0, 0, 3.2], [0.4, 0.080, 0.014, 0, 0, 3.2], [1, 0.055, 0.010, 0, 0, 3.2],
    ], 8), mats.carbide, 0, 0, 0, 'bone_flat');
    sc.scale.set(1, 0.17, 1);
    sc.position.set(s * 0.185, 0.10, -0.118);
    sc.rotation.set(0.08, s * 0.30, s * 0.10 + 0.2);
    const spn = block(torso, 0.026, 0.17, 0.05, mats.steel, s * 0.235, 0.12, -0.140);
    spn.rotation.set(0.10, s * 0.28, s * 0.12);
    block(torso, 0.10, 0.045, 0.05, mats.steel, s * 0.455 * ST.shoulder, 0.392, -0.105);
    block(torso, 0.075, 0.030, 0.055, mats.dark, s * 0.495 * ST.shoulder, 0.372, 0.0);
    // clavicles carry the girdle out to each shoulder; nothing spans the chest
    const clav = block(torso, 0.30, 0.048, 0.070, mats.carbide, s * 0.185, 0.398, -0.005);
    clav.rotation.set(0.04, 0, s * 0.06);
    block(torso, 0.16, 0.09, 0.10, mats.dark, 0, 0.352, 0.02);
    // glenoid socket
    const gl = new THREE.Group();
    gl.position.set(s * 0.525 * ST.shoulder, 0.405, 0.0);
    gl.rotation.z = s * -0.35;
    torso.add(gl);
    const cup = add(gl, new THREE.CylinderGeometry(0.058, 0.050, 0.045, 12), mats.carbide);
    cup.rotation.z = Math.PI / 2;
    const rim = add(gl, new THREE.TorusGeometry(0.056, 0.011, 6, 14), mats.steel, s * 0.022, 0, 0);
    rim.rotation.y = Math.PI / 2;
  }

  // ---- pelvis: two hip bones, sacrum, coccyx -------------------------------
  // The basin is solid. Each hip bone is one body rising from the pubic body
  // through the acetabulum into the iliac wing, so the two halves close the bowl
  // and the hip is a socket instead of a ball stuck on a plate. Front is +z.
  const pelvis = new THREE.Group();
  for (const s of [-1, 1]) {
    // One body from the pubic body through the acetabular mass into the wing. The
    // inner edge of each half crosses the midline, so the two fuse into a single
    // basin instead of two lobes with a seam between them.
    const hip = B(`hip_${s > 0 ? 'l' : 'r'}`, 'sacrum', pelvis, loft([
      [0.00, 0.056, 0.050, s * 0.062, 0.036, 2.9],   // pubic body, at the symphysis
      [0.30, 0.076, 0.062, s * 0.078, 0.022, 2.9],
      [0.58, 0.094, 0.068, s * 0.094, 0.000, 2.8],   // the acetabular mass
      [0.80, 0.100, 0.058, s * 0.104, -0.022, 2.7],  // wing rising and flaring
      [1.00, 0.086, 0.042, s * 0.098, -0.044, 2.6],  // iliac crest
    ], 16), mats.steel, 0, 0, 0, 'bone_flat');
    hip.scale.set(1, 0.30, 1);
    hip.position.set(s * 0.002, -0.155, 0.002);
    hip.rotation.set(-0.08, s * 0.04, s * 0.03);
    // acetabulum: a socket milled into the outside of the basin, rimmed
    const cup = add(pelvis, new THREE.CylinderGeometry(0.064, 0.044, 0.048, 16), mats.carbide, s * 0.166, -0.032, 0.004);
    cup.rotation.z = Math.PI / 2;
    const rim = add(pelvis, new THREE.TorusGeometry(0.070, 0.013, 7, 18), mats.steel, s * 0.188, -0.032, 0.004);
    rim.rotation.y = Math.PI / 2;
    // ischial tuberosity: the seat bone under the back of the basin
    const isch = add(pelvis, loft([[0, 0.040, 0.034, 0, 0, 2.4], [1, 0.028, 0.024, 0, 0, 2.2]], 8), mats.carbide, s * 0.108, -0.168, -0.056);
    isch.scale.set(1, 0.10, 1);
    isch.rotation.set(0.55, s * 0.16, s * 0.16);
  }
  // pubic symphysis: the bridge closing the arch at the front of the basin
  block(pelvis, 0.078, 0.046, 0.044, mats.steel, 0, -0.150, 0.042);
  block(pelvis, 0.150, 0.030, 0.040, mats.carbide, 0, -0.116, 0.020);
  // the sacrum is the root of the body: the hip bones and the whole column hang
  // from it, so a part table built from this skeleton has one origin and no cycles
  const sac = B('sacrum', null, pelvis, loft([[0, 0.048, 0.040, 0, 0.008, 3.0], [0.55, 0.082, 0.034, 0, 0.000, 3.0], [1, 0.062, 0.026, 0, -0.010, 3.0]], 10), mats.carbide, 0, 0, 0, 'bone_flat');
  sac.scale.set(SEXF.sacrum, ST.female ? 0.19 : 0.22, 1);
  sac.position.set(0, 0.030, -0.062);
  sac.rotation.x = 0.18;
  if (P.coccyx !== false) {
    const coc = B('coccyx', 'sacrum', pelvis, loft([[0, 0.040, 0.032, 0, 0, 3.0], [0.6, 0.028, 0.022, 0, 0, 3.0], [1, 0.013, 0.011, 0, 0, 3.0]], 8), mats.carbide, 0, 0, 0, 'bone_cuboid');
    coc.scale.set(1, 0.09, 1);
    coc.position.set(0, -0.090, -0.092);
    coc.rotation.x = 0.55;
  }

  // ---- skull: 22 bones, 6 ossicles ----------------------------------------
  // The vault is curved, not boxed: every plate is a loft whose rings change
  // radius as they climb, so the dome rounds off and only the deep bones stay
  // blocky. Front of the head is +z.
  const head = new THREE.Group();
  // cranial, 8
  const frontal = B('frontal', 'occipital', head, loft([
    [0, 0.108, 0.100, 0, 0.004, 2.5], [0.35, 0.118, 0.108, 0, 0.010, 2.4],
    [0.70, 0.112, 0.100, 0, 0.000, 2.3], [0.90, 0.092, 0.078, 0, -0.012, 2.2],
    [1, 0.055, 0.048, 0, -0.020, 2.0],
  ], 14), mats.steel, 0, 0, 0, 'bone_flat');
  frontal.scale.set(1, 0.150, 1);
  frontal.position.set(0, 0.004, 0.004);
  frontal.rotation.x = -0.05;
  for (const s of [-1, 1]) {
    // parietal: the side of the vault, bowing out behind the frontal
    const par = B(`parietal_${s > 0 ? 'l' : 'r'}`, 'occipital', head, loft([
      [0, 0.052, 0.082, 0, 0.010, 2.6], [0.35, 0.060, 0.094, 0, 0.004, 2.5],
      [0.72, 0.056, 0.086, 0, -0.006, 2.4], [1, 0.032, 0.056, 0, -0.016, 2.2],
    ], 12), mats.steel, 0, 0, 0, 'bone_flat');
    par.scale.set(1, 0.132, 1);
    par.position.set(s * 0.058, 0.018, -0.010);
    par.rotation.set(0.0, s * 0.30, s * 0.10);
    // temporal: a thin curved plate low on the side of the skull
    const tmp = B(`temporal_${s > 0 ? 'l' : 'r'}`, 'occipital', head, loft([
      [0, 0.040, 0.058, 0, 0, 2.6], [0.5, 0.048, 0.064, 0, -0.004, 2.4], [1, 0.036, 0.048, 0, 0.004, 2.2],
    ], 10), mats.carbide, 0, 0, 0, 'bone_flat');
    tmp.scale.set(1, 0.086, 1);
    tmp.position.set(s * 0.098, -0.012, 0.002);
    tmp.rotation.set(0.10, s * 0.34, s * 0.16);
    // ossicles: malleus, incus, stapes, floating in the ear
    for (let o = 0; o < 3; o++) {
      const oc = B(`${['malleus', 'incus', 'stapes'][o]}_${s > 0 ? 'l' : 'r'}`, `temporal_${s > 0 ? 'l' : 'r'}`, head, new THREE.BoxGeometry(0.013, 0.013, 0.011), mats.chrome, s * 0.100, -0.020 + o * 0.015, -0.024, 'bone_cuboid');
      oc.rotation.set(o * 0.4, s * 0.3, 0);
    }
  }
  const occ = B('occipital', 'sphenoid', head, loft([
    [0, 0.088, 0.056, 0, 0.006, 2.6], [0.4, 0.100, 0.062, 0, 0.000, 2.5],
    [0.78, 0.086, 0.050, 0, -0.006, 2.3], [1, 0.048, 0.030, 0, -0.010, 2.1],
  ], 12), mats.steel, 0, 0, 0, 'bone_flat');
  occ.scale.set(1, 0.130, 1);
  occ.position.set(0, 0.006, -0.070);
  occ.rotation.x = 0.22;
  B('sphenoid', 'vertebra_C1', head, new THREE.BoxGeometry(0.095, 0.050, 0.055), mats.carbide, 0, -0.004, 0.040, 'bone_cuboid');
  B('ethmoid', 'sphenoid', head, new THREE.BoxGeometry(0.048, 0.038, 0.040), mats.dark, 0, -0.014, 0.070, 'bone_cuboid');
  // facial, 14
  for (const s of [-1, 1]) {
    // maxilla: the upper jaw curves down and forward under the orbit
    const mx = B(`maxilla_${s > 0 ? 'l' : 'r'}`, 'sphenoid', head, loft([
      [0, 0.050, 0.044, 0, 0, 2.6], [0.5, 0.054, 0.047, 0, 0.004, 2.5], [1, 0.044, 0.036, 0, 0.010, 2.4],
    ], 10), mats.carbide, 0, 0, 0, 'bone_flat');
    mx.scale.set(1, 0.076, 1);
    mx.position.set(s * 0.042, -0.084, 0.060);
    mx.rotation.set(-0.10, s * 0.10, 0);
    // zygomatic arch: a rod swept from the orbit rim back to the temporal
    const zc = new THREE.CatmullRomCurve3([
      new THREE.Vector3(s * 0.046, -0.052, 0.096),
      new THREE.Vector3(s * 0.094, -0.058, 0.058),
      new THREE.Vector3(s * 0.106, -0.046, 0.012),
      new THREE.Vector3(s * 0.100, -0.030, -0.020),
    ]);
    B(`zygomatic_${s > 0 ? 'l' : 'r'}`, `maxilla_${s > 0 ? 'l' : 'r'}`, head, ribbon(zc, (u) => 0.013 - 0.004 * u, (u) => 0.009 - 0.003 * u, 14), mats.steel, 0, 0, 0, 'bone_flat');
    // nasal: a thin plate flanking the aperture
    const nas = B(`nasal_${s > 0 ? 'l' : 'r'}`, 'sphenoid', head, loft([[0, 0.013, 0.030, 0, 0, 2.2], [1, 0.010, 0.026, 0, 0, 2.2]], 8), mats.steel, 0, 0, 0, 'bone_flat');
    nas.scale.set(1, 0.074, 1);
    nas.position.set(s * 0.017, -0.042, 0.096);
    nas.rotation.set(-0.14, 0, s * 0.10);
    B(`lacrimal_${s > 0 ? 'l' : 'r'}`, `maxilla_${s > 0 ? 'l' : 'r'}`, head, new THREE.BoxGeometry(0.011, 0.016, 0.012), mats.steel, s * 0.041, -0.034, 0.098, 'bone_cuboid');
    B(`palatine_${s > 0 ? 'l' : 'r'}`, `maxilla_${s > 0 ? 'l' : 'r'}`, head, new THREE.BoxGeometry(0.028, 0.008, 0.028), mats.carbide, s * 0.026, -0.104, 0.046, 'bone_cuboid');
    const con = B(`concha_${s > 0 ? 'l' : 'r'}`, `maxilla_${s > 0 ? 'l' : 'r'}`, head, loft([[0, 0.014, 0.020, 0, 0, 2.2], [1, 0.010, 0.016, 0, 0, 2.2]], 8), mats.carbide, 0, 0, 0, 'bone_flat');
    con.scale.set(1, 0.032, 1);
    con.position.set(s * 0.020, -0.060, 0.082);
    con.rotation.set(0.35, 0, s * 0.2);                                              // inferior concha
  }
  B('vomer', 'sphenoid', head, new THREE.BoxGeometry(0.008, 0.068, 0.020), mats.dark, 0, -0.052, 0.086, 'bone_cuboid');
  const jaw = B('mandible', 'temporal_l', head, loft([[0, 0.088, 0.090, 0, 0, 3.0], [0.5, 0.082, 0.084, 0, 0.004, 2.8], [1, 0.060, 0.070, 0, 0.010, 2.6]], 12), mats.carbide, 0, 0, 0, 'bone_flat');
  jaw.scale.set(SEXF.jaw, 0.104, 1);
  jaw.position.set(0, -0.116, 0.026);
  jaw.rotation.x = 0.06;
  for (const s of [-1, 1]) {
    // the ramus of the mandible climbing to the joint, part of the same bone
    const ram = block(head, 0.028, 0.090, 0.028, mats.carbide, s * 0.080, -0.070, -0.006);
    ram.rotation.set(0.10, 0, s * 0.14);
    const orbit = add(head, new THREE.TorusGeometry(0.040, 0.007, 6, 16), mats.steel, s * 0.046, -0.028, 0.084);
    orbit.rotation.set(-0.10, s * 0.22, 0);
  }
  // eyes, brow and antennae are hardware, not bone
  block(head, 0.150, 0.024, 0.016, mats.glow, 0, 0.050, 0.104);
  block(head, 0.206, 0.030, 0.046, mats.carbide, 0, 0.092, 0.096).rotation.x = -0.18;
  for (const s of [-1, 1]) {
    const a = add(head, new THREE.CylinderGeometry(0.006, 0.003, 0.24, 6), mats.chrome);
    a.position.set(s * 0.115, 0.30, -0.05);
    a.rotation.z = s * 0.2;
  }

  const neck = new THREE.Group();
  add(neck, new THREE.CylinderGeometry(0.042, 0.042, 0.30, 10), mats.dark, 0, 0.15, 0);
  for (let i = 0; i < 3; i++) {
    const disc = add(neck, new THREE.CylinderGeometry(0.058, 0.058, 0.024, 10), mats.carbide, 0, 0.06 + i * 0.085, 0);
    disc.scale.z = 0.9;
  }
  for (const s of [-1, 1]) ram(neck, 0.05, s * 0.07, 0, 0.05, 0.27);
  // hyoid: the one bone that floats in the throat
  const hyoid = B('hyoid', 'vertebra_C3', neck, new THREE.TorusGeometry(0.032, 0.008, 6, 10, Math.PI * 1.3), mats.steel, 0, 0.035, 0.028, 'bone_cuboid');
  hyoid.rotation.set(Math.PI / 2, 0, 0.4);

  // ---- hands: 8 carpals, 5 metacarpals, 14 phalanges ----------------------
  const hand = (tag = '') => {
    const g = new THREE.Group();
    add(g, loft([[0.00, 0.105, 0.080], [0.08, 0.115, 0.084]], 10), mats.dark);
    for (let row = 0; row < 2; row++) {
      for (let c = 0; c < 4; c++) {
        const x = -0.072 + c * 0.048;
        const y = 0.108 + row * 0.060;
        const CARPAL = ['scaphoid', 'lunate', 'triquetrum', 'pisiform', 'trapezium', 'trapezoid', 'capitate', 'hamate'];
        const b = B(`carpal_${CARPAL[row * 4 + c]}_${tag}`, `radius_${tag}`, g, new THREE.CylinderGeometry(0.026, 0.028, 0.056, 5), mats.steel, x, y, 0.004, 'bone_cuboid');
        b.rotation.set(0.12, 0.22 * (c - 1.5), 0.05 * (c - 1.5));
      }
    }
    const META = [[-0.086, -0.026], [-0.042, -0.008], [0.0, 0.0], [0.042, 0.012], [0.086, 0.028]];
    for (let m = 0; m < 5; m++) {
      const [x1, x0] = META[m];
      const len = 0.27;
      const ang = Math.atan2(x1 - x0, len);
      // META[0] is the thumb's metacarpal; the four fingers follow it
      B(`metacarpal_${m + 1}_${tag}`, `carpal_${m === 0 ? 'trapezium' : 'capitate'}_${tag}`, g, new THREE.CylinderGeometry(0.024, 0.019, len, 6), mats.steel, (x0 + x1) / 2, 0.185 + len / 2, 0.008, 'bone_long').rotation.z = -ang;
      ball(g, 0.020, mats.chrome, x1, 0.185 + len + 0.004, 0.012);
    }
    const XS = [-0.042, 0.0, 0.042, 0.086];
    const LEN = [0.30, 0.34, 0.32, 0.26];
    const Y0 = 0.455;
    for (let f = 0; f < 4; f++) {
      const x = XS[f], L = LEN[f];
      ball(g, 0.027, mats.chrome, x, Y0 + 0.004, 0.012);
      B(`hand_phalanx_proximal_${f + 2}_${tag}`, `metacarpal_${f + 2}_${tag}`, g, new THREE.CylinderGeometry(0.020, 0.022, L * 0.52, 6), mats.steel, x, Y0 + L * 0.26, 0.020, 'bone_long').rotation.x = 0.16;
      ball(g, 0.019, mats.chrome, x, Y0 + L * 0.52, 0.030);
      B(`hand_phalanx_middle_${f + 2}_${tag}`, `hand_phalanx_proximal_${f + 2}_${tag}`, g, new THREE.CylinderGeometry(0.017, 0.019, L * 0.42, 6), mats.steel, x, Y0 + L * 0.72, 0.048, 'bone_long').rotation.x = 0.40;
      ball(g, 0.016, mats.chrome, x, Y0 + L * 0.92, 0.066);
      B(`hand_phalanx_distal_${f + 2}_${tag}`, `hand_phalanx_middle_${f + 2}_${tag}`, g, new THREE.CylinderGeometry(0.010, 0.015, L * 0.34, 6), mats.steel, x, Y0 + L * 1.05, 0.088, 'bone_long').rotation.x = 0.78;
    }
    // thumb: metacarpal plus two phalanges
    ball(g, 0.024, mats.chrome, -0.108, 0.200, 0.024);
    B(`hand_phalanx_proximal_1_${tag}`, `metacarpal_1_${tag}`, g, new THREE.CylinderGeometry(0.020, 0.022, 0.15, 6), mats.steel, -0.140, 0.268, 0.030, 'bone_long').rotation.set(0.26, 0, 0.95);
    ball(g, 0.019, mats.chrome, -0.175, 0.330, 0.046);
    B(`hand_phalanx_distal_1_${tag}`, `hand_phalanx_proximal_1_${tag}`, g, new THREE.CylinderGeometry(0.016, 0.019, 0.14, 6), mats.steel, -0.205, 0.394, 0.058, 'bone_long').rotation.set(0.45, 0, 0.75);
    ball(g, 0.016, mats.chrome, -0.232, 0.452, 0.072);
    return g;
  };

  // ---- feet: 7 tarsals, 5 metatarsals, 14 phalanges -----------------------
  const foot = (tag = '') => {
    const g = new THREE.Group();
    const TARS = [
      [0.0, -0.030, -0.045, 0.085, 0.060, 0.080],
      [0.0, -0.070, -0.215, 0.095, 0.080, 0.110],
      [0.0, -0.055, 0.020, 0.080, 0.050, 0.055],
      [0.035, -0.055, 0.062, 0.055, 0.045, 0.055],
      [-0.048, -0.060, 0.080, 0.050, 0.040, 0.052],
      [0.0, -0.060, 0.086, 0.050, 0.040, 0.052],
      [0.048, -0.060, 0.080, 0.050, 0.040, 0.052],
    ];
    const TARSAL = ['talus', 'calcaneus', 'navicular', 'cuboid', 'cuneiform_medial', 'cuneiform_intermediate', 'cuneiform_lateral'];
    TARS.forEach(([x, y, z, w, h, d], ti) => {
      const b = B(`tarsal_${TARSAL[ti]}_${tag}`, `tibia_${tag}`, g, new THREE.BoxGeometry(w, h, d), mats.steel, x, y, z, 'bone_cuboid');
      b.rotation.x = 0.08;
    });
    for (let i = 0; i < 5; i++) {
      const x0 = -0.030 + i * 0.015;
      const x1 = -0.078 + i * 0.048;
      const len = 0.19;
      const ang = Math.atan2(x1 - x0, len);
      B(`metatarsal_${i + 1}_${tag}`, `tarsal_${i < 3 ? 'cuneiform_medial' : 'cuboid'}_${tag}`, g, new THREE.CylinderGeometry(0.024, 0.020, len, 6), mats.steel, (x0 + x1) / 2, -0.082, 0.115 + len / 2, 'bone_long').rotation.set(Math.PI / 2, 0, -ang);
      ball(g, 0.021, mats.chrome, x1, -0.082, 0.115 + len);
    }
    const TOES = [[-0.078, 0.070, 2], [-0.030, 0.085, 3], [0.018, 0.080, 3], [0.062, 0.070, 3], [0.100, 0.052, 3]];
    TOES.forEach(([x, L, n], d) => {
      const SEG = n === 2 ? ['proximal', 'distal'] : ['proximal', 'middle', 'distal'];
      let z = 0.315;
      for (let p = 0; p < n; p++) {
        const seg = L / n;
        B(`foot_phalanx_${SEG[p]}_${d + 1}_${tag}`, p === 0 ? `metatarsal_${d + 1}_${tag}` : `foot_phalanx_${SEG[p - 1]}_${d + 1}_${tag}`, g, new THREE.CylinderGeometry(0.021 - p * 0.004, 0.023 - p * 0.004, seg, 6), mats.steel, x, -0.086, z + seg / 2, 'bone_long').rotation.x = Math.PI / 2;
        z += seg;
        ball(g, 0.019 - p * 0.003, mats.chrome, x, -0.086, z);
      }
    });
    const sole = add(g, loft([[-1, 0.090, 0.040], [-0.5, 0.112, 0.046], [0.5, 0.102, 0.042], [1, 0.070, 0.034]], 10), mats.steel);
    sole.rotation.x = -Math.PI / 2;
    sole.position.set(0, -0.112, 0.06);
    sole.scale.set(1, 0.40, 0.95);
    block(g, 0.13, 0.09, 0.11, mats.carbide, 0, -0.055, -0.27);
    add(g, new THREE.CylinderGeometry(0.038, 0.046, 0.18, 10), mats.carbide, 0, 0.02, -0.02);
    ram(g, 0.045, 0.075, -0.075, 0.0, -0.10);
    ball(g, 0.05, mats.chrome, 0, 0.01, 0);
    return g;
  };

  // ---- assemble ------------------------------------------------------------
  const group = new THREE.Group();
  torso.name = 'torso';
  pelvis.name = 'pelvis';
  head.name = 'head';
  neck.name = 'neck';
  torso.scale.setScalar(1.5);
  head.scale.setScalar(1.4 * ST.head);
  // the female pelvis is wider across and deeper front to back than the male one;
  // the armour asks pelvis_frame() for the same numbers
  const hip = pelvis_frame(cls);
  pelvis.scale.set(1.25 * hip.w, 1.25, 1.25 * hip.d);
  group.add(torso, pelvis, head, neck);

  const arms = [-1, 1].map((side) => {
    const tag = side > 0 ? 'l' : 'r';
    const upper = long_bone({ kind: 'humerus', r: 0.075, rams: 2, tag, anat: `scapula_${tag}` });
    upper.name = 'upper';
    const fore = long_bone({ kind: 'radius', r: 0.058, twin: true, secondary: 'ulna', rams: 1, tag, anat: `humerus_${tag}`, anat2: `humerus_${tag}` });
    fore.name = 'fore';
    const h = hand(tag);
    h.name = 'hand';
    const shoulder = new THREE.Group();
    shoulder.name = 'shoulder';
    ball(shoulder, 0.082, mats.chrome, 0, 0, 0);
    const elbow = new THREE.Group();
    elbow.name = 'elbow';
    ball(elbow, 0.058, mats.chrome, 0, 0, 0);
    const wrist = new THREE.Group();
    wrist.name = 'wrist';
    ball(wrist, 0.046, mats.chrome, 0, 0, 0);
    group.add(upper, fore, h, shoulder, elbow, wrist);
    return { upper, fore, hand: h, shoulder, elbow, wrist };
  });

  const legs = [-1, 1].map((side) => {
    const tag = side > 0 ? 'l' : 'r';
    const thigh = long_bone({ kind: 'femur', r: 0.105, rams: 2, tag, anat: `hip_${tag}` });
    thigh.name = 'thigh';
    const shin = long_bone({ kind: 'tibia', r: 0.085, secondary: 'fibula', rams: 1, tag, anat: `femur_${tag}`, anat2: `tibia_${tag}` });
    shin.name = 'shin';
    const f = foot(tag);
    f.name = 'foot';
    f.scale.setScalar(1.2);
    const knee = new THREE.Group();
    knee.name = 'knee';
    ball(knee, 0.075, mats.chrome, 0, 0, 0);
    const patella = B(`patella_${tag}`, `femur_${tag}`, knee, new THREE.CylinderGeometry(0.055, 0.050, 0.030, 8), mats.steel, 0, 0.01, 0.082, 'bone_cuboid');
    patella.rotation.x = Math.PI / 2;
    const ankle = new THREE.Group();
    ankle.name = 'ankle';
    ball(ankle, 0.056, mats.chrome, 0, 0, 0);
    group.add(thigh, shin, f, knee, ankle);
    return { thigh, shin, foot: f, knee, ankle };
  });

  return {
    group, parts: { torso, trunk, pelvis, head, neck, arms, legs }, mats,
    // every bone, with the mesh that draws it: the part table is built from THIS,
    // not from a second rest pose that could disagree with the picture
    bone_list: bone_regs,
    tris: Math.round(tris), bones,
    frame: { id: FRAME.id, sex: FRAME.sex, build: FRAME.build, label: FRAME.label },
    hip,
  };
}
