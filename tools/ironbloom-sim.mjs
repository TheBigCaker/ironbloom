// Headless simulation test. The match engine has no DOM, so every match here is
// played by the real rules at full speed: bodies, belts, arrows, cams, rounds.
//
// node tools/ironbloom-sim.mjs
import { CLASSES, WORLD, CAM, WEAPONS, STORM, HANDS, KEYS, UNARMED, CC, BRAMBLE, ANODOS, GRAPPLE, ROLL, roll_line, seed_tier_of } from '../ironbloom/src/config.js';
import { Fighter, resolve } from '../ironbloom/src/body.js';
import { Brain } from '../ironbloom/src/brain.js';
import { simulate, Match, cam_resolve } from '../ironbloom/src/match.js';
import { Tournament } from '../ironbloom/src/tournament.js';
import { wing_pose, wing_chain } from '../ironbloom/src/wings.js';
import { ANCHORS, reach_time } from '../ironbloom/src/anchor.js';

// Deterministic: the cam count is a statistic, and an unlucky seed must not be
// able to fail the suite. Same seeds, same matches, every run.
function seed(s) {
  let x = s >>> 0;
  Math.random = () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}
seed(0x9e3779b9);

const failures = [];
const out = {};
const fail = (m) => failures.push(m);
const dt = WORLD.dt;

const zero = () => ({
  x: 0, y: 0, yaw: 0, lh: false, rh: false, lf: false, rf: false, lk: false, rk: false,
  le: false, re: false, next: false, sheathe: false, reset: false, grab: false,
  lh_down: false, rh_down: false,
});

const hold = (opts) => ({ ...zero(), ...opts });

// ---- 1. every pairing resolves, and somebody lands something
const wins = new Array(CLASSES.length).fill(0);
const matrix = [];
let totalSeconds = 0;
let silent = 0;
let cams = 0;

// A cam is a rare event inside one fight and the count swings with the seed, so
// the bar is checked over several seeds and every pairing. No single unlucky
// fight can move the mean under it, and the worst seed is checked on its own.
const CAM_SEEDS = [0x9e3779b9, 7, 1234];
const per_seed = {};
for (const __s of CAM_SEEDS) {
  seed(__s);
  let seed_cams = 0;
for (let i = 0; i < CLASSES.length; i++) {
  for (let j = i + 1; j < CLASSES.length; j++) {
    const r = simulate(i, j, 1, 70);
    seed_cams += r.stats.cams;
    wins[r.winner]++;
    totalSeconds += r.seconds;
    cams += r.stats.cams;
    const landed = r.stats.strikes[0] + r.stats.strikes[1] + r.stats.ranged_hits;
    if (landed === 0) { silent++; fail(`${CLASSES[i].name} vs ${CLASSES[j].name}: nobody landed anything in ${r.seconds}s`); }
    if (r.winner !== i && r.winner !== j) fail(`${CLASSES[i].name} vs ${CLASSES[j].name}: winner ${r.winner} is neither fighter`);
    matrix.push({
      a: CLASSES[i].id, b: CLASSES[j].id, winner: CLASSES[r.winner].id,
      strikes: r.stats.strikes, ranged: r.stats.ranged_hits, thrown: r.stats.throws,
      cams: r.stats.cams, novas: r.stats.novas, seconds: r.seconds,
    });
  }
}
  per_seed[__s] = +(seed_cams / 6).toFixed(2);
}

out.pairings = matrix.length;
out.silentPairs = silent;
out.winSpread = Object.fromEntries(CLASSES.map((c, i) => [c.id, wins[i]]));
out.cams = cams;
out.camsPerMatch = +(cams / matrix.length).toFixed(2);
out.camsPerSeed = per_seed;
out.camWorstSeed = Math.min(...Object.values(per_seed));
out.averageMatchSeconds = +(totalSeconds / matrix.length).toFixed(1);
// "no block, camming instead" has to be visible in a round, not a curiosity
if (out.camsPerMatch < 1.5) fail(`only ${out.camsPerMatch} cams per match: the bind is too rare to see`);
if (out.camWorstSeed < 1.0) fail(`the worst seed produced ${out.camWorstSeed} cams per match`);
if (matrix.length !== 6 * CAM_SEEDS.length) fail(`expected ${6 * CAM_SEEDS.length} matches, ran ${matrix.length}`);

// ---- 2. ranged weapons are used — by the one titan whose kit has one
const bow = simulate(3, 1, 1, 70);   // apollo vs jupiter
out.bow = { shots: bow.stats.shots, rangedHits: bow.stats.ranged_hits, seconds: bow.seconds };
if (bow.stats.shots === 0) fail('apollo never loosed an arrow');

// Jupiter's belt is four hand weapons and no ranged: the board, the hammer, the
// longsword, the gladius. A thrown weapon is not part of the kit.
{
  const j = CLASSES[1];
  out.jupiter_belt = j.loadout.slice();
  if (out.jupiter_belt.length !== 4) fail(`jupiter carries ${out.jupiter_belt.length} weapons, not four`);
  const ranged = out.jupiter_belt.filter((id) => WEAPONS[id].type === 'throw' || WEAPONS[id].type === 'bow');
  if (ranged.length) fail(`jupiter still carries a ranged weapon: ${ranged.join(', ')}`);
  for (const id of ['hammer', 'longsword', 'gladius', 'aegis']) {
    if (!out.jupiter_belt.includes(id)) fail(`jupiter's kit is missing the ${id}`);
  }
  if (j.loadout[j.shield_slot] !== 'aegis') fail('the shield rule does not point at the board');
}

// ---- 3. rounds: a completed match is best of three
const m = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: -1, time: 20 });
let t = 0;
while (m.state !== 'done' && t < 150) { m.step(dt); t += dt; }
out.rounds = { state: m.state, wins: m.wins, round: m.round, winner: m.winner, seconds: +t.toFixed(1) };
if (m.state !== 'done') fail('best-of-three never finished in 150 s');
if (Math.max(...m.wins) !== 2) fail(`match ended at ${m.wins.join('-')}, not 2 wins`);

// ---- 4. the bracket: two wins on a four-wide draw
const tour = new Tournament(0);
const path = [];
for (let r = 0; r < 2; r++) {
  const res = tour.report(true);
  path.push({ round: tour.round, alive: tour.alive.length, result: res });
  if (res === 'defeat') fail('a reported win produced a defeat');
}
out.champion = { finished: tour.finished, champion: tour.champion, path };
if (tour.champion !== 0) fail('winning the draw did not make the player champion');
if (tour.alive.length !== 1) fail('bracket did not shrink to one');

// ---- 5. a loss ends the run
const lost = new Tournament(2);
const winFirst = lost.report(true);
const thenLose = lost.report(false);
out.defeat = { winFirst, thenLose, defeated: lost.defeated, finished: lost.finished };
if (thenLose !== 'defeat') fail('a loss did not end the tournament');

// ---- 6. the player's own fighter can be driven through the same command shape
const pm = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: 0, time: 20 });
for (let i = 0; i < 700; i++) pm.step(dt, zero());
out.idlePlayer = { hp: [+pm.a.hp.toFixed(1), +pm.b.hp.toFixed(1)], state: pm.state };
if (pm.a.hp >= 100) fail('the AI never landed on a player who stood still');

// ---- 7. THE WALK: 2.7 m in about a second
// Hold the stick one way and alternate the feet. The free leg swings, the chassis
// follows the limb — that is the whole movement model, so this is the direct proof.
{
  const w = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  let clock = 0;
  const startX = w.x;
  let samples = {};
  while (clock < 3.0) {
    const phase = Math.floor(clock / 0.5) % 2;
    const foot = clock % 0.5 < 0.44 ? phase : -1;  // one foot at a time, a beat apart
    w.update(hold({ x: 1, lf: foot === 0, rf: foot === 1 }));
    clock += dt;
    for (const mark of [0.5, 1.0, 2.0, 3.0]) {
      if (!samples[mark] && clock >= mark) samples[mark] = +(w.x - startX).toFixed(2);
    }
  }
  const at1 = samples[1.0];
  out.walk = { ...samples, speed_1s: +(at1 / 1.0).toFixed(2), hp: +w.hp.toFixed(1) };
  if (at1 < 2.7) fail(`held stick + alternating feet covered ${at1} m in 1 s, target 2.7 m`);
  if (at1 > 3.6) fail(`${at1} m in 1 s is past the brief: it should be about 2.7 m`);
  if (w.hp < 99) fail('walking cost integrity: the gait left its own support');
}

// ---- 7b. the knee is a movement input, not only a cut modifier
{
  const w = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  const startX = w.x;
  for (let i = 0; i < 60; i++) w.update(hold({ x: 1, lk: true }));
  const kneeWalk = +(w.x - startX).toFixed(2);
  out.kneeWalk = { metres_in_half_second: kneeWalk, hp: +w.hp.toFixed(1) };
  if (kneeWalk < 0.6) fail(`holding a knee and the stick only moved ${kneeWalk} m in 0.5 s`);
}

// ---- 8. CAMS: attack and defence are one movement
// A thrust taken up under a descending cut owns the inside and turns the cut.
{
  // Same chassis on both sides so the windups line up: the cam is about the line,
  // not about who happened to start first.
  const cm = new Match(CLASSES[0], CLASSES[0], null, { level: 1, player_side: 0, time: 20 });
  cm.brains[1] = { axes: () => zero(), reset() {} };
  cm.a.off_slot = -1;   // this test is about lines, not about a second blade
  cm.b.off_slot = -1;
  // everybody opens sheathed now, and a bind is two lines of steel: put the
  // grass-cutter in the hand before asking the two cuts to meet
  cm.a.hand_slot = 0;
  cm.b.hand_slot = 0;
  // close enough that the drawn steel actually crosses: a bind is two blades in
  // the same air, not two fighters in the same postcode
  cm.a.x = -0.8;
  cm.b.x = 0.8;
  for (const f of [cm.a, cm.b]) {
    f.feet[0].x = f.x - f.facing * 0.14;
    f.feet[1].x = f.x + f.facing * 0.32;
  }

  // A: elbow held, so the cut is a thrust up the inside. B: knee held, a descending cut.
  cm.a.elbows[1] = 1;
  cm.a.begin_cut(cm.a.hands[1], { x: 1, y: 0 }, 1);
  cm.b.knees[0] = 1;
  cm.b.begin_cut(cm.b.hands[1], { x: -1, y: 0 }, 1);

  let cam = null;
  let guard = 0;
  while (!cam && guard < 240) {
    cm.step(dt, zero());
    if (cm.stats.cams > 0) cam = cm.events.find((e) => e.type === 'cam');
    guard++;
  }

  out.cam = {
    cams: cm.stats.cams,
    winner: cam ? cam.cam.winner.cls.id : null,
    cut: cam ? cam.cam.cut : null,
    turned: cam ? cam.cam.turned : null,
    a_hand: cm.a.hands[1].phase,
    b_hand: cm.b.hands[1].phase,
    a_reversal: +cm.a.reversal.toFixed(2),
    b_cammed: +cm.b.cammed.toFixed(2),
    shock: cam ? cam.cam.shock : null,
    b_hp: +cm.b.hp.toFixed(1),
  };
  if (!cam) fail('a thrust and a descending cut in the same air never resolved as a cam');
  else {
    if (cam.cam.winner !== cm.a) fail('the descending cut won the bind against a thrust');
    if (cam.cam.turned !== 'overhead') fail(`the turned cut was ${cam.cam.turned}, expected overhead`);
    if (cm.b.hands[1].hasHit !== true) fail('a turned blade was still allowed to land');
    if (cm.a.reversal <= 0) fail('winning a cam granted no reversal');
    if (cm.b.cammed <= 0) fail('losing a cam left no cammed state on the loser');
    // a storm out and a lost bind: a little discharge, through the steel
    if (!(cam.cam.shock > 0)) fail('a lost bind in the storm did not discharge');
    if (!(cm.b.hp < 100)) fail('the discharge took nothing off the body that lost the bind');
  }
}

// ---- 9. a cam is a reversal: the winning cut carries the bonus into the next cut
{
  // the same body, the same weapon, one with the won bind and one without: the
  // ratio is the bonus, because the absolute power is the weapon's own
  const cut = (rev) => {
    const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
    f.hand_slot = 0;
    if (rev) f.reversal = CAM.reversal_window;
    const h = f.hands[1];
    f.begin_cut(h, { x: 1, y: 0 }, 1);
    return { power: h.power, slow: h.slow, consumed: f.reversal };
  };
  const plain = cut(false);
  const rev = cut(true);
  out.reversal = {
    power: +rev.power.toFixed(2), slow: +rev.slow.toFixed(2),
    power_ratio: +(rev.power / plain.power).toFixed(3),
    slow_ratio: +(rev.slow / plain.slow).toFixed(3), consumed: rev.consumed,
  };
  if (Math.abs(rev.power / plain.power - CAM.reversal_power) > 0.01) {
    fail(`a reversal cut hit at ${(rev.power / plain.power).toFixed(3)}×, not ${CAM.reversal_power}×`);
  }
  if (!(rev.slow < plain.slow)) fail('a reversal cut was not faster than a plain one');
  if (rev.consumed !== 0) fail('the reversal was not consumed by the cut');
}

// ---- 10. the body is tissue -------------------------------------------------
// Bone, muscle strands, fascia, nerves, vessels and a gland, each its own object,
// placed where a human body puts them, and the movement is driven through them.
{
  const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  const r = f.tissue.report();
  out.tissue = r;
  if (r.bones < 20) fail(`the skeleton has ${r.bones} bones`);
  if (r.muscles < 20) fail(`the body has ${r.muscles} muscle groups`);
  if (r.strands <= r.muscles) fail('no muscle in the body is more than one strand');
  if (r.nerves < 6) fail(`the body has ${r.nerves} nerves`);
  if (r.vessels < 2) fail(`the body has ${r.vessels} vessel beds`);
  if (r.fasciae < 3) fail(`the body has ${r.fasciae} fascial sheets`);
  // the forearm really does have two flexor strands and two extensor strands
  const flex = f.tissue.muscles.forearm_flexor[1];
  if (flex.strands.length !== 2) fail(`the forearm has ${flex.strands.length} flexor strands`);

  // the release chain: the hip turns, the knee releases, the ankle follows and
  // only then does the mass move. Knee before ankle, always.
  const a = { ...zero(), lk: true, x: 1 };
  const t0 = f.clock;
  let knee_after = -1, ankle_after = -1;
  for (let i = 0; i < 40 && (knee_after < 0 || ankle_after < 0); i++) {
    f.update(a);
    const rel = f.tissue.release[0];
    if (knee_after < 0 && rel.knee > 0) knee_after = +(rel.knee - t0).toFixed(3);
    if (ankle_after < 0 && rel.ankle > 0) ankle_after = +(rel.ankle - t0).toFixed(3);
  }
  out.release_order = { knee_s: knee_after, ankle_s: ankle_after };
  if (!(knee_after > 0)) fail('the knee release never arrived from the nerve');
  if (!(ankle_after > knee_after)) fail(`the ankle released at ${ankle_after}s, before the knee at ${knee_after}s`);

  // the arm runs the same chain as the leg: shoulder → elbow → wrist
  const chain = f.tissue.arm_chain(1, f.clock);
  out.arm_chain = {
    shoulder: +chain.shoulder.toFixed(3), elbow: +chain.elbow.toFixed(3), wrist: +chain.wrist.toFixed(3),
  };
  if (!(chain.elbow > chain.shoulder)) fail('the elbow release did not follow the shoulder');
  if (!(chain.wrist > chain.elbow)) fail('the wrist release did not follow the elbow');
  // shared children: a tendon has a muscle and a bone, a capsule has two bones and a nerve
  if (r.shared < 10) fail(`the body has ${r.shared} shared tissues`);
  if (!r.shared_parents) fail('a shared tissue has fewer than two parents');
  const cap = f.tissue.capsules['knee-1'];
  if (!cap || cap.parents.length < 3) fail('the knee capsule is not shared by two bones and a nerve');
  const ten = f.tissue.tendons['quad-0'];
  if (!ten || ten.parents.length !== 2) fail('a tendon is not shared by its muscle and its bone');
  out.shared = { tendons: r.tendons, cartilage: r.cartilage, capsules: r.capsules, ligaments: r.ligaments, skin: r.skin };

  // a hit is dosed, not just subtracted
  const before = f.tissue.endocrine.hormones.adrenaline;
  f.take_hit({ power: 30, dir: 1, stun: 0.1, cut: 'mid' });
  out.adrenaline = +f.tissue.endocrine.hormones.adrenaline.toFixed(2);
  if (f.tissue.endocrine.hormones.adrenaline <= before) fail('a hit did not raise adrenaline');
  if (f.tissue.endocrine.tone <= 1) fail('adrenaline did not raise the force ceiling');
}

// ---- 12. the arm chain is a chain, and the shared tissues carry the load -----
{
  const press = { ...zero(), lh: true, x: 1 };
  const angleOf = (v) => Math.atan2(v.y, v.x);

  // one swing, sampled: does the shoulder lead the elbow, and the elbow the wrist?
  const swing = (mut) => {
    const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
    f.hand_slot = 0;
    if (mut) mut(f);
    const s0 = { ...f.tissue.arm[1] };
    let at2 = null, aligned = 0, reach = 1, dirErr = 0;
    for (let k = 0; k < 30; k++) {
      f.update(press);
      const st = f.tissue.arm[1];
      if (k === 1) {
        at2 = {
          shoulder: +Math.abs(st.shoulder - s0.shoulder).toFixed(3),
          elbow: +Math.abs(st.elbow - s0.elbow).toFixed(3),
          wrist: +Math.abs(st.wrist - s0.wrist).toFixed(3),
        };
        dirErr = +Math.abs(angleOf(st.dir) - angleOf(f.hands[1].dir || st.dir)).toFixed(3);
      }
      aligned = Math.max(aligned, st.aligned);
      reach = f.hands[1].reach_scale ?? 1;
    }
    return { at2, aligned: +aligned.toFixed(2), reach: +reach.toFixed(2), dirErr };
  };

  const open = swing();
  out.arm_chain_behaviour = open;
  if (!open.at2) fail('the arm never moved');
  else {
    if (!(open.at2.shoulder > 0)) fail('the shoulder did not articulate');
    if (!(open.at2.elbow > 0)) fail('the elbow did not articulate');
    if (!(open.at2.wrist > 0)) fail('the wrist did not articulate');
    if (!(open.at2.shoulder >= open.at2.elbow && open.at2.elbow >= open.at2.wrist)) {
      fail(`the arm did not run proximal → distal: ${JSON.stringify(open.at2)}`);
    }
  }
  if (!(open.dirErr > 0.005)) fail('the steel sat on the aim from the first frame: the chain is decorative');
  if (!(open.aligned > 0.85)) fail(`the healthy arm only aligned to ${open.aligned}`);

  // a stretched flexor tendon cannot line the steel up: the wrist lags and the
  // blade never gets where the cut wants it
  const strained = swing((f) => { f.tissue.tendons['flexor-1'].load = 1; });
  out.arm_strained = strained;
  if (!(strained.at2 && open.at2 && strained.at2.wrist < open.at2.wrist)) {
    fail(`a strained wrist tendon moved the same as a healthy one: ${JSON.stringify(strained.at2)} vs ${JSON.stringify(open.at2)}`);
  }
  if (open.start_armed_check) fail('unused');

  // ---- the leg chain: cut the tibial nerve and the ankle never releases ------
  const walkFor = (mut) => {
    const w = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
    if (mut) mut(w);
    const start = w.x;
    let clock = 0;
    while (clock < 1.0) {
      const phase = Math.floor(clock / 0.5) % 2;
      const foot = clock % 0.5 < 0.44 ? phase : -1;
      w.update(hold({ x: 1, lf: foot === 0, rf: foot === 1 }));
      clock += dt;
    }
    return +(w.x - start).toFixed(2);
  };
  const healthy = walkFor();
  const stiff = walkFor((w) => {
    for (const k of ['glute-0', 'glute-1', 'quad-0', 'quad-1', 'gastroc-0', 'gastroc-1']) w.tissue.tendons[k].load = 1;
  });
  const deadAnkle = walkFor((w) => { w.tissue.nerves.tibial[0].velocity = 0.4; w.tissue.nerves.tibial[1].velocity = 0.4; });
  out.leg_chain = { healthy, strained_tendons: stiff, dead_ankle: deadAnkle };
  if (!(stiff < healthy * 0.95)) fail(`strained tendons cost nothing: ${healthy} m → ${stiff} m`);
  if (!(deadAnkle < healthy * 0.9)) fail(`a cut tibial nerve did not shorten the step: ${healthy} m → ${deadAnkle} m`);

  // load-bearing on its own: the force number itself has to fall
  const lf = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  lf.update(hold({ x: 1 }));
  const forceOk = lf.tissue.force;
  for (const k of ['glute-0', 'glute-1', 'quad-0', 'quad-1', 'gastroc-0', 'gastroc-1']) lf.tissue.tendons[k].load = 1;
  lf.tissue.drive(lf, hold({ x: 1 }), dt);
  out.force_carry = { healthy: +forceOk.toFixed(2), strained: +lf.tissue.force.toFixed(2) };
  if (!(lf.tissue.force < forceOk * 0.8)) fail('a strained tendon did not cost force');
}

