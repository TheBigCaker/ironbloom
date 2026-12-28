// IRONBLOOM — four titan chassis, their armouries, and the physics they run on.
//
// There is no block. In this game a defence is an attack that owns the same air:
// blades that meet resolve as a CAM, and the fighter whose line survives it keeps
// the initiative. See CAM below and cam_resolve() in match.js.

export const WORLD = {
  px_per_m: 132,
  gravity: 9.81,
  dt: 1 / 120,
  ground: 0,
  floor_friction: 0.86,
};

// One "unit" is a titan's body length: hip height, thigh and shin in body units.
// The renderer scales those units up to ~4.2 m of chassis.
export const BODY = {
  mass: 78, height: 1.78, hip_h: 0.94, torso: 0.50, neck: 0.06, head_r: 0.105,
  thigh: 0.45, shin: 0.43, foot_len: 0.25,
  step_speed: 3.9,          // how fast an airborne leg swings
  walk_speed: 4.3,          // the speed the chassis chases; the stride is derived
  hip_swing: 0.42,          // radians the hip joint will turn — a bone limit
  lift_time: 0.10,
  shift_speed: 4.0,
  balance_falloff: 0.38,
  draw_speed: 1.0,
};

export const RULES = {
  rounds_to_win: 2,
  round_time: 45,
  round_pause: 2.2,
  bracket_size: 4,
};

// A cam is a meeting of two attacking lines. The surviving line is the one that
// owns the inside: a thrust comes up under the elbow, a rising cut climbs through,
// an overhead is the most committal and the easiest to cam.
export const CAM = {
  thrust: 1.45,
  rising: 1.30,
  mid: 1.12,
  low: 1.04,
  high: 1.00,
  overhead: 0.82,
  reversal_window: 0.42,
  reversal_power: 1.30,
  reversal_speed: 0.84,
};

// The cloud is one thing in two states. A sword out turns it to storm; a sheath,
// the naginata or the bow leaves it the sake-mist, which staggers but does not
// shock. Read it off the hand (Fighter.aura) — a stance, never a key.
export const STORM = {
  // the mist reaches exactly as far as the Sakahoko does: inside his polearm's
  // range a body is already staggering, and that stagger is his timing edge
  mist_reach: 2.15,
  mist_stagger: 0.09,   // what standing inside it costs the feet and the arm — a bit
  shock: 3.4,           // the discharge down the line that lost the bind
  mirror_window: 0.6,   // how long the mirror is held open
  snare: 1.5,           // the necklace's root — a root, not a stun
  // THE MIST EATS THE SHAFT. An arrow that comes into the cloud is already in bad
  // air: half its head is gone and the root goes with it. The plague is not the
  // shaft, so it rides on regardless. Read in update_shots().
  mist_arrow: { power: 0.55, snare: 0.5, venom: false },
  // THE STORM DOES NOT EAT THE SHAFT — IT EARTHS IT. A cloud is a body of air, and
  // a sword out does not take the air away: it turns it electric. So the storm
  // answers an arrow in a different currency. The shaft still lands whole (the
  // storm is not a curtain of wet air and does not blunt a point), the plague is
  // burnt off the head on the way in, and the charge runs down the shaft into the
  // hand that loosed it. Mist is denial; storm is a bill. Draw the sword and an
  // archer is still paying for every arrow — just not in hp he took from you.
  storm_arrow: { shock: 3.4, venom: false },
};

// THE HANDS. There are two, and they are not interchangeable. The front hand
// guides a cut; the back hand is the one that puts weight into it. Everything the
// grip is worth lives here, so the physics can be measured instead of argued.
export const HANDS = {
  // how heavy a weapon feels: moment of inertia about the hand, normalised so the
  // Kusanagi is 1.0 and compressed by a fourth root (armoury-wide, the raw range
  // is 40:1, which is real but unusable as a coefficient).
  heft_ref: 0.1075,
  heft_cam: 0.05,      // a handier weapon binds better, a head-heavy one worse
  one_heft: 0.18,      // a heavy weapon loses more when the back hand leaves it
  // The hands are not equal either. The front hand guides the cut: under-powered,
  // and quicker for it. The back hand drives: the weight of the swing is there, and
  // it pays for that in time. This is the lead/rear split of every two-handed
  // discipline, and it only applies when each hand has its own weapon: on one
  // weapon, both hands are on one lever. (The split first shipped with the roles
  // exchanged — docs/CONTROLS.md §6.1 has the finding and the re-measurement — and
  // these are the corrected numbers, in the file that owns them.)
  lead: { power: 0.95, slow: 0.93 },
  off: { power: 1.05, slow: 1.06 },
  guide_scale: 0.82,   // the steering hand alone, relative to the driving hand
  one_hand: 0.70,      // default: a two-hand form forced into one hand
  strap: { power: 0.88, slow: 1.10 },   // both hands on the haft, board on the arm
  // a second weapon in the other hand is weight this swing is carrying. One
  // formula over mass and reach — the pairs change, the physics does not.
  tax: { base: 0.06, k: 0.05, cap: 0.22, slow: 0.6 },
};

// A SHIELD DOES NOT CUT. A board owns air and rocks a body; the edge that opens
// tissue is steel. Its line is worth the whole of the bind and the whole of the
// stagger, and only this share of it reaches the tissue.
export const RAM = { into: 0.25 };

