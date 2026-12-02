// Profile algebra for the armour forge.
//
// A cross-section is one side per weight, one angle per bias. Weights are
// amplitudes of a closed loop; two profiles compose by circular convolution,
// where the phases add and the amplitudes multiply. That is the same algebra as
// the soligon arithmetic series, applied to armour: a greave is not a box, it is
// a stack of cross-sections that have been composed.
//
// Everything here is plain BufferGeometry so the GLB writer in make-armor.mjs
// can stay a hand-rolled container with no exporter.
import * as THREE from '../../ironbloom/node_modules/three/build/three.module.js';

const TAU = Math.PI * 2;

// Normalise a list of relative radii so the loop's mean radius is 1: a weight of
// 1.2 means "this side stands 20% proud of the average".
export function weights(list) {
  const mean = list.reduce((a, b) => a + b, 0) / list.length || 1;
  return list.map((x) => x / mean);
}

// Circular convolution. Phases add, amplitudes multiply; the result is
// re-normalised so composing two profiles does not inflate the piece.
export function conv(a, b) {
  const n = a.length;
  const out = new Array(n).fill(0);
  for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) out[(i + j) % n] += a[i] * b[j];
  return weights(out);
}

// Fewer sides for a lower LOD: the coarse loop is derived from the fine one, so
// the silhouette is preserved and only the facet count changes.
export function resample(a, n) {
  const m = a.length;
  if (m === n) return a.slice();
  const out = [];
  for (let i = 0; i < n; i++) {
    const t = (i / n) * m;
    const i0 = Math.floor(t) % m, i1 = (i0 + 1) % m, f = t - Math.floor(t);
    out.push(a[i0] * (1 - f) + a[i1] * f);
  }
  return out;
}

// The profile's weight at an arbitrary angle, so a patch can be swept across a
// shell and land on its surface instead of cutting a chord through it.
function w_at(w, ang) {
  const n = w.length;
  const t = ((ang / TAU) * n % n + n) % n;
  const i0 = Math.floor(t) % n, i1 = (i0 + 1) % n, f = t - Math.floor(t);
  return w[i0] * (1 - f) + w[i1] * f;
}

function ring_of(r) {
  const w = r.w;
  const n = w.length;
  const pts = [];
  for (let i = 0; i < n; i++) {
    const ang = (i / n) * TAU;
    const rr = r.r * w[i];
    pts.push([
      Math.cos(ang) * rr * (r.sx ?? 1) + (r.bx ?? 0),
      r.y,
      Math.sin(ang) * rr * (r.sz ?? 1) + (r.bz ?? 0),
    ]);
  }
  return pts;
}

// Sweep a stack of rings into a closed shell, with UVs: u runs around the loop,
// v runs up the spine. Rings are { y, r, w, sx, sz, bx, bz }.
export function loft(rings, opt = {}) {
  const rows = rings.map(ring_of);
  const pos = [];
  const uv = [];
  const push = (a, b, c, ua, ub, uc) => { pos.push(...a, ...b, ...c); uv.push(...ua, ...ub, ...uc); };

  for (let k = 0; k < rows.length - 1; k++) {
    const A = rows[k], B = rows[k + 1];
    const v0 = k / (rows.length - 1), v1 = (k + 1) / (rows.length - 1);
    for (let i = 0; i < A.length; i++) {
      const j = (i + 1) % A.length;
      const u0 = i / A.length, u1 = (i + 1) / A.length;
      push(A[i], B[j], A[j], [u0, v0], [u1, v1], [u1, v0]);
      push(A[i], B[i], B[j], [u0, v0], [u0, v1], [u1, v1]);
    }
  }

  // caps: a fan to the ring's own centre, so a piece is a solid, not a tube
  if (opt.cap_lo !== false) {
    const A = rows[0];
    const c = centroid(A);
    for (let i = 0; i < A.length; i++) {
      const j = (i + 1) % A.length;
      push(c, A[i], A[j], [0.5, 0.5], [0, 0], [1, 0]);
    }
  }
  if (opt.cap_hi !== false) {
    const A = rows[rows.length - 1];
    const c = centroid(A);
    for (let i = 0; i < A.length; i++) {
      const j = (i + 1) % A.length;
      push(c, A[j], A[i], [0.5, 0.5], [1, 1], [0, 1]);
    }
  }

  const g = new THREE.BufferGeometry();
  g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
  g.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2));
  g.computeVertexNormals();
  return g;
}

