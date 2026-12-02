// The armour set, authored in the hard-surface vocabulary.
//
// Every piece is built the same way the pauldron is: a dark core that is never
// supposed to be the outline, solid plates wrapped around the core's own
// profile (thickness plus a two-facet chamfer on every border), rolled seams
// where two plates meet, rolled rims on the edges that catch the light, and
// bolts or vent slats where a real panel would need fixing.
//
// Angles: 0 is +x, PI/2 is +z (the front of the mech), PI is -x.
// All sizes are body units; the forge scales by U afterwards.
import * as THREE from '../../ironbloom/node_modules/three/build/three.module.js';
import { loft } from './loft.mjs';
import { shell, slab, roll, orient, shell_pt, plate as plate_of } from './hardsurface.mjs';

const F = Math.PI / 2;      // front
const B = -Math.PI / 2;     // back
const V3 = (x, y, z) => new THREE.Vector3(x, y, z);

const WEIGHTS = (list) => {
  const m = list.reduce((a, b) => a + b, 0) / list.length || 1;
  return list.map((x) => x / m);
};

const flat = (g) => (Array.isArray(g) ? g.flatMap(flat) : [g]);
const add = (out, mat, geos) => { for (const g of flat(geos)) out.push([mat, g]); return out; };
const one = (out, mat, g) => { for (const x of flat(g)) out.push([mat, x]); return out; };

// The dark body under the plates: the same profile, closed, pulled in.
const core = (rings, s = 0.955) => loft(rings.map((r) => ({ ...r, r: r.r * s })));

export function at(geo, x = 0, y = 0, z = 0, rx = 0, ry = 0, rz = 0) {
  if (Array.isArray(geo)) return geo.map((g) => at(g, x, y, z, rx, ry, rz));
  const m = new THREE.Matrix4().makeRotationFromEuler(new THREE.Euler(rx, ry, rz));
  m.setPosition(x, y, z);
  geo.applyMatrix4(m);
  return geo;
}

// A rim roll swept along a horizontal edge of the shell.
const rim = (rings, a0, a1, y, relief, radius, sides = 14) =>
  roll((s) => shell_pt(rings, a0 + (a1 - a0) * s, y, relief), sides, radius, 6, V3(0, y, 0));

// A seam roll swept vertically down the shell at one angle.
const seam = (rings, ang, y0, y1, relief, radius, samples = 10) =>
  roll((s) => shell_pt(rings, ang, y0 + (y1 - y0) * s, relief), samples, radius, 6, V3(0, (y0 + y1) / 2, 0));

// A limb sleeve: dark core, three banded plates that wrap the front and sides,
// a rim roll under every band and a raised ridge down the front. One wide plate
// has no edge facing the camera at fight distance, so it reads as a flat sheet;
// bands give the limb horizontal highlight lines and real gaps to see the core.
function sleeve(rings, o) {
  const out = [];
  const a0 = F - o.span, a1 = F + o.span;
  const base = o.relief ?? 1.03;
  const N = o.bands ?? 3;
  const H = o.top - o.bot;
  out.push(['frame', core(rings, o.core ?? 0.95)]);
  for (let i = 0; i < N; i++) {
    const y0 = o.top - (H / N) * (i + 1);
    const y1 = o.top - (H / N) * i + (i ? o.lap ?? 0.014 : 0);
    const relief = base + i * (o.flare ?? 0.026);
    add(out, 'hull', shell(rings, {
      a0, a1, y0, y1, nu: o.nu ?? 13, nv: i === N - 1 ? 6 : 4,
      relief, thickness: o.t ?? 0.014, bevel: o.bev ?? 0.0065,
    }));
    one(out, i === N - 1 ? 'trim' : 'hull', rim(rings, a0 + 0.06, a1 - 0.06, y0, relief, i === N - 1 ? (o.rim ?? 0.0068) : 0.005, i === N - 1 ? 14 : 11));
  }
  // the ridge: a rolled spine down the centre of the limb
  one(out, 'hull', seam(rings, F, o.bot + 0.015, o.top - 0.02, base + (N - 1) * (o.flare ?? 0.026) + 0.03, 0.0055, 12));
  if (o.bolts) {
    for (const u of o.bolts) {
      const ang = a0 + (a1 - a0) * u;
      const p = shell_pt(rings, ang, o.top - 0.028, base);
      const n = p.clone().setY(0).normalize();
      one(out, 'frame', orient(new THREE.CylinderGeometry(0.0042, 0.0054, 0.006, 6),
        p.clone().addScaledVector(n, 0.001), n));
    }
  }
  return out;
}

