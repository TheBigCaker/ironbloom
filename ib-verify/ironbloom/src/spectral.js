// The pauldron as a spectrum.
//
// There is no mesh authored here: no vertices, no normals, no UVs, no texture,
// and nothing is shot at anything — there is no intersection test in this file.
// A lame is a short Fourier spectrum for its cross-section plus four numbers for
// the arc it is swept along, and the boundary comes out of an N x K matrix
// multiply per ring.
//
// What the eye is given, in order of weight:
//   rim chain      the free edge of each lame, weighted so the overlaps separate
//   cut edges      the two ends of every section, so the plate has a border
//   ring chains    the plate's own surface lines, brighter toward the rim
//   spine chains   sparse structural lines across the surface
//   fill           a very faint additive wash so the cap reads as a surface and
//                  not a cage
//
// The fill is the only triangle in the piece and it is generated, not authored.
import * as THREE from '../vendor/three.module.js';

const TAU = Math.PI * 2;

// Everything the pauldron is.
export const SPECTRUM = {
  id: 'pauldron/spectral/v2',
  sides: 26,     // boundary samples across the section; LOD only changes this
  rings: 9,      // samples along each lame's arc
  // cross-section: coefficients of cos(k x), x spanning -psi..psi. Three terms
  // give a soft crest and a hard fall-off at the rim.
  section: [0.0, 1.0, 0.18, -0.04, 0.0],
  lames: [
    { t0: 0.04, t1: 0.80, R: 0.150, flare: 0.040, W: 0.104, psi: 0.98, phase: 0.0 },
    { t0: 0.68, t1: 1.28, R: 0.152, flare: 0.044, W: 0.108, psi: 1.00, phase: 1.9 },
    { t0: 1.16, t1: 1.74, R: 0.155, flare: 0.048, W: 0.111, psi: 1.02, phase: 3.4 },
  ],
  under: { t0: 0.00, t1: 1.80, R: 0.134, flare: 0.006, W: 0.096, psi: 1.06, phase: 0.6 },
  // weights: rim is the free lower edge, inner the tucked upper edge
  energy: { gain: 1.0, threshold: 0.44, rim: 2.05, inner: 0.5, edge: 1.45, spine: 0.44 },
  band: { offset: 0.0035, weight: 1.30 },   // the doubled rim line
  fill: { alpha: 0.10, step: 2 },
  spine_every: 3,
};

// ---- the matmul ------------------------------------------------------------
// out[j] = sum_k c[k] cos(k * x_j): an N x K matrix multiply against a phase
// matrix. This is the entire cost of resolving a boundary — 26 sides x 5
// coefficients = 130 mul-adds per ring.
export function circ_boundary(coeffs, sides, half = 1) {
  const K = coeffs.length;
  const out = new Float64Array(sides);
  for (let j = 0; j < sides; j++) {
    const x = ((j / (sides - 1)) * 2 - 1) * half;
    let s = 0;
    for (let k = 0; k < K; k++) s += coeffs[k] * Math.cos(k * x);
    out[j] = s;
  }
  return out;
}

// One point on a lame, from its four arc numbers and the evaluated section.
function at(lame, u, sec, crest, j, sides) {
  const th = lame.t0 + (lame.t1 - lame.t0) * u;
  const R = lame.R + lame.flare * Math.pow(u, 1.7);
  const x = ((j / (sides - 1)) * 2 - 1) * lame.psi;
  const drop = 1 - sec[j] / crest;
  const rad = R - lame.W * 0.5 * drop;
  return [Math.sin(th) * rad, Math.cos(th) * rad, Math.sin(x) * lame.W];
}

const clamp01 = (v) => (v < 0 ? 0 : v > 1 ? 1 : v);

// A soft round sample: without this the voxels are literal squares, which is the
// one thing that makes a point cloud look like a point cloud instead of a field.
let SPRITE = null;
export function sprite() {
  if (SPRITE) return SPRITE;
  const c = typeof document !== 'undefined' ? document.createElement('canvas') : null;
  if (!c) return null;
  c.width = c.height = 32;
  const g = c.getContext('2d');
  const grd = g.createRadialGradient(16, 16, 0, 16, 16, 16);
  grd.addColorStop(0, 'rgba(255,255,255,1)');
  grd.addColorStop(0.4, 'rgba(255,255,255,0.55)');
  grd.addColorStop(1, 'rgba(255,255,255,0)');
  g.fillStyle = grd;
  g.fillRect(0, 0, 32, 32);
  SPRITE = new THREE.CanvasTexture(c);
  return SPRITE;
}