// ---- 13. the four kits ---------------------------------------------------
{
  const s = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  const sBelt = s.slots.map((x) => x.id).join(',');
  out.kits = { susanoo: { belt: sBelt, sheathed: s.hand_slot === -1, off: s.off_slot } };
  // the second blade is still his, but it is not in a hand until a hand draws it
  if (!s.slots.some((x) => x.id === 'totsuka')) fail('the totsuka left susanoo\'s belt');
  // the four-slot belt: a pair of swords for the two hands, the naginata, the bow
  if (sBelt !== 'kusanagi,totsuka,sakahoko,mizuchi') fail(`susanoo's four-slot belt is ${sBelt}`);
  if (s.hand_slot !== -1) fail(`susanoo opened with slot ${s.hand_slot}: he does not start sheathed`);
  if (!WEAPONS.kusanagi.two_hand) fail('the kusanagi is not flagged two-handed');
  if (!WEAPONS.sakahoko.two_hand) fail('the Sakahoko naginata is not flagged two-handed');
  if (!WEAPONS.kusanagi.storm || !WEAPONS.totsuka.storm) fail('a drawn sword does not carry the storm');
  if (WEAPONS.sakahoko.storm || WEAPONS.mizuchi.storm) fail('the naginata or the bow carries the storm: it should be mist');
  // Dual wield is real: the second hand swings the Totsuka, not the main blade,
  // and the extra line costs cam instead of being free damage.
  out.kits.susanoo.cam_mult = s.cls.cam_mult;
  if (s.off_slot !== -1) fail('susanoo opened with steel already in the back hand');
  const dw = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  dw.hand_slot = 0;      // the front hand drew: dual wield is about the hands
  dw.off_slot = 1;       // and the back hand drew its own
  dw.elbows[0] = 1;
  dw.begin_cut(dw.hands[0], { x: 1, y: 0 }, 0);
  const mainW = dw.hands[0].weapon;
  dw.elbows[1] = 1;
  dw.begin_cut(dw.hands[1], { x: 1, y: 0 }, 1);
  const offW = dw.hands[1].weapon;
  out.kits.susanoo.hands = { main: mainW, off: offW };
  if (mainW !== 'kusanagi' || offW !== 'totsuka') fail(`susanoo's two hands drew ${mainW} / ${offW}`);
  const camOther = new Fighter({ cls: CLASSES[2], x: 0, facing: 1, driven: true })
    .cam_score({ cut: 'mid', power: 1, weapon: 'totsuka' });
  const camSus = dw.cam_score({ cut: 'mid', power: 1, weapon: 'totsuka' });
  out.kits.susanoo.cam = { susanoo: +camSus.toFixed(2), other: +camOther.toFixed(2) };
  if (!(camSus < camOther * 0.95)) fail(`the second blade costs nothing on the cam: ${camSus.toFixed(2)} vs ${camOther.toFixed(2)}`);
  // the Mizuchi has to bend and loose through the real input path
  s.hand_slot = s.slots.findIndex((x) => x.id === 'mizuchi');
  for (let k = 0; k < 30; k++) s.update({ ...zero(), rh_down: true });
  const tension = s.charge;
  s.update(zero());
  out.kits.susanoo.bow = { tension: +tension.toFixed(2), loosed: s.pending.length };
  if (!(tension > 0.1)) fail(`the mizuchi never bent: tension ${tension.toFixed(2)}`);
  if (s.pending.length === 0) fail('the mizuchi never loosed');

  const j = new Fighter({ cls: CLASSES[1], x: 0, facing: 1, driven: true });
  const board = j.cam_score({ cut: 'mid', power: 1, weapon: 'aegis' });
  const sword = j.cam_score({ cut: 'mid', power: 1, weapon: 'gladius' });
  out.kits.jupiter = { board: +board.toFixed(2), sword: +sword.toFixed(2) };
  if (!(board > sword)) fail('the board does not own air better than a sword');

  const ap = new Fighter({ cls: CLASSES[3], x: 0, facing: 1, driven: true });
  ap.flap();
  for (let k = 0; k < 24; k++) ap.update(zero());
  out.kits.apollo = { lift: +ap.lift.toFixed(2) };
  if (!(ap.lift > 0.2)) fail('apollo never rose');

  const wm = new Match(CLASSES[2], CLASSES[3], null, { level: 1, player_side: -1 });
  wm.a.want_wall = true;
  wm.step(dt);
  const pBelt = wm.a.slots.map((x) => x.id).join(',');
  out.kits.persephone = { belt: pBelt, walls: wm.walls.length, x: wm.walls[0] ? +wm.walls[0].x.toFixed(2) : null };
  if (pBelt !== 'torch,sickle,whip,key_scepter') fail(`persephone's kit is ${pBelt}`);
  // the armoury rule: four weapons, two trinkets, one aura on every chassis
  out.kits.trinkets = {};
  for (const c of CLASSES) {
    if (c.loadout.length !== 4) fail(`${c.name} carries ${c.loadout.length} weapons, not four`);
    const t = (c.trinkets || []).length;
    out.kits.trinkets[c.id] = t;
    // a half-finished regalia is a bug; none at all is an open item (Jupiter's eagle
    // is agreed and his second is still being chosen)
    if (t === 1 || t > 2) fail(`${c.name} carries ${t} trinkets`);
  }
  const apBelt = CLASSES[3].loadout.join(',');
  out.kits.apollo = { belt: apBelt };
  if (apBelt !== 'solar_bow,golden_sword,wing_l,wing_r') fail(`apollo's kit is ${apBelt}`);
  if (!WEAPONS.harvest.two_hand) fail('The Harvest is not flagged two-handed');
  if (wm.walls.length === 0) fail('persephone never grew a wall');
  const wall = wm.walls[0];
  wm.a.x = wall.x;                       // she passes through her own bramble
  wm.step(dt);
  if (Math.abs(wm.a.x - wall.x) > 0.02) fail('the grower was barred by her own wall');
  wm.shots.push({ kind: 'arrow', owner: wm.b, x: wall.x + 0.4, y: 1.2, vx: -12, vy: 0, power: 8, weapon: 'solar_bow', life: 1 });
  let stopped = false;
  for (let k = 0; k < 12; k++) { wm.update_shots(dt); if (wm.shots.length === 0) stopped = true; }
  if (!stopped) fail('an arrow went through the wall');
}

// every polearm-sized weapon needs the second hand, or the two-hand rule silently
// never applies to it
{
  // the Totsuka is deliberately not here: it is the off-hand answer and the
  // two-hand rule only bites a fighter carrying a board
  const polearms = ['kusanagi', 'sakahoko', 'nagamaki', 'longsword', 'staff', 'scythe', 'spear', 'harvest', 'hammer'];
  const unflagged = polearms.filter((id) => !WEAPONS[id] || !WEAPONS[id].two_hand);
  out.two_hand = { polearms, unflagged };
  if (unflagged.length) fail(`these two-handers are not flagged: ${unflagged.join(', ')}`);
}

// ---- 14. the cloud, the root, and the two regalia --------------------------
{
  // the aura is read off the hand, never set by a key
  const look = (id) => {
    const f = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
    if (id) f.hand_slot = f.slots.findIndex((x) => x.id === id);
    return f.aura;
  };
  const auras = {
    sheathed: look(null), kusanagi: look('kusanagi'), totsuka: look('totsuka'),
    sakahoko: look('sakahoko'), mizuchi: look('mizuchi'),
    jupiter: new Fighter({ cls: CLASSES[1], x: 0, facing: 1, driven: true }).aura,
  };
  out.aura = auras;
  if (auras.sheathed !== 'mist') fail(`sheathed susanoo is ${auras.sheathed}, not mist`);
  if (auras.kusanagi !== 'storm' || auras.totsuka !== 'storm') fail('a drawn sword did not turn the mist to storm');
  if (auras.sakahoko !== 'mist' || auras.mizuchi !== 'mist') fail('the naginata or the bow turned the storm on');
  if (auras.jupiter !== 'spark') fail(`an empty-handed jupiter reads ${auras.jupiter}, not the spark`);

  // a snare is a root: the feet are pinned, the hands are not
  const r = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  r.hand_slot = 0;
  r.snare = 2.0;
  const x0 = r.x;
  let clock = 0;
  while (clock < 0.6) {
    const phase = Math.floor(clock / 0.5) % 2;
    const foot = clock % 0.5 < 0.44 ? phase : -1;
    r.update(hold({ x: 1, lf: foot === 0, rf: foot === 1 }));
    clock += dt;
  }
  const walked = +(r.x - x0).toFixed(2);
  r.press_hand(0, hold({ lh: true, x: 1 }));
  out.snare = { walked_m: walked, snare_left: +r.snare.toFixed(2), cut: r.hands[0].phase, snare_is_stun: r.stun > 0 };
  if (walked > 0.15) fail(`a snared body walked ${walked} m`);
  if (r.hands[0].phase === 'idle') fail('a snared body could not cut: the snare is a stun');
  if (r.stun > 0) fail('the snare wrote a stun');

  // a stagger is not a lock either: it costs travel and the arm its speed
  const walkWith = (stag) => {
    const w = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
    const start = w.x;
    let c = 0;
    while (c < 1.0) {
      if (stag) w.stagger = stag;
      const phase = Math.floor(c / 0.5) % 2;
      const foot = c % 0.5 < 0.44 ? phase : -1;
      w.update(hold({ x: 1, lf: foot === 0, rf: foot === 1 }));
      c += dt;
    }
    return +(w.x - start).toFixed(2);
  };
  const clean = walkWith(0);
  const drunk = walkWith(0.5);
  out.stagger = { clean_m: clean, staggered_m: drunk };
  if (!(drunk < clean * 0.9)) fail(`a stagger cost nothing: ${clean} m → ${drunk} m`);

  // the mirror: one use, pure, and the move lands on the body that threw it
  const def = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  const atk = new Fighter({ cls: CLASSES[2], x: 1.0, facing: -1, driven: true });
  const def0 = +def.hp.toFixed(1);
  const atk0 = +atk.hp.toFixed(1);
  if (!def.raise_mirror()) fail('the mirror would not open');
  const landed_on_mirror = def.take_hit({ power: 20, dir: 1, stun: 0.2, cut: 'mid', from: atk });
  out.mirror = {
    landed_on_mirror, def_hp: +def.hp.toFixed(1), def_before: def0,
    atk_hp: +atk.hp.toFixed(1), atk_before: atk0, spent: def.trinkets.yata.spent,
  };
  if (landed_on_mirror !== false) fail('a raised mirror let the blow land on itself');
  if (!(def.hp >= def0 - 0.01)) fail(`the mirror took damage anyway: ${def0} → ${def.hp}`);
  if (!(atk.hp < atk0 - 1)) fail('the reflected blow never reached the body that threw it');
  if (!def.trinkets.yata.spent) fail('the mirror was not spent by the reflect');
  if (def.raise_mirror()) fail('the mirror can be raised twice');
  const second = def.take_hit({ power: 5, dir: 1, stun: 0.1, cut: 'mid', from: atk });
  if (second !== true) fail('the spent mirror still reflected');

  // the necklace: one use, a root on everyone else, and a mirror sends it back
  seed(4242);
  const nm = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: -1 });
  nm.a.hand_slot = 0;
  const fired = nm.a.use_magatama();
  nm.step(dt);
  out.necklace = {
    fired, b_snare: +nm.b.snare.toFixed(2), spent: nm.a.trinkets.magatama.spent,
    events: nm.events.filter((e) => e.type === 'storm').length,
  };
  if (!fired) fail('the necklace would not fire');
  if (!(nm.b.snare > 0.5)) fail('the necklace did not root the other body');
  if (!nm.a.trinkets.magatama.spent) fail('the necklace was not spent');
  if (out.necklace.events === 0) fail('the field left no event');
  if (nm.a.use_magatama()) fail('the necklace fired twice');

  const rm = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: -1 });
  rm.b.reflect = 0.6;
  rm.b.trinkets = { yata: { id: 'yata', spent: false } };
  rm.a.use_magatama();
  rm.step(dt);
  out.necklace_mirrored = {
    a_snare: +rm.a.snare.toFixed(2), b_snare: +rm.b.snare.toFixed(2), mirror_spent: rm.b.trinkets.yata.spent,
  };
  if (!(rm.a.snare > 0.5)) fail('a raised mirror did not send the field back');
  if (rm.b.snare > 0) fail('the field rooted the body that mirrored it');
  if (!rm.b.trinkets.yata.spent) fail('mirroring the field did not spend the mirror');

  // the bow's real payload is the root, and it arrives through the shot path
  const bm = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: -1 });
  bm.shots.push({
    kind: 'arrow', owner: bm.a, x: bm.b.chest.x - 0.6, y: bm.b.chest.y,
    vx: 30, vy: 0, power: 10, weapon: 'mizuchi', life: 1,
  });
  for (let k = 0; k < 8 && bm.b.snare <= 0; k++) bm.update_shots(dt);
  out.bow_root = { snare: +bm.b.snare.toFixed(2), ranged_hits: bm.stats.ranged_hits };
  if (bm.stats.ranged_hits === 0) fail('the test arrow never landed');
  if (!(bm.b.snare > 1.5)) fail(`the bow did not root the body it hit: ${bm.b.snare.toFixed(2)} s`);
}

// ---- 15. the second hand, the fist, the mist and the hook ----------------
{
  // one weapon locks the other hand, the sword pair does not
  const withSword = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  withSword.hand_slot = 0;   // kusanagi
  const withPole = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  withPole.hand_slot = 2;    // sakahoko
  const withBow = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  withBow.hand_slot = 3;     // mizuchi
  out.off_hand = {
    sword_locked: withSword.off_hand_locked,
    polearm_locked: withPole.off_hand_locked,
    bow_locked: withBow.off_hand_locked,
  };
  if (withSword.off_hand_locked) fail('the kusanagi locked the second hand: dual wield is gone');
  if (!withPole.off_hand_locked) fail('the Sakahoko naginata left the second hand free');
  if (!withBow.off_hand_locked) fail('the bow left the second hand free');

  // with the sword out the second hand still cuts its own blade — once it has
  // drawn it. There is no free second blade any more.
  withSword.off_slot = 1;
  withSword.elbows[1] = 1;
  withSword.begin_cut(withSword.hands[1], { x: 1, y: 0 }, 1);
  out.off_hand.sword_cut = withSword.hands[1].weapon;
  if (withSword.hands[1].weapon !== 'totsuka') fail(`the free second hand cut with ${withSword.hands[1].weapon}`);

  // with the polearm out the second hand is not a weapon at all
  withPole.elbows[1] = 1;
  withPole.press_hand(1, hold({ rh: true, x: 1 }));
  out.off_hand.polearm_cut = withPole.hands[1].phase;
  if (withPole.hands[1].phase !== 'idle') fail('a hand that is on the shaft threw a cut');
  withPole.begin_cut(withPole.hands[1], { x: 1, y: 0 }, 1);
  out.off_hand.polearm_direct = withPole.hands[1].weapon;
  if (withPole.hands[1].weapon === 'totsuka') fail('a locked second hand drew the totsuka anyway');

  // the fist is a line too: two open hands box on the same cam rules
  const box = new Match(CLASSES[0], CLASSES[0], null, { level: 1, player_side: 0, time: 20 });
  box.brains[1] = { axes: () => zero(), reset() {} };
  for (const f of [box.a, box.b]) {
    f.hand_slot = -1;
    // the empty grip is a weapon when there is nothing left to draw: both belts are
    // spent, so the press has to be a fist and not a reach
    for (const s of f.slots) s.spent = true;
    f.x = f === box.a ? -0.5 : 0.5;
    f.feet[0].x = f.x - f.facing * 0.14;
    f.feet[1].x = f.x + f.facing * 0.32;
  }
  // the arms need a beat to settle into the guard: a cut thrown on the first frame
  // of a body's life is thrown from an arm that has not arrived anywhere yet
  for (let k = 0; k < 90; k++) box.step(dt, zero());
  // a thrust each, mirrored and level. The stick's x spins the cut in world space,
  // so a centred aim is the only way two bare hands meet on the same line.
  box.a.elbows[1] = 1;
  box.a.press_hand(1, hold({ rh: true, x: 0.001 }));
  box.b.elbows[1] = 1;
  box.b.press_hand(1, hold({ rh: true, x: 0.001 }));
  let fist = null;
  let guard = 0;
  while (!fist && guard++ < 240) {
    box.step(dt, zero());
    if (box.stats.cams > 0) fist = box.events.find((e) => e.type === 'cam');
  }
  out.punch = {
    a_phase: box.a.hands[1].phase, a_weapon: box.a.hands[1].weapon,
    b_weapon: box.b.hands[1].weapon,
    cam: fist ? { cut: fist.cam.cut, turned: fist.cam.turned, winner: fist.cam.winner === box.a ? 'a' : 'b' } : null,
  };
  if (box.a.hands[1].weapon !== 'empty') fail(`an empty hand cut with ${box.a.hands[1].weapon}, not the grip`);
  if (!fist) fail('two empty-handed cuts in the same air never bound: no fist cam');
  // A MIRRORED TIE BELONGS TO THE RING, NOT TO SIDE 0. Both bodies are given the
  // same cut from the same distance, so this was never "the descending fist beat the
  // thrust" — it was the old `sa >= sb` rule awarding every even bind to the body
  // that spawned on the left, which is the bug a mirror match was measuring. What a
  // fist cam has to prove is that two grips met on one line and one was turned.
  else if (!fist.cam.winner) fail('a fist cam produced no winner');
  else if (!fist.cam.turned) fail('a won fist bind turned no blade');

  // the mist reaches exactly as far as the naginata, and staggers what is inside
  out.mist = { reach: STORM.mist_reach, naginata: WEAPONS.sakahoko.reach };
  if (Math.abs(STORM.mist_reach - WEAPONS.sakahoko.reach) > 1e-9) {
    fail(`the mist reaches ${STORM.mist_reach}, the naginata ${WEAPONS.sakahoko.reach}: they have drifted apart`);
  }
  const mm = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: -1 });
  mm.a.hand_slot = 2;
  mm.a.x = -1.9;
  mm.b.x = 0.1;
  for (const f of [mm.a, mm.b]) {
    f.feet[0].x = f.x - f.facing * 0.14;
    f.feet[1].x = f.x + f.facing * 0.32;
  }
  mm.b.stagger = 0;
  mm.step(dt);
  out.mist.staggered_at_m = +Math.abs(mm.b.x - mm.a.x).toFixed(2);
  out.mist.stagger = +mm.b.stagger.toFixed(2);
  if (!(mm.b.stagger >= STORM.mist_stagger - 1e-9)) fail('a body inside the mist took no stagger');

  // the Sakahoko's thrust is a hook: it takes the body with it
  const pm2 = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: 0, time: 20 });
  pm2.brains[1] = { axes: () => zero(), reset() {} };
  pm2.a.hand_slot = 2;
  pm2.a.x = -0.6;
  pm2.b.x = 0.9;
  for (const f of [pm2.a, pm2.b]) {
    f.feet[0].x = f.x - f.facing * 0.14;
    f.feet[1].x = f.x + f.facing * 0.32;
  }
  const bx0 = pm2.b.x;
  for (let k = 0; k < 90; k++) pm2.step(dt, zero());   // the arm settles into the guard
  pm2.a.elbows[1] = 1;
  pm2.a.begin_cut(pm2.a.hands[1], { x: 0.001, y: 0 }, 1);
  let hit = null;
  let guard2 = 0;
  while (!hit && guard2++ < 240) {
    pm2.step(dt, zero());
    if (pm2.last_hit && pm2.last_hit.weapon === 'sakahoko') hit = pm2.last_hit;
  }
  const held = pm2.b.drag ? { dir: pm2.b.drag.dir, dist: +pm2.b.drag.dist.toFixed(2) } : null;
  for (let k = 0; k < 40; k++) pm2.step(dt, zero());
  out.pull = {
    landed: !!hit, cut: hit ? hit.cut : null, pulled: !!(hit && hit.pulled),
    drag: held, dragged_m: +(pm2.b.x - bx0).toFixed(2),
  };
  if (!hit) fail('the sakahoko thrust never landed');
  if (hit && hit.cut !== 'thrust') fail(`the hook fired on a ${hit.cut}`);
  if (!held) fail('a landed naginata thrust set no pull');
  if (!(pm2.b.x < bx0 - 0.15)) fail(`the pull did not take the body toward him: ${bx0} → ${pm2.b.x}`);
}

