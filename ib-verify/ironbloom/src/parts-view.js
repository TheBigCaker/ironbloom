// THE TABLE, DRAWN.
//
// The pauldron's point pass (spectral.js) is this project's GL_POINTS renderer: a
// round sprite, additive, no depth write. This feeds the part table through that
// same pass — one point per sampled vertex of each part's own shape — so the
// geometry the ledger weighs is something to look at instead of a number to trust.
//
// The bellies keep their two sides in two colours (a pair that shared one body
// would draw as one column). Everything else is coloured by kind, because the
// question those parts answer is *where*: a groin node is a green point cluster
// below the pelvis, a mediastinal one is the same green at the sternum, and no
// amount of arithmetic in the table substitutes for seeing which is which.
import * as THREE from '../vendor/three.module.js';
import { sprite } from './spectral.js';

// A belly's laterality, read off its id: body's left is +Z.
export const SIDE_COLOR = {
  l: [1.00, 0.70, 0.26],   // +Z
  r: [0.30, 0.62, 1.00],   // −Z
  m: [0.78, 0.80, 0.76],   // on the midline
};

// One colour per kernel kind. Bones are the pale scaffold, organs the magenta
// chambers, lymph the green return path: three colours that stay distinguishable
// where additive blending piles them on top of each other.
export const KIND_COLOR = {
  bone: [0.92, 0.90, 0.84],
  organ: [0.90, 0.36, 0.72],
  lymph_node: [0.35, 1.00, 0.50],
  lymph_vessel: [0.18, 0.62, 0.38],
};

// Kinds this pass draws. Fascia, nerve, vein and skin are in the table but not
// here: a skin point cloud covers everything it is supposed to reveal.
export const DRAWN_KINDS = ['bone', 'organ', 'lymph_node', 'lymph_vessel', 'muscle'];

// Samples per shape: enough for a face to read as a face at body scale, and small
// enough that the whole table is one buffer.
const DENSITY = {
  bone: { stations: 8, ring: 12, lattice: 5 },
  organ: { stations: 7, ring: 10, lattice: 4 },
  lymph_node: { stations: 3, ring: 4, lattice: 3 },
  lymph_vessel: { stations: 6, ring: 5, lattice: 3 },
  muscle: { stations: 9, ring: 10, lattice: 4 },
};

// k(u), the belly's own taper: the profile spindle_geo draws, so the points lie on
// the surface the overlay shows rather than on a cylinder round the axis.
const taper = (u) => Math.pow(Math.sin(Math.PI * (0.08 + 0.84 * u)), 0.62);

const PI = Math.PI;

// a unit frame across an axis
function axis_frame(dx, dy, dz) {
  const L = Math.hypot(dx, dy, dz) || 1e-6;
  const d = [dx / L, dy / L, dz / L];
  const h = Math.abs(d[1]) < 0.9 ? [0, 1, 0] : [1, 0, 0];
  const e1 = [d[1] * h[2] - d[2] * h[1], d[2] * h[0] - d[0] * h[2], d[0] * h[1] - d[1] * h[0]];
  const n = Math.hypot(e1[0], e1[1], e1[2]) || 1;
  for (let k = 0; k < 3; k++) e1[k] /= n;
  const e2 = [d[1] * e1[2] - d[2] * e1[1], d[2] * e1[0] - d[0] * e1[2], d[0] * e1[1] - d[1] * e1[0]];
  return [d, e1, e2];
}

// a tube from a to b, radius given per station
function tube(a, b, rad, stations, ring, emit) {
  const [, e1, e2] = axis_frame(b[0] - a[0], b[1] - a[1], b[2] - a[2]);
  const dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
  for (let i = 0; i < stations; i++) {
    const u = (i + 0.5) / stations;
    const r = rad(u);
    const cx = a[0] + dx * u, cy = a[1] + dy * u, cz = a[2] + dz * u;
    for (let j = 0; j < ring; j++) {
      const t = (j / ring) * PI * 2;
      const rr = r * Math.cos(t), ss = r * Math.sin(t);
      emit([
        cx + e1[0] * rr + e2[0] * ss,
        cy + e1[1] * rr + e2[1] * ss,
        cz + e1[2] * rr + e2[2] * ss,
      ]);
    }
  }
}

