// What each hand is holding, measured. Steps a match with the AI on both sides
// and records the drawn steel at every phase, for all four titans.
// node tools/ironbloom-weapons.mjs
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const TITANS = ['susanoo', 'jupiter', 'persephone', 'apollo'];
const PARTNER = { susanoo: 'jupiter', jupiter: 'apollo', persephone: 'apollo', apollo: 'susanoo' };
const FRAMES = 420;

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--enable-unsafe-swiftshader'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720 },
});
const page = await browser.newPage();
page.on('pageerror', (e) => console.log('PAGEERROR', e.message));

await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction('window.__ironbloom?.font_ok === true', { timeout: 20000 });

const out = {};
for (const titan of TITANS) {
  await page.evaluate((a, b) => {
    window.__ironbloom.duel(a, b);
    window.__ironbloom.autoplay(3);
    window.__ironbloom.pause(true);
  }, titan, PARTNER[titan]);
  await sleep(150);
  // let the kit finish loading so nothing is measured against a bare chassis
  await page.waitForFunction((id) => {
    const s = window.__ironbloom.scene_debug();
    return s && s.armour.some((a) => a.id === id && a.kit);
  }, { timeout: 15000 }, titan).catch(() => console.log('KIT_TIMEOUT', titan));

  const rows = await page.evaluate((frames) => {
    const seen = new Map();
    const keep = (r) => {
      const k = `${r.id}:${r.hand}:${r.phase}:${r.weapon}`;
      const prev = seen.get(k);
      if (!prev || r.drawn_m < prev.drawn_m) seen.set(k, r);
    };
    for (let i = 0; i < frames; i++) {
      window.__ironbloom.step(1 / 60);
      for (const r of window.__ironbloom.weapon_debug()) keep(r);
    }
    return [...seen.values()];
  }, FRAMES);
  out[titan] = rows;
}

console.log(JSON.stringify(out, null, 1));

// one line per titan: the shortest thing it ever draws, and where
let bad = 0;
for (const [titan, rows] of Object.entries(out)) {
  for (const r of rows) {
    const flag = r.drawn_m < 0.55 ? 'STUB' : '';
    if (flag) bad++;
    console.log(
      `${flag.padEnd(4)} ${titan.padEnd(10)} h${r.hand} ${r.phase.padEnd(7)} ${String(r.weapon).padEnd(11)}` +
      ` span30=${r.span30_m.toFixed(2)} span72=${r.span72_m.toFixed(2)} drawn=${r.drawn_m.toFixed(2)}m`,
    );
  }
}
console.log(`STUBBY=${bad}`);
await Promise.race([browser.close(), sleep(3000)]);
process.exit(bad ? 1 : 0);