// THE POMEGRANATE. Not a stance and not an aura: one seed she plants, and the wall
// it grows IS the pomegranate. The bramble does four things and they are one thing:
// it is a barrier she walks through, a blood bank (harvested, what it holds is hers),
// a hedge that grows its own vines and fights for her, and a seed she can take back
// by burning it with her own torch. Lose it to somebody else's steel and the seed is gone for the
// match — a wall is a decision, not a resource to farm.
export const BRAMBLE = {
  // 80 is the first number a heavy blade cannot open in three blows: a hammer's cut is
  // 26.4 into a wall, so 3 × 26.4 = 79.2. It used to be 55, which was tuned when the
  // bramble had a lifetime and had to be cheap because it was going to expire anyway —
  // it does not expire now, it is a piece of the moveset, and it should take four
  // direct hits from the heaviest steel in the game to put it down.
  hp: 80,           // no clock: a wall stands until she burns it or somebody cuts it down
  reach: 0.62,      // where the seed goes: in front of her
  // the bank is scaled WITH the wall, so the four jobs stay in proportion: the same
  // five sickle cuts still take it from full to the floor (12.6 a cut at 300 harvest),
  // and spring still refills its share of the pool in the same time.
  drain: 0.042,     // a harvest line into her own wall: this × its harvest value, hers
  graft: 1.0,       // what a point of the wall's health is worth as tissue, once taken
  crown_free: 1.2,  // s the crown holds the body clear of stun and root
  // THE BANK AS A TACTIC. The brain's thresholds live here because they are balance
  // numbers, and a balance number belongs next to the thing it prices.
  hurt: 0.72,       // below this share of her bar she wants the bank at all
  whole: 0.97,      // at or above it a harvest heals nothing, so it never spends the wall
  thin: 34,         // a wall this low is one good cut from gone: empty it before he does
                    // (it was 26 — a hammer blow is 26.4, so the window opened 0.4 hp
                    // after the cut that killed it)
  quiet: 0.50,      // m outside his reach before she will stand still to eat
  stand: 0.85,      // m from the wall she stands to cut through it, on his far side
  keep: 13,         // the floor a harvest never takes the wall below: one cut's worth
                    // of bramble stays standing, because a wall at nothing is a dead seed
  // THE WALL'S OWN LINE. A standing bramble grows vines, and they lash the body
  // standing at it on the wall's clock. No hand of hers is on this: that is the
  // dual wield — the hedge keeps the near body busy while she works with a weapon
  // in her own hands. She is never a target of her own bramble.
  //
  // AND THE HEDGE IS ALIVE. It lashes fastest and furthest while it is whole, and
  // every number fades toward the low end as its health is cut away: a bramble at
  // the floor of its bar is a slow, short, weak lash. The reach is longer than the
  // sickle's (1.30), so a body outside the hook is still inside the hedge.
  vine: {
    reach: 2.10,     // m from the wall, at full life
    reach_low: 1.45, // and at nothing left
    windup: 0.22,    // s of growth before the lash — faster than the old 0.32
    every: 1.10,     // s between lashes at full life — the whips are faster
    every_low: 1.90, // and slower as the wall is cut down
    power: 10,       // a vine is not steel, but it is a whole hedge's weight
    power_low: 4,
    stun: 0.10,
  },
  // THE SEED COMES BACK WITH WHAT THE WALL DID NOT USE. Burning a bramble hands the
  // pomegranate back, and the lower the wall's health was, the more of her own bar
  // comes back with it: the health the wall gave up in the fight is hers again.
  seed_heal: 22,     // hp at a wall burned at nothing left, 0 at a wall burned whole
  // WHAT A BROKEN WALL CONDUCTS. Enemy hits on a wall are a string: each hit within
  // chain_window of the one before it is the same run, and when a run takes the wall
  // down, the run lands on her. Her own cuts are never in the run.
  chain_window: 0.6,      // s between consecutive enemy hits for them to be one string
  chain_share: 0.5,       // what share of the string's damage comes through the broken wall
  chain_len: 3,           // a string is three blows long: the fourth is a cut on a wall already gone
  chain_power: 0.01,      // each blow in the string lands 1% heavier than the one before it
  chain_stability: 0.01,  // and costs her 1% of her steadiness per count: hiding behind it is a bad plan
};

// ANODOS, THE ASCENT. Her aura, and the only one in the game that moves both ways:
// the six seeds are the year (the six she ate) and the six seeds are six bands of her
// health bar. Lose the bar and the year runs on toward the longest night; take it back
// — a harvest out of the wall, spring growing the bramble under her — and she climbs
// back up through the seasons. The first three seeds are hers and the last three are
// the weather she brings. A stance read off the body, never a key, and read off the bar
// rather than counted, so nothing has to remember a turn.
export const ANODOS = {
  turn: 6,         // six bands of the bar, six seeds of the year
  seeds: ['full moon', 'spring', 'summer', 'fall', 'winter', 'no moon'],
  speed: 0.12,     // 1 · full moon: her stride, her weight shift, her side-step
  regen: 1.45,     // 2 · spring: the bramble grows back this much health a second
  power: 0.12,     // 3 · summer: her lines land this much heavier
  stagger: 0.07,   // 4 · fall: every blow that lands on a body shakes this much loose
  slow: 0.12,      // 5 · winter: the body across from her walks this much slower
  weaken: 0.10,    // 6 · no moon: and its hand lands this much lighter
};

// Which seed a bar is in. Six equal bands, top-inclusive: a full bar is the full moon,
// the last drop before the KO is the longest night, and every point of healing walks
// back up through the year. Healing is therefore not just repair: it is a season.
export function seed_tier_of(bar) {
  if (!(bar > 0)) return ANODOS.turn;
  return Math.max(1, Math.min(ANODOS.turn, ANODOS.turn - Math.ceil(bar * ANODOS.turn) + 1));
}

// Every weapon is somebody's answer to a specific problem. The trait is what makes
// it that weapon and not a stat line: it changes how the steel behaves.
export const TRAITS = {
  aegis:     { label: 'BOARD',  cam: 1.55, power: 0.75 },
  staff:     { label: 'HEDGE',  cam: 1.15, harvest: 1.2 },
  kusanagi:  { label: 'SIEGE',  power: 1.16, cam: 0.95 },
  mizuchi:   { label: 'STEAM',  power: 1.12 },
  totsuka:   { label: 'TEN FIST', power: 1.04, cam: 1.04 },
  sakahoko:  { label: 'BARB',   cam: 1.10 },
  harvest:   { label: 'FILAMENT', cam: 1.18 },
  bloom:     { label: 'BLOOM',  cam: 1.28, harvest: 1.2 },
  nagamaki:  { label: 'SWEEP',  cam: 1.18 },
  wakizashi: { label: 'SAW',    cost: 0.7, harvest: 1.3 },
  tanto:     { label: 'SPOT',   windup: 0.85, cam: 1.05 },
  pilum:     { label: 'SKEWER', power: 1.2 },
  gladius:   { label: 'ANSWER', slow: 0.88, cam: 1.05 },
  longsword: { label: 'LEVER',  cam: 1.15 },
  scythe:    { label: 'HARVEST', harvest: 1.35 },
  torch:     { label: 'BRAND',  cam: 0.95 },
  sickle:    { label: 'REAP',   cam: 1.06, harvest: 1.4 },
  whip:      { label: 'LASH',   cam: 0.88 },
  key_scepter: { label: 'KEYS', cam: 1.10 },
  spear:     { label: 'HEDGE',  cam: 1.2 },
  katar:     { label: 'CLOSE',  power: 1.2 },
  solar_bow: { label: 'SOLAR',  power: 1.1 },
  saber:     { label: 'TURN',   cam: 1.1 },
  mace:      { label: 'BREAK',  power: 1.25, slow: 1.08 },
  golden_sword: { label: 'GOLD', power: 1.18, cam: 1.05 },
  // a wingbeat is a wide, soft line: it owns space, not the inside
  wing_l:    { label: 'BEAT',   cam: 0.90 },
  wing_r:    { label: 'BEAT',   cam: 0.90 },
};