// A curved inlay: a slab swept across an angular window of the same shell, so it
// hugs the surface instead of floating on it. Outer face sits `relief` proud of
// the shell radius; the inner face and the four side walls are buried inside it,
// which is what makes an inlay read as cut into the plate rather than glued on.
export function patch(rings, opt = {}) {
  const sides = opt.sides ?? 6;
  const centre = opt.centre ?? 0;
  const half = opt.half ?? 0.6;
  const relief = opt.relief ?? 1.02;
  const thick = opt.thickness ?? 0.016;
  const a0 = centre - half, a1 = centre + half;

  const arc = (ring, scale) => {
    const out = [];
    for (let i = 0; i <= sides; i++) {
      const a = a0 + (a1 - a0) * (i / sides);
      const rr = ring.r * w_at(ring.w, a) * scale;
      out.push([
        Math.cos(a) * rr * (ring.sx ?? 1) + (ring.bx ?? 0),
        ring.y,
        Math.sin(a) * rr * (ring.sz ?? 1) + (ring.bz ?? 0),
      ]);
    }
    return out;
  };

  const outer = rings.map((r) => arc(r, relief));
  const inner = rings.map((r) => arc(r, relief - thick / Math.max(1e-4, r_r(rings))));
  const pos = [];
  const uv = [];
  const push = (a, b, c, ua, ub, uc) => { pos.push(...a, ...b, ...c); uv.push(...ua, ...ub, ...uc); };
  const R = rings.length;

  // outer and inner faces
  for (let k = 0; k < R - 1; k++) {
    const v0 = k / (R - 1), v1 = (k + 1) / (R - 1);
    for (let i = 0; i < sides; i++) {
      const u0 = i / sides, u1 = (i + 1) / sides;
      push(outer[k][i], outer[k + 1][i + 1], outer[k][i + 1], [u0, v0], [u1, v1], [u1, v0]);
      push(outer[k][i], outer[k + 1][i], outer[k + 1][i + 1], [u0, v0], [u0, v1], [u1, v1]);
      push(inner[k][i], inner[k][i + 1], inner[k + 1][i + 1], [u0, v0], [u1, v0], [u1, v1]);
      push(inner[k][i], inner[k + 1][i + 1], inner[k + 1][i], [u0, v0], [u1, v1], [u0, v1]);
    }
  }
  // side walls along the arc ends
  for (let k = 0; k < R - 1; k++) {
    for (const i of [0, sides]) {
      const u = i / sides;
      push(outer[k][i], outer[k + 1][i], inner[k + 1][i], [u, 0], [u, 1], [u, 1]);
      push(outer[k][i], inner[k + 1][i], inner[k][i], [u, 0], [u, 1], [u, 0]);
    }
  }
  // end caps along the span
  for (const k of [0, R - 1]) {
    for (let i = 0; i < sides; i++) {
      const u0 = i / sides, u1 = (i + 1) / sides;
      push(outer[k][i], outer[k][i + 1], inner[k][i + 1], [u0, k], [u1, k], [u1, k]);
      push(outer[k][i], inner[k][i + 1], inner[k][i], [u0, k], [u1, k], [u0, k]);
    }
  }

  const g = new THREE.BufferGeometry();
  g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
  g.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2));
  g.computeVertexNormals();
  return g;
}

function r_r(rings) {
  return rings.reduce((a, r) => a + r.r, 0) / rings.length;
}

function centroid(pts) {
  let x = 0, y = 0, z = 0;
  for (const p of pts) { x += p[0]; y += p[1]; z += p[2]; }
  return [x / pts.length, y / pts.length, z / pts.length];
}

// A rounded solid: rings generated from a half-cosine height profile.
export function bulb(r, h, n = 12, rows = 5, taper = 0.55) {
  const w = new Array(n).fill(1);
  const rings = [];
  for (let k = 0; k < rows; k++) {
    const t = k / (rows - 1);
    const y = -h / 2 + h * t;
    const rr = r * (taper + (1 - taper) * Math.sin(Math.PI * (0.12 + 0.76 * t)));
    rings.push({ y, r: rr, w });
  }
  return loft(rings);
}

// Box-projected UVs for anything that was not swept (extrusions, tubes, cones).
export function project_uv(geo) {
  const P = geo.attributes.position;
  const N = geo.attributes.normal;
  const uv = new Float32Array(P.count * 2);
  const k = 2.2;
  for (let i = 0; i < P.count; i++) {
    const x = P.getX(i), y = P.getY(i), z = P.getZ(i);
    const ax = Math.abs(N ? N.getX(i) : 0), ay = Math.abs(N ? N.getY(i) : 1), az = Math.abs(N ? N.getZ(i) : 0);
    if (ay >= ax && ay >= az) { uv[i * 2] = (x + z) * k; uv[i * 2 + 1] = x * k; }
    else if (ax >= az) { uv[i * 2] = z * k; uv[i * 2 + 1] = y * k; }
    else { uv[i * 2] = x * k; uv[i * 2 + 1] = y * k; }
  }
  geo.setAttribute('uv', new THREE.BufferAttribute(uv, 2));
  return geo;
}

