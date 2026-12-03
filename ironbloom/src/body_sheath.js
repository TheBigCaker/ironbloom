// The carbon of the body: what a hand reaches for, what a draw is, and what a grip
// does when the steel under it changes. Part of the body split (see body_lines.js).

import { WEAPONS, HANDS, BODY, GRAPPLE } from './config.js';

const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);
const lerp = (a, b, t) => a + (b - a) * t;

export default {
  // ---------- the sheath ----------------------------------------------------
  // A draw belongs to a HAND, and a hand can be reaching while the other holds
  // steel. `index` null means the hand's natural pick: where it went last, else
  // the first thing this hand's side of the belt allows it.
  start_draw(hand = 0, index = null) {
    if (this.drawing || this.sheathe_t > 0) return false;
    if (this.stun > 0 || !this.hands_idle) return false;
    const chosen = index == null ? this.default_slot(hand) : index;
    if (chosen < 0) return false;
    const slot = this.slots[chosen];
    if (!slot || slot.spent) return false;
    const w = WEAPONS[slot.id];
    // the drawing hand lets go of whatever it was on; a grip is a hand, so it
    // comes off the other blade as part of the reach
    const other = 1 - hand;
    // IS THIS A DRAW FROM REST? The iai is one motion: an empty hand takes the
    // sheath and the cut is already leaving it. A hand that swaps steel for steel is
    // re-arming mid-fight, not drawing — and a belt swap must not pay the iai bonus,
    // or the whole belt becomes a damage engine (8 rewarded draws a match, 12–0 on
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
    this.drawing = {
      hand, slot: chosen, t: 0, rested,
      total: w.draw * this.body.draw_speed,
      // the hand is still travelling for this long, so the yaw can still choose
      // which sheath it arrives at
      retarget: HANDS.wheel.retarget,
    };
    this.draw_flash = 1;
    return true;
  },

  // THE GRAPPLE IS THE OTHER REACH. A grab is a committed movement of one hand, and
  // it can only close on a body inside the arm. An empty hand can always take hold;
  // a hand full of steel only for the chassis built for it, and it holds worse —
  // the weapon is what the grip costs.
  grapple_hand(hand = 0) {
    if (this.ko || this.stun > 0 || this.drawing || this.sheathe_t > 0 || this.grapple) return false;
    const h = this.hold[hand];
    if (!h || !this.hands[hand] || this.hands[hand].phase !== 'idle') return false;
    if (h.state === 'grip') return false;                    // that hand is on a haft
    if (h.state === 'held' && h.slot >= 0) return !!this.cls.grapple_armed;
    return true;                                             // an empty hand is universal
  },
  begin_grapple(hand = 0) {
    if (!this.grapple_hand(hand)) return false;
    const armed = this.hold[hand].state === 'held' && this.hold[hand].slot >= 0;
    this.grapple = {
      hand, phase: 'reach', t: 0, total: GRAPPLE.reach_time,
      armed, push: 0, gain: 0, held: null,
    };
    this.last_ability = 'grapple';
    return true;
  },
  // WHAT A HOLD IS WORTH. Not the steel: the hand. Mass is leverage, a body over
  // its own feet can push, a shaken body cannot, and the direction control is the
  // weight — leaning into the hold adds pressure, leaning away gives it up.
  grapple_score() {
    const armed = this.grapple && this.grapple.armed ? GRAPPLE.armed : 1;
    const brace = this.balanced() ? 1 : GRAPPLE.brace;
    const mass = Math.pow(this.body.mass / BODY.mass, 0.5);
    const push = clamp(this.grapple ? (this.grapple.push || 0) : 0, -1, 1);
    const lean = Math.max(0.2, 1 + GRAPPLE.shift * push);
    const shook = 1 - Math.min(0.35, this.stagger * 0.7);
    return GRAPPLE.power * armed * brace * mass * lean * shook;
  },

  // A board already on the arm is worn, not on the belt: there is nothing at that
  // sheath to draw, and a hand that keeps reaching for it never takes a weapon.
  holstered(k) {
    const w = k >= 0 ? WEAPONS[this.slots[k].id] : null;
    return !!(w && w.shield && this.slots[k].on === 'arm');
  },

  // THE DRAW THE HAND ASKED FOR. `next` cycles the belt, so a hand that wants
  // the sickle reaches the torch when it wraps — which is how a scepter's answer
  // became her torch, and how she fought the clinch with a light besides.
  draw_want(hand = 0) {
    const want = this.want_slot;
    if (want == null || want < 0 || want === this.hold[hand].slot) return false;
    if (this.hold[hand].state === 'grip') return false;
    return this.start_draw(hand, want);
  },

  draw_next(hand = 0) {
    if (this.drawing) return false;
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k));
    if (!cand.length) return false;
    const from = this.hold[hand].slot;
    const at = cand.indexOf(from);
    const idx = from < 0 || at < 0 ? cand[0] : cand[(at + 1) % cand.length];
    return this.start_draw(hand, idx);
  },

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
    this.last_pick[hand] = d.slot;
    if (hand === 0) this.want_slot = -1;   // the reach is done; the want is spent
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
  },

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
  },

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
  },

  start_sheathe(hand = 0) {
    if (this.drawing || this.sheathe_t > 0) return false;
    if (this.hold[hand].slot < 0) return false;
    if (this.stun > 0 || !this.hands_idle) return false;
    this.sheathe_hand = hand;
    this.sheathe_slot = this.hold[hand].slot;
    // sheathe_slot is the belt index, not the slot object: the old line read `.id`
    // off a number and threw the moment anything actually put its steel away
    this.sheathe_t = WEAPONS[this.slots[this.sheathe_slot].id].sheathe;
    this.charge = 0;
    return true;
  },
};
