// motion-regression.mjs — the eye is a hash now.
//
// Runs seeded matches headless and hashes the JOINT ANGLES per frame: the
// tissue chain's own pendulum states (arm shoulder/elbow/wrist, leg hip/knee/
// ankle) plus the spine's three flexions — and probes every sampled pose for
// FLOOR CONTACT: no pose point may sit below the ring floor. Any change that
// moves a body —
// pose, tissue, chemistry, brain, render math that reads the same state —
// moves the hash, and a visual regression fails mechanically before David's
// eye has to catch it.
//
//   node tools/motion-regression.mjs            # compare against the golden
//   node tools/motion-regression.mjs --update   # re-bless the golden
//
// The golden lives in tools/motion-golden.json, one chain per seed. The
// matches are the fixed trio below: bare grapple, bare wing fight, armed
// pomegranate — the three systems whose motion is worth guarding.

import fs from 'fs';
import path from 'path';
import { fileURLToPath } from 'url';

const here = path.dirname(fileURLToPath(import.meta.url));
const GOLDEN = path.join(here, 'motion-golden.json');

const RUNS = [
  { name: 'bare-clinch', a: 'apollo', b: 'jupiter', bare: true, seed: 0x9e3779b9 },
  { name: 'bare-wing', a: 'susanoo', b: 'apollo', bare: true, seed: 0x51ed270b },
  { name: 'armed-wall', a: 'persephone', b: 'susanoo', bare: false, seed: 0x2545f491 },
];

function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

// FNV-1a over a line of joint angles, folded into the run's chain
function fold(chain, line) {
  let h = chain ^ 0x811c9dc5;
  for (let i = 0; i < line.length; i++) {
    h ^= line.charCodeAt(i);
    h = Math.imul(h, 0x01000193) >>> 0;
  }
  return h;
}

const r3 = (v) => Math.round((Number.isFinite(v) ? v : 0) * 1000) / 1000;

// THE FLOOR PROBE. Every point the pose returns is sampled for floor contact:
// no derived point may sit below the ring floor (y < -0.005 m). This is the
// mechanical guard for the floor-glitch class — a tumble pivot, a bridge curl
// or a pin pose that sweeps geometry under the floor fails the harness before
// David's eye has to catch it. Read off f.parts (the measure() result the sim
// already solved), never a second measure() call: the spine's ease advances
// per call and a second call would move the joint-angle hash.
function floor_min(f) {
  const p = f.parts;
  if (!p) return null;
  const pts = [p.hips, p.chest, p.head, p.shoulder];
  for (const l of p.legs) pts.push(l.knee, l.foot);
  for (const a of p.arms) pts.push(a.sh, a.elbow, a.tip);
  return Math.min(...pts.map((q) => q.y));
}

function joint_line(f) {
  const a0 = f.tissue.arm[0], a1 = f.tissue.arm[1];
  const l0 = f.tissue.leg[0], l1 = f.tissue.leg[1];
  const sp = f.spine || { c: 0, t: 0, l: 0 };
  return [
    r3(a0.shoulder), r3(a0.elbow), r3(a0.wrist),
    r3(a1.shoulder), r3(a1.elbow), r3(a1.wrist),
    r3(l0.hip), r3(l0.knee), r3(l0.ankle),
    r3(l1.hip), r3(l1.knee), r3(l1.ankle),
    r3(sp.c), r3(sp.t), r3(sp.l),
  ].join(',');
}

export async function run_harness(update = false) {
  const config = await import(new URL('../ironbloom/src/config.js', import.meta.url).href);
  const match_mod = await import(new URL('../ironbloom/src/match.js', import.meta.url).href);
  const brain_mod = await import(new URL('../ironbloom/src/brain.js', import.meta.url).href);
  const { Match } = match_mod;
  const { Brain } = brain_mod;
  const cls = (id) => config.CLASSES.find((c) => c.id === id);

  const results = {};
  for (const run of RUNS) {
    seed(run.seed);
    const m = new Match(cls(run.a), cls(run.b), null, { level: 3, player_side: -1, bare: run.bare });
    m.brains = m.brains.map((b) => new Brain(3));
    for (const b of m.brains) b.reset();
    let t = 0, frames = 0, chain = 0x12345678;
    let floor_lo = Infinity, floor_bad = 0;
    while (m.state !== 'done' && t < config.RULES.round_time * 3 && frames < 20000) {
      m.step(config.WORLD.dt);
      t += config.WORLD.dt; frames++;
      if (frames % 12 === 0) {
        chain = fold(chain, joint_line(m.a) + '|' + joint_line(m.b));
        for (const f of [m.a, m.b]) {
          const y = floor_min(f);
          if (y === null) continue;
          floor_lo = Math.min(floor_lo, y);
          if (y < -0.005) floor_bad++;
        }
      }
    }
    results[run.name] = {
      frames, hash: chain.toString(16).padStart(8, '0'),
      floor_min: r3(floor_lo === Infinity ? 0 : floor_lo), floor_bad,
    };
  }

  const golden = JSON.parse(fs.readFileSync(GOLDEN, 'utf8'));
  const diffs = [];
  for (const [name, r] of Object.entries(results)) {
    const want = golden.runs[name];
    if (!want) diffs.push(`${name}: no golden entry`);
    else if (want.hash !== r.hash) diffs.push(`${name}: hash ${r.hash} != golden ${want.hash}`);
    if (r.floor_bad > 0) diffs.push(`${name}: FLOOR BREACH — ${r.floor_bad} sampled frames put a pose point below the floor (min y ${r.floor_min})`);
  }
  if (update) {
    fs.writeFileSync(GOLDEN, JSON.stringify({ blessed: new Date().toISOString(), runs: results }, null, 2) + '\n');
    return { results, diffs: [], blessed: true };
  }
  return { results, diffs, blessed: false };
}

// CLI: node tools/motion-regression.mjs [--update]
if (process.argv[1] && path.basename(process.argv[1]) === 'motion-regression.mjs') {
  const out = await run_harness(process.argv.includes('--update'));
  console.log(JSON.stringify(out.results, null, 1));
  if (out.diffs.length) {
    console.error('MOTION REGRESSION:\n' + out.diffs.join('\n'));
    process.exit(1);
  }
  console.log(out.blessed ? 'golden blessed' : 'motion matches the golden');
}