// ---- torso ------------------------------------------------------------------
export function chest(t) {
  const k = t === 'jupiter' ? 1.06 : 1;
  const cw = WEIGHTS([1, 1.01, 1.0, 1.0, 1.01, 1.03, 1.04, 1.04, 1.03, 1.01, 1.0, 1.0]);
  const rings = [
    { y: -0.21, r: 0.186 * k, w: cw, sz: 0.80 },
    { y: -0.13, r: 0.206 * k, w: cw, sz: 0.82 },
    { y: -0.02, r: 0.216 * k, w: cw, sz: 0.86 },
    { y: 0.09, r: 0.223 * k, w: cw, sz: 0.88 },
    { y: 0.17, r: 0.208 * k, w: cw, sz: 0.84 },
    { y: 0.21, r: 0.176 * k, w: cw, sz: 0.78 },
  ];
  const out = [];
  out.push(['frame', core(rings, 0.945)]);

  // Breast plates: an upper and a lower panel per side, split on a rim, each
  // with a swell cut into its face. One shallow plate on a big radius reads as
  // a flat sheet; two plates with a swell read as moulded armour.
  const swell = (amp) => (u, v) => amp * Math.sin(Math.PI * Math.min(1, Math.max(0, u))) * Math.sin(Math.PI * v);
  for (const s of [-1, 1]) {
    // the pectoral ridge: two panels per side meeting on a rolled crest
    const lo1 = Math.min(F + s * 0.04, F + s * 0.44);
    const hi1 = Math.max(F + s * 0.04, F + s * 0.44);
    const lo2 = Math.min(F + s * 0.42, F + s * 0.86);
    const hi2 = Math.max(F + s * 0.42, F + s * 0.86);
    add(out, 'hull', shell(rings, { a0: lo1, a1: hi1, y0: 0.048, y1: 0.19, nu: 5, nv: 5, relief: 1.05, thickness: 0.016, bevel: 0.007, shape: swell(0.012) }));
    add(out, 'hull', shell(rings, { a0: lo2, a1: hi2, y0: 0.048, y1: 0.19, nu: 5, nv: 5, relief: 1.032, thickness: 0.016, bevel: 0.007, shape: swell(0.012) }));
    add(out, 'hull', shell(rings, { a0: lo1, a1: hi1, y0: -0.128, y1: 0.058, nu: 5, nv: 5, relief: 1.068, thickness: 0.016, bevel: 0.007, shape: swell(0.010) }));
    add(out, 'hull', shell(rings, { a0: lo2, a1: hi2, y0: -0.128, y1: 0.058, nu: 5, nv: 5, relief: 1.05, thickness: 0.016, bevel: 0.007, shape: swell(0.010) }));
    one(out, 'hull', seam(rings, F + s * 0.43, -0.125, 0.185, 1.07, 0.0058, 10));
    one(out, 'trim', rim(rings, Math.min(F + s * 0.04, F + s * 0.86), Math.max(F + s * 0.04, F + s * 0.86), -0.128, 1.068, 0.007));
    // the belly lame under the breastplate, flaring over the abdomen
    add(out, 'hull', shell(rings, {
      a0: Math.min(F + s * 0.06, F + s * 0.78), a1: Math.max(F + s * 0.06, F + s * 0.78),
      y0: -0.212, y1: -0.118, nu: 8, nv: 3, relief: 1.075, thickness: 0.015, bevel: 0.007,
    }));
  }
  one(out, 'trim', seam(rings, F, -0.20, 0.19, 1.045, 0.0075, 14));

  // flank lames: two per side, overlapping front to back
  for (const s of [-1, 1]) {
    const c = s > 0 ? 0 : Math.PI;
    add(out, 'hull', shell(rings, { a0: c - 0.42, a1: c + 0.42, y0: -0.10, y1: 0.17, nu: 7, nv: 6, relief: 1.05, thickness: 0.015, bevel: 0.0068 }));
    add(out, 'hull', shell(rings, { a0: c - 0.40, a1: c + 0.40, y0: -0.21, y1: -0.055, nu: 7, nv: 4, relief: 1.075, thickness: 0.015, bevel: 0.0068 }));
    one(out, 'trim', rim(rings, c - 0.40, c + 0.40, -0.21, 1.075, 0.0062));
  }

  // back plate, split and seamed
  for (const s of [-1, 1]) {
    add(out, 'hull', shell(rings, { a0: s > 0 ? B + 0.02 : B - 0.86, a1: s > 0 ? B + 0.86 : B - 0.02, y0: -0.20, y1: 0.17, nu: 8, nv: 7, relief: 1.025, thickness: 0.014, bevel: 0.006 }));
  }
  one(out, 'frame', seam(rings, B, -0.20, 0.17, 1.04, 0.0062, 12));
  // collar ring, rolled
  one(out, 'trim', rim(rings, F - 0.5, F + 0.5, -0.215, 1.06, 0.0068, 16));

  // chest vents and the reactor slot
  for (const s of [-1, 1]) {
    for (let i = 0; i < 3; i++) {
      one(out, 'frame', at(slab(0.075, 0.010, { thickness: 0.008, bevel: 0.003 }),
        s * 0.095, 0.0 + i * 0.019, 0.198 * Math.cos(s * 0.0) * 1.0, -0.10, 0, 0));
    }
    one(out, 'glow', at(slab(0.085, 0.022, { thickness: 0.008, bevel: 0.004 }), s * 0.098, -0.075, 0.196, -0.06, 0, 0));
    // a shoulder lug the pauldron hangs off
    one(out, 'frame', at(new THREE.CylinderGeometry(0.03, 0.034, 0.05, 10), s * 0.205, 0.135, 0.0, 0, 0, Math.PI / 2));
  }
  if (t === 'jupiter') for (const s of [-1, 1]) {
    add(out, 'panel', shell(rings, { a0: F + s * 0.30, a1: F + s * 0.72, y0: 0.02, y1: 0.165, nu: 5, nv: 5, relief: 1.06, thickness: 0.014, bevel: 0.006 }));
  }
  if (t === 'persephone') for (let i = 0; i < 3; i++) one(out, 'trim', at(new THREE.ConeGeometry(0.018, 0.07, 5), -0.13, 0.19 - i * 0.05, 0.13, 0, 0, 0.6));
  return out;
}

