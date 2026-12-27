// Record a live duel through CDP screencast: real render loop, real brains.
// Headless shell has no MediaRecorder surface, so frames come off the
// screencast channel and ffmpeg assembles the mp4 afterwards.
import { launch } from './browser.mjs';
import { writeFileSync, mkdirSync, rmSync } from 'node:fs';
import { spawnSync } from 'node:child_process';

const A = process.argv[2] || 'susanoo';
const B = process.argv[3] || 'jupiter';
const SECONDS = +(process.argv[4] || 36);
const DIR = 'F:/tmp/vid-frames';
const OUT = process.argv[5] || `F:/tmp/grapple-${A}-${B}.mp4`;

const browser = await launch({
  args: ['--no-sandbox', '--disable-setuid-sandbox'],
  headless: 'shell',
  defaultViewport: { width: 1280, height: 720, deviceScaleFactor: 1 },
});
const page = await browser.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(`pageerror: ${e.message}`));
page.on('console', (m) => { if (m.type() === 'error') errors.push(`console: ${m.text()}`); });
await page.goto('http://127.0.0.1:3000/', { waitUntil: 'load' });
await page.waitForFunction("window.__ironbloom && document.querySelector('canvas')", { timeout: 15000 });
await page.evaluate(() => window.__ironbloom.lowfx());
await page.evaluate((a, b, bare) => { window.__ironbloom.duel(a, b, !!bare); window.__ironbloom.autoplay(3); }, A, B, process.argv[6] === 'bare');
await new Promise((r) => setTimeout(r, 800));

rmSync(DIR, { recursive: true, force: true });
mkdirSync(DIR, { recursive: true });

const cdp = await page.createCDPSession();
let n = 0;
await cdp.send('Page.startScreencast', { format: 'jpeg', quality: 82, maxWidth: 1280, maxHeight: 720, everyNthFrame: 2 });
cdp.on('Page.screencastFrame', (f) => {
  writeFileSync(`${DIR}/f-${String(n++).padStart(5, '0')}.jpg`, Buffer.from(f.data, 'base64'));
  cdp.send('Page.screencastFrameAck', { sessionId: f.sessionId }).catch(() => {});
});

await new Promise((r) => setTimeout(r, SECONDS * 1000));
await cdp.send('Page.stopScreencast');
const state = await page.evaluate(() => window.__ironbloom.state());
await browser.close();

console.log(`frames: ${n}`);
const r = spawnSync('ffmpeg', ['-y', '-framerate', '30', '-i', `${DIR}/f-%5d.jpg`,
  '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '21', '-movflags', '+faststart', OUT],
  { stdio: 'pipe' });
if (r.status !== 0) { console.error('ffmpeg failed:', r.stderr.toString().slice(-800)); process.exit(1); }
rmSync(DIR, { recursive: true, force: true });
console.log(`wrote ${OUT}`);
console.log('state:', JSON.stringify({ hp: state.match?.hp, rounds: state.match?.rounds, strikes: state.match?.strikes }));
console.log('errors:', errors.length ? errors.join('\n') : 'none');
