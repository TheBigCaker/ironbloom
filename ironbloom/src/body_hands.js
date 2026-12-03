// The body's hands and grip: which slot a hand cuts with, what the grip is worth,
// what a second weapon costs, and which sheaths a hand can reach. Part of the
// body split (see body_lines.js); assigned onto Fighter.prototype by body.js.

import { WEAPONS, UNARMED, HANDS } from './config.js';

const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);

export default {
  // ---------- what is in the hands -----------------------------------------
  // The main hand's draw. It stays the camera's and the HUD's idea of "the
  // weapon", and it is now only half of what the hands are doing.
  get hand_slot() { return this.hold[0].slot; },
  set hand_slot(v) {
    const i = v == null ? -1 : v;
    this.hold[0].slot = i;
    this.hold[0].state = i >= 0 ? 'held' : 'free';
    if (i >= 0) {
      this.slots[i].on = 'hand';
      this.last_pick[0] = i;
      if (this.hold[1].slot === i && this.hold[1].state !== 'grip') { this.hold[1].slot = -1; this.hold[1].state = 'free'; }
    }
  },
  // what the off hand is holding itself — never the main blade, and never a grip
  get off_slot() { return this.hold[1].state === 'held' ? this.hold[1].slot : -1; },
  set off_slot(v) {
    const i = v == null ? -1 : v;
    this.hold[1].slot = i;
    this.hold[1].state = i >= 0 ? 'held' : 'free';
    if (i >= 0) { this.slots[i].on = 'hand'; this.last_pick[1] = i; }
  },

  get slot() { return this.hand_slot >= 0 ? this.slots[this.hand_slot] : null; },
  get weapon() { return this.slot ? WEAPONS[this.slot.id] : UNARMED; },
  get weapon_id() { return this.slot ? this.slot.id : 'empty'; },
  get gripping() { return this.hold[1].state === 'grip'; },

  // Which slot a cut from this hand is made with. A hand holding its own weapon
  // uses it; a hand on the other's weapon, or free, feeds the main line.
  slot_for_hand(i) {
    const h = this.hold[i];
    if (h.state === 'held' && h.slot >= 0) return h.slot;
    return this.hand_slot;
  },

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
  },
  heft_of(slotIdx) { return slotIdx >= 0 ? this.heft_of_weapon(WEAPONS[this.slots[slotIdx].id]) : 1; },

  // How many hands are actually on a weapon: 0, 1 or 2. Never stored — a grip that
  // is not on the steel at the moment of the cut is not a grip.
  hands_on(slotIdx) {
    if (slotIdx == null || slotIdx < 0) return 0;
    let n = 0;
    if (this.hold[0].state === 'held' && this.hold[0].slot === slotIdx) n++;
    if ((this.hold[1].state === 'held' || this.hold[1].state === 'grip') && this.hold[1].slot === slotIdx) n++;
    return n;
  },

  // IS THERE STEEL LEFT BESIDES THIS? Jupiter throws whatever is in his hand —
  // that is his kit — but a fighter who throws the belt empty has nothing left but
  // the board, and a 9 power shield is not a plan. One steel edge always stays for
  // the clinch; the board stays a board.
  spare_steel(k) {
    return this.slots.some((s, i) => i !== k && !s.spent && !WEAPONS[s.id].shield && !WEAPONS[s.id].wing);
  },

  // The board on the arm. A shield is strapped, not gripped: the hand that carries
  // it can still take a haft, and the arm still takes the front of a blow.
  get strap_slot() {
    const k = this.shield_slot;
    if (k < 0) return -1;
    const w = WEAPONS[this.slots[k].id];
    if (!w || !w.strap) return -1;
    return this.slots[k].on === 'arm' ? k : -1;
  },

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
  },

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
  },
  off_tax(slotIdx) {
    if (slotIdx == null || slotIdx < 0) return 0;
    if (this.hands_on(slotIdx) > 1) return 0;      // both hands on this one
    const off = this.off_slot;
    if (off < 0 || off === slotIdx) return 0;
    return Math.min(HANDS.tax.cap, HANDS.tax.base + HANDS.tax.k * Math.sqrt(this.off_load()));
  },

  // The draws a hand can actually reach: the belt minus what is spent, minus what
  // the other hand is holding, minus what this hand is not allowed to take.
  draw_candidates(hand) {
    const other = 1 - hand;
    const off_ok = this.cls.off_pick;
    const out = [];
    this.slots.forEach((s, k) => {
      if (s.spent) return;
      if (WEAPONS[s.id].wing) return;   // a wing is worn, not drawn
      if (this.hold[other].state === 'held' && this.hold[other].slot === k) return;
      if (hand === 1 && off_ok && !off_ok.includes(s.id)) return;
      // a bow is loosed by the hand that reads the charge, and that is the main one
      if (hand === 1 && WEAPONS[s.id].type === 'bow') return;
      // and a haft is driven by the front hand: a two-hander drawn into the back
      // hand locks BOTH hands out of the fight (the front one is locked by the
      // haft, the back one by its own blade), which is a deadlock, not a stance
      if (hand === 1 && WEAPONS[s.id].locks_off) return;
      out.push(k);
    });
    return out;
  },
  default_slot(hand) {
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k));
    if (!cand.length) return -1;
    // what this hand reaches for when nothing is asking it to reach anywhere else
    if (hand === 0 && this.cls.main_first) {
      const k = this.slots.findIndex((s) => s.id === this.cls.main_first && !s.spent);
      if (cand.includes(k)) return k;
    }
    if (hand === 1 && this.cls.off_first) {
      const k = this.slots.findIndex((s) => s.id === this.cls.off_first && !s.spent);
      if (cand.includes(k)) return k;
    }
    const last = this.last_pick[hand];
    const pick = cand.includes(last) ? last : cand[0];
    // THE FRONT HAND REACHES FOR A WEAPON, NOT FOR THE BOARD. A shield is the other
    // arm's business, and swinging one at a body is what a fighter does when the
    // belt has nothing left on it. This used to hand Jupiter his own aegis as a
    // main-hand weapon, so the anvil fought the whole clinch with 9 power of board.
    if (hand === 0 && WEAPONS[this.slots[pick].id].shield) {
      const steel = cand.find((k) => !WEAPONS[this.slots[k].id].shield);
      if (steel != null) return steel;
    }
    return pick;
  },
  get nova_ready() {
    const w = this.weapon;
    return !!(w.nova && this.slot && this.slot.joules >= w.nova.cost && this.hands_idle && !this.drawing);
  },
  get hands_idle() { return this.hands.every((h) => h.phase === 'idle'); },
  // Every limb that can own a line of air: the two hands, plus the wings if the
  // body has them. A wing is not a hand and is never drawn, but it is a line.
  get limbs() { return this.wing_line ? this.hands.concat(this.wing_line) : this.hands; },
};