// every shape the table has, sampled on its own surface in sim metres
function sample(shape, dens, emit) {
  switch (shape.type) {
    case 'spindle':
      tube(shape.a, shape.b, (u) => shape.r * taper(u), dens.stations, dens.ring, emit);
      return;
    case 'capsule':
      tube(shape.a, shape.b, () => shape.r, dens.stations, dens.ring, emit);
      return;
    case 'chain': {
      const P = shape.points;
      let L = 0;
      for (let i = 1; i < P.length; i++) L += Math.hypot(P[i][0] - P[i - 1][0], P[i][1] - P[i - 1][1], P[i][2] - P[i - 1][2]);
      for (let i = 1; i < P.length; i++) {
        const a = P[i - 1], b = P[i];
        const seg = Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]);
        const n = Math.max(2, Math.round((dens.stations * seg) / (L || 1)));
        const R1 = shape.radii ? shape.radii[i - 1] : shape.r;
        const R2 = shape.radii ? shape.radii[i] : shape.r;
        tube(a, b, (u) => R1 + (R2 - R1) * u, n, dens.ring, emit);
      }
      return;
    }
    case 'ellipsoid': {
      const r = Array.isArray(shape.r) ? shape.r : [shape.r, shape.r, shape.r];
      const ax = shape.axes;
      const c = shape.c;
      for (let i = 0; i < dens.stations; i++) {
        const th = -PI / 2 + (PI * (i + 0.5)) / dens.stations;
        const y = Math.sin(th), rr = Math.cos(th);
        for (let j = 0; j < dens.ring; j++) {
          const ph = (2 * PI * j) / dens.ring;
          const x = rr * Math.cos(ph), z = rr * Math.sin(ph);
          if (ax) {
            emit([
              c[0] + ax[0][0] * x * r[0] + ax[1][0] * y * r[1] + ax[2][0] * z * r[2],
              c[1] + ax[0][1] * x * r[0] + ax[1][1] * y * r[1] + ax[2][1] * z * r[2],
              c[2] + ax[0][2] * x * r[0] + ax[1][2] * y * r[1] + ax[2][2] * z * r[2],
            ]);
          } else {
            emit([c[0] + x * r[0], c[1] + y * r[1], c[2] + z * r[2]]);
          }
        }
      }
      return;
    }
    case 'sheet': {
      const g = shape.grid;
      if (g.length === 4) {
        const n = dens.lattice;
        for (let i = 0; i < n; i++) {
          const u = (i + 0.5) / n;
          for (let j = 0; j < n; j++) {
            const v = (j + 0.5) / n;
            const w0 = (1 - u) * (1 - v), w1 = u * (1 - v), w2 = u * v, w3 = (1 - u) * v;
            emit([
              g[0][0] * w0 + g[1][0] * w1 + g[2][0] * w2 + g[3][0] * w3,
              g[0][1] * w0 + g[1][1] * w1 + g[2][1] * w2 + g[3][1] * w3,
              g[0][2] * w0 + g[1][2] * w1 + g[2][2] * w2 + g[3][2] * w3,
            ]);
          }
        }
      } else {
        for (const q of g) emit(q);
      }
      return;
    }
    default:
      throw new Error(`parts-view.js: no sampler for shape '${shape.type}'`);
  }
}

