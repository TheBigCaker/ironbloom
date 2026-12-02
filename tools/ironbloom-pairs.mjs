// Every pairing, every seed, with enough detail to see WHY a titan loses.
// node tools/ironbloom-pairs.mjs [class]
import { CLASSES } from '../ironbloom/src/config.js';
import { simulate } from '../ironbloom/src/match.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

const SEEDS = [0x9e3779b9, 7, 1234];
const only = process.argv[2];
const rows = [];
for (const s of SEEDS) {
  seed(s);
  for (let i = 0; i < CLASSES.length; i++) {
    for (let j = i + 1; j < CLASSES.length; j++) {
      const r = simulate(i, j, 1, 70);
      rows.push({
        seed: s, a: CLASSES[i].id, b: CLASSES[j].id, winner: CLASSES[r.winner].id,
        seconds: +r.seconds.toFixed(1), strikes: r.stats.strikes, ranged: r.stats.ranged_hits,
        throws: r.stats.throws, cams: r.stats.cams, novas: r.stats.novas,
      });
    }
  }
}

const shown = only ? rows.filter((r) => r.a === only || r.b === only) : rows;
for (const r of shown) {
  console.log(`${r.a.padEnd(11)} v ${r.b.padEnd(11)} ${r.winner.padEnd(11)} ${String(r.seconds).padStart(5)}s  strikes ${r.strikes.join('/')}  ranged ${r.ranged}  cams ${r.cams}`);
}

const wins = {};
for (const r of rows) wins[r.winner] = (wins[r.winner] || 0) + 1;
console.log('\nwins', JSON.stringify(wins), 'of', rows.length);