// CROWD CONTROL HAS DIMINISHING RETURNS. Being hit is not a currency the attacker
// spends to buy turns: the same kind of line, repeated inside the window, buys
// less and less of the defender's time. A fresh kind of hit still lands whole, so
// this is a diminishing return and not a ceiling — but one line spammed forever
// converges on a flinch instead of a lock.
export const CC = {
  window: 3.0,   // s. a line forgotten this long resets to full weight
  mult: 0.62,    // each repeat of the same kind of line inside the window
  floor: 0.30,   // never less than this share of the hit's stun
  cap: 0.65,     // and nothing single-handed stuns for longer than this
};

// THE PYTHIAN LIGHT. Apollo's aura is not a stance he takes, it is what he is:
// the far-shooter moving like a ray. Off the ground he does not stop — he keeps
// travelling along his own sight, and the air holds him longer because the flight
// is his and not a hop. The brace the hover gives him is already in loose(); this
// is the travel that makes it worth taking.
export const PYTHIAN = {
  drift: 2.6,      // m/s along his facing while the air has him
  steady: 2.0,     // s. the laurel and the lyre hold the body over its own feet
  oracle: 3.0,     // s. Delphi: the next bind in this window is already won
};

// THE GRAPPLE. A hand can reach for the body instead of the belt, and everything
// after that is the same physics a cut already runs on — a reach, a line, a bind,
// leverage and weight — except the line lands on the other body's balance instead
// of its tissue. "Of two swordsmen of equal stature and equal sword ability, the
// better grapple will win": the hold is not a coin, it is a score, and the score is
// mass, footing, the hand's stability and which way the weight is leaning.
export const GRAPPLE = {
  reach: 0.80,        // m from the body a hand can find: the arm, not the steel
  reach_time: 0.16,   // s the hand takes to close — a grab is a committed movement
  power: 12,          // what an empty hand's hold is worth against a body
  armed: 0.72,        // a hand full of a weapon cannot close as hard (Susanoo, Jupiter)
  held: 0.60,         // a body with a hand on it and no grip of its own still braces
  brace: 0.55,        // off its own feet, a body pushes at this share
  shift: 0.35,        // the direction control: lean into the hold, or away from it
  slip: 0.35,         // m/s the losing stance is walked toward the winner
  stand_off: 0.55,    // m the clinch stands off at: chest to chest, pelvises apart —
                      // the drag walks the loser in to here and no further, because
                      // two bodies on one line read as a grind, not a clinch
  gain: 0.9,          // pressure per second at a score advantage of 1.0
  even: 0.40,         // a score difference under this is a deadlock
  break_after: 2.4,   // s an even hold lasts before both bodies let go
  defend_break: 0.8,  // s a held body that is out-pushing the grip lasts
  throw: { power: 18, stun: 0.60, stagger: 0.50 },   // the slam when pressure fills
};

// THE FLOOR. A thrown body lands on it and fights from it, and a body on top
// of a downed one is not standing over nothing: the pin is a hold like any
// other, the escape is the spine's own bridge, and nothing here is
// refereed — control lasts exactly as long as the anchor holds.
export const GROUND = {
  down_time: 1.8,    // s a slammed body owns the floor before it is simply body
  crawl: 0.35,       // a downed body's stride is its hands and knees
  bridge_score: 1.4, // what bridging adds to a pinned body's own score
  grind: 0.020,      // integrity/s the pinned body's anchor region pays under top mass
  escape_win: 0.4,   // the bridge depth at which a bridged score can beat the hand
};

// THE WINGS. Not a shield and not a jet: a wingbeat is work, and the aura is what
// keeps the work aloft. A downstroke carries him up; at the top of the stroke the
// Pythian light holds him there long enough to bend a bow and loose (a draw is
// 0.95 s); then the air lets go of him slowly, or he beats again. The wings are
// also the reason he can hold a bow with both hands and still have a guard, and
// the reason a two-hander does not leave him naked: a wing is a limb, and a body
// has more than two.
// What a wing is worth as a shield is less than a board, on purpose: the aegis
// takes 45% of a cut in the hand, a spread wing takes 28%, and in the air the
// wings are working, not shielding, so they take 16%.
export const WING = {
  peak: 0.60,       // body units. Half a chassis of air — over the low line, not in orbit
  climb: 2.2,       // units/s on the downstroke
  hold: 1.6,        // s the aura hangs him at the top: one draw and one arrow
  sink: 0.35,       // units/s once the hold is spent — a slow descent, not a fall
  fold: 1.8,        // units/s while a buffet has the wings folded
  beat: 0.50,       // s between downstrokes
  guard: 0.20,      // what a spread wing takes off an incoming cut
  guard_air: 0.11,  // wings at work are not wings in front of the body
  buffet: { reach: 1.35, power: 12, windup: 0.34, extend: 0.13, recover: 0.55, tail: 0.15 },
};

// What a thrown weapon is worth, when it is not a weapon made for throwing. An
// arm gives a heavy thing less speed than a light one and more of itself: the
// pilum carries its own numbers, everything else comes off its mass.
export const THROW = {
  speed: 26,      // m/s for the reference mass
  mass_ref: 1.6,  // the pilum, which is what a throw is measured against
};

// THE ROLL IS A THROW OF YOURSELF. A body that can throw a 1.6 kg pilum at 26 m/s
// throws its own 78 kg the same way: the heavier the body, the slower it goes and the
// shorter the roll, and the distance is that speed times the time it is on the floor.
// The maths is the throw's, aimed at oneself instead of at somebody else.
export const ROLL = {
  time: 0.42,     // s on the floor
  cd: 0.30,       // s after it before another
  share: 0.55,    // the share of your own throw speed a roll keeps
  spin: 11,       // rad/s of tumble the launch carries: a full turn takes 0.57 s,
                  // so the body is partway into its second turn when the window ends
};
export function roll_line(f) {
  const mass = (f && f.body && f.body.mass) || BODY.mass;
  const speed = THROW.speed * Math.sqrt(THROW.mass_ref / mass) * ROLL.share;
  return { speed, dist: speed * ROLL.time };
}

// The most points a body will take a stolen weapon at. Jupiter steals: a spolium
// goes on the body, one to a fight, and never past this.
export const MAX_WORN = 5;

