// THE DUAL LOOP.
//
// Eight states in four opposed pairs. Every action a body can take is one half of
// a pair, and the other half is what it would be if the body's chemistry were
// pushing the other way:
//
//   Tend    / Mend      engage and press    / repair and recover
//   Rebuke  / Repose    strike the line     / hold and let them come
//   Subvert / Submit    go round the line   / yield the line
//   Redress / Realign   correct the stance / correct the position
//
// THE ALGEBRA, with the eight states named rather than lettered:
//
//   Tend    = Rebuke  + Redress      Mend    = Rebuke  + Realign
//   Rebuke  = Tend    + Mend         Repose  = Submit  + Mend
//   Redress = Tend    + Subvert      Realign = Submit  + Subvert
//   Subvert = Repose  + Redress      Submit  = Repose  + Realign
//
// Every state is the sum of two others, and every coefficient in the sums is 1.
// Read as eight simultaneous equations the system has rank 8, so its only
// solution is every state at zero: there is no weight vector to solve for, and
// the earlier table of "solved weights" was fiction. What the relations do give
// is a decision rule with no free parameters: a state's score is its own reading
// plus the readings of the two states it is made of. That is the algebra choosing
// — every state is scored the same way, from the same measurement, in one pass.
//
// `guard` and `cut` are terms in each state's own reading (a defensive state
// reads stronger while the foe winds, a throwing one while the foe is open), and
// the switch counter is the margin a change of state has to beat, so the loop
// commits instead of chattering.

import { Belief, PAIR_OF, attach } from './coupling.js';

const clamp01 = (x) => (x < 0 ? 0 : x > 1 ? 1 : x);

// How much of the belief's opinion enters the evidence: 2% of a channel. It was 8%
// first and that is why Submit vanished — the belief is a prior over the four PAIRS,
// so adding its vote to every state of a pair all at once makes the loop stay in the
// pair it already has instead of reading the corner it is actually in. Measured up
// the line, Submit went 0.0% at 8%, 0.8% at 3%, 5.6% at 2%; the belief still moves
// the fight at 2% (Repose 26.9% -> 13.5%, Realign 28.1% -> 35.6%).
const PRIOR_W = 0.02;

export const PAIRS = [
  ['Tend', 'Mend'],
  ['Rebuke', 'Repose'],
  ['Subvert', 'Submit'],
  ['Redress', 'Realign'],
];

export const STEPS = PAIRS.reduce((out, p) => out.concat(p), []);

// The eight relations, verbatim: each state and the two it is made of.
export const ROWS = {
  Tend: ['Rebuke', 'Redress'],
  Mend: ['Rebuke', 'Realign'],
  Rebuke: ['Tend', 'Mend'],
  Repose: ['Submit', 'Mend'],
  Subvert: ['Repose', 'Redress'],
  Submit: ['Repose', 'Realign'],
  Redress: ['Tend', 'Subvert'],
  Realign: ['Submit', 'Subvert'],
};

// The algebra's coefficients are all 1, so the only free number is how much the
// two terms of a state's own sum count against its direct reading. One third:
// the reading leads, and the two parts decide between states the reading cannot
// separate.
export const TERM = 1 / 3;

// How each half of a pair moves a body.
//   advance  +1 walks in, -1 walks out
//   lateral  0 or +1 (side-step; Realign recentres instead, see LoopBrain)
//   guard    how much the step is a defensive one
//   cut      how much the step wants to throw
export const SHAPE = {
  Tend: { advance: 0.9, lateral: 0, guard: 0.1, cut: 0.7 },
  Mend: { advance: -0.7, lateral: 0, guard: 0.8, cut: 0.1 },
  Rebuke: { advance: 0.5, lateral: 0, guard: 0.0, cut: 1.0 },
  Repose: { advance: -0.3, lateral: 0, guard: 0.9, cut: 0.1 },
  Subvert: { advance: 0.1, lateral: 1, guard: 0.2, cut: 0.6 },
  Submit: { advance: -0.9, lateral: 0, guard: 1.0, cut: 0.0 },
  Redress: { advance: 0.0, lateral: 0, guard: 0.4, cut: 0.8 },
  Realign: { advance: 0.0, lateral: 0, guard: 0.4, cut: 0.2 },
};

