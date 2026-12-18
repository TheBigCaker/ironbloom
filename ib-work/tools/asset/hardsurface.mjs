// Hard-surface primitives for the armour forge.
//
// A plate here is a doubly-curved patch with a real thickness: a smooth outer
// face, a smooth inner face, and a two-facet chamfer around the whole border so
// the silhouette gets a crisp edge with a specular break instead of a rounded
// soft one. Rolls are swept circles along a curve, so a rim is a rolled lip.
import * as THREE from '../../ironbloom/node_modules/three/build/three.module.js';

const EPS = 1e-3;
const V3 = (x, y, z) => new THREE.Vector3(x, y, z);

// ---- a smooth surface from a positional function ---------------------------
export function surf(fn, nu, nv, opt = {}) {
  const centre = opt.centre ?? V3(0, 0, 0);
  const P = [], N = [], UV = [];
  for (let j = 0; j <= nv; j++) {
    for (let i = 0; i <= nu; i++) {
      const u = i / nu, v = j / nv;
      const p = fn(u, v);
      const du = fn(Math.min(1, u + EPS), v).sub(fn(Math.max(0, u - EPS), v));
      const dv = fn(u, Math.min(1, v + EPS)).sub(fn(u, Math.max(0, v - EPS)));
      const n = new THREE.Vector3().crossVectors(dv, du);
      if (n.lengthSq() < 1e-14) n.copy(p).sub(centre);
      n.normalize();
      if (n.dot(p.clone().sub(centre)) < 0) n.negate();
      P.push(p); N.push(n); UV.push(u, v);
    }
  }
  const w = nu + 1;
  const idx = [];
  for (let j = 0; j < nv; j++) {
    for (let i = 0; i < nu; i++) {
      const a = j * w + i, b = a + 1, c = a + w, d = c + 1;
      // outward-facing winding: measure against the outward normal once
      idx.push(a, b, c, b, d, c);
    }
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute('position', new THREE.Float32BufferAttribute(P.flatMap((p) => [p.x, p.y, p.z]), 3));
  g.setAttribute('normal', new THREE.Float32BufferAttribute(N.flatMap((n) => [n.x, n.y, n.z]), 3));
  g.setAttribute('uv', new THREE.Float32BufferAttribute(UV, 2));
  g.setIndex(idx);
  return { geo: g, P, N, nu, nv, w };
}

// ---- a plate with thickness and a chamfered border -------------------------
// Returns [outer, inner, rim]; the rim is flat-shaded so the chamfer reads as a
// hard edge, the faces are smooth so the shell itself does not facet.
export function plate(fn, nu, nv, opt = {}) {
  const t = opt.thickness ?? 0.012;
  const bw = opt.bevel ?? 0.006;
  const S = surf(fn, nu, nv, opt);
  const { P, N, w } = S;

  const per = [];
  for (let i = 0; i < w; i++) per.push(i);
  for (let j = 1; j <= nv; j++) per.push(j * w + nu);
  for (let i = nu - 1; i >= 0; i--) per.push(nv * w + i);
  for (let j = nv - 1; j >= 1; j--) per.push(j * w);

  const mid = P[Math.floor(nv / 2) * w + Math.floor(nu / 2)];
  const chamfer = [], inner = [];
  for (const i of per) {
    const p = P[i], n = N[i];
    const m = mid.clone().sub(p);
    m.addScaledVector(n, -m.dot(n));
    if (m.lengthSq() < 1e-12) m.set(0, 0, 0); else m.normalize();
    chamfer.push(p.clone().addScaledVector(m, bw).addScaledVector(n, -bw * 0.45));
    inner.push(p.clone().addScaledVector(n, -t));
  }

  const rim = [];
  const tri = (a, b, c) => rim.push(a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z);
  const L = per.length;
  for (let k = 0; k < L; k++) {
    const k2 = (k + 1) % L;
    const p0 = P[per[k]], p1 = P[per[k2]];
    tri(p0, p1, chamfer[k2]);
    tri(p0, chamfer[k2], chamfer[k]);
    tri(chamfer[k], chamfer[k2], inner[k2]);
    tri(chamfer[k], inner[k2], inner[k]);
  }
  const rimGeo = new THREE.BufferGeometry();
  rimGeo.setAttribute('position', new THREE.Float32BufferAttribute(rim, 3));
  rimGeo.computeVertexNormals();

  const iPts = P.map((p, i) => p.clone().addScaledVector(N[i], -t));
  const idx = [];
  for (let j = 0; j < nv; j++) {
    for (let i = 0; i < nu; i++) {
      const a = j * w + i, b = a + 1, c = a + w, d = c + 1;
      idx.push(a, c, b, b, c, d);
    }
  }
  const innerGeo = new THREE.BufferGeometry();
  innerGeo.setAttribute('position', new THREE.Float32BufferAttribute(iPts.flatMap((p) => [p.x, p.y, p.z]), 3));
  innerGeo.setAttribute('normal', new THREE.Float32BufferAttribute(N.flatMap((n) => [-n.x, -n.y, -n.z]), 3));
  innerGeo.setIndex(idx);

  return [S.geo, innerGeo, rimGeo];
}

// ---- a rolled rim: a circle swept along a curve ----------------------------
// fn(s) -> point on the edge, s in [0,1]. The frame is radial from `centre`,
// which is the shoulder the shell wraps, so the roll sits on the outside.
export function roll(fn, samples, radius, sides = 8, centre = V3(0, 0, 0)) {
  const pts = [];
  for (let i = 0; i <= samples; i++) pts.push(fn(i / samples));
  const pos = [], uv = [], idx = [];
  for (let i = 0; i <= samples; i++) {
    const p = pts[i];
    const tng = pts[Math.min(samples, i + 1)].clone().sub(pts[Math.max(0, i - 1)]).normalize();
    const n = p.clone().sub(centre).normalize();
    const b = new THREE.Vector3().crossVectors(tng, n).normalize();
    for (let k = 0; k < sides; k++) {
      const a = (k / sides) * Math.PI * 2;
      const off = n.clone().multiplyScalar(Math.cos(a) * radius).add(b.clone().multiplyScalar(Math.sin(a) * radius));
      pos.push(p.x + off.x, p.y + off.y, p.z + off.z);
      uv.push(k / sides, i / samples);
    }
  }
  for (let i = 0; i < samples; i++) {
    for (let k = 0; k < sides; k++) {
      const a = i * sides + k, b = i * sides + ((k + 1) % sides);
      const c = a + sides, d = b + sides;
      idx.push(a, c, b, b, c, d);
    }
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
  g.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2));
  g.setIndex(idx);
  g.computeVertexNormals();
  return g;
}