export const KEYS = {
  left: 'KeyA', right: 'KeyD', up: 'KeyW', down: 'KeyS',
  strafe_l: 'ArrowLeft', strafe_r: 'ArrowRight', roll: 'Space',
  lh: 'KeyQ', rh: 'KeyE', lf: 'KeyZ', rf: 'KeyC',
  lk: 'Digit1', rk: 'Digit3', le: 'Digit2', re: 'Digit4',
  sheathe: 'KeyG', off_draw: 'KeyF', strafe: 'KeyV',
  // the grab: the same reach as a draw, aimed at the body instead of the belt
  grab: 'KeyR',
  // which way the hand reaches: the fine axis of the point a hand goes to
  yaw_l: 'Comma', yaw_r: 'Period',
  mirror: 'KeyX', beads: 'KeyB',
  silex: 'KeyT', eagle: 'KeyY',
  laurel: 'KeyU', delphi: 'KeyI', wing: 'KeyJ', crown: 'KeyO',
  pause: 'KeyP', help: 'KeyH', confirm: 'Enter',
};

// THE SPARK — not a weapon: an empty hand with the charge still on it. Jupiter's
// punch is short, and the bolt makes it a little longer without making it a sword.
// Steel grounds the charge, so this only exists while the hand is empty.
export const SPARK = {
  label: 'SPARK', shape: 'fist', kind: 'the charge in an empty hand', type: 'blade',
  joules: 1, cut: 0, harvest: 0, reach: 0.96, mass: 0.2, pob: 0.5,
  draw: 0, sheathe: 0,
  windup: 0.07, extend: 0.08, recover: 0.13, power: 9,
};