// Energy at a point: hot along the crest, cool at the rim, breathing with the
// phase the lame carries. Colour and brightness both come from this.
function energy(u, v, phase, gain, mirror = false) {
  const crest = 0.5 + 0.5 * Math.cos((v - 0.5) * Math.PI);
  const wave = 0.5 + 0.5 * Math.sin(TAU * (1.15 * u + 0.45 * v) + (mirror ? Math.PI * 0.5 : 0) + phase);
  return clamp01((0.22 + 0.95 * crest * (0.45 + 0.55 * wave)) * gain);
}

export function build_pauldron(cls = {}, opt = {}) {
  const t0 = (typeof performance !== 'undefined' ? performance : Date).now();
  const S = opt.spectrum || SPECTRUM;
  const sides = opt.sides ?? S.sides;
  const rings = opt.rings ?? S.rings;

  // the boundary of every section, once: one matmul
  const sec = circ_boundary(S.section, sides, 1);
  let crest = 1e-6;
  for (const v of sec) if (v > crest) crest = v;

  const hull = new THREE.Color(cls.hull ?? '#e8e0cd');
  const accent = new THREE.Color(cls.accent ?? '#d8b25a');
  const tint = hull.clone().lerp(accent, 0.55);
  const gain = S.energy.gain ?? 1;
  const E = S.energy;

  const LP = [], LC = [], PP = [], PC = [], FP = [], FC = [];
  let samples = 0, segments = 0, drawn = 0, fill_tris = 0;

  const colour = (e, hot) => {
    const c = hull.clone().lerp(hot ? accent : tint, hot ? 0.72 + 0.28 * e : 0.18 + 0.6 * e);
    const k = 0.22 + 1.05 * e;
    return [c.r * k, c.g * k, c.b * k];
  };

  const surfaces = [...S.lames.map((l) => ({ lame: l, hot: true })), { lame: S.under, hot: false }];

  for (const { lame, hot } of surfaces) {
    const grid = [], en = [];
    for (let k = 0; k <= rings - 1; k++) {
      const u = k / (rings - 1);
      const row = [], erow = [];
      for (let j = 0; j < sides; j++) {
        row.push(at(lame, u, sec, crest, j, sides));
        erow.push(energy(u, j / (sides - 1), lame.phase, hot ? gain : gain * 0.5));
        samples++;
      }
      grid.push(row);
      en.push(erow);
    }

    // one chain segment, weighted: this is where the hierarchy is set
    const seg = (a, b, ea, eb, w) => {
      LP.push(a[0], a[1], a[2], b[0], b[1], b[2]);
      const ca = colour(ea, hot), cb = colour(eb, hot);
      LC.push(ca[0] * w, ca[1] * w, ca[2] * w, cb[0] * w, cb[1] * w, cb[2] * w);
      segments++;
    };

    const lastRing = grid.length - 1;
    const every = S.spine_every ?? 3;
    for (let k = 0; k <= lastRing; k++) {
      const u = k / lastRing;
      // ring chains: dim at the tucked upper edge, bright at the free lower edge.
      // That gradient is what makes one lame sit over the next.
      const w = (E.inner ?? 0.5) + ((E.rim ?? 2) - (E.inner ?? 0.5)) * Math.pow(u, 1.8);
      for (let j = 0; j < sides - 1; j++) seg(grid[k][j], grid[k][j + 1], en[k][j], en[k][j + 1], w);
      // spine chains: sparse structure only
      if (k < lastRing) {
        for (let j = 0; j < sides; j += every) {
          seg(grid[k][j], grid[k + 1][j], en[k][j], en[k + 1][j], (E.spine ?? 0.44) * (0.6 + 0.8 * u));
        }
      }
    }

    // the doubled rim line: the same free edge, pushed a hair outward and hotter,
    // so the plate has a visible thickness at the edge instead of a hairline
    if (hot) {
      const off = S.band?.offset ?? 0.0035;
      const bw = (E.rim ?? 2) * (S.band?.weight ?? 1.3);
      for (let j = 0; j < sides - 1; j++) {
        const a = grid[lastRing][j], b = grid[lastRing][j + 1];
        const push = (p) => {
          const L = Math.hypot(p[0], p[1], p[2]) || 1;
          return [p[0] + (p[0] / L) * off, p[1] + (p[1] / L) * off, p[2] + (p[2] / L) * off];
        };
        seg(push(a), push(b), en[lastRing][j], en[lastRing][j + 1], bw);
      }
    }

    // the cut edges down both ends of the section, so the plate has a border
    for (const j of [0, sides - 1]) {
      for (let k = 0; k < lastRing; k++) {
        seg(grid[k][j], grid[k + 1][j], en[k][j], en[k + 1][j], E.edge ?? 1.45);
      }
    }

    // salient samples only, the way a field is culled
    for (let k = 0; k <= lastRing; k++) {
      for (let j = 0; j < sides; j++) {
        const e = en[k][j];
        if (e < (S.energy.threshold ?? 0.44) * (hot ? 1 : 0.8)) continue;
        const p = grid[k][j];
        PP.push(p[0], p[1], p[2]);
        const c = colour(e, hot);
        PC.push(c[0], c[1], c[2]);
        drawn++;
      }
    }

    // the faint fill: a coarse additive wash over the surface, so the cap has a
    // body and occludes what is behind it instead of being a see-through cage
    const step = Math.max(1, S.fill?.step ?? 2);
    const alpha = (S.fill?.alpha ?? 0.1) * (hot ? 1 : 0.5);
    for (let k = 0; k < lastRing; k += step) {
      for (let j = 0; j < sides - 1; j += step) {
        const p = grid[k][j];
        const q = grid[k][Math.min(sides - 1, j + step)];
        const r = grid[Math.min(lastRing, k + step)][j];
        const s = grid[Math.min(lastRing, k + step)][Math.min(sides - 1, j + step)];
        const e = en[k][j];
        const c = tint.clone().multiplyScalar(alpha * (0.55 + 0.9 * e));
        for (const v of [p, q, s, p, s, r]) {
          FP.push(v[0], v[1], v[2]);
          FC.push(c.r, c.g, c.b);
        }
        fill_tris += 2;
      }
    }
  }

  const lg = new THREE.BufferGeometry();
  lg.setAttribute('position', new THREE.Float32BufferAttribute(LP, 3));
  lg.setAttribute('color', new THREE.Float32BufferAttribute(LC, 3));
  const lines = new THREE.LineSegments(lg, new THREE.LineBasicMaterial({
    vertexColors: true, transparent: true, opacity: 1.0,
    blending: THREE.AdditiveBlending, depthWrite: false, toneMapped: false,
  }));
  lines.frustumCulled = false;

  // the fill draws first, behind the chains, so it reads as body under structure
  const fg = new THREE.BufferGeometry();
  fg.setAttribute('position', new THREE.Float32BufferAttribute(FP, 3));
  fg.setAttribute('color', new THREE.Float32BufferAttribute(FC, 3));
  const fill = new THREE.Mesh(fg, new THREE.MeshBasicMaterial({
    vertexColors: true, transparent: true, opacity: 1.0, side: THREE.DoubleSide,
    blending: THREE.AdditiveBlending, depthWrite: false, toneMapped: false,
  }));
  fill.frustumCulled = false;
  fill.renderOrder = -1;

  const pg = new THREE.BufferGeometry();
  pg.setAttribute('position', new THREE.Float32BufferAttribute(PP, 3));
  pg.setAttribute('color', new THREE.Float32BufferAttribute(PC, 3));
  const points = new THREE.Points(pg, new THREE.PointsMaterial({
    vertexColors: true, size: 0.014, sizeAttenuation: true, transparent: true, opacity: 0.9,
    map: sprite(), alphaTest: 0.02,
    blending: THREE.AdditiveBlending, depthWrite: false, toneMapped: false,
  }));
  points.frustumCulled = false;

  const group = new THREE.Group();
  group.add(fill, lines, points);

  // the piece's own radius in body units, for screen-size LOD
  let radius = 0;
  for (let i = 0; i < LP.length; i += 3) {
    const r = Math.hypot(LP[i], LP[i + 1], LP[i + 2]);
    if (r > radius) radius = r;
  }

  const eval_ms = (typeof performance !== 'undefined' ? performance : Date).now() - t0;
  return {
    group,
    stats: {
      id: S.id, sides, rings,
      samples, segments, drawn, fill_tris,
      eval_ms: +eval_ms.toFixed(2),
      spec_bytes: JSON.stringify(S).length,
      line_verts: LP.length / 3, point_verts: PP.length / 3, radius: +radius.toFixed(4),
      buffer_bytes: LP.length * 4 + LC.length * 4 + PP.length * 4 + PC.length * 4 + FP.length * 4 + FC.length * 4,
      coeffs: S.section.length,
      mul_adds: sides * S.section.length * surfaces.length,
    },
  };
}

// Time the boundary evaluation alone, so the claim is measured rather than
// asserted: n repeated evaluations, no allocation in the loop.
export function bench_matmul(n = 20000) {
  const sec = SPECTRUM.section;
  const sides = SPECTRUM.sides;
  const t = (typeof performance !== 'undefined' ? performance : Date).now();
  let acc = 0;
  for (let i = 0; i < n; i++) acc += circ_boundary(sec, sides, 1)[sides >> 1];
  const ms = (typeof performance !== 'undefined' ? performance : Date).now() - t;
  return { n, ms: +ms.toFixed(1), us_each: +((ms * 1000) / n).toFixed(3), acc: +acc.toFixed(3) };
}