// ---- 16. THE HANDS ---------------------------------------------------------
// Four things were wrong before this pass, and they are pinned here as the four
// assertions that fail on the old behaviour:
//   the board guarded from the belt; the board could be swung without a draw; the
//   two-hander tax was a class check instead of a grip; and the back hand was a
//   constant slot instead of a hand.
{
  const mk = (i = 0) => new Fighter({ cls: CLASSES[i], x: 0, facing: 1, driven: true });
  const idx = (f, id) => f.slots.findIndex((s) => s.id === id);

  // (1) nothing is in a hand that was not drawn — and a board in the belt guards
  // nothing, while a board in a hand takes the front of the blow
  const j = mk(1);
  out.hands_open = {
    main: j.hand_slot, off: j.off_slot, board_on: j.slots[j.shield_slot].on,
    guarding: +j.guarding.toFixed(2),
  };
  if (j.hand_slot !== -1 || j.off_slot !== -1) fail('jupiter opened with steel already in a hand');
  if (j.guarding) fail('the board guarded from the belt: it had never been drawn');
  const blow = (setup) => {
    const f = mk(1);
    if (setup) setup(f);
    const before = f.hp;
    f.take_hit({ power: 20, dir: 1, stun: 0.1, cut: 'mid', from: null });
    return { taken: +(before - f.hp).toFixed(2), guarding: +f.guarding.toFixed(2) };
  };
  const bare = blow(null);
  const boarded = blow((f) => { f.off_slot = f.shield_slot; });
  const strapped = blow((f) => {
    f.slots[f.shield_slot].on = 'arm';
    f.hand_slot = idx(f, 'longsword');
    f.hold[1] = { slot: f.hand_slot, state: 'grip' };
  });
  out.hands_board = { bare, boarded, strapped };
  if (!(bare.taken > 0)) fail('a blow did nothing at all');
  if (!(boarded.taken < bare.taken * 0.75)) {
    fail(`the drawn board took ${boarded.taken} of a ${bare.taken} blow: it is not guarding`);
  }
  if (!(strapped.taken < bare.taken)) fail('a board strapped to the arm took nothing off the blow');
  if (!(strapped.guarding > 0)) fail('the strap was not read as a guard');

  // (2) each hand draws, and a two-hander takes the other hand with it
  const j2 = mk(1);
  out.hands_picks = {
    main: j2.draw_candidates(0).map((k) => j2.slots[k].id),
    off: j2.draw_candidates(1).map((k) => j2.slots[k].id),
  };
  for (const id of ['hammer', 'longsword', 'gladius', 'aegis']) {
    if (!out.hands_picks.main.includes(id)) fail(`jupiter's front hand cannot reach the ${id}`);
  }
  // THE RACK HAS NO PER-HAND LIST. One weapon to a point, and both hands reach
  // the same points: what limits a back hand is a weapon that locks the haft or
  // a bow read by the front hand, never a list of names.
  if (out.hands_picks.off.join(',') !== out.hands_picks.main.join(',')) {
    fail(`jupiter's back hand reaches ${out.hands_picks.off.join(', ')} where the front hand reaches ${out.hands_picks.main.join(', ')}`);
  }
  const d1 = mk(1);
  if (!d1.start_draw(0, idx(d1, 'hammer'))) fail('the hammer would not draw');
  for (let k = 0; k < 160 && d1.drawing; k++) d1.update(hold({}));
  out.hands_two = {
    main: d1.slots[d1.hand_slot].id, off: d1.off_slot,
    hands_on: d1.hands_on(d1.hand_slot), back: d1.hold[1].state,
  };
  if (out.hands_two.hands_on !== 2) fail('a two-hander drawn into the front hand did not take the back hand');

  // the back hand leaves the haft and draws its own steel. A centred hand takes
  // what hangs at the point nearest where it rests — its own hip — and the board
  // is the deliberate reach, pointed at the far shoulder (one weapon to a point,
  // and the place is the choice; see §28).
  const naturalOff = d1.default_slot(1) === idx(d1, 'longsword');
  d1.press_hand(1, hold({ rh: true, x: 1 }), { draw: true });
  out.hands_split = d1.drawing ? { hand: d1.drawing.hand, slot: d1.slots[d1.drawing.slot].id } : null;
  if (!naturalOff) fail('the back hand does not take the point nearest where it rests');
  if (!out.hands_split || out.hands_split.hand !== 1) fail('the back hand did not leave the haft for its own draw');
  if (out.hands_split.slot !== 'longsword') fail(`the back hand drew ${out.hands_split.slot}, not what hangs at its own hip`);
  for (let k = 0; k < 220 && !(d1.hands_idle && !d1.drawing); k++) d1.update(hold({}));
  // and now the deliberate alternative: the gladius in the back hand
  if (!d1.start_draw(1, idx(d1, 'gladius'))) fail('the back hand would not reach for the gladius');
  for (let k = 0; k < 160 && d1.drawing; k++) d1.update(hold({}));
  out.hands_split.off = d1.off_slot >= 0 ? d1.slots[d1.off_slot].id : null;
  out.hands_split.hands_on = d1.hands_on(d1.hand_slot);
  out.hands_split.tax = +d1.off_tax(d1.hand_slot).toFixed(3);
  if (out.hands_split.off !== 'gladius') fail(`the back hand drew ${out.hands_split.off}, not the gladius`);
  if (d1.hands_on(d1.hand_slot) !== 1) fail('the hammer was still two-handed after the back hand left it');
  if (!(out.hands_split.tax > 0)) fail('a gladius in the back hand cost the hammer nothing');

  // the strapped board: draw the board into the back hand, then a two-hander in
  // front. The hand goes back onto the haft and the board stays on the arm.
  const ds = mk(1);
  ds.start_draw(1, idx(ds, 'aegis'));
  for (let k = 0; k < 160 && ds.drawing; k++) ds.update(hold({}));
  const board_in = ds.off_slot >= 0 && ds.slots[ds.off_slot].id === 'aegis';
  ds.start_draw(0, idx(ds, 'longsword'));
  for (let k = 0; k < 160 && ds.drawing; k++) ds.update(hold({}));
  out.hands_strap = {
    board_in, hands_on: ds.hands_on(ds.hand_slot), off: ds.off_slot,
    on: ds.slots[ds.shield_slot].on, grip: ds.grip_of(ds.hand_slot),
  };
  if (!board_in) fail('the board would not draw into the back hand');
  if (ds.hands_on(ds.hand_slot) !== 2) fail('the hand did not go back onto the two-hander behind the strapped board');
  if (ds.slots[ds.shield_slot].on !== 'arm') fail('the board did not end up on the arm');
  if (!(out.hands_strap.grip.power < 1)) fail('a strapped board cost the two-handed cut nothing');

  // (3) the grip is a number off the hands, not a class rule
  const cutPower = (f, i) => {
    f.elbows[i] = 1;
    f.begin_cut(f.hands[i], { x: 1, y: 0 }, i);
    return f.hands[i].power;
  };
  const both = (() => {
    const f = mk(1);
    f.hand_slot = idx(f, 'longsword');
    f.hold[1] = { slot: f.hand_slot, state: 'grip' };
    return cutPower(f, 1);
  })();
  const powerOnly = (() => {
    const f = mk(1);
    f.off_slot = idx(f, 'longsword');
    return cutPower(f, 1);
  })();
  const guideOnly = (() => {
    const f = mk(1);
    f.hand_slot = idx(f, 'longsword');
    return cutPower(f, 1);
  })();
  out.hands_grip = { both: +both.toFixed(3), power_only: +powerOnly.toFixed(3), guide_only: +guideOnly.toFixed(3) };
  if (!(out.hands_grip.both > out.hands_grip.power_only)) fail('the back hand on the haft added nothing');
  if (!(out.hands_grip.power_only > out.hands_grip.guide_only)) fail('the steering hand cut as well as the driving hand');

  // (4) the tax is computed from the other weapon, and it reaches the cut
  const measured = (offId) => {
    const f = mk(1);
    f.hand_slot = idx(f, 'longsword');
    if (offId) f.off_slot = idx(f, offId);
    return { tax: +f.off_tax(f.hand_slot).toFixed(4), cut: +cutPower(f, 0).toFixed(3) };
  };
  const noTax = measured(null);
  const glad = measured('gladius');
  const board = measured('aegis');
  const ham = measured('hammer');
  out.hands_tax = { none: noTax, gladius: glad, aegis: board, hammer: ham };
  if (noTax.tax !== 0) fail('an empty back hand was charged for a second weapon');
  if (!(glad.tax > 0.05 && glad.tax <= HANDS.tax.cap)) fail(`the off-hand tax is ${glad.tax}`);
  // both hands have steel in the taxed case, so the braced front hand is in this
  // cut as well as the tax
  const wantCut = (1 - glad.tax) * HANDS.lead.power;
  if (Math.abs(glad.cut / noTax.cut - wantCut) > 0.02) {
    fail(`the tax did not reach the cut: ${glad.cut} against ${noTax.cut} at ${glad.tax}`);
  }
  if (!(glad.tax < board.tax)) fail('a gladius in the back hand costs as much as the board');
  if (!(board.tax < ham.tax)) fail('a hammer in the back hand is not the heaviest tax');

  // (5) THE POINT IS THE CHOICE. A yaw before the reach picks the place the hand
  // travels to; a yaw during the reach does not swap it — the hand is already on
  // its way, and the aim counts for the next reach.
  const wheel = mk(1);
  wheel.reach_dir = { f: 0, r: -1 };
  wheel.start_draw(0);
  const pointed = wheel.drawing.slot;
  out.hands_point = { at: wheel.slots[pointed].id, anchor: wheel.anchor_of(pointed) };
  if (wheel.anchor_of(pointed) !== 'shoulder') fail(`a hand pointed left did not reach the shoulder (${wheel.anchor_of(pointed)})`);
  if (wheel.slots[pointed].id !== 'aegis') fail(`the shoulder carried ${wheel.slots[pointed].id}, not the board`);
  wheel.update(hold({ yaw: 1 }));
  if (wheel.drawing && wheel.drawing.slot !== pointed) fail('a yaw mid-reach swapped the point the hand was already travelling to');
  for (let k = 0; k < 160 && wheel.drawing; k++) wheel.update(hold({}));
  if (wheel.hand_slot !== pointed) fail('the hand did not arrive at the point it left for');

  // (6) an iaijutsu hand banks the angle while the steel is still travelling: the
  // cut it lands is the one the hand turned to, not the one it pressed with
  const iw = mk(0);
  iw.press_hand(0, hold({ lh: true, x: 0.2, y: 0.1 }));
  const began = iw.drawing ? iw.slots[iw.drawing.slot].id : null;
  iw.update(hold({ x: -0.6, y: 0.5 }));
  out.hands_iai = { began, banked: iw.iai_pending[0], pressed: { x: 0.2, y: 0.1 } };
  if (!began) fail('an empty front hand did not reach for the belt');
  if (!out.hands_iai.banked || Math.abs(out.hands_iai.banked.x + 0.6) > 1e-6) {
    fail('an iaijutsu draw did not bank the turning angle');
  }
  for (let k = 0; k < 160 && iw.hands[0].phase === 'idle'; k++) iw.update(hold({}));
  out.hands_iai.cut = { weapon: iw.hands[0].weapon, aim: iw.hands[0].aim };
  if (iw.hands[0].weapon === 'empty') fail('the banked cut never landed: no steel came out');
  if (!iw.hands[0].aim || Math.abs(iw.hands[0].aim.x + 0.6) > 1e-6) {
    fail(`the cut was thrown on ${JSON.stringify(iw.hands[0].aim)}, not the angle the hand chose`);
  }
}

// ---- 17. WEIGHT, THE PAIR, THE ONE-HAND LOCK, THE SIDE-STEP ----------------
{
  const mk = (i = 0) => new Fighter({ cls: CLASSES[i], x: 0, facing: 1, driven: true });
  const idx = (f, id) => f.slots.findIndex((s) => s.id === id);
  const cutP = (f, i) => {
    f.elbows[i] = 1;
    f.begin_cut(f.hands[i], { x: 1, y: 0 }, i);
    return f.hands[i].power;
  };

  // every weapon carries a real mass and a balance point, and the heft they imply
  // is the ladder the armoury is actually built on
  const heft = {};
  for (const [id, w] of Object.entries(WEAPONS)) {
    if (!w.mass || w.pob == null) fail(`${id} has no mass or no point of balance`);
    heft[id] = +mk(0).heft_of_weapon(w).toFixed(2);
  }
  out.heft = heft;
  const ladder = ['tanto', 'wakizashi', 'gladius', 'longsword', 'kusanagi', 'sakahoko', 'hammer'];
  for (let i = 1; i < ladder.length; i++) {
    const a = heft[ladder[i - 1]], b = heft[ladder[i]];
    if (!(a < b)) fail(`the heft ladder is out of order: ${ladder[i - 1]} ${a} vs ${ladder[i]} ${b}`);
  }
  if (Math.abs(heft.kusanagi - 1) > 0.02) fail(`the heft scale is not normalised to the kusanagi: ${heft.kusanagi}`);

  // a head-heavy weapon loses more than a balanced one when the back hand leaves
  const oneHand = (id) => {
    const f = mk(1);
    f.hand_slot = idx(f, id);
    return f.grip_of(f.hand_slot).power;
  };
  out.one_hand_cost = { longsword: +oneHand('longsword').toFixed(3), hammer: +oneHand('hammer').toFixed(3) };
  if (!(oneHand('hammer') < oneHand('longsword'))) fail('a hammer is as easy to use one-handed as a long sword');

  // the pair: the weight in the back hand is felt by the front one
  const pairTax = (id) => {
    const f = mk(1);
    f.hand_slot = idx(f, 'gladius');
    f.off_slot = idx(f, id);
    return +f.off_tax(f.hand_slot).toFixed(3);
  };
  out.pair_tax = { longsword: pairTax('longsword'), aegis: pairTax('aegis'), hammer: pairTax('hammer') };
  if (!(pairTax('longsword') < pairTax('aegis'))) fail('a long sword in the back hand loads less than a board, but the numbers disagree');
  if (!(pairTax('aegis') < pairTax('hammer'))) fail('the pair tax does not order the back-hand load');

  // the lead hand is braced, the rear hand is loose: the same blade in each hand
  // is not the same cut
  const soloTotsuka = (() => { const f = mk(0); f.hand_slot = idx(f, 'totsuka'); return cutP(f, 1); })();
  const rearTotsuka = (() => {
    const f = mk(0); f.hand_slot = idx(f, 'kusanagi'); f.off_slot = idx(f, 'totsuka'); return cutP(f, 1);
  })();
  const leadTotsuka = (() => {
    const f = mk(0); f.hand_slot = idx(f, 'totsuka'); f.off_slot = idx(f, 'kusanagi'); return cutP(f, 0);
  })();
  const leadTax = (() => {
    const f = mk(0); f.hand_slot = idx(f, 'totsuka'); f.off_slot = idx(f, 'kusanagi');
    return f.off_tax(f.hand_slot);
  })();
  out.lead_rear = {
    solo: +soloTotsuka.toFixed(3), rear: +rearTotsuka.toFixed(3), lead: +leadTotsuka.toFixed(3),
    rear_ratio: +(rearTotsuka / soloTotsuka).toFixed(3),
    lead_ratio: +(leadTotsuka / soloTotsuka).toFixed(3), lead_tax: +leadTax.toFixed(3),
  };
  if (Math.abs(rearTotsuka / soloTotsuka - HANDS.off.power) > 0.01) {
    fail(`the rear hand cut at ${(rearTotsuka / soloTotsuka).toFixed(3)}× the solo cut, not ${HANDS.off.power}×`);
  }
  const wantLead = HANDS.lead.power * (1 - leadTax);
  if (Math.abs(leadTotsuka / soloTotsuka - wantLead) > 0.01) {
    fail(`the lead hand cut at ${(leadTotsuka / soloTotsuka).toFixed(3)}×, not ${wantLead.toFixed(3)}×`);
  }
  // the split is the point (§6.1): the front hand guides — under-powered, and
  // quicker for it — and the back hand drives. On the same blade, off the same
  // solo baseline and carrying the same other weapon, the driving hand's cut
  // lands above the guiding hand's; the exact ratios are the two checks above.
  if (!(rearTotsuka > leadTotsuka)) fail('the guiding hand out-hit the driving hand');

  // the deliberate one-hand lock: the back hand comes off the haft and STAYS off
  const g = mk(1);
  g.hand_slot = idx(g, 'longsword');
  g.hold[1] = { slot: g.hand_slot, state: 'grip' };
  const twoHand = g.grip_of(g.hand_slot).power;
  const released = g.toggle_grip();
  const oneHandP = g.grip_of(g.hand_slot).power;
  for (let k = 0; k < 40; k++) g.update(hold({}));
  const stayedOff = g.hands_on(g.hand_slot);
  const backOn = g.toggle_grip();
  const regripped = g.grip_of(g.hand_slot).power;
  out.one_hand_lock = {
    released, two: +twoHand.toFixed(3), one: +oneHandP.toFixed(3),
    stayed_off: stayedOff, back_on: backOn, regripped: +regripped.toFixed(3), no_grip: g.no_grip,
  };
  if (!released) fail('the back hand would not leave the haft');
  if (!(oneHandP < twoHand)) fail('the one-hand grip cut as well as the two-hand grip');
  if (stayedOff !== 1) fail('a back hand told to stay off the haft climbed back onto it');
  if (!backOn) fail('the back hand would not take the haft back');
  if (!(regripped > oneHandP)) fail('taking the haft back did not restore the two-hand grip');

  // the committed side-step: the lane is the third axis, and the step owns it
  const s = mk(0);
  const lane0 = s.lane;
  const started = s.start_strafe(1);
  for (let k = 0; k < 40; k++) s.update(hold({}));
  const laneGain = +(s.lane - lane0).toFixed(2);
  const spam = s.start_strafe(-1);
  out.strafe = { started, lane_gain: laneGain, spam_refused: !spam };
  if (!started) fail('the side-step would not start');
  if (!(laneGain > 0.5)) fail(`a committed side-step moved the lane ${laneGain}`);
  if (spam) fail('a side-step can be spammed: the second one started inside the cooldown');
}

