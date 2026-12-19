// WHAT IS THE STANCE GUARD WORTH? A pinned, paired trial.
//
//   node tools/mend-guard-trial.mjs [matchesPerConfig]
//
// A free fight cannot answer this. A body is in Mend because of what the chemistry
// read, and the frames that read Mend are the frames something is going wrong — so
// "Mend takes more damage than Tend" in play is a statement about when the state
// happens, not about what covering up does. Measured at the fight level with the
// body's guard term disabled, Mend's mean damage per hit came out LOWER, because
// the shuffled hit mix moved more than the guard did.
//
// So the loop is pinned: both brains hold one state, nothing switches, and the two
// arms are the same fight with one line different. In the "on" arm the loop writes
// `shape.guard` to the body and `take_hit` turns it into a forearm (0.30 of it, so
// Mend covers 24%). In the "off" arm that write is zeroed after the loop makes it,
// which removes the body's stance term and nothing else: the stride damping, the
// belief, the inner brain and the chemistry all run exactly as shipped.
//
// Configurations:
//   mirror  both bodies pinned in Mend — the state against itself
//   press   the measured body pinned in Mend, its foe pinned in Tend — repair
//           under an actual press, which is the case the guard exists for
//
// Measured on every landed blow: the damage the body actually took, the guard it
// had at that instant, and whether the stance was the binding guard (a board or a
// wing can be the thing in front instead, and those are identical in both arms).
//
// RESULT (24 matches per arm per config, level 3, same seeds in both arms):
//
//   config   arm    blows   dmg/blow   dmg/s   stance was the cover
//   mirror   on       336       4.33    0.85        74% of blows
//   mirror   off      303       5.12    0.95         —
//   press    on       342       4.28    1.13        87% of blows
//   press    off      290       5.35    1.32         —
//
// In press the forearm is worth 20% of every blow that lands and 15% of the
// damage taken per second; in the mirror, 15% and 11%. The arithmetic agrees with
// the mechanism: the stance is 0.24 where it binds, and it binds on 87% of the
// blows in press (0.87 x 0.24 = 21%), 74% in the mirror (0.74 x 0.24 = 18%). So
// the guard is worth about a fifth of a blow it covers, not a fifth of a fight:
// it buys the repair state the time of one cut in five, and nothing more.

import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain } from '../ironbloom/src/loop.js';

const PER_CONFIG = Number(process.argv[2] || 8);
const dt = WORLD.dt;
const cap = RULES.round_time * 4 + 20;

const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];
const PAIRS = [['susanoo', 'jupiter'], ['jupiter', 'apollo'], ['susanoo', 'apollo']];
const CONFIGS = [
  { name: 'mirror', mine: 'Mend', foe: 'Mend' },
  { name: 'press', mine: 'Mend', foe: 'Tend' },
];
const ARMS = ['on', 'off'];

