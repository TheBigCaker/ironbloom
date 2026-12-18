// WHO WINS, AND DOES THE SPAWN DECIDE IT?
//
//   node tools/win-rates.mjs [matchesPerOrdering]
//
// Every unordered class pairing is played both ways round, so each matchup gets
// the same number of matches with each chassis on the left spawn. That matters:
// the match resolves the left body's hit first on half the frames to keep a
// same-frame exchange honest, and a one-sided ordering turns that into a win rate
// that looks like a class advantage.
//
// The loop runs on both brains, at level 3, as it does in play.

import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain } from '../ironbloom/src/loop.js';

const N = Number(process.argv[2] || 4);
const dt = WORLD.dt;
const cap = RULES.round_time * 4 + 20;

const ids = CLASSES.map((c) => c.id);
const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];

function play(idA, idB) {
  const match = new Match(cls(idA), cls(idB), null, { level: 3, player_side: -1 });
  match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3)));
  for (const b of match.brains) b.reset();
  let t = 0;
  while (match.state !== 'done' && t < cap) { match.step(dt); t += dt; }
  return {
    winner: match.winner, // 0 = left body, 1 = right body
    rounds: match.round,
    seconds: t,
    ko: match.a.hp <= 0 || match.b.hp <= 0,
  };
}

const left = Object.fromEntries(ids.map((i) => [i, { w: 0, l: 0, ko: 0, rounds: 0, secs: 0, n: 0 }]));
const sideWins = [0, 0];
const pairs = [];

for (let i = 0; i < ids.length; i++) {
  for (let j = 0; j < ids.length; j++) {
    if (i === j) continue;
    const A = ids[i], B = ids[j];
    const rec = { a: A, b: B, w: 0, l: 0, ko: 0, rounds: 0, secs: 0 };
    for (let m = 0; m < N; m++) {
      const r = play(A, B);
      rec.rounds += r.rounds; rec.secs += r.seconds;
      if (r.ko) rec.ko++;
      left[A].n++; left[B].n++;
      left[A].rounds += r.rounds; left[B].rounds += r.rounds;
      left[A].secs += r.seconds; left[B].secs += r.seconds;
      if (r.winner === 0) {
        rec.w++; sideWins[0]++;
        left[A].w++; left[B].l++;
      } else {
        rec.l++; sideWins[1]++;
        left[B].w++; left[A].l++;
      }
      if (r.ko) { left[A].ko++; left[B].ko++; }
    }
    pairs.push(rec);
  }
}

console.log(`\n${N} matches per ordering, every pairing played both ways round, level 3, loop on both brains\n`);
console.log('matchup (left vs right)      left   right   avg rounds   avg length   KO rate');
for (const p of pairs) {
  const n = p.w + p.l;
  console.log(`${(p.a + ' vs ' + p.b).padEnd(28)} ${String(p.w).padStart(4)}   ${String(p.l).padStart(5)}   ${(p.rounds / n).toFixed(1).padStart(10)}   ${(p.secs / n).toFixed(1).padStart(8)}s   ${(100 * p.ko / n).toFixed(0).padStart(5)}%`);
}

console.log('\nchassis           matches   wins   losses   win rate   avg rounds');
const table = ids.map((id) => {
  const s = left[id];
  return [id, s.n, s.w, s.l, s.w / Math.max(1, s.w + s.l), s.rounds / Math.max(1, s.n)];
}).sort((x, y) => y[4] - x[4]);
for (const [id, n, w, l, rate, rounds] of table) {
  const bar = '#'.repeat(Math.round(rate * 30));
  console.log(`${id.padEnd(16)} ${String(n).padStart(6)}  ${String(w).padStart(5)}   ${String(l).padStart(6)}   ${(100 * rate).toFixed(1).padStart(6)}%   ${rounds.toFixed(1).padStart(8)}  ${bar}`);
}

const tot = sideWins[0] + sideWins[1];
console.log(`\nspawn: left ${sideWins[0]} (${(100 * sideWins[0] / tot).toFixed(1)}%)  right ${sideWins[1]} (${(100 * sideWins[1] / tot).toFixed(1)}%)  over ${tot} matches`);
