// The part table, drawn through the pauldron's GL_POINTS pass: every bone, organ,
// lymph node, vessel and belly sampled on its own shape, coloured by kind, the
// body's left in gold and its right in blue, so a pair that shares a body shows up
// as one column. Six frames: the whole table from the front, the same body from
// its left side with the bellies off, the nodes alone, the groin, the thorax, and
// the organ chambers.
// node tools/ironbloom-part-points.mjs [outdir]
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const OUT = process.argv[2] || 'ironbloom';
// world3d's VIS: the table is in metres, the scene is drawn at this scale
const VIS = 2.35;
const ALL = ['bone', 'organ', 'lymph_node', 'lymph_vessel', 'muscle'];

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

await page.evaluate(() => {
  const C = window.__ironbloom;
  C.pause(true);
  for (let i = 0; i < 45; i++) C.step(1 / 60);
  document.querySelectorAll('canvas').forEach((c) => { if (c.id !== 'world') c.style.display = 'none'; });
});
await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));

// the camera lock is set by cam(), so the fight framing cannot take the shot back
const frame = async (kinds, size, target, side, dist, file) => {
  const stats = await page.evaluate((k, s) => window.__ironbloom.part_points(true, { kinds: k, size: s }), kinds, size);
  if (!stats) throw new Error('part_points returned nothing: no rig with a measured table');
  const [x, y, z] = target;
  await page.evaluate((a, b, c, tx, ty, tz) => window.__ironbloom.cam(a, b, c, tx, ty, tz),
    x + side[0] * dist, y + side[1] * dist, z + side[2] * dist, x, y, z);
  await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
  await sleep(250);
  await page.screenshot({ path: `${OUT}/${file}` });
  return stats;
};

const stats = await frame(ALL, 0.017, [0, VIS * 0.83, 0], [1, 0, 0], VIS * 0.83 * 3.5, 'scene-parts-front.png');
const [y0, y1] = stats.extent_y;
const cy = VIS * 0.83;

// the belly proof this pass grew from: the two sides are two columns of points
await frame(['muscle'], 0.012, [0, cy, 0], [1, 0, 0], (y1 - y0) * 1.45, 'scene-muscle-points-front.png');

// from the body's left: the spine behind, the sternum in front, and the green
// clusters in the order a body has them
await frame(['bone', 'lymph_node', 'lymph_vessel'], 0.016, [0, cy, 0], [0, 0, 1], (y1 - y0) * 1.4, 'scene-parts-lymph.png');
await frame(['lymph_node'], 0.012, [0, cy, 0], [0, 0, 1], (y1 - y0) * 1.35, 'scene-parts-lymph-nodes.png');

// the groin and the thorax, same side and same 1.0 m frame: the drawn bands come
// from the same stats the test reads
const at = (g) => VIS * (stats.lymph[g].y[0] + stats.lymph[g].y[1]) / 2;
await frame(['bone', 'lymph_node', 'lymph_vessel'], 0.011, [0, at('inguinal'), 0], [0, 0, 1], VIS * 0.43, 'scene-parts-lymph-groin.png');
await frame(['bone', 'lymph_node', 'lymph_vessel'], 0.011, [0, at('mediastinal'), 0], [0, 0, 1], VIS * 0.43, 'scene-parts-lymph-thorax.png');

// the chambers: magenta, one ellipsoid per organ, sized from the capacity rule
await frame(['organ'], 0.020, [0, VIS * 1.28, 0], [0, 0, 1], VIS * 0.81, 'scene-parts-organs.png');

console.log(JSON.stringify({ stats, errors }, null, 2));
await Promise.race([browser.close(), sleep(3000)]);
process.exit(errors.length ? 1 : 0);
