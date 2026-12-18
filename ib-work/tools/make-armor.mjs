// Forges one real GLB per armour piece per titan.
// three.js builds the geometry; the GLB container is written by hand so this
// runs in plain Node with no FileReader/Blob shims.
import fs from 'node:fs';
import path from 'node:path';
import * as THREE from '../ironbloom/node_modules/three/build/three.module.js';
import { loft, patch, weights, project_uv, bake_ao } from './asset/loft.mjs';
import { PIECES } from './asset/pieces.mjs';

const U = 2.35; // one body unit in metres (VIS)
const OUT = path.resolve('ironbloom/assets/armor');

export const PAL = {
  susanoo: { hull: '#dfe7f0', panel: '#2f6b70', frame: '#151a1f', trim: '#5fd0c4' },
  jupiter: { hull: '#e8e0cd', panel: '#8a4c25', frame: '#1c1a16', trim: '#d8b25a' },
  persephone: { hull: '#6b5b82', panel: '#241d31', frame: '#120f18', trim: '#b98bff' },
  apollo: { hull: '#f0e6d6', panel: '#a8552a', frame: '#1d1510', trim: '#ffb35c' },
};

// ---- primitives ------------------------------------------------------------
export function plate(w, h, d, bev = 0.02) {
  const s = new THREE.Shape();
  s.moveTo(-w / 2, -h / 2); s.lineTo(w / 2, -h / 2);
  s.lineTo(w / 2, h / 2); s.lineTo(-w / 2, h / 2); s.closePath();
  const g = new THREE.ExtrudeGeometry(s, {
    depth: Math.max(0.01, d - bev * 2), bevelEnabled: true,
    bevelThickness: bev, bevelSize: bev, bevelSegments: 2, steps: 1,
  });
  g.center();
  return g;
}
export const tube = (rTop, rBot, h, seg = 12) => new THREE.CylinderGeometry(rTop, rBot, h, seg, 1);
export const shell = (r, h, a0, len) => new THREE.CylinderGeometry(r, r, h, 18, 1, true, a0, len);
export const cone = (r, h, seg = 6) => new THREE.ConeGeometry(r, h, seg);
export const torus = (r, t, seg = 8, ring = 26) => new THREE.TorusGeometry(r, t, seg, ring);
export const dome = (r) => new THREE.SphereGeometry(r, 14, 8, 0, Math.PI * 2, 0, Math.PI / 2);

export function at(geo, x = 0, y = 0, z = 0, rx = 0, ry = 0, rz = 0) {
  const m = new THREE.Matrix4().makeRotationFromEuler(new THREE.Euler(rx, ry, rz));
  m.setPosition(x, y, z);
  geo.applyMatrix4(m);
  return geo;
}

// A band of the parent shell, sampled between two heights. Patches are cut from
// the same profile as the shell they sit on, so they cannot disagree with it.
function band_at(rings, y0, y1, n = 3) {
  const pick = (y) => {
    if (y <= rings[0].y) return { ...rings[0], y };
    if (y >= rings[rings.length - 1].y) return { ...rings[rings.length - 1], y };
    for (let i = 0; i < rings.length - 1; i++) {
      const a = rings[i], b = rings[i + 1];
      if (y >= a.y && y <= b.y) {
        const f = (y - a.y) / ((b.y - a.y) || 1);
        return { y, r: a.r + (b.r - a.r) * f, w: a.w, sx: a.sx, sz: a.sz, bx: a.bx, bz: a.bz };
      }
    }
    return { ...rings[0], y };
  };
  const out = [];
  for (let k = 0; k < n; k++) out.push(pick(y0 + ((y1 - y0) * k) / (n - 1)));
  return out;
}

// An inlay on a shell, centred on an angle. +z is PI/2, +x is 0, -z is -PI/2.
const inlay = (rings, y0, y1, centre, half, opt = {}) =>
  patch(band_at(rings, y0, y1, opt.n ?? 3), { centre, half, sides: opt.sides ?? 6, thickness: opt.thickness ?? 0.014, relief: opt.relief ?? 1.025 });

