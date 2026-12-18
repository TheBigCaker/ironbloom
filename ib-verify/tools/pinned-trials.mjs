// CONTROLLED TRIALS: ONE LOOP STATE, NO SWITCHING, OPEN RANGE.
//
//   node tools/pinned-trials.mjs [matchesPerPair]
//
// The natural-play measurement (tools/close-by-state.mjs) bins each body's
// progress by whatever state the loop happened to be in, and that is confounded:
// a state is not only a command, it is also a moment. Repose is held through the
// lulls at open range, when the inner brain is walking in freely; Tend lands in the
// middle of an exchange. So Repose closing faster than Tend in play says nothing
// about the two commands.
//
// This pins the loop. Both brains are the same bots at the same level, the
// chemistry is the same kernel, and the ONLY difference between rows is the state
// the loop holds. Nothing switches, so nothing has to be explained away. Each round
// starts at the spawn distance, and the row records how fast each body closed while
// the pair was still at range, whether they ever made contact, and the gap left at
// six seconds.

import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, RULES } from '../ironbloom/src/config.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain, SHAPE, STEPS } from '../ironbloom/src/loop.js';

const PER_PAIR = Number(process.argv[2] || 3);
const OPEN = 1.4;      // "at open range"
const LOOK = 6;        // seconds from the bell for the gap reading
const dt = WORLD.dt;
const cap = RULES.round_time * 4 + 20;

const cls = (id) => CLASSES.find((c) => c.id === id) || CLASSES[0];

function trial(stepA, stepB) {
  const out = {
    pair: `${stepA} / ${stepB}`, rounds: 0, frames: 0,
    close: [0, 0], secs: [0, 0], gapAt6: 0, gapN: 0, contacts: 0, contactTime: 0,
  };
  for (let m = 0; m < PER_PAIR; m++) {
    const ids = [['susanoo', 'jupiter'], ['jupiter', 'apollo'], ['susanoo', 'apollo']][m % 3];
    const match = new Match(cls(ids[0]), cls(ids[1]), null, { level: 3, player_side: -1 });
    match.brains = match.brains.map((b) => new LoopBrain(b || new Brain(3), { pin: null }));
    match.brains[0].pin = stepA;
    match.brains[1].pin = stepB;
    for (const b of match.brains) b.reset();

    let t = 0, rt = 0, prev = null, inFight = false, contacted = false, contactAt = 0;
    while (match.state !== 'done' && t < cap) {
      match.step(dt);
      t += dt;
      if (match.state !== 'fight') { inFight = false; prev = null; continue; }
      if (!inFight) { inFight = true; rt = 0; contacted = false; prev = null; out.rounds++; }
      rt += dt;
      const [a, b] = match.fighters;
      const gap = Math.abs(b.x - a.x);
      if (prev) {
        if (!contacted && gap <= OPEN) { contacted = true; contactAt = rt; out.contacts++; out.contactTime += contactAt; }
        if (gap > OPEN && prev.gap > OPEN && rt <= 9) {
          out.frames++;
          out.close[0] += ((a.x - prev.a) * (Math.sign(b.x - a.x) || 1)) / dt * dt;
          out.close[1] += ((b.x - prev.b) * (Math.sign(a.x - b.x) || -1)) / dt * dt;
          out.secs[0] += dt; out.secs[1] += dt;
        }
        if (!out.gapN && rt >= LOOK) { out.gapAt6 = gap; out.gapN = 1; }
      }
      prev = { a: a.x, b: b.x, gap };
    }
  }
  return out;
}

const rows = [];
// mirrors: the same state on both sides, so each row is one command against itself
for (const s of STEPS) rows.push(trial(s, s));
// and the questions worth asking directly
const cross = [['Tend', 'Submit'], ['Repose', 'Submit'], ['Tend', 'Repose'], ['Mend', 'Tend']];
for (const [a, b] of cross) rows.push(trial(a, b));

const fmt = (n, w = 6) => Number(n).toFixed(2).padStart(w);
console.log(`\n${PER_PAIR} matches per row, level 3, both sides pinned, spawn ${OPEN * 2} m+\n`);
console.log('pair               rounds  ranged-frames   closes L / R (m/s)   gap @6s   contact');
for (const r of rows) {
  const cl = r.secs[0] ? r.close[0] / r.secs[0] : 0;
  const cr = r.secs[1] ? r.close[1] / r.secs[1] : 0;
  const ct = r.contacts ? `${(r.contactTime / r.contacts).toFixed(1)}s (${r.contacts}/${r.rounds})` : `never (0/${r.rounds})`;
  console.log(`${r.pair.padEnd(18)} ${String(r.rounds).padStart(5)} ${String(r.frames).padStart(13)}   ${fmt(cl)} / ${fmt(cr)}      ${fmt(r.gapAt6)}    ${ct}`);
}

const get = (p) => rows.find((r) => r.pair === p);
const rate = (r) => (r.secs[0] ? r.close[0] / r.secs[0] : 0);
const mirror = (s) => rate(get(`${s} / ${s}`));
console.log('\nmirror rows, one number per state:');
for (const s of STEPS) console.log(`  ${s.padEnd(8)} ${(mirror(s) >= 0 ? '+' : '') + mirror(s).toFixed(3)} m/s   advance ${SHAPE[s].advance}`);

const tend = mirror('Tend'), submit = mirror('Submit'), repose = mirror('Repose');
console.log(`\nTend - Submit = ${(tend - submit).toFixed(3)} m/s`);
console.log(`Repose ${repose > tend ? 'closes FASTER than' : 'closes slower than'} Tend by ${Math.abs(repose - tend).toFixed(3)} m/s`);
const crossRepose = get('Repose / Submit');
console.log(`Repose vs Submit head to head: ${rate(crossRepose).toFixed(3)} vs ${(crossRepose.secs[1] ? crossRepose.close[1] / crossRepose.secs[1] : 0).toFixed(3)} m/s`);