// The six affect values, straight off the kernel's own metrics.
export function affect_of(chem) {
  const m = (chem && chem.metrics) || {};
  const v = (k) => clamp01(typeof m[k] === 'number' ? m[k] : 0);
  return {
    a_arous: v('a_arous'),
    c_str: v('c_str'),
    g_inh: v('g_inh'),
    o_bond: v('o_bond'),
    d_drv: v('d_drv'),
    s_stab: v('s_stab'),
    b_body: v('b_body'),
  };
}

// FOUR of the six clusters (inhibit, bond, drive, stable) sit ON their clamp at
// the kernel's baseline and stay there until the body degrades. So the loop reads
// the DEFICIT side of those four — what the body has lost — and the LEVEL of the
// two that start at zero and rise.
//
// WHERE IN ITS OWN DISTRIBUTION THIS FRAME SITS.
//
// Linear scaling was not enough, and neither was centring on the median. Each
// channel's decision-relevant range is not a span, it is a SHAPE: measured over
// four full matches (56,750 body-samples, tools/dump-samples.mjs), a fight spends
// most of its frames at exactly zero on every channel and then jumps — arousal is
// 0.000 for 70% of frames and 0.312 by its 90th percentile, detachment is 0.000
// until its 80th and 0.490 at its maximum, and drive deficit sits at 0.60–0.70 for
// half the fight and at 0.00 between exchanges.
//
// So a channel is read by its own cumulative distribution — the decile table below
// is the measured one — and rest is pinned at zero: reading 0 means the body is no
// further into this channel than a resting body, 1.0 means it is as far in as the
// fight ever puts it, and 0.5 means further in than half the fight's frames. That
// makes the six channels comparable whatever their absolute sizes, which is what
// lets a signature ask for stress and drive by shape rather than by magnitude.
export const RANGE = {
  arousal: [0, 0, 0, 0, 0, 0, 0, 0.011, 0.172, 0.312, 1],
  stress: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0.077, 0.671],
  uninhibited: [0, 0, 0, 0, 0, 0, 0, 0.093, 0.341, 0.548, 0.688],
  detached: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0.073, 0.49],
  sluggish: [0, 0, 0, 0, 0.267, 0.457, 0.587, 0.629, 0.647, 0.659, 0.7],
  unsteady: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0.43, 0.76],
};

// the quantile a raw value sits at, 0..1, from the decile table
function cdf(q, x) {
  if (x <= q[0]) return 0;
  for (let i = 1; i < q.length; i++) {
    if (x <= q[i]) {
      const span = q[i] - q[i - 1];
      return (i - 1 + (span > 1e-9 ? (x - q[i - 1]) / span : 1)) / (q.length - 1);
    }
  }
  return 1;
}

// rest sits at exactly 0 on every channel, so a body at rest is a tie
const read = (raw, q) => {
  const base = cdf(q, 0);
  return clamp01((cdf(q, raw) - base) / Math.max(1e-9, 1 - base));
};

export function deficits(affect) {
  return {
    arousal: read(affect.a_arous, RANGE.arousal),
    stress: read(affect.c_str, RANGE.stress),
    uninhibited: read(1 - affect.g_inh, RANGE.uninhibited),
    detached: read(1 - affect.o_bond, RANGE.detached),
    sluggish: read(1 - affect.d_drv, RANGE.sluggish),
    unsteady: read(1 - affect.s_stab, RANGE.unsteady),
  };
}

const CHANNELS = ['arousal', 'stress', 'uninhibited', 'detached', 'sluggish', 'unsteady'];