// ---- 18. THE WHEEL'S OWN AXIS, AND A BOW INSIDE ITS OWN RANGE ---------------
{
  // THE DIRECTION CONTROL AIMS THE HAND. The walk axis is the reach's forward
  // component (forward sends the hand to the hip), the yaw keys are its fine
  // left/right axis, and the lean is for the body, not the hand. The wheel is
  // gone: nothing here cycles a list.
  let bound = 0;
  const prev = globalThis.addEventListener;
  globalThis.addEventListener = () => { bound++; };
  const { Input } = await import('../ironbloom/src/input.js');
  const walker = new Input();
  walker.down.add(KEYS.right);
  const walk = walker.axes();
  const turner = new Input();
  turner.down.add(KEYS.yaw_r);
  const backer = new Input();
  backer.down.add(KEYS.yaw_l);
  const leaner = new Input();
  leaner.down.add(KEYS.strafe_r);
  const lean = leaner.axes();
  globalThis.addEventListener = prev;
  out.reach_axis = { walk_x: walk.x, walk_yaw: walk.yaw, turn: turner.axes().yaw, back: backer.axes().yaw, lean_x: lean.sx, lean_yaw: lean.yaw, listeners: bound };
  if (walk.x !== 1) fail('the walk axis stopped walking');
  if (walk.yaw !== 0) fail('the walk keys also turned the hand: the fine axis is the yaw keys, not the walk');
  if (turner.axes().yaw !== 1 || backer.axes().yaw !== -1) fail('the yaw keys do not aim the reach sideways');
  if (lean.sx !== 1 || lean.yaw !== 0) fail('the lean stopped leaning, or leans through the reach');
  // and the body composes them: the reach is forward-ness from the walk and
  // side-ness from the yaw keys, read off the same channels
  const composer = new Fighter({ cls: CLASSES[1], x: 0, facing: 1, driven: true });
  composer.update(hold({ x: 1 }));
  const fwd = { ...composer.reach_dir };
  composer.update(hold({ yaw: -1 }));
  const fine = { ...composer.reach_dir };
  out.reach_axis.composed = { fwd, fine };
  if (fwd.f !== 1 || fwd.r !== 0) fail(`the walk axis did not aim the reach forward (${JSON.stringify(fwd)})`);
  if (fine.r !== -1) fail(`the yaw keys did not aim the reach sideways (${JSON.stringify(fine)})`);

  // a bow inside its own range is not a bow: the archer puts it away and fights
  const archer = new Fighter({ cls: CLASSES[3], x: 0, facing: 1 });
  const mark = new Fighter({ cls: CLASSES[1], x: 1.4, facing: -1 });
  archer.hand_slot = archer.slots.findIndex((s) => s.id === 'solar_bow');
  const brain = new Brain(CLASSES[3], 1);
  brain.sticky = 0;
  brain.decide(archer, mark, 0.85, 1);
  const closeMode = brain.mode;
  brain.sticky = 0;
  brain.decide(archer, mark, 2.6, 1);
  const farMode = brain.mode;
  out.bow_range = { close: closeMode, far: farMode };
  if (closeMode === 'draw') fail('an archer with the bow out and a body in his face stood in draw mode doing nothing');
  if (farMode !== 'shoot') fail(`the archer does not shoot at 2.6 m: ${farMode}`);
}

// ---- 19. JUPITER'S RANGE: THE THROW, THE FLINT, THE BIRD, THE BASH --------
// He carried no ranged weapon at all, so "no range" was not a balance problem,
// it was an empty belt slot. A hammer thrown by a 108 kg frame is his range.
{
  const at = (f, id) => f.slots.findIndex((s) => s.id === id);
  const idle = { axes: () => zero(), reset() {} };

  // what a thrown blade is worth: the pilum keeps its own numbers, everything
  // else comes off mass — heavy goes slower and hits harder
  const hammer_line = (() => {
    const f = new Fighter({ cls: CLASSES[1], x: 0, facing: 1 });
    return { mass: WEAPONS.hammer.mass };
  })();

  // 19a. he throws the hammer, and the hammer is on the ground afterwards
  const jm = new Match(CLASSES[1], CLASSES[2], null, { level: 1, player_side: 0, time: 30 });
  jm.brains[0] = idle;
  jm.brains[1] = idle;
  jm.a.hand_slot = at(jm.a, 'hammer');
  jm.a.hold[0] = { slot: jm.a.hand_slot, state: 'held' };
  jm.a.hands[0].weapon = 'hammer';
  for (let k = 0; k < 60; k++) jm.step(dt, zero());     // the arm settles into the guard
  jm.a.begin_throw(jm.a.hands[0], 0);
  let g = 0;
  while (jm.stats.throws === 0 && g++ < 240) jm.step(dt, zero());
  const thrown = jm.shots.find((p) => p.kind === 'blade');
  const spentAfterThrow = jm.a.slots[at(jm.a, 'hammer')].spent;
  let g2 = 0;
  while (jm.loose.length === 0 && g2++ < 400) jm.step(dt, zero());
  out.jup_throw = {
    kind: thrown ? thrown.kind : null, speed: thrown ? +Math.hypot(thrown.vx, thrown.vy).toFixed(1) : null,
    power: thrown ? +thrown.power.toFixed(1) : null, mass: hammer_line.mass,
    spent: spentAfterThrow, loose: jm.loose.length,
  };
  if (!thrown) fail('jupiter cannot throw a hammer: the belt has no throw weapon, so he has no range');
  if (!spentAfterThrow) fail('a thrown hammer stayed on the belt');
  if (jm.loose.length === 0) fail('a thrown weapon never landed on the ground');

  // 19b. the bird fetches it back to the hook it came off, once
  const eagle1 = jm.a.use_eagle();
  jm.step(dt, zero());
  const returned = !jm.a.slots[at(jm.a, 'hammer')].spent;
  const eagleSpent = !!(jm.a.trinkets.eagle && jm.a.trinkets.eagle.spent);
  const eagle2 = jm.a.use_eagle();
  out.jup_eagle = { used: eagle1, returned, spent: eagleSpent, second: eagle2, belt: jm.a.slots.length };
  if (!eagle1) fail('the eagle would not fly');
  if (!returned) fail('the eagle did not put the thrown weapon back on its hook');
  if (!eagleSpent) fail('the eagle flew twice');
  if (eagle2) fail('a spent eagle still answered');

  // 19c. the flint: the next line is a point, and the hand it finds lets go
  const sm = new Match(CLASSES[1], CLASSES[2], null, { level: 1, player_side: 0, time: 30 });
  sm.brains[0] = idle;
  sm.brains[1] = idle;
  sm.a.hand_slot = at(sm.a, 'hammer');
  sm.a.hold[0] = { slot: sm.a.hand_slot, state: 'held' };
  sm.b.hand_slot = at(sm.b, 'sickle');
  sm.a.x = -0.35; sm.b.x = 0.35;
  for (const f of [sm.a, sm.b]) { f.feet[0].x = f.x - f.facing * 0.14; f.feet[1].x = f.x + f.facing * 0.32; }
  for (let k = 0; k < 90; k++) sm.step(dt, zero());
  const flintArmed = sm.a.use_silex();
  sm.a.begin_cut(sm.a.hands[0], { x: 1, y: 0 }, 0);
  let hit = null;
  let g3 = 0;
  while (!hit && g3++ < 300) { sm.step(dt, zero()); if (sm.last_hit && sm.last_hit.attacker === sm.a) hit = sm.last_hit; }
  sm.step(dt, zero());
  out.jup_silex = {
    armed: flintArmed, landed: !!hit, cut: hit ? hit.cut : null, flint: !!(hit && hit.flint),
    their_spent: sm.b.slots[at(sm.b, 'sickle')].spent, loose: sm.loose.length,
    spent: !!(sm.a.trinkets.silex && sm.a.trinkets.silex.spent),
  };
  if (!flintArmed) fail('the flint would not strike');
  if (!hit) fail('the flint line never landed');
  if (hit && hit.cut !== 'thrust') fail(`the flint landed as a ${hit.cut}, not a point`);
  if (!sm.b.slots[at(sm.b, 'sickle')].spent) fail('the flint line did not take the weapon out of the hand it found');

  // 19d. the bash: a ram that was not turned aside steals the weapon
  const bm2 = new Match(CLASSES[1], CLASSES[2], null, { level: 1, player_side: 0, time: 30 });
  bm2.brains[0] = idle;
  bm2.brains[1] = idle;
  bm2.a.hand_slot = at(bm2.a, 'aegis');
  bm2.a.hold[0] = { slot: bm2.a.hand_slot, state: 'held' };
  bm2.b.hand_slot = at(bm2.b, 'sickle');
  bm2.a.x = -0.3; bm2.b.x = 0.3;
  for (const f of [bm2.a, bm2.b]) { f.feet[0].x = f.x - f.facing * 0.14; f.feet[1].x = f.x + f.facing * 0.32; }
  for (let k = 0; k < 90; k++) bm2.step(dt, zero());
  bm2.a.move = bm2.a.cls.moves.find((m) => m.id === 'aegis_ram');
  bm2.a.begin_cut(bm2.a.hands[0], { x: 1, y: 0 }, 0);
  let ram = null;
  let g4 = 0;
  while (!ram && g4++ < 300) { bm2.step(dt, zero()); if (bm2.last_hit && bm2.last_hit.attacker === bm2.a) ram = bm2.last_hit; }
  bm2.step(dt, zero());
  out.jup_bash = {
    landed: !!ram, move: ram ? ram.move : null, their_spent: bm2.b.slots[at(bm2.b, 'sickle')].spent,
    belt: bm2.a.slots.length, stolen: bm2.a.slots.length > 4 ? bm2.a.slots[bm2.a.slots.length - 1].id : null,
    loose: bm2.loose.length,
  };
  if (!ram) fail('the aegis ram never landed');
  if (ram && ram.move !== 'aegis_ram') fail(`the bash was not tagged: ${ram && ram.move}`);
  if (!bm2.b.slots[at(bm2.b, 'sickle')].spent) fail('a landed bash did not knock the weapon out of their hand');
  if (bm2.a.slots.length < 5) fail('the bash knocked a weapon loose and jupiter did not take it');

  // 19e. the spark: an empty hand with the charge is longer than a fist
  const sp = new Fighter({ cls: CLASSES[1], x: 0, facing: 1 });
  sp.hand_slot = -1;
  sp.begin_cut(sp.hands[0], { x: 1, y: 0 }, 0);
  const ar = new Fighter({ cls: CLASSES[3], x: 0, facing: 1 });
  ar.hand_slot = -1;
  ar.begin_cut(ar.hands[0], { x: 1, y: 0 }, 0);
  out.jup_spark = {
    aura: sp.aura, weapon: sp.hands[0].weapon,     reach: WEAPONS.spark.reach, fist: UNARMED.reach,
    archer_weapon: ar.hands[0].weapon,
  };
  if (sp.aura !== 'spark') fail(`an empty-handed jupiter is not carrying the charge: ${sp.aura}`);
  if (sp.hands[0].weapon !== 'spark') fail(`an empty-handed jupiter cut with ${sp.hands[0].weapon}`);
  if (ar.hands[0].weapon !== 'empty') fail('the spark leaked onto a chassis that does not carry it');

  // 19f. the bot throws when the foe is outside the steel
  const jb = new Brain(CLASSES[1], 1);
  const jf = new Fighter({ cls: CLASSES[1], x: 0, facing: 1 });
  jf.hand_slot = at(jf, 'hammer');
  const pf = new Fighter({ cls: CLASSES[2], x: 2.4, facing: -1 });
  jb.decide(jf, pf, 2.4, 1);
  const closeBrain = new Brain(CLASSES[1], 1);
  closeBrain.decide(jf, pf, 0.9, 1);
  out.jup_brain = { far: jb.mode, close: closeBrain.mode };
  if (jb.mode !== 'hurl') fail(`jupiter does not throw at 2.4 m: ${jb.mode}`);

  // 19g. the plate is applied once, not twice (it was in resolve and in take_hit)
  const p1 = new Fighter({ cls: CLASSES[1], x: 0, facing: 1 });
  const p2 = new Fighter({ cls: CLASSES[1], x: 0, facing: 1 });
  p1.take_hit({ power: 10, dir: 1, stun: 0, cut: 'mid', from: null });
  p2.take_hit({ power: 10, dir: 1, stun: 0, cut: 'thrust', from: null });
  const cutD = 100 - p1.hp, pointD = 100 - p2.hp;
  out.plate_once = { cut: +cutD.toFixed(2), thrust: +pointD.toFixed(2), ratio: +(pointD / cutD).toFixed(2) };
  if (!(pointD / cutD > 1.2 && pointD / cutD < 2.4)) {
    fail(`the plate is not applied once: a point lands at ${(pointD / cutD).toFixed(2)}× a cut`);
  }
}

// ---- 20. STUN IS A FLINCH, NOT A LOCK --------------------------------------
// The AI could not be tactical because it could not act: stun scaled with power
// and stacked with itself, and a stun cancelled a draw in flight. Both are pinned
// here, because both looked like "the bot is bad" from the outside.
{
  const mk = (i = 1) => new Fighter({ cls: CLASSES[i], x: 0, facing: 1 });

  // diminishing returns: the same line, repeated, buys less and less time
  const rep = mk();
  const doses = [];
  for (let k = 0; k < 5; k++) {
    rep.stun = 0;
    rep.take_hit({ power: 40, dir: 1, stun: 0.5, cut: 'mid', from: null });
    doses.push(+rep.stun.toFixed(3));
  }
  // a single line cannot stun past the ceiling, however heavy it is
  const heavy = mk();
  heavy.take_hit({ power: 90, dir: 1, stun: 5, cut: 'low', from: null });
  // a different kind of line is not the same line: it lands whole
  const mix = mk();
  mix.take_hit({ power: 40, dir: 1, stun: 0.5, cut: 'mid', from: null });
  mix.stun = 0;
  mix.take_hit({ power: 40, dir: 1, stun: 0.5, cut: 'thrust', from: null });
  // and a line forgotten for the length of the window is back to full weight
  const forgotten = mk();
  forgotten.take_hit({ power: 40, dir: 1, stun: 0.5, cut: 'mid', from: null });
  forgotten.stun = 0;
  forgotten.clock += CC.window + 0.1;
  forgotten.take_hit({ power: 40, dir: 1, stun: 0.5, cut: 'mid', from: null });
  out.cc_diminish = {
    doses, ceiling: +heavy.stun.toFixed(3), other_kind: +mix.stun.toFixed(3),
    after_window: +forgotten.stun.toFixed(3), window: CC.window,
  };
  if (!(doses[0] > doses[1] && doses[1] > doses[2] && doses[2] >= doses[3])) {
    fail(`repeating the same line did not diminish: ${doses}`);
  }
  if (!(doses[0] <= CC.cap + 1e-9)) fail(`a single hit stunned past the ceiling: ${doses[0]}`);
  if (!(heavy.stun <= CC.cap + 1e-9)) fail('a heavy single hit stunned past the ceiling');
  if (!(mix.stun > doses[1])) fail('a different kind of line was punished for the previous one');
  if (!(forgotten.stun > doses[1])) fail('a line forgotten for the whole window still paid the repeat price');

  // a draw already travelling survives the stun that interrupts it
  const d = mk();
  d.start_draw(0);
  const slot0 = d.drawing ? d.drawing.slot : -1;
  const total = d.drawing ? d.drawing.total : 0;
  d.stun = 1.4;                       // longer than the whole draw
  for (let k = 0; k < Math.ceil((total + 0.1) / dt); k++) d.update(hold({}));
  out.draw_through_stun = {
    slot: slot0, held: d.hold[0].slot, state: d.hold[0].state,
    still_stunned: +d.stun.toFixed(2), drawing: !!d.drawing,
  };
  if (d.drawing) fail('a draw stopped dead when the body was stunned: the hand cannot get its weapon out');
  if (d.hold[0].state !== 'held') fail(`a draw overran by a flinch left the hand ${d.hold[0].state}`);
  if (!(d.stun > 0)) fail('the stun ended before the draw did: this test no longer proves anything');

  // a short weapon walks in and fights from inside, it does not trade at the pole's range
  const tank = mk();
  tank.hand_slot = tank.slots.findIndex((s) => s.id === 'hammer');
  const pole = mk(2);
  pole.hand_slot = pole.slots.findIndex((s) => s.id === 'whip');
  // inside his own reach, where the decision is whether to stand and trade or
  // walk through the pole; outside it, the throw is the answer and press is moot
  const tb = new Brain(CLASSES[1], 1);
  tb.decide(tank, pole, 1.0, 1);
  const pressed = tb.press;
  const pressMode = tb.mode;
  const lb = new Brain(CLASSES[1], 1);
  lb.decide(tank, pole, 2.6, 1);
  out.press = { press: pressed, mode: pressMode, far_mode: lb.mode };
  if (!pressed) fail('a hammer facing a naginata did not read as the shorter weapon');
  if (pressMode !== 'strike') fail(`a pressing fighter at 1.0 m chose ${pressMode}, not the cut`);
}

// ---- 21. THE ARCHER'S BRACE: PLANT TO LOOSE, HOLD THE AIR TO SHOOT TRUEST -----
{
  const at = (f, id) => f.slots.findIndex((s) => s.id === id);
  const foe = new Fighter({ cls: CLASSES[0], x: 3, facing: -1 });

  // the brain holds a drawn bow through the step, and looses on the plant
  const stepping = new Fighter({ cls: CLASSES[3], x: 0, facing: 1 });
  stepping.hand_slot = at(stepping, 'solar_bow');
  stepping.charge = 0.5;
  stepping.feet[0].planted = false;
  const sb = new Brain(CLASSES[3], 1);
  sb.think = 999; sb.mode = 'shoot';
  const hold = sb.axes(stepping, foe, dt);
  stepping.feet[0].planted = true;
  stepping.charge = 0.7;
  const pb = new Brain(CLASSES[3], 1);
  pb.think = 999; pb.mode = 'shoot';
  const release = pb.axes(stepping, foe, dt);
  out.bow_plant = { held_mid_step: !!hold.lh_down, loosed_on_plant: !release.lh_down };
  if (!hold.lh_down) fail('the archer let the draw go mid-step: that is a half arrow');
  if (release.lh_down) fail('the archer held a charged draw with the foot planted');

  // and the three braces, measured through the same shot path
  const shot = ({ lift = 0, moving = false } = {}) => {
    const f = new Fighter({ cls: CLASSES[3], x: 0, facing: 1 });
    f.hand_slot = at(f, 'solar_bow');
    f.charge = 1;
    f.target = foe;
    if (lift) f.lift = lift;
    if (moving) {
      f.lean = 0.9;
      f.feet[0].planted = false;
      f.feet[1].x = f.x + 0.9;
    }
    f.loose(WEAPONS.solar_bow);
    return f.pending.length ? +f.pending[0].power.toFixed(2) : 0;
  };
  const stepping_power = shot({ moving: true });
  const planted_power = shot({});
  const hover_power = shot({ lift: 0.3, moving: true });
  out.shot_brace = { stepping: stepping_power, planted: planted_power, hovering: hover_power };
  if (!(planted_power > stepping_power)) fail('a planted shot is no stronger than a moving one');
  if (!(hover_power > planted_power)) fail('the hover is no better a brace than the ground');
}

