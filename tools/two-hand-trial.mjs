// THE TWO-HANDED NUMBERS, RE-MEASURED AFTER THE LEAD/OFF CORRECTION.
//
//   node tools/two-hand-trial.mjs
//
// The split gave the FRONT hand the power (1.05) and the back hand the speed (0.95),
// against both the config's own header — "the front hand guides a cut; the back hand
// is the one that puts weight into it" — and grip_of(), which calls the back hand the
// power hand. It is now the other way round. Two things follow, and both are here:
//
//   1. every two-handed weapon's cut, hand by hand, old split vs corrected. Exact:
//      one cut through begin_cut() on a body that cannot be unbalanced, no RNG.
//   2. seeded matches, old split vs corrected, so the size of the change is in wins
//      and in round length rather than in a coefficient nobody can feel.
import { CLASSES, WEAPONS, HANDS, WORLD } from '../ironbloom/src/config.js';
// importing the control layer is what applies the corrected split to HANDS
import '../ironbloom/src/controls.js';
import { Fighter } from '../ironbloom/src/body.js';
import { Match } from '../ironbloom/src/match.js';
import { Brain } from '../ironbloom/src/brain.js';
import { LoopBrain } from '../ironbloom/src/loop.js';

const OLD = { lead: { power: 1.05, slow: 1.06 }, off: { power: 0.95, slow: 0.93 } };
const NEW = { lead: { ...HANDS.lead }, off: { ...HANDS.off } };

function use(s) {
  Object.assign(HANDS.lead, s.lead);
  Object.assign(HANDS.off, s.off);
}

const f4 = (n) => Number(n).toFixed(4);
const pct = (n) => `${n >= 0 ? '+' : ''}${(n * 100).toFixed(1)}%`;

// One cut through the real machinery: balanced, edged, fed, and with nothing else in
// the hands — the only variable is which hand drives and what the split is worth.
function cut_of(id, hand, both) {
  const cls = CLASSES.find((c) => c.loadout.includes(id));
  const f = new Fighter({ cls, x: 0, facing: 1 });
  const slot = f.slots.findIndex((s) => s.id === id);
  f.hold[0] = { slot, state: 'held' };
  f.slots[slot].on = 'hand';
  f.hold[1] = both ? { slot, state: 'grip' } : { slot: -1, state: 'free' };
  f.steadied = 10;
  f.parts = f.measure();
  const h = f.hands[hand];
  f.begin_cut(h, { x: 1, y: 0 }, hand);
  return { power: h.power, slow: h.slow, cut: h.cut };
}

const ids = [...new Set(CLASSES.flatMap((c) => c.loadout))]
  .filter((id) => WEAPONS[id] && WEAPONS[id].two_hand);

console.log('\nTWO-HANDED CUTS — front hand vs back hand, shipped split vs corrected\n');
console.log('weapon        hand    cut        shipped power / slow     corrected power / slow   power change');
for (const id of ids) {
  for (const [hand, label] of [[0, 'front'], [1, 'back']]) {
    use(OLD);
    const o = cut_of(id, hand, true);
    use(NEW);
    const n = cut_of(id, hand, true);
    console.log(
      `${id.padEnd(13)} ${label.padEnd(6)} ${String(n.cut).padEnd(10)} `
      + `${f4(o.power)} / ${f4(o.slow)}         ${f4(n.power)} / ${f4(n.slow)}          `
      + `${pct(n.power / o.power - 1).padStart(8)}`,
    );
  }
}

console.log('\nONE-HANDED, for scale — the split does not apply, grip_of does\n');
for (const id of ids) {
  use(NEW);
  const drive = cut_of(id, 0, false);
  const cls = CLASSES.find((c) => c.loadout.includes(id));
  const f = new Fighter({ cls, x: 0, facing: 1 });
  const slot = f.slots.findIndex((s) => s.id === id);
  f.hold[0] = { slot, state: 'free' };      // the steering hand is the only hand on it
  f.slots[slot].on = 'hand';
  f.steadied = 10;
  f.parts = f.measure();
  const h = f.hands[0];
  f.begin_cut(h, { x: 1, y: 0 }, 0);
  console.log(`${id.padEnd(13)} one hand ${f4(drive.power)}   steering hand only ${f4(h.power)}   `
    + `(${pct(h.power / drive.power - 1)})`);
}

