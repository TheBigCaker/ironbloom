// Capture the hand-in screenshots from the real game in a headless Chromium, and report any
// page error that would have made a screenshot a lie.
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';
import { mkdirSync } from 'node:fs';

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
const BASE = process.env.BASE || 'http://127.0.0.1:8080';
const OUT = process.argv[2] || '../ironbloom/screenshots';
mkdirSync(OUT, { recursive: true });

// Exactly the four images the entry ships, in the order the dossier reads them.
const shots = [
  ['1-duel.jpg', 'duel'],
  ['2-super.jpg', 'super'],
  ['3-ko.jpg', 'ko'],
  ['4-title.jpg', 'title'],
];

const browser = await puppeteer.launch({
  args: [...chromium.args, '--no-sandbox', '--disable-setuid-sandbox', '--font-render-hinting=none'],
  executablePath: await chromium.executablePath(),
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720, deviceScaleFactor: 1 },
});

const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(`pageerror: ${e.message}`));
page.on('console', (m) => { if (m.type() === 'error') errors.push(`console: ${m.text()}`); });

// A plain load first, played a little, to catch runtime errors in the real loop.
await page.goto(`${BASE}/`, { waitUntil: 'load' });
await sleep(500);
await page.keyboard.press('f');
await sleep(1500);
await page.keyboard.down('d');
await page.keyboard.down('ArrowLeft');
await sleep(800);
await page.keyboard.up('d');
await page.keyboard.up('ArrowLeft');
await page.keyboard.press('g');
await page.keyboard.press('k');
await sleep(900);
// The play-through is only for catching errors; nothing is saved into screenshots/.
const play_errors = errors.slice();

for (const [file, shot] of shots) {
  await page.goto(`${BASE}/?shot=${shot}`, { waitUntil: 'load' });
  try {
    await page.waitForFunction('window.__shotReady === true', { timeout: 8000 });
  } catch {
    errors.push(`${shot}: never signalled ready`);
  }
  await sleep(200);
  const state = await page.evaluate(() => (window.__state ? window.__state() : null));
  await page.screenshot({ path: `${OUT}/${file}`, type: 'jpeg', quality: 84, optimizeForSpeed: false });
  console.log(`wrote ${OUT}/${file}  ${JSON.stringify(state)}`);
}

console.log('\n--- errors on plain load ---');
console.log(play_errors.length ? play_errors.join('\n') : 'none');
console.log('\n--- all errors ---');
console.log(errors.length ? errors.join('\n') : 'none');
await browser.close();