export const WEAPONS = {
  // the empty hand with the charge on it: a line, not a weapon on the belt
  spark: SPARK,
  // ---- Susanoo: the storm that draws --------------------------------------
  // PROVENANCE: attested. The Kusanagi-no-Tsurugi, drawn from the Orochi's fourth
  // tail (Kojiki, Nihon Shoki) and enshrined at Atsuta. The odachi shape is ours —
  // the myth names a sword, not a blade pattern.
  // In his hand it is the storm: draw it and the mist goes electric.
  // mass is the real steel in kg; pob is where that mass actually balances, as a
  // fraction of reach out from the hand. Every heft in the game comes off those two.
  kusanagi: {
    label: 'KUSANAGI', shape: 'curved_long', titan: 'susanoo', kind: 'the grass-cutter', type: 'blade',
    joules: 3000, cut: 400, harvest: 350, reach: 1.62, mass: 1.60, pob: 0.16,
    // deliberately NOT locks_off: it is two-handed, but the second blade is the
    // whole belt, so the left hand keeps the Totsuka. The flag is per weapon.
    // two-handed, but a blade he can also use from one hand: the long sword in a
    // two-sword style is not a two-hand form missing an arm
    draw: 0.62, sheathe: 0.75, two_hand: true, one_hand: 0.86, storm: true,
    windup: 0.15, extend: 0.12, recover: 0.28, power: 26,
    nova: { cost: 2900, reach: 3.40, power: 52, windup: 0.34, extend: 0.10, recover: 0.55 },
  },
  // PROVENANCE: house, on an attested basis. No mythic bow called Mizuchi exists in
  // the Kojiki or Nihon Shoki and "Rai" has no source we could find, so it is not
  // labelled attested. What it is built on is the hama-yumi / hamaya of shrine New
  // Year practice (Encyclopedia of Shinto, Kokugakuin): the demon-breaking bow and
  // arrow, given at a boy's first New Year, stood at the kimon to turn misfortune
  // away — a bow that faces a direction rather than hunting. Mizuchi itself is an
  // attested water-dragon, and the name is his.
  mizuchi: {
    label: 'MIZUCHI', shape: 'bow', titan: 'susanoo', kind: 'the demon-breaking bow', type: 'bow',
    joules: 1600, cut: 180, harvest: 70, reach: 1.05, mass: 0.70, pob: 0.45,
    draw: 0.50, sheathe: 0.55, charge: 1.15, speed: 38, power: 18, snare: 2.0, locks_off: true,
    windup: 0.07, extend: 0.05, recover: 0.12,
  },
  // PROVENANCE: attested. Totsuka-no-Tsurugi, the ten-fist sword he used to take the
  // Orochi's heads before the tail surrendered the Kusanagi (Kojiki). One-handed
  // here on purpose: it is the off-hand answer, and the two-hand rule only bites a
  // fighter carrying a board.
  // In his hand it is the storm, like the grass-cutter.
  totsuka: {
    label: 'TOTSUKA', shape: 'straight', titan: 'susanoo', kind: 'the ten-fist sword', type: 'blade',
    joules: 2400, cut: 300, harvest: 260, reach: 1.40, mass: 1.20, pob: 0.15,
    draw: 0.50, sheathe: 0.60, storm: true,
    windup: 0.12, extend: 0.11, recover: 0.22, power: 21,
  },
  // PROVENANCE: attested object, house form. Ame-no-Sakahoko, the spear Izanagi and
  // Izanami stirred the primeval sea with and the island of Onogoro dripped from
  // (Kojiki). A naginata is a mediaeval Japanese polearm and the form is ours; so is
  // lending his parents' spear to the son. Borrowed, and labelled as borrowed.
  // The stab is a hook, not a poke: a landed thrust should pull the body it found.
  // (The pull is the next pass; the numbers live here so they are not invented twice.)
  sakahoko: {
    label: 'SAKAHOKO', shape: 'nagamaki', titan: 'susanoo', kind: 'the borrowed naginata', type: 'blade',
    joules: 4200, cut: 430, harvest: 340, reach: 2.15, mass: 1.90, pob: 0.36,
    draw: 0.72, sheathe: 0.86, two_hand: true, locks_off: true,
    // the stab is a hook: a landed thrust drags the body it found toward him
    pull: { dist: 0.55, time: 0.28 },
    windup: 0.18, extend: 0.12, recover: 0.32, power: 27,
  },
  // PROVENANCE: house weapon of an attested class. The nagamaki is a real Japanese
  // polearm; this one is a house forging.
  nagamaki: {
    label: 'NAGAMAKI', shape: 'nagamaki', titan: 'susanoo', kind: 'the power plant', type: 'blade',
    joules: 5000, cut: 520, harvest: 430, reach: 2.05, mass: 2.10, pob: 0.40,
    draw: 0.78, sheathe: 0.95, two_hand: true, locks_off: true,
    windup: 0.20, extend: 0.13, recover: 0.34, power: 31,
  },
  // PROVENANCE: attested class, house weapon. The wakizashi is the short half of the
  // daishō pair; no mythic wakizashi is attested.
  wakizashi: {
    label: 'WAKIZASHI', shape: 'curved', titan: 'susanoo', kind: 'the saw', type: 'blade',
    joules: 1500, cut: 90, harvest: 70, reach: 1.02, mass: 0.65, pob: 0.12,
    draw: 0.36, sheathe: 0.40,
    windup: 0.075, extend: 0.095, recover: 0.15, power: 13.5,
  },
  // PROVENANCE: attested class (the Heian-era dagger), house weapon.
  tanto: {
    label: 'TANTO', shape: 'dagger', titan: 'susanoo', kind: 'the spotter', type: 'blade',
    joules: 800, cut: 60, harvest: 46, reach: 0.72, mass: 0.35, pob: 0.10,
    draw: 0.26, sheathe: 0.30,
    windup: 0.055, extend: 0.075, recover: 0.115, power: 7.5,
  },

  // ---- Jupiter: the anvil of the sky --------------------------------------
  // Jupiter's board: a carried shield that is not a block. It owns air with a
  // shield line — heavy on the cam, light on the damage.
  // The board lives in the off hand and never leaves it: it is drawn with him,
  // not picked instead of a weapon. What it buys is a shield line and a guard.
  // PROVENANCE: attested object, later-tradition form. The aegis is Zeus's in Homer
  // (Iliad 5, 15) — a tasselled goatskin device, not a carried shield. Reading it as
  // a board is later iconography, and this board is ours.
  aegis: {
    label: 'AEGIS', shape: 'shield', titan: 'jupiter', kind: 'the board', type: 'blade',
    joules: 2400, cut: 100, harvest: 60, reach: 0.78, mass: 3.40, pob: 0.30,
    draw: 0.44, sheathe: 0.5, shield: true, guard: 0.45,
    // a shield is carried on the arm, not gripped: the hand comes off it and back
    // onto a haft without the board going anywhere
    strap: true, guard_arm: 0.25,
    windup: 0.10, extend: 0.10, recover: 0.24, power: 9,
  },
  // PROVENANCE: house, no basis. Roman Jupiter has no hammer, and "Earth-Shaker" is
  // Poseidon's epithet, not his. This is the forging that stood in for a canon
  // weapon and should not be called canon.
  // Two-handed: swung with both fists it is the anvil, one-handed behind the board
  // it is a bad hammer.
  hammer: {
    label: 'HAMMER', shape: 'hammer', titan: 'jupiter', kind: 'the anvil', type: 'blade',
    joules: 4600, cut: 620, harvest: 300, reach: 1.30, mass: 2.60, pob: 0.78,
    // a hammer can be used one-handed behind a board; it is just a bad hammer
    draw: 0.74, sheathe: 0.86, two_hand: true, one_hand: 0.62,
    windup: 0.24, extend: 0.13, recover: 0.36, power: 33,
  },
  // PROVENANCE: house. No source; a plain pole that stays in the armoury table.
  staff: {
    label: 'STAFF', shape: 'spear_long', titan: 'persephone', kind: 'the hedge', type: 'blade',
    joules: 3200, cut: 300, harvest: 260, reach: 1.95, mass: 1.60, pob: 0.50,
    draw: 0.52, sheathe: 0.62, two_hand: true, locks_off: true,
    windup: 0.14, extend: 0.12, recover: 0.26, power: 17,
  },
  // PROVENANCE: attested. The Roman legionary pilum, from excavated heads and
  // shafts and the accounts of its use — a real one-throw weapon.
  pilum: {
    label: 'PILUM', shape: 'pilum', titan: 'jupiter', kind: 'the one throw', type: 'throw',
    joules: 900, cut: 0, harvest: 0, reach: 0.9, mass: 1.60, pob: 0.35,
    draw: 0.30, sheathe: 0.34, speed: 24, power: 23, throw_time: 0.18,
    windup: 0.18, extend: 0.06, recover: 0.30,
  },
  // PROVENANCE: attested. The Roman short sword, from the type site at Numantia.
  gladius: {
    label: 'GLADIUS', shape: 'straight', titan: 'jupiter', kind: 'the short answer', type: 'blade',
    joules: 1200, cut: 60, harvest: 55, reach: 0.90, mass: 1.25, pob: 0.14,
    draw: 0.28, sheathe: 0.30,
    windup: 0.055, extend: 0.075, recover: 0.12, power: 13,
  },
  // PROVENANCE: house weapon of a real mediaeval class. Nothing Roman about it;
  // armoury only.
  longsword: {
    label: 'LONGSWORD', shape: 'straight', titan: 'jupiter', kind: 'the lever', type: 'blade',
    joules: 1800, cut: 110, harvest: 85, reach: 1.25, mass: 1.45, pob: 0.14,
    draw: 0.50, sheathe: 0.55, two_hand: true, one_hand: 0.72,
    windup: 0.09, extend: 0.10, recover: 0.17, power: 16,
  },

  // ---- Persephone: the harvest below --------------------------------------
  // PROVENANCE: attested object, house form. Persephone carries torches in the
  // Eleusinian procession, and the torch is Hekate's too; what a titan's brand
  // does in a fight is ours.
  // The brand is short and it is not a sword: what it is for is fire, and fire is
  // what takes her own bramble back to a seed.
  torch: {
    label: 'TORCH', shape: 'torch', titan: 'persephone', kind: 'the light below', type: 'blade',
    joules: 900, cut: 70, harvest: 90, reach: 1.10, mass: 0.55, pob: 0.45,
    draw: 0.30, sheathe: 0.34, burn: true,
    windup: 0.07, extend: 0.08, recover: 0.13, power: 10,
  },
  // PROVENANCE: house weapon of an attested class, and the class is not hers. The
  // sickle is the harvester's tool and Kronos's weapon; nothing gives one to
  // Persephone. It is here because she is the harvest below and it is what she
  // cuts with — a house call, labelled as one.
  // One hand: it is a hook, and the hook is the point. Its harvest is the highest
  // in the armoury, because the wall it cuts is her own blood — and it is the ONLY
  // hand that harvests. The rod passes through her bramble, the torch burns it, the
  // vines fight from it; taking its health is the hook's job alone.
  sickle: {
    label: 'SICKLE', shape: 'sickle', titan: 'persephone', kind: 'the hook', type: 'blade',
    joules: 1600, cut: 130, harvest: 300, reach: 1.30, mass: 1.00, pob: 0.45,
    draw: 0.40, sheathe: 0.45, wall_bank: true,
    windup: 0.09, extend: 0.09, recover: 0.16, power: 15,
  },
  // PROVENANCE: house, no basis. No myth issues Persephone a whip. It is the house
  // answer to one problem only: she has no way to touch a body that will not come
  // inside the sickle.
  // THE WHIP IS HER OWN RANGE, FROM HER OWN HAND. The bramble used to throw it, which
  // meant her range and her wall were the same object and she could not hold a second
  // weapon while the wall worked. The wall now grows its own vines; the lash is hers.
  // A lash is a soft line: it owns very little air.
  whip: {
    label: 'WHIP', shape: 'whip', titan: 'persephone', kind: 'the reach', type: 'blade',
    joules: 700, cut: 55, harvest: 30, reach: 2.60, mass: 0.30, pob: 0.92,
    draw: 0.34, sheathe: 0.40,
    windup: 0.11, extend: 0.09, recover: 0.22, power: 6,
  },
  // PROVENANCE: house, on an attested basis. Hekate is the key-bearer (kleidophoros)
  // and the keys are hers, not Persephone's; a scepter in Persephone's hand is
  // attested in art, the keys on it are borrowed. Labelled house.
  // A rod, not a polearm: it is held in one hand, and its line passes through her
  // own bramble the way she does — the wall is not in her way, it is her ground.
  key_scepter: {
    label: 'KEY SCEPTER', shape: 'scepter', titan: 'persephone', kind: 'the keys', type: 'blade',
    joules: 2400, cut: 150, harvest: 150, reach: 1.55, mass: 1.35, pob: 0.58,
    draw: 0.55, sheathe: 0.62, wall_pierce: true,
    windup: 0.13, extend: 0.11, recover: 0.24, power: 17,
  },
  // PROVENANCE: house. "The Harvest" and the mono-filament edge are ours; the
  // naginata form is an attested class. No longer in her belt: it stays in the
  // armoury as the old house fill.
  harvest: {
    label: 'THE HARVEST', shape: 'nagamaki', titan: 'persephone', kind: 'the mono-filament naginata', type: 'blade',
    joules: 2600, cut: 240, harvest: 240, reach: 2.05, mass: 2.20, pob: 0.42,
    draw: 0.68, sheathe: 0.82, two_hand: true, locks_off: true,
    windup: 0.18, extend: 0.12, recover: 0.29, power: 24,
  },
  // PROVENANCE: house. "The Bloom" is ours; the war fan (tessen) is an attested
  // class of weapon.
  bloom: {
    label: 'THE BLOOM', shape: 'fan', titan: 'persephone', kind: 'the war fan', type: 'blade',
    joules: 1400, cut: 70, harvest: 120, reach: 0.95, mass: 0.50, pob: 0.25,
    draw: 0.26, sheathe: 0.30,
    windup: 0.065, extend: 0.085, recover: 0.14, power: 10,
  },
  // PROVENANCE: house, no basis as a weapon. A scythe is a real farm tool; nothing
  // mythic issues one. Her fourth is a house fill, not canon.
  scythe: {
    label: 'SCYTHE', shape: 'scythe', titan: 'persephone', kind: 'the harvest', type: 'blade',
    joules: 2200, cut: 220, harvest: 220, reach: 1.95, mass: 2.20, pob: 0.55,
    draw: 0.70, sheathe: 0.85, two_hand: true, locks_off: true,
    windup: 0.19, extend: 0.13, recover: 0.30, power: 22,
  },
  // PROVENANCE: house weapon of an attested class — the dory is the Greek hoplite
  // spear. It belongs to Apollo, not Persephone: the old tag was ours and was
  // never canon. A hunting spear for the far-shooter is a house call, not a myth.
  spear: {
    label: 'HUNTING SPEAR', shape: 'spear_long', titan: 'apollo', kind: 'the middle distance', type: 'blade',
    joules: 1500, cut: 120, harvest: 95, reach: 1.85, mass: 1.40, pob: 0.38,
    draw: 0.55, sheathe: 0.60, two_hand: true, locks_off: true,
    windup: 0.14, extend: 0.10, recover: 0.24, power: 14,
  },
  // PROVENANCE: house weapon of an attested class — the katar is a real Indian
  // punching dagger.
  katar: {
    label: 'KATAR', shape: 'katar', titan: 'persephone', kind: 'the close', type: 'blade',
    joules: 700, cut: 30, harvest: 45, reach: 0.52, mass: 0.60, pob: 0.08,
    draw: 0.18, sheathe: 0.22,
    windup: 0.04, extend: 0.06, recover: 0.08, power: 7,
  },

  // ---- Apollo: the archer at noon ----------------------------------------
  // PROVENANCE: attested attribute, house object. Homer's Apollo is the far-shooter
  // (hekatebolos) and the plague-arrow is his; "the solar bow" as a named weapon is
  // ours.
  solar_bow: {
    label: 'SOLAR BOW', shape: 'bow', titan: 'apollo', kind: 'the distance', type: 'bow',
    joules: 1400, cut: 150, harvest: 60, reach: 1.00, mass: 0.75, pob: 0.45,
    // THE PLAGUE ARROW. Homer's arrows of Smintheus are a pestilence, not a
    // projectile: the wound keeps paying after the point is out (Iliad 1). It is
    // what makes a bow worth carrying beside a greatsword — the arrow does not
    // have to out-hit the blade, it has to keep working while the blade swings.
    venom: { rate: 2.2, time: 3.0, stacks: 1 },
    draw: 0.45, sheathe: 0.50, charge: 0.95, speed: 46, power: 14, snare: 1.6, locks_off: true,
    windup: 0.06, extend: 0.05, recover: 0.10,
  },
  // PROVENANCE: attested epithet, house object. Apollo is chrysaoros, "of the
  // golden sword" (Iliad 5.509, 15.256) — the one blade the myth actually gives
  // him, though it never describes one. The sword is ours; the gold is his.
  // Two-handed: a greatsword is committed, which is exactly why the wing has to
  // hold the other side of him.
  golden_sword: {
    label: 'GOLDEN SWORD', shape: 'straight', titan: 'apollo', kind: 'the golden sword', type: 'blade',
    joules: 2800, cut: 320, harvest: 200, reach: 1.42, mass: 1.95, pob: 0.18,
    draw: 0.72, sheathe: 0.80, two_hand: true, locks_off: true,
    windup: 0.24, extend: 0.13, recover: 0.38, power: 17,
  },
  // PROVENANCE: attested anatomy, house numbers. The wings are the god's in
  // classical art and in the Homeric hymn to Delian Apollo; nothing mythic says
  // what one weighs. Two belt slots, one line: a wingbeat is symmetric, so the
  // pair beats together — the near wing leads it and the far one follows.
  wing_l: {
    label: 'WING L', shape: 'wing', titan: 'apollo', kind: 'the left wing', type: 'blade', wing: true,
    joules: 1, cut: 0, harvest: 0, reach: WING.buffet.reach, mass: 3.0, pob: 0.50,
    draw: 0, sheathe: 0, flex: true,
    windup: WING.buffet.windup, extend: WING.buffet.extend, recover: WING.buffet.recover, power: WING.buffet.power,
  },
  wing_r: {
    label: 'WING R', shape: 'wing', titan: 'apollo', kind: 'the right wing', type: 'blade', wing: true,
    joules: 1, cut: 0, harvest: 0, reach: WING.buffet.reach, mass: 3.0, pob: 0.50,
    draw: 0, sheathe: 0, flex: true,
    windup: WING.buffet.windup, extend: WING.buffet.extend, recover: WING.buffet.recover, power: WING.buffet.power,
  },
  // PROVENANCE: house weapon of an attested class. No mythic saber.
  saber: {
    label: 'SABER', shape: 'curved', titan: 'apollo', kind: 'the turn', type: 'blade',
    joules: 1600, cut: 95, harvest: 75, reach: 1.08, mass: 1.00, pob: 0.13,
    draw: 0.38, sheathe: 0.42,
    windup: 0.08, extend: 0.09, recover: 0.15, power: 15,
  },
  // PROVENANCE: house weapon of an attested class. No mythic mace in Apollo's hand.
  mace: {
    label: 'MACE', shape: 'club', titan: 'apollo', kind: 'the answer', type: 'blade',
    joules: 1300, cut: 85, harvest: 60, reach: 0.82, mass: 1.40, pob: 0.70,
    draw: 0.32, sheathe: 0.36,
    windup: 0.09, extend: 0.09, recover: 0.16, power: 15,
  },
};

