// The body: eight commanded channels, one simulated weight, a sheath, and hands
// that can throw or draw a bow.
//
// A fighter owns SLOTS, not a weapon. Every slot keeps its own charge, heat, edge.
// Drawing costs the seconds a real arm needs. A bow needs a held hand, a pilum
// leaves the hand for good, and neither is free.

import { BODY, WEAPONS, CUTS, WORLD, UNARMED, CAM, TRAITS, STORM, HANDS, THROW, MAX_WORN, CC, PYTHIAN, WING, RAM, BRAMBLE, ANODOS, GRAPPLE, GROUND, ROLL, roll_line, seed_tier_of } from './config.js';
import { ANCHORS, anchor_of, reach_time, point_in_direction, body_anchors } from './anchor.js';
import { Anatomy } from './tissue.js';
import { Physique } from './physique.js';

const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);
const lerp = (a, b, t) => a + (b - a) * t;
const V = (x, y) => ({ x, y });
const len = (v) => Math.hypot(v.x, v.y) || 1e-6;
const norm = (v) => { const l = len(v); return V(v.x / l, v.y / l); };

function seg_dist(p, a, b) {
  const abx = b.x - a.x, aby = b.y - a.y;
  const l2 = abx * abx + aby * aby;
  if (l2 < 1e-9) return Math.hypot(p.x - a.x, p.y - a.y);
  let t = ((p.x - a.x) * abx + (p.y - a.y) * aby) / l2;
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  return Math.hypot(p.x - (a.x + abx * t), p.y - (a.y + aby * t));
}

// A step is not the only way out of the way. The lane is the third axis: a body
// can stand in front of a cut or beside it. The roll is committed — it cannot be
// steered, cancelled or interrupted, and nothing lands on a body already under it.
const STRAFE_SPEED = 1.45;
// A STRAFE is not the lane drift: it is a committed side-step. You lean, then you
// take the step, and the body is going that way until the foot lands. The lane is
// the third axis — it is what takes a body out of the air a cut owns.
const STRAFE_STEP = { time: 0.28, dist: 0.90, cd: 0.50 };
const LANE_REACH = 0.5;

// The heavy thing goes slower and hurts more; the light thing is a blur and a
// sting. Both come off the mass, so no weapon needs a second stat line for it.
function throw_line(w) {
  if (w.speed) return { kind: 'pilum', speed: w.speed, power: w.power };
  const speed = THROW.speed * Math.sqrt(THROW.mass_ref / (w.mass || 1.6));
  return { kind: 'blade', speed, power: clamp(4 + (w.mass || 1) * 6, 8, 26) };
}

const windup_time = (h, w) => {
  const cut = CUTS[h.cut] || CUTS.mid;
  const base = h.nova ? w.nova.windup : w.windup;
  return base * (0.8 + 0.25 * (1 / (cut.reach || 1)));
};

export class Fighter {
  constructor({ cls, name, x, facing = 1, driven = true, world = null }) {
    this.cls = cls;
    this.body = { ...BODY, ...(cls.body || {}) };
    this.name = name || cls.name;
    this.driven = driven;
    this.facing = facing;
    this.x = x;
    this.vx = 0;
    this.clock = 0;

    this.hip_h = this.body.hip_h;
    this.crouch = 0;
    this.lean = 0;
    this.weight = 0;
    this.stun = 0;
    this.stagger = 0;
    this.snare = 0;     // a root: the feet are pinned, the hands are not
    this.balance_out = 0;
    this.still = 0;
    this.flash = 0;
    this.hp = 100;
    this.ko = false;

    this.slots = cls.loadout.map((id) => ({
      id, joules: WEAPONS[id].joules, heat: 0,
      edge: WEAPONS[id].edge ?? Infinity, spent: false,
      // where the thing physically is: the body, a hand, strapped to an arm, or
      // worn — a wing is on the body and never leaves it
      on: WEAPONS[id].wing ? 'wing' : 'sheath',
    }));
    // THE HANDS. A fighter does not own "a weapon in hand": each hand has its own
    // state, and a hand can be on the other hand's weapon.
    //   free  — nothing in it, and nothing drawn
    //   held  — its own drawn weapon, from its own draw
    //   grip  — on the other hand's weapon: the back hand on the haft
    // `off_slot` is no longer a constant. It is what the off hand actually drew.
    this.hold = [{ slot: -1, state: 'free' }, { slot: -1, state: 'free' }];
    this.want_slot = -1;         // the weapon the last policy want asked for
    this.off_want = null;        // the point the off hand was told to reach
    this.guarding = 0;           // how much of a blow the board is taking, 0..1
    this.guard_from = 'none';     // which of board, wing, stance took the last blow
    // THE STANCE. What the driver asks the body to cover with. A state that means
    // hold or repair puts the hands up, and a raised forearm takes the front of a
    // blow — worse than a board, better than nothing. Written every frame the loop
    // runs and decayed in update(), so a state cannot leave a guard standing behind it.
    this.want_guard = 0;
    this.no_grip = false;        // the back hand has been told to stay off the haft
    this.wall_cut_intent = false; // this frame, is her steel aimed at her own bramble?
    this.strafe_move = null;     // a committed side-step, while it lasts
    this.strafe_cd = 0;
    // Every titan opens sheathed. The draw is the first beat of the round.
    if (cls.start_armed) { this.hold[0].slot = 0; this.hold[0].state = 'held'; this.slots[0].on = 'hand'; }
    // the regalia: one use each, spent for good when it is used
    this.trinkets = Object.fromEntries((cls.trinkets || []).map((id) => [id, { id, spent: false }]));
    this.reflect = 0;         // the mirror's held window, in seconds
    this.want_storm = false;  // the necklace asks the match for its field
    this.want_eagle = false;  // the bird asks the match for what is lying loose
    this.silex_armed = false; // the flint, struck: the next line he lands is a point
    this.steadied = 0;        // the laurel and the lyre: balance held, whatever the feet do
    this.foresaw = 0;         // Delphi: the next bind is already won
    this.dropped = [];        // steel this body knocked out of a hand, for the match
    this.loose_count = 0;     // set by the match: what is on the ground to fetch
    this.cc = [];             // recent kinds of line, for diminishing returns
    // Where the board sits in the loadout. It is not a hand: it is drawn like
    // anything else, it can be carried in either hand, and it can be put on the
    // arm — which is how the hand comes off it and back onto a haft.
    this.shield_slot = cls.shield_slot ?? -1;
    // THE WINGS. Two more limbs, and the only ones that are not hands: they lift
    // him, they take a blow, and the pair beats as one line — a downstroke is
    // symmetric, so the near wing leads and the far one follows it.
    const wing_id = (cls.loadout || []).find((id) => WEAPONS[id] && WEAPONS[id].wing);
    this.wings = !!wing_id;
    this.wing_line = wing_id ? {
      side: 0, phase: 'idle', t: 0, cut: null, nova: false, throw: false, hasHit: false,
      tip: V(0, 0), dir: V(1, 0), elbow: 0, weapon: wing_id, slot: -1, wing: true,
    } : null;
    this.lift = 0;          // how far off the ground the wings have him
    this.lift_vy = 0;       // units/s of climb (positive) or drop (negative)
    this.lift_hold = 0;     // the aura's hang at the top of a stroke
    this.flap_cd = 0;       // s until the next downstroke is available
    this.wing_cd = 0;       // the wings folded by a buffet, recovering
    this.venom = null;      // the plague the plague-arrows left in him
    // the two movements the body did not have: across the ring, and the roll
    this.lane = 0;          // −1..1, the axis perpendicular to the cut
    this.roll = null;       // { t, total, dir, dist } while committed
    this.drag = null;       // { t, total, dir, dist } while a hook has hold of him
    this.roll_cd = 0;
    this.want_wall = false; // Persephone asks the match to plant
    // the bramble: where her standing wall is (it grows its own vines), and
    // whether the pomegranate has been lost — a wall an enemy takes down is not a
    // wall she gets to grow again this round
    this.wall_x = null;
    this.wall_hp = null;    // what the bank holds: read by the brain, drained by her steel
    this.wall_max = null;
    this.wall_chain = 0;    // how deep into his string the standing wall is: the brain burns on it
    this.wall_lost = false;
    // THE GRAPPLE. A hand can reach for the body instead of for a weapon: the same
    // reach a draw is, the same committed movement, and the same contest a cut has
    // — except the line it wins lands on the other body's balance, not its tissue.
    this.grapple = null;      // { hand, phase, t, total, armed, push, gain, held }
    this.grappled_by = null;  // the body whose hand is on this one
    this.grapple_broken = false;
    // THE FLOOR. A thrown body lands on it and owns it for a window: down is
    // the clock until the body is simply a body again. While it lasts the
    // stride is hands and knees, the strikes are barred, and a hand on the
    // body is a pin, not a clinch.
    this.down = 0;
    // THE BRIDGE. The pinned body's own answer: the lumbar chain lifts the
    // hips under the hold, and the pose already curls for it. The brain sets
    // it; the spine driver reads it; the pin's score feels it.
    this.bridge = 0;
    // THE AFFECT THE 48 READS. Threat and reward are the kernel's own input
    // names (tap_somynence_48_sim.py's step takes them verbatim); the body
    // carries them as decaying states the fight raises. Threat spikes on
    // damage taken — the alarm burst is the kernel's own fast systems
    // (adrenaline, cortisol: the PHI_INV2 class) answering it. Reward lands
    // with the body's own clean hits.
    this.threat = 0;
    this.reward = 0;
    // THE SPINE IS A CHAIN. Cervical, thoracic, lumbar — each region its own
    // flexion, each limited by the tissue it carries. The roll curls and
    // unrolls it segment by segment; a slam arcs it; a hard stagger folds it
    // into the sprawl. The physics never bends the column; the pose does.
    this.spine = { c: 0, t: 0, l: 0, target: 0 };
    this.reach_dir = { f: 0, r: 0 };   // where the direction control is pointing the hand
    // ANODOS: SHE IS THE SEASON. The six seeds are six bands of her own bar, so the
    // tier is not a counter at all — it is where she is standing on her health. The
    // other body's open seed is published by the match, because winter and the longest
    // night are read off the body across the ring and not off her own.
    this.anodos_foe = 0;
    this.hit_chain = null;  // his run on her body: the same string a wall carries
    this.cc_free = 0;       // the crown's held window: no stun, no root
    this.iai_pending = [null, null];
    this.move = null;
    this.drawing = null;
    this.draw_done_at = -99;
    this.crouch_cmd = 0;     // the channels' knee command: a crouch is a knee fold
    this.lean_cmd = 0;       // the channels' trunk pitch command
    this.sheathe_t = 0;
    this.draw_flash = 0;
    this.iai_flash = 0;
    this.nova_flash = 0;
    this.blocked_flash = 0;
    this.last_ability = null;

    this.charge = 0;             // bow tension 0..1
    this.pending = [];           // shots and thrown weapons waiting for the world

    // feet live in WORLD x. A step moves a foot; the mass then follows the stance.
    // Storing them as offsets from the pelvis is what makes a step unable to travel.
    this.feet = [
      { side: -1, x: x + (facing > 0 ? -0.14 : 0.14), y: 0, planted: true, lift: 0, buck: 0 },
      { side: 1, x: x + (facing > 0 ? 0.32 : -0.32), y: 0, planted: true, lift: 0, buck: 0 },
    ];
    this.hands = [0, 1].map((side) => ({
      side, phase: 'idle', t: 0, cut: null, nova: false, throw: false, hasHit: false,
      tip: V(0, 0), dir: V(1, 0), elbow: 0, weapon: cls.loadout[0], slot: 0,
    }));
    this.knees = [0, 0];
    this.elbows = [0, 0];
    this.parts = null;
    this.idle_t = 0;
    this.target = null;
    this.reversal = 0;      // won a cam: the next cut is the answer
    this.cammed = 0;        // lost a cam: this frame's blade was turned
    this.cams = 0;

    // the body is tissue: bone, muscle strands, fascia, nerves, vessels, glands.
    // Movement is driven through them, not around them.
    this.tissue = new Anatomy(this.body, this.cls);
    this.hp = this.tissue.hp();          // the bar IS the body's tissue health
    this.hp_max = this.hp;               // what a harvest can give back up to
    this.last_act = null;
    // THE BODY IS MATTER. The trunk, the arms and the legs are simulated
    // masses with joints and limits; the channels above speak to the muscles
    // and the physics answers. Built after the tissue (the muscles' strength
    // is the tissue's own perfusion) and before the first frame. A match hands
    // its own world down: both bodies solve in one Dynamics, and the contacts
    // between them are real.
    this.physique = new Physique(this, world);
  }

  // ---------- what is in the hands -----------------------------------------
  // The main hand's draw. It stays the camera's and the HUD's idea of "the
  // weapon", and it is now only half of what the hands are doing.
  get hand_slot() { return this.hold[0].slot; }
  set hand_slot(v) {
    const i = v == null ? -1 : v;
    this.hold[0].slot = i;
    this.hold[0].state = i >= 0 ? 'held' : 'free';
    if (i >= 0) {
      this.slots[i].on = 'hand';
      if (this.hold[1].slot === i && this.hold[1].state !== 'grip') { this.hold[1].slot = -1; this.hold[1].state = 'free'; }
    }
  }
  // what the off hand is holding itself — never the main blade, and never a grip
  get off_slot() { return this.hold[1].state === 'held' ? this.hold[1].slot : -1; }
  set off_slot(v) {
    const i = v == null ? -1 : v;
    this.hold[1].slot = i;
    this.hold[1].state = i >= 0 ? 'held' : 'free';
    if (i >= 0) this.slots[i].on = 'hand';
  }

  get slot() { return this.hand_slot >= 0 ? this.slots[this.hand_slot] : null; }
  get weapon() { return this.slot ? WEAPONS[this.slot.id] : UNARMED; }
  get weapon_id() { return this.slot ? this.slot.id : 'empty'; }
  get gripping() { return this.hold[1].state === 'grip'; }

  // Which slot a cut from this hand is made with. A hand holding its own weapon
  // uses it; a hand on the other's weapon, or free, feeds the main line.
  slot_for_hand(i) {
    const h = this.hold[i];
    if (h.state === 'held' && h.slot >= 0) return h.slot;
    return this.hand_slot;
  }

  // HOW HEAVY IT FEELS. Not the mass: the moment of inertia about the hand, which
  // is mass times the square of where that mass actually balances. A 2.6 kg hammer
  // balanced at 0.78 of its length is 25× the heft of a 1.6 kg sword balanced at
  // 0.16, and that ratio is why a hammer is a commitment and a sword is a
  // conversation. Normalised to the Kusanagi and compressed by a fourth root, so
  // the number orders weapons without making the hammer unusable.
  heft_of_weapon(w) {
    if (!w || !w.mass) return 1;
    const inertia = w.mass * Math.pow((w.pob ?? 0.15) * w.reach, 2);
    return Math.pow(inertia / HANDS.heft_ref, 0.25);
  }
  heft_of(slotIdx) { return slotIdx >= 0 ? this.heft_of_weapon(WEAPONS[this.slots[slotIdx].id]) : 1; }

