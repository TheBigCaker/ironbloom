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
//   node tools/ironbloom-wall.mjs            the shipped bramble
//   node tools/ironbloom-wall.mjs --hp 55    an explicit arm, never a leftover
//   node tools/ironbloom-wall.mjs --bare     and the same matches with planting off
//
// WHICH WALL IS BEING MEASURED IS EITHER THE SHIPPED ONE OR AN EXPLICIT --hp. There is
// no third state: a comparison arm has to be typed out on the command line, so a number
// from an old experiment can never be mistaken for the live tuning.
//
// --bare IS THE ONLY HONEST WAY TO ASK "IS THE WALL WORTH IT": identical seeds and foes,
// the same brain, no planting. It reports the round rate, the clock, her damage a second
// and her swings a second for both arms, because a wall that absorbs blows but halves
// her output is not a wall she is better off planting.
//
// The wall's health is hers point for point (both sides of the exchange are in the
// match: bramble_cut gives back `take × BRAMBLE.graft`, and section 26 of
// ironbloom-sim pins a full drain at BRAMBLE.hp of wall → BRAMBLE.hp of bar, capped by
// her ceiling). A wall standing at the bell goes back to the seed, so a life here is
// never longer than the round it was planted in.
import { CLASSES, WORLD, BRAMBLE } from '../ironbloom/src/config.js';
import { Match } from '../ironbloom/src/match.js';
import { Anatomy } from '../ironbloom/src/tissue.js';
import { Fighter } from '../ironbloom/src/body.js';

function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

const SEEDS = [0x9e3779b9, 7, 1234, 0xdeadbeef, 99, 2024];
const HERS = CLASSES.findIndex((c) => c.id === 'persephone');

const SHIPPED = BRAMBLE.hp;
const ARGS = process.argv.slice(2);
const HP = (() => {
  const i = ARGS.findIndex((a) => a === '--hp');
  const raw = i >= 0 ? ARGS[i + 1] : (ARGS.find((a) => a.startsWith('--hp=')) || '').slice(5);
  const n = Number(raw);
  return raw !== '' && Number.isFinite(n) && n > 0 ? n : SHIPPED;
})();
const BARE = ARGS.includes('--bare');
BRAMBLE.hp = HP;

const real_heal = Anatomy.prototype.heal;
const real_hit = Fighter.prototype.take_hit;
const real_plant = Match.prototype.plant_wall;
let probe = null;                  // the body counts of the match being stepped