// ---- GLB writer ------------------------------------------------------------
const GLB_MAGIC = 0x46546c67, JSON_CHUNK = 0x4e4f534a, BIN_CHUNK = 0x004e4942;

export function glb(piece, name) {
  const mats = [...new Set(piece.map((s) => s[0]))];
  const accessors = [], views = [], prims = [], materials = [];
  const chunks = [];
  let binLen = 0;

  const put = (buf, target = 34962) => {
    const off = binLen;
    chunks.push(buf);
    binLen += buf.length;
    views.push({ buffer: 0, byteOffset: off, byteLength: buf.length, target });
    return views.length - 1;
  };
  const acc = (view, count, type, minmax) => {
    const a = { bufferView: view, componentType: 5126, count, type };
    if (minmax) { a.min = minmax[0]; a.max = minmax[1]; }
    accessors.push(a);
    return accessors.length - 1;
  };

  for (let mi = 0; mi < mats.length; mi++) {
    const mat = mats[mi];
    const pos = [], nor = [], uvs = [], cols = [];
    for (const [m, geo] of piece) {
      if (m !== mat) continue;
      const P = geo.attributes.position.array, N = geo.attributes.normal.array;
      const TU = geo.attributes.uv ? geo.attributes.uv.array : null;
      const C = geo.attributes.color ? geo.attributes.color.array : null;
      for (let i = 0; i < P.length; i++) pos.push(P[i]);
      for (let i = 0; i < N.length; i++) nor.push(N[i]);
      for (let v = 0; v < P.length / 3; v++) {
        uvs.push(TU ? TU[v * 2] : 0, TU ? TU[v * 2 + 1] : 0);
        cols.push(C ? C[v * 3] : 1, C ? C[v * 3 + 1] : 1, C ? C[v * 3 + 2] : 1);
      }
    }
    const count = pos.length / 3;
    const pBuf = Buffer.from(new Float32Array(pos).buffer);
    const nBuf = Buffer.from(new Float32Array(nor).buffer);
    const uBuf = Buffer.from(new Float32Array(uvs).buffer);
    const cBuf = Buffer.from(new Float32Array(cols).buffer);
    let minx = 1e9, miny = 1e9, minz = 1e9, maxx = -1e9, maxy = -1e9, maxz = -1e9;
    for (let i = 0; i < count; i++) {
      const x = pos[i * 3], y = pos[i * 3 + 1], z = pos[i * 3 + 2];
      if (x < minx) minx = x; if (y < miny) miny = y; if (z < minz) minz = z;
      if (x > maxx) maxx = x; if (y > maxy) maxy = y; if (z > maxz) maxz = z;
    }
    const pv = put(pBuf), nv = put(nBuf), uv = put(uBuf), cv = put(cBuf);
    prims.push({
      attributes: {
        POSITION: acc(pv, count, 'VEC3', [[minx, miny, minz], [maxx, maxy, maxz]]),
        NORMAL: acc(nv, count, 'VEC3'),
        TEXCOORD_0: acc(uv, count, 'VEC2'),
        COLOR_0: acc(cv, count, 'VEC3'),
      },
      material: mi,
    });

    const c = new THREE.Color(PAL_ACTIVE[mat] || '#888888');
    const M = MATS[mat] || MATS.panel;
    const matDef = { name: mat, doubleSided: true, pbrMetallicRoughness: {
      baseColorFactor: [c.r, c.g, c.b, 1],
      metallicFactor: M.metal, roughnessFactor: M.rough,
    } };
    if (mat === 'glow' || mat === 'trim') {
      matDef.emissiveFactor = [c.r, c.g, c.b];
      matDef.extensions = { KHR_materials_emissive_strength: { emissiveStrength: mat === 'glow' ? 3.2 : 0.55 } };
    }
    materials.push(matDef);
  }

  const bin = Buffer.concat(chunks);
  const pad4 = (n) => (4 - (n % 4)) % 4;
  const json = Buffer.from(JSON.stringify({
    asset: { version: '2.0', generator: 'ironbloom-armor-forge' },
    extensionsUsed: ['KHR_materials_emissive_strength'],
    scene: 0, scenes: [{ nodes: [0] }], nodes: [{ mesh: 0, name }],
    meshes: [{ name, primitives: prims }], materials, accessors, bufferViews: views,
    buffers: [{ byteLength: bin.length }],
  }));
  const jsonPad = Buffer.alloc(json.length + pad4(json.length), 0x20);
  json.copy(jsonPad);
  const binPad = Buffer.alloc(bin.length + pad4(bin.length));
  bin.copy(binPad);
  const total = 12 + 8 + jsonPad.length + 8 + binPad.length;
  const head = Buffer.alloc(12);
  head.writeUInt32LE(GLB_MAGIC, 0); head.writeUInt32LE(2, 4); head.writeUInt32LE(total, 8);
  const jh = Buffer.alloc(8); jh.writeUInt32LE(jsonPad.length, 0); jh.writeUInt32LE(JSON_CHUNK, 4);
  const bh = Buffer.alloc(8); bh.writeUInt32LE(binPad.length, 0); bh.writeUInt32LE(BIN_CHUNK, 4);
  return Buffer.concat([head, jh, jsonPad, bh, binPad]);
}