// What each of the eight states asks the body for, in those units.
//
// The rows are the regions a fight actually produces, not the ones a state would
// have if a body were free to move every channel independently. Two findings from
// measuring them (tools/dump-samples.mjs, tools/fit-live.mjs):
//
//   no live frame has heat without a drive deficit — every cluster with arousal up
//   also has the drive deficit up, so a row that asks for arousal 0.9 AND sluggish
//   0.1 cannot be reached at all;
//
//   the live vectors are all non-negative, so a negative weight is not "the low
//   side of this channel", it is a pure penalty that can only be overcome when the
//   channel sits at zero. Every row is written non-negative for that reason.
//
// What separates the pairs now is degree along the region they share: Tend engages
// at moderate heat, Rebuke at full heat; Repose holds at the drive deficit alone,
// Subvert adds heat and inhibition on top of it.
export const PULL = {
  // engage and press. Re-fit 2026-12-29 to the region a fight actually produces
  // (tools/fit-live.mjs on tools/dump-samples.mjs 4, 107,460 frames, k=8: Tend's
  // live cluster is 4.5% of play and reads heat with released inhibition,
  // detachment, the drive deficit and unsteadiness together, no stress —
  // [0.78, 0, 0.89, 0.88, 0.83, 0.89]). The old row read heat and the drive
  // deficit alone — arousal 0.45 (was 0.8, cut so it would not sit on Rebuke),
  // uninhibited 0, detached 0, unsteady 0 — and the fight moved out from under
  // it: Submit and Redress out-cosined Tend everywhere its cluster lives and the
  // state went dead (0% of the sweep, under the 0.5% match floor).
  // OLD: arousal 0.45 -> 0.8, uninhibited 0 -> 0.9, detached 0 -> 0.9,
  //      sluggish 0.8 -> 0.85, unsteady 0 -> 0.9, stress 0 -> -0.3.
  // The stress weight is negative against the non-negative rule below, on purpose:
  // the algebra hands Tend the hotter pair's cross-terms ((Rebuke + Redress)
  // out-read (Repose + Realign) in hot frames by ~0.17), so a non-negative Tend
  // out-scored Submit inside the fully-overtaxed corner no matter how Submit's own
  // row was written — measured, Submit 0% of two matches under every non-negative
  // variant. Tend's own cluster sits at stress exactly 0, so the penalty never
  // bites in-region; it is the discriminator that hands the stressed corner back.
  Tend: { arousal: 0.8, stress: -0.3, uninhibited: 0.9, detached: 0.9, sluggish: 0.85, unsteady: 0.9 },
  // repair and recover: the only region where stress and detachment move at all,
  // and they move with everything else — in play this is the fully overtaxed
  // frame, not the hurt-and-calm one the old comment described, because the body
  // never gets stressed without also getting hot.
  Mend: { arousal: 1.0, stress: 0.9, uninhibited: 0.8, detached: 0.6, sluggish: 0.9, unsteady: 0.6 },
  // strike the line: the hottest the body gets, drive deficit still with it
  Rebuke: { arousal: 0.9, stress: 0.0, uninhibited: 0.0, detached: 0.0, sluggish: 0.5, unsteady: 0.0 },
  // hold and let them come: inhibition released on top of the drive deficit
  Repose: { arousal: 0.0, stress: 0.0, uninhibited: 0.7, detached: 0.0, sluggish: 0.8, unsteady: 0.0 },
  // go round the line: heat and released inhibition together on top of the drive
  // deficit, with stability still intact — the body that is still on its feet
  // while it is hot and unbound, which is what stepping round the line needs.
  Subvert: { arousal: 0.8, stress: 0.0, uninhibited: 0.7, detached: 0.0, sluggish: 0.9, unsteady: 0.0 },
  // yield the line: overtaxed on every channel, detachment included
  Submit: { arousal: 0.9, stress: 0.8, uninhibited: 0.9, detached: 0.9, sluggish: 0.8, unsteady: 0.9 },
  // correct the stance: hot, unbound, slack and unsteady together. Detached is
  // negative (-0.5, was 0) for the same measured reason as Tend's stress weight:
  // Redress's old row still cosined 0.89 inside Tend's cluster (which is Redress's
  // region plus detachment), and with Tend re-fit Redress rode the cross-terms to
  // within 0.003 of Tend there — inside noise. Tend's cluster carries detachment
  // 0.88 and Redress's own carries it at exactly 0, so the penalty never bites
  // in-region and the two states separate for good.
  Redress: { arousal: 0.7, stress: 0.0, uninhibited: 0.8, detached: -0.5, sluggish: 0.9, unsteady: 0.8 },
  // correct the position: the drive deficit and nothing else. This is the largest
  // region a fight produces — the body under load with every other channel at
  // rest — so Realign is the state a working body holds between exchanges: no
  // heat, no release, just the ongoing cost of standing and moving.
  Realign: { arousal: 0.0, stress: 0.0, uninhibited: 0.0, detached: 0.0, sluggish: 0.5, unsteady: 0.0 },
};