  // How many hands are actually on a weapon: 0, 1 or 2. Never stored — a grip that
  // is not on the steel at the moment of the cut is not a grip.
  hands_on(slotIdx) {
    if (slotIdx == null || slotIdx < 0) return 0;
    let n = 0;
    if (this.hold[0].state === 'held' && this.hold[0].slot === slotIdx) n++;
    if ((this.hold[1].state === 'held' || this.hold[1].state === 'grip') && this.hold[1].slot === slotIdx) n++;
    return n;
  }

  // IS THERE STEEL LEFT BESIDES THIS? Jupiter throws whatever is in his hand —
  // that is his kit — but a fighter who throws everything left has nothing left but
  // the board, and a 9 power shield is not a plan. One steel edge always stays for
  // the clinch; the board stays a board.
  spare_steel(k) {
    return this.slots.some((s, i) => i !== k && !s.spent && !WEAPONS[s.id].shield && !WEAPONS[s.id].wing);
  }

  // The board on the arm. A shield is strapped, not gripped: the hand that carries
  // it can still take a haft, and the arm still takes the front of a blow.
  get strap_slot() {
    const k = this.shield_slot;
    if (k < 0) return -1;
    const w = WEAPONS[this.slots[k].id];
    if (!w || !w.strap) return -1;
    return this.slots[k].on === 'arm' ? k : -1;
  }

  // THE GRIP. The off hand is the power hand: the one that puts weight into a cut.
  // One hand on the haft is not half a weapon, it is a weapon held by the wrong end
  // of the staff.
  //   both hands       1.00 — the guide steers, the driving hand delivers
  //   driving hand      one_hand — a shorter lever, still a cut
  //   steering hand     one_hand × guide_scale — it cannot deliver on its own
  // and a board strapped to the off arm while both hands are on the haft is a third
  // thing: the driving hand works with 3.4 kg on its forearm.
  grip_of(slotIdx) {
    const s = slotIdx == null ? -1 : slotIdx;
    const w = s >= 0 ? WEAPONS[this.slots[s].id] : UNARMED;
    if (!w || !w.two_hand || s < 0) return { power: 1, slow: 1, both: false, hands: s >= 0 ? 1 : 0 };
    const hands = this.hands_on(s);
    if (hands >= 2) {
      if (this.strap_slot >= 0) return { power: HANDS.strap.power, slow: HANDS.strap.slow, both: true, hands: 2, strap: true };
      return { power: 1, slow: 1, both: true, hands: 2 };
    }
    // a head-heavy weapon loses more than a balanced one when the back hand goes
    const one = (w.one_hand ?? HANDS.one_hand)
      * clamp(1 - HANDS.one_heft * (this.heft_of_weapon(w) - 1), 0.55, 1.15);
    const in_power = this.hold[1].state === 'held' && this.hold[1].slot === s;
    return {
      power: in_power ? one : one * HANDS.guide_scale,
      slow: in_power ? 1.04 : 1.14,
      both: false, hands: 1, power_hand: in_power,
    };
  }

  // THE OFF-HAND TAX. A second weapon in the other hand is weight the swing has to
  // carry: it costs the cut its top end, and a heavy one costs it time. One formula
  // over mass and reach. The pairs change; the physics does not.
  off_load() {
    const off = this.off_slot;
    if (off < 0) return 0;
    const w = WEAPONS[this.slots[off].id];
    if (!w) return 0;
    // mass, length, and where that mass sits: a hammer head out at the end of an
    // arm is not the same load as a shield held against the shoulder
    return w.mass * clamp(w.reach / 1.2, 0.5, 1.6) * (0.70 + 0.60 * (w.pob ?? 0.15));
  }
  off_tax(slotIdx) {
    if (slotIdx == null || slotIdx < 0) return 0;
    if (this.hands_on(slotIdx) > 1) return 0;      // both hands on this one
    const off = this.off_slot;
    if (off < 0 || off === slotIdx) return 0;
    return Math.min(HANDS.tax.cap, HANDS.tax.base + HANDS.tax.k * Math.sqrt(this.off_load()));
  }

