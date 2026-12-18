// WHAT IS THE STANCE GUARD WORTH? Two pinned trials.
//
//   node tools/mend-guard-trial.mjs [matchesPerConfig]     # arms: two separate fights
//   node tools/mend-guard-trial.mjs --toggle [rounds] [seed]   # arms: rounds of ONE fight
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
// TWO-ARM RESULT (24 matches per arm per config, level 3, same seeds in both arms):
//
//   config   arm    blows   dmg/blow   dmg/s   stance was the cover
//   mirror   on       336       4.33    0.85        74% of blows
//   mirror   off      303       5.12    0.95        —
//   press    on       342       4.28    1.13        87% of blows
//   press    off      290       5.35    1.32        —
//
// In press the forearm is worth 20% of every blow that lands and 15% of the
// damage taken per second; in the mirror, 15% and 11%. The arithmetic agrees with
// the mechanism: the stance is 0.24 where it binds, and it binds on 87% of the
// blows in press (0.87 x 0.24 = 21%), 74% in the mirror (0.74 x 0.24 = 18%). So
// the guard is worth about a fifth of a blow it covers, not a fifth of a fight:
// it buys the repair state the time of one cut in five, and nothing more.
//
// --toggle: THE SAME FIGHT, SWITCHED AT THE BELL.
//
// Two arms are two fights. They run the same seeds, but the "on" match and the
// "off" match each carry their own bout to its own end, so part of any difference
// between them is the two fights drifting — a different first exchange, a
// different KO. The toggle refuses to have two fights: ONE pinned match, and the
// stance is switched off at the bell and back on at the next, odd rounds on and
// even rounds off, through the same continuous stream of draws. `setup_round`
// builds a fresh pair of bodies each round, so the on round and the off round
// after it start level; what is compared is the fall of the blows, round against
// round, inside one fight.
//
// The fight is given enough rounds that the match cannot end before them
// (rounds_to_win is pushed past the schedule), so one arm cannot own the ending.
//
// TOGGLE RESULT (24 rounds per config, level 3, both pinned, one fight per config,
// run twice on different seeds — two fights, not two arms):
//
//   seed   config   arm    blows   dmg taken   dmg/blow   dmg/s   stance was the cover
//   1000   mirror   on       209         935       4.47    2.53        83 blows (40%)
//   1000   mirror   off      177         970       5.48    2.71        —
//   1000   press    on       211         958       4.54    5.03       176 blows (83%)
//   1000   press    off      178        1009       5.67    7.20        —
//   1001   mirror   on       257         930       3.62    2.02       199 blows (77%)
//   1001   mirror   off      240        1019       4.25    2.95        —
//   1001   press    on       262         974       3.72    3.89       228 blows (87%)
//   1001   press    off      220        1023       4.65    5.20        —
//
//   worth, same fight: press 19.9% and 20.0% less per blow; mirror 18.3% and 14.8%.
//   per second: press 30.1% and 25.2%; mirror 6.8% and 31.6%.
//
// Press reproduces the two-arm trial to a tenth — 20.0% there, 19.9% and 20.0% here —
// from a design whose arms cannot drift, so the effect belongs to the guard and not
// to the shape of the bout. It is also just the arithmetic: the stance binds on 83%
// and 87% of the blows in those two fights, and 0.83 x 0.24 = 19.9%, 0.87 x 0.24 =
// 20.9%. The mirror is noisier (40% and 77% binding, because a Mend against Mend
// spends more of its round with a hand on the weapon) and its 18.3% is above what
// 40% binding can buy, so the mirror is the weaker measurement of the two.
//
// The per-second column moves a lot for a reason worth keeping in mind: a guarded
// round also lasts longer, so damage per second is not a clean rate of exposure —
// most rounds here end on a KO at the same hp, which means more blows land when the
// guard covers. Per blow is the number to quote; per second is the shape of the round.

import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain } from '../ironbloom/src/loop.js';

const argv = process.argv.slice(2);
const TOGGLE = argv.includes('--toggle');
const nums = argv.filter((a) => !a.startsWith('--')).map(Number);
const N = Math.max(1, Math.floor(nums[0] || (TOGGLE ? 24 : 8)));  // matches per arm, or rounds of one fight
const SEED = Math.floor(nums[1] || 1000);   // the toggle's fight; another seed is another fight
const dt = WORLD.dt;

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
// The stance is read before the call: that is what the blow met.
function watch_hits(body, rec) {
  const orig = body.take_hit.bind(body);
  body.take_hit = (args) => {
    const before = body.hp;
    const stance = body.stance_guard;
    const landed = orig(args);
    if (landed === false) return landed;           // a mirror sends it back
    const dmg = Math.max(0, before - body.hp);
    rec.hits.push({ dmg, guard: body.guarding, stance, from: body.guard_from });
    rec.damage += dmg;
    // the body decides which guard held the blow; the trial only reads the label,
    // so 0.24 from the stance and 0.24 from a board are never counted as the same hit
    if (body.guard_from === 'stance') rec.covered++;
    if (body.hp <= 0) rec.ko++;
    return landed;
  };
}

