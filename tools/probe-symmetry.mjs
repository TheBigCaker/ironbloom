// A mirror with no randomness at all must stay a perfect mirror. When it stops
// being one, this prints the frame and the state that broke it.
import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD } from '../ironbloom/src/config.js';

Math.random = () => 0.5;   // no coin, no jitter: pure structure

const id = process.argv[2] || 'persephone';
const idx = CLASSES.findIndex((c) => c.id === id);
const m = new Match(CLASSES[idx], CLASSES[idx], null, { level: 1, player_side: -1 });

const snap = (f) => ({
  x: f.x, lane: f.lane, hp: f.hp, stun: +f.stun.toFixed(6), weight: f.weight,
  crouch: f.crouch, lean: f.lean, facing: f.facing,
  hands: f.hands.map((h) => `${h.phase}:${h.t.toFixed(4)}:${h.weapon}`).join('|'),
  feet: f.feet.map((ft) => `${ft.x.toFixed(6)}:${ft.y.toFixed(6)}:${ft.planted}`).join('|'),
});

let t = 0;
let reported = 0;
while (m.state !== 'done' && t < 30 && reported < 6) {
  m.step(WORLD.dt); t += WORLD.dt;
  const a = m.a, b = m.b;
  const problems = [];
  if (Math.abs(a.x + b.x) > 1e-9) problems.push(`x ${a.x.toFixed(6)} vs ${b.x.toFixed(6)}`);
  if (Math.abs(a.lane - b.lane) > 1e-9) problems.push(`lane ${a.lane.toFixed(6)} vs ${b.lane.toFixed(6)}`);
  if (Math.abs(a.hp - b.hp) > 1e-9) problems.push(`hp ${a.hp.toFixed(6)} vs ${b.hp.toFixed(6)}`);
  if (Math.abs(a.crouch - b.crouch) > 1e-9) problems.push(`crouch ${a.crouch.toFixed(6)} vs ${b.crouch.toFixed(6)}`);
  if (a.hands.map((h) => h.phase).join() !== b.hands.map((h) => h.phase).join()) {
    problems.push(`hands a=${a.hands.map((h) => h.phase + '@' + h.t.toFixed(3)).join(',')} b=${b.hands.map((h) => h.phase + '@' + h.t.toFixed(3)).join(',')}`);
  }
  if (problems.length) {
    reported++;
    console.log(`t=${t.toFixed(2)} frame`);
    console.log('  ', problems.join(' | '));
    console.log('  modes', m.brains[0].mode, '/', m.brains[1].mode);
    console.log('  A', JSON.stringify(snap(a)));
    console.log('  B', JSON.stringify(snap(b)));
  }
}
console.log('end', m.state, 'wins', m.wins, 't', t.toFixed(2));