let PAL_ACTIVE = PAL.susanoo;

// Each slot answers to light differently: painted hull is dull, the frame is
// bare metal, trim is polished.
const MATS = {
  hull: { metal: 0.30, rough: 0.36 },
  panel: { metal: 0.55, rough: 0.44 },
  frame: { metal: 0.88, rough: 0.28 },
  trim: { metal: 0.62, rough: 0.26 },
  glow: { metal: 0.10, rough: 0.22 },
};

// ---- the pieces ------------------------------------------------------------
// Each piece is authored in its joint's local frame: +y up, +z toward the
// camera, origin on the joint it hangs from. Sizes are body units.
// ---- forge -----------------------------------------------------------------
fs.mkdirSync(OUT, { recursive: true });
const manifest = { built: new Date().toISOString(), titans: {} };
const t0 = Date.now();
for (const titan of Object.keys(PAL)) {
  PAL_ACTIVE = PAL[titan];
  const dir = path.join(OUT, titan);
  fs.mkdirSync(dir, { recursive: true });
  const files = {};
  const tris = {};
  const aomin = { v: 1 };
  const aoall = { sum: 0, n: 0 };
  for (const [name, make] of Object.entries(PIECES)) {
    const parts = make(titan).map(([mat, geo]) => {
      const g = geo.index ? geo.toNonIndexed() : geo;
      if (!g.attributes.normal) g.computeVertexNormals();
      if (!g.attributes.uv) project_uv(g);
      return [mat, g];
    });
    // one bake for the whole piece, before scaling: the AO radius is in body units
    const aos = bake_ao(parts.map((p) => p[1]), { rays: 12, dist: 0.10, strength: 0.72, floor: 0.32 });
    const piece = parts.map(([mat, g], i) => {
      const ao = aos[i];
      for (let k = 0; k < ao.length; k += 3) {
        if (ao[k] < aomin.v) aomin.v = ao[k];
        aoall.sum += ao[k]; aoall.n += 1;
      }
      g.setAttribute('color', new THREE.Float32BufferAttribute(ao, 3));
      g.scale(U, U, U);
      return [mat, g];
    });
    const name_ = `${titan}-${name}.glb`;
    fs.writeFileSync(path.join(dir, name_), glb(piece, name));
    tris[name] = Math.round(piece.reduce((n, [, g]) => n + g.attributes.position.count / 3, 0));
    files[name] = name_;
  }
  manifest.titans[titan] = { files, tris };
  console.log(`${titan}: ${Object.keys(files).length} pieces, ${Object.values(tris).reduce((a, b) => a + b, 0)} tris, ao_min ${aomin.v.toFixed(2)}, ao_mean ${(aoall.sum / aoall.n).toFixed(2)}`);
}
fs.writeFileSync(path.join(OUT, 'manifest.json'), JSON.stringify(manifest, null, 2));
console.log(`manifest: ${path.join(OUT, 'manifest.json')} in ${((Date.now() - t0) / 1000).toFixed(1)}s`);
