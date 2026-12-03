// DOES TEND CLOSE FASTER THAN SUBMIT?
//
// The ring can only answer this while there is distance to close: once the two
// bodies are inside half a metre the stance push-apart is doing the work and every
// state measures zero. So this samples every frame of several matches, keeps only
// the frames where the gap is still open, and bins each body's own progress toward
// its foe by the loop state that body was in at that frame.
//
//   node tools/close-by-state.mjs [matches]
//
// progress is metres per second along the line to the foe: positive closes, and
// it is measured on the body's own displacement, not on the gap, so a body walking
// in while its foe walks away still scores as closing.
//
// This is natural play, so it is confounded: a state is also a moment. Use
// tools/pinned-trials.mjs for the controlled version.

import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain } from '../ironbloom/src/loop.js';

const MATCHES = Number(process.argv[2] || 6);
// a frame counts only while the pair is still at range
const OPEN = 1.4;
const dt = WORLD.dt;
const cap = RULES.round_time * 4 + 20;

const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];
const bin = new Map();
const add = (step, prog) => {
  const b = bin.get(step) || { n: 0, secs: 0, prog: 0 };
  b.n++; b.secs += dt; b.prog += prog * dt;
  bin.set(step, b);
};

let frames = 0, openFrames = 0, rounds = 0;

for (let m = 0; m < MATCHES; m++) {
  const [A, B] = [['susanoo', 'jupiter'], ['jupiter', 'apollo'], ['susanoo', 'apollo']][m % 3];
  const match = new Match(cls(A), cls(B), null, { level: 3, player_side: -1 });
  match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3)));
  for (const b of match.brains) b.reset();

  let t = 0;
  let prev = null;
  let wasFight = false;
  while (match.state !== 'done' && t < cap) {
    match.step(dt);
    t += dt;
    if (match.state !== 'fight') { wasFight = false; prev = null; continue; }
    if (!wasFight) { rounds++; wasFight = true; prev = null; }
    const [a, b] = match.fighters;
    frames++;
    const gap = Math.abs(b.x - a.x);
    const cur = [a.x, b.x, gap];
    if (prev && prev[2] > OPEN && gap > OPEN * 0.7) {
      openFrames++;
      // each body's own displacement, signed toward its foe
      const toB = Math.sign(b.x - a.x) || 1;
      const toA = Math.sign(a.x - b.x) || -1;
      add(match.brains[0].loop.step, ((a.x - prev[0]) * toB) / dt);
      add(match.brains[1].loop.step, ((b.x - prev[1]) * toA) / dt);
    }
    prev = cur;
  }
}

const order = ['Tend', 'Rebuke', 'Redress', 'Subvert', 'Realign', 'Repose', 'Mend', 'Submit'];
console.log(`${MATCHES} matches, ${rounds} rounds, ${frames} fight frames, ${openFrames} at open range (> ${OPEN} m)\n`);
console.log('state      frames   secs   closes at');
for (const s of order) {
  const b = bin.get(s);
  if (!b) continue;
  const rate = b.prog / b.secs;
  const bar = rate >= 0 ? '#'.repeat(Math.min(24, Math.round(rate * 12))) : '.'.repeat(Math.min(24, Math.round(-rate * 12)));
  console.log(`${s.padEnd(9)} ${String(b.n).padStart(6)} ${b.secs.toFixed(1).padStart(6)}s ${rate >= 0 ? '+' : ''}${rate.toFixed(3)} m/s ${bar}`);
}
const tend = bin.get('Tend'), submit = bin.get('Submit');
if (tend && submit) {
  const r = (tend.prog / tend.secs) / (submit.prog / submit.secs);
  console.log(`\nTend closes ${r.toFixed(2)}x Submit's rate (${(tend.prog / tend.secs).toFixed(3)} vs ${(submit.prog / submit.secs).toFixed(3)} m/s)`);
}
