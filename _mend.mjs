// scratch: what a body in Mend is actually doing, for the guard's conversion floor
import { Match } from './ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from './ironbloom/src/config.js';
import { Brain } from './ironbloom/src/brain.js';
import { LoopBrain } from './ironbloom/src/loop.js';

const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];
const dt = WORLD.dt;
const cap = RULES.round_time * 4 + 20;
const acc = { mend: { n: 0, hp: 0, str: 0 }, other: { n: 0, hp: 0, str: 0 } };

for (const [A, B] of [['susanoo', 'jupiter'], ['jupiter', 'apollo']]) {
  const match = new Match(cls(A), cls(B), null, { level: 3, player_side: -1 });
  match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3)));
  for (const b of match.brains) b.reset();
  const hp0 = [100, 100], st0 = [0, 0];
  let t = 0;
  while (match.state !== 'done' && t < cap) {
    match.step(dt);
    t += dt;
    if (match.state !== 'fight') continue;
    for (let i = 0; i < 2; i++) {
      const f = match.fighters[i], br = match.brains[i];
      if (!f || !f.tissue || !br || !br.loop) continue;
      const hp = f.tissue.hp(), str = (f.tissue.chem.metrics || {}).c_str || 0;
      const bucket = br.loop.step === 'Mend' ? acc.mend : acc.other;
      bucket.n++;
      bucket.hp += hp - hp0[i];
      bucket.str += str - st0[i];
      hp0[i] = hp; st0[i] = str;
    }
  }
}
for (const k of ['mend', 'other']) {
  const b = acc[k];
  console.log(k, 'frames', b.n, 'hp/frame', (b.hp / b.n).toFixed(5), 'stress/frame', (b.str / b.n).toFixed(6));
}
