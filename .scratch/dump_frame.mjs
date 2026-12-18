// Dump the real Ironbloom endoframe as wash splats.
// node .scratch/dump_frame.mjs [fighter] [out.bin]
//
// Walks the posed skeleton group in the live page: every visible bone mesh,
// every triangle, one splat at the triangle centroid with a radius that covers
// that triangle's area. The frame is whatever build_skeleton made — 206 bones
// for a male titan, 208 for Persephone — not a list of named joints.
import fs from 'node:fs';
import chromium from '../.scratch/harness/node_modules/@sparticuz/chromium/index.js';
import puppeteer from '../.scratch/harness/node_modules/puppeteer-core/lib/esm/puppeteer/puppeteer-core.js';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const FIGHTER = process.argv[2] || 'jupiter';
const OUT = process.argv[3] || '/tmp/ib-frame.bin';

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });

await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction('window.__ironbloom && window.__ironbloom.world', { timeout: 30000 });
await page.evaluate(() => window.__ironbloom.duel('jupiter', 'susanoo'));
await page.waitForFunction(() => {
  const s = window.__ironbloom.scene_debug();
  return s && s.armour.length === 2 && s.armour.every((a) => a.kit);
}, { timeout: 30000 });

// freeze the fight, show the frame, and let the pose settle
await page.evaluate(() => {
  const C = window.__ironbloom;
  C.skeleton(true);
  C.pause(true);
  for (let i = 0; i < 45; i++) C.step(1 / 60);
});

const dump = await page.evaluate((id) => {
  const W = window.__ironbloom.world;
  const rig = [...W.rigs].find(([f]) => f.cls.id === id);
  if (!rig) return { error: 'no rig for ' + id };
  const g = rig[1].skel.group;
  g.updateWorldMatrix(true, true);

  const V = g.position.clone().constructor;   // THREE.Vector3 without a global
  const xyz = [], rgb = [], rad = [];
  let meshes = 0, bones = 0, tris = 0, skipped = 0;
  const fin = [], fout = [];
  let min = [1e9, 1e9, 1e9], max = [-1e9, -1e9, -1e9];

  g.traverse((o) => {
    if (!o.isMesh) return;
    if (!o.geometry || !o.geometry.attributes.position) return;
    if (!o.visible) { skipped++; return; }
    meshes++;
    if (o.userData && o.userData.bone) bones++;
    const geo = o.geometry, a = geo.attributes.position, idx = geo.index;
    const count = idx ? idx.count : a.count;
    const m = o.material || {};
    const c = m.color || { r: 0.8, g: 0.8, b: 0.85 };
    const p0 = new V(), p1 = new V(), p2 = new V();
    const e1 = new V(), e2 = new V(), n = new V();
    for (let i = 0; i + 2 < count; i += 3) {
      const ia = idx ? idx.getX(i) : i, ib = idx ? idx.getX(i + 1) : i + 1, ic = idx ? idx.getX(i + 2) : i + 2;
      p0.fromBufferAttribute(a, ia).applyMatrix4(o.matrixWorld);
      p1.fromBufferAttribute(a, ib).applyMatrix4(o.matrixWorld);
      p2.fromBufferAttribute(a, ic).applyMatrix4(o.matrixWorld);
      e1.copy(p1).sub(p0); e2.copy(p2).sub(p0); n.copy(e1).cross(e2);
      const area = 0.5 * n.length();
      if (!(area > 0)) continue;
      const cx = (p0.x + p1.x + p2.x) / 3, cy = (p0.y + p1.y + p2.y) / 3, cz = (p0.z + p1.z + p2.z) / 3;
      xyz.push(cx, cy, cz);
      rgb.push(c.r, c.g, c.b);
      rad.push(Math.max(0.0035, Math.sqrt(area / Math.PI) * 1.25));
      tris++;
      for (const [k, val] of [[0, cx], [1, cy], [2, cz]]) {
        if (val < min[k]) min[k] = val;
        if (val > max[k]) max[k] = val;
      }
    }
  });

  const fov = 36;
  const cc = [0, 1, 2].map((k) => (min[k] + max[k]) / 2);
  const half = Math.hypot(max[0] - min[0], max[1] - min[1], max[2] - min[2]) / 2;
  const dir = [0.55, 0.12, 0.83];
  const L = Math.hypot(...dir);
  const dist = (half / Math.tan((fov * Math.PI) / 360)) * 1.15;
  const cam = [cc[0] + (dir[0] / L) * dist, cc[1] + (dir[1] / L) * dist, cc[2] + (dir[2] / L) * dist];

  // interleaved float32: x,y,z, r,g,b, radius
  const n = tris;
  const buf = new Float32Array(n * 7);
  for (let i = 0; i < n; i++) {
    buf[i * 7 + 0] = xyz[i * 3 + 0];
    buf[i * 7 + 1] = xyz[i * 3 + 1];
    buf[i * 7 + 2] = xyz[i * 3 + 2];
    buf[i * 7 + 3] = rgb[i * 3 + 0];
    buf[i * 7 + 4] = rgb[i * 3 + 1];
    buf[i * 7 + 5] = rgb[i * 3 + 2];
    buf[i * 7 + 6] = rad[i];
  }
  const bytes = new Uint8Array(buf.buffer);
  let s = '';
  for (let i = 0; i < bytes.length; i += 0x8000) {
    s += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
  }
  return {
    fighter: id, n, meshes, bones, skipped, tris,
    min: min.map((v) => +v.toFixed(4)), max: max.map((v) => +v.toFixed(4)),
    cam, target: cc, fov, b64: btoa(s),
    skel_stats: window.__ironbloom.skel_stats ? window.__ironbloom.skel_stats() : null,
  };
}, FIGHTER);

