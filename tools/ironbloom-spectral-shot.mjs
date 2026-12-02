// One frozen frame, captured twice: the forged pauldron and the spectral one.
// Same pose, same camera, same frame — so the two images and the two sets of
// numbers are directly comparable.
// node tools/ironbloom-spectral-shot.mjs [outdir]
import fs from 'node:fs';
import path from 'node:path';
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const OUT = process.argv[2] || 'ironbloom';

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
await page.waitForFunction('window.__ironbloom?.font_ok === true', { timeout: 20000 });

await page.evaluate(() => { window.__ironbloom.duel('jupiter', 'susanoo'); });
await page.waitForFunction(() => {
  const s = window.__ironbloom.scene_debug();
  return s && s.armour.length === 2 && s.armour.every((a) => a.kit);
}, { timeout: 25000 });

// freeze the sim, walk into a pose, then hold it: nothing moves between shots
await page.evaluate(() => {
  const C = window.__ironbloom;
  C.pause(true);
  for (let i = 0; i < 45; i++) C.step(1 / 60);
});
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));

const shot = async (mode, file) => {
  const got = await page.evaluate((m) => window.__ironbloom.pauldron(m), mode);
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(250);
  const stats = await page.evaluate(() => ({
    info: window.__ironbloom.render_info(),
    spectral: window.__ironbloom.spectral_stats(),
    frame_ms: window.__ironbloom.render_time(12),
  }));
  await page.screenshot({ path: `${OUT}/${file}` });
  return { applied: got, ...stats };
};

const mesh = await shot('mesh', 'scene-pauldron-mesh.png');
const spectral = await shot('spectral', 'scene-pauldron-spectral.png');
// the same frame, framed on one pauldron so the look can be judged
const box = await page.evaluate(() => window.__ironbloom.piece_view('jupiter', 'shoulder', 1));
if (box) {
  const [x, y, z] = box.c;
  const d = (box.r / Math.tan((36 * Math.PI) / 360)) * 1.15;
  const dir = [0.8, 0.35, 0.75];
  const L = Math.hypot(...dir);
  await page.evaluate((a, b, c, tx, ty, tz) => window.__ironbloom.cam(a, b, c, tx, ty, tz),
    x + (dir[0] / L) * d, y + (dir[1] / L) * d, z + (dir[2] / L) * d, x, y, z);
}
await page.evaluate(() => window.__ironbloom.pauldron('mesh'));
await sleep(150);
const close_mesh = await page.evaluate(() => window.__ironbloom.render_time(20));
await page.screenshot({ path: `${OUT}/_pauldron-mesh-close.png` });
await page.evaluate(() => window.__ironbloom.pauldron('spectral'));
await sleep(150);
const close_spectral = await page.evaluate(() => window.__ironbloom.render_time(20));
await page.screenshot({ path: `${OUT}/_pauldron-spectral-close.png` });
console.log('CLOSE_FRAME_MS', JSON.stringify({ mesh: close_mesh, spectral: close_spectral }));

// the pauldron alone, at the fight camera: its own cost, not the scene's
await page.evaluate(() => { window.__ironbloom.only_pauldron(true); });
const iso = {};
for (const mode of ['mesh', 'spectral']) {
  iso[mode] = await page.evaluate((m) => {
    window.__ironbloom.pauldron(m);
    return { frame_ms: window.__ironbloom.render_time(20), info: window.__ironbloom.render_info() };
  }, mode);
}
console.log('ISOLATED', JSON.stringify(iso));

const matmul = await page.evaluate(() => window.__ironbloom.matmul_bench(20000));

// bytes on disk: the forged shoulder GLB against the spectrum's JSON
const glbDir = path.resolve('ironbloom/assets/armor/jupiter');
const glb = path.join(glbDir, 'jupiter-shoulder.glb');
const glb_bytes = fs.existsSync(glb) ? fs.statSync(glb).size : null;

console.log(JSON.stringify({ mesh, spectral, matmul, glb_bytes, errors }, null, 2));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(errors.length ? 1 : 0);