// how strongly this body is in each of the eight states, 0..1.
//
// A pattern match, not a sum: the deficit vector and each state's signature are
// compared by their cosine, so one very loud channel cannot outvote the other
// five. At rest (all deficits zero) every state reads 0.5, which leaves the tie
// to the algebra below.
export function evidence(affect, ctx = {}) {
  const a = deficits(affect);
  const demand = ctx.foe_winding ? 1 : 0;
  const opening = ctx.foe_open ? 1 : 0;
  // HOW HURT THIS BODY IS. `hp` has been handed to pick() since the loop was
  // written and never read, which left the one state whose whole meaning is
  // repair reading nothing about damage: Mend held the overtaxed corner of the
  // chemistry instead, so a body that gave ground and cooled down never read as
  // Mend at all (0% of one side's frames in three matches). Damage is the signal
  // that state is named for.
  const hurt = clamp01((70 - (typeof ctx.hp === 'number' ? ctx.hp : 100)) / 70);
  let an = 0;
  for (const k of CHANNELS) an += a[k] * a[k];
  an = Math.sqrt(an);

  const out = {};
  for (const s of STEPS) {
    let dot = 0, pn = 0;
    for (const k of CHANNELS) { dot += PULL[s][k] * a[k]; pn += PULL[s][k] * PULL[s][k]; }
    pn = Math.sqrt(pn);
    const cos = an > 1e-9 && pn > 1e-9 ? dot / (an * pn) : 0;
    let e = 0.5 + 0.5 * cos;
    const shape = SHAPE[s];
    // guard and cut, in the same units as everything else: a defensive state
    // reads stronger while the foe is winding, a throwing one while they are open
    e += (shape.guard - 0.35) * demand * 0.30;
    e += (shape.cut - 0.35) * opening * 0.30;
    // small on purpose: at 0.30 damaged bodies read Mend for a third of a fight
    if (s === 'Mend') e += hurt * 0.10;
    // THE BELIEF IS A PRIOR OVER THE FOUR PAIRS (coupling.js): which corner of the
    // quadrilateral the body thinks it is in before this frame's chemistry is read.
    // It is worth less than the reading, on purpose — the chemistry decides and the
    // belief only breaks ties between the two halves of a pair.
    if (ctx.prior) e += ((ctx.prior[PAIR_OF[s]] === undefined ? 0.25 : ctx.prior[PAIR_OF[s]]) - 0.25) * PRIOR_W;
    out[s] = clamp01(e);
  }
  return out;
}

// One pass of the algebra over all eight states: a state's score is its own
// reading plus the readings of the two states the relation says it is made of.
// This is the whole decision rule — no thresholds, no order, no special cases.
export function scores(e) {
  const out = {};
  for (const s of STEPS) {
    const [x, y] = ROWS[s];
    out[s] = e[s] + TERM * ((e[x] || 0) + (e[y] || 0));
  }
  return out;
}

// Which half of which pair this body is in.
export function pick(affect, ctx = {}) {
  const e = evidence(affect, ctx);
  const v = scores(e);
  const a = deficits(affect);

  // at rest every state ties; Repose is the state a body holds when nothing is
  // happening, so it gets the smallest possible head start to break that tie
  v.Repose = (v.Repose || 0) + 0.01;

  let step = 'Repose';
  let top = -Infinity;
  for (const s of STEPS) {
    if (v[s] > top + 1e-9) { top = v[s]; step = s; }
  }

  // A QUIET FRAME IS NOT A DECISION.
  //
  // Most frames of a fight read zero on all six channels — the body is between
  // exchanges, and every channel is at or below where a resting body sits. There
  // is no direction in a zero vector, so every state ties, and the tie-break above
  // handed those frames to Repose: 44% of the fight, which made the rest state look
  // like half the vocabulary. Nothing in a quiet frame says Repose, so the loop
  // reports the frame as quiet and the brain holds the state it is already in,
  // decaying back to rest (see LoopBrain).
  let magnitude = 0;
  for (const k of CHANNELS) magnitude += a[k] * a[k];
  const quiet = magnitude < 1e-6;

  const pair = PAIRS.find((p) => p.includes(step)) || [step, step];
  return {
    step,
    quiet,
    pair: `${pair[0]}/${pair[1]}`,
    complement: pair[0] === step ? pair[1] : pair[0],
    shape: SHAPE[step],
    vote: +top.toFixed(3),
    pressure: +top.toFixed(3),
    read: {
      arousal: +a.arousal.toFixed(3),
      stress: +a.stress.toFixed(3),
      uninhibited: +a.uninhibited.toFixed(3),
      detached: +a.detached.toFixed(3),
      sluggish: +a.sluggish.toFixed(3),
      unsteady: +a.unsteady.toFixed(3),
    },
    evidence: e,
    scores: v,
  };
}

