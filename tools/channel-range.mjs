// What range does each of the six channels actually occupy in a fight?
//
//   node tools/channel-range.mjs [matches]
//
// The loop reads deficits off the kernel's metrics. Arousal and stability use
// their whole 0..1 range; stress and drive do not, and the drive deficit is high
// for the whole of a fight, so a signature that asks for those extremes can never
// be matched in play.
import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain, affect_of, deficits } from '../ironbloom/src/loop.js';

const MT = Number(process.argv[2] || 6);
const dt = WORLD.dt;
const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];
const CH = ['arousal', 'stress', 'uninhibited', 'detached', 'sluggish', 'unsteady'];

const samples = Object.fromEntries(CH.map((k) => [k, []]));
const pairs = [['susanoo', 'jupiter'], ['jupiter', 'apollo'], ['apollo', 'persephone']];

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
      const d = deficits(affect_of(chem));
      for (const k of CH) samples[k].push(d[k]);
    }
  }
}

const pctOf = (arr, q) => {
  const s = arr.slice().sort((x, y) => x - y);
  return s[Math.min(s.length - 1, Math.max(0, Math.round(q * (s.length - 1))))];
};

console.log(`${MT} matches, ${samples.arousal.length} body-samples`);
console.log('channel        min   p05   p50   p95   max     in 0..0.2   0.2..0.5   0.5..0.8   0.8..1');
for (const k of CH) {
  const a = samples[k];
  const share = (lo, hi) => (100 * a.filter((v) => v >= lo && v < hi).length / a.length).toFixed(0).padStart(4) + '%';
  console.log(
    k.padEnd(12),
    pctOf(a, 0).toFixed(2),
    pctOf(a, 0.05).toFixed(2),
    pctOf(a, 0.5).toFixed(2),
    pctOf(a, 0.95).toFixed(2),
    pctOf(a, 1).toFixed(2),
    '   ',
    share(0, 0.2), share(0.2, 0.5), share(0.5, 0.8), share(0.8, 1.01),
  );
}