export function gorget(t) {
  const gw = WEIGHTS([1, 1.02, 1.03, 1.04, 1.03, 1.02, 1, 0.99, 0.99, 1, 1.01, 1.01]);
  const rings = [
    { y: -0.10, r: 0.152, w: gw },
    { y: -0.03, r: 0.138, w: gw },
    { y: 0.05, r: 0.121, w: gw },
    { y: 0.12, r: 0.112, w: gw },
  ];
  const out = [['frame', core(rings, 0.94)]];
  // two collar plates, split front and back
  for (const s of [-1, 1]) {
    add(out, 'hull', shell(rings, { a0: F + s * 0.04, a1: F + s * 1.42, y0: -0.09, y1: 0.115, nu: 9, nv: 7, relief: 1.035, thickness: 0.015, bevel: 0.007 }));
    add(out, 'hull', shell(rings, { a0: B + s * 0.04, a1: B + s * 1.42, y0: -0.09, y1: 0.115, nu: 9, nv: 7, relief: 1.03, thickness: 0.014, bevel: 0.006 }));
    one(out, 'trim', rim(rings, F + s * 0.45, F + s * 1.15, -0.09, 1.035, 0.0062));
  }
  // the chin guard: a separate plate riding just over the throat, on its own seam
  add(out, 'hull', shell(rings, { a0: F - 0.38, a1: F + 0.38, y0: -0.055, y1: 0.135, nu: 7, nv: 7, relief: 1.065, thickness: 0.016, bevel: 0.007 }));
  one(out, 'trim', seam(rings, F, -0.055, 0.135, 1.08, 0.006, 9));
  // neck ring
  one(out, 'frame', at(new THREE.CylinderGeometry(0.088, 0.096, 0.05, 12), 0, 0.105, 0));
  for (const s of [-1, 1]) one(out, 'glow', at(slab(0.016, 0.042, { thickness: 0.008, bevel: 0.003 }), s * 0.108, -0.02, 0.112, 0, 0, s * 0.2));
  if (t === 'jupiter') for (const s of [-1, 1]) {
    add(out, 'panel', shell(rings, { a0: F + s * 0.48, a1: F + s * 0.95, y0: 0.0, y1: 0.10, nu: 5, nv: 4, relief: 1.06, thickness: 0.013, bevel: 0.005 }));
  }
  return out;
}