// Both brains pinned, one seed for the whole match.
function pinned(config, seed, rounds = RULES.rounds_to_win) {
  Math.random = seeded(seed);
  const ids = PAIRS[((seed % PAIRS.length) + PAIRS.length) % PAIRS.length];
  const match = new Match(cls(ids[0]), cls(ids[1]), null, { level: 3, player_side: -1, rounds });
  match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3), { pin: null }));
  match.brains[0].pin = config.mine;
  match.brains[1].pin = config.foe;
  for (const b of match.brains) b.reset();
  return match;
}

// The stance term is the only thing the arms differ in: the loop still writes
// shape.guard, and arm "off" zeroes it on the body after the write.
function stance_switch(match) {
  const brain = match.brains[0];
  const axes = brain.axes.bind(brain);
  const state = { arm: 'on' };
  brain.axes = (self, foe, d) => {
    const ax = axes(self, foe, d);
    if (state.arm === 'off') self.want_guard = 0;
    return ax;
  };
  return state;
}

function run_pair(config, arm, seed) {
  const match = pinned(config, seed);
  const me = match.fighters[0];
  const rec = { hits: [], damage: 0, covered: 0, ko: 0 };
  watch_hits(me, rec);
  stance_switch(match).arm = arm;

  const cap = RULES.round_time * 4 + 20;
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
  return { ...rec, time: fightTime, rounds };   // agg() reads `time`, so name it that
}

// One fight. The guard is decided per round, at the bell, and holds for the round.
function run_toggle(config, rounds_wanted, seed, watch = true) {
  const match = pinned(config, seed, rounds_wanted + 1);   // cannot end before the schedule
  const sw = stance_switch(match);
  const recs = [];
  let rec = null, watched = null, t = 0;
  const cap = RULES.round_time * rounds_wanted + 30;

  while (match.round <= rounds_wanted && match.state !== 'done' && t < cap) {
    if (match.a !== watched) {
      // a new round: a fresh pair of bodies, so the arm starts level
      watched = match.a;
      rec = {
        round: match.round,
        arm: match.round % 2 === 1 ? 'on' : 'off',
        hits: [], damage: 0, covered: 0, time: 0, ended: 'time',
        hp0: watched.hp, hp_end: watched.hp,   // the books, with or without the watcher
      };
      if (watch) watch_hits(watched, rec);
      recs.push(rec);
      sw.arm = rec.arm;                    // switched between rounds, never inside one
    }
    const was = match.state;
    match.step(dt);
    t += dt;
    if (match.state === 'fight') rec.time += dt;
    if (was === 'fight' && match.state !== 'fight') {
      rec.hp_end = watched.hp;
      rec.ended = match.timer <= 0 ? 'time' : watched.hp <= 0 || watched.ko ? 'ko' : 'foe down';
    }
  }
  // a round the cap stopped before the bell never ended: count what it took and
  // say so, rather than leaving it looking like a round that lost nothing
  if (rec && match.state === 'fight' && rec.round === match.round) {
    rec.hp_end = watched.hp;
    rec.ended = 'cut';
  }
  return recs;
}

const sum = (xs) => xs.reduce((a, b) => a + b, 0);
const agg = (recs) => {
  const hits = recs.flatMap((r) => r.hits);
  const dmg = sum(hits.map((h) => h.dmg));
  const time = sum(recs.map((r) => r.time));
  return {
    rounds: recs.length,
    hits: hits.length,
    dmg,
    time,
    perHit: hits.length ? dmg / hits.length : 0,
    perSec: time ? dmg / time : 0,
    guard: hits.length ? sum(hits.map((h) => h.guard)) / hits.length : 0,
    covered: sum(recs.map((r) => r.covered)),
  };
};
// a guarded round also lasts longer, so per second can go either way: say which
const less = (on, off, key) => {
  if (!off[key]) return 'n/a';
  const d = 100 * (1 - on[key] / off[key]);
  return d >= 0 ? `${d.toFixed(1)}% less` : `${(-d).toFixed(1)}% more`;
};
const f = (n, w = 6, d = 2) => Number(n).toFixed(d).padStart(w);
// an aggregate carries a hit count, a round carries the hits themselves
const share = (a) => {
  const hits = Array.isArray(a.hits) ? a.hits.length : a.hits || 0;
  return hits ? `${a.covered} (${(100 * a.covered / hits).toFixed(0)}%)` : '0 (0%)';
};