export function part_points(parts, opt = {}) {
  const VIS = opt.VIS ?? 1;
  const kinds = opt.kinds || DRAWN_KINDS;
  const P = [], C = [];
  const mid = new Map();          // base id -> [midpoint, side]
  const points_by_kind = {}, parts_by_kind = {};
  const lymph = {};
  let bellies = 0;

  for (const part of parts) {
    if (!kinds.includes(part.kind)) continue;
    const s = part.shape;
    if (!s) continue;
    const side = part.kind === 'muscle'
      ? (part.id.endsWith('_l') ? 'l' : part.id.endsWith('_r') ? 'r' : 'm') : null;
    const col = side ? SIDE_COLOR[side] : KIND_COLOR[part.kind];
    if (!col) continue;
    const dens = DENSITY[part.kind];
    const n0 = P.length;
    let ylo = Infinity, yhi = -Infinity;
    sample(s, dens, (p) => {
      P.push(p[0] * VIS, p[1] * VIS, p[2] * VIS);
      C.push(col[0], col[1], col[2]);
      if (p[1] < ylo) ylo = p[1];
      if (p[1] > yhi) yhi = p[1];
    });
    const drawn = P.length - n0;
    if (!drawn) continue;
    points_by_kind[part.kind] = (points_by_kind[part.kind] || 0) + drawn / 3;
    parts_by_kind[part.kind] = (parts_by_kind[part.kind] || 0) + 1;
    if (part.kind === 'muscle') {
      bellies++;
      if (side !== 'm') {
        const base = part.id.slice(0, -2);
        if (!mid.has(base)) mid.set(base, {});
        mid.get(base)[side] = [(s.a[0] + s.b[0]) / 2, (s.a[1] + s.b[1]) / 2, (s.a[2] + s.b[2]) / 2];
      }
    } else if (part.kind === 'lymph_node') {
      const g = (lymph[part.group] = lymph[part.group] || { nodes: 0, y: [Infinity, -Infinity] });
      g.nodes++;
      if (ylo < g.y[0]) g.y[0] = ylo;
      if (yhi > g.y[1]) g.y[1] = yhi;
    }
  }

  // the midline itself, dim, so a pair that failed to separate would be visible
  // against it rather than hidden behind a number
  let ymin = Infinity, ymax = -Infinity;
  for (let i = 1; i < P.length; i += 3) {
    if (P[i] < ymin) ymin = P[i];
    if (P[i] > ymax) ymax = P[i];
  }
  if (opt.midline !== false && Number.isFinite(ymin)) {
    for (let y = ymin; y <= ymax + 1e-6; y += 0.02) {
      P.push(0, y, 0);
      C.push(0.30, 0.30, 0.33);
    }
  }

  let pairs = 0;
  let closest = Infinity;
  for (const [, s] of mid) {
    if (!s.l || !s.r) continue;
    pairs++;
    const d = Math.hypot(s.l[0] - s.r[0], s.l[1] - s.r[1], s.l[2] - s.r[2]);
    if (d < closest) closest = d;
  }

  const geo = new THREE.BufferGeometry();
  geo.setAttribute('position', new THREE.Float32BufferAttribute(P, 3));
  geo.setAttribute('color', new THREE.Float32BufferAttribute(C, 3));
  const points = new THREE.Points(geo, new THREE.PointsMaterial({
    vertexColors: true, size: opt.size ?? 0.012, sizeAttenuation: true,
    transparent: true, opacity: 0.85, map: sprite(), alphaTest: 0.02,
    blending: THREE.AdditiveBlending, depthWrite: false, depthTest: false,
    toneMapped: false, fog: false,
  }));
  points.name = 'part-table-points';
  points.frustumCulled = false;

  for (const g of Object.values(lymph)) g.y = g.y.map((v) => +v.toFixed(3));
  return {
    points,
    stats: {
      bellies, pairs, points: P.length / 3,
      points_by_kind, parts_by_kind, lymph,
      closest_pair_m: Number.isFinite(closest) ? +closest.toFixed(4) : null,
      extent_y: Number.isFinite(ymin) ? [+ymin.toFixed(2), +ymax.toFixed(2)] : null,
    },
  };
}