export function helmet(t) {
  const len = t === 'apollo' ? 0.18 : t === 'susanoo' ? 0.15 : 0.12;
  const hw = WEIGHTS([1, 1.02, 1.04, 1.05, 1.04, 1.02, 0.99, 0.97, 0.97, 0.97, 0.98, 1.0]);
  const rings = [
    { y: -0.115, r: 0.086, w: hw, bz: 0.008 },
    { y: -0.070, r: 0.108, w: hw, bz: 0.005 },
    { y: -0.015, r: 0.119, w: hw, bz: 0.002 },
    { y: 0.045, r: 0.117, w: hw },
    { y: 0.100, r: 0.089, w: hw },
    { y: 0.132, r: 0.044, w: hw },
  ];
  const out = [['frame', core(rings, 0.93)]];
  // cheek plates either side of the face
  for (const s of [-1, 1]) {
    add(out, 'hull', shell(rings, { a0: F + s * 0.60, a1: F + s * 1.95, y0: -0.105, y1: 0.055, nu: 8, nv: 6, relief: 1.04, thickness: 0.014, bevel: 0.0065 }));
  }
  // crown: from the brow up over the skull
  add(out, 'hull', shell(rings, { a0: F - 0.66, a1: F + 0.66, y0: -0.012, y1: 0.130, nu: 10, nv: 8, relief: 1.025, thickness: 0.014, bevel: 0.0065 }));
  // the back of the skull
  add(out, 'hull', shell(rings, { a0: B - 1.15, a1: B + 1.15, y0: -0.105, y1: 0.075, nu: 9, nv: 6, relief: 1.03, thickness: 0.013, bevel: 0.006 }));
  // recessed face mask and the visor band
  add(out, 'frame', shell(rings, { a0: F - 0.55, a1: F + 0.55, y0: -0.095, y1: 0.005, nu: 8, nv: 5, relief: 0.985, thickness: 0.010, bevel: 0.004 }));
  add(out, 'glow', shell(rings, { a0: F - 0.52, a1: F + 0.52, y0: -0.006, y1: 0.012, nu: 8, nv: 2, relief: 1.01, thickness: 0.006, bevel: 0.0025 }));
  // brow ridge rolled across the face, and a jaw below it
  one(out, 'trim', roll((s) => shell_pt(rings, F - 0.58 + 1.16 * s, 0.022, 1.03), 12, 0.0055, 6, V3(0, 0.022, 0)));
  one(out, 'hull', at(slab(0.115, 0.036, { thickness: 0.012, bevel: 0.005 }), 0, -0.108, 0.062, -0.42, 0, 0));
  // crest
  if (t === 'persephone') {
    one(out, 'trim', at(slab(0.20, 0.026, { thickness: 0.012, bevel: 0.005 }), 0, 0.10, 0.06));
    one(out, 'trim', at(new THREE.TorusGeometry(0.125, 0.011, 6, 20), 0, 0.055, -0.055, Math.PI / 2, 0, 0));
    for (let i = 0; i < 5; i++) one(out, 'trim', at(new THREE.ConeGeometry(0.013, 0.078, 5), (i - 2) * 0.043, 0.122, -0.02, 0, 0, (i - 2) * 0.12));
  } else {
    for (const s of [-1, 1]) {
      one(out, 'trim', at(slab(len, 0.018, { thickness: 0.010, bevel: 0.004 }), s * len * 0.34, 0.100, 0.062, 0, s * 0.32, s * 0.5));
    }
  }
  if (t === 'jupiter') one(out, 'panel', at(slab(0.055, 0.045, { thickness: 0.010, bevel: 0.004 }), 0, -0.088, 0.088));
  if (t === 'susanoo') one(out, 'trim', at(slab(0.085, 0.014, { thickness: 0.008, bevel: 0.003 }), 0, 0.004, 0.116, 0.5, 0, 0));
  // neck stub, so the head is not floating on nothing
  one(out, 'frame', at(new THREE.CylinderGeometry(0.066, 0.074, 0.07, 12), 0, -0.145, -0.006));
  return out;
}