// A brain that runs the loop over another brain.
//
// It does not replace the bot: it reads the bot's own command object and bends
// the feet with it. A body that has decided to Repose or Submit backs out of the
// exchange, which is the movement the ring was missing — two bots in the same air
// trading cuts until the bell. A body that decides to Subvert steps round the
// line instead of into it.
export class LoopBrain {
  constructor(inner, { decay = 0.6, pin = null } = {}) {
    this.inner = inner;
    this.t = 0;
    // how fast a held state loses commitment while nothing is up, per second
    this.decay = decay;
    // A PINNED LOOP IS AN INSTRUMENT, NOT A BOT. When `pin` names a state the loop
    // stops deciding and holds it, so a trial can vary the feet alone: the same
    // brains, the same chemistry, one state, and no switch to explain a result.
    this.pin = pin;
    this.affect = affect_of(null);
    // behaviour and chemistry: the belief this body holds over the four pairs. It is
    // read every frame and written back into the body's own kernel (coupling.js).
    this.belief = new Belief();
    this._hp = null;
    const first = pick(this.affect, {});
    this.loop = { ...first };
    this.holds = { step: first.step, since: 0, switches: 0 };
  }

  reset() {
    if (this.inner && this.inner.reset) this.inner.reset();
    this.t = 0;
    this.belief = new Belief();
    this._hp = null;
    this.holds = { step: this.holds.step, since: 0, switches: 0 };
  }

  // how often this body has changed state in the loop
  get committed() { return this.holds.switches; }

