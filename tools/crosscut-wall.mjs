// THE BRAMBLE'S SHARE OF A ROUND.
//
// A wall is a decision, not a clock: it stands until her torch or somebody else's
// steel takes it down. So the question is not "how long is it allowed to live" but
// "what does it actually buy her" — and that is four numbers, all measured here:
//
//   wall life     how long one seed stands, and how many walls a round gets
//   wall up       what share of the round has a bramble in it
//   attacks eaten the hp of incoming cuts and shots the wall spends in her place
//   held out      how long a body is physically pushed out of the wall
//   hp healed     what the blood bank gives back, and how often it is spent at a
//                 full bar (a harvest cut taken when she is whole heals nothing)
//
//   node tools/crosscut-wall.mjs
//
// The wall's health is hers point for point (both sides of the exchange are in the
// match: bramble_cut gives back `take × BRAMBLE.graft`, and section 26 of
// crosscut-sim pins a full drain at BRAMBLE.hp of wall → BRAMBLE.hp of bar, capped by
// her ceiling). A wall standing at the bell goes back to the seed, so a life here is
// never longer than the round it was planted in.
import { CLASSES, WORLD, BRAMBLE } from '../crosscut/src/config.js';
import { Match } from '../crosscut/src/match.js';
import { Anatomy } from '../crosscut/src/tissue.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

const SEEDS = [0x9e3779b9, 7, 1234];
const HERS = CLASSES.findIndex((c) => c.id === 'persephone');

// The only caller of Anatomy.heal is bramble_cut, so every call is her wall paying
// her body back. Count the ones that actually moved the bar: a cut taken at full
// health costs her the wall and heals nothing.
const healed = { calls: 0, hp: 0 };
const real_heal = Anatomy.prototype.heal;
Anatomy.prototype.heal = function (power) {
  const was = this.hp();
  const out = real_heal.call(this, power);
  if (this.hp() > was) { healed.calls++; healed.hp += this.hp() - was; }
  return out;
};

const agg = {
  matches: 0, rounds: 0, fight_s: 0, up_s: 0,
  planted: 0, lives: [], eaten: 0, harvest_cuts: 0, bank_s: 0,
  held_s: 0, runs: [], run: 0,
  downs: 0, burns: 0, drains: 0, standing_at_bell: 0, damage_taken: 0,
  chains: 0, chain_hp: 0, chain_hits: 0, burns_mid: 0,
};

for (const s of SEEDS) {
  seed(s);
  for (let foe = 0; foe < CLASSES.length; foe++) {
    if (foe === HERS) continue;
    const m = new Match(CLASSES[HERS], CLASSES[foe], null, { level: 1, player_side: -1 });
    agg.matches++;
    const seen = new Map();          // wall → { at, hp }
    let t = 0;
    let was_fight = m.state === 'fight';
    let prev_hp = m.a.hp;
    while (m.state !== 'done' && t < 60) {
      const n0 = m.events.length;
      m.step(WORLD.dt);
      t += WORLD.dt;
      const fighting = m.state === 'fight';
      if (fighting) agg.fight_s += WORLD.dt;
      if (fighting && m.walls.length) agg.up_s += WORLD.dt;
      // how much of the round she spends walking to and cutting her own wall: the
      // policy's cost is paid in seconds she is not fighting with
      if (fighting && m.brains[0]
          && (m.brains[0].mode === 'harvest' || m.brains[0].mode === 'reclaim')) agg.bank_s += WORLD.dt;
      if (fighting && m.a.hp < prev_hp) agg.damage_taken += prev_hp - m.a.hp;
      prev_hp = m.a.hp;

      for (let k = n0; k < m.events.length; k++) {
        const e = m.events[k];
        if (e.type === 'wall_hit' || e.type === 'wall_stop') agg.eaten += e.dmg || 0;
        else if (e.type === 'wall_harvest') agg.harvest_cuts++;
        else if (e.type === 'wall_down') {
          // killed for good, and the seed with it: his steel, or her own cut taking
          // the last of it — the two are the same death
          if (e.by === 'own') agg.drains++; else agg.downs++;
        }
        else if (e.type === 'wall_gone') {              // the torch: the seed is home
          agg.burns++;
          // ...and taken while his string was still live on it: the brain reading the
          // combo rather than waiting for the blow that would have killed the seed
          if (e.wall && e.wall.chain
              && (e.wall.t || 0) - e.wall.chain.at <= BRAMBLE.chain_window) agg.burns_mid++;
        }
        else if (e.type === 'wall_chain') {            // the string that broke it, on her
          agg.chains++;
          agg.chain_hp += e.dmg || 0;
          agg.chain_hits += e.hits || 0;
        }
      }

      let held = false;
      for (const w of m.walls) {
        let rec = seen.get(w);
        if (!rec) { rec = { at: t, hp: w.hp }; seen.set(w, rec); agg.planted++; }
        rec.hp = Math.min(rec.hp, w.hp);
        for (const f of m.fighters) {
          if (f === w.owner) continue;
          if (Math.abs(f.x - w.x) < 0.34) {
            held = true;
            agg.held_s += WORLD.dt;
            agg.run += WORLD.dt;
          }
        }
      }
      if (!held && agg.run > 0) { agg.runs.push(+agg.run.toFixed(2)); agg.run = 0; }

      // the round ends: whatever is standing is thrown away by setup_round
      if (was_fight && m.state !== 'fight') {
        for (const [w, rec] of seen) {
          agg.lives.push(+(t - rec.at).toFixed(2));
          if (rec.hp > 0) agg.standing_at_bell++;
          seen.delete(w);
        }
      }
      // killed or burned mid-round
      for (const [w, rec] of seen) {
        if (m.walls.includes(w)) continue;
        agg.lives.push(+(t - rec.at).toFixed(2));
        seen.delete(w);
      }
      was_fight = fighting;
      if (!fighting) prev_hp = m.a.hp;
    }
    for (const [, rec] of seen) agg.lives.push(+(t - rec.at).toFixed(2));
    agg.rounds += m.round;
  }
}
Anatomy.prototype.heal = real_heal;