// ---- 22. THE PYTHIAN AURA, THE LAUREL, AND DELPHI --------------------------
{
  // Jupiter's aura is the charge in an empty hand, and steel grounds it
  const j = new Fighter({ cls: CLASSES[1], x: 0, facing: 1 });
  const j_empty = j.aura;
  j.hand_slot = j.slots.findIndex((s) => s.id === 'gladius');
  const j_steel = j.aura;
  out.jupiter_aura = { empty: j_empty, steel: j_steel };
  if (j_empty !== 'spark') fail(`Jupiter's empty hand reads ${j_empty}, not the spark`);
  if (j_steel !== 'none') fail('steel did not ground Jupiter\'s charge: the aura is still lit');

  // Apollo's is the Pythian light, in the hand or out of it
  const ap = new Fighter({ cls: CLASSES[3], x: 0, facing: 1 });
  out.apollo_aura = ap.aura;
  if (ap.aura !== 'pythian') fail(`Apollo's aura reads ${ap.aura}, not the Pythian light`);

  // THE RAYSTRIDE: off the ground he keeps travelling, and the feet come with him
  const dr = new Fighter({ cls: CLASSES[3], x: 0, facing: 1, driven: true });
  dr.flap();
  const x0 = dr.x;
  for (let k = 0; k < 30; k++) dr.update(hold({}));
  out.raystride = { climbed: +(dr.x - x0).toFixed(2), lift: +dr.lift.toFixed(2) };
  if (!(dr.lift > 0.2)) fail('the hover never left the ground: the drift test proves nothing');
  if (!(dr.x - x0 > 0.10)) fail(`a hovering archer did not travel like light: ${out.raystride.climbed} m`);

  // THE LAUREL: a moving archer is a braced archer for its two seconds
  const foe = new Fighter({ cls: CLASSES[0], x: 3, facing: -1 });
  const shot_with = (steady) => {
    const f = new Fighter({ cls: CLASSES[3], x: 0, facing: 1 });
    f.hand_slot = f.slots.findIndex((s) => s.id === 'solar_bow');
    f.charge = 1;
    f.target = foe;
    f.lean = 0.9;
    f.feet[0].planted = false;
    f.feet[1].x = f.x + 0.9;
    const balanced_before = f.balanced();
    const used = steady ? f.use_laurel() : false;
    f.loose(WEAPONS.solar_bow);
    return { power: +f.pending[0].power.toFixed(2), balanced_before, used, balanced_after: f.balanced() };
  };
  const plain = shot_with(false);
  const laurel = shot_with(true);
  out.laurel = { plain: plain.power, laurel: laurel.power, before: plain.balanced_before, after: laurel.balanced_after };
  if (plain.balanced_before) fail('the moving archer was already balanced: the laurel test proves nothing');
  if (!laurel.used) fail('the laurel would not strike');
  if (!laurel.balanced_after) fail('the laurel did not hold the body over its feet');
  if (!(laurel.power > plain.power)) fail('a laurel-steadied shot was no stronger than an unsteady one');

  // DELPHI: the bind he has called is the bind he wins, even on the worse line
  const bind = (oracle) => {
    // the greatsword's overhead against the grass-cutter's thrust is a bind he
    // loses on the steel (0.57 to 0.99): if the oracle cannot win this, it is
    // nothing. Called on two bodies rather than a match so the geometry is the
    // test's, not the footwork's.
    const a = new Fighter({ cls: CLASSES[3], x: -0.45, facing: 1 });
    const b = new Fighter({ cls: CLASSES[0], x: 0.45, facing: -1 });
    a.hand_slot = a.slots.findIndex((s) => s.id === 'golden_sword');
    b.hand_slot = b.slots.findIndex((s) => s.id === 'kusanagi');
    for (const f of [a, b]) {
      f.feet[0].x = f.x - f.facing * 0.14;
      f.feet[1].x = f.x + f.facing * 0.32;
    }
    if (oracle) { a.trinkets.delphi.spent = true; a.foresaw = 3.0; }
    a.knees[0] = 1;
    a.begin_cut(a.hands[1], { x: 1, y: 0 }, 1);     // the overhead: the worst line
    b.elbows[1] = 1;
    b.begin_cut(b.hands[1], { x: -1, y: 0 }, 1);    // the thrust: the best one
    let cam = null;
    for (let k = 0; k < 200 && !cam; k++) {
      a.update(hold({}), b);
      b.update(hold({}), a);
      cam = cam_resolve(a, b, []);
    }
    return { winner: cam ? cam.winner.cls.id : null, spent: a.foresaw };
  };
  const plain_bind = bind(false);
  const oracle_bind = bind(true);
  out.delphi = { plain: plain_bind.winner, oracle: oracle_bind.winner, left: +oracle_bind.spent.toFixed(2) };
  if (plain_bind.winner !== 'susanoo') fail(`no bind, or the wrong winner, without the oracle (${plain_bind.winner})`);
  if (oracle_bind.winner !== 'apollo') fail(`Delphi did not win a bind it had already seen (${oracle_bind.winner})`);
  if (oracle_bind.spent > 0) fail('Delphi was not spent on the bind it won');
}

// ---- 23. THE WINGS: FLAP, HOLD, GUARD, BUFFET, AND THE PLAGUE ARROW ---------
{
  const ap = () => new Fighter({ cls: CLASSES[3], x: 0, facing: 1, driven: true });

  // the wings are belt weapons that are never drawn: two slots, worn
  const w = ap();
  const wing_slots = w.slots.filter((s) => WEAPONS[s.id].wing).map((s) => s.id);
  const reachable = [0, 1].flatMap((hand) => w.draw_candidates(hand)).map((k) => w.slots[k].id);
  out.wings_worn = { slots: wing_slots, drawable: reachable };
  if (wing_slots.length !== 2) fail(`Apollo carries ${wing_slots.length} wings, not two`);
  if (reachable.some((id) => WEAPONS[id].wing)) fail('a wing showed up on the draw wheel: a wing is worn, not drawn');

  // ONE STROKE, ONE HOLD, ONE SLOW DESCENT. He climbs on the beat, the aura hangs
  // him at the top long enough to draw and loose, then the air lets him down.
  const f = ap();
  f.flap();
  const second = f.flap();          // inside the same beat: refused
  const climbed = [];
  for (let k = 0; k < 40; k++) { f.update(hold({})); if (k % 10 === 9) climbed.push(+f.lift.toFixed(2)); }
  // the top of the stroke, and how long the aura hangs him there
  let held = 0;
  while (f.lift < 0.59 && held < 3) { f.update(hold({})); held += WORLD.dt; }
  const peak = f.lift;
  let hang = 0;
  while (f.lift_hold > 0 && hang < 5) { f.update(hold({})); hang += WORLD.dt; }
  const top = f.lift;
  for (let k = 0; k < 60; k++) f.update(hold({}));
  out.wing_ladder = {
    climb: climbed, peak: +peak.toFixed(2), hang: +hang.toFixed(2),
    descended: +(top - f.lift).toFixed(2), still_airborne: f.lift > 0.2,
  };
  if (second) fail('a second downstroke was available inside the beat');
  if (!(peak >= 0.58)) fail(`a stroke only lifted him to ${peak.toFixed(2)}`);
  if (!(hang > 1.4)) fail(`the aura hung him at the top for ${hang.toFixed(2)}s — not enough to draw and loose`);
  if (!(f.lift < top - 0.05)) fail('he never came down after the hold: that is a jet, not a wingbeat');

  // THE WING AS A GUARD: it takes some of a cut, and less than a board does
  const hit = (fighter, power = 10) => {
    fighter.take_hit({ power, dir: 1, stun: 0.0, cut: 'mid' });
    return +(100 - fighter.hp).toFixed(2);
  };
  // a wing covers the opening a committed cut leaves, so the guard test is a
  // body with its hands in the air, not a body standing still
  const winged_f = ap();
  winged_f.hands[0].phase = 'extend';
  const winged = hit(winged_f);
  const folded = ap();
  folded.hands[0].phase = 'extend';
  folded.wing_beat();
  const unguarded = hit(folded);
  const board = new Fighter({ cls: CLASSES[1], x: 0, facing: 1 });
  board.hand_slot = board.slots.findIndex((s) => s.id === 'aegis');
  board.hold[0] = { slot: board.hand_slot, state: 'held' };
  const shielded = hit(board);
  out.wing_guard = { wing: winged, folded: unguarded, aegis: shielded };
  if (!(winged < unguarded)) fail('a spread wing took nothing off the blow');
  if (!(winged > shielded)) fail('a wing blocked as well as a board: it is supposed to let more through');

  // THE BUFFET: a big unarmed line that needs no hand, so it works with the bow
  const bf = ap();
  bf.hand_slot = bf.slots.findIndex((s) => s.id === 'solar_bow');
  bf.hold[0] = { slot: bf.hand_slot, state: 'held' };
  const foe = new Fighter({ cls: CLASSES[0], x: 1.2, facing: -1 });
  const swung = bf.wing_beat();
  let wing_hit = null;
  for (let k = 0; k < 60 && !wing_hit; k++) {
    bf.update(hold({}), foe);
    foe.update(hold({}), bf);
    wing_hit = resolve(bf, foe);
  }
  out.wing_beat = { swung, bow_in_hand: !!bf.slot, hit: !!wing_hit, weapon: wing_hit ? wing_hit.weapon : null };
  if (!swung) fail('the wings would not beat');
  if (!wing_hit) fail('a wing buffet at 1.2 m landed nothing');
  if (wing_hit && wing_hit.weapon !== 'wing_l') fail(`the buffet landed with ${wing_hit.weapon}, not a wing`);

  // THE PLAGUE ARROW: the point is not the payload
  const shooter = ap();
  shooter.hand_slot = shooter.slots.findIndex((s) => s.id === 'solar_bow');
  shooter.hold[0] = { slot: shooter.hand_slot, state: 'held' };
  shooter.charge = 1;
  shooter.target = new Fighter({ cls: CLASSES[0], x: 3, facing: -1 });
  shooter.loose(WEAPONS.solar_bow);
  const arrow = shooter.pending[0];
  const victim = new Fighter({ cls: CLASSES[0], x: 0, facing: 1, driven: true });
  victim.apply_venom(arrow.venom);
  const before = victim.hp;
  for (let k = 0; k < 120; k++) victim.update(hold({}));
  const bled = +(before - victim.hp).toFixed(2);
  const capped = victim.venom.stacks;
  victim.apply_venom(arrow.venom);
  victim.apply_venom(arrow.venom);
  out.plague = { carried: !!arrow.venom, bled_in_1s: bled, stacks: capped, capped_at: victim.venom.stacks };
  if (!arrow.venom) fail('the arrow left the bow without its venom');
  if (!(bled > 1.0)) fail(`the plague took ${bled} hp in a second: it is not a payload`);
  if (!(capped >= 1)) fail('the first arrow left no venom in the body');
  if (victim.venom.stacks > arrow.venom.stacks) fail('the plague stacked past its own cap');

  // THE GOLDEN SWORD IS A TWO-HANDER: the back hand is committed to it
  const gs = ap();
  const gk = gs.slots.findIndex((s) => s.id === 'golden_sword');
  gs.hand_slot = gk;
  gs.hold[0] = { slot: gk, state: 'held' };
  gs.hold[1] = { slot: gk, state: 'grip' };
  const two_hand = gs.grip_of(gk).power;
  const one_hand = gs.grip_of(gk).hands;
  out.golden = { two_hand_power: +two_hand.toFixed(2), hands: one_hand, locks_off: !!WEAPONS.golden_sword.locks_off };
  if (one_hand !== 2) fail('the golden sword did not take the back hand');
  if (!WEAPONS.golden_sword.locks_off) fail('a greatsword that leaves the back hand free is not a greatsword');
}

// ---- 24. THE WINGS AS GEOMETRY, AND THE SHOVE AS MASS ---------------------
// There are no lift jets any more: the wing the rules fly on is solved in
// wings.js, so a beat, a buffet and a guard can be checked without a browser.
{
  const ap = (x = 0) => {
    const f = new Fighter({ cls: CLASSES[3], x, facing: 1, driven: true });
    f.update(hold({}));
    return f;
  };
  const pose_of = (f, side = -1, lead = 0) => {
    const pose = wing_pose(f, lead);
    return { pose, chain: wing_chain(f, pose, side) };
  };

  // folded on the ground: a worn pair of wings is a compact thing on the back
  const rest = ap();
  const f0 = pose_of(rest);
  out.wings_folded = {
    open: +f0.pose.open.toFixed(2), span: +f0.chain.span.toFixed(2),
    wrist: [+(f0.chain.wrist.x - f0.pose.shoulder.x).toFixed(2), +(f0.chain.wrist.y - f0.pose.shoulder.y).toFixed(2)],
  };
  if (f0.pose.open > 0.05) fail('Apollo stands with his wings out: nothing folded them');
  if (!(f0.chain.span < 0.75)) fail(`the folded wing spans ${f0.chain.span.toFixed(2)} m`);
  if (!(f0.chain.wrist.y > f0.pose.shoulder.y)) fail('the folded wing hangs below the shoulder instead of over the back');

  // the downstroke: the drive peaks, the wing goes below the shoulder, he climbs
  const fl = ap();
  const beat = fl.flap();
  let peak = null, lowest = Infinity;
  for (let k = 0; k < 30; k++) {
    fl.update(hold({}));
    const s = pose_of(fl);
    lowest = Math.min(lowest, s.chain.wrist.y - s.pose.shoulder.y);
    if (!peak || s.pose.drive > peak.pose.drive) peak = s;
  }
  out.wings_flap = {
    beat, drive: +peak.pose.drive.toFixed(2), lift: +fl.lift.toFixed(2),
    wrist_at_bottom: +(peak.chain.wrist.y - peak.pose.shoulder.y).toFixed(2),
  };
  if (!beat) fail('the wings would not beat');
  if (!(peak.pose.drive > 0.6)) fail('a flap never drew a downstroke');
  if (!(lowest < 0)) fail('the downstroke never took the wing below the shoulder');
  if (!(fl.lift > 0.02)) fail('the downstroke lifted nothing');

  // the buffet: both wings are thrown forward and across the body
  const bf = ap();
  const beaten = bf.wing_beat();
  let swung = null;
  for (let k = 0; k < 90; k++) {
    bf.update(hold({}));
    const s = pose_of(bf, 1);
    if (!swung || s.pose.sweep > swung.pose.sweep) swung = s;
  }
  const ahead = swung.chain.wrist.x - swung.pose.shoulder.x;
  out.wings_buffet = { beat: beaten, sweep: +swung.pose.sweep.toFixed(2), wrist_forward: +ahead.toFixed(2) };
  if (!beaten) fail('the wings would not buffet');
  if (!(swung.pose.sweep > 0.9)) fail('a buffet never finished its sweep');
  if (!(ahead > 0.05)) fail('the buffet swept the wing backwards, not across the body');

  // the guard: both hands on a haft, and the near wing covers the flank
  const gd = ap();
  gd.hands[0].phase = 'extend';
  const g = pose_of(gd, 1);
  out.wings_guard_pose = {
    guard: g.pose.guard, span: +g.chain.span.toFixed(2),
    forward: +(g.chain.wrist.x - g.pose.shoulder.x).toFixed(2),
  };
  if (g.pose.guard !== 1) fail('a wing did not come across a committed body');
  if (!(g.chain.wrist.x > g.pose.shoulder.x)) fail('the guard wing sits behind the shoulder');

  // THE SHOVE CARRIES MASS: the heavy chassis keeps his ground
  const shove = (clsA, clsB) => {
    const m = new Match(clsA, clsB, null, { level: 1, player_side: 0 });
    m.brains[0] = { axes: () => zero(), reset() {} };
    m.brains[1] = { axes: () => zero(), reset() {} };
    m.a.x = -0.2; m.b.x = 0.2;
    for (const f of [m.a, m.b]) {
      f.feet[0].x = f.x - f.facing * 0.14;
      f.feet[1].x = f.x + f.facing * 0.32;
    }
    const a0 = m.a.x, b0 = m.b.x;
    for (let k = 0; k < 40; k++) m.step(dt, zero());
    return { heavy: +(a0 - m.a.x).toFixed(3), light: +(m.b.x - b0).toFixed(3), gap: +Math.abs(m.b.x - m.a.x).toFixed(2) };
  };
  const heavy = shove(CLASSES[1], CLASSES[3]);   // 108 kg v 66 kg
  const even = shove(CLASSES[0], CLASSES[2]);    // 76 v 72
  out.shove_mass = { heavy, even };
  if (!(heavy.heavy >= 0 && heavy.light >= 0)) fail('the shove pulled the bodies together');
  if (!(heavy.light > heavy.heavy)) fail('66 kg gave no more ground than 108 kg');
  if (!(Math.abs(even.heavy - even.light) < 0.05)) fail('equal masses did not share the shove');

  // AND JUPITER WALKS HIS THROW IN: hurl is a closing move, not a siege
  const jb = new Brain(1);
  const jf = new Fighter({ cls: CLASSES[1], x: -3.2, facing: 1, driven: true });
  jf.hand_slot = jf.slots.findIndex((s) => s.id === 'hammer');
  jf.hold[0] = { slot: jf.hand_slot, state: 'held' };
  jf.update(hold({}));
  const jfoe = new Fighter({ cls: CLASSES[3], x: 2.6, facing: -1, driven: true });
  let advanced = 0, first = null;
  for (let k = 0; k < 60; k++) {
    const ax = jb.axes(jf, jfoe, dt);
    if (k === 0) first = jb.mode;
    advanced = Math.max(advanced, ax.x);
    jf.update(ax, jfoe);
    jfoe.update(hold({}), jf);
  }
  out.jupiter_hurl = { first, walked_in: +advanced.toFixed(2), x: +jf.x.toFixed(2) };
  if (first !== 'hurl') fail(`a hammer at 5.8 m was not a throw: ${first}`);
  if (!(advanced > 0)) fail('Jupiter throws from a standstill: hurl never walks in');
}

// ---- 25. THE BOARD IS A SHIELD, NOT AN OFFENSE ----------------------------
// Two leaks, both rules and not tuning: a shield's line cut like a blade, and the
// anvil threw his belt empty and then fought the clinch with 9 power of board.
{
  const jup = (x = 0) => {
    const f = new Fighter({ cls: CLASSES[1], x, facing: 1, driven: true });
    f.update(hold({}));
    return f;
  };
  const board_at = (f) => f.slots.findIndex((s) => s.id === 'aegis');

  // ONE STEEL EDGE ALWAYS STAYS. With another blade still on the belt the hand
  // throws; on the last one it cuts, because a board is not a plan.
  const f = jup();
  const k = f.slots.findIndex((s) => s.id === 'gladius');
  const spare = f.spare_steel(k);
  for (let i = 0; i < f.slots.length; i++) {
    if (i !== board_at(f) && i !== k) f.slots[i].spent = true;
  }
  const last = f.spare_steel(k);
  out.board_reserve = { spare_steel_with_two_blades: spare, spare_steel_on_the_last: last };
  if (!spare) fail('Jupiter would not throw with two blades still on the belt');
  if (last) fail('the last steel blade on the belt was still worth throwing');

  // and the press on that last blade is a cut, not a throw
  f.hand_slot = k;
  f.hold[0] = { slot: k, state: 'held' };
  f.slots[k].on = 'hand';
  f.press_hand(0, hold({ x: 0.6, y: 0 }));
  out.board_last_press = { phase: f.hands[0].phase, thrown: !!f.hands[0].throw, weapon: f.hands[0].weapon };
  if (f.hands[0].throw) fail('the last steel blade left his hand as a throw anyway');

  // A SHIELD DOES NOT CUT. The same swing, once with the board and once with the
  // hammer: the board owns air and rocks the body, the hammer opens it.
  const swing = (slot_of) => {
    const a = jup(-0.55);
    const b = jup(0.55);
    const kk = a.slots.findIndex((s) => s.id === slot_of);
    // everything else on the belt is spent, so this press cuts instead of being
    // thrown: the throw rule is checked above, not here
    a.slots.forEach((s, i) => { if (i !== kk) s.spent = true; });
    a.hand_slot = kk;
    a.hold[0] = { slot: kk, state: 'held' };
    a.hold[1] = { slot: -1, state: 'free' };
    a.slots[kk].on = 'hand';
    const before = b.hp;
    a.press_hand(0, hold({ x: 0.8, y: 0 }));
    let hit = null;
    for (let i = 0; i < 90 && !hit; i++) {
      a.update(hold({}), b);
      b.update(hold({}), a);
      hit = resolve(a, b);
    }
    return { weapon: slot_of, landed: !!hit, power: hit ? +hit.power.toFixed(2) : null, lost: +(before - b.hp).toFixed(2), stun: +b.stun.toFixed(2) };
  };
  const board_hit = swing('aegis');
  const hammer_hit = swing('hammer');
  out.board_swing = { board: board_hit, hammer: hammer_hit };
  if (!board_hit.landed) fail('a board line at 1.1 m landed nothing');
  if (!(board_hit.power < WEAPONS.aegis.power * 0.5)) fail(`a shield cut for ${board_hit.power}: it is still a blade`);
  if (!(board_hit.lost < hammer_hit.lost)) fail('a board opened more tissue than the hammer');

  // AND IN A REAL MATCH the anvil's clinch is steel: count his cuts by weapon
  seed(7);
  const m = new Match(CLASSES[1], CLASSES[3], null, { level: 1, player_side: -1 });
  const by = {};
  const orig = Fighter.prototype.begin_cut;
  Fighter.prototype.begin_cut = function (h, a, i) {
    const was = h.phase;
    orig.call(this, h, a, i);
    if (this.cls.id === 'jupiter' && h.phase === 'windup' && h.t === 0 && was !== 'windup') {
      by[h.weapon] = (by[h.weapon] || 0) + 1;
    }
  };
  let mt = 0;
  while (m.state !== 'done' && mt < 60) { m.step(dt); mt += dt; }
  Fighter.prototype.begin_cut = orig;
  const cuts = Object.values(by).reduce((s, n) => s + n, 0);
  const board_share = +((by.aegis || 0) / Math.max(1, cuts)).toFixed(2);
  out.board_share = { cuts: by, share: board_share };
  if (!(board_share < 0.2)) fail(`the board is ${Math.round(board_share * 100)}% of Jupiter's cuts: he is fighting with his shield`);

  // putting the steel away has a duration instead of throwing on the way out
  const sh = jup();
  sh.hand_slot = 0;
  sh.hold[0] = { slot: 0, state: 'held' };
  const sheathed = sh.start_sheathe(0);
  out.sheathe = { started: sheathed, seconds: +sh.sheathe_t.toFixed(2) };
  if (!sheathed || !(sh.sheathe_t > 0)) fail('putting the steel away has no duration');
}