// ---- baked ambient occlusion ----------------------------------------------
// Per-vertex, cast at build time against the piece's own triangles. Every crease
// an inlay makes and every concave seam gets real darkness, and the cost at
// runtime is exactly zero: it rides in as vertex colour, which glTF multiplies
// into the base colour.
// Bakes against EVERY geometry of the piece, not one at a time: an inlay and the
// shell it sits in have to see each other, or a crease can never darken.
// Returns one Float32Array of RGB triples per input geometry.
export function bake_ao(geos, opt = {}) {
  if (!Array.isArray(geos)) geos = [geos];
  const rays = opt.rays ?? 10;
  const dist = opt.dist ?? 0.10;
  const strength = opt.strength ?? 0.9;
  const floor = opt.floor ?? 0.26;

  // one triangle soup for the whole piece
  let n = 0;
  for (const g of geos) n += g.attributes.position.count;
  const P = new Float64Array(n * 3);
  let o = 0;
  for (const g of geos) {
    const a = g.attributes.position.array;
    for (let i = 0; i < a.length; i++) P[o++] = a[i];
  }
  const nt = n / 3;
  const cx = new Float64Array(nt), cy = new Float64Array(nt), cz = new Float64Array(nt), cr = new Float64Array(nt);
  for (let t = 0; t < nt; t++) {
    const i = t * 9;
    cx[t] = (P[i] + P[i + 3] + P[i + 6]) / 3;
    cy[t] = (P[i + 1] + P[i + 4] + P[i + 7]) / 3;
    cz[t] = (P[i + 2] + P[i + 5] + P[i + 8]) / 3;
    const e = Math.hypot(P[i] - cx[t], P[i + 1] - cy[t], P[i + 2] - cz[t]);
    cr[t] = e * 1.05 + 1e-6;
  }

  const GOLD = Math.PI * (3 - Math.sqrt(5));
  const dirs = [];
  for (let i = 0; i < rays; i++) {
    const r = Math.sqrt((i + 0.5) / rays);
    const phi = i * GOLD;
    dirs.push([r * Math.cos(phi), r * Math.sin(phi), Math.sqrt(Math.max(0, 1 - r * r))]);
  }

  const EPS = 0.0018;
  return geos.map((geo) => {
    const Q = geo.attributes.position.array;
    const N = geo.attributes.normal.array;
    const nv2 = Q.length / 3;
    const out = new Float32Array(nv2 * 3);
    for (let v = 0; v < nv2; v++) {
      const px = Q[v * 3], py = Q[v * 3 + 1], pz = Q[v * 3 + 2];
      let nx = N[v * 3], ny = N[v * 3 + 1], nz = N[v * 3 + 2];
      const nl = Math.hypot(nx, ny, nz) || 1;
      nx /= nl; ny /= nl; nz /= nl;
      const ux0 = Math.abs(ny) < 0.9 ? 0 : 1, uy0 = Math.abs(ny) < 0.9 ? 1 : 0;
      let tx = uy0 * nz, ty = -ux0 * nz, tz = ux0 * ny - uy0 * nx;
      const tl = Math.hypot(tx, ty, tz) || 1;
      tx /= tl; ty /= tl; tz /= tl;
      const bx = ny * tz - nz * ty, by = nz * tx - nx * tz, bz = nx * ty - ny * tx;

      const ox = px + nx * EPS, oy = py + ny * EPS, oz = pz + nz * EPS;
      let hits = 0;
      for (const d of dirs) {
        const dx = tx * d[0] + bx * d[1] + nx * d[2];
        const dy = ty * d[0] + by * d[1] + ny * d[2];
        const dz = tz * d[0] + bz * d[1] + nz * d[2];
        for (let t = 0; t < nt; t++) {
          const ddx = cx[t] - ox, ddy = cy[t] - oy, ddz = cz[t] - oz;
          if (ddx * ddx + ddy * ddy + ddz * ddz > (dist + cr[t]) * (dist + cr[t])) continue;
          if (ray_tri(ox, oy, oz, dx, dy, dz, P, t * 9, dist)) { hits++; break; }
        }
      }
      const ao = Math.max(floor, 1 - strength * Math.pow(hits / rays, 0.7));
      out[v * 3] = ao; out[v * 3 + 1] = ao; out[v * 3 + 2] = ao;
    }
    return out;
  });
}

// Möller–Trumbore, with an early bail at `tmax`.
function ray_tri(ox, oy, oz, dx, dy, dz, P, i, tmax) {
  const ax = P[i], ay = P[i + 1], az = P[i + 2];
  const bx = P[i + 3], by = P[i + 4], bz = P[i + 5];
  const cx = P[i + 6], cy = P[i + 7], cz = P[i + 8];
  const e1x = bx - ax, e1y = by - ay, e1z = bz - az;
  const e2x = cx - ax, e2y = cy - ay, e2z = cz - az;
  const px = dy * e2z - dz * e2y, py = dz * e2x - dx * e2z, pz = dx * e2y - dy * e2x;
  const det = e1x * px + e1y * py + e1z * pz;
  if (det > -1e-9 && det < 1e-9) return false;
  const inv = 1 / det;
  const tx = ox - ax, ty = oy - ay, tz = oz - az;
  const u = (tx * px + ty * py + tz * pz) * inv;
  if (u < 0 || u > 1) return false;
  const qx = ty * e1z - tz * e1y, qy = tz * e1x - tx * e1z, qz = tx * e1y - ty * e1x;
  const v = (dx * qx + dy * qy + dz * qz) * inv;
  if (v < 0 || u + v > 1) return false;
  const t = (e2x * qx + e2y * qy + e2z * qz) * inv;
  return t > 1e-6 && t < tmax;
}
