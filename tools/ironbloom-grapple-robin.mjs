// The grapple-only roundrobin. David's order: sims with really no weapon, just
// grappling. Match bare strips the belts, the wings and the seed; the fists are
// read out of the fight (the empty grip's boxing line stays for every other
// mode); what is left is two bodies, the holds, the throws and the roll-outs.
// Same harness as ironbloom-roundrobin: both seats, twelve matches a seat.
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Match } from '../ironbloom/src/match.js';
import { Brain } from '../ironbloom/src/brain.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}
seed(0x9e3779b9);

const cls = (id) => CLASSES.find((c) => c.id === id);
const out = { pairings: {}, totals: { holds: 0, throws: 0, misses: 0, holdsSeconds: 0, fightSeconds: 0, throwDmg: 0, otherDmg: 0, kos: 0, timeDecisions: 0 } };
const mean = (a) => (a.length ? a.reduce((n, m) => n + m, 0) / a.length : 0);

for (let i = 0; i < CLASSES.length; i++) {
  for (let j = 0; j < CLASSES.length; j++) {
    if (i === j) continue;
    const key = `${CLASSES[i].id} v ${CLASSES[j].id}`;
    const wins = {};
    const holds = [], throws = [], clinch = [], holdLen = [], secs = [];
    let holdsN = 0, throwsN = 0, missN = 0, throwDmg = 0, otherDmg = 0, kos = 0, timed = 0;
    for (let n = 0; n < 12; n++) {
      const m = new Match(cls(CLASSES[i].id), cls(CLASSES[j].id), null, { level: 3, player_side: -1, bare: true });
      m.brains = m.brains.map((b) => new Brain(3));
      for (const b of m.brains) b.reset();
      let t = 0, hold = 0, hs = null, hl = [];
      while (m.state !== 'done' && t < RULES.round_time * 3 + 30) {
        m.step(WORLD.dt); t += WORLD.dt;
        const gripping = (m.a.grapple && m.a.grapple.phase === 'grip') || (m.b.grapple && m.b.grapple.phase === 'grip');
        if (gripping) { hold += WORLD.dt; if (hs === null) hs = t; }
        else if (hs !== null) { hl.push(t - hs); hs = null; }
      }
      for (const e of m.events) {
        if (e.type === 'grapple') holdsN++;
        else if (e.type === 'grapple_throw') { throwsN++; throwDmg += e.power; }
        else if (e.type === 'grapple_miss') missN++;
        else if (e.type === 'hit') otherDmg += e.hit.power || 0;
      }
      if (m.winner != null) {
        const w = m.fighters[m.winner].cls.id;
        wins[w] = (wins[w] || 0) + 1;
        if (m.fighters[1 - m.winner].hp <= 0) kos++; else timed++;
      }
      holds.push(holdsN); throws.push(throwsN); clinch.push((hold / t) * 100); holdLen.push(...hl); secs.push(t);
      out.totals.holds += holdsN; out.totals.throws += throwsN; out.totals.misses += missN;
      out.totals.holdsSeconds += hold; out.totals.fightSeconds += t;
      out.totals.throwDmg += throwDmg; out.totals.otherDmg += otherDmg;
      out.totals.kos += kos; out.totals.timeDecisions += timed;
      holdsN = 0; throwsN = 0; missN = 0; throwDmg = 0; otherDmg = 0; kos = 0; timed = 0;
    }
    out.pairings[key] = {
      wins,
      holds_per_fight: +mean(holds).toFixed(1),
      throws_per_fight: +mean(throws).toFixed(1),
      clinch_pct: +mean(clinch).toFixed(0),
      mean_hold_s: +mean(holdLen).toFixed(1),
      seconds: +mean(secs).toFixed(0),
    };
  }
}

console.log(JSON.stringify(out, null, 1));