// The same seed in both arms, so a difference is the guard and not the roll of a
// brain's variation. mulberry32: small, deterministic, no dependency.
function seeded(seed) {
  let a = seed >>> 0;
  return () => {
    a = (a + 0x6d2b79f5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

// `take_hit` computes the guard itself, so the value used is on the body when it
// returns. hp is the tissue's own total, so the difference is the damage applied.
function watch_hits(body, rec) {
  const orig = body.take_hit.bind(body);
  body.take_hit = (args) => {
    const before = body.hp;
    const hands_idle = body.hands.every((h) => h.phase === 'idle');
    const stance = hands_idle && !body.drawing ? (body.want_guard || 0) * 0.30 : 0;
    const landed = orig(args);
    if (landed === false) return landed;           // a mirror sends it back
    const dmg = Math.max(0, before - body.hp);
    rec.hits.push({ dmg, guard: body.guarding, stance });
    rec.damage += dmg;
    if (stance > 0 && Math.abs(body.guarding - stance) < 1e-9) rec.covered++;
    if (body.hp <= 0) rec.ko++;
    return landed;
  };
}

function run(config, arm, seed) {
  Math.random = seeded(seed);
  const ids = PAIRS[seed % PAIRS.length];
  const match = new Match(cls(ids[0]), cls(ids[1]), null, { level: 3, player_side: -1 });
  match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3), { pin: null }));
  match.brains[0].pin = config.mine;
  match.brains[1].pin = config.foe;
  for (const b of match.brains) b.reset();

  // the instrumented side is the one held in Mend; in the mirror that is side 0
  const me = match.fighters[0];
  const rec = { hits: [], damage: 0, covered: 0, ko: 0 };
  watch_hits(me, rec);

  // ARM "off": the loop still writes shape.guard, and the body never hears it.
  const brain = match.brains[0];
  const axes = brain.axes.bind(brain);
  brain.axes = (self, foe, d) => {
    const ax = axes(self, foe, d);
    if (arm === 'off') self.want_guard = 0;
    return ax;
  };

  let t = 0, fightTime = 0, rounds = 0;
  while (match.state !== 'done' && t < cap) {
    const was = match.state;
    match.step(dt);
    t += dt;
    if (match.state === 'fight') {
      fightTime += dt;
      if (was !== 'fight') rounds++;
    }
  }
  return { ...rec, fightTime, rounds };
}

const sum = (xs) => xs.reduce((a, b) => a + b, 0);
const rows = [];

for (const config of CONFIGS) {
  for (const arm of ARMS) {
    const recs = [];
    for (let m = 0; m < PER_CONFIG; m++) recs.push(run(config, arm, 1000 + m));
    const hits = recs.flatMap((r) => r.hits);
    const dmg = sum(hits.map((h) => h.dmg));
    const time = sum(recs.map((r) => r.fightTime));
    rows.push({
      config: config.name,
      arm,
      matches: recs.length,
      rounds: sum(recs.map((r) => r.rounds)),
      hits: hits.length,
      dmg,
      perHit: hits.length ? dmg / hits.length : 0,
      perSec: time ? dmg / time : 0,
      guard: hits.length ? sum(hits.map((h) => h.guard)) / hits.length : 0,
      covered: sum(recs.map((r) => r.covered)),
      kos: sum(recs.map((r) => r.ko)),
      time,
    });
  }
}

const f = (n, w = 6, d = 2) => Number(n).toFixed(d).padStart(w);
console.log(`\n${PER_CONFIG} matches per arm per config, level 3, both sides pinned, ${dt.toFixed(4)} s/frame\n`);
console.log('config   guard   matches  rounds   hits   dmg taken   dmg/hit   dmg/s   mean guard on hit   stance-bound hits   KOs');
for (const r of rows) {
  const share = r.hits ? `${r.covered} (${(100 * r.covered / r.hits).toFixed(0)}%)` : '0 (0%)';
  console.log(
    `${r.config.padEnd(8)} ${r.arm.padEnd(6)} ${String(r.matches).padStart(7)} ${String(r.rounds).padStart(7)} `
    + `${String(r.hits).padStart(6)} ${f(r.dmg, 11, 0)} ${f(r.perHit, 10)} ${f(r.perSec, 7)} ${f(r.guard, 19)} ${share.padStart(19)} ${String(r.kos).padStart(4)}`,
  );
}

const get = (config, arm) => rows.find((r) => r.config === config && r.arm === arm);
console.log('\nwhat the forearm is worth, arm on vs off:');
for (const c of CONFIGS) {
  const on = get(c.name, 'on'), off = get(c.name, 'off');
  const d = (a, b, key) => (b[key] ? (100 * (1 - a[key] / b[key])).toFixed(1) : 'n/a');
  console.log(
    `  ${c.name.padEnd(7)} dmg/hit ${on.perHit.toFixed(2)} vs ${off.perHit.toFixed(2)}  `
    + `(${d(on, off, 'perHit')}% less per blow)   dmg/s ${on.perSec.toFixed(2)} vs ${off.perSec.toFixed(2)}  `
    + `(${d(on, off, 'perSec')}% less per second)   hits ${on.hits} vs ${off.hits}`,
  );
}
