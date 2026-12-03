// Dump the RAW affect-channel values a fight produces, plus their deciles, so the
// loop can be read against the distribution instead of against 0..1.
//
//   node tools/dump-samples.mjs [matches] > /tmp/raw.json
import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain, affect_of } from '../ironbloom/src/loop.js';

const MT = Number(process.argv[2] || 4);
const dt = WORLD.dt;
const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];
const pairs = [['susanoo', 'jupiter'], ['jupiter', 'apollo'], ['apollo', 'persephone']];
const CH = ['arousal', 'stress', 'uninhibited', 'detached', 'sluggish', 'unsteady'];
const raw = (aff) => ({
  arousal: aff.a_arous,
  stress: aff.c_str,
  uninhibited: 1 - aff.g_inh,
  detached: 1 - aff.o_bond,
  sluggish: 1 - aff.d_drv,
  unsteady: 1 - aff.s_stab,
});
const out = [];

for (let m = 0; m < MT; m++) {
  const [A, B] = pairs[m % pairs.length];
  const match = new Match(cls(A), cls(B), null, { level: 3, player_side: -1 });
  match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3)));
  for (const b of match.brains) b.reset();
  let t = 0;
  const cap = RULES.round_time * 4 + 20;
  while (match.state !== 'done' && t < cap) {
    match.step(dt);
    t += dt;
    if (match.state !== 'fight') continue;
    for (const f of match.fighters) {
      const chem = f && f.tissue && f.tissue.chem;
      if (!chem || !chem.metrics) continue;
      const r = raw(affect_of(chem));
      out.push(CH.map((k) => +r[k].toFixed(4)));
    }
  }
}

const deciles = {};
for (let i = 0; i < CH.length; i++) {
  const s = out.map((v) => v[i]).sort((a, b) => a - b);
  deciles[CH[i]] = Array.from({ length: 11 }, (_, q) => +s[Math.min(s.length - 1, Math.round((q / 10) * (s.length - 1)))].toFixed(3));
}

process.stdout.write(JSON.stringify({ channels: CH, deciles, vectors: out }));
process.stderr.write(`${out.length} samples from ${MT} matches\n`);
process.stderr.write(JSON.stringify(deciles) + '\n');