// THE SPLIT ONLY BITES HERE. `begin_cut` applies HANDS.lead / HANDS.off when BOTH
// hands are in `held` — each with its own weapon. A two-handed grip is `held` +
// `grip`, so grip_of() prices it and the per-hand split never runs, which is why the
// table above is identical between the two splits. Dual wield is the case the swap
// actually changes, and it is the case the split was written for.
console.log('\nDUAL WIELD — the only place the split applies (each hand its own weapon)\n');
console.log('body               hand    cut        shipped power / slow     corrected power / slow   power change');
for (const [id0, id1, cls_id] of [['kusanagi', 'totsuka', 'susanoo']]) {
  const cls = CLASSES.find((c) => c.id === cls_id);
  for (const [hand, label] of [[0, 'front'], [1, 'back']]) {
    const one = (which) => {
      const f = new Fighter({ cls, x: 0, facing: 1 });
      const s0 = f.slots.findIndex((s) => s.id === id0);
      const s1 = f.slots.findIndex((s) => s.id === id1);
      f.hold[0] = { slot: s0, state: 'held' };
      f.hold[1] = { slot: s1, state: 'held' };
      f.slots[s0].on = 'hand';
      f.slots[s1].on = 'hand';
      f.steadied = 10;
      f.parts = f.measure();
      const h = f.hands[which];
      f.begin_cut(h, { x: 1, y: 0 }, which);
      return { power: h.power, slow: h.slow, cut: h.cut };
    };
    use(OLD);
    const o = one(hand);
    use(NEW);
    const n = one(hand);
    console.log(
      `${(cls_id + ' ' + (hand === 0 ? id0 : id1)).padEnd(18)} ${label.padEnd(6)} ${String(n.cut).padEnd(10)} `
      + `${f4(o.power)} / ${f4(o.slow)}         ${f4(n.power)} / ${f4(n.slow)}          `
      + `${pct(n.power / o.power - 1).padStart(8)}`,
    );
  }
}

// ---------- and what it does to a fight --------------------------------------
function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

const SEEDS = [0x9e3779b9, 7];
const cap = 120;

function play(i, j) {
  const m = new Match(CLASSES[i], CLASSES[j], null, { level: 3, player_side: -1 });
  m.brains = m.brains.map((b) => new LoopBrain(b || new Brain(3)));
  for (const b of m.brains) b.reset();
  let t = 0;
  while (m.state !== 'done' && t < cap) { m.step(WORLD.dt); t += WORLD.dt; }
  return { winner: m.winner, seconds: t, ko: m.a.hp <= 0 || m.b.hp <= 0 };
}

function sweep() {
  const out = { wins: {}, left: 0, right: 0, secs: 0, kos: 0, n: 0 };
  for (const s of SEEDS) {
    seed(s);
    for (let i = 0; i < CLASSES.length; i++) {
      for (let j = i + 1; j < CLASSES.length; j++) {
        const r = play(i, j);
        const id = CLASSES[r.winner === 0 ? i : j].id;
        out.wins[id] = (out.wins[id] || 0) + 1;
        if (r.winner === 0) out.left++; else out.right++;
        out.secs += r.seconds;
        out.kos += r.ko ? 1 : 0;
        out.n++;
      }
    }
  }
  return out;
}

use(OLD);
const before = sweep();
use(NEW);
const after = sweep();

console.log(`\nMATCHES — ${before.n} per split, 2 seeds × 6 pairings, level 3, loop on both brains\n`);
console.log('split       left/right   mean round   KOs   wins by chassis');
for (const [tag, r] of [['shipped', before], ['corrected', after]]) {
  const wins = CLASSES.map((c) => `${c.id} ${r.wins[c.id] || 0}`).join('  ');
  console.log(`${tag.padEnd(11)} ${String(r.left).padStart(2)} / ${String(r.right).padStart(2)}      `
    + `${(r.secs / r.n).toFixed(1).padStart(6)}s    ${String(r.kos).padStart(2)}   ${wins}`);
}
console.log('\nThe split is a per-hand multiplier on an exchange where both hands are on one');
console.log('weapon. A body that never puts the second hand on the haft is untouched by it.');
