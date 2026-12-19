// scratch: state shares + belief, without the guards, to tune the coupling
import { Match } from './ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from './ironbloom/src/config.js';
import { Brain } from './ironbloom/src/brain.js';
import { LoopBrain, STEPS, deficits, affect_of } from './ironbloom/src/loop.js';
import { Belief } from './ironbloom/src/coupling.js';

const MODE = process.argv[2] || 'both';
if (MODE === 'noinputs') Belief.prototype.inputs = (b = {}) => ({ ...b });
if (MODE === 'noprior') Belief.prototype.observe = function (axes) { this.posterior = { ...this.prior }; return this.posterior; };

const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];
const dt = WORLD.dt, cap = RULES.round_time * 4 + 20;
const count = Object.fromEntries(STEPS.map((s) => [s, 0]));
const prior = { engage: 0, line: 0, round: 0, posture: 0 };
let frames = 0;

for (const [A, B] of [['susanoo', 'jupiter'], ['jupiter', 'apollo']]) {
  const m = new Match(cls(A), cls(B), null, { level: 3, player_side: -1 });
  m.brains = m.brains.map((b) => new LoopBrain(b || new Brain(3)));
  for (const b of m.brains) b.reset();
  let t = 0;
  while (m.state !== 'done' && t < cap) {
    m.step(dt); t += dt;
    if (m.state !== 'fight') continue;
    for (const [i, br] of m.brains.entries()) {
      if (!br || !br.loop) continue;
      count[br.loop.step]++; frames++;
      for (const k of Object.keys(prior)) prior[k] += br.belief.prior[k];
    }
  }
}
const total = STEPS.reduce((n, s) => n + count[s], 0);
console.log('frames', total);
console.log('pooled :', STEPS.map((s) => `${s} ${(100 * count[s] / total).toFixed(1)}%`).join('  '));
console.log('prior  :', Object.entries(prior).map(([k, v]) => `${k} ${(v / frames).toFixed(3)}`).join('  '));
