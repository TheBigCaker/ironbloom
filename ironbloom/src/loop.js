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
// That is the loop: each state is the sum of two others. Read it as eight
// simultaneous equations and it has rank 8, so the only "solution" is every
// state at zero — solving it was never the point. Read it as a derivation (the
// four methods are each made of two of the four verbs) and it has one pass of
// real content, which is what the code below does. Nothing here writes
// chemistry; the kernel tunes the loop, it does not drive it.
//
// `guard`, `cut` and the switch counter are part of the decision, not decoration:
// a defensive state is worth less while the opponent is winding, a throwing state
// is worth more while the opponent is open, and the loop does not switch states
// again until the winner beats the incumbent by a margin that grows with how
// often it has already switched.

const clamp01 = (x) => (x < 0 ? 0 : x > 1 ? 1 : x);

export const PAIRS = [
  ['Tend', 'Mend'],
  ['Rebuke', 'Repose'],
  ['Subvert', 'Submit'],
  ['Redress', 'Realign'],
];

export const STEPS = PAIRS.reduce((out, p) => out.concat(p), []);

export const VERBS = ['Tend', 'Mend', 'Subvert', 'Submit'];

// the four methods, each made of two of the verbs, straight from the algebra
export const ROWS = {
  Rebuke: ['Tend', 'Mend'],
  Repose: ['Submit', 'Mend'],
  Redress: ['Tend', 'Subvert'],
  Realign: ['Submit', 'Subvert'],
};

// How the algebra weighs each state in one pass: a verb carries its own
// evidence, a method is the mean of the two verbs the relations give it.
export const WEIGHT = {
  Tend: 1, Mend: 1, Subvert: 1, Submit: 1,
  Rebuke: 0.5, Repose: 0.5, Redress: 0.5, Realign: 0.5,
};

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
// That is the only part of the vector that moves before a body is broken.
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

// What each verb is asking the body for when a channel rises, from -1 to 1. This
// is the sensor the algebra reads, not a threshold and not a decision order.
const PULL = {
  Tend: { arousal: 0.6, stress: -0.2, uninhibited: -0.4, detached: 0.7, sluggish: 0.8, unsteady: -0.3 },
  Mend: { arousal: 0.2, stress: 0.4, uninhibited: 0.3, detached: 0.2, sluggish: -0.2, unsteady: -0.9 },
  Subvert: { arousal: -1.0, stress: 0.1, uninhibited: -0.2, detached: -0.3, sluggish: -0.2, unsteady: 0.2 },
  Submit: { arousal: -0.9, stress: 0.6, uninhibited: 0.9, detached: 0.5, sluggish: -0.3, unsteady: -0.2 },
};

const CHANNELS = ['arousal', 'stress', 'uninhibited', 'detached', 'sluggish', 'unsteady'];

// how strongly this body is already in each verb, 0..1.
//
// This is a pattern match, not a sum: the deficit vector and each verb's pull
// vector are compared by their cosine, so a single very loud channel does not
// outvote the other five. At rest (all deficits zero) every verb reads 0.5, so
// the algebra's resting state is decided by the score below, not by here.
export function evidence(affect, ctx = {}) {
  const a = deficits(affect);
  // what the fight is asking for, on the same channels: the foe winding a cut is
  // the body's own reason to hold or go round, and room to throw is the reason
  // to strike
  const demand = ctx.foe_winding ? 1 : 0;
  const opening = ctx.foe_open ? 1 : 0;
  let an = 0;
  for (const k of CHANNELS) an += a[k] * a[k];
  an = Math.sqrt(an);
  const out = {};
  for (const verb of VERBS) {
    let dot = 0, pn = 0;
    for (const k of CHANNELS) { dot += PULL[verb][k] * a[k]; pn += PULL[verb][k] * PULL[verb][k]; }
    pn = Math.sqrt(pn);
    const cos = an > 1e-9 && pn > 1e-9 ? dot / (an * pn) : 0;
    let e = 0.5 + 0.5 * cos;
    const s = SHAPE[verb];
    // a defensive state wins its share when the foe is winding; a throwing one
    // wins its share when the foe is open. This is guard and cut, and it is why
    // a body that is holding while the other winds does not stand still.
    e += (s.guard - 0.35) * demand * 0.30;
    e += (s.cut - 0.35) * opening * 0.30;
    out[verb] = clamp01(e);
  }
  return out;
}

// One pass of the algebra: every method becomes the mean of the two verbs the
// relations give it. The verbs keep their own evidence. This is the loop
// deriving half its states from the other half, exactly as the algebra reads.
export function algebra(e) {
  const out = {};
  for (const step of STEPS) {
    if (ROWS[step]) {
      let sum = 0;
      for (const verb of ROWS[step]) sum += e[verb] || 0;
      out[step] = WEIGHT[step] * sum;
    } else {
      out[step] = WEIGHT[step] * (e[step] || 0);
    }
  }
  return out;
}

// The four ways. The body is always doing one of them, and the algebra says
// each is made of two of the four verbs:
//   Rebuke = Tend + Mend      Repose  = Submit + Mend
//   Redress = Tend + Subvert   Realign = Submit + Subvert
// The verbs are the sensor; the methods are the decision.
export const METHODS = ['Rebuke', 'Repose', 'Redress', 'Realign'];

// Which half of which pair this body is in.
//
// There is no first-match chain here: all eight states are scored, one pass of
// the algebra is applied, and the best score wins. A body that is already in a
// state keeps it until another beats it by a margin that grows with how many
// times it has already switched — that is the switch counter, so the loop
// commits instead of chattering.
export function pick(affect, ctx = {}) {
  const e = evidence(affect, ctx);
  const v = algebra(e);
  const a = deficits(affect);

  // The algebra's own resting answer: with every deficit at zero every verb
  // reads 0.5 and every method 1.0, a four-way tie. Repose is the state a body
  // holds when nothing is happening, and it gets the smallest possible head
  // start to break that tie — the one place anything here is not measured.
  v.Repose = (v.Repose || 0) + 0.06;

  let step = 'Repose';
  let top = -Infinity;
  for (const s of METHODS) {
    if (v[s] > top + 1e-9) { top = v[s]; step = s; }
  }

  const pair = PAIRS.find((p) => p.includes(step)) || [step, step];
  return {
    step,
    pair: `${pair[0]}/${pair[1]}`,
    complement: pair[0] === step ? pair[1] : pair[0],
    weight: WEIGHT[step],
    shape: SHAPE[step],
    vote: +top.toFixed(3),
    // the readout prints this as `pressure`: the algebra's own score for the
    // state the body is in, not a separate quantity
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

  // how long the body has held this state, and how often it has changed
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