  axes(self, foe, dt) {
    const a = this.inner.axes(self, foe, dt);
    const chem = self && self.tissue && self.tissue.chem;
    this.t += dt;

    if (chem && chem.metrics) {
      this.affect = affect_of(chem);

      // ---- BEHAVIOUR AND CHEMISTRY, IN BOTH DIRECTIONS --------------------
      // The kernel is wrapped first, so the body's chemistry from this frame on
      // carries the belief the last frames put into it. Then this frame's chemistry
      // is read, the posterior updated on it, and a hit — a reaction — breaks the
      // reinforcement the body was building.
      attach(chem, this.belief);
      const dec = deficits(this.affect);
      this.belief.observe({ heat: dec.arousal, stress: dec.stress, load: dec.sluggish }, dt);
      const hp_now = self.tissue.hp();
      if (this._hp !== null && hp_now < this._hp - 0.4) {
        // how hard the news landed, in hp: a scrape is a nudge, a cut is a break
        this.belief.break(Math.min(1, (this._hp - hp_now) / 8));
      }
      this._hp = hp_now;

      const line = foe && foe.hands
        ? foe.hands.find((h) => h.phase === 'windup' || h.phase === 'extend')
        : null;
      const open = foe && foe.hands
        ? foe.hands.some((h) => h.phase === 'recover')
        : false;
      let next = pick(this.affect, {
        hp: self.tissue.hp(),
        foe_hp: foe && foe.tissue ? foe.tissue.hp() : 100,
        lane: self.lane,
        foe_winding: !!line,
        foe_open: open,
        prior: this.belief.posterior,
      });

      // the laboratory pin: hold one state and ignore what the chemistry chose
      if (this.pin) next = { ...next, step: this.pin, shape: SHAPE[this.pin], quiet: false };

      // The switch counter: a body that has changed state does not change again
      // for a smaller reason than it changed last time. Without this the loop
      // flickers between two states whose scores are within noise of each other.
      const incumbent = this.loop.step;
      const now = incumbent === next.step ? this.loop.vote : 0;
      const margin = 0.04 * Math.min(this.holds.switches, 4);
      if (next.quiet) {
        // NOTHING IS UP, SO COMMITMENT DECAYS.
        //
        // A quiet stretch holds the last state, which is right for the second
        // after an exchange ends and wrong for a whole lull: held indefinitely it
        // became the biggest single share of a fight (Realign, 37% against its own
        // 13% of the sweep). The held vote decays toward the rest state's own
        // reading at this.decay per second, and when it reaches it the body settles
        // into rest instead of carrying the last decision through the lull.
        if (this.loop.step === next.step) {
          // already settled: nothing to decay toward, and re-settling every frame
          // is how the switch counter walked up into the thousands
        } else {
          const held = Math.max(0, (this.loop.vote || 0) - this.decay * dt);
          if (held <= next.vote) {
            this.loop = next;
            this.holds = { step: next.step, since: this.t, switches: this.holds.switches + 1 };
          } else {
            this.loop = { ...this.loop, vote: held };
          }
        }
      } else if (next.step !== incumbent && next.vote > now + margin) {
        this.holds = { step: next.step, since: this.t, switches: this.holds.switches + 1 };
        this.loop = next;
      } else if (next.step === incumbent) {
        this.loop = next;
      }
    }

    // the action is a vote for itself: whatever the loop settled on is the corner
    // the prior grows in, which is what keeps a body being the body it is
    this.belief.reinforce(PAIR_OF[this.loop.step] || 'engage', this.loop.step);

    const s = this.loop.shape;
    // THE GUARD IS A COMMAND, NOT A NUMBER IN A TABLE. A state that means hold or
    // repair puts the hands up, and the body reads that as a stance guard (body.js):
    // Mend covers 24% of a blow, Repose 27%. Without this line guard only damped
    // the stride, and Mend took every cut full.
    if (self) self.want_guard = s.guard;
    if (a && self && !self.roll && self.snare <= 0) {
      // THE FEET ARE NOT THE HANDS.
      //
      // This used to run only while the hands were idle, so on screen a body in
      // Tend or Rebuke stood still for the whole exchange: a cut occupies the hands
      // for windup, extend and recovery almost back to back, and the loop's feet
      // were locked out of exactly the frames the decision was about. Only a roll or
      // a snare stops the loop reaching the feet now.
      const clampx = (v) => (v < -1 ? -1 : v > 1 ? 1 : v);
      // ADVANCE IS FORWARD, AND FORWARD IS THE FOE'S SIDE.
      //
      // `a.x` is a world direction: the brain writes "the foe is at +x, walk at +x".
      // `s.advance` means "walk in" — toward the foe — so the state's command has
      // to be written on that same axis. Multiplying by `self.facing` was wrong
      // twice over: it is the body's facing, not the side of the foe, and a body
      // turns — after a bind or a cross-up it can point away from its foe. Measured
      // over 24 matches at open range that conversion made Tend the one state that
      // closed at NEGATIVE speed (Tend -0.333 m/s against Submit's +0.358): the
      // press was walking out of the ring. The direction to the foe is used
      // instead, with facing only as the fallback for two bodies on top of each
      // other, where there is no side to choose.
      const fwd = foe && Number.isFinite(foe.x) && Number.isFinite(self.x)
        ? (Math.sign(foe.x - self.x) || (self.facing === -1 ? -1 : 1))
        : (self.facing === -1 ? -1 : 1);
      // guard: a guarding state does not lunge into the exchange
      const want = s.advance * fwd * (1 - 0.45 * s.guard);
      // THE STATE OWNS MOST OF THE STRIDE — BUT NOT ALL OF IT.
      //
      // A nudge was invisible: a brain walking in at +1.0 with a Submit −0.9 nudge
      // still walks in at 0.6, and the ring measured exactly that, both bodies
      // "yielding" while the gap closed at 0.79 m/s. Three quarters of the command,
      // measured next, froze the fight instead: two bodies in Submit stood at 3.1 m
      // for a whole round because neither brain could close at all. What is left is
      // a state that clearly changes the range without cancelling the brain's own
      // spacing: 55% of the walk while the hands are free, 65% of it while they are
      // committed — so the same body closes on a Tend and gives ground on a Submit
      // inside the same exchange. At 40% the loop lost every open-range argument to
      // a brain walking in at full stick and the ordering came out scrambled.
      const share = self.hands_idle ? 0.55 : 0.65;
      const walk = a.x || 0;
      // A YIELD GIVES GROUND; IT DOES NOT MERELY CANCEL THE APPROACH.
      //
      // Blending left 45% of a brain walking in at full stick in the command, and
      // that is enough to cancel a −0.7 advance outright. Pinned, Mend measured
      // −0.02 m/s and Submit −0.04: the two states whose whole point is to give
      // ground stood still, because 0.45 × (+1.0) eats 0.55 × (−0.45) and leaves a
      // fifth of a step forward. So in a state that means give up the line the
      // brain's walk IN is not a vote at all — only its walk OUT is kept — and the
      // state's own sign decides the stride.
      //
      // WHICH STATES GIVE GROUND IS NOT "ALL OF THE NEGATIVE ONES". Repose's
      // advance is -0.3 but its name is hold-and-let-them-come: sending it into
      // this branch disengaged both bots, and the ring ran the full 94 s clock with
      // no KO, Repose at 69.5% of frames and Mend and Rebuke never picked at all.
      // Mend (-0.7) and Submit (-0.9) are the two that mean give up the line, so
      // they are the two that may overrule a brain walking in.
      //
      // …and kept on the side the body is on. `walk` is a world direction, so a
      // bare Math.min(0, walk) throws away the LEFT body's walk in and the RIGHT
      // body's walk out: measured pinned, the left retreated at -0.11 m/s while the
      // same state on the right retreated at +0.14. Rotating into the body's own
      // side before the clamp and back out after it is what makes a mirror a
      // mirror.
      //
      // A WITHDRAWAL, NOT A ROUT. At 0.9 of the state's own command the two bodies
      // that both yield separated to the walls (6.2-6.4 m) and the ring filled with
      // standoff, which the loop reads as drive deficit and nothing else: Realign
      // went from a quarter to 36.4% of decided frames and the guard caught it. 0.6
      // still overrules a brain walking in, and leaves a pair that both give ground
      // inside the distance where they can be picked apart.
      const back = Math.min(0, walk * fwd) * fwd;
      a.x = clampx(s.advance <= -0.5
        ? (back * 0.25 + want * 0.6)
        : (walk * (1 - share) + want * share));

      // A BODY TRAVELS ON ITS FEET, NOT ON ITS INTENT.
      //
      // body.js moves the mass inside `if (!f.planted)` — the stride is the free
      // leg dragging the chassis after it, and a planted body goes nowhere however
      // the stick is held. A brain that is mid-cut is not lifting feet, so the loop
      // could set a.x to anything at all during an exchange and the bodies would
      // stand still: measured in the ring, `Submit vs Submit` still closed at
      // 0.79 m/s because both were walking in on the inner brain's own gait.
      //
      // ONLY WHILE THE HANDS ARE BUSY. While they are free the brain is walking on
      // its own, and a second gait on top of it double-steps the stance: loop and
      // brain pull the same planted foot in the same frame and the body stutters
      // instead of striding. The loop only needs to supply a step in the frames the
      // brain supplies none — which are exactly the committed ones.
      // THE SHUFFLE STANDS DOWN UNDER THE GAIT. The keys exist for the walk
      // the body had before the physique's stride - a body whose mass only
      // moved on the free leg's drag. The stride owns the walk now, and a
      // key from this schedule reads as MANUAL in the gait's own gate: the
      // gait drops, the phase rewinds to 0.5, and the stride never reaches
      // its swing window. Measured on the Tend walk: the shuffle pulsed
      // every 0.17 s while the hands were busy, the gait died at 0.717 s
      // and 0.9 s (keys a.lf/a.rf), the phase sat rewound in the closing
      // window for the whole bout, the COM ran 0.7-1.5 m/s past the sole
      // with nothing stepping, and the body folded root -0.02 -> -1.5. A
      // gait that is walking IS the step supply. The legacy lift stays for
      // a body the gait cannot carry.
      if (!self.hands_idle && !a.lf && !a.rf && Math.abs(want) > 0.25
        && !(self.physique && self.physique.gaitOn)) {
        this.gait_t = (this.gait_t || 0) + dt;
        if (this.gait_t >= 0.17) {
          this.gait_t = 0;
          this.gait_foot = this.gait_foot === 1 ? 0 : 1;
          if (this.gait_foot === 1) a.lf = true; else a.rf = true;
        }
      }
      if (this.loop.step === 'Realign') {
        // realign walks BACK TO THE MIDDLE, never further out: a body left to
        // step away from its own lane never comes back, and the loop then keeps
        // picking Realign — which is how both bots ended up circling each other
        const lane = self.lane || 0;
        if (Math.abs(lane) > 0.08) { a.sx = -Math.sign(lane); a.strafe = true; }
      } else if (s.lateral && Math.abs(self.lane || 0) < 0.55) {
        a.sx = 1;
        a.strafe = true;
      }
    }
    return a;
  }
}

export default LoopBrain;