  // WHERE A WEAPON HANGS. `worn` is the class's own mapping of loadout slot to a
  // point on the body. A class with no mapping wears everything at the hip, which is
  // where a hand naturally rests.
  anchor_of(k) { return this.cls.worn?.[k] || 'hip_r'; }
  anchors() {
    const out = [];
    this.slots.forEach((s, k) => {
      if (WEAPONS[s.id].wing) return;   // a wing is worn, not drawn: no point to reach
      const name = this.anchor_of(k);
      if (!out.includes(name)) out.push(name);
    });
    // THE BODY IS THE RACK AND THE RACK IS THE BODY. The belt's points come
    // first (they are where this chassis wears its steel), and the body's own
    // grapple points — head to foot, both sides, the full table — are on
    // offer on the bare frame and the armed one alike.
    for (const name of body_anchors()) if (!out.includes(name)) out.push(name);
    return out;
  }
  // THE POINT THE HAND GOES TO. Not a list: the direction control points the hand,
  // and the point nearest that direction is the one it reaches. Centred, it goes to
  // the nearest point it can take something from.
  reach_anchor(hand) {
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k));
    const names = [];
    for (const k of cand) {
      const name = this.anchor_of(k);
      if (!names.includes(name)) names.push(name);
    }
    return point_in_direction(hand, names, this.reach_dir || { f: 0, r: 0 });
  }

  // The draws a hand can actually reach: the body minus what is spent, minus what
  // the other hand is holding.
  draw_candidates(hand) {
    const other = 1 - hand;
    const out = [];
    this.slots.forEach((s, k) => {
      if (s.spent) return;
      if (WEAPONS[s.id].wing) return;   // a wing is worn, not drawn
      if (this.hold[other].state === 'held' && this.hold[other].slot === k) return;
      // a bow is loosed by the hand that reads the charge, and that is the main one
      if (hand === 1 && WEAPONS[s.id].type === 'bow') return;
      // and a haft is driven by the front hand: a two-hander drawn into the back
      // hand locks BOTH hands out of the fight (the front one is locked by the
      // haft, the back one by its own blade), which is a deadlock, not a stance
      if (hand === 1 && WEAPONS[s.id].locks_off) return;
      out.push(k);
    });
    return out;
  }
  default_slot(hand) {
    const name = this.reach_anchor(hand);
    if (!name) return -1;
    // one weapon to a point: the place IS the choice
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k) && this.anchor_of(k) === name);
    return cand.length ? cand[0] : -1;
  }
  get nova_ready() {
    const w = this.weapon;
    return !!(w.nova && this.slot && this.slot.joules >= w.nova.cost && this.hands_idle && !this.drawing);
  }
  get hands_idle() { return this.hands.every((h) => h.phase === 'idle'); }

  // WHAT THE STANCE IS WORTH ON A BLOW RIGHT NOW: the command the loop last wrote,
  // with the hands free to carry it. take_hit reads this, the ?chem overlay prints
  // it, and the pinned trial measures against it - one number, one place.
  get stance_guard() { return this.hands_idle && !this.drawing ? (this.want_guard || 0) * 0.30 : 0; }
  // Every limb that can own a line of air: the two hands, plus the wings if the
  // body has them. A wing is not a hand and is never drawn, but it is a line.
  // HOW WHOLE A REGION OF THE COLUMN IS. The spine's five tissue bones map to
  // the chain's three regions (two lumbar, two thoracic, one cervical); the
  // mean integrity is the region's well, and the sim reads it wherever the
  // column's state would matter: the stride, the working reach, the brace.
  spine_well(region) {
    const sp = this.tissue.bones.spine;
    const idx = { lumbar: [0, 1], thoracic: [2, 3], cervical: [4] }[region] || [0, 1, 2, 3, 4];
    let s = 0;
    for (const k of idx) s += sp[k] ? clamp(sp[k].integrity, 0, 1) : 1;
    return s / idx.length;
  }

  get limbs() { return this.wing_line ? this.hands.concat(this.wing_line) : this.hands; }

  // The cloud he carries is one thing with two states. A sword out turns it to
  // storm; a sheath, the naginata or the bow leaves it the sake-mist. It is read
  // off the hand, so it can never be set by a key or left stale by a swap.
  get aura() {
    // Apollo's is the Pythian light, and unlike the others it is not a stance he
    // takes: it is on him whatever is in his hand.
    if (this.cls.aura_id) return this.cls.aura_id;
    // Jupiter's is the spark, and it only exists in an empty hand: steel grounds
    // the charge. Susanoo's is the cloud, in its two states.
    if (this.cls.spark) return this.slot ? 'none' : 'spark';
    if (!this.cls.storm) return 'none';
    const w = this.slot ? WEAPONS[this.slot.id] : null;
    return w && w.storm ? 'storm' : 'mist';
  }

  // ANODOS, THE ASCENT. She is the season: six seeds, one year, and the tier says
  // which seed is open — and it is the bar that says it. Losing health descends the
  // year toward the longest night; healing climbs back up it, so the bank is not only
  // repair, it is a way back into spring. Read off the body like every other aura and
  // never set by a key.
  get seed_tier() { return seed_tier_of(this.hp / (this.hp_max || 100)); }
  get anodos() { return this.aura === 'anodos' ? this.seed_tier : 0; }
  // What her feet are worth this season: the full moon is a longer stride, winter is
  // a shorter one for whoever is standing across from her.
  get move_mul() {
    let m = 1;
    // A RUINED LUMBAR WALKS SHORT. The stride's drive comes off the base of
    // the column; the same well that limits the flexion scales the stride.
    m *= 0.70 + 0.30 * this.spine_well('lumbar');
    // HANDS AND KNEES. A downed body's stride is the crawl.
    if (this.down > this.clock) m *= GROUND.crawl;
    if (this.anodos === 1) m += ANODOS.speed;
    if (this.anodos_foe === 5) m -= ANODOS.slow;
    return Math.max(0.4, m);
  }
  // What her hand is worth: summer lands heavier, and the longest night takes
  // something out of the arm that lands on her.
  get hit_mul() {
    let m = 1;
    if (this.anodos === 3) m += ANODOS.power;
    if (this.anodos_foe === 6) m -= ANODOS.weaken;
    return Math.max(0.2, m);
  }
  // THE ATTACKER'S SIDE OF A STRING. The chain lives on the body carrying it, so a body
  // reads its own count off the other one: no bookkeeping in two places, and a run that
  // has gone stale reads as nothing by itself.
  chain_on(foe) {
    const c = foe && foe.hit_chain;
    if (!c || c.from !== this || !c.hits) return 0;
    return (foe.clock - c.at) <= BRAMBLE.chain_window ? c.hits : 0;
  }

  // The main hand is holding something that wants both hands on it — a polearm or
  // a bow — so the other hand is not a second weapon while it is out. This is a
  // per-weapon flag, not a rule about `two_hand`: the Kusanagi is two-handed and
  // still leaves the left hand free, because the second blade is the whole loadout.
  get off_hand_locked() {
    // A haft or a bow is not held with the second hand free: the back hand is on
    // the shaft, so it is not also a weapon. A sword or a hammer does not lock —
    // it takes the second hand when the hand is free and pays for it when it is not.
    if (this.slot && WEAPONS[this.slot.id].locks_off) return true;
    if (this.off_slot < 0 || this.hand_slot === this.off_slot) return false;
    return !!(WEAPONS[this.slots[this.off_slot].id].locks_off);
  }

  // There is no block. Defence is a cam: an attacking line that owns the air the
  // other line needs. See cam_resolve() in match.js.
  cam_score(h) {
    const tr = TRAITS[h.weapon] || {};
    // a second sword is the extra weapon and the harder cam: Susanoo carries a
    // penalty, Jupiter's board carries a bonus. And a handier weapon owns the
    // inside more easily: the same line, arrived at sooner.
    const heft = this.heft_of_weapon(WEAPONS[h.weapon]);
    return (CAM[h.cut] || 1) * (h.power || 1) * (tr.cam || 1) * (this.cls.cam_mult ?? 1)
      * clamp(1 + HANDS.heft_cam * (1 - heft), 0.90, 1.08);
  }

  // ---------- derived frame -------------------------------------------------
  // THE HIPS, WHICH A LIFTED BODY STILL HAS. A hoverer is not out of the world: the
  // wings take the chest and head above a ground cut, but the legs hang at the height
  // a blade already travels through, and that is what a body underneath him can cut.
  get hip() {
    return V(this.x, this.hip_h - this.crouch + this.lift);
  }
  get chest() {
    const hip = V(this.x, this.hip_h - this.crouch + this.lift);
    // per-class proportions: a tall chassis has a longer torso than a stout one
    const torso = this.body.torso;
    return V(hip.x + Math.sin(this.lean) * torso * this.facing,
             hip.y + Math.cos(this.lean) * torso);
  }
  get head() {
    const c = this.chest;
    const neck = this.body.neck + this.body.head_r;
    return V(c.x + Math.sin(this.lean) * neck * this.facing,
             c.y + Math.cos(this.lean) * neck);
  }
  support() {
    const planted = this.feet.filter((f) => f.planted);
    if (!planted.length) return { lo: this.x - 0.05, hi: this.x + 0.05, any: false };
    const xs = planted.map((f) => f.x);
    const plate = this.body.foot_len / 2;
    return { lo: Math.min(...xs) - plate, hi: Math.max(...xs) + plate, any: true };
  }
  load(f) { return clamp(0.5 + this.weight * f.side * 0.5, 0, 1); }
  com_x() { return this.x + Math.sin(this.lean) * 0.24 * this.facing + this.weight * 0.05; }
  balanced() {
    // the laurel is not a better stance, it is a held one: for its two seconds the
    // body is over its feet even when the feet are still travelling
    if (this.steadied > 0) return true;
    const s = this.support();
    const com = this.com_x();
    return s.any && com > s.lo && com < s.hi;
  }

  // ---------- the sheath ----------------------------------------------------
  // A draw belongs to a HAND, and a hand can be reaching while the other holds
  // steel. `index` null means the hand's natural pick: where it went last, else
  // the first thing this hand's point this hand can reach.
  start_draw(hand = 0, index = null) {
    if (this.drawing || this.sheathe_t > 0) return false;
    if (this.stun > 0 || !this.hands_idle) return false;
    let chosen = index;
    // a policy can name the PLACE, not just a slot: the off hand reaches the point
    // it was told to and takes what hangs there
    if (chosen == null && hand === 1 && this.off_want) {
      const cand = this.draw_candidates(1).filter((k) => this.anchor_of(k) === this.off_want && !this.holstered(k));
      if (cand.length) chosen = cand[0];
    }
    if (chosen == null) chosen = this.default_slot(hand);
    if (chosen < 0) return false;
    const slot = this.slots[chosen];
    if (!slot || slot.spent) return false;
    const w = WEAPONS[slot.id];
    // the drawing hand lets go of whatever it was on; a grip is a hand, so it
    // comes off the other blade as part of the reach
    const other = 1 - hand;
    // IS THIS A DRAW FROM REST? The iai is one motion: an empty hand takes the
    // sheath and the cut is already leaving it. A hand that swaps steel for steel is
    // re-arming mid-fight, not drawing — and a swap must not pay the iai bonus,
    // or the whole loadout becomes a damage engine (8 rewarded draws a match, 12–0 on
    // the Apollo cell).
    const rested = !(this.hold[hand].state === 'held' && this.hold[hand].slot >= 0);
    // a hand that takes its own steel is no longer being told to stay off a haft
    if (hand === 1) this.no_grip = false;
    if (this.hold[other].state === 'grip') { this.hold[other].slot = -1; this.hold[other].state = 'free'; }
    if (this.hold[hand].state === 'held' && this.hold[hand].slot >= 0) {
      this.slots[this.hold[hand].slot].on = 'sheath';
    }
    this.hold[hand].slot = -1;
    this.hold[hand].state = 'free';
    this.charge = 0;
    // THE HAND HAS TO GET THERE. Not a timer: the time is the distance from where
    // the hand hangs to the point the weapon is worn at, over the speed an arm
    // travels. The hip is a short reach; the far shoulder is not.
    const travel = reach_time(hand, this.anchor_of(chosen));
    this.drawing = {
      hand, slot: chosen, t: 0, rested, travel,
      total: w.draw * this.body.draw_speed + travel,
    };
    this.draw_flash = 1;
    return true;
  }

  // THE GRAPPLE IS THE OTHER REACH. A grab is a committed movement of one hand, and
  // it can only close on a body inside the arm. An empty hand can always take hold;
  // a hand full of steel only for the chassis built for it, and it holds worse —
  // the weapon is what the grip costs.
  grapple_hand(hand = 0) {
    if (this.ko || this.stun > 0 || this.drawing || this.sheathe_t > 0 || this.grapple) return false;
    // THE GRAB GATES ON THE FEET'S HONEST SHARE. A grab is a committed
    // movement of one hand, and the commitment is anchored in the stance:
    // a body with no honestly gripping sole has nothing to pull from —
    // the reach would close and the hold would drag the grabber instead.
    // The share is the sole layer's own read (the same windows the
    // stride's throttle prices), not a bookkeeping flag.
    if (this.physique && this.physique.footHold() <= 0) return false;
    const h = this.hold[hand];
    if (!h || !this.hands[hand] || this.hands[hand].phase !== 'idle') return false;
    if (h.state === 'grip') return false;                    // that hand is on a haft
    if (h.state === 'held' && h.slot >= 0) return !!this.cls.grapple_armed;
    return true;                                             // an empty hand is universal
  }
  begin_grapple(hand = 0) {
    if (!this.grapple_hand(hand)) return false;
    const armed = this.hold[hand].state === 'held' && this.hold[hand].slot >= 0;
    this.grapple = {
      hand, phase: 'reach', t: 0, total: GRAPPLE.reach_time,
      armed, push: 0, gain: 0, held: null,
      // WHICH POINT ON THE OTHER BODY. Set when the hand arrives, because the point
      // is on a body that is not this one; the match resolves it.
      anchor: null,
    };
    this.last_ability = 'grapple';
    return true;
  }
  // WHAT A HOLD IS WORTH. Not the steel: the hand. Mass is leverage, a body over
  // its own feet can push, a shaken body cannot, and the direction control is the
  // weight — leaning into the hold adds pressure, leaning away gives it up.
  grapple_score() {
    const armed = this.grapple && this.grapple.armed ? GRAPPLE.armed : 1;
    // THE BRACE IS THE FEET'S HONEST SHARE. "A body over its own feet can
    // push, a shaken body cannot" — and over its own feet is not a
    // geometric test: a sole that honestly slipped is not carrying, and
    // the stance's brace is the share of the planted, asked feet that
    // grip, run from the off-feet floor (a body whose every sole slides
    // braces exactly as much as a body off its feet: its mass arrives,
    // its push does not) up to the full share. The floor is GRAPPLE.brace,
    // David's number, untouched.
    const hold = this.physique ? this.physique.footHold() : 1;
    const brace = this.balanced()
      ? GRAPPLE.brace + (1 - GRAPPLE.brace) * hold
      : GRAPPLE.brace;
    const mass = Math.pow(this.body.mass / BODY.mass, 0.5);
    const push = clamp(this.grapple ? (this.grapple.push || 0) : 0, -1, 1);
    const lean = Math.max(0.2, 1 + GRAPPLE.shift * push);
    const shook = 1 - Math.min(0.35, this.stagger * 0.7);
    // WHERE THE HAND IS. A hip is the base of a body and a shoulder is a handle on
    // its posture; a hand behind it can be turned out of. The point is the hold.
    const lever = this.grapple && this.grapple.anchor ? anchor_of(this.grapple.anchor).lever : 1;
    return GRAPPLE.power * armed * brace * mass * lean * shook * lever;
  }

  // A board already on the arm is worn, not in a hand: there is nothing at that
  // sheath to draw, and a hand that keeps reaching for it never takes a weapon.
  holstered(k) {
    const w = k >= 0 ? WEAPONS[this.slots[k].id] : null;
    return !!(w && w.shield && this.slots[k].on === 'arm');
  }

  // THE DRAW THE POLICY ASKED FOR. A brain names the weapon it wants (a slot), and
  // the hand reaches that point; a player has no such list, only the direction.
  draw_want(hand = 0) {
    const want = this.want_slot;
    if (want == null || want < 0 || want === this.hold[hand].slot) return false;
    if (this.hold[hand].state === 'grip') return false;
    return this.start_draw(hand, want);
  }


  // The steel is out. This is where a two-hander becomes a two-handed weapon: it
  // does not ask, it takes the other hand with it.
  settle_draw() {
    const d = this.drawing;
    this.drawing = null;
    if (!d) return;
    const hand = d.hand;
    const other = 1 - hand;
    const w = WEAPONS[this.slots[d.slot].id];
    this.hold[hand].slot = d.slot;
    this.hold[hand].state = 'held';
    this.slots[d.slot].on = 'hand';
    if (hand === 0) this.want_slot = -1;   // the reach is done; the want is spent
    else this.off_want = null;
    if (w.two_hand) {
      if (this.hold[other].state === 'free') {
        this.hold[other].slot = d.slot;
        this.hold[other].state = 'grip';
      } else if (this.hold[other].state === 'held') {
        const ow = WEAPONS[this.slots[this.hold[other].slot].id];
        // a strapped board does not keep the hand off the haft: the board stays on
        // the arm, the hand takes the shaft, and the swing carries the weight
        if (ow && ow.strap) {
          this.slots[this.hold[other].slot].on = 'arm';
          this.hold[other].slot = d.slot;
          this.hold[other].state = 'grip';
        }
      }
    } else if (this.hold[other].state === 'grip') {
      this.hold[other].slot = -1;
      this.hold[other].state = 'free';
    }
    // the iai window opens only for the draw that started from an empty hand
    this.draw_done_at = d.rested ? this.clock : -99;
  }

  // A free hand goes to the haft, and a hand on a weapon that has left the other
  // hand lets go. This is what keeps the grip honest when a second weapon is
  // sheathed, thrown, or spent — the hands follow the steel, not the other way.
  settle_grip() {
    if (this.drawing || this.sheathe_t > 0) return;
    const s = this.hold[0].slot;
    if (s < 0) return;
    const w = WEAPONS[this.slots[s].id];
    const other = this.hold[1];
    if (other.state === 'grip' && other.slot !== s) { other.slot = -1; other.state = 'free'; }
    // the back hand goes to the haft unless it has been told to stay off it
    if (this.no_grip) return;
    if (!w.two_hand || other.state !== 'free') return;
    // only while both hands are free of a cut: a grip that appears mid-swing would
    // be a second hand arriving from nowhere
    if (!this.hands.every((h) => h.phase === 'idle')) return;
    other.slot = s;
    other.state = 'grip';
  }

  // A HAND CANNOT HOLD A BOARD AND A HAFT. The board goes onto the forearm the
  // moment the front hand takes a weapon that needs both hands — whichever hand took
  // the board first. Without this the board sits in the off hand and guards nothing
  // while both hands are on the haft, which is most of a fight.
  settle_strap() {
    const k = this.shield_slot;
    if (k < 0) return;
    const w = WEAPONS[this.slots[k].id];
    if (!w || !w.strap || this.slots[k].on === 'arm') return;
    const front = this.hold[0], back = this.hold[1];
    if (back.slot !== k || back.state !== 'held') return;
    if (front.state !== 'held' || front.slot < 0) return;
    if (!WEAPONS[this.slots[front.slot].id].two_hand) return;
    this.slots[k].on = 'arm';
    back.slot = -1;
    back.state = 'free';
  }

  // The back hand on a two-handed weapon is a choice, not a rule: this is the
  // choice. Off the haft it stays off while the front hand works alone; asked
  // back, it takes the shaft again. (The back hand's own steel is still E.)
  toggle_grip() {
    if (this.drawing || this.sheathe_t > 0) return false;
    const s = this.hold[0].slot;
    if (s < 0) return false;
    const w = WEAPONS[this.slots[s].id];
    if (!w.two_hand) return false;
    if (this.hold[1].state === 'grip') {
      this.hold[1].slot = -1;
      this.hold[1].state = 'free';
      this.no_grip = true;
      this.last_ability = 'one_handed';
      return true;
    }
    if (this.hold[1].state === 'free' && this.no_grip) {
      this.no_grip = false;
      this.settle_grip();
      this.last_ability = 'two_hands';
      return true;
    }
    return false;
  }

  start_sheathe(hand = 0) {
    if (this.drawing || this.sheathe_t > 0) return false;
    if (this.hold[hand].slot < 0) return false;
    if (this.stun > 0 || !this.hands_idle) return false;
    this.sheathe_hand = hand;
    this.sheathe_slot = this.hold[hand].slot;
    // sheathe_slot is the slot index, not the slot object: the old line read `.id`
    // off a number and threw the moment anything actually put its steel away
    this.sheathe_t = WEAPONS[this.slots[this.sheathe_slot].id].sheathe
      + reach_time(this.sheathe_hand, this.anchor_of(this.sheathe_slot));
    this.charge = 0;
    return true;
  }

  // ---------- the regalia ---------------------------------------------------
  // THE MIRROR. Not a shield and not a block: one held beat that returns whatever
  // finds him, whole, and then it is gone for the rest of the fight.
  raise_mirror() {
    const t = this.trinkets.yata;
    if (!t || t.spent || this.ko || this.stun > 0 || this.reflect > 0) return false;
    this.reflect = STORM.mirror_window;
    this.last_ability = 'mirror';
    return true;
  }

  // THE NECKLACE. Once a match, the cloud leaves the body and goes out across the
  // ring: everyone standing in it is rooted, not stunned. The match resolves the
  // field, because the field is not about him.
  use_magatama() {
    const t = this.trinkets.magatama;
    if (!t || t.spent || this.ko || this.stun > 0) return false;
    t.spent = true;
    this.want_storm = true;
    this.last_ability = 'magatama';
    return true;
  }

  // THE FLINT. Not a shield and not a bolt: the oldest thing the god was ever
  // pictured holding, the stone oaths were sworn on. Struck once and it stays
  // lit until a line lands — that line is a point, and the hand it finds lets go.
  use_silex() {
    const t = this.trinkets.silex;
    if (!t || t.spent || this.ko || this.stun > 0 || this.silex_armed) return false;
    t.spent = true;
    this.silex_armed = true;
    this.last_ability = 'silex';
    return true;
  }

  // THE CROWN. One break, and it is a break in both senses: whatever has hold of
  // the body lets go, and for a moment nothing new can take hold of it. It does
  // not touch the wall — the bramble is her ground, not her state.
  use_crown() {
    const t = this.trinkets.crown;
    if (!t || t.spent || this.ko || this.cc_free > 0) return false;
    t.spent = true;
    this.stun = 0;
    this.stagger = 0;
    this.snare = 0;
    this.cc_free = BRAMBLE.crown_free;
    this.last_ability = 'crown';
    return true;
  }

  // THE LAUREL, STRUNG ON THE LYRE. One regalia, because they were never two
  // separate things: the wreath that kept him steady and the instrument that kept
  // everyone else steady. For two seconds the body is balanced whatever the feet
  // are doing, and a shot loosed in that window is a braced shot.
  use_laurel() {
    const t = this.trinkets.laurel;
    if (!t || t.spent || this.ko || this.stun > 0 || this.steadied > 0) return false;
    t.spent = true;
    this.steadied = PYTHIAN.steady;
    this.last_ability = 'laurel';
    return true;
  }

  // DELPHI. The oracle does not tell him what will happen; it tells him what the
  // next line is. The bind he has called is the bind he wins, whatever the steel
  // says on the day — one bind, and then it is gone.
  use_delphi() {
    const t = this.trinkets.delphi;
    if (!t || t.spent || this.ko || this.stun > 0 || this.foresaw > 0) return false;
    t.spent = true;
    this.foresaw = PYTHIAN.oracle;
    this.last_ability = 'delphi';
    return true;
  }

  // THE WINGBEAT. One downstroke, and the body goes up with it. It costs the
  // wings a beat, so the air has to be taken in rhythm — and a buffet folds them,
  // which is why a wing strike and a climb are not the same movement.
  // A HELD WING IS A PINNED LIMB. A hand taken at the wing's root owns the
  // limb: no beat, no buffet, until the hold lets go — the same law a wrist
  // hold puts on an arm.
  wing_held() {
    const g = this.grappled_by && this.grappled_by.grapple;
    return !!(g && g.phase === 'grip' && g.anchor && ANCHORS[g.anchor] && ANCHORS[g.anchor].wing);
  }

  flap() {
    if (!this.wings || this.ko || this.stun > 0 || this.wing_held()) return false;
    if (this.flap_cd > 0) return false;
    if (this.wing_line && this.wing_line.phase !== 'idle') return false;
    if (this.lift >= WING.peak) { this.lift_vy = 0; this.lift_hold = WING.hold; }
    else this.lift_vy = WING.climb;
    this.flap_cd = WING.beat;
    this.last_ability = 'flap';
    return true;
  }

  // THE WING AS A WEAPON. A buffet is a big unarmed line — the wing is a metre
  // and a half of bone and feather swung by the back — and it needs no hand, so
  // it is what lets him hold a bow with both hands and still answer a body that
  // walks inside it. The wings fold to deliver it: the body drops while they work.
  wing_beat() {
    const h = this.wing_line;
    if (!h || h.phase !== 'idle' || this.ko || this.stun > 0 || this.drawing) return false;
    if (this.wing_held()) return false;   // a wing in someone's hand beats nothing
    if (this.wing_cd > 0) return false;
    h.phase = 'windup'; h.t = 0; h.cut = 'mid'; h.nova = false;
    h.throw = false; h.hasHit = false; h.power = 1; h.slow = 1;
    h.dir = norm(V(this.facing, -0.05));
    this.launch_cut(h);
    this.lift_hold = 0;
    this.lift_vy = -WING.fold;
    this.wing_cd = WING.buffet.windup + WING.buffet.extend + WING.buffet.recover + WING.buffet.tail;
    this.last_ability = 'wing_beat';
    return true;
  }

  // THE PLAGUE ARROW. Stacks to the arrow's own cap and refreshes its clock.
  apply_venom(v) {
    if (!v) return;
    const stacks = this.venom ? Math.min(v.stacks, this.venom.stacks + 1) : 1;
    this.venom = { rate: v.rate, stacks, time: v.time };
  }

  // THE EAGLE. One flight, and it fetches what is lying on the ground: his own
  // steel back to the hook it came off, or somebody else's, which becomes his.
  // The match resolves it, because the ground is not about him.
  use_eagle() {
    const t = this.trinkets.eagle;
    if (!t || t.spent || this.ko || this.stun > 0) return false;
    this.want_eagle = true;
    this.last_ability = 'eagle';
    return true;
  }

  // The bird's landing. A spent hook with this weapon's name on it is his own, and
  // the hook is filled again. Anything else hangs on the body as spolia — which is
  // why throwing first is what pays for a theft.
  take_loose(id) {
    const mine = this.slots.find((s) => s.spent && s.id === id);
    if (mine) { mine.spent = false; mine.joules = WEAPONS[id].joules; mine.on = 'worn'; return 'returned'; }
    if (this.slots.length >= MAX_WORN) return null;
    const w = WEAPONS[id];
    this.slots.push({ id, joules: w.joules, heat: 0, edge: w.edge ?? Infinity, spent: false, on: 'worn', stolen: true });
    return 'stolen';
  }

  // ---------- the third axis -----------------------------------------------
  get rolling() { return !!this.roll; }
  lane_gap(foe) { return Math.abs(this.lane - ((foe && foe.lane) || 0)); }

  start_strafe(dir) {
    if (this.strafe_move || this.roll || this.stun > 0 || this.clock < this.strafe_cd
      || this.ko || this.down > this.clock) return false;
    // no lean means the body steps off its lead foot: out of the line it is already on
    const d = Math.abs(dir || 0) > 0.2 ? Math.sign(dir) : (this.lane > 0.02 ? -1 : 1);
    this.strafe_move = { t: 0, total: STRAFE_STEP.time, dir: d, dist: STRAFE_STEP.dist, travel: 0 };
    this.strafe_cd = this.clock + STRAFE_STEP.time + STRAFE_STEP.cd;
    this.last_ability = 'strafe';
    return true;
  }

  start_roll(a) {
    if (this.roll || this.stun > 0 || this.clock < this.roll_cd
      || this.ko || this.down > this.clock) return false;
    const dir = a && Math.abs(a.x || 0) > 0.1 ? Math.sign(a.x) : this.facing;
    const line = roll_line(this);
    this.roll = { t: 0, total: ROLL.time, dir, dist: line.dist };
    this.roll_cd = this.clock + ROLL.time + ROLL.cd;
    this.roll_travel = 0;
    this.vx = 0;
    this.last_ability = 'roll';
    return true;
  }

  // A THROWN BODY ROLLS OUT OF IT. The movement that sent it lands it in a roll the
  // way a fall does: not a lock to lie in, a floor to travel on. The same roll line
  // as the body's own, with the direction the throw gave it.
  roll_out(dir, arc = 0) {
    // a body already on the floor is on the floor: two throws cannot stack two rolls,
    // and the second would overwrite the first's clock and travel mid-tumble
    if (this.ko || this.roll) return false;
    const line = roll_line(this);
    this.roll = { t: 0, total: ROLL.time, dir: dir || this.facing, dist: line.dist, arc };
    this.roll_travel = 0;
    this.roll_cd = this.clock + ROLL.time + ROLL.cd;
    this.stun = 0;
    this.snare = 0;
    this.stagger = Math.max(this.stagger, 0.10);
    this.vx = 0;
    this.last_ability = 'roll_out';
    return true;
  }

  // ---------- input ---------------------------------------------------------
  command(a) {
    if (this.ko) return;
    this.last_axes = a;   // the channels this frame: the muscle program reads them
    // A flinch does not send a hand back to the sheath. A stun stops NEW commands;
    // a draw already travelling is committed movement and keeps going. Without
    // this, a body being hit on the way in never finished a draw at all: Jupiter
    // spent whole fights empty-handed, stunned, with the hammer still on his body.
    if (this.stun > 0) {
      // THE CROWN IS THE EXCEPTION. A break you cannot press while held is not a
      // break: it is read here, before the body has its commands back.
      if (a.crown) this.use_crown();
      const d = this.drawing;
      if (d) {
        d.t += WORLD.dt;
        if (d.t >= d.total) { this.settle_draw(); this.iai_pending = [null, null]; }
      }
      return;
    }
    const b = this.body;
    // WHERE THE DIRECTION CONTROL IS POINTING. It chooses which point on the body
    // the hand reaches: forward to the hip, back behind you, centred to the nearest.
    // sampled now and read at the press: which way the body happens to be walking
    // after the reach has left does not move the hand
    this.reach_dir = { f: clamp(a.x || 0, -1, 1), r: clamp(a.yaw || 0, -1, 1), u: clamp(a.y || 0, -1, 1) };
    // THE TABLE AS CHOICES: a brain can NAME the point its reach takes — the
    // wing-hold, the waist, whatever the situation wants — and the match
    // honors it when the point is takeable from where the hand is.
    this.want_anchor = typeof a.grab_point === 'string' && ANCHORS[a.grab_point] ? a.grab_point : null;
    // THE BRIDGE IS A COMMAND. The pinned body's brain sets it; the spine
    // driver curls for it; the pin's score reads it.
    this.bridge = clamp(a.bridge || 0, 0, 1);
    // THE GRAPPLE IS PRESSED LIKE A DRAW. One press reaches for the body; a second
    // lets go. Once the hands are on each other the direction control is not a walk,
    // it is weight: push in to load the hold, lean back to resist.
    if (a.grab && !this.grapple) this.begin_grapple(0, a);
    else if (a.grab && this.grapple) { this.grapple = null; this.grappled_by = null; this.last_ability = 'let_go'; }
    if (this.grapple && this.grapple.phase === 'grip') {
      this.grapple.push = clamp((a.x || 0) * this.facing, -1, 1);
      this.weight = clamp(this.weight + this.grapple.push * 1.2 * WORLD.dt, -1, 1);
    }
    // ANODOS ON THE FEET. A season is not a stat sheet: it is a longer or a shorter
    // stride and a faster or a slower shift of weight, and it is the same mobility
    // the gait already derives from the leg.
    const mm = this.move_mul;

    // A SNARE is a root and nothing else: the feet are pinned, the hands are free,
    // and he can still draw, cut, cam and answer from where he stands. A STAGGER is
    // not a lock at all — it is weight that has not caught up, and it costs travel
    // and arm speed without taking the hand away. Neither one is the stun.
    const rooted = this.snare > 0;
    // a side-step is committed: the body is going sideways, not forward
    const sidestep = !!this.strafe_move;
    // a grip owns the feet: the hold is the movement now, and the direction control
    // has already been read as weight above
    const gripped = !!(this.grapple && this.grapple.phase === 'grip');
    const go = rooted || sidestep || gripped ? 0 : a.x;
    const footed = 1 - Math.min(0.55, this.stagger * 0.85);

    // ---- side to side, and the roll ---------------------------------------
    // The stick still owns forward and back. The lane is across the ring: stepping
    // into it is the only thing that puts a body off a committed line.
    const sx = rooted ? 0 : (a.sx || 0);
    if (Math.abs(sx) > 0.2) {
      this.lane = clamp(this.lane + sx * STRAFE_SPEED * mm * WORLD.dt, -1, 1);
      this.still = 0;
    }
    if (!rooted && (a.roll || a.dodge)) this.start_roll(a);
    // lean, then step: the stick says which way, the button commits the hips
    if (!rooted && a.strafe) this.start_strafe(a.sx || a.x);

    // The side-step runs itself, like the roll: the lane is the third axis, and a
    // committed step is the only thing that takes a body out of the air a cut owns.
    if (this.strafe_move) {
      const g = this.strafe_move;
      g.t += WORLD.dt;
      const u = clamp(g.t / g.total, 0, 1);
      // a step is a push off the floor and a slide to rest, not an eased tween
      const want = g.dir * g.dist * (2 * u - u * u);
      this.lane = clamp(this.lane + (want - g.travel), -1, 1);
      g.travel = want;
      this.crouch_cmd = Math.max(this.crouch_cmd || 0, 0.05);
      for (const f of this.feet) f.buck = Math.max(f.buck, 0.04);
      if (g.t >= g.total) this.strafe_move = null;
    }

    // the hip turns first; the knee and ankle releases arrive on nerve time, and
    // the force the chassis can put down comes from the stance leg's strands
    const act = this.tissue.drive(this, a, WORLD.dt);
    this.last_act = act;

    // Asking to lift a foot asks the body to unload it first. Without this the
    // stick could never free the foot it is steering, and you could not walk.
    // The knee is the proximal input: raise the knee and the foot frees. The foot
    // key also works, for muscle memory, but the knee leads the movement.
    const lift_req = rooted ? -1 : (a.lf || a.lk) && this.feet[0].planted ? 0 : (a.rf || a.rk) && this.feet[1].planted ? 1 : -1;
    if (lift_req >= 0 && this.feet[1 - lift_req].planted) {
      const target = this.feet[1 - lift_req].side;
      const dir = Math.sign(target - this.weight) || target;
      this.weight = clamp(this.weight + dir * b.shift_speed * 1.7 * mm * WORLD.dt, -1, 1);
    } else {
      // THE WEIGHT IS NOT THE COMPASS. `a.w` is the body-local weight command — which
      // foot is taking the load — and `go` stays the world direction the body is
      // travelling. They shared a number, so every body that faced −x loaded its
      // weight by walking the wrong way; a keyboard never noticed, a bot did.
      const wc = Number.isFinite(a.w) ? a.w : go;
      const shift = clamp(wc, -1, 1) * b.shift_speed * mm * WORLD.dt;
      this.weight = clamp(this.weight + shift * 1.4, -1, 1);
    }
    // THE CROUCH AND THE LEAN ARE THE PHYSICS' OWN now: a crouch is the knees
    // folding under the body (the muscle program reads the channel below), a
    // lean is the trunk's own pitch over the planted feet. Neither is written
    // by the channel any more; the read-back carries them.
    // THE CHANNEL'S OWN VERBS that still exist: the strafe's crouch hint, the
    // clinch's dropped hips, the dive's fold — each reads as a KNEE command,
    // which is what a crouch is.
    this.crouch_cmd = (a.y < -0.3 ? 0.16 : 0)
      + (((this.grapple && this.grapple.phase === 'grip') || this.grappled_by) ? 0.08 : 0);
    this.lean_cmd = clamp(go, -1, 1) * 0.22 + (a.y > 0.3 ? 0.05 : 0);

    // signature moves: the stance keys together are the input, the edge of the
    // pair arms the next cut
    const mv = (this.cls.moves || []).find((m) => m.keys.every((k) => a[k]));
    if (mv && this.last_move !== mv) {
      if (mv.hover) this.flap();
      else if (mv.wall && this.cls.wall) this.want_wall = true;
      else { this.move = mv; }
      this.last_move = mv;
    }
    if (!mv) this.last_move = null;

    this.knees[0] = lerp(this.knees[0], a.lk ? 1 : 0, 0.32);
    this.knees[1] = lerp(this.knees[1], a.rk ? 1 : 0, 0.32);
    this.elbows[0] = lerp(this.elbows[0], a.le ? 1 : 0, 0.34);
    this.elbows[1] = lerp(this.elbows[1], a.re ? 1 : 0, 0.34);

    // THE STANCE IS THE WALK'S SCHEDULE: a foot lifts when its side is asked and
    // the mass has been shifted onto the other; it plants wherever the leg is.
    // The chassis's travel is NOT here — the stance leg's extension pushes the
    // trunk's own mass, and the friction of the planted sole is what the push
    // works against. The physics owns the travel; this block owns only the
    // schedule and the load.
    let moved = false;
    for (let i = 0; i < 2; i++) {
      const f = this.feet[i];
      const other = this.feet[1 - i];
      const want = !rooted && (i === 0 ? (a.lf || a.lk) : (a.rf || a.rk));
      if (want && f.planted) {
        // the knee has to release before the foot can leave: that command is still
        // travelling down the nerve when the key goes down
        if (other.planted && this.load(f) < 0.30 && act.released[i]) { f.planted = false; f.lift = 0; moved = true; }
        else if (f.buck <= 0) { f.buck = 0.22; this.weight -= f.side * 0.12; }
      }
      if (!f.planted) {
        f.lift = clamp(f.lift + WORLD.dt / b.lift_time, 0, 1);
        // THE GAIT OWNS THE SCHEDULE: while the stride's controller is live
        // the leg-drive fallback must not re-plant an uncommanded lifted
        // foot — measured, the fallback re-planted the swing foot every
        // frame BEFORE physique.step and the gait's swing branch tore it
        // back at every frame's end, so the landing branch's gate
        // (landing && !planted) was false every frame and the plant gate
        // (the okPose check, the capture re-anchor, the plantedAt stamp)
        // measured ZERO executions over whole runs (counters, one-shot
        // log). The gait's own landing branch plants the foot.
        if (!want && !(this.physique && this.physique.gaitOn)) {
          f.planted = true; f.y = 0;
          this.weight = lerp(this.weight, f.side * 0.55, 0.4);
        }
      }
      if (f.buck > 0) f.buck = Math.max(0, f.buck - WORLD.dt);
    }
    if (moved || Math.abs(go) > 0.2) this.still = 0;

    // an airborne foot carries nothing: the mass is on the planted one. Without
    // this the stick could never unload the foot it is steering.
    const air = this.feet.filter((f) => !f.planted);
    if (air.length === 1) {
      const stance = this.feet.find((f) => f.planted);
      if (stance) this.weight = lerp(this.weight, stance.side, 0.30);
    }

    // NO CYCLE. There was a key that walked the weapons in order; it was a menu with
    // one button, and it is gone. A hand takes what is at the point it reaches.
    // the sheath the body was told to reach for, reached for when it can
    if (this.want_slot >= 0 && this.want_slot !== this.hold[0].slot
        && this.hands_idle && !this.drawing) {
      this.start_draw(0, this.want_slot);
    }
    if (a.sheathe) this.start_sheathe(0);
    if (a.mirror) this.raise_mirror();
    if (a.beads) this.use_magatama();
    if (a.silex) this.use_silex();
    if (a.eagle) this.use_eagle();
    if (a.laurel) this.use_laurel();
    if (a.delphi) this.use_delphi();
    if (a.wing) this.wing_beat();
    if (a.crown) this.use_crown();

    if (this.drawing) {
      const d = this.drawing;
      // THE HAND IS STILL TRAVELLING, AND NOTHING TURNS IT. The point was chosen
      // before the reach left, and the arm goes where it was sent. What the press
      // still does is bank an iaijutsu hand's angle — the stick is the cut, and
      // nothing on the body moves while that angle is being chosen.
      if (d.t <= d.travel) {
        if (this.cls.ability.id === 'iai' && (Math.abs(a.x || 0) > 0.2 || Math.abs(a.y || 0) > 0.2)) {
          this.iai_pending[d.hand] = { x: a.x, y: a.y };
        }
      }
      d.t += WORLD.dt;
      if (d.t >= d.total) {
        const hand = d.hand;
        this.settle_draw();
        // the draw was the wind-up: the queued cut lands as the steel clears, on
        // the angle the hand chose while it was travelling, not the one it pressed
        const qi = this.iai_pending[hand] ? hand : this.iai_pending[1 - hand] ? 1 - hand : -1;
        const q = qi >= 0 ? this.iai_pending[qi] : null;
        this.iai_pending = [null, null];
        if (q && this.hold[hand].slot >= 0) {
          const hq = this.hands[qi];
          if (hq.phase === 'idle') {
            // THE DRAW IS THE SAME CUT. `begin_cut` already pays the iai bonus for
            // a cut begun inside 0.20 s of the steel clearing, and this line used to
            // multiply another 1.2 on top of it: 1.62× on a 26-power sword, not the
            // 35% the ability says. One draw, one bonus.
            this.begin_cut(hq, q, qi);
            this.last_ability = 'iai-draw';
          }
        }
      }
    }
    if (this.sheathe_t > 0) {
      this.sheathe_t -= WORLD.dt;
      if (this.sheathe_t <= 0) {
        this.sheathe_t = 0;
        const hand = this.sheathe_hand ?? 0;
        const other = 1 - hand;
        if (this.hold[other].state === 'grip') { this.hold[other].slot = -1; this.hold[other].state = 'free'; }
        if (this.hold[hand].slot >= 0) this.slots[this.hold[hand].slot].on = 'sheath';
        this.hold[hand].slot = -1;
        this.hold[hand].state = 'free';
        this.sheathe_hand = -1;
        this.draw_done_at = -99;
      }
    }
    this.settle_grip();
    this.settle_strap();

    const w = this.weapon;
    if (w.type === 'bow') this.handle_bow(a, w);
    else {
      this.charge = 0;
      if (a.lh) this.press_hand(0, a);
      // F: the back hand off the haft, or back onto it. If there is no haft to
      // leave, it reaches for its own steel instead.
      if (a.off_draw) { if (!this.toggle_grip()) this.press_hand(1, a, { draw: true }); }
      else if (a.rh) this.press_hand(1, a);
    }
  }

  // holding a hand key bends the bow; letting go looses it
  handle_bow(a, w) {
    if (this.drawing || this.sheathe_t > 0) { this.charge = 0; return; }
    const held = a.lh_down || a.rh_down;
    const can = this.slot && this.slot.joules >= w.cut && this.hands_idle;
    if (held && can) {
      this.charge = Math.min(1, this.charge + WORLD.dt / w.charge);
      return;
    }
    if (this.charge > 0.12) this.loose(w);
    this.charge = 0;
  }

  loose(w) {
    const tension = this.charge;
    if (!this.slot || this.slot.joules < w.cut) return;
    this.slot.joules -= w.cut;
    this.slot.heat = Math.min(1, this.slot.heat + 0.18);

    const chest = this.chest;
    const sh = V(chest.x + this.facing * 0.12, chest.y - 0.02);
    const tgt = this.target ? this.target.chest : V(sh.x + this.facing * 3, sh.y);
    const dx = tgt.x - sh.x;
    const dy = (tgt.y + 0.15) - sh.y;
    const speed = w.speed;
    const t = Math.max(0.05, Math.abs(dx) / speed);
    const vx = dx / t;
    const vy = dy / t + 0.5 * 9.81 * t;

    let power = w.power * (0.45 + 0.55 * tension);
    // WHERE THE STEADINESS COMES FROM. The support triangle is a walking rule:
    // on the ground it is the feet, and a shot fired mid-step is half an arrow.
    // In the air it is not the feet at all — the hover is the brace, and it is a
    // better one than the ground: an archer who holds the air shoots truest.
    const flying = this.lift > 0.2;
    const steadied = this.steadied > 0;
    const planted = this.feet.every((f) => f.planted);
    const braced = steadied || flying || (this.balanced() && planted);
    if (braced && this.cls.ability.id === 'volley') power *= 1.35;
    if (!steadied && !flying && !this.balanced() && !planted) power *= 0.5;
    if (flying) power *= 1.1;

    this.pending.push({
      kind: 'arrow', owner: this, x: sh.x, y: sh.y, vx, vy, power,
      weapon: this.slot.id, life: 2.4,
      venom: w.venom || null,   // the plague rides with the point
    });
    this.last_ability = 'loose';
  }

  press_hand(i, a, opts = {}) {
    if (this.elbows[0] > 0.5 && this.elbows[1] > 0.5 && this.try_nova()) return;
    const h = this.hands[i];
    if (h.phase !== 'idle' || this.drawing || this.sheathe_t > 0) return;
    // a haft or a bow is held by this hand too: it is not also a weapon
    if (i === 1 && this.off_hand_locked) return;
    const held = this.hold[i];

    // The back hand is on the main weapon. A cut press is a cut — the driving hand
    // delivers it, which is the whole reason it is on the haft. Letting go for its
    // own steel is a separate reach (F), because a hand cannot do both at once.
    if (held.state === 'grip') {
      if (opts.draw) {
        this.iai_pending[i] = { x: a.x, y: a.y };
        if (this.start_draw(i)) return;
        this.iai_pending[i] = null;
      }
      this.begin_cut(h, a, i);
      return;
    }

    // Nothing in this hand: reaching for the body IS the move. The cut is banked
    // and lands as the steel clears — the draw is the attack. With nothing left to
    // draw, the hand itself is the weapon: the empty grip is a real line, on the
    // same cam rules as steel, which is what two fighters with empty hands box with.
    if (held.slot < 0) {
      if (this.draw_candidates(i).length) {
        this.iai_pending[i] = { x: a.x, y: a.y };
        this.start_draw(i);
        return;
      }
      this.begin_cut(h, a, i);
      return;
    }

    // the shoulder starts the swing at once, but the steel does not move until the
    // elbow and wrist have released, one conduction time behind each
    const k = this.slot_for_hand(i);
    const kw = k >= 0 ? WEAPONS[this.slots[k].id] : null;
    // A pilum is made to leave the hand. Jupiter throws whatever is in the front
    // hand — the hammer, the longsword, the gladius — and the board is the one
    // thing that stays, because a shield in the air is not a shield.
    const hurl = kw && (kw.type === 'throw'
      || (this.cls.can_throw && kw.type === 'blade' && !kw.shield && k === this.hand_slot
          && this.spare_steel(k)));
    if (hurl) this.begin_throw(h, i);
    else this.begin_cut(h, a, i);
    h.chain = this.tissue.arm_chain(i, this.clock);
  }

  // ---------- the finisher --------------------------------------------------
  try_nova() {
    const w = this.weapon;
    if (!w.nova || !this.slot) return false;
    if (this.drawing || this.sheathe_t > 0 || !this.hands_idle) return false;
    if (this.slot.joules < w.nova.cost) return false;
    if (!this.balanced()) {
      this.stagger = Math.max(this.stagger, 0.28);
      this.last_ability = 'nova-refused';
      return true;
    }
    this.slot.joules -= w.nova.cost;
    this.slot.heat = Math.min(1, this.slot.heat + 0.6);
    const h = this.hands[1];
    h.phase = 'windup'; h.t = 0; h.cut = 'mid'; h.nova = true; h.hasHit = false;
    h.power = 1; h.slow = 1; h.aim = { x: 1, y: 0 };
    h.dir = norm(V(this.facing * 1.0, 0.10));
    h.weapon = this.slot.id; h.slot = this.hand_slot;
    this.launch_cut(h);
    this.nova_flash = 1;
    this.last_ability = 'nova';
    return true;
  }

  cut_for(a, elbow_held, knee_held) {
    if (elbow_held) return 'thrust';
    if (knee_held) return 'overhead';
    if (a.y < -0.35) return 'low';
    if (a.y > 0.35) return 'rising';
    if (a.x < -0.35) return 'overhead';
    return 'mid';
  }

  begin_throw(h, i) {
    const w = this.weapon;
    if (!this.slot || this.slot.joules < w.cut) return;
    h.phase = 'windup'; h.t = 0; h.cut = 'thrust'; h.throw = true; h.nova = false; h.hasHit = false;
    h.power = 1; h.slow = 1; h.weapon = this.weapon_id; h.slot = this.hand_slot;
    h.dir = norm(V(this.facing, -0.15));
    this.launch_cut(h);
  }

  release_throw(h) {
    const w = WEAPONS[h.weapon];
    const chest = this.chest;
    const sh = V(chest.x + this.facing * 0.1, chest.y + 0.04);
    const tgt = this.target ? this.target.chest : V(sh.x + this.facing * 3, sh.y);
    const dx = tgt.x - sh.x;
    const dy = (tgt.y + 0.1) - sh.y;
    // what leaves the hand: a pilum carries its own numbers, anything else is a
    // mass an arm let go of
    const out = throw_line(w);
    const t = Math.max(0.06, Math.abs(dx) / out.speed);
    this.pending.push({
      kind: out.kind, owner: this, x: sh.x, y: sh.y,
      vx: dx / t, vy: dy / t + 0.5 * 9.81 * t, power: out.power,
      weapon: h.weapon, life: 2.6,
    });
    const slot = this.slots[h.slot];
    if (slot) { slot.spent = true; slot.joules = 0; slot.on = 'loose'; }
    this.last_ability = 'throw';
  }

  begin_cut(h, a, i) {
    // A BARE BODY DOES NOT STRIKE. The bare fight (Match bare) is holds and
    // throws: the empty grip's boxing line is real and stays for every other
    // mode, but here the fists out-damage the throw three to one and break
    // every hold they land on, so the mode reads them out on purpose.
    // THE ANSWER IS NOT THE FIST. The bare gate reads the empty grip's
    // boxing out of the bare fight (the fists out-damaged the throws three
    // to one), but the combat thesis does not turn off with the belt: there
    // is no block, defence is a cam, and a bare body facing a limb that
    // strikes — the wing — must be able to answer the line that is hitting
    // it. The reflex's counter presses the answer; nothing else gets past
    // this gate, so bare is still holds and throws with no free boxing.
    // A BODY ON THE FLOOR STRIKES AT NOTHING: the swing needs the stance the
    // floor does not give.
    if (this.down > this.clock) return false;
    if (this.drawing || this.sheathe_t > 0) return;
    // which slot this hand is actually cutting with: its own drawn weapon, or the
    // main line it is feeding. A body with nothing left leaves the hand itself as
    // the weapon.
    const slotIdx = this.slot_for_hand(i);
    const slot = slotIdx >= 0 ? this.slots[slotIdx] : null;
    // an empty hand is still a line. Jupiter's carries the charge with it, which
    // is the only length he has until something leaves his hand.
    const wid = slot ? slot.id : (this.cls.spark ? 'spark' : 'empty');
    const w = slot ? WEAPONS[slot.id] : (WEAPONS[wid] || UNARMED);
    const elbow_held = this.elbows[i] > 0.5;
    const knee_held = this.knees[0] > 0.5 || this.knees[1] > 0.5;
    let cut_id = this.cut_for(a, elbow_held, knee_held);

    let glass_mult = 1;
    if (slot && slot.edge !== Infinity && slot.edge <= 0) { cut_id = 'thrust'; glass_mult = 0.65; }
    else if (slot && w.bonus) glass_mult = w.bonus;
    const cut = CUTS[cut_id];

    const loaded = this.balanced();
    const hungry = slot ? slot.joules < w.cut : wid === 'empty';
    let power = (loaded ? 1 : 0.42) * (hungry ? 0.45 : 1) * (1 - this.crouch * 0.6) * glass_mult;
    let slow = (loaded ? 1 : 1.45) * (hungry ? 1.35 : 1);
    // THE GRIP: how many hands are on this weapon right now, and which of them is
    // the power hand. Then THE SECOND WEAPON: the weight in the other hand is
    // weight this swing is carrying. Neither is a rule about who is holding what;
    // both are numbers read off the hands at the moment the cut starts.
    const grip = this.grip_of(slotIdx);
    power *= grip.power;
    slow *= grip.slow;
    if (grip.strap) this.last_ability = 'strapped';
    else if (w.two_hand && grip.hands === 1) this.last_ability = 'one_handed';
    const tax = this.off_tax(slotIdx);
    if (tax > 0) {
      power *= 1 - tax;
      slow *= 1 + tax * HANDS.tax.slow;
      this.last_ability = 'off_hand_tax';
    }
    // THE LEAD AND THE REAR. Steel in both hands: the front hand is braced and
    // hits through structure, the back hand is loose and quick. Only when each
    // hand has its own weapon — on one weapon, both hands are on one lever.
    if (this.hold[0].state === 'held' && this.hold[1].state === 'held') {
      const hand = i === 0 ? HANDS.lead : HANDS.off;
      power *= hand.power;
      slow *= hand.slow;
    }
    // a body that has not caught its weight cannot whip the steel: the stagger
    // costs the arm time, not the hand its use
    if (this.stagger > 0) slow *= 1 + Math.min(0.4, this.stagger * 0.6);

    if (this.cls.ability.id === 'iai' && this.clock - this.draw_done_at < 0.20) {
      power *= 1.35;
      slow *= 0.72;
      this.iai_flash = 1;
      this.last_ability = 'iai';
    }

    // a won cam is a reversal: the same movement that defended answers the cut
    if (this.reversal > 0) {
      power *= CAM.reversal_power;
      slow *= CAM.reversal_speed;
      this.reversal = 0;
      this.last_ability = 'reversal';
    }

    const tr = TRAITS[wid] || {};
    if (tr.power) power *= tr.power;
    // a named move is a stance plus a cut: asking for it changes what the cut is
    const mv = this.move;
    if (mv) { power *= mv.power || 1; this.last_ability = mv.id; this.move = null; }
    if (tr.slow) slow *= tr.slow;
    if (slot && !hungry) slot.joules -= w.cut * (tr.cost ?? 1);
    if (slot && slot.edge !== Infinity && cut_id !== 'thrust') slot.edge -= 1;

    h.phase = 'windup';
    h.t = 0; h.cut = cut_id; h.nova = false; h.throw = false; h.hasHit = false;
    h.power = power; h.slow = slow;
    // THE HAND'S OWN LINE. A pad's channels carry a per-hand aim — each hand's
    // line comes off its own column (docs/CONTROLS.md §4, §10) — and a keyboard
    // or a brain drives both hands on the body's one plane, which is what the
    // fallback reads.
    const own = a.aim && a.aim[i];
    h.aim = own
      ? { x: clamp(own.x, -1, 1), y: clamp(own.y, -1, 1) }
      : { x: clamp(a.x, -1, 1), y: clamp(a.y, -1, 1) };
    h.elbow = elbow_held ? 1 : 0;
    h.weapon = wid;
    h.slot = slotIdx;
    h.move = mv ? mv.id : null;

    let aim = V(h.aim.x || 0.55, h.aim.y * 0.85);
    if (cut_id === 'overhead') aim = V(0.92, 0.30);
    if (cut_id === 'low') aim = V(0.9, -0.75);
    if (cut_id === 'rising') aim = V(0.85, 0.75);
    if (cut_id === 'thrust') aim = V(1, 0.04);
    h.dir = norm(V(aim.x * this.facing, aim.y));
    // Skate-style: the stick is the rotation of the cut, not a menu of four
    const spin = clamp(h.aim.x, -1, 1) * 0.5 + clamp(h.aim.y, -1, 1) * 0.3;
    if (Math.abs(spin) > 0.01) {
      const ang = Math.atan2(h.dir.y, h.dir.x) + spin;
      h.dir = V(Math.cos(ang), Math.sin(ang));
      h.spin = +spin.toFixed(2);
    }
    this.launch_cut(h);

    this.vx += (cut.power > 1.15 ? 1.15 : 0.62) * this.facing * (hungry ? 0.5 : 1);
    if (!loaded) this.stagger = Math.max(this.stagger, 0.16);
  }

  // ---------- simulation ----------------------------------------------------
  update(a, target = null) {
    if (target) this.target = target;
    this.clock += WORLD.dt;
    this.idle_t += WORLD.dt;
    this.flap_cd = Math.max(0, this.flap_cd - WORLD.dt);
    this.wing_cd = Math.max(0, this.wing_cd - WORLD.dt);
    // a guard nobody is asking for is put down inside two tenths of a second
    this.want_guard = Math.max(0, this.want_guard - WORLD.dt * 6);
    // THE WINGBEAT. A downstroke carries him up; at the top of the stroke the
    // Pythian light hangs him there — long enough to bend a bow and loose — and
    // then the air lets go of him slowly, or he beats again. Nothing here is a
    // jump: the height is bought by the stroke and held by the aura.
    if (this.wings) {
      if (this.lift < WING.peak && this.lift_vy > 0) {
        this.lift = Math.min(WING.peak, this.lift + this.lift_vy * WORLD.dt);
        if (this.lift >= WING.peak) { this.lift_vy = 0; this.lift_hold = WING.hold; }
      } else if (this.lift_hold > 0 && this.lift_vy >= 0) {
        this.lift_hold = Math.max(0, this.lift_hold - WORLD.dt);
        this.lift = WING.peak;
      } else {
        const down = this.lift_vy < 0 ? -this.lift_vy : WING.sink;
        this.lift = Math.max(0, this.lift - down * WORLD.dt);
        if (this.lift <= 0) this.lift_vy = 0;
      }
    } else this.lift = 0;
    if (this.lift > 0.15) this.balance_out = 0;

    // THE PLAGUE. A struck body keeps paying after the point is out.
    if (this.venom) {
      this.venom.time -= WORLD.dt;
      this.tissue.damage(this.venom.rate * this.venom.stacks * WORLD.dt);
      if (this.venom.time <= 0) this.venom = null;
    }

    this.hp = this.tissue.hp();
    if (this.hp <= 0) { this.hp = 0; this.ko = true; this.stun = 999; }
    if (this.ko) { this.parts = this.measure(); return; }
    if (this.stun > 0) this.stun -= WORLD.dt;
    if (this.stagger > 0) this.stagger -= WORLD.dt;
    if (this.snare > 0) this.snare -= WORLD.dt;
    if (this.reflect > 0) this.reflect -= WORLD.dt;
    if (this.cc_free > 0) this.cc_free -= WORLD.dt;
    if (this.steadied > 0) this.steadied -= WORLD.dt;
    if (this.foresaw > 0) this.foresaw -= WORLD.dt;
    this.still += WORLD.dt;
    this.flash = Math.max(0, this.flash - WORLD.dt * 3.2);
    this.reversal = Math.max(0, this.reversal - WORLD.dt);
    this.cammed = Math.max(0, this.cammed - WORLD.dt * 2.6);
    this.draw_flash = Math.max(0, this.draw_flash - WORLD.dt * 2.2);
    this.iai_flash = Math.max(0, this.iai_flash - WORLD.dt * 2.2);
    this.nova_flash = Math.max(0, this.nova_flash - WORLD.dt * 1.6);
    this.blocked_flash = Math.max(0, this.blocked_flash - WORLD.dt * 2.4);

    // The roll runs itself: the body is already under the cut, not steering. The
    // launch is a real impulse into the trunk's mass — the trunk carries the
    // speed, the tumble is the trunk's own rotation, and the floor brings it
    // to rest — so the body cannot be steered mid-roll.
    if (this.roll && !this.roll_pushed) {
      this.roll_pushed = true;
      const line = roll_line(this);
      this.physique.launch(line.speed * this.roll.dir, ROLL.spin * this.roll.dir);
    }
    if (!this.roll) this.roll_pushed = false;
    // the roll's own clock: the tumble is physics; the window is David's
    if (this.roll) {
      const r = this.roll;
      r.t += WORLD.dt;
      if (r.t >= r.total) {
        this.roll = null;
        this.roll_travel = 0;
        this.stagger = Math.max(this.stagger, 0.10);
      }
    }
    // A hooked blade does not let go. The pull is a real force into the trunk's
    // mass: the body is dragged by the steel, momentum and all, and the floor's
    // friction owns the rest.
    if (this.drag) {
      const g = this.drag;
      g.t += WORLD.dt;
      const u = clamp(g.t / g.total, 0, 1);
      const rate = g.dist / g.total * (1 - u * 0.55);
      this.physique.launch(g.dir * rate * WORLD.dt, 0);
      this.stagger = Math.max(this.stagger, 0.14);
      if (g.t >= g.total) this.drag = null;
    }
    if (this.driven) { if (!this.roll) this.command(a); } else this.dummy();

    // THE BODY IS MATTER. The channels have spoken; the muscles load the
    // joints, the solver answers, and the read-back is the state the whole
    // sim reads (f.x, the lean, the chain's own angles, the feet on the floor).
    this.physique.step(WORLD.dt);

    // THE RAYSTRIDE. Off the ground he does not stop: the Pythian light carries
    // him along his sight — a glide, the air the support. Ground him and it is gone.
    if (this.lift > 0.2 && this.cls.aura_id === 'pythian') {
      this.physique.launch(this.facing * PYTHIAN.drift * WORLD.dt, 0);
    }

    for (let i = 0; i < this.slots.length; i++) {
      const s = this.slots[i];
      const w = WEAPONS[s.id];
      if (i === this.hand_slot) { s.heat = Math.max(0, s.heat - WORLD.dt * 0.06); continue; }
      if (s.spent) continue;
      if (s.heat > 0.02) {
        s.joules = Math.min(w.joules, s.joules + w.joules * 0.30 * WORLD.dt * s.heat);
        s.heat = Math.max(0, s.heat - WORLD.dt * 0.35);
      }
    }

    // A stepping body has momentum, not a balance problem: the fall check is for a
    // body that is trying to stand on a stance it has left.
    if (this.planted_count() < 2) this.balance_out = 0;
    else if (this.balanced()) this.balance_out = Math.max(0, this.balance_out - WORLD.dt * 2);
    else {
      this.balance_out += WORLD.dt;
      if (this.balance_out > this.body.balance_falloff) {
        this.stagger = 0.34;
        this.balance_out = 0;
        this.weight *= 0.5;
        this.hp = this.tissue.damage(1.2, { part: 'legs', side: 0 });
      }
    }

    // THE FALLEN BODY OWNS THE FLOOR. The down state fired only from the
    // throw's slam: a body felled by its own walk's fold, a blow's knock,
    // or a snare never entered it - it lay in the shared contact solve
    // wedged past every standing pose (measured, a bout's pair frozen at
    // |pitch| ~ 58 rad for 12+ s, the round burning to its cap with
    // nothing in it, the choreography waiting on a state that never came)
    // while the floor machinery the design already owns - the crawl, the
    // get-up, the pins - sat unused. The body's own pose is the trigger:
    // a trunk past the gait's own upright gate (1.1 rad, the stride's own
    // definition of "no longer standable") held for a fall's own settle
    // puts the body DOWN on the same floor window the slam uses. A
    // stride's lean never holds that long past that angle: the gait's
    // own gate would have locked the stride out first, and a recovering
    // stumble dips back under the angle and resets the settle.
    // (new: the down state reads the body's own pose; old->new: the
    // down state's only writer the slam -> the slam OR the body's own
    // fallen pose, settled 0.25 s past the upright gate's 1.1 rad.)
    {
      const pitch = Math.abs(this.physique.root.a - Math.PI / 2);
      // THE RISE OWNS THE FALL GATE WHILE IT RUNS. A body's get-up sweeps
      // its trunk through exactly the angles the fall detector watches, so
      // the detector standing over the rise re-downed every attempt 0.25 s
      // in (measured, the prone loop: down 1.8 s, rise begins, fall_out
      // hits 0.25, down again, forever). The detector stands down while
      // the physique's rise is in progress and re-arms when the rise gives
      // up (the rise's own three-second window closes it).
      // (old->new: the fall detector reads the pitch alone -> the pitch
      // while the get-up is not running.)
      if (pitch > 1.1 && !(this.physique.rising && !(this.down > this.clock))) this.fall_out = (this.fall_out ?? 0) + WORLD.dt;
      else this.fall_out = 0;
      if (this.fall_out > 0.25 && !(this.down > this.clock) && !this.ko) {
        this.down = this.clock + GROUND.down_time;
        this.fall_out = 0;
        this.stagger = Math.max(this.stagger, 0.18);
      }
    }

    // THE GET-UP'S OWN HANDS. The crawl pose's push cycle runs through the
    // hands' own phase machinery: on each push window a palm at idle takes
    // its windup, and the machinery's own timers carry it through extend
    // and recover - the hands' commitment during a downed body's get-up is
    // the hand machinery's own reading of real work, not a side channel.
    // THE REFRESH LAUNCHES THE SWING. The reflex used to set the windup bare
    // (no launch_cut): the hand ran the scheduled law with no swing state,
    // the joint limit's stop and the cam's bind had no law to live on, and a
    // cam that met a rising body's steel bound a hand the bind could not
    // hold (measured, every bound hand in live bouts read swing false -
    // the cam's stop was bookkeeping on exactly the hands the fights put
    // in the air). The reflex's cut is a real cut: it launches.
    if ((this.physique.rising || (this.down > this.clock && !this.ko))) {
      const cyc = (this.physique.riseT ?? 0) % 1.4;
      if (cyc >= 0.5) {
        for (const h of this.hands) {
          if (h.phase === 'idle') {
            h.phase = 'windup'; h.t = 0; h.cut = 'mid'; h.nova = false;
            h.hasHit = false; h.power = 1; h.slow = 1;
            h.dir = norm(V(this.facing, -0.05));
            this.launch_cut(h);
          }
        }
      }
    }

    for (const h of this.limbs) this.advance_cut(h);
    this.parts = this.measure();
  }

  dummy() {
    // a dummy body's state is the physique's own — no lean, no crouch, no weight
    // are written here any more: the matter answers, the channels are silent.
  }

  planted_count() { return this.feet.filter((f) => f.planted).length; }

  hand_sh() {
    const c = this.chest;
    return V(c.x + this.facing * 0.12, c.y - 0.05);
  }

  // THE SWING IS MASS, NOT A CLOCK (docs/CONTROLS.md §10: "the cut is scheduled,
  // not emergent — that is the next real piece of work"). From the launch the tip
  // is a mass on the arm: the windup is a muscle pull that loads it onto the coil
  // and arrives at rest, the strike is a constant drive that covers the coil-to-
  // full pull and arrives moving, the recovery is the pull home to the guard.
  // Every phase boundary is the motion completing, not a timer expiring — and
  // every force constant here is CALIBRATED, not replaced: windup_time(h, w) and
  // the weapon's extend/recover are David's, and at a nominal body the physical
  // swing covers each phase in exactly his duration. h.slow (hungry, stagger, the
  // grip tax, the off hand) runs the whole integration in slowed time, which is
  // his own modulation channel and nothing new.
  launch_cut(h) {
    const sh = this.hand_sh();
    const w = WEAPONS[h.weapon] || UNARMED;
    const t = h.nova && w.nova ? w.nova : w;
    const cal = h.swing_cal = {
      tw: windup_time(h, w),
      te: Math.max(t.extend, 0.001),
      tr: Math.max(t.recover, 0.001),
      // the swing's radial state lives in unscaled command-reach units; the
      // articulated chain's live reach_scale is the transmission to the world
      reach: this.tip_reach(h) / (h.reach_scale ?? 1),
    };
    // the swing starts where the hand actually hangs — the guard the render was
    // drawing the frame before — so a cut begins with an arm in motion, not a snap
    const guard = norm(V(this.facing * 0.7, 0.34));
    const r0 = Math.min(cal.reach * (h.reach_scale ?? 1) * 0.46, 0.62) / (h.reach_scale ?? 1);
    h.swing = { x: guard.x * r0, y: guard.y * r0, vx: 0, vy: 0 };
    h.prev_tip = V(sh.x + h.swing.x, sh.y + h.swing.y);
  }

  tip_reach(h) {
    const w = WEAPONS[h.weapon] || UNARMED;
    const cut = CUTS[h.cut] || CUTS.mid;
    // A ROUNDED THORACIC REACHES SHORT. The arm's working reach hangs off the
    // chest the spine holds up; the well that curls the render shortens the
    // line the steel actually owns.
    return (h.nova ? w.nova.reach : w.reach) * cut.reach * (h.reach_scale ?? 1)
      * (0.85 + 0.15 * this.spine_well('thoracic'));
  }

  advance_cut(h) {
    if (h.phase === 'idle') return;
    h.prev_tip = this.tip_now(h);
    const w = WEAPONS[h.weapon] || UNARMED;
    const t = h.nova ? w.nova : w;
    const s = h.slow || 1;
    h.t += WORLD.dt / s;

    const idle_enter = (was_nova, was_throw) => {
      h.phase = 'idle'; h.t = 0; h.cut = null; h.nova = false; h.throw = false; h.hasHit = false;
      h.swing = null; h.swing_cal = null; h.bound = null; h.bound_r = null;
      if (was_nova) {
        this.stun = Math.max(this.stun, 0.55);
        this.stagger = Math.max(this.stagger, 0.5);
      }
      if (was_throw) {
        // the steel left the body: the hand that threw it is empty, and so is any
        // hand that was on the same weapon
        const k = h.slot;
        for (const hd of this.hold) if (hd.slot === k) { hd.slot = -1; hd.state = 'free'; }
        if (k >= 0) this.slots[k].on = 'spent';
      }
    };

    // A hand a test or a trinket moved by hand has no swing on it: the scheduled
    // law still runs for it, exactly as it always did.
    const cal = h.swing_cal;
    if (!cal) {
      if (h.phase === 'windup' && h.t >= windup_time(h, w)) {
        if (h.throw) this.release_throw(h);
        h.phase = 'extend'; h.t = 0;
      } else if (h.phase === 'extend' && h.t >= t.extend) { h.phase = 'recover'; h.t = 0; }
      else if (h.phase === 'recover' && h.t >= t.recover) idle_enter(h.nova, h.throw);
      return;
    }

    // ---- the physical swing ------------------------------------------------
    // Work in the shoulder's frame, along the cut's line. The radial state is the
    // tip's distance out the line; the lateral residue is what the windup servo
    // has not yet cleaned up, damped but never snapped.
    const sw = h.swing;
    const dir = norm(h.arm_dir || (h.dir && (h.dir.x || h.dir.y) ? h.dir : V(this.facing, 0)));
    const reach = cal.reach;
    const hstep = WORLD.dt / s;

    // force constants, calibrated to David's durations at a nominal body
    const om_w = 4.5 / cal.tw;                 // the coil pull settles on windup_time
    const om_r = 4.5 / cal.tr;                 // the pull home settles on recover
    h.pt = (h.pt || 0) + hstep;                // time inside the current phase

    const sub = Math.max(1, Math.ceil(Math.max(om_w, om_r) * hstep / 0.25));
    const dt = hstep / sub;
    for (let k = 0; k < sub; k++) {
      const r = sw.x * dir.x + sw.y * dir.y;
      const lat = sw.x * -dir.y + sw.y * dir.x;
      const vr = sw.vx * dir.x + sw.vy * dir.y;
      const vl = sw.vx * -dir.y + sw.vy * dir.x;
      let ax, ay;
      if (h.phase === 'windup') {
        // pull back onto the cock and LOAD it: the hand comes to rest a hand's
        // depth out from the shoulder — where the old schedule's extension began
        // — and the strike leaves from there
        const ar = om_w * om_w * (0.18 * reach - r) - 2 * om_w * vr;
        const al = -om_w * om_w * lat - 2 * om_w * vl;
        ax = ar * dir.x + al * -dir.y;
        ay = ar * dir.y + al * dir.x;
      } else if (h.phase === 'extend') {
        // the drive: the muscles ramp to cruise over the first quarter of the
        // extension and hold it — the blade crosses at nearly the speed the old
        // schedule implied and arrives at the joint's limit still moving
        const ramp = cal.ramp || 0.25 * cal.te;
        const vc = cal.vc ?? (1.35 * reach) / (cal.te * 0.875);
        const ar = vr < vc ? Math.min(vc / ramp, (vc - vr) / dt) : 0;
        const al = -20 * vl;
        ax = ar * dir.x + al * -dir.y;
        ay = ar * dir.y + al * dir.x;
      } else {
        // the recovery pulls the hand home to the guard, momentum and all — a
        // plain two-dimensional pull, because the guard is not on the cut's line
        const guard = norm(V(this.facing * 0.7, 0.34));
        const gr = Math.min(reach * 0.46, 0.62);
        ax = om_r * om_r * (guard.x * gr - sw.x) - 2 * om_r * sw.vx;
        ay = om_r * om_r * (guard.y * gr - sw.y) - 2 * om_r * sw.vy;
      }
      sw.vx += ax * dt; sw.vy += ay * dt;
      sw.x += sw.vx * dt; sw.y += sw.vy * dt;
      const rr = sw.x * dir.x + sw.y * dir.y;
      // THE JOINT HAS A LIMIT. The arm does not swing through its own extension:
      // when the line runs out the elbow locks, the radial motion stops dead, and
      // whatever was still carrying the tip turns into the recovery.
      // THE BIND OUTRANKS THE LIMIT AT THE EDGE. A blade whose steel met another
      // at the arm's own end holds the contact PAST the joint's edge — the joint
      // sits at its limit, the steel leans on the bind — and the limit's retract
      // would walk the winner's steel off the contact it had just won (the cam's
      // stop has to live through the joint limit, not die on it): while the bind
      // is live the limit's ceiling is the bind's own radius.
      const rrCeiling = (h.bound && h.bound_r != null) ? Math.max(reach, h.bound_r) : reach;
      if (h.phase === 'extend' && rr >= rrCeiling) {
        const over = rr - rrCeiling;
        sw.x -= dir.x * over; sw.y -= dir.y * over;
        const vr2 = sw.vx * dir.x + sw.vy * dir.y;
        sw.vx -= dir.x * vr2; sw.vy -= dir.y * vr2;
        break;
      }
      if (h.phase === 'windup' && rr < 0.18 * reach) {
        const over = 0.18 * reach - rr;
        sw.x += dir.x * over; sw.y += dir.y * over;
        const vr2 = sw.vx * dir.x + sw.vy * dir.y;
        sw.vx -= dir.x * vr2; sw.vy -= dir.y * vr2;
      }
      // THE BIND IS A CONTACT. A blade that met steel is held on the point
      // where the steel met — the same law the joint limit applies at the
      // arm's own end — for as long as the bind is live (the reversal
      // window): the cut cannot drive through the steel that stopped it,
      // and the momentum turns into the bind instead of through it. The
      // contact radius is read the first frame the bound hand is driven;
      // the radial speed past it dies on the spot.
      if (h.bound && h.swing) {
        if (this.clock > h.bound) { h.bound = null; h.bound_r = null; }
        else {
          if (h.bound_r == null) h.bound_r = rr;
          if (rr > h.bound_r) {
            const over = rr - h.bound_r;
            sw.x -= dir.x * over; sw.y -= dir.y * over;
            const vr3 = sw.vx * dir.x + sw.vy * dir.y;
            if (vr3 > 0) { sw.vx -= dir.x * vr3; sw.vy -= dir.y * vr3; }
          }
        }
      }
    }

    // THE TIMETABLE IS THE CLOCK, NOT THE CHOREOGRAPHY. David's durations are
    // the schedule each phase may not overrun, and the motion completes the
    // phase when the mass actually arrives: the coil reached and quiet ends
    // the windup, the hand home ends the recovery — the old code ran every
    // phase on its timer alone and snapped the hand to idle wherever the
    // mass happened to be. The calibrated forces already cover each phase in
    // about the schedule's time, so the settle lands just inside it; a phase
    // that started from an arm already in motion honestly finishes early,
    // and the floors keep a phase from ending before half its schedule on a
    // pathological start.
    const r = sw.x * dir.x + sw.y * dir.y;
    const vr_end = sw.vx * dir.x + sw.vy * dir.y;
    const gdir = norm(V(this.facing, 0.34));
    const gr = Math.min(reach * 0.46, 0.62);
    const home = Math.abs(sw.x - gdir.x * gr) < 0.02 * reach
      && Math.abs(sw.y - gdir.y * gr) < 0.02 * reach
      && Math.hypot(sw.vx, sw.vy) < 0.25;
    if (h.phase === 'windup' && (h.t >= cal.tw
      || (h.t > cal.tw * 0.5 && Math.abs(r - 0.18 * reach) < 0.005 * reach && Math.abs(vr_end) < 0.08))) {
      // the drive covers whatever pull is left from the real coil position, so a
      // servo tail that has not fully settled does not shorten the strike
      const r0 = sw.x * dir.x + sw.y * dir.y;
      cal.ramp = 0.25 * cal.te;
      // THE RAMP IS PAID FOR. The cruise must cover the remaining line minus the
      // distance the velocity ramp itself eats (half the ramp at average speed),
      // or every cut lands a hand short of the joint's own limit: the old cruise
      // planned on a full 0.875·te of travel but the drive spends the first
      // quarter of it still accelerating, and the measured tip stopped 0.2 short
      // of reach — the fight's whole reason every cut whiffed by a hand's depth.
      // (old->new: the cruise covering reach−r0 over te·0.875 -> over the travel
      // the ramp actually leaves, te·0.875 − ramp/2.)
      cal.vc = Math.max(0.05, (reach - r0) / Math.max(cal.te * 0.875 - (cal.ramp || 0.25 * cal.te) * 0.5, cal.te * 0.25));
      if (h.throw) this.release_throw(h);
      h.phase = 'extend'; h.pt = 0;
    } else if (h.phase === 'extend') {
      if (r >= reach || h.t >= cal.tw + cal.te) { h.phase = 'recover'; h.pt = 0; }
    } else if (h.phase === 'recover' && (h.t >= cal.tw + cal.te + cal.tr
      || (h.t > cal.tw + cal.te + cal.tr * 0.5 && home))) {
      idle_enter(h.nova, h.throw);
    }
  }

  tip_now(h) {
    const w = WEAPONS[h.weapon] || UNARMED;
    // THE TIP IS MEASURED FROM THE SHOULDER THE PHYSICS HOLDS UP. The old line
    // hung the reach off a kinematic chest point (+0.12 along the facing,
    // −0.05 down); the shoulder is now the physique's own anchor (root local
    // +0.25, ±0.03 across), so David's reach numbers still run from where the
    // arm actually hangs and the arm's own chain extension is physics, not
    // the tip's limit.
    const gi = this.hands.indexOf(h);
    const sh = this.physique ? this.physique.armAnchor(gi) : V(this.chest.x + this.facing * 0.12, this.chest.y - 0.05);
    // the steel's line: a live cut keeps the line it was launched on; an idle
    // hand points where the physics chain points
    const st = this.tissue.arm[gi < 0 ? 0 : gi];
    const cut = CUTS[h.cut] || CUTS.mid;
    const reach = (h.nova ? w.nova.reach : w.reach) * cut.reach * (h.reach_scale ?? 1);
    const d = h.arm_dir || (h.phase !== 'idle' ? h.dir : (st && st.dir) || V(this.facing, 0));
    // THE GRAPPLE HAND IS NOT HOLDING STEEL, IT IS REACHING FOR A BODY. While the
    // reach travels, the tip runs from the guard out to the point it is closing
    // on; once the hold is on, the tip IS that point — which is why a hand on a
    // hip reads as a hand on a hip. The match re-reads the point every frame, so
    // a dragged body drags the hand on it.
    const g = this.grapple;
    if (g && gi === g.hand && h.phase === 'idle' && g.point && g.point.name) {
      const guard = norm(V(this.facing * 0.7, 0.34));
      const r = Math.min(reach * 0.46, 0.62);
      const from = V(sh.x + guard.x * r, sh.y + guard.y * r);
      const to = V(g.point.x, g.point.y);
      const u = g.phase === 'grip' ? 1 : clamp(g.t / Math.max(g.total, 0.001), 0, 1);
      return V(from.x + (to.x - from.x) * u, from.y + (to.y - from.y) * u);
    }
    if (h.phase === 'idle') {
      const guard = norm(V(this.facing * 0.7, 0.34));
      const r = Math.min(reach * 0.46, 0.62);
      return V(sh.x + guard.x * r, sh.y + guard.y * r);
    }
    // the swing is physical: the tip is the mass launch_cut set in motion, read
    // straight off the integrated state
    if (h.swing) { const sc = h.reach_scale ?? 1; return V(sh.x + h.swing.x * sc, sh.y + h.swing.y * sc); }
    // the shoulder has turned but the elbow and wrist have not released yet: the
    // steel is still in the guard while the command travels down the arm
    if (h.chain && h.phase === 'windup' && this.clock < h.chain.wrist) {
      const guard = norm(V(this.facing * 0.7, 0.34));
      const r = Math.min(reach * 0.46, 0.62);
      return V(sh.x + guard.x * r, sh.y + guard.y * r);
    }
    const t = h.phase === 'windup' ? -1 + h.t / windup_time(h, w)
            : h.phase === 'extend' ? h.t / Math.max(h.nova ? w.nova.extend : w.extend, 0.001)
            : 1 - (h.t / Math.max(h.nova ? w.nova.recover : w.recover, 0.001)) * 0.75;
    const u = clamp(t, -1, 1);
    let dist = reach * (0.18 + 0.82 * clamp(u, 0, 1)) * (u < 0 ? -0.35 : 1);
    // THE BIND HOLDS THE SCHEDULED HAND TOO. A hand the scheduled law drives
    // (a test's hand, a reflex that slipped the launch) has no swing state for
    // the bind's own law to live in, but its steel binds like any other: the
    // tip's radial records the bind's distance on the first bound read and
    // may not drive past it for the window - the cut cannot drive through the
    // steel that stopped it, whatever law drives the arm.
    if (h.bound && this.clock <= h.bound) {
      if (h.bound_r == null) h.bound_r = dist;
      if (dist > h.bound_r) dist = h.bound_r;
    }
    return V(sh.x + d.x * dist, sh.y + d.y * dist);
  }

  // The same kind of blow, repeated, costs the body less of its time. The clock is
  // the body's own, so this is a fact about the body being hit and not about the
  // fight's bookkeeping.
  cc_dose(kind, seconds) {
    const now = this.clock;
    this.cc = this.cc.filter((e) => now - e.t < CC.window);
    const same = this.cc.filter((e) => e.kind === kind).length;
    const mult = Math.max(CC.floor, Math.pow(CC.mult, same));
    this.cc.push({ kind, t: now });
    return Math.min(seconds * mult, CC.cap);
  }

  take_hit({ power, dir, stun, cut, region, from = null, cc = null, chain = true }) {
    // THE MIRROR, one use. It does not soak the blow, it returns it: the move that
    // found him arrives on the body that threw it, whole. The bounce carries
    // from:null, so a mirror on the other side cannot bat it back again.
    if (this.reflect > 0 && from && from !== this) {
      this.reflect = 0;
      if (this.trinkets.yata) this.trinkets.yata.spent = true;
      this.flash = 1;
      this.last_ability = 'reflect';
      from.take_hit({ power, dir: -dir, stun, cut, region, from: null });
      return false;
    }
    // ANODOS ARRIVES WITH THE BLOW. Her summer is a heavier hand, her winter is a
    // shorter stride on the other side of the ring, and her longest night takes
    // something out of the arm that lands on her.
    if (from && from !== this && from.hit_mul) power *= from.hit_mul;
    // A STRING ON A BODY IS A STRING. The 1% a count is not a property of the
    // bramble, it is a property of a run: each landed blow inside the window is one
    // count, each count lands 1% heavier and costs the body 1% of its steadiness,
    // and the run is three blows long whether or not a wall was ever involved. A
    // chain that never touches the wall gets exactly the wall's treatment.
    // `chain: false` sits a blow out — the one a broken wall conducts is the wall's
    // string arriving on her, not a new string opening.
    if (chain && from && from !== this) {
      const now = this.clock;
      if (!this.hit_chain || this.hit_chain.from !== from
          || now - this.hit_chain.at > BRAMBLE.chain_window) {
        this.hit_chain = { at: now, hits: 0, from };
      }
      this.hit_chain.at = now;
      if (this.hit_chain.hits < BRAMBLE.chain_len) {
        this.hit_chain.hits++;
        power *= 1 + BRAMBLE.chain_power * (this.hit_chain.hits - 1);
        this.stagger = Math.max(this.stagger, BRAMBLE.chain_stability * this.hit_chain.hits);
      }
    }
    this.tissue.hit(power);
    let p = power;
    if (this.cls.ability.id === 'plate') p *= cut === 'thrust' ? 1.35 : 0.72;
    // THE BOARD, and only if it is on him. In a hand that is not committed, it
    // takes the front of the blow. Strapped to the arm it takes a slice of it even
    // with both hands on a haft — that is what the strap is for, and it is why the
    // board does not have to be put down to two-hand a hammer. A board not in a hand
    // guards nothing: it is not in the fight yet.
    const hands_idle = this.hands.every((h) => h.phase === 'idle');
    const k = this.shield_slot;
    const board = k >= 0 ? WEAPONS[this.slots[k].id] : null;
    // WHICH HAND, AND ONLY THAT HAND'S COMMITMENT. "In a hand that is not
    // committed" is the board's own hand, not the pair: the gate read every
    // hand's phase, so a front hand mid-strike dropped the board's cover at
    // the exact frames blows land (old->new: the all-hands gate -> the
    // holding hand's own phase; measured, a blow landed on the held board
    // with the other hand mid-extend and the cover read none).
    const board_hand = k >= 0
      ? this.hold.findIndex((h) => h.slot === k && (h.state === 'held' || h.state === 'grip'))
      : -1;
    const board_free = board_hand >= 0 && !!this.hands[board_hand]
      && this.hands[board_hand].phase === 'idle';
    const board_guard = board && board_free ? (board.guard || 0)
      : board && this.strap_slot >= 0 ? (board.guard_arm || 0) : 0;
    // THE WINGS. Not a board: flesh and feather over a long bone, so they take the
    // front of a blow worse than steel does and give up more of it. On the ground
    // a spread wing covers him; in the air the wings are working, so they cover
    // him less. A buffet has them folded, and a folded wing is not in front of
    // anything. This is the whole reason he can two-hand a greatsword and still
    // have a guard: the guard is not a hand.
    // A wing covers the opening a committed body leaves. It is not a wall: with
    // the hands free there is nothing for it to cover, and the wing is the thing
    // that lifts him instead.
    const wing_up = !!this.wing_line && this.wing_line.phase === 'idle' && !hands_idle;
    // A WING THAT HAS TAKEN ITS BEATS COVERS LESS. WING.guard is the
    // full-health guard (David's number, untouched); the wing's own tissue
    // integrity scales what is left of it.
    const wing_well = this.tissue.wings ? this.tissue.wing_state : 1;
    this.wing_guard = wing_up ? (this.lift > 0.2 ? WING.guard_air : WING.guard) * wing_well : 0;
    // THE STANCE THAT WAS ONLY EVER A STRIDE. shape.guard in loop.js damped the
    // loop's advance and stopped at the edge of the file, so a body whose state means
    // repair gave ground with its hands at its sides and took every cut full:
    // measured over four matches, Mend was hit 7.8 and 5.2 times per thousand frames
    // against 4.2 and 4.1 everywhere else. It reaches the body here. A forearm is not
    // a board: 0.30 of the state's own guard, so Mend covers 24% where a shield in
    // the hand covers 45%, and the hands have to be free to do it — a raised guard is
    // not an attack, and the two cannot be the same frame.
    const stance_guard = this.stance_guard;
    const g = Math.max(board_guard, this.wing_guard, stance_guard);
    this.guarding = g;
    // WHICH ONE TOOK IT. The number says how much of the blow was covered, not
    // what covered it, and a board, a wing and the stance are not the same guard:
    // the ?chem readout names the winner next to the cover it reports.
    this.guard_from = g <= 0 ? 'none' : g === board_guard ? 'board' : g === this.wing_guard ? 'wing' : 'stance';
    if (g) p *= 1 - g;
    // THE COVERED SHARE IS PAID WHERE IT LANDED. A board's share dies on
    // steel and pays nothing; a wing's share dies in feather and bone — the
    // wing's tissue takes what it kept off the body, integrity, pain and the
    // adrenaline pulse with it. The body no longer pays for the wing.
    if (this.guard_from === 'wing' && this.tissue.wings) {
      this.tissue.wing_damage(p * (g / (1 - g)));
    }
    // damage goes into the tissues that were hit, not into a single bar
    this.hp = this.tissue.damage(p, region || { part: 'chest', side: dir > 0 ? 0 : 1 });
    // A BODY CAN BE ROCKED, NOT FROZEN. Stun used to scale with power and stack
    // with itself, so a fast weapon landing twice a second held a heavy body in
    // `recover` for 79% of a fight: no footwork, no draw, no tactic — volume was
    // not damage, it was a lock. Now the line that repeats is the line that pays
    // less: the same cut, over and over, converges on a flinch.
    // THE CROWN'S HELD WINDOW: the body has been broken out once, and for as long
    // as that lasts nothing new gets to buy its time.
    if (this.cc_free <= 0) this.stun = Math.max(this.stun, this.cc_dose(cc || cut || 'hit', stun));
    this.stagger = Math.max(this.stagger, stun * 0.6);
    // FALL. The fourth seed is the drop: everything that lands on a body shakes more
    // of its footing loose than the blow itself would.
    if (from && from !== this && from.anodos === 4) this.stagger = Math.max(this.stagger, ANODOS.stagger);
    this.flash = 1;
    this.still = 0;
    // THE ALARM. Damage taken is threat: the kernel's fast systems answer on
    // their own clock (adrenaline, cortisol — the PHI_INV2 class), and the
    // body's force ceiling rises with them while the burst lasts.
    this.threat = clamp(this.threat + p / 30, 0, 1.5);
    // A HAND ON A BODY LETS GO WHEN THE BODY IS HIT. A grapple is not a lock: any
    // line that lands on either body breaks the hold, which is what makes the
    // clinch a place to be punished and not a place to hide.
    if (from && from !== this) this.grapple_broken = true;
    this.vx += dir * p * 0.05;
    this.weight = clamp(this.weight - dir * 0.3, -1, 1);
    if (this.hp <= 0) { this.hp = 0; this.ko = true; this.stun = 999; }
    return true;
  }

  measure() {
    // THE SPINE'S CLOCK. The curl is a bell over the roll's own progress —
    // tuck in the tumble, unroll as it lands — and a stagger's fold otherwise,
    // eased so the column never snaps between shapes. Each region takes its
    // flexion inside its own limit, scaled by the tissue that carries it: a
    // bruised spine bends less.
    {
      const rollP = this.roll ? clamp(this.roll.t / this.roll.total, 0, 1) : 0;
      const target = this.roll ? Math.sin(Math.PI * rollP)
        : Math.max(
            this.stagger > 0.12 ? Math.min(1, this.stagger * 1.4) : 0,
            (this.bridge || 0) * 0.9,
            this.down > this.clock ? 0.55 : 0);
      const sp = this.tissue.bones.spine;
      // five spine tissue bones: two lumbar, two thoracic, one cervical
      const well = (a, n) => {
        let s = 0;
        for (let k = a; k < a + n; k++) s += sp[k] ? clamp(sp[k].integrity, 0, 1) : 1;
        return s / n;
      };
      const LIMIT = { l: 0.26, t: 0.12, c: 0.34 };
      const ease = (cur, tgt) => cur + (tgt - cur) * Math.min(1, WORLD.dt * 10);
      this.spine.target = target;
      this.spine.l = ease(this.spine.l, target * LIMIT.l * well(0, 2));
      this.spine.t = ease(this.spine.t, target * LIMIT.t * well(2, 2));
      this.spine.c = ease(this.spine.c, target * LIMIT.c * well(4, 1));
    }
    // THE POSE IS THE MATTER'S OWN. The hips, the chest, the head, the knees,
    // the feet and the arms are the physique's segments read out into the
    // world — the renderer hangs on what the physics is actually holding.
    return this.physique.measure();
  }
}

