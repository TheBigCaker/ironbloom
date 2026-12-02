// Where does each side of a mirror spend its round?
import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD } from '../ironbloom/src/config.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => { x = (Math.imul(x, 1664525) + 1013904223) >>> 0; return x / 4294967296; };
}
const id = process.argv[2] || 'persephone';
const N = Number(process.argv[3] || 40);
const idx = CLASSES.findIndex((c) => c.id === id);
const t0 = {}, t1 = {};
const hits0 = { n: 0 }, hits1 = { n: 0 };
for (let b = 0; b < N; b++) {
  seed(0x9e3779b9 ^ Math.imul(b + 1, 2654435761) ^ Math.imul(idx * 4 + idx + 1, 7919));
  const m = new Match(CLASSES[idx], CLASSES[idx], null, { level: 1, player_side: -1 });
  let t = 0;
  while (m.state !== 'done' && t < 70) {
    m.step(WORLD.dt); t += WORLD.dt;
    for (const e of m.events) {
      if (e.type === 'hit') { if (e.hit.attacker === m.a) hits0.n++; else hits1.n++; }
    }
    m.events.length = 0;
    const m0 = m.brains[0] && m.brains[0].mode;
    const m1 = m.brains[1] && m.brains[1].mode;
    if (m0) t0[m0] = (t0[m0] || 0) + WORLD.dt;
    if (m1) t1[m1] = (t1[m1] || 0) + WORLD.dt;
  }
}
const norm = (o) => Object.fromEntries(Object.entries(o).sort((a, b) => b[1] - a[1]).map(([k, v]) => [k, +(v / N).toFixed(1)]));
console.log(id, 'hits', hits0.n, hits1.n);
console.log('side0', JSON.stringify(norm(t0)));
console.log('side1', JSON.stringify(norm(t1)));
