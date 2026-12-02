// Round robin: every titan against every other, BOTH seats, six fixed seeds.
// 6 pairs × 2 seats × 6 seeds = 72 matches. Deterministic, so a number here can be
// reproduced and argued with.
//   node tools/ironbloom-roundrobin.mjs
import { CLASSES } from '../ironbloom/src/config.js';
import { simulate } from '../ironbloom/src/match.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

const SEEDS = [0x9e3779b9, 7, 1234, 0xdeadbeef, 99, 2024];
const rows = [];
for (const s of SEEDS) {
  for (let i = 0; i < CLASSES.length; i++) {
    for (let j = i + 1; j < CLASSES.length; j++) {
      for (const seat of [0, 1]) {
        seed(s);
        const [ca, cb] = seat === 0 ? [i, j] : [j, i];
        const r = simulate(ca, cb, 1, 70);
        rows.push({
          seed: s, seat,
          a: CLASSES[ca].id, b: CLASSES[cb].id, winner: CLASSES[r.winner].id,
          seconds: r.seconds, cams: r.stats.cams, shot_cams: r.stats.shot_cams,
          storm_returns: r.stats.storm_returns,
          shots: r.stats.shots, ranged: r.stats.ranged_hits,
        });
      }
    }
  }
}

const per = {};
for (const c of CLASSES) per[c.id] = { w: 0, n: 0 };
for (const r of rows) {
  per[r.a].n++;
  per[r.b].n++;
  per[r.winner].w++;
}

console.log('titan        wins   share');
for (const c of CLASSES.slice().sort((x, y) => per[y.id].w - per[x.id].w)) {
  const p = per[c.id];
  console.log(`${c.id.padEnd(12)} ${String(p.w).padStart(2)}/${p.n}  ${Math.round((100 * p.w) / p.n)}%`);
}

// the cell the clinch work was for
for (const pair of [['susanoo', 'apollo'], ['susanoo', 'jupiter']]) {
  const cell = rows.filter((r) => (r.a === pair[0] && r.b === pair[1]) || (r.a === pair[1] && r.b === pair[0]));
  const wins = cell.filter((r) => r.winner === pair[0]).length;
  console.log(`\n${pair[0]} v ${pair[1]}: ${wins}/${cell.length} to ${pair[0]}` +
    `  (${(cell.reduce((s, r) => s + r.seconds, 0) / cell.length).toFixed(1)} s mean)`);
}

const dist = {};
for (const r of rows) {
  const k = r.a < r.b ? `${r.a} v ${r.b}` : `${r.b} v ${r.a}`;
  dist[k] = dist[k] || {};
  dist[k][r.winner] = (dist[k][r.winner] || 0) + 1;
}
console.log('\npairings (both seats, 12 matches each):');
for (const k in dist) console.log(`  ${k.padEnd(26)} ${JSON.stringify(dist[k])}`);

const cams = rows.reduce((s, r) => s + r.cams, 0);
const shot_cams = rows.reduce((s, r) => s + r.shot_cams, 0);
const storm_returns = rows.reduce((s, r) => s + r.storm_returns, 0);
const shots = rows.reduce((s, r) => s + r.shots, 0);
const ranged = rows.reduce((s, r) => s + r.ranged, 0);
console.log(`\n${rows.length} matches · cams ${cams} (shot cams ${shot_cams}) · storm returns ${storm_returns}`);
console.log(`arrows loosed ${shots} · projectiles landing ${ranged}`);