const mean = (a) => (a.length ? +(a.reduce((n, x) => n + x, 0) / a.length).toFixed(2) : 0);
const max = (a) => (a.length ? +Math.max(...a).toFixed(2) : 0);
const rounds = agg.rounds || 1;
const pct = (v) => `${(v * 100).toFixed(1)}%`;

const stat = {
  matches: agg.matches,
  rounds: agg.rounds,
  round_seconds: +(agg.fight_s / rounds).toFixed(1),
  walls_per_round: +(agg.planted / rounds).toFixed(2),
  wall_life_mean_s: mean(agg.lives),
  wall_life_max_s: max(agg.lives),
  wall_up_share: +(agg.up_s / agg.fight_s).toFixed(2),
  attacks_eaten_per_round: +(agg.eaten / rounds).toFixed(1),
  held_out_s_per_round: +(agg.held_s / rounds).toFixed(2),
  held_out_share: +(agg.held_s / agg.fight_s).toFixed(3),
  held_out_runs_per_round: +(agg.runs.length / rounds).toFixed(1),
  held_out_run_mean_s: mean(agg.runs),
  held_out_run_max_s: max(agg.runs),
  harvest_cuts_per_round: +(agg.harvest_cuts / rounds).toFixed(2),
  bank_share: +(agg.bank_s / agg.fight_s).toFixed(3),
  harvest_cuts_total: agg.harvest_cuts,
  harvest_cuts_paid: healed.calls,
  hp_healed_per_round: +(healed.hp / rounds).toFixed(2),
  hp_healed_share_of_bar_per_round: +(healed.hp / rounds / 100).toFixed(3),
  hp_healed_per_paid_cut: +(healed.hp / Math.max(1, healed.calls)).toFixed(2),
  damage_taken_per_round: +(agg.damage_taken / rounds).toFixed(1),
  heal_as_share_of_damage: +(healed.hp / Math.max(0.01, agg.damage_taken)).toFixed(3),
  walls_cut_down: agg.downs,
  walls_burned_by_her: agg.burns,
  walls_killed_by_her_hand: agg.drains,
  chains_landed: agg.chains,
  chain_hp_total: +agg.chain_hp.toFixed(1),
  chain_hp_per_round: +(agg.chain_hp / rounds).toFixed(2),
  chain_hp_per_chain: +(agg.chain_hp / Math.max(1, agg.chains)).toFixed(2),
  chain_hits_mean: +(agg.chain_hits / Math.max(1, agg.chains)).toFixed(2),
  burns_mid_string: agg.burns_mid,
  walls_standing_at_bell: agg.standing_at_bell,
};

console.log(`the bramble over ${stat.rounds} rounds in ${stat.matches} AI matches ` +
  `(${stat.round_seconds}s of fighting each)\n`);
console.log(`wall life      ${stat.wall_life_mean_s}s mean, ${stat.wall_life_max_s}s longest, ` +
  `${stat.walls_per_round} walls a round`);
console.log(`wall up        ${pct(stat.wall_up_share)} of the round`);
console.log(`attacks eaten  ${stat.attacks_eaten_per_round} hp of cuts and shots a round`);
console.log(`held out       ${stat.held_out_s_per_round}s a round (${pct(stat.held_out_share)}), ` +
  `${stat.held_out_runs_per_round} pushes, ${stat.held_out_run_mean_s}s each, ${stat.held_out_run_max_s}s longest`);
console.log(`bank time      ${pct(stat.bank_share)} of the round walking to, cutting and burning her own wall`);
console.log(`hp healed      ${stat.hp_healed_per_round} a round (${pct(stat.hp_healed_share_of_bar_per_round)} of her bar), ` +
  `${stat.harvest_cuts_per_round} harvest cuts, ${stat.harvest_cuts_paid} of them paid — ` +
  `${stat.hp_healed_per_paid_cut} hp each, against ${stat.damage_taken_per_round} hp taken`);
console.log(`down           ${stat.walls_cut_down} cut down by the enemy, ` +
  `${stat.walls_killed_by_her_hand} killed by her own hand (seed gone with it), ` +
  `${stat.walls_burned_by_her} burned for the seed, ${stat.walls_standing_at_bell} still up at the bell`);
console.log(`chain          ${stat.chains_landed} strings landed, ${stat.chain_hp_per_round} hp a round, ` +
  `${stat.chain_hp_per_chain} hp each (${stat.chain_hits_mean} hits a string, ` +
  `${BRAMBLE.chain_len} the most one carries), against ${stat.damage_taken_per_round} hp taken`);
console.log(`burned mid     ${stat.burns_mid_string} of her ${stat.walls_burned_by_her} burns were taken ` +
  `while his string was still live on the wall`);
console.log(`\n${JSON.stringify(stat)}`);