export function abdomen() {
  const w = WEIGHTS([1, 1.02, 1.04, 1.05, 1.04, 1.02, 0.99, 0.97, 0.97, 0.98, 0.99, 1.0]);
  const rings = [
    { y: -0.09, r: 0.098, w, sz: 0.92 },
    { y: 0.00, r: 0.106, w, sz: 0.95 },
    { y: 0.09, r: 0.112, w, sz: 0.95 },
  ];
  const out = [['frame', core(rings, 0.96)]];
  // three stacked belly lames, each flaring over the one below
  for (let i = 0; i < 3; i++) {
    const y1 = 0.085 - i * 0.062;
    add(out, 'panel', shell(rings, { a0: F - 0.95, a1: F + 0.95, y0: y1 - 0.075, y1, nu: 9, nv: 3, relief: 1.045 + i * 0.018, thickness: 0.012, bevel: 0.005 }));
    one(out, 'trim', rim(rings, F - 0.95, F + 0.95, y1 - 0.075, 1.045 + i * 0.018, 0.0045, 12));
  }
  one(out, 'glow', at(slab(0.03, 0.14, { thickness: 0.008, bevel: 0.004 }), 0, 0.0, 0.104));
  return out;
}

export function hips() {
  const hw = WEIGHTS([1, 1.02, 1.03, 1.04, 1.03, 1.02, 0.99, 0.98, 0.98, 0.99, 1.0, 1.0]);
  const rings = [
    { y: -0.10, r: 0.148, w: hw, sz: 0.90 },
    { y: -0.03, r: 0.163, w: hw, sz: 0.94 },
    { y: 0.05, r: 0.168, w: hw, sz: 0.94 },
    { y: 0.11, r: 0.150, w: hw, sz: 0.90 },
  ];
  const out = [['frame', core(rings, 0.94)]];
  // belt band round the whole waist
  add(out, 'hull', shell(rings, { a0: 0, a1: Math.PI * 2, y0: 0.045, y1: 0.105, nu: 20, nv: 3, relief: 1.045, thickness: 0.014, bevel: 0.006 }));
  // front skirt plate and two side skirt plates, each on its own rim
  add(out, 'hull', shell(rings, { a0: F - 0.55, a1: F + 0.55, y0: -0.155, y1: 0.05, nu: 8, nv: 7, relief: 1.06, thickness: 0.016, bevel: 0.007 }));
  one(out, 'trim', rim(rings, F - 0.55, F + 0.55, -0.155, 1.06, 0.0075));
  for (const s of [-1, 1]) {
    const c = s > 0 ? 0 : Math.PI;
    add(out, 'panel', shell(rings, { a0: c - 0.40, a1: c + 0.40, y0: -0.16, y1: 0.035, nu: 6, nv: 6, relief: 1.05, thickness: 0.015, bevel: 0.0065 }));
    one(out, 'trim', rim(rings, c - 0.40, c + 0.40, -0.16, 1.05, 0.0062));
  }
  // back skirt
  add(out, 'panel', shell(rings, { a0: B - 0.5, a1: B + 0.5, y0: -0.15, y1: 0.04, nu: 7, nv: 6, relief: 1.04, thickness: 0.014, bevel: 0.006 }));
  // hip sockets
  for (const s of [-1, 1]) one(out, 'frame', at(new THREE.CylinderGeometry(0.036, 0.040, 0.055, 10), s * 0.135, -0.075, 0, 0, 0, Math.PI / 2));
  return out;
}