// ---- 26. the pomegranate: one seed, four jobs -------------------------------
// The wall is not an aura and not a stance. It is the pomegranate, planted: a
// barrier she walks through, a blood bank only her sickle can harvest, a hedge that
// grows its own vines and fights for her, and a seed she gets back by burning it
// herself. An enemy who cuts it down takes it for the rest of the round.
{
  const kit = CLASSES[2];
  out.bramble = { belt: kit.loadout.join(','), regalia: kit.trinkets.join(',') };
  if (kit.loadout.join(',') !== 'torch,sickle,whip,key_scepter') fail(`persephone's belt is ${kit.loadout.join(',')}`);
  if (kit.trinkets.join(',') !== 'pomegranate,crown') fail(`persephone's regalia are ${kit.trinkets.join(',')}`);

  // ONE SEED, ONE WALL
  const m = new Match(CLASSES[2], CLASSES[3], null, { level: 1, player_side: -1 });
  const p = m.a;
  p.want_wall = true;
  m.step(dt);
  const wall = m.walls[0];
  out.bramble.plant = {
    walls: m.walls.length, spent: p.trinkets.pomegranate.spent,
    hp: wall ? +wall.hp.toFixed(0) : null, x: wall ? +wall.x.toFixed(2) : null,
  };
  if (m.walls.length !== 1) fail('the pomegranate did not plant a wall');
  if (!p.trinkets.pomegranate.spent) fail('planting the wall did not spend the seed');
  if (m.plant_wall(p) !== false) fail('the pomegranate planted twice');
  if (m.walls.length !== 1) fail('a second wall grew while one was standing');

  // THE BRAMBLE GROWS ITS OWN LINE. A standing wall lashes the body at it on the
  // wall's own clock, with no hand of hers: that is the dual wield — the hedge fights
  // while she keeps a weapon. She is never a target of her own bramble.
  const vines = (() => {
    const vm = new Match(CLASSES[2], CLASSES[1], null, { level: 1, player_side: 0 });
    const vp = vm.a, vj = vm.b;
    vm.brains[1] = { axes: () => hold({}), reset() {} };
    const scep = vp.slots.findIndex((s) => s.id === 'key_scepter');
    vp.hand_slot = scep;
    vp.hold[0] = { slot: scep, state: 'held' };
    vp.hold[1] = { slot: -1, state: 'free' };
    vp.slots[scep].on = 'hand';
    vp.want_wall = true;
    vm.step(dt, hold({}));
    const w = vm.walls.find((x) => x.owner === vp);
    if (!w) return { planted: false };
    // he stands at the bramble, on the far side from her, inside the vines' reach
    vj.x = w.x + 0.9;
    vj.facing = -1;
    const his_hp = vj.hp;
    const her_hp = vp.hp;
    let t = 0, ev = null;
    while (t < 5 && !ev) {
      vm.step(dt, hold({}));
      t += dt;
      ev = vm.events.find((e) => e.type === 'wall_vine' && e.hit);
    }
    return {
      planted: true,
      hand: vp.weapon_id,
      his_hp: +(his_hp - vj.hp).toFixed(2),
      her_hp: +(her_hp - vp.hp).toFixed(2),
      landed: !!ev,
      seconds: +t.toFixed(2),
    };
  })();
  out.bramble.vines = vines;
  if (!vines.planted) fail('the seed did not plant a wall for the vine test');
  else {
    if (!vines.landed) fail('a body standing at the wall for five seconds was never lashed');
    if (!(vines.his_hp > 0.2)) fail(`the vines took ${vines.his_hp} hp off the body at the wall`);
    if (vines.hand !== 'key_scepter') fail(`her hand left the scepter while the wall fought (${vines.hand})`);
    if (!(vines.her_hp <= 0.01)) fail(`her own bramble lashed her for ${vines.her_hp} hp`);
  }

  // THE BLOOD BANK. She has to be carrying the wound the wall can pay for.
  p.tissue.damage(60, { part: 'chest', side: 0 });
  p.hp = p.tissue.hp();
  const hurt = p.hp;
  const wall0 = wall.hp;
  const take = m.bramble_cut(wall, p, WEAPONS.sickle);
  out.bramble.harvest = {
    take: +(take || 0).toFixed(2), wall: +wall.hp.toFixed(1), was: +wall0.toFixed(1),
    hp: +p.hp.toFixed(1), was_hp: +hurt.toFixed(1),
  };
  if (!(take > 0)) fail('the sickle took nothing from her own wall');
  if (!(p.hp > hurt)) fail('harvesting the wall gave her body nothing');

  // ONLY THE HOOK HARVESTS. The whip is her own arm and the rod passes through the
  // hedge; if either could take its health, the bank was never the sickle's alone.
  const bank_hands = (() => {
    const bm = new Match(CLASSES[2], CLASSES[2], null, { level: 1, player_side: 1 });
    bm.a.want_wall = true;
    bm.step(dt, hold({}));
    const w = bm.walls.find((x) => x.owner === bm.a);
    if (!w) return { planted: false };
    bm.a.tissue.damage(60, { part: 'chest', side: 0 });
    bm.a.hp = bm.a.tissue.hp();
    const before = +w.hp.toFixed(2);
    const whip = bm.bramble_cut(w, bm.a, WEAPONS.whip);
    const scepter = bm.bramble_cut(w, bm.a, WEAPONS.key_scepter);
    const after = +w.hp.toFixed(2);
    const sickle = bm.bramble_cut(w, bm.a, WEAPONS.sickle);
    return {
      planted: true, whip: whip === null, scepter: scepter === null,
      unchanged: Math.abs(after - before) < 0.01, sickle: +(sickle || 0).toFixed(2),
    };
  })();
  out.bramble.bank_hands = bank_hands;
  if (!bank_hands.planted) fail('the seed did not plant a wall for the bank-hands test');
  else {
    if (!bank_hands.whip) fail('the whip took health out of the bramble');
    if (!bank_hands.scepter) fail('the key scepter took health out of the bramble');
    if (!bank_hands.unchanged) fail('a hand that is not the sickle still moved the wall\'s health');
    if (!(bank_hands.sickle > 0)) fail('the sickle no longer harvests the bramble');
  }

  // AND THE WHOLE BANK, DRAINED. A wall's health is hers point for point, so a
  // body that is actually hurt gets the wall's 55 hp back in bar — provided she
  // spends the cuts while the wound is still there.
  const bank = (() => {
    const a = new Fighter({ cls: CLASSES[2], x: 0, facing: 1, driven: true });
    a.tissue.damage(160, { part: 'chest', side: 0 });
    a.hp = a.tissue.hp();
    const w = { owner: a, x: 0.62, hp: BRAMBLE.hp, max: BRAMBLE.hp };
    const was = a.hp;
    let cuts = 0;
    const mm = { bramble_cut: Match.prototype.bramble_cut.bind({ events: [] }) };
    while (w.hp > 0 && cuts < 20) {
      mm.bramble_cut(w, a, WEAPONS.sickle);
      cuts++;
    }
    return { cuts, wall_left: +w.hp.toFixed(1), hp_back: +(a.hp - was).toFixed(1), was: +was.toFixed(1) };
  })();
  out.bramble.bank = bank;
  if (!(bank.hp_back > 20)) fail(`draining a whole wall gave her back only ${bank.hp_back} hp`);
  if (!(bank.cuts <= 8)) fail(`draining the wall took ${bank.cuts} cuts`);

  // HER OWN STEEL EMPTIES THE WALL AND THE SEED DIES WITH IT. A bramble spent to
  // nothing is dead the way it is dead when he cuts the last of it — her hand is not
  // a reclaim, the torch is. This is the risk the bank is built on: eat too deep and
  // the wall becomes the one thing she cannot get back.
  const drained = (() => {
    const dm = new Match(CLASSES[2], CLASSES[2], null, { level: 1, player_side: 1 });
    dm.a.want_wall = true;
    dm.step(dt, hold({}));
    const mine = () => dm.walls.find((w) => w.owner === dm.a);
    if (!mine()) return { planted: false };
    dm.a.tissue.damage(70, { part: 'chest', side: 0 });
    dm.a.hp = dm.a.tissue.hp();
    const was = dm.a.hp;
    let cuts = 0;
    while (cuts < 20) {
      const w = mine();
      if (!w || w.hp <= 0) break;
      dm.bramble_cut(w, dm.a, WEAPONS.sickle);
      cuts++;
    }
    const emptied = mine() ? +mine().hp.toFixed(1) : null;
    dm.step(dt, hold({}));
    const seed = dm.a.trinkets.pomegranate;
    return {
      planted: true,
      cuts,
      wall_left_before_step: emptied,
      walls: dm.walls.filter((w) => w.owner === dm.a).length,
      hp_back: +(dm.a.hp - was).toFixed(1),
      spent: seed.spent,
      lost: dm.a.wall_lost,
      by: (dm.events.find((e) => e.type === 'wall_down') || {}).by || null,
      chain: dm.events.some((e) => e.type === 'wall_chain'),
      replant: dm.plant_wall(dm.a),
    };
  })();
  out.bramble.drained = drained;
  if (!drained.planted) fail('the seed did not plant a wall for the drain test');
  else {
    if (!(drained.wall_left_before_step <= 0)) fail(`the sickle left the wall at ${drained.wall_left_before_step} hp`);
    if (drained.walls !== 0) fail('a wall drained to nothing with her own steel was left standing');
    if (!(drained.hp_back > 20)) fail(`draining her own wall gave her back only ${drained.hp_back} hp`);
    if (drained.by !== 'own') fail(`her own cuts did not kill the wall (${drained.by})`);
    if (!drained.spent) fail('a wall she drained herself did not keep the seed spent');
    if (!drained.lost) fail('a wall she drained herself did not count as lost for the round');
    if (drained.replant) fail('a dead seed planted another wall');
    if (drained.chain) fail('her own cuts transferred a chain to her');
  }

  // THE STRING THAT KILLS IT LANDS ON HER. Three of his cuts inside the chain window
  // are one run, and the run that takes the wall down comes through the broken bramble:
  // half of it. Three pokes spread past the window are not a string — only the last one
  // is still loaded when the wall breaks — so only that one lands. A string is three
  // blows long and no longer, but there is no ceiling on what those three carry, and
  // each blow in the run lands 1% heavier and costs her 1% of her steadiness.
  const chain = (() => {
    const run = (gaps, power = 8) => {
      const cm = new Match(CLASSES[2], CLASSES[2], null, { level: 1, player_side: 1 });
      cm.a.want_wall = true;
      cm.step(dt, hold({}));
      const w = cm.walls.find((x) => x.owner === cm.a);
      if (!w) return null;
      const was = cm.a.hp;
      let t = 0;
      w.t = 0;
      for (const gap of gaps) { t += gap; w.t = t; cm.wall_struck(w, cm.b, power); }
      const stagger = +cm.a.stagger.toFixed(3);
      w.hp = 0;
      const n0 = cm.events.length;
      cm.step(dt, hold({}));
      const landed = cm.events.slice(n0).filter((e) => e.type === 'wall_chain');
      return {
        hits: gaps.length,
        e: landed.length,
        dmg: landed.length ? +landed[0].dmg.toFixed(2) : 0,
        counted: landed.length ? landed[0].hits : 0,
        lost_hp: +(was - cm.a.hp).toFixed(1),
        stagger,
        chain_hits: cm.a.wall_chain,
      };
    };
    return {
      string: run([0.3, 0.3, 0.3]),
      scattered: run([1.0, 1.0, 1.0]),
      long: run([0.2, 0.2, 0.2, 0.2, 0.2, 0.2]),
      heavy: run([0.3, 0.3, 0.3], 20),
    };
  })();
  out.bramble.chain = chain;
  if (!chain.string || !chain.scattered) fail('the seed did not plant a wall for the chain test');
  else {
    if (chain.string.e !== 1) fail('a string that broke the wall did not land on her');
    if (chain.string.counted !== 3) fail(`only ${chain.string.counted} hits were read as one string`);
    // 8 + 8.08 + 8.16 = 24.24, halved: 12.12. No cap, so the run's own size is the toll.
    if (!(chain.string.dmg > 11.9 && chain.string.dmg < 12.3)) fail(`the string handed her ${chain.string.dmg} hp`);
    if (!(chain.string.lost_hp > 5)) fail('the string landed but took nothing off her bar');
    if (!(chain.string.stagger >= 0.029)) fail(`a three-blow string cost her ${chain.string.stagger} of steadiness`);
    if (chain.scattered.e !== 1) fail('a broken wall with only one live hit did not land it');
    if (!(chain.scattered.dmg <= 4.01)) fail(`three pokes a second apart handed her ${chain.scattered.dmg} hp`);
    if (chain.long.counted !== 3) fail(`a six-blow run was read as ${chain.long.counted} hits`);
    if (Math.abs(chain.long.dmg - chain.string.dmg) > 0.02) fail('blows past the third still loaded the string');
    // three heavy blows is more than the old 24 hp ceiling ever allowed: the length is
    // what is capped, never the weight
    if (!(chain.heavy.dmg > 24)) fail(`a heavy three-blow string handed her only ${chain.heavy.dmg} hp`);
  }

  // AND THE THRESHOLDS THE BRAIN PLAYS BY ARE BALANCE, SO THEY LIVE IN THE CONFIG
  out.bramble.tuning = {
    hurt: BRAMBLE.hurt, whole: BRAMBLE.whole, thin: BRAMBLE.thin,
    quiet: BRAMBLE.quiet, stand: BRAMBLE.stand, keep: BRAMBLE.keep,
    chain_len: BRAMBLE.chain_len, chain_power: BRAMBLE.chain_power,
    chain_stability: BRAMBLE.chain_stability,
  };
  if (!(BRAMBLE.keep > 0)) fail('a harvest floor of nothing lets the last cut kill the seed');
  if (!(BRAMBLE.thin > BRAMBLE.keep)) fail('the thin threshold is at or under the harvest floor');
  if (BRAMBLE.chain_len !== 3) fail(`a string is ${BRAMBLE.chain_len} blows long, not three`);
  if (!(BRAMBLE.chain_power > 0)) fail('the string does not get heavier as it runs');
  if (!(BRAMBLE.chain_stability > 0)) fail('standing behind a string costs her no steadiness');
  if ('chain_cap' in BRAMBLE) fail('the transfer is capped again: the length is the cap');

  // BURNING IT TAKES THE WHOLE WALL AND HANDS THE SEED BACK
  m.bramble_cut(wall, p, WEAPONS.torch);
  m.step(dt);
  out.bramble.burn = { walls: m.walls.length, spent: p.trinkets.pomegranate.spent };
  if (m.walls.length !== 0) fail('the torch did not take the bramble down');
  if (p.trinkets.pomegranate.spent) fail('burning her own wall did not give the seed back');
  if (!m.plant_wall(p)) fail('she cannot plant again after burning her own wall');

  // AN ENEMY WHO CUTS IT DOWN TAKES IT FOR GOOD
  const wall2 = m.walls[0];
  wall2.hp = 0;
  m.step(dt);
  out.bramble.lost = { walls: m.walls.length, spent: p.trinkets.pomegranate.spent, lost: p.wall_lost };
  if (!p.wall_lost) fail('an enemy-cut wall is not lost for the round');
  if (m.plant_wall(p) !== false) fail('a lost pomegranate planted another wall');

  // THE SCEPTER GOES THROUGH A WALL; THE SICKLE DOES NOT
  const wall_test = (weapon) => {
    const mm = new Match(CLASSES[2], CLASSES[2], null, { level: 1, player_side: 1 });
    mm.a.want_wall = true;
    mm.step(dt, hold({}));
    const w = mm.walls[0];
    if (!w) return null;
    const b = mm.b;
    const k = b.slots.findIndex((s) => s.id === weapon);
    b.hand_slot = k;
    b.hold[0] = { slot: k, state: 'held' };
    b.hold[1] = { slot: -1, state: 'free' };
    b.slots[k].on = 'hand';
    b.x = w.x - 0.85;
    b.facing = 1;
    b.wall_x = null;
    const h = b.hands[0];
    Object.assign(h, { phase: 'extend', t: WEAPONS[weapon].extend * 0.5, cut: 'mid', hasHit: false, nova: false, throw: false, weapon, slot: k, power: 1, dir: { x: 1, y: 0 } });
    const before = w.hp;
    mm.step(dt, hold({}));
    return +(before - w.hp).toFixed(1);
  };
  const pierce = wall_test('key_scepter');
  const no_pierce = wall_test('sickle');
  out.bramble.pierce = { scepter_takes: pierce, sickle_takes: no_pierce };
  if (!(pierce === 0)) fail(`the scepter was stopped by her own bramble (${pierce})`);
  if (!(no_pierce > 0)) fail('a sickle was not stopped by the bramble it swung through');

  // THE CROWN IS A BREAK, AND IT IS PRESSED WHILE HELD
  const c = new Fighter({ cls: CLASSES[2], x: 0, facing: 1, driven: true });
  c.stun = 0.4; c.stagger = 0.3; c.snare = 0.5;
  const broke = c.use_crown();
  const cleared = c.stun <= 0 && c.stagger <= 0 && c.snare <= 0;
  c.take_hit({ power: 10, dir: 1, stun: 0.4, cut: 'mid', from: null });
  out.bramble.crown = { broke, cleared, free: +c.cc_free.toFixed(2), stun_after: +c.stun.toFixed(2) };
  if (!broke || !cleared) fail('the crown did not break the hold on the body');
  if (!(c.stun <= 0)) fail('a crown break still took stun inside its window');
}

