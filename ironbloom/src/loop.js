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

const clamp01 = (x) => (x < 0 ? 0 : x > 1 ? 1 : x);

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

// Four of the six clusters (inhibit, bond, drive, stable) sit ON their clamp at
// the kernel's baseline and stay there until the body degrades: the raw sums are
// well over 1.0 at rest because the species they read live on very different
// scales (testosterone reaches 78, sodium 140). Measured on a fresh kernel after
// 20 s at baseline: arousal 0.000, stress 0.000, inhibit 1.000, bond 1.000,
// drive 1.000, stable 1.000. So the loop reads the DEFICIT side of those four —
// what the body has lost — and the LEVEL of the two that start at zero and rise.
export function deficits(affect) {
  return {
    arousal: clamp01(affect.a_arous),
    stress: clamp01(affect.c_str),
    uninhibited: clamp01(1 - affect.g_inh),
    detached: clamp01(1 - affect.o_bond),
    sluggish: clamp01(1 - affect.d_drv),
    unsteady: clamp01(1 - affect.s_stab),
  };
}

const CHANNELS = ['arousal', 'stress', 'uninhibited', 'detached', 'sluggish', 'unsteady'];

// What each of the eight states asks the body for when a channel rises. Each row
// is one state's own signature across the six deficits; they are spread on
// purpose, because eight states that share a signature cannot be told apart.
//
// A row made of several strong negatives at once is cheap to tell apart and
// expensive to reach: a body has to be several extreme things together before it
// lands there, so it holds almost none of the sweep. Subvert, Realign and Repose
// were written that way and held 0.5%, 1.0% and 3.0%; each now leads on the
// channel that actually defines it and lets the rest of the row spread.
export const PULL = {
  // engage and press: driven, bonded, and low on stability
  Tend: { arousal: 0.6, stress: -0.3, uninhibited: -0.2, detached: 0.8, sluggish: 0.9, unsteady: -0.4 },
  // repair and recover: hurt and shaken, not aroused
  Mend: { arousal: -0.6, stress: 0.8, uninhibited: 0.1, detached: 0.1, sluggish: -0.5, unsteady: 0.8 },
  // strike the line: hot, stressed, and not yielding
  Rebuke: { arousal: 0.9, stress: 0.5, uninhibited: -0.6, detached: -0.4, sluggish: 0.1, unsteady: -0.5 },
  // hold and let them come: uninhibited and slack, no heat. Widened when the two
  // rows below moved into its corner of the sweep and cut it to 1.4%: it is the
  // release of all inhibition that defines Repose, so that channel leads and the
  // rest of the row is allowed to spread.
  Repose: { arousal: -0.3, stress: -0.6, uninhibited: 1.6, detached: -0.3, sluggish: -0.6, unsteady: -0.3 },
  // go round the line: off balance, unbound, no heat. Off balance is the axis it
  // leads on now. Narrow rows are cheap to tell apart and expensive to reach.
  Subvert: { arousal: -0.3, stress: -0.6, uninhibited: -0.3, detached: 1.2, sluggish: 0.0, unsteady: 1.6 },
  // yield the line: overtaxed, uninhibited, and unable to hold a stance. The
  // stress and inhibit channels are weighted up and the drive channel down on
  // purpose: spread evenly this row matched half the grid and swallowed states
  // that have a narrower signature.
  Submit: { arousal: -0.7, stress: 2.0, uninhibited: 1.4, detached: 0.5, sluggish: -0.6, unsteady: 0.2 },
  // correct the stance: driven but unsteady, and not detached
  Redress: { arousal: 0.2, stress: -0.6, uninhibited: -0.1, detached: -0.7, sluggish: 0.7, unsteady: 0.6 },
  // correct the position: bonded and slack, no drive, no heat. The old row was
  // four strong negatives at once — a body would have to be thirsty, unsteady and
  // detached together to reach it, which is 1.0% of the sweep. Bonded is what
  // Realign actually is; the rest of the row only has to not contradict it.
  Realign: { arousal: -0.9, stress: 0.0, uninhibited: 0.0, detached: 0.9, sluggish: 0.3, unsteady: 0.0 },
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

  // At rest every state is exactly tied, because every state reads 0.5 and every
  // relation sums to 1.5. Repose is the state a body holds when nothing is
  // happening; it gets the smallest possible head start to break that tie.
  v.Repose = (v.Repose || 0) + 0.01;

  let step = 'Repose';
  let top = -Infinity;
  for (const s of STEPS) {
    if (v[s] > top + 1e-9) { top = v[s]; step = s; }
  }

  const pair = PAIRS.find((p) => p.includes(step)) || [step, step];
  return {
    step,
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
  constructor(inner) {
    this.inner = inner;
    this.t = 0;
    this.affect = affect_of(null);
    const first = pick(this.affect, {});
    this.loop = { ...first };
    this.holds = { step: first.step, since: 0, switches: 0 };
  }

  reset() {
    if (this.inner && this.inner.reset) this.inner.reset();
    this.t = 0;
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
      const line = foe && foe.hands
        ? foe.hands.find((h) => h.phase === 'windup' || h.phase === 'extend')
        : null;
      const open = foe && foe.hands
        ? foe.hands.some((h) => h.phase === 'recover')
        : false;
      const next = pick(this.affect, {
        hp: self.tissue.hp(),
        foe_hp: foe && foe.tissue ? foe.tissue.hp() : 100,
        lane: self.lane,
        foe_winding: !!line,
        foe_open: open,
      });

      // The switch counter: a body that has changed state does not change again
      // for a smaller reason than it changed last time. Without this the loop
      // flickers between two states whose scores are within noise of each other.
      const incumbent = this.loop.step;
      const now = incumbent === next.step ? this.loop.vote : 0;
      const margin = 0.04 * Math.min(this.holds.switches, 4);
      if (next.step !== incumbent && next.vote > now + margin) {
        this.holds = { step: next.step, since: this.t, switches: this.holds.switches + 1 };
        this.loop = next;
      } else if (next.step === incumbent) {
        this.loop = next;
      }
    }

    const s = this.loop.shape;
    if (a && self && self.hands_idle && !self.roll) {
      // guard: a guarding state does not lunge into the exchange
      a.x = Math.max(-1, Math.min(1, (a.x || 0) + s.advance * 0.45 * (1 - 0.45 * s.guard)));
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