export function pack(t) {
  const k = t === 'jupiter' ? 1.06 : 1;
  const pw = WEIGHTS([1, 1.0, 0.99, 0.98, 0.99, 1.0, 1.02, 1.03, 1.03, 1.02, 1.0, 1.0]);
  const rings = [
    { y: -0.14, r: 0.150 * k, w: pw, sz: 0.52 },
    { y: -0.05, r: 0.162 * k, w: pw, sz: 0.54 },
    { y: 0.06, r: 0.165 * k, w: pw, sz: 0.54 },
    { y: 0.15, r: 0.146 * k, w: pw, sz: 0.50 },
  ];
  const out = [['frame', core(rings, 0.96)]];
  // two back plates, split down the spine
  for (const s of [-1, 1]) {
    add(out, 'hull', shell(rings, { a0: B + s * 0.04, a1: B + s * 1.05, y0: -0.13, y1: 0.14, nu: 8, nv: 7, relief: 1.035, thickness: 0.015, bevel: 0.0065 }));
  }
  one(out, 'trim', seam(rings, B, -0.13, 0.14, 1.05, 0.007, 10));
  // top deck
  add(out, 'panel', shell(rings, { a0: B - 0.9, a1: B + 0.9, y0: 0.13, y1: 0.185, nu: 9, nv: 2, relief: 1.05, thickness: 0.013, bevel: 0.006 }));
  // thruster bells, with rolled lips
  for (const s of [-1, 1]) {
    one(out, 'frame', at(new THREE.CylinderGeometry(0.048, 0.056, 0.09, 12), s * 0.085, -0.175, -0.10, Math.PI / 2, 0, 0));
    one(out, 'trim', at(new THREE.TorusGeometry(0.052, 0.007, 6, 16), s * 0.085, -0.175, -0.145, Math.PI / 2, 0, 0));
    one(out, 'glow', at(slab(0.05, 0.05, { thickness: 0.006, bevel: 0.003 }), s * 0.085, -0.175, -0.148));
  }
  if (t === 'apollo') for (const s of [-1, 1]) one(out, 'trim', at(slab(0.03, 0.28, { thickness: 0.010, bevel: 0.004 }), s * 0.17, 0.05, -0.15, 0, 0, s * 0.35));
  return out;
}

// ---- the pauldron -----------------------------------------------------------
export function shoulder() {
  const lame = (t0, t1, R0, flare, Wd, psi) => (u, v) => {
    const th = t0 + (t1 - t0) * u;
    const R = R0 + flare * Math.pow(u, 1.7);
    const ps = (v * 2 - 1) * psi;
    const rad = R - (1 - Math.cos(ps)) * Wd * 0.55;
    return new THREE.Vector3(Math.sin(th) * rad, Math.cos(th) * rad, Math.sin(ps) * Wd);
  };
  const LAMES = [
    { t0: 0.04, t1: 0.80, R: 0.150, flare: 0.040, W: 0.104, psi: 0.98 },
    { t0: 0.68, t1: 1.28, R: 0.152, flare: 0.044, W: 0.108, psi: 1.00 },
    { t0: 1.16, t1: 1.74, R: 0.155, flare: 0.048, W: 0.111, psi: 1.02 },
  ];
  const out = [];
  for (const g of plate_of(lame(0.0, 1.80, 0.134, 0.006, 0.096, 1.06), 16, 9, { thickness: 0.007, bevel: 0.0035 })) out.push(['frame', g]);
  for (const L of LAMES) {
    for (const g of plate_of(lame(L.t0, L.t1, L.R, L.flare, L.W, L.psi), 14, 8, { thickness: 0.013, bevel: 0.008 })) out.push(['hull', g]);
  }
  const lastF = lame(LAMES[2].t0, LAMES[2].t1, LAMES[2].R, LAMES[2].flare, LAMES[2].W, LAMES[2].psi);
  out.push(['trim', roll((s) => lastF(1, s), 16, 0.0095, 8)]);
  const topF = lame(LAMES[0].t0, LAMES[0].t1, LAMES[0].R, LAMES[0].flare, LAMES[0].W, LAMES[0].psi);
  out.push(['trim', roll((s) => topF(0.02 + 0.96 * s, 0.5), 12, 0.0062, 6)]);
  for (const L of LAMES) {
    const f = lame(L.t0, L.t1, L.R, L.flare, L.W, L.psi);
    for (const v of [0.16, 0.5, 0.84]) {
      const p = f(0.10, v);
      const n = p.clone().normalize();
      out.push(['frame', orient(new THREE.CylinderGeometry(0.0048, 0.0060, 0.007, 6), p.clone().addScaledVector(n, 0.0015), n)]);
    }
  }
  return out;
}