// ---- 27. ANODOS: the bar is the year, and every brain runs its combos ---------
// Six seeds are six bands of her health bar, not a counter: losing the bar descends
// the year toward the longest night and healing climbs back up it. The first three
// seeds are hers, the last three are the weather she brings, and the whole thing is
// read off the body (Fighter.seed_tier) — never pressed, like every other aura.
{
  out.anodos = { seeds: ANODOS.seeds.slice() };
  if (ANODOS.seeds.length !== ANODOS.turn) fail('the year and the seed list disagree');

  // SIX EQUAL BANDS, TOP-INCLUSIVE. A full bar is the full moon, the last drop before
  // the KO is the longest night, and every point of healing walks back up the year.
  const bands = [1, 0.99, 5 / 6 + 0.001, 5 / 6, 4 / 6, 3 / 6, 2 / 6, 1 / 6, 0.01, 0]
    .map((bar) => seed_tier_of(bar));
  out.anodos.bands = bands;
  if (bands.join(',') !== '1,1,1,2,3,4,5,6,6,6') fail(`the bar read as the seeds ${bands.join(',')}`);

  // THE BAR IS THE CALENDAR, AND IT RUNS BOTH WAYS: the same body at full bar, half and
  // nearly out is three different seasons, and a harvest that takes the bar back up is
  // a climb back through the year.
  const calendar = (() => {
    const f = new Fighter({ cls: CLASSES[2], x: 0, facing: 1, driven: true });
    const top = f.seed_tier;
    f.hp = f.hp_max * 0.5; const half = f.seed_tier;
    f.hp = f.hp_max * 0.1; const low = f.seed_tier;
    f.hp = f.hp_max; const back = f.seed_tier;
    return { top, half, low, back };
  })();
  out.anodos.calendar = calendar;
  if (calendar.top !== 1 || calendar.half !== 4 || calendar.low !== 6 || calendar.back !== 1) {
    fail(`the bar read as ${calendar.top}/${calendar.half}/${calendar.low}/${calendar.back}`);
  }

  // THE SEASON ON THE FEET. The full moon is the top of the bar and a longer stride;
  // winter is a shorter one for the body standing across from her.
  const walk = (hurt, foe_tier = 0) => {
    const f = new Fighter({ cls: CLASSES[2], x: -2.0, facing: 1, driven: true });
    if (hurt) { f.tissue.damage(hurt, { part: 'chest', side: 0 }); f.hp = f.tissue.hp(); }
    f.anodos_foe = foe_tier;
    const tier = f.seed_tier;
    const x0 = f.x;
    // the gait the game actually walks with: stick held, feet alternating
    let clock = 0;
    while (clock < 2.0) {
      const phase = Math.floor(clock / 0.5) % 2;
      const foot = clock % 0.5 < 0.44 ? phase : -1;
      f.update(hold({ x: 1, lf: foot === 0, rf: foot === 1 }));
      clock += dt;
    }
    return { metres: +(f.x - x0).toFixed(2), tier };
  };
  const feet = { full: walk(0), hurt: walk(55), winter: walk(55, 5) };
  out.anodos.feet = feet;
  if (!(feet.full.metres > 0.5)) fail(`a walking body covered only ${feet.full.metres} m in two seconds`);
  if (!(feet.hurt.tier > feet.full.tier)) fail('hurting the body did not turn the year');
  if (!(feet.full.metres > feet.hurt.metres + 0.1)) fail(`the full moon covered ${feet.full.metres} m, a hurt body ${feet.hurt.metres}`);
  if (!(feet.winter.metres < feet.hurt.metres - 0.1)) fail(`winter let a body cover ${feet.winter.metres} m against ${feet.hurt.metres}`);

  // SPRING IS THE WALL'S SEASON and only the wall's: at the second band of the bar the
  // bramble grows back what he took, up to what it was planted with, and no other seed
  // does. Spring is therefore the reward for holding a wall while hurt, which is the
  // one moment the bank is also asking her to spend it.
  const hurt_to = (f, frac) => {
    let guard = 0;
    while (f.hp / f.hp_max > frac && guard++ < 900) {
      f.tissue.damage(1, { part: 'chest', side: 0 });
      f.hp = f.tissue.hp();
    }
    return f.seed_tier;
  };
  const wall_grow = (frac) => {
    const sm = new Match(CLASSES[2], CLASSES[3], null, { level: 1, player_side: 0 });
    const tier = hurt_to(sm.a, frac);
    sm.a.wall_lost = false;
    sm.walls.push({ owner: sm.a, x: sm.a.x + 0.62, hp: 30, max: BRAMBLE.hp, t: 0 });
    const w = sm.walls[0];
    const before = w.hp;
    for (let i = 0; i < 60; i++) sm.step(dt, hold({}));
    return { tier, grown: +(w.hp - before).toFixed(2) };
  };
  const spring = { spring: wall_grow(0.75), summer: wall_grow(0.55) };
  out.anodos.spring = spring;
  if (spring.spring.tier !== 2) fail(`the spring test sat in seed ${spring.spring.tier}`);
  if (spring.summer.tier !== 3) fail(`the non-spring test sat in seed ${spring.summer.tier}`);
  if (!(spring.spring.grown > 0.4)) fail(`spring grew the wall back ${spring.spring.grown} hp in half a second`);
  if (Math.abs(spring.summer.grown) > 0.01) fail(`a season that is not spring grew the wall ${spring.summer.grown} hp`);

  // THE SEASON ON THE HAND. Summer lands heavier; the longest night lands lighter; fall
  // leaves more of the body's footing loose than the blow itself would.
  const blow = (bar, foe_tier = 0) => {
    const victim = new Fighter({ cls: CLASSES[3], x: 0, facing: -1, driven: true });
    const hand = new Fighter({ cls: CLASSES[2], x: 0, facing: 1, driven: true });
    hand.hp = hand.hp_max * bar;
    hand.anodos_foe = foe_tier;
    const tier = hand.seed_tier;
    const was = victim.hp;
    victim.take_hit({ power: 10, dir: 1, stun: 0.1, cut: 'mid', from: hand });
    return { dmg: +(was - victim.hp).toFixed(2), stagger: +victim.stagger.toFixed(3), tier };
  };
  const hand = { base: blow(1), summer: blow(0.6), night: blow(1, 6), fall: blow(0.4) };
  out.anodos.hand = hand;
  if (hand.summer.tier !== 3 || hand.fall.tier !== 4) fail(`summer read as seed ${hand.summer.tier}, fall as ${hand.fall.tier}`);
  if (!(hand.summer.dmg > hand.base.dmg * 1.09)) fail(`summer landed ${hand.summer.dmg} against a base ${hand.base.dmg}`);
  if (!(hand.night.dmg < hand.base.dmg * 0.95)) fail(`the longest night still landed ${hand.night.dmg}`);
  if (!(hand.fall.stagger >= ANODOS.stagger - 0.001)) fail(`fall left only ${hand.fall.stagger} of stagger`);

  // A STRING DOES NOT NEED A WALL. The same 1% a count runs on a body: three landed
  // blows inside the window get heavier and cost steadiness, the fourth does not load,
  // and three blows a second apart are three separate hits.
  const run = (gaps) => {
    const victim = new Fighter({ cls: CLASSES[3], x: 0, facing: -1, driven: true });
    const hand = new Fighter({ cls: CLASSES[2], x: 0, facing: 1, driven: true });
    // read the LINE each blow is worth, not the bar: the tissue model spreads a blow
    // over what is left of the chest, so hp moving is not the same number as power in
    const lines = [];
    const tissue_hit = victim.tissue.hit.bind(victim.tissue);
    victim.tissue.hit = (p) => { lines.push(+p.toFixed(2)); return tissue_hit(p); };
    let t = 0;
    for (const gap of gaps) {
      t += gap;
      victim.clock = t;
      victim.take_hit({ power: 10, dir: 1, stun: 0.1, cut: 'mid', from: hand });
    }
    return { lines, hits: victim.hit_chain ? victim.hit_chain.hits : 0 };
  };
  const body_string = {
    string: run([0.2, 0.2, 0.2]),
    long: run([0.2, 0.2, 0.2, 0.2, 0.2, 0.2]),
    scattered: run([1.0, 1.0, 1.0]),
  };
  out.anodos.string = body_string;
  const bs = body_string.string.lines;
  if (!(bs[1] > bs[0] && bs[2] > bs[1])) fail(`a three-blow run on a body did not get heavier: ${bs.join(' / ')}`);
  if (!(bs[2] > 10.18 && bs[2] < 10.22)) fail(`the third blow of a run was worth ${bs[2]} of 10`);
  if (body_string.string.hits !== 3) fail(`a three-blow run counted ${body_string.string.hits}`);
  const bl = body_string.long.lines;
  if (!(Math.abs(bl[3] - 10) < 0.001)) fail(`the fourth blow of a run still loaded the string: ${bl.join(' / ')}`);
  const bsc = body_string.scattered.lines;
  if (!(Math.abs(bsc[2] - 10) < 0.001)) fail(`three blows a second apart were read as one run: ${bsc.join(' / ')}`);

  // AND NOBODY ELSE HAS A SEASON ON THEM: the three titans without an aura keep the
  // multipliers at exactly 1.
  const plain = [CLASSES[0], CLASSES[1], CLASSES[3]].map((cls) => {
    const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
    return { id: cls.id, anodos: f.anodos, move: f.move_mul, hit: f.hit_mul };
  });
  out.anodos.plain = plain;
  if (plain.some((p) => p.anodos !== 0 || p.move !== 1 || p.hit !== 1)) fail('a titan without the year has a season on it anyway');

  // THE BELL TAKES THE WALL BACK TO A SEED. A bramble standing when the round ends is
  // not carried over and does not stay spent: the next round starts with the seed in
  // her hand and the year back at the full moon, whatever it cost her to lose it.
  const bell = (() => {
    const bm = new Match(CLASSES[2], CLASSES[3], null, { level: 1, player_side: 0 });
    bm.a.want_wall = true;
    bm.step(dt, hold({}));
    const planted = bm.walls.length;
    const spent = bm.a.trinkets.pomegranate.spent;
    bm.a.hp = 1;
    bm.end_round();
    const after = {
      walls: bm.walls.length,
      spent: bm.a.trinkets.pomegranate.spent,
      lost: bm.a.wall_lost,
      tip: bm.a.wall_x,
      events: bm.events.filter((e) => e.type === 'wall_seed').length,
    };
    bm.setup_round();
    const next = {
      walls: bm.walls.length,
      spent: bm.a.trinkets.pomegranate.spent,
      lost: bm.a.wall_lost,
      tier: bm.a.seed_tier,
      plants: bm.plant_wall(bm.a),
    };
    return { planted, spent, after, next };
  })();
  out.anodos.bell = bell;
  if (bell.planted !== 1 || !bell.spent) fail('the bell test never planted a spent seed');
  if (bell.after.walls !== 0) fail('a wall stood into the round break');
  if (bell.after.spent) fail('the bell left the pomegranate spent');
  if (bell.after.lost) fail('the bell left the wall marked lost for the match');
  if (bell.after.tip !== null) fail('the bell left the wall on the body\'s own book-keeping');
  if (bell.after.events !== 1) fail(`the bell logged ${bell.after.events} wall-to-seed events`);
  if (bell.next.walls !== 0 || bell.next.spent) fail('the new round did not start with the seed in hand');
  if (bell.next.lost) fail('a lost wall carried into the next round');
  if (bell.next.tier !== 1) fail(`the new round started in seed ${bell.next.tier}`);
  if (!bell.next.plants) fail('she could not plant in the round after losing the wall');

  // EVERY BRAIN RUNS THE STRING IT IS IN. Two landed blows and the third is worth more
  // than the second, so the plan is the cut — for any titan, and at a range where the
  // same body would otherwise be swapping the blade for a bow.
  const combo = (() => {
    const cm = new Match(CLASSES[0], CLASSES[1], null, { level: 1, player_side: -1 });
    const self = cm.a, foe = cm.b, brain = cm.brains[0];
    const k = self.slots.findIndex((s) => s.id === 'kusanagi');
    self.start_draw(0, k);
    for (let i = 0; i < 240 && self.drawing; i++) self.update(hold({}), foe);
    brain.decide(self, foe, 2.6, 1);
    const cold = brain.mode;
    foe.hit_chain = { at: foe.clock, hits: 2, from: self };
    brain.decide(self, foe, 2.6, 1);
    const live = brain.mode;
    return { held: self.hand_slot >= 0 && self.weapon.type === 'blade', cold, live, count: self.chain_on(foe) };
  })();
  out.anodos.brain_combo = combo;
  if (!combo.held) fail('the combo test never got a blade into the hand');
  if (combo.count !== 2) fail(`the attacker read its own string as ${combo.count}`);
  if (combo.cold === 'strike_far') fail('the control decision was already a strike: the combo test proves nothing');
  if (combo.live !== 'strike_far') fail(`a live string did not keep the plan on the cut (${combo.live})`);

  // EVERY BRAIN KNOWS WHAT A WALL IS WORTH. A bramble standing in the lane is the only
  // way through, so it is the target whether or not one string can finish it — the old
  // rule asked for the whole wall inside one string, which nothing in the ring can do
  // at 80 hp, so no brain ever attacked a wall and a blocked body just stood on it. The
  // test is both directions: in the lane it is the target, behind him it is not.
  const siege = (() => {
    const sm = new Match(CLASSES[2], CLASSES[1], null, { level: 1, player_side: -1 });
    const jup = sm.b;
    const k = jup.slots.findIndex((s) => s.id === 'hammer');
    const hold_steel = () => {
      jup.drawing = null; jup.sheathe_t = 0;
      jup.hand_slot = k;
      jup.hold[0] = { slot: k, state: 'held' };
      jup.hold[1] = { slot: -1, state: 'free' };
      jup.slots[k].on = 'hand';
    };
    sm.plant_wall(sm.a);
    sm.step(dt);
    const w = sm.walls.find((x) => x.owner === sm.a);
    if (!w) return { planted: false };
    // IN THE LANE AND INSIDE THE HAMMER'S REACH: the door is the target, at full health
    hold_steel();
    jup.x = w.x + 1.0;
    sm.brains[1].decide(jup, sm.a, Math.abs(sm.a.x - jup.x), Math.sign(sm.a.x - jup.x));
    const blocked = sm.brains[1].mode;
    // BEHIND HIM: a bramble her body is in front of is not in the way, and cutting it
    // would be gardening. He fights her.
    jup.x = w.x - 1.0;
    sm.brains[1].decide(jup, sm.a, Math.abs(sm.a.x - jup.x), Math.sign(sm.a.x - jup.x));
    const free = sm.brains[1].mode;
    // ...and the sample finishes what it committed to
    jup.x = w.x + 1.0;
    sm.step(dt);
    const hp0 = w.hp;
    let t = 0, gone = false;
    while (t < 5 && !gone) {
      sm.step(dt);
      t += dt;
      gone = !sm.walls.some((x) => x === w) || w.hp < hp0 - 4;
    }
    return {
      planted: true, blocked, free,
      blows: { hammer: sm.brains[1].string_blows(WEAPONS.hammer), whip: sm.brains[1].string_blows(WEAPONS.whip) },
      started: hp0, after: +w.hp.toFixed(1), gone, lost: sm.a.wall_lost, seconds: +t.toFixed(1),
    };
  })();
  out.anodos.brain_wall = siege;
  if (!siege.planted) fail('the seed did not plant a wall for the siege test');
  else {
    if (siege.blocked !== 'wall') fail(`a bramble standing in the lane was not the target (${siege.blocked})`);
    if (siege.free === 'wall') fail('a bramble behind the body was treated as the target');
    if (siege.blows.hammer !== 1) fail(`a hammer read as ${siege.blows.hammer} blows in one string`);
    if (siege.blows.whip !== 2) fail(`a whip read as ${siege.blows.whip} blows in one string`);
    if (!siege.gone) fail(`nobody finished a 12 hp bramble in five seconds (${siege.after} left)`);
  }
}

// ---- 28. THE POINTS ON EVERY BODY, THE GRAPPLE, AND THE HEDGE'S VINES ---------
// The direction control points the hand at a place on the body; a grab is the same
// reach turned onto a body instead of the belt; and a standing wall grows its own line.
function nearest_point(id) {
  const cls = CLASSES.find((c) => c.id === id);
  const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
  f.reach_dir = { f: 0, r: 0 };
  return f.reach_anchor(0);
}
{
  // THE POINTS ARE ON EVERY BODY. One weapon to a point, and the direction
  // control reaches each of them: point right for a point on the right of the
  // body, left for the left, back for a point behind it, and centred for the
  // nearest point it can take something from. The wheel is gone; the place is
  // the choice.
  const racks = CLASSES.map((cls) => {
    const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
    const cand = f.draw_candidates(0).filter((k) => !f.holstered(k));
    const names = [...new Set(cand.map((k) => f.anchor_of(k)))];
    const pick = (dir) => { f.reach_dir = dir; return f.reach_anchor(0); };
    return {
      id: cls.id, cand: cand.length, names,
      right: pick({ f: 0, r: 1 }), left: pick({ f: 0, r: -1 }),
      back: pick({ f: -1, r: 0 }), centred: pick({ f: 0, r: 0 }),
    };
  });
  out.points = { racks: racks.map(({ id, cand, names, ...p }) => ({ id, cand, names, ...p })) };
  for (const r of racks) {
    if (r.cand < 2) fail(`${r.id} has ${r.cand} points a hand can reach: nothing to point between`);
    const ext = (key, fn) => Math[fn](...r.names.map((n) => ANCHORS[n][key]));
    for (const [dir, name] of [['right', r.right], ['left', r.left], ['back', r.back], ['centred', r.centred]]) {
      if (!name) fail(`${r.id}: pointing ${dir} found no point at all`);
      else if (!r.names.includes(name)) fail(`${r.id}: pointing ${dir} reached ${name}, which holds nothing this hand can take`);
    }
    if (ANCHORS[r.right].r !== ext('r', 'max')) fail(`${r.id}: pointing right did not reach the rightmost point (${r.right})`);
    if (ANCHORS[r.left].r !== ext('r', 'min')) fail(`${r.id}: pointing left did not reach the leftmost point (${r.left})`);
    if (ANCHORS[r.back].f !== ext('f', 'min')) fail(`${r.id}: pulling back did not reach the point furthest behind (${r.back})`);
    if (r.centred !== nearest_point(r.id)) fail(`${r.id}: a centred hand did not take the nearest point (${r.centred}, not ${nearest_point(r.id)})`);
  }

  // A DRAW PAYS THE HAND'S TRAVEL. The time is not a timer: the hand crosses the
  // distance from where it hangs to the point at a speed, so the hip is the floor
  // and the far shoulder is not — for every weapon, on every body.
  for (const cls of CLASSES) {
    for (let k = 0; k < cls.loadout.length; k++) {
      if (WEAPONS[cls.loadout[k]].wing) continue;    // a wing is worn, not drawn
      const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
      if (!f.start_draw(0, k)) fail(`${cls.id}: slot ${k} would not draw`);
      if (!f.drawing) continue;
      const want = reach_time(0, f.anchor_of(k));
      if (Math.abs(f.drawing.travel - want) > 1e-9) {
        fail(`${cls.id}: drawing ${cls.loadout[k]} paid ${f.drawing.travel.toFixed(3)} s of travel, not ${want.toFixed(3)}`);
      }
    }
  }

  // THE POINT IS CHOSEN WHEN THE REACH BEGINS. The wheel changed its pick with a
  // yaw mid-reach; a point is a place, and a hand already travelling to it does
  // not change its mind. The direction control aims the next reach, not this one.
  const aim = (() => {
    const f = new Fighter({ cls: CLASSES[1], x: 0, facing: 1, driven: true });
    f.reach_dir = { f: 0, r: -1 };                 // point left: the board at the shoulder
    const k = f.slots.findIndex((s) => s.id === 'aegis');
    f.start_draw(0, k);
    if (!f.drawing) return { started: false };
    const before = f.drawing.slot;
    let steps = 0;
    while (f.drawing && steps < Math.round(0.30 / dt)) { f.update(hold({ yaw: 1 })); steps++; }
    return {
      started: true, before, after: f.drawing ? f.drawing.slot : null,
      still: !!f.drawing, steps,
    };
  })();
  out.points.aim = aim;
  if (!aim.started) fail('the anchor-aim test never began a draw');
  else {
    if (!aim.still) fail(`the draw finished inside the aim window (${aim.steps} steps)`);
    if (aim.after !== aim.before) fail('a yaw mid-reach swapped the point the hand was already travelling to');
  }

  // THE GRAPPLE IS UNIVERSAL WHEN UNARMED, AND TWO CHASSIS CAN TAKE HOLD WITH
  // STEEL IN THE FIST at a worse grip. A hand on a haft is not a free hand.
  const grabby = ['susanoo', 'jupiter', 'persephone', 'apollo'].map((id) => {
    const cls = CLASSES.find((c) => c.id === id);
    const bare = new Fighter({ cls, x: 0, facing: 1, driven: true });
    const armed = new Fighter({ cls, x: 0, facing: 1, driven: true });
    const k = armed.slots.findIndex((s) => !WEAPONS[s.id].wing && WEAPONS[s.id].type !== 'bow');
    armed.hand_slot = k;
    return { id, bare: bare.grapple_hand(0), armed: armed.grapple_hand(0) };
  });
  out.grapple = { hands: grabby };
  for (const g of grabby) {
    if (!g.bare) fail(`${g.id} cannot reach for a body with an empty hand`);
    const trained = g.id === 'susanoo' || g.id === 'jupiter';
    if (g.armed !== trained) fail(`${g.id} reads ${g.armed} with steel in the hand, trained is ${trained}`);
  }

  // WHAT A HOLD IS WORTH. A heavy chassis is more leverage; a hand full of steel
  // cannot close as hard; and the direction control is weight, not will: leaning
  // into the hold loads it, leaning away gives it up.
  const score = (id, armed, push) => {
    const cls = CLASSES.find((c) => c.id === id);
    const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
    if (armed) {
      const k = f.slots.findIndex((s) => !WEAPONS[s.id].wing && WEAPONS[s.id].type !== 'bow');
      f.hand_slot = k;
    }
    f.grapple = { hand: 0, phase: 'grip', t: 0, total: 0, armed, push, gain: 0, held: null };
    return +f.grapple_score().toFixed(2);
  };
  const hold_score = {
    jupiter: score('jupiter', false, 0), persephone: score('persephone', false, 0),
    jupiter_armed: score('jupiter', true, 0),
    push_in: score('persephone', false, 1), lean_away: score('persephone', false, -1),
  };
  out.grapple.score = hold_score;
  if (!(hold_score.jupiter > hold_score.persephone)) fail('the heavier chassis did not win the hold on leverage');
  if (!(hold_score.jupiter_armed < hold_score.jupiter)) fail('a fist full of steel closed as hard as an empty one');
  if (!(hold_score.push_in > hold_score.lean_away)) fail('the direction control does not load the hold');

  // THE BETTER GRAPPLE WINS. Two bodies with their hands on each other are one
  // line pushed from both ends: the hold fills and the weaker is thrown.
  const gp = (() => {
    const gm = new Match(CLASSES[1], CLASSES[2], null, { level: 1, player_side: 0 });
    const ga = gm.a, gb = gm.b;
    gm.brains[1] = { axes: () => hold({}), reset() {} };
    ga.x = -0.25; gb.x = 0.25;
    for (const f of ga.feet) f.x = ga.x + f.side * 0.1;
    for (const f of gb.feet) f.x = gb.x + f.side * 0.1;
    const began = ga.begin_grapple(0);
    const was = gb.hp;
    let t = 0, threw = null, held = null;
    while (t < 6 && !threw) {
      gm.step(dt, hold({ x: 1 }));
      t += dt;
      held = held || gm.events.find((e) => e.type === 'grapple');
      threw = gm.events.find((e) => e.type === 'grapple_throw');
    }
    return {
      began, held: !!held, threw: !!threw, dmg: +(was - gb.hp).toFixed(2),
      stun: +gb.stun.toFixed(2), rolled: !!gb.roll, let_go: !ga.grapple && !gb.grappled_by,
      seconds: +t.toFixed(2), throws: gm.stats.grapple_throws, grapples: gm.stats.grapples,
    };
  })();
  out.grapple.throw = gp;
  if (!gp.began) fail('the grabber could not begin a grapple');
  if (!gp.held) fail('a hand that closed inside the arm never took hold');
  if (!gp.threw) fail(`a filled hold never threw in six seconds (dmg ${gp.dmg})`);
  else {
    if (!(gp.dmg > 1)) fail(`the throw landed ${gp.dmg} hp on the body it held`);
    // the slam is followed by a roll, not by a stun: that is the roll-out rule
    if (!gp.rolled) fail('the thrown body did not roll out of the throw');
    if (gp.stun > 0.01) fail(`the throw left a ${gp.stun}s stun on top of the roll`);
    if (!gp.let_go) fail('the hold was still on after the throw');
  }

  // TWO EQUAL BODIES ARE A DEADLOCK. The hold loads nothing and both let go.
  const dl = (() => {
    const dm = new Match(CLASSES[2], CLASSES[2], null, { level: 1, player_side: 0 });
    const da = dm.a, db = dm.b;
    dm.brains[1] = { axes: () => hold({}), reset() {} };
    da.x = -0.3; db.x = 0.3;
    for (const f of da.feet) f.x = da.x + f.side * 0.1;
    for (const f of db.feet) f.x = db.x + f.side * 0.1;
    da.grapple = { hand: 0, phase: 'grip', t: 0, total: 0, armed: false, push: 0, gain: 0, held: db };
    db.grapple = { hand: 0, phase: 'grip', t: 0, total: 0, armed: false, push: 0, gain: 0, held: da };
    da.grappled_by = db; db.grappled_by = da;
    const was = [da.hp, db.hp];
    // THE GRIP'S OWN WEAR IS NOT A WOUND. The hold strains the gripping hand
    // (the robustification pass made the grip fail on its own tissue), and
    // the hand bone's integrity is part of the volume-weighted bar. The
    // deadlock's assertion stays exact on what it always protected — a
    // deadlock wounds nobody — by reading the bar MINUS the gripping hands'
    // own wear, which the blood remodels between holds.
    const vol = da.tissue.tissues().reduce((n2, x) => n2 + (x.volume || 0), 0);
    const handWear = (f) => f.tissue.bones.hand.reduce((n2, x) => n2 + (1 - x.integrity) * ((x.volume || 0) / vol) * 100, 0);
    const wasHand = [handWear(da), handWear(db)];
    let t = 0, brk = null, threw = null;
    while (t < 3.4 && !brk) {
      dm.step(dt, hold({}));
      t += dt;
      brk = dm.events.find((e) => e.type === 'grapple_break');
      threw = dm.events.find((e) => e.type === 'grapple_throw');
    }
    const raw = (was[0] - da.hp) + (was[1] - db.hp);
    const wear = Math.max(0, (handWear(da) - wasHand[0]) + (handWear(db) - wasHand[1]));
    return {
      broke: !!brk, threw: !!threw, released: !da.grapple && !db.grapple,
      dmg: +Math.max(0, raw - Math.min(raw, wear)).toFixed(2),
      gripWear: +wear.toFixed(3), seconds: +t.toFixed(2),
    };
  })();
  out.grapple.deadlock = dl;
  if (!dl.broke) fail(`two equal bodies held each other for ${dl.seconds}s without letting go`);
  if (dl.threw) fail('an even hold threw a body it could not out-push');
  if (!dl.released) fail('a broken hold left a hand on the body');
  if (!(dl.dmg <= 0.01)) fail(`a deadlock hurt the two bodies for ${dl.dmg} hp`);
}

