// Where the damage actually goes: melee power landed, arrows landed, and how much
// of a body's integrity each side took off the other.
// node tools/ironbloom-dmg.mjs apollo persephone
import { CLASSES } from '../ironbloom/src/config.js';
import { Match } from '../ironbloom/src/match.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

const name = (id) => CLASSES.findIndex((c) => c.id === id);
const a = name(process.argv[2] || 'apollo');
const b = name(process.argv[3] || 'persephone');

for (const s of [0x9e3779b9, 7, 1234]) {
  seed(s);
  const m = new Match(CLASSES[a], CLASSES[b], null, { level: 1, player_side: -1 });
  let t = 0;
  while (m.state !== 'done' && t < 70) { m.step(1 / 120); t += 1 / 120; }
  const dmg = [0, 0], melee = [0, 0], arrows = [0, 0], arrowP = [0, 0];
  for (const e of m.events) {
    if (e.type === 'hit') { const i = e.hit.attacker === m.a ? 0 : 1; melee[i]++; dmg[i] += e.hit.power; }
    if (e.type === 'shot_hit') {
      const i = e.shot.owner === m.a ? 0 : 1;
      arrows[i]++; arrowP[i] += e.power; dmg[i] += e.power;
    }
  }
  console.log(JSON.stringify({
    seed: s, winner: m.winner === 0 ? m.a.cls.id : m.b.cls.id,
    seconds: +t.toFixed(1),
    A: { id: m.a.cls.id, hp: +m.a.hp.toFixed(1), melee: melee[0], arrows: arrows[0], dmg: +dmg[0].toFixed(1) },
    B: { id: m.b.cls.id, hp: +m.b.hp.toFixed(1), melee: melee[1], arrows: arrows[1], dmg: +dmg[1].toFixed(1) },
    arrow_power: [+arrowP[0].toFixed(1), +arrowP[1].toFixed(1)],
  }));
}