// One fighter's blade against another body.
export function resolve(a, b) {
  // a body that rolled under the line, or stepped into the next lane, is not
  // standing in the air the blade owns
  if (b.rolling) return null;
  if (a.lane_gap(b) > LANE_REACH) return null;
  for (let i = 0; i < a.limbs.length; i++) {
    const h = a.limbs[i];
    if (h.phase !== 'extend' || h.hasHit || h.throw) continue;
    const tip = a.tip_now(h);
    const prev = h.prev_tip || tip;
    const w = WEAPONS[h.weapon] || UNARMED;
    // IN THE AIR, THE LEGS ARE THE TARGET. Testing chest and head only made a hover
    // an immunity: at the top of a beat the chest is two metres up and no blade in the
    // armoury reaches it, so an archer could stand in the air over a body and shoot it
    // for free. A lifted body is aimed at the hips instead — high enough that a low cut
    // still passes under, low enough that the body underneath can cut the legs.
    const body = b.lift > 0.2 ? b.hip : b.chest;
    const d = Math.min(
      seg_dist(body, prev, tip) - 0.19,
      seg_dist(b.head, prev, tip) - 0.13,
    );
    // a hovering body is over the low line: a cut through the shins hits air
    if (b.lift > 0.2 && h.cut === 'low') continue;
    const in_arc = w.flex ? true : (a.facing > 0 ? tip.x > a.x : tip.x < a.x);
    if (d < 0.16 && in_arc) {
      h.hasHit = true;
      const nova = w.nova ? h.nova : false;
      // THE FLINT: the line he struck is a point. A point is a point whether it
      // came off a spear or a stone, so this is also what finds a plate's seam.
      let cut_id = h.cut;
      let flint = false;
      if (a.silex_armed) {
        a.silex_armed = false;
        if (a.trinkets.silex) a.trinkets.silex.spent = true;
        cut_id = 'thrust';
        flint = true;
      }
      const cut = CUTS[cut_id] || CUTS.mid;
      // WHAT A LINE IS WORTH, BEFORE IT IS A CUT. A shield does not cut: a board
      // owns air and rocks a body, and the edge that opens tissue is steel. Its
      // power is still the whole of the bind and the whole of the stagger; only
      // RAM.into of it reaches the tissue. A board that cut as well as it bound
      // was two thirds of the anvil's damage from a 9 power shield.
      const line = (nova ? w.nova.power : w.power) * cut.power * (h.power || 1);
      const ram = !!w.shield;
      let power = line * (ram ? RAM.into : 1);
      if (flint) power *= 1.25;
      const slot = a.slots[h.slot];
      const harvest = w.harvest * (a.cls.ability.id === 'reap' ? 2 : 1) * (TRAITS[h.weapon]?.harvest || 1);
      if (slot && !nova) {
        slot.joules = Math.min(WEAPONS[slot.id].joules, slot.joules + harvest);
        slot.heat = Math.min(1, slot.heat + 0.22);
      } else if (slot) slot.heat = Math.min(1, slot.heat + 0.5);
      // a ram rocks what it finds. The stagger is read off the line, not the
      // tissue, so a shield still buys its beat of the other body's time.
      const stun = 0.10 + line * 0.012 + (cut.contact - 0.8);
      // where the steel landed decides which tissues take the damage
      const side = Math.min(i, 1);
      const region = tip.y > 1.45 ? { part: 'head', side }
        : tip.y > 1.0 ? { part: 'chest', side }
        : { part: 'legs', side };
      b.take_hit({ power, dir: a.facing, stun, cut: cut_id, region, from: a });
      // THE REWARD. A clean hit of one's own is the kernel's reward input —
      // the dopamine loop (C7) reads it on its own slow clock.
      a.reward = clamp(a.reward + power / 45, 0, 1.2);
      // A hand struck open: the steel goes to the ground, and whoever has a free
      // hand and a free hook can pick it up. THE BASH is the fast version — a ram
      // that was not turned aside takes the weapon off the body it hit.
      let loose = null;
      if ((flint || h.move === 'aegis_ram') && !b.ko) loose = knock_loose(b);
      if (loose && h.move === 'aegis_ram' && a.hold.some((hd) => hd.state === 'free')) {
        if (a.take_loose(loose)) b.dropped.pop();
      }
      // The Sakahoko's blade is a hook, not a point: a thrust that lands does not
      // let go, it takes the body with it. A heavier chassis is harder to drag.
      let pulled = false;
      if (w.pull && h.cut === 'thrust' && !b.ko) {
        b.drag = {
          t: 0, total: w.pull.time, dir: Math.sign(a.x - b.x) || a.facing, travel: 0,
          dist: w.pull.dist * Math.min(1.4, BODY.mass / b.body.mass),
        };
        pulled = true;
      }
      return {
        attacker: a, defender: b, power, cut: cut_id, tip, hand: i,
        weapon: h.weapon, nova, pulled, flint, move: h.move || null,
      };
    }
  }
  return null;
}

// A hand that has been struck open. The steel goes to the ground where the body
// was standing; it is not destroyed, it is lying there.
function knock_loose(target, hand = 0) {
  const k = target.slot_for_hand(hand);
  if (k < 0) return null;
  const slot = target.slots[k];
  if (!slot || slot.spent) return null;
  const id = slot.id;
  slot.spent = true; slot.joules = 0; slot.on = 'loose';
  for (const hd of target.hold) if (hd.slot === k) { hd.slot = -1; hd.state = 'free'; }
  target.dropped.push({ id, x: target.x + target.facing * 0.4, y: 1.0, owner: target });
  return id;
}

export { seg_dist };
