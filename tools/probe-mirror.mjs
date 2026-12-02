// where does the left-side edge still come from? count actions per side.
import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD } from '../ironbloom/src/config.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => { x = (Math.imul(x, 1664525) + 1013904223) >>> 0; return x / 4294967296; };
}

const id = process.argv[2] || 'persephone';
const N = Number(process.argv[3] || 100);
const idx = CLASSES.findIndex((c) => c.id === id);
const agg = {
  side0: 0, side1: 0, ko0: 0, ko1: 0, time0: 0, time1: 0,
  hits0: 0, hits1: 0, cams0: 0, cams1: 0, rolls0: 0, rolls1: 0, strafes0: 0, strafes1: 0,
  secs0: 0, secs1: 0, rounds0: 0, rounds1: 0,
};

for (let b = 0; b < N; b++) {
  seed(0x9e3779b9 ^ Math.imul(b + 1, 2654435761) ^ Math.imul(idx * 4 + idx + 1, 7919));
  const m = new Match(CLASSES[idx], CLASSES[idx], null, { level: 1, player_side: -1 });
  const lastA = { a: '', r: '', s: '' };
  let t = 0;
  const pre = { s0: 0, s1: 0, c0: 0, c1: 0 };
  const per = { hits0: 0, hits1: 0, cams0: 0, cams1: 0, rolls0: 0, rolls1: 0, strafes0: 0, strafes1: 0 };
  while (m.state !== 'done' && t < 70) {
    m.step(WORLD.dt); t += WORLD.dt;
    // count ability starts
    for (const [k, f] of [['0', m.a], ['1', m.b]]) {
      const la = f.last_ability;
      if (la === 'roll' && lastA[k] !== 'roll') per['rolls' + k]++;
      if ((la === 'strafe' || la === 'strafe') && lastA['s' + k] !== la) per['strafes' + k]++;
      lastA[k] = la;
      lastA['s' + k] = la;
    }
    for (const e of m.events) {
      if (e.type === 'hit') {
        if (e.hit.attacker === m.a) per.hits0++; else per.hits1++;
      }
      if (e.type === 'cam') { if (e.cam.winner === m.a) per.cams0++; else per.cams1++; }
    }
    m.events.length = 0;
  }
  const ko = m.a.ko || m.b.ko;
  const w = m.winner === 0 ? 0 : 1;
  agg['side' + w]++;
  if (ko) agg['ko' + w]++; else agg['time' + w]++;
  agg.secs0 += 0;
  for (const k of ['hits0', 'hits1', 'cams0', 'cams1', 'rolls0', 'rolls1', 'strafes0', 'strafes1']) agg[k] += per[k];
  agg.secs0 += t; agg.rounds0 += m.round;
}
console.log(id, JSON.stringify(agg));