// ---- 29. THE HEDGE SCALES WITH ITS LIFE, AND A ROLL IS A THROW OF ONESELF -----
// A bramble's vines are read off its own bar; collecting the seed pays her back what
// the wall spent; she kites around the hedge; and rolling uses the throw's maths.
{
  // FASTER WHIPS AT FULL LIFE, AND A LONGER REACH. The same body at the same distance
  // is lashed more often by a whole wall than by a hurt one, and the reach shrinks too.
  const hedge = (frac) => {
    const vm = new Match(CLASSES[2], CLASSES[1], null, { level: 1, player_side: 0 });
    const vp = vm.a, vj = vm.b;
    vm.brains[1] = { axes: () => hold({}), reset() {} };
    vp.want_wall = true;
    vm.step(dt, hold({}));
    const w = vm.walls.find((x) => x.owner === vp);
    if (!w) return null;
    w.hp = w.max * frac;
    const was = vj.hp;
    let t = 0, lashes = 0, power = 0;
    const before = vm.events.length;
    while (t < 6.0) {
      // he stands at the hedge; pin him there so the sample is the wall's, not his gait
      vj.x = w.x + 0.9;
      vm.step(dt, hold({}));
      t += dt;
    }
    const evs = vm.events.slice(before).filter((e) => e.type === 'wall_vine' && e.hit);
    lashes = evs.length;
    power = evs.length ? +evs[0].power.toFixed(2) : 0;
    return { lashes, power, reach: evs.length ? +evs[0].reach.toFixed(2) : 0, hp: +(was - vj.hp).toFixed(2) };
  };
  const whole = hedge(1), thin = hedge(0.25);
  out.hedge = { whole, thin };
  if (!whole || !thin) fail('the seed did not plant a wall for the hedge test');
  else {
    if (!(whole.lashes > thin.lashes)) fail(`a whole bramble lashed ${whole.lashes} times, a hurt one ${thin.lashes}`);
    if (!(whole.lashes >= 3)) fail(`a whole bramble grew only ${whole.lashes} lashes in six seconds`);
    if (!(whole.reach > thin.reach)) fail(`the hurt hedge still reached ${thin.reach} m against ${whole.reach} m`);
    if (!(whole.power > thin.power)) fail(`the hurt hedge still lashed at ${thin.power} against ${whole.power}`);
    if (!(whole.hp > thin.hp)) fail('a whole bramble did not take more off the body at it than a hurt one');
  }

  // THE SEED IS COLLECTED WITH WHAT THE WALL DID NOT SPEND. Burning a drained wall
  // returns more of her bar than burning a whole one, and a whole one returns nothing.
  const seed = (frac) => {
    const sm = new Match(CLASSES[2], CLASSES[2], null, { level: 1, player_side: 1 });
    const sp = sm.a;
    sp.want_wall = true;
    sm.step(dt, hold({}));
    const w = sm.walls.find((x) => x.owner === sp);
    if (!w) return null;
    sp.tissue.damage(70, { part: 'chest', side: 0 });
    sp.hp = sp.tissue.hp();
    w.hp = w.max * frac;
    const was = sp.hp;
    sm.bramble_cut(w, sp, WEAPONS.torch);
    const healed = +(sp.hp - was).toFixed(2);
    // the filter that returns the seed runs in step, exactly as it does in a fight
    sm.step(dt, hold({}));
    return {
      healed, walls: sm.walls.length,
      spent: sp.trinkets.pomegranate.spent,
      event: (sm.events.find((e) => e.type === 'wall_burn') || {}).healed ?? null,
    };
  };
  const whole_seed = seed(1), thin_seed = seed(0.2);
  out.hedge.seed = { whole: whole_seed, thin: thin_seed };
  if (!thin_seed) fail('the seed did not plant a wall for the collection test');
  else {
    if (!(thin_seed.healed > whole_seed.healed + 1)) fail(`a thin wall returned ${thin_seed.healed} hp, a whole one ${whole_seed.healed}`);
    if (Math.abs(whole_seed.healed) > 0.01) fail(`a whole bramble returned ${whole_seed.healed} hp on collection`);
    if (!(thin_seed.healed > 10)) fail(`burning a wall at a fifth of its life returned only ${thin_seed.healed} hp`);
    if (thin_seed.walls !== 0) fail('the torch did not take the wall down');
    if (thin_seed.spent) fail('collecting the seed left the pomegranate spent');
  }

  // A KITE IS HER PLAY. With the hedge between them she holds the far side, outside his
  // reach, while his hands are idle; the moment his hands are busy she stops kiting.
  const kite = (() => {
    const km = new Match(CLASSES[2], CLASSES[1], null, { level: 1, player_side: 0 });
    const ka = km.a, kb = km.b;
    ka.want_wall = true;
    km.step(dt, hold({}));
    const w = km.walls.find((x) => x.owner === ka);
    if (!w) return { planted: false };
    const brain = new Brain(1);
    // he is at the hedge; she is on the far side, outside his hammer. Both hands are
    // idle to begin with: the rival brain moved during the planting step, and a cut
    // already in the air is not the idle case this check is about.
    kb.drawing = null; kb.sheathe_t = 0; kb.stun = 0;
    for (const h of kb.hands) h.phase = 'idle';
    // he is near the hedge but not on it, so she holds the far side of it
    kb.x = w.x + 1.2; kb.facing = -1;
    ka.x = w.x - 1.8; ka.facing = 1;
    // an empty hand is not a kite, it is a retreat: put her steel in her hand first
    ka.hand_slot = ka.slots.findIndex((s) => s.id === 'sickle');
    ka.drawing = null; ka.sheathe_t = 0;
    for (const f of ka.feet) f.x = ka.x + f.side * 0.1;
    brain.decide(ka, kb, Math.abs(kb.x - ka.x), 1);
    const idle = brain.mode;
    // BEHIND THE HEDGE AND IN REACH: the wall has done its job, so she trades from it
    // instead of holding off — this is what stopped the kite being a passive round
    ka.x = w.x - BRAMBLE.stand; kb.x = w.x + 0.45;
    const armed = +Math.abs(kb.x - ka.x).toFixed(2);
    const holding = brain.kite_want(ka, kb, armed);
    brain.decide(ka, kb, armed, 1);
    const trading = brain.mode;
    ka.x = w.x - 1.8;
    // his hands are in a cut: the same beat, wherever he is standing
    kb.x = w.x + 1.2;
    kb.hands[0].phase = 'extend';
    brain.decide(ka, kb, Math.abs(kb.x - ka.x), 1);
    const busy = brain.mode;
    kb.hands[0].phase = 'idle';
    // and the kite's footwork is the far side of her own hedge
    brain.mode = 'kite';
    const x0 = ka.x;
    for (let i = 0; i < 90; i++) ka.update(brain.axes(ka, kb, dt), kb);
    return {
      planted: true, idle, holding, armed, trading, busy, from: +x0.toFixed(2),
      to: +ka.x.toFixed(2), wall: +w.x.toFixed(2), gap: +Math.abs(kb.x - ka.x).toFixed(2),
    };
  })();
  out.kite = kite;
  if (!kite.planted) fail('the seed did not plant a wall for the kite test');
  else {
    if (kite.idle !== 'kite') fail(`with his hands idle she did not kite (${kite.idle})`);
    if (kite.holding) fail('with her own steel in reach behind the hedge she still held off instead of trading');
    if (kite.trading === 'kite') fail('with her own steel in reach behind the hedge she still kited');
    if (kite.busy === 'kite') fail('she kept kiting while his hands were committed: she never steps in');
    if (!(kite.to > kite.from + 0.05)) fail(`the kite did not move her toward the far side (${kite.from} → ${kite.to})`);
    if (!(kite.to < kite.wall)) fail('the kite walked her through her own hedge instead of holding the far side');
  }

  // A ROLL IS A THROW OF ONESELF. The heavier the body, the slower it goes and the
  // shorter the roll; and a body that has been thrown rolls out of it.
  const roll_of = (cls) => {
    const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
    const line = roll_line(f);
    const began = f.start_roll({ x: 1 });
    return {
      mass: f.body.mass, speed: +line.speed.toFixed(2), dist: +line.dist.toFixed(2),
      began, roll: f.roll ? { dist: +f.roll.dist.toFixed(2), total: f.roll.total } : null,
    };
  };
  const rolls = { light: roll_of(CLASSES[3]), mid: roll_of(CLASSES[0]), heavy: roll_of(CLASSES[1]) };
  out.roll = rolls;
  if (!(rolls.light.dist > rolls.mid.dist && rolls.mid.dist > rolls.heavy.dist)) {
    fail(`the roll does not scale with the body: ${rolls.light.dist}/${rolls.mid.dist}/${rolls.heavy.dist}`);
  }
  if (!(rolls.light.speed > rolls.mid.speed && rolls.mid.speed > rolls.heavy.speed)) fail('a lighter body does not roll faster');
  for (const r of Object.values(rolls)) {
    if (!r.began || !r.roll) fail('a body would not start a roll');
    else if (Math.abs(r.roll.dist - r.dist) > 0.02) fail(`the roll the body takes is ${r.roll.dist} m, the line is ${r.dist}`);
    else if (Math.abs(r.roll.total - ROLL.time) > 0.001) fail('the roll is not on the throw\'s clock');
  }

  // ROLLING AFTER BEING THROWN. The slam is followed by the floor, not by a stun: the
  // thrown body rolls away on its own roll line and keeps moving.
  const thrown = (() => {
    const tm = new Match(CLASSES[1], CLASSES[2], null, { level: 1, player_side: 0 });
    const ta = tm.a, tb = tm.b;
    tm.brains[1] = { axes: () => hold({}), reset() {} };
    ta.x = -0.3; tb.x = 0.3;
    const was = tb.hp;
    tm.throw_grapple(ta, tb);
    const line = roll_line(tb);
    return {
      dmg: +(was - tb.hp).toFixed(2), stun: +tb.stun.toFixed(2),
      roll: tb.roll ? { dist: +tb.roll.dist.toFixed(2), dir: tb.roll.dir } : null,
      line: +line.dist.toFixed(2), events: tm.events.some((e) => e.type === 'grapple_throw'),
    };
  })();
  out.roll.thrown = thrown;
  if (!(thrown.dmg > 1)) fail(`the throw did not land (${thrown.dmg})`);
  if (!thrown.roll) fail('a thrown body did not roll out of it');
  else {
    if (Math.abs(thrown.roll.dist - thrown.line) > 0.02) fail('the throw-out roll is not on the roll line');
    if (thrown.roll.dir <= 0) fail('the thrown body rolled into the body that threw it');
    if (thrown.stun > 0.01) fail(`the throw left a ${thrown.stun}s stun on top of the roll`);
  }
}

// ---- 30. THE CLOUD ANSWERS EVERY ARROW, IN TWO DIFFERENT CURRENCIES --------
{
  // An arrow into the sake-mist arrives at 55% power with half its root and no
  // plague: the shaft is eaten. The SAME CLOUD with a sword out is storm, and it
  // answers differently: the shaft lands whole and keeps its root, but the plague
  // is burnt off the head and the charge earths back down the shaft into the
  // archer. Draw the sword and the bow is still not free. This is a rule about the
  // cloud, not about arrows.
  const arrow_at = (m, target) => {
    const shooter = target === m.a ? m.b : m.a;
    const shots0 = m.stats.ranged_hits;
    const ev0 = m.events.length;
    m.shots.push({
      kind: 'arrow', owner: shooter, x: target.chest.x - 0.6, y: target.chest.y,
      vx: 30, vy: 0, power: 10, weapon: 'solar_bow', venom: WEAPONS.solar_bow.venom, life: 1,
    });
    for (let k = 0; k < 20 && m.stats.ranged_hits === shots0; k++) m.update_shots(dt);
    const hit = m.events.filter((e) => e.type === 'shot_hit' && e.target === target).pop();
    return {
      power: hit ? +hit.power.toFixed(2) : null,
      misted: !!(hit && hit.misted),
      stormed: !!(hit && hit.stormed),
      returned: (() => {
        const e = m.events.slice(ev0).filter((x) => x.type === 'storm_return').pop();
        return e ? +e.power.toFixed(2) : 0;
      })(),
      snare: +target.snare.toFixed(2),
      venom: !!target.venom,
    };
  };

  const mist_m = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: -1 });
  mist_m.a.hand_slot = 2;              // the Sakahoko leaves the cloud a mist
  const mist = arrow_at(mist_m, mist_m.a);

  const clear_m = new Match(CLASSES[0], CLASSES[3], null, { level: 1, player_side: -1 });
  clear_m.a.hand_slot = 0;             // the Kusanagi turns it to storm
  const storm = arrow_at(clear_m, clear_m.a);
  const archer = arrow_at(clear_m, clear_m.b);

  out.mist_arrow = { mist, storm, archer };
  if (mist.power === null || storm.power === null || archer.power === null) {
    fail('the mist test arrow never landed');
  } else {
    const want = 10 * STORM.mist_arrow.power;
    if (Math.abs(mist.power - want) > 0.01) fail(`the mist did not eat the arrow: ${mist.power} not ${want}`);
    if (!mist.misted) fail('the misted arrow did not report the mist');
    if (Math.abs(mist.snare - 1.6 * STORM.mist_arrow.snare) > 0.02) fail(`the mist did not take half the root: ${mist.snare} s`);
    if (STORM.mist_arrow.venom && !mist.venom) fail('the mist took the plague as well as the shaft');
    if (!STORM.mist_arrow.venom && mist.venom) fail('a soaked shaft still carries the plague');
    if (Math.abs(storm.power - 10) > 0.01) fail(`the storm is eating arrows too: ${storm.power}`);
    if (storm.misted) fail('a storm body reported itself as mist');
    if (!storm.stormed) fail('a storm body did not report itself as storm');
    if (Math.abs(storm.snare - 1.6) > 0.02) fail(`the storm arrow's root is cut: ${storm.snare} s`);
    if (storm.venom) fail('the storm left the plague on the head');
    if (Math.abs(storm.returned - STORM.storm_arrow.shock) > 0.01) {
      fail(`the storm did not earth through the shaft: ${storm.returned} not ${STORM.storm_arrow.shock}`);
    }
    if (archer.stormed || archer.returned) fail('a clean body earthed a charge it does not have');
    if (Math.abs(archer.power - 10) > 0.01) fail(`the archer is in a mist he does not have: ${archer.power}`);
  }
}

out.failures = failures;
console.log(JSON.stringify(out, null, 2));
process.exit(failures.length ? 1 : 0);