// ---- limbs ------------------------------------------------------------------
export function upperarm() {
  const w = WEIGHTS([1, 1.03, 1.08, 1.12, 1.08, 1.03, 0.98, 0.96, 0.96, 0.98, 1.02, 1.05]);
  const rings = [
    { y: -0.17, r: 0.062, w },
    { y: -0.09, r: 0.074, w },
    { y: 0.02, r: 0.083, w },
    { y: 0.12, r: 0.078, w },
    { y: 0.17, r: 0.066, w },
  ];
  const out = sleeve(rings, { span: 0.98, bot: -0.165, top: 0.155, relief: 1.04, flare: 0.026, rim: 0.0062, bolts: [0.3, 0.7] });
  add(out, 'panel', shell(rings, { a0: F - 0.45, a1: F + 0.45, y0: -0.12, y1: 0.02, nu: 5, nv: 4, relief: 1.075, thickness: 0.010, bevel: 0.004 }));
  one(out, 'frame', at(new THREE.CylinderGeometry(0.052, 0.056, 0.06, 10), 0, -0.185, 0));
  return out;
}

export function forearm() {
  const w = WEIGHTS([1.02, 1.06, 1.12, 1.20, 1.12, 1.06, 0.98, 0.95, 0.95, 0.98, 1.02, 1.05]);
  const rings = [
    { y: -0.15, r: 0.068, w },
    { y: -0.09, r: 0.077, w },
    { y: 0.00, r: 0.086, w },
    { y: 0.09, r: 0.095, w },
    { y: 0.15, r: 0.101, w },
  ];
  const out = sleeve(rings, { span: 1.02, bot: -0.145, top: 0.135, relief: 1.04, flare: 0.03, rim: 0.007, bolts: [0.3, 0.7] });
  one(out, 'glow', shell(rings, { a0: F - 0.11, a1: F + 0.11, y0: -0.14, y1: 0.125, nu: 3, nv: 6, relief: 1.085, thickness: 0.006, bevel: 0.0025 }));
  one(out, 'hull', shell(rings, { a0: 0.45, a1: 1.05, y0: -0.13, y1: 0.05, nu: 6, nv: 5, relief: 1.05, thickness: 0.012, bevel: 0.005 }));
  one(out, 'frame', at(new THREE.CylinderGeometry(0.058, 0.062, 0.05, 10), 0, -0.165, 0));
  return out;
}

export function hand() {
  const w = WEIGHTS([1, 1.02, 1.04, 1.05, 1.04, 1.02, 1, 0.99, 0.99, 1, 1.01, 1.01]);
  const rings = [
    { y: -0.070, r: 0.055, w, sz: 0.94 },
    { y: -0.020, r: 0.064, w, sz: 0.97 },
    { y: 0.030, r: 0.066, w, sz: 0.97 },
    { y: 0.070, r: 0.052, w, sz: 0.92 },
  ];
  const out = [['frame', core(rings, 0.96)]];
  // back-of-hand guard, knuckle plate and a strap
  add(out, 'hull', shell(rings, { a0: F - 0.7, a1: F + 0.7, y0: -0.055, y1: 0.065, nu: 8, nv: 6, relief: 1.05, thickness: 0.013, bevel: 0.006 }));
  one(out, 'hull', at(slab(0.095, 0.042, { thickness: 0.014, bevel: 0.006 }), 0, 0.068, 0.0, -0.1, 0, 0));
  one(out, 'trim', at(new THREE.TorusGeometry(0.062, 0.007, 6, 14), 0, -0.048, 0, Math.PI / 2, 0, 0));
  one(out, 'trim', rim(rings, F - 0.7, F + 0.7, -0.055, 1.05, 0.005));
  return out;
}

