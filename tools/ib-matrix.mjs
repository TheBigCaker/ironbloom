// 100 battles a combo, every combo: the matrix the balance table is read off.
// usage: node tools/ib-matrix.mjs [all|mirror|cross] [battlesPerCombo]
import { simulate } from '../ironbloom/src/match.js';
import { CLASSES } from '../ironbloom/src/config.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

const which = process.argv[2] || 'all';
const N = Number(process.argv[3] || 100);
const out = [];
const t0 = Date.now();
for (let i = 0; i < CLASSES.length; i++) {
  for (let j = i; j < CLASSES.length; j++) {
    const mirror = i === j;
    if (which === 'mirror' && !mirror) continue;
    if (which === 'cross' && mirror) continue;
    let side0 = 0, side1 = 0, bad = 0, errors = 0, silent = 0, bell = 0;
    let secs = 0, minS = 1e9, maxS = 0, sa = 0, sb = 0, ranged = 0, throws = 0, cams = 0, novas = 0;
    const seen = new Set();
    let firstError = null;
    for (let b = 0; b < N; b++) {
      seed(0x9e3779b9 ^ Math.imul(b + 1, 2654435761) ^ Math.imul(i * 4 + j + 1, 7919));
      let r;
      try { r = simulate(i, j, 1, 70); }
      catch (e) { errors++; if (!firstError) firstError = e.message; continue; }
      if (r.winner !== i && r.winner !== j) bad++;
      if (r.side === 0) side0++; else if (r.side === 1) side1++; else bad++;
      if (!mirror && ((r.winner === i && r.side !== 0) || (r.winner === j && r.side !== 1))) bad++;
      seen.add(r.seconds);
      if (r.seconds >= 69.9) bell++;      // ran out the clock instead of ending on a KO
      secs += r.seconds; minS = Math.min(minS, r.seconds); maxS = Math.max(maxS, r.seconds);
      sa += r.stats.strikes[0]; sb += r.stats.strikes[1];
      ranged += r.stats.ranged_hits; throws += r.stats.throws; cams += r.stats.cams; novas += r.stats.novas;
      if (r.stats.strikes[0] + r.stats.strikes[1] + r.stats.ranged_hits === 0) silent++;
    }
    const row = {
      combo: mirror ? `${CLASSES[i].id} v ${CLASSES[j].id} (mirror)` : `${CLASSES[i].id} v ${CLASSES[j].id}`,
      type: mirror ? 'mirror' : 'cross',
      sideA_wins: side0, sideB_wins: side1, invalid: bad, errors,
      distinctDurations: seen.size,
      avgSeconds: +(secs / N).toFixed(1), minSeconds: +minS.toFixed(1), maxSeconds: +maxS.toFixed(1),
      strikesSideA: sa, strikesSideB: sb, rangedHits: ranged, throws, cams, novas,
      silentBattles: silent, bellBattles: bell,
    };
    if (firstError) row.firstError = firstError;
    out.push(row);
    console.log(JSON.stringify(row));
  }
}
console.log('SUMMARY ' + JSON.stringify({
  battlesPerCombo: N, combos: out.length, battles: out.length * N,
  wallSeconds: +((Date.now() - t0) / 1000).toFixed(1),
  totalInvalid: out.reduce((s, r) => s + r.invalid, 0),
  totalErrors: out.reduce((s, r) => s + r.errors, 0),
  totalSilent: out.reduce((s, r) => s + r.silentBattles, 0),
}));