// ---- shell plates: armour wrapped around an axial profile -------------------
// The limb and torso pieces have always been closed lofts, which is why they
// read as tubes. These wrap a window of the same profile instead, so a plate is
// a solid that sits proud of a dark core and has a chamfered border.
function w_at(w, ang) {
  const n = w.length;
  const t = ((ang / (Math.PI * 2)) * n % n + n) % n;
  const i0 = Math.floor(t) % n, i1 = (i0 + 1) % n, f = t - Math.floor(t);
  return w[i0] * (1 - f) + w[i1] * f;
}

function ring_at(rings, y) {
  if (y <= rings[0].y) return { ...rings[0], y };
  const last = rings[rings.length - 1];
  if (y >= last.y) return { ...last, y };
  for (let i = 0; i < rings.length - 1; i++) {
    const a = rings[i], b = rings[i + 1];
    if (y >= a.y && y <= b.y) {
      const f = (y - a.y) / ((b.y - a.y) || 1);
      return { y, r: a.r + (b.r - a.r) * f, w: a.w, sx: a.sx, sz: a.sz, bx: a.bx, bz: a.bz };
    }
  }
  return { ...last, y };
}

// A point on the shell, so a seam or rim roll can be swept along the real surface.
export function shell_pt(rings, ang, y, relief = 1) {
  const r = ring_at(rings, y);
  const rr = r.r * relief * w_at(r.w, ang);
  return V3(Math.cos(ang) * rr * (r.sx ?? 1) + (r.bx ?? 0), y, Math.sin(ang) * rr * (r.sz ?? 1) + (r.bz ?? 0));
}

// The plate itself: a window [a0,a1] x [y0,y1] of the profile, with thickness
// and a chamfered border. `shape(u,v)` adds radial relief in body units, which
// is how a crease or a swell is cut into the face.
export function shell(rings, opt = {}) {
  const a0 = opt.a0 ?? 0, a1 = opt.a1 ?? Math.PI * 2;
  const y0 = opt.y0 ?? rings[0].y, y1 = opt.y1 ?? rings[rings.length - 1].y;
  const relief = opt.relief ?? 1;
  const nu = opt.nu ?? 10, nv = opt.nv ?? 8;
  const shape = opt.shape;
  const fn = (u, v) => {
    const y = y0 + (y1 - y0) * v;
    const ang = a0 + (a1 - a0) * u;
    const r = ring_at(rings, y);
    let k = relief * w_at(r.w, ang);
    if (shape) k += shape(u, v) / Math.max(1e-4, r.r);
    const rr = r.r * k;
    return V3(Math.cos(ang) * rr * (r.sx ?? 1) + (r.bx ?? 0), y, Math.sin(ang) * rr * (r.sz ?? 1) + (r.bz ?? 0));
  };
  return plate(fn, nu, nv, {
    centre: V3(0, (y0 + y1) / 2, 0),
    thickness: opt.thickness ?? 0.013,
    bevel: opt.bevel ?? 0.006,
  });
}

// A flat slab with the same chamfer and thickness: a vent, a jaw, a knuckle guard.
export function slab(w, h, opt = {}) {
  const nu = opt.nu ?? 2, nv = opt.nv ?? 2;
  const fn = (u, v) => V3((u - 0.5) * w, (v - 0.5) * h, 0);
  return plate(fn, nu, nv, {
    centre: V3(0, 0, -1),
    thickness: opt.thickness ?? 0.011,
    bevel: opt.bevel ?? 0.005,
  });
}

// ---- hardware --------------------------------------------------------------
// A bolt sitting on a surface, aligned to its normal.
export function orient(geo, p, n) {
  const q = new THREE.Quaternion().setFromUnitVectors(V3(0, 1, 0), n.clone().normalize());
  const m = new THREE.Matrix4().makeRotationFromQuaternion(q);
  m.setPosition(p.x, p.y, p.z);
  geo.applyMatrix4(m);
  return geo;
}