export function thigh() {
  const w = WEIGHTS([1, 1.03, 1.07, 1.10, 1.07, 1.03, 0.98, 0.96, 0.96, 1.0, 1.02, 1.02]);
  const rings = [
    { y: -0.18, r: 0.086, w },
    { y: -0.10, r: 0.096, w },
    { y: 0.00, r: 0.101, w },
    { y: 0.10, r: 0.097, w },
    { y: 0.18, r: 0.088, w },
  ];
  const out = sleeve(rings, { span: 1.05, bot: -0.17, top: 0.17, relief: 1.035, flare: 0.024, rim: 0.007, bolts: [0.3, 0.7] });
  // outer thigh plate, hung over the sleeve on its own rim
  add(out, 'panel', shell(rings, { a0: -0.52, a1: 0.52, y0: -0.10, y1: 0.15, nu: 7, nv: 6, relief: 1.075, thickness: 0.015, bevel: 0.0065 }));
  one(out, 'trim', rim(rings, -0.52, 0.52, -0.10, 1.075, 0.0065));
  one(out, 'frame', at(new THREE.CylinderGeometry(0.05, 0.056, 0.06, 10), 0, -0.19, 0));
  return out;
}

export function shin() {
  const w = WEIGHTS([1.02, 1.05, 1.10, 1.16, 1.10, 1.05, 0.97, 0.94, 0.94, 0.97, 1.0, 1.02]);
  const rings = [
    { y: -0.16, r: 0.070, w },
    { y: -0.08, r: 0.086, w },
    { y: 0.02, r: 0.091, w },
    { y: 0.10, r: 0.083, w },
    { y: 0.16, r: 0.075, w },
  ];
  const out = sleeve(rings, { span: 1.05, bot: -0.145, top: 0.15, relief: 1.04, flare: 0.028, rim: 0.0068, bolts: [0.32, 0.68] });
  // knee plate riding proud at the top
  add(out, 'panel', shell(rings, { a0: F - 0.62, a1: F + 0.62, y0: 0.075, y1: 0.165, nu: 8, nv: 4, relief: 1.09, thickness: 0.016, bevel: 0.007 }));
  one(out, 'trim', rim(rings, F - 0.62, F + 0.62, 0.075, 1.09, 0.007));
  one(out, 'frame', at(new THREE.CylinderGeometry(0.056, 0.06, 0.06, 10), 0, -0.165, 0));
  return out;
}

export function foot() {
  const w = WEIGHTS([1, 1.02, 1.03, 1.04, 1.03, 1.02, 1, 0.99, 0.99, 1, 1.01, 1.01]);
  const rings = [
    { y: -0.048, r: 0.124, w, sz: 1.06, bz: 0.022 },
    { y: 0.002, r: 0.133, w, sz: 1.02, bz: 0.020 },
    { y: 0.048, r: 0.110, w, sz: 0.90, bz: 0.006 },
    { y: 0.078, r: 0.080, w, sz: 0.74, bz: -0.008 },
  ];
  const out = [['frame', loft(rings.map((r) => ({ ...r, r: r.r * 0.90, y: r.y - 0.004 })))]];
  // instep plate and toe cap, each with its own rolled lip
  add(out, 'hull', shell(rings, { a0: F - 0.85, a1: F + 0.85, y0: -0.02, y1: 0.075, nu: 10, nv: 5, relief: 1.04, thickness: 0.015, bevel: 0.007 }));
  add(out, 'hull', shell(rings, { a0: F - 0.9, a1: F + 0.9, y0: -0.055, y1: 0.0, nu: 10, nv: 3, relief: 1.07, thickness: 0.015, bevel: 0.007 }));
  one(out, 'trim', rim(rings, F - 0.9, F + 0.9, -0.055, 1.07, 0.0075));
  // heel block and ankle collar
  one(out, 'frame', at(slab(0.085, 0.055, { thickness: 0.03, bevel: 0.008 }), 0, 0.045, -0.085));
  one(out, 'trim', at(new THREE.CylinderGeometry(0.062, 0.062, 0.016, 12), 0, 0.082, -0.006));
  // toe cleat
  one(out, 'panel', at(slab(0.16, 0.012, { thickness: 0.012, bevel: 0.004 }), 0, -0.055, 0.075));
  return out;
}

export const PIECES = { helmet, gorget, chest, abdomen, hips, pack, shoulder, upperarm, forearm, hand, thigh, shin, foot };
