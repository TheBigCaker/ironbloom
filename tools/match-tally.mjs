// Play a full headless match with both bots running the dual loop and record how
// often each of the eight states is the one the bot is actually in.
//
//   node tools/match-tally.mjs [matches] [clsA] [clsB]
import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain, STEPS, deficits, affect_of } from '../ironbloom/src/loop.js';

const MT = Number(process.argv[2] || 3);
const A = process.argv[3] || 'susanoo';
const B = process.argv[4] || 'jupiter';
const dt = WORLD.dt;
const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];

const total = [Object.fromEntries(STEPS.map((s) => [s, 0])), Object.fromEntries(STEPS.map((s) => [s, 0]))];
const activeTotal = [Object.fromEntries(STEPS.map((s) => [s, 0])), Object.fromEntries(STEPS.map((s) => [s, 0]))];
const ranges = [{ arousal: [1, 0], stress: [1, 0], unsteady: [1, 0], sluggish: [1, 0] }, { arousal: [1, 0], stress: [1, 0], unsteady: [1, 0], sluggish: [1, 0] }];
const runs = [];

for (let m = 0; m < MT; m++) {
  const match = new Match(cls(A), cls(B), null, { level: 3, player_side: -1 });
  match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3)));
  for (const b of match.brains) b.reset();

  const count = [{}, {}];
  const active = [{}, {}];
  const quietN = [0, 0];
  const framesN = [0, 0];
  for (const s of STEPS) { active[0][s] = 0; active[1][s] = 0; }
  const seenOn = [];
  for (const s of STEPS) { count[0][s] = 0; count[1][s] = 0; }
  let t = 0, frames = 0;
  const cap = RULES.round_time * 4 + 20;
  while (match.state !== 'done' && t < cap) {
    match.step(dt);
    t += dt;
    frames++;
    // 'fight' frames only: the loop keeps its last state through a round break
    if (match.state !== 'fight') continue;
    for (let i = 0; i < 2; i++) {
      const br = match.brains[i];
      const step = br && br.loop ? br.loop.step : null;
      if (!step) continue;
      for (const k of Object.keys(ranges[i])) {
        const v = br && br.loop && br.loop.read ? br.loop.read[k] : null;
        if (typeof v !== 'number') continue;
        ranges[i][k][0] = Math.min(ranges[i][k][0], v);
        ranges[i][k][1] = Math.max(ranges[i][k][1], v);
      }
      // a quiet frame is one where no channel is above where a resting body sits:
      // the loop holds rather than decides there, so it is reported apart. The
      // active shares below are the loop's actual discrimination; the pooled ones
      // include the lulls a state happens to be holding when they arrive.
      let quiet = false;
      const ch = match.fighters[i] && match.fighters[i].tissue && match.fighters[i].tissue.chem;
      if (ch && ch.metrics) {
        const d = deficits(affect_of(ch));
        let mag = 0;
        for (const k of Object.keys(d)) mag += d[k] * d[k];
        quiet = mag < 1e-6;
        if (quiet) quietN[i]++;
      }
      framesN[i]++;
      count[i][step] = (count[i][step] || 0) + 1;
      total[i][step]++;
      if (!quiet) { active[i][step] = (active[i][step] || 0) + 1; activeTotal[i][step]++; }
    }
  }
  for (let i = 0; i < 2; i++) {
    const sum = STEPS.reduce((n, s) => n + count[i][s], 0) || 1;
    for (const s of STEPS) count[i][s] = +(100 * count[i][s] / sum).toFixed(1);
  }
  const br = match.brains;
  runs.push({
    match: m + 1, rounds: match.round, seconds: +t.toFixed(1), frames,
    winner: match.winner, hp: [+match.a.hp.toFixed(1), +match.b.hp.toFixed(1)],
    switches: [+(br[0].holds.switches || 0), +(br[1].holds.switches || 0)],
    quiet: [+(100 * quietN[0] / Math.max(1, framesN[0])).toFixed(1), +(100 * quietN[1] / Math.max(1, framesN[1])).toFixed(1)],
    a: count[0], b: count[1],
  });
}

const pct = (i) => {
  const sum = STEPS.reduce((n, s) => n + (total[i][s] || 0), 0) || 1;
  return STEPS.map((s) => [s, +((100 * (total[i][s] || 0)) / sum).toFixed(1)]);
};

console.log(`${A} (side 0, bot A) vs ${B} (side 1, bot B) — ${MT} full matches, dt ${dt}`);
for (const r of runs) {
  console.log(`\nmatch ${r.match}: ${r.rounds} rounds, ${r.seconds}s, winner side ${r.winner}, hp ${r.hp.join('/')}, state changes ${r.switches.join('/')}, quiet frames ${r.quiet.join('/')}%`);
  console.log('  A ', STEPS.map((s) => `${s} ${r.a[s]}`).join('  '));
  console.log('  B ', STEPS.map((s) => `${s} ${r.b[s]}`).join('  '));
}
console.log('\nALL MATCHES TOGETHER (% of fight frames)');
const bars = (v) => '#'.repeat(Math.max(0, Math.round(v / 2)));
for (const [i, who] of [[0, 'A'], [1, 'B']]) {
  const rows = pct(i);
  const sum = STEPS.reduce((n, s) => n + (total[i][s] || 0), 0);
  console.log(`  ${who}: ${sum} fight frames`);
  for (const [s, v] of rows) console.log(`  ${who}  ${s.padEnd(8)} ${String(v).padStart(5)}%  ${bars(v)}`);
  console.log(`  ${who}  never picked: ${rows.filter(([, v]) => v === 0).map(([s]) => s).join(', ') || 'none'}`);
  const act = STEPS.reduce((n, s) => n + activeTotal[i][s], 0) || 1;
  console.log(`  ${who}  decided frames only (${act} of ${sum}):`);
  for (const s of STEPS) {
    const v = (100 * activeTotal[i][s]) / act;
    console.log(`  ${who}    ${s.padEnd(8)} ${v.toFixed(1).padStart(5)}%  ${bars(v)}`);
  }
  const r = ranges[i];
  console.log(`  ${who}  channel range in play: ${Object.entries(r).map(([k, [lo, hi]]) => `${k} ${lo.toFixed(2)}..${hi.toFixed(2)}`).join('  ')}`);
}