function pair_trial() {
  const rows = [];
  for (const config of CONFIGS) {
    for (const arm of ARMS) {
      const recs = [];
      for (let m = 0; m < N; m++) recs.push(run_pair(config, arm, 1000 + m));
      const a = agg(recs);
      rows.push({ config: config.name, arm, ...a, kos: sum(recs.map((r) => r.ko)) });
    }
  }

  console.log(`\n${N} matches per arm per config, level 3, both sides pinned, ${dt.toFixed(4)} s/frame\n`);
  console.log('config   guard   matches  rounds   hits   dmg taken   dmg/hit   dmg/s   mean guard on hit   stance-bound hits   KOs');
  for (const r of rows) {
    console.log(
      `${r.config.padEnd(8)} ${r.arm.padEnd(6)} ${String(N).padStart(7)} ${String(r.rounds).padStart(7)} `
      + `${String(r.hits).padStart(6)} ${f(r.dmg, 11, 0)} ${f(r.perHit, 10)} ${f(r.perSec, 7)} ${f(r.guard, 19)} ${share(r).padStart(19)} ${String(r.kos).padStart(4)}`,
    );
  }

  const get = (config, arm) => rows.find((r) => r.config === config && r.arm === arm);
  console.log('\nwhat the forearm is worth, arm on vs off:');
  for (const c of CONFIGS) {
    const on = get(c.name, 'on'), off = get(c.name, 'off');
    console.log(
      `  ${c.name.padEnd(7)} dmg/hit ${on.perHit.toFixed(2)} vs ${off.perHit.toFixed(2)}  `
      + `(${less(on, off, 'perHit')} per blow)   dmg/s ${on.perSec.toFixed(2)} vs ${off.perSec.toFixed(2)}  `
      + `(${less(on, off, 'perSec')} per second)   hits ${on.hits} vs ${off.hits}`,
    );
  }
}

function toggle_trial() {
  console.log(`\none pinned fight per config, ${N} rounds, guard switched at the bell (odd rounds on, even off), ${dt.toFixed(4)} s/frame\n`);
  const out = {};
  for (const config of CONFIGS) {
    const recs = run_toggle(config, N, SEED);
    out[config.name] = recs;

    console.log(`${config.name}: ${config.mine} held against ${config.foe}`);
    console.log('  round   guard   blows   dmg taken   dmg/blow   dmg/s   stance-bound   end');
    for (const r of recs) {
      const perHit = r.hits.length ? r.damage / r.hits.length : 0;
      const perSec = r.time ? r.damage / r.time : 0;
      console.log(
        `  ${String(r.round).padStart(5)}   ${r.arm.padEnd(6)} ${String(r.hits.length).padStart(6)} ${f(r.damage, 11, 0)} `
        + `${f(perHit, 10)} ${f(perSec, 7)} ${share(r).padStart(13)}   ${r.ended}`,
      );
    }
    const on = agg(recs.filter((r) => r.arm === 'on'));
    const off = agg(recs.filter((r) => r.arm === 'off'));
    console.log(
      `  same fight: on ${on.rounds} rounds ${on.hits} blows ${on.dmg.toFixed(0)} dmg (${on.perHit.toFixed(2)}/blow, ${on.perSec.toFixed(2)}/s, stance-bound ${share(on)})`
      + `   off ${off.rounds} rounds ${off.hits} blows ${off.dmg.toFixed(0)} dmg (${off.perHit.toFixed(2)}/blow, ${off.perSec.toFixed(2)}/s)`,
    );
    console.log(`  worth: ${less(on, off, 'perHit')} per blow, ${less(on, off, 'perSec')} per second\n`);
  }

  // A check the tool can make on itself: the same seed must reproduce the fight,
  // or the two arms of the toggle are not the same fight at all. (The per-blow
  // ledger only counts `take_hit`; a round also ends on damage that never came
  // through a blow, so the tissue's own loss is the number to compare here.)
  const taken = (recs) => sum(recs.map((r) => Math.max(0, r.hp0 - r.hp_end)));
  const again = run_toggle(CONFIGS[1], N, SEED, false);
  console.log(`same seed, same fight again: ${taken(again).toFixed(2)} damage taken — ${Math.abs(taken(again) - taken(out.press)) < 1e-6 ? 'identical' : 'DIFFERS'}`);
}

if (TOGGLE) toggle_trial(); else pair_trial();