// The only caller of Anatomy.heal is bramble_cut, so every call is her wall paying
// her body back. Count the ones that actually moved the bar: a cut taken at full
// health costs her the wall and heals nothing.
function measure(off) {
  const healed = { calls: 0, hp: 0 };
  const agg = {
    matches: 0, rounds: 0, rounds_won: 0, fight_s: 0, up_s: 0,
    planted: 0, lives: [], eaten: 0, harvest_cuts: 0, bank_s: 0,
    held_s: 0, runs: [], run: 0,
    downs: 0, burns: 0, drains: 0, standing_at_bell: 0, damage_taken: 0,
    chains: 0, chain_hp: 0, chain_hits: 0, burns_mid: 0,
    swings: 0, dealt: 0, dealt_n: 0, taken: 0, taken_n: 0, tier_s: {},
  };

  Anatomy.prototype.heal = function (power) {
    const was = this.hp();
    const out = real_heal.call(this, power);
    if (this.hp() > was) { healed.calls++; healed.hp += this.hp() - was; }
    return out;
  };
  Fighter.prototype.take_hit = function (h) {
    const out = real_hit.call(this, h);
    if (probe && h && h.from) {
      if (h.from === probe.a && this === probe.b) { agg.dealt += h.power || 0; agg.dealt_n++; }
      else if (h.from === probe.b && this === probe.a) { agg.taken += h.power || 0; agg.taken_n++; }
    }
    return out;
  };
  Match.prototype.plant_wall = off ? () => false : real_plant;

  for (const s of SEEDS) {
    seed(s);
    for (let foe = 0; foe < CLASSES.length; foe++) {
      if (foe === HERS) continue;
      const m = new Match(CLASSES[HERS], CLASSES[foe], null, { level: 1, player_side: -1 });
      probe = m;
      agg.matches++;
      const seen = new Map();          // wall → { at, hp }
      let t = 0;
      let was_fight = m.state === 'fight';
      let prev_hp = m.a.hp;
      // a best-of-three can run three 45 s rounds plus the breaks: the cap has to be
      // above that or the longest rounds are silently cut out of the sample
      while (m.state !== 'done' && t < 200) {
        const prev = [m.a.hands[0].phase, m.a.hands[1].phase];
        const n0 = m.events.length;
        m.step(WORLD.dt);
        t += WORLD.dt;
        const fighting = m.state === 'fight';
        if (fighting) {
          agg.fight_s += WORLD.dt;
          agg.tier_s[m.a.anodos] = (agg.tier_s[m.a.anodos] || 0) + WORLD.dt;
          for (let i = 0; i < 2; i++) {
            if (m.a.hands[i].phase === 'extend' && prev[i] !== 'extend') agg.swings++;
          }
        }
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

        // the round ends: whatever is standing goes back to the seed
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
      agg.rounds_won += m.wins[0];
    }
  }
  Anatomy.prototype.heal = real_heal;
  Fighter.prototype.take_hit = real_hit;
  Match.prototype.plant_wall = real_plant;
  probe = null;

  const mean = (a) => (a.length ? +(a.reduce((n, x) => n + x, 0) / a.length).toFixed(2) : 0);
  const max = (a) => (a.length ? +Math.max(...a).toFixed(2) : 0);
  const rounds = agg.rounds || 1;
  const top2 = (agg.tier_s[1] || 0) + (agg.tier_s[2] || 0);
  return {
    wall_hp: HP,
    wall_hp_shipped: SHIPPED,
    wall: !off,
    matches: agg.matches,
    rounds: agg.rounds,
    rounds_won: agg.rounds_won,
    round_win_share: +(agg.rounds_won / rounds).toFixed(2),
    round_seconds: +(agg.fight_s / rounds).toFixed(1),
    her_hp_per_s: +(agg.dealt / agg.fight_s).toFixed(1),
    his_hp_per_s: +(agg.taken / agg.fight_s).toFixed(1),
    her_hp_per_hit: +(agg.dealt / Math.max(1, agg.dealt_n)).toFixed(1),
    his_hp_per_hit: +(agg.taken / Math.max(1, agg.taken_n)).toFixed(1),
    her_swings_per_s: +(agg.swings / agg.fight_s).toFixed(2),
    hold_share_top_two_seeds: +(top2 / agg.fight_s).toFixed(2),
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
}

const pct = (v) => `${(v * 100).toFixed(0)}%`;
function report(stat, heading, json = true) {
  console.log(`${heading}\n`);
  console.log(`rounds won     ${stat.rounds_won}/${stat.rounds} (${pct(stat.round_win_share)}) in ` +
    `${stat.round_seconds}s of fighting each`);
  console.log(`her output     ${stat.her_hp_per_s} hp a second, ${stat.her_hp_per_hit} hp a hit, ` +
    `${stat.her_swings_per_s} swings a second`);
  console.log(`his output     ${stat.his_hp_per_s} hp a second, ${stat.his_hp_per_hit} hp a hit`);
  console.log(`her seasons    whole bar (seeds 1-2) ${pct(stat.hold_share_top_two_seeds)} of the round`);
  if (!stat.wall) {
    if (json) console.log(`\n${JSON.stringify(stat)}`);
    return;
  }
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
  if (json) console.log(`\n${JSON.stringify(stat)}`);
}

const on = measure(false);
report(on, `the bramble at ${HP} hp` + (HP === SHIPPED ? ' (shipped)' : ` (flagged arm; shipped is ${SHIPPED})`) +
  ` over ${on.rounds} rounds in ${on.matches} AI matches (level 1, ${SEEDS.length} seeds)`, false);

if (BARE) {
  const bare = measure(true);
  report(bare, `\n${'-'.repeat(72)}\nthe same ${bare.rounds} rounds with no wall at all ` +
    `(${bare.matches} matches, identical seeds and foes)`, false);
  const d = (a, b, unit = '') => `${a} → ${b}${unit} (${b >= a ? '+' : ''}${(b - a).toFixed(2)})`;
  console.log(`\n${'-'.repeat(72)}\nwhat the wall is worth, wall on → off:`);
  console.log(`  rounds won     ${pct(on.round_win_share)} → ${pct(bare.round_win_share)} ` +
    `(${on.rounds_won}/${on.rounds} → ${bare.rounds_won}/${bare.rounds})`);
  console.log(`  round clock    ${d(on.round_seconds, bare.round_seconds, 's')}`);
  console.log(`  her output     ${d(on.her_hp_per_s, bare.her_hp_per_s, ' hp/s')}`);
  console.log(`  his output     ${d(on.his_hp_per_s, bare.his_hp_per_s, ' hp/s')}`);
  console.log(`  her swings     ${d(on.her_swings_per_s, bare.her_swings_per_s, '/s')}`);
  console.log(`  her power      ${d(on.her_hp_per_hit, bare.her_hp_per_hit, ' hp a hit')}`);
  console.log(`  whole bar      ${d(on.hold_share_top_two_seeds, bare.hold_share_top_two_seeds, ' of the round')}`);
  // one JSON line last, whichever arms were run
  console.log(`\n${JSON.stringify({ wall: on, bare })}`);
} else {
  console.log(`\n${JSON.stringify(on)}`);
}