if (dump.error) { console.error(JSON.stringify(dump)); process.exit(1); }

const raw = Buffer.from(dump.b64, 'base64');
const f = new Float32Array(raw.buffer, raw.byteOffset, raw.byteLength / 4);
const n = dump.n;
const out = Buffer.alloc(4 + n * 28);
out.writeInt32LE(n, 0);
let off = 4;
const put = (arr) => { for (let i = 0; i < arr.length; i++) { out.writeFloatLE(arr[i], off); off += 4; } };
const xyz = new Float32Array(n * 3), rgb = new Float32Array(n * 3), rd = new Float32Array(n);
for (let i = 0; i < n; i++) {
  xyz[i * 3] = f[i * 7]; xyz[i * 3 + 1] = f[i * 7 + 1]; xyz[i * 3 + 2] = f[i * 7 + 2];
  rgb[i * 3] = f[i * 7 + 3]; rgb[i * 3 + 1] = f[i * 7 + 4]; rgb[i * 3 + 2] = f[i * 7 + 5];
  rd[i] = f[i * 7 + 6];
}
put(xyz); put(rgb); put(rd);
fs.writeFileSync(OUT, out);
fs.writeFileSync(OUT.replace(/\.bin$/, '.json'), JSON.stringify({
  fighter: dump.fighter, points: n, bones: dump.bones, meshes: dump.meshes, tris: dump.tris,
  min: dump.min, max: dump.max, cam_pos: dump.cam, cam_target: dump.target, fov_deg: dump.fov,
  skel_stats: dump.skel_stats, errors,
}, null, 2));

console.log(JSON.stringify({
  out: OUT, bytes: out.length, points: n, bones: dump.bones, meshes: dump.meshes,
  skipped: dump.skipped, tris: dump.tris, min: dump.min, max: dump.max,
  cam: dump.cam.map((v) => +v.toFixed(3)), target: dump.target.map((v) => +v.toFixed(3)),
  errors,
}, null, 2));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(errors.length ? 1 : 0);