export const UNARMED = {
  label: 'EMPTY GRIP', shape: 'fist', kind: 'nothing at all', type: 'blade',
  joules: 1, cut: 0, harvest: 0, reach: 0.55, mass: 0.2,
  draw: 0, sheathe: 0,
  windup: 0.06, extend: 0.07, recover: 0.12, power: 3,
};

export const CUTS = {
  high:     { label: 'kesa',      reach: 1.00, power: 1.00, contact: 1.00 },
  mid:      { label: 'yokogiri',  reach: 1.05, power: 1.08, contact: 1.00 },
  low:      { label: 'harai',     reach: 0.92, power: 0.86, contact: 0.94 },
  thrust:   { label: 'tsuki',     reach: 1.30, power: 1.16, contact: 0.62 },
  overhead: { label: 'shomen',    reach: 0.96, power: 1.28, contact: 0.88 },
  rising:   { label: 'kiriage',   reach: 0.98, power: 1.10, contact: 0.92 },
};

// The first four chassis. Each is a body, an armoury, and one rule.
export const CLASSES = [
  {
    id: 'susanoo', name: 'SUSANOO', epithet: 'the storm that draws', origin: 'Titan chassis · storm load',
    decor: 'horns', accent: '#5fd0c4', hull: '#dfe7f0', panel: '#2f6b70',
    frame: 'male_base',
    // the middle ground: medium height, medium mass, ordinary proportions
    body: { mass: 76, height: 1.78, hip_h: 0.94, torso: 0.50, neck: 0.06, head_r: 0.105, thigh: 0.45, shin: 0.43, foot_len: 0.25, step_speed: 3.9, walk_speed: 4.3, shift_speed: 4.0, lift_time: 0.10, balance_falloff: 0.38, draw_speed: 1.0 },
    // His four: the grass-cutter and the ten-fist sword at the hips, the Sakahoko
    // naginata and the Mizuchi bow across the back. Four points, at least one
    // ranged, at least one pair that needs both hands — the loose rule the other
    // three loadouts are measured against.
    loadout: ['kusanagi', 'totsuka', 'sakahoko', 'mizuchi'],
    worn: ['hip_r', 'hip_l', 'back', 'back_l'],
    start_armed: false,  // everybody opens sheathed; the draw is the first beat
    // no off_start: the second blade is DRAWN by the second hand, and the hand
    // reaches whichever point the direction control sends it to.
    cam_mult: 0.88,      // two lines of steel are harder to keep on the inside
    // a hand with a haft in it can still take hold of a body: the storm is a
    // wrestler's frame, and the sword does not make it less of one
    grapple_armed: true,
    storm: true,         // his cloud: sake-mist, or the storm once a sword is out
    trinkets: ['yata', 'magatama'],
    moves: [
      { id: 'storm_draw', label: 'STORM DRAW', keys: ['lf', 're'], power: 1.25 },
    ],
    ability: {
      id: 'iai', label: 'STORM DRAW',
      text: 'A cut begun within 0.20 s of clearing the sheath lands 35% heavier and 28% faster. The draw is the attack.',
    },
  },
  {
    id: 'jupiter', name: 'JUPITER', epithet: 'the anvil of the sky', origin: 'Titan chassis · aegis load',
    decor: 'crest', accent: '#d8b25a', hull: '#e8e0cd', panel: '#8a4c25',
    frame: 'male_stout',
    // short and stout: low hips, short limbs, a deep barrel, a heavy skull
    body: { mass: 108, height: 1.66, hip_h: 0.86, torso: 0.47, neck: 0.05, head_r: 0.118, thigh: 0.40, shin: 0.38, foot_len: 0.28, step_speed: 3.5, walk_speed: 3.9, shift_speed: 3.4, lift_time: 0.12, balance_falloff: 0.46, draw_speed: 1.15 },
    // Four weapons and no ranged weapon — but he throws whatever he is holding.
    // The board is one of the four, not a fixture: it is drawn, it can be carried
    // in either hand, and it can go on the arm. It is the one thing he will not
    // throw, because a shield in the air is not a shield.
    loadout: ['hammer', 'longsword', 'gladius', 'aegis'],
    // the board is worn on the far shoulder, where a hand has to cross the body to
    // reach it — and where a hand can also take hold of him
    worn: ['hip_r', 'hip_l', 'back_l', 'shoulder'],
    start_armed: false,
    can_throw: true,     // any blade in his hand is a throw, not just a pilum
    // the anvil is the other body built to take hold with steel in its fist
    grapple_armed: true,
    shield_slot: 3,      // the board's index in his loadout, not a hand
    spark: true,         // the charge lives in an empty hand
    // the regalia: the bird that fetches, and the stone the oath was sworn on
    trinkets: ['eagle', 'silex'],
    moves: [
      { id: 'aegis_ram', label: 'AEGIS RAM', keys: ['lk', 'le'], power: 1.2 },
    ],
    ability: {
      id: 'plate', label: 'AEGIS PLATE',
      text: 'The chassis eats the edge of a cut: cuts land at 72%. A point finds the seam and lands at 135%.',
    },
  },
  {
    id: 'persephone', name: 'PERSEPHONE', epithet: 'the harvest below', origin: 'Titan chassis · chthonic load',
    decor: 'antlers', accent: '#b98bff', hull: '#6b5b82', panel: '#241d31',
    frame: 'female_base',
    // Susanoo's size, female frame: high hips and long legs, lighter bones
    body: { mass: 72, height: 1.80, hip_h: 0.96, torso: 0.50, neck: 0.068, head_r: 0.100, thigh: 0.46, shin: 0.44, foot_len: 0.24, step_speed: 3.9, walk_speed: 4.3, shift_speed: 4.0, lift_time: 0.10, balance_falloff: 0.36, draw_speed: 1.0 },
    // HER FOUR, as agreed: the torch, the sickle, the whip that is her range, and
    // the key scepter. The Harvest, The Bloom, the scythe and the katar stay in the
    // armoury as the old house fill; they are not hers any more.
    loadout: ['torch', 'sickle', 'whip', 'key_scepter'],
    // the whip is worn across the back, where a hand has to reach behind her for it
    worn: ['hip_r', 'hip_l', 'back', 'back_l'],
    start_armed: false,
    // the pomegranate is the wall and the wall is the pomegranate: one trinket, and
    // it is planted rather than worn. The crown is the second — one break, held for
    // a body that has been pinned.
    trinkets: ['pomegranate', 'crown'],
    wall: true,          // she plants the seed and walks through what it grows
    // ANODOS, THE ASCENT — her aura, and the only one that turns during a fight.
    // Six seeds are the year and the planting advances it. See ANODOS.
    aura_id: 'anodos',
    moves: [
      { id: 'chthonic_reap', label: 'CHTHONIC REAP', keys: ['rk', 're'], power: 1.22 },
      { id: 'bramble_wall', label: 'BRAMBLE WALL', keys: ['lk', 'lf'], wall: true },
    ],
    ability: {
      id: 'reap', label: 'REAP',
      text: 'Every connecting cut returns double charge to the blade, and the bramble she grows is a blood bank: harvested with her own steel, what the wall holds is hers. Burn it with the torch and the seed comes back. Lose it to somebody else and it is gone for the rest of the round. Her economy is paid for by contact.',
      // THE PHONE CARD. At 173px the rule sets at about 23 characters a line and
      // the card holds ten, which the paragraph above does not fit in. The four
      // mechanics are all here in the same words; what goes is the closing line
      // about what pays for her economy, which is the one that restates them.
      narrow: 'Every connecting cut returns double charge to the blade; the bramble is a blood bank her own steel harvests. Torch it and the seed comes back, and losing it to another body ends it for the round.',
    },
  },
  {
    id: 'apollo', name: 'APOLLO', epithet: 'the archer at noon', origin: 'Titan chassis · solar load',
    decor: 'halo', accent: '#ffb35c', hull: '#f0e6d6', panel: '#a8552a',
    frame: 'male_tall',
    // tall and skinny: the highest hip, the longest shins, almost no mass
    body: { mass: 66, height: 1.92, hip_h: 1.04, torso: 0.55, neck: 0.075, head_r: 0.100, thigh: 0.50, shin: 0.48, foot_len: 0.24, step_speed: 3.9, walk_speed: 4.3, shift_speed: 4.0, lift_time: 0.10, balance_falloff: 0.34, draw_speed: 1.0 },
    // the bow first, because that is who he is; a fast blade, a blunt answer, and
    // a spear so he has something to hold between the bow and the clinch
    // the bow and the golden sword are the hands' business; the third and fourth
    // weapons are the wings, which are worn rather than drawn
    loadout: ['solar_bow', 'golden_sword', 'wing_l', 'wing_r'],
    worn: ['hip_r', 'hip_l', 'back', 'back_l'],
    start_armed: false,
    hover: true,         // the archer can hold the air
    wings: true,         // two more limbs: they lift, they guard, they beat
    // THE PYTHIAN AURA (agreed): flying like light through the sky. See PYTHIAN.
    aura_id: 'pythian',
    // THE LAUREL AND THE LYRE are one regalia, worn as one thing: the wreath that
    // steadied him, strung on the instrument that steadied everyone else. The
    // oracle at Delphi is the second: the line he has already seen.
    trinkets: ['laurel', 'delphi'],
    moves: [
      { id: 'solar_aim', label: 'SOLAR AIM', keys: ['lf', 'rf'], power: 1.15 },
      { id: 'flap', label: 'FLAP', keys: ['lk', 'rk'], hover: true },
    ],
    ability: {
      id: 'volley', label: 'SOLAR VOLLEY',
      text: 'A braced shot lands 35% heavier — braced means planted, or holding the air. A shot loosed mid-step is half an arrow. The wings hold him at the top of a beat long enough to draw and loose (+10% up there), and every arrow carries the plague: a struck body keeps paying.',
      // THE PHONE CARD, ten lines of twenty-three characters: the 35%, the half
      // arrow, the +10% and the plague all stay, the long clause about the top of
      // the beat is the one that goes short.
      narrow: 'A braced shot lands 35% heavier — planted, or holding the air; mid-step it is half an arrow. The wings hold him at the top of a beat to draw and loose (+10%). Every arrow is plague: a struck body keeps paying.',
    },
  },
];

export const STAGES = [
  { id: 'dojo', name: 'THE DRILL HALL', sky: ['#0d1014', '#05070a'], floor: '#10151b', line: '#1b232d', accent: '#5fd0c4', decor: 'torii' },
  { id: 'arena', name: 'THE STONE RING', sky: ['#14100c', '#07060a'], floor: '#191410', line: '#2e2620', accent: '#d8b25a', decor: 'arches' },
  { id: 'deck', name: 'THE LONG DECK', sky: ['#0a0f14', '#04070a'], floor: '#16130e', line: '#2b2419', accent: '#7fa8c8', decor: 'masts' },
];

export const PALETTE = {
  bg_top: '#0d1014', bg_bot: '#05070a', floor: '#10151b', floor_line: '#1b232d',
  ink: '#e8eef6', ink_dim: '#8a96a6', blade: '#dfe9f4', blade_hot: '#ff8a3d',
  skin: '#c8a27e', cloth: '#2a3546', cloth_dark: '#1a2230',
  accent: '#5fd0c4', warn: '#ff5a4d', good: '#8fe36a',
};
