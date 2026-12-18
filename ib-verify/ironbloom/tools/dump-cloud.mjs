// Dump Ironbloom's drawn part points as a flat cloud for the native wave wash:
//   /tmp/ib-cloud.bin  : int32 n, then float32 xyz[n*3], rgb[n*3], radius[n]
//   /tmp/ib-cloud.json : counts, bounds, camera used by Ironbloom's front view
//
// Radius per part is derived from the part's own drawn bounding box: half the
// mean of its two smallest extents (a bone's girth, a belly's girth), clamped.
import * as cfg from '../src/config.js';
import { build_parts } from '../src/parts.js';
import { part_points } from '../src/parts-view.js';
import { writeFileSync } from 'node:fs';

const rosters = Object.values(cfg).filter((v) => Array.isArray(v));
const roster = rosters.find((v) => v.some((o) => o && o.id === 'jupiter'));
if (!roster) throw new Error('jupiter class not found in config exports');
const cls = roster.find((o) => o.id === 'jupiter');

const { parts } = build_parts(cls);

const P = [], C = [], R = [];
const by_kind = {};
let clipped_r = 0;

for (const part of parts) {
  // part_points hands back a THREE.Points; the tables live in its geometry
  const { points } = part_points([part], { midline: false });
  const pos = points.geometry.attributes.position.array;
  const col = points.geometry.attributes.color.array;
  const n = pos.length / 3;
  if (!n) continue;

  let lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity];
  for (let i = 0; i < n; i++) {
    for (let a = 0; a < 3; a++) {
      const v = pos[i * 3 + a];
      if (v < lo[a]) lo[a] = v;
      if (v > hi[a]) hi[a] = v;
    }
  }
  const ext = [0, 1, 2].map((a) => hi[a] - lo[a]).sort((x, y) => x - y);
  let r = 0.5 * (ext[0] + ext[1]) / 2;
  if (!(r > 0.004)) { r = 0.004; clipped_r++; }
  if (r > 0.06) { r = 0.06; clipped_r++; }

  for (let i = 0; i < n; i++) {
    P.push(pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2]);
    C.push(col[i * 3], col[i * 3 + 1], col[i * 3 + 2]);
    R.push(r);
  }
  by_kind[part.kind] = (by_kind[part.kind] || 0) + n;
}

const n = P.length / 3;
const lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity];
for (let i = 0; i < n; i++) {
  for (let a = 0; a < 3; a++) {
    const v = P[i * 3 + a];
    if (v < lo[a]) lo[a] = v;
    if (v > hi[a]) hi[a] = v;
  }
}

const buf = Buffer.alloc(4 + n * 3 * 4 * 3);
buf.writeInt32LE(n, 0);
let o = 4;
for (const arr of [P, C, R]) {
  const f = Float32Array.from(arr);
  Buffer.from(f.buffer).copy(buf, o);
  o += f.byteLength;
}
writeFileSync('/tmp/ib-cloud.bin', buf);

const span = hi[1] - lo[1];
const fov = 36;
const d = 1.14 * (span / 2) / Math.tan((fov * Math.PI / 180) / 2);
const ym = 0.5 * (lo[1] + hi[1]);
writeFileSync('/tmp/ib-cloud.json', JSON.stringify({
  n, by_kind, clipped_r,
  lo, hi, span,
  cam_pos: [d, ym, 0], cam_target: [0, ym, 0], fov_deg: fov,
  radius_mm: { min: Math.min(...R) * 1000, max: Math.max(...R) * 1000 },
}, null, 2));

console.log(JSON.stringify({ n, by_kind, clipped_r, span, d, ym, r_min: Math.min(...R), r_max: Math.max(...R) }, null, 2));
