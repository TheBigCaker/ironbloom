// THE DUAL LOOP.
//
// Eight states in four opposed pairs. Every action a body can take is one half of
// a pair, and the other half is what it would be if the body's chemistry were
// pushing the other way:
//
//   Tend    / Mend      engage and press   / repair and recover
//   Rebuke  / Repose    strike the line    / hold and let them come
//   Subvert / Submit    go round the line  / yield the line
//   Redress / Realign   correct the stance / correct the position
//
// The algebra the loop obeys, with the eight letters:
//
//   T = B + D      M = B + A      B = T + M      P = S + M
//   D = T + V      A = S + V      V = P + D      S = P + A
//
// Solving it with Mend fixed at 1 gives the loop's weights:
// T = 1,  B = 2,  M = 1,  A = -1,  D = -1,  V = -2,  P = -1,  S = -2.
// Read back through the names: Tend and Mend carry the same weight, one engaged
// and one repairing, and the states that go round or under a line (Subvert,
// Submit, Repose) sit on the negative side, which is why they pull a body off the
// straight approach instead of into it.
//
// The kernel does not drive the loop; it tunes it. Nothing here writes chemistry.

const clamp01 = (x) => (x < 0 ? 0 : x > 1 ? 1 : x);

export const PAIRS = [
  ['Tend', 'Mend'],
  ['Rebuke', 'Repose'],
  ['Subvert', 'Submit'],
  ['Redress', 'Realign'],
];

export const STEPS = PAIRS.reduce((out, p) => out.concat(p), []);

// the solved loop weights
export const WEIGHT = {
  Tend: 1, Mend: 1, B: 2, A: -1,
  Rebuke: 1, Repose: 1, D: -1, V: -2,
  Subvert: 1, Submit: 1, P: -1, S: -2,
  Redress: 1, Realign: 1,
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

// Which half of which pair this body is in.
export function pick(affect, ctx = {}) {
  const a = deficits(affect);
  const hp = typeof ctx.hp === 'number' ? ctx.hp : 100;
  const foe_hp = typeof ctx.foe_hp === 'number' ? ctx.foe_hp : 100;
  const lane = typeof ctx.lane === 'number' ? ctx.lane : 0;
  const winding = !!ctx.foe_winding;

  const hurting = hp < 45 || hp < foe_hp - 22;
  const pressure = a.arousal + a.stress - a.unsteady;

  let step;
  if (winding && a.unsteady < 0.3 && a.arousal > 0.1) step = 'Redress';
  else if (hurting && a.stress > 0.25) step = 'Submit';
  else if (hurting) step = 'Mend';
  else if (Math.abs(lane) > 0.4) step = 'Realign';
  else if (a.arousal > 0.5 && a.sluggish < 0.3) step = 'Rebuke';
  else if (a.uninhibited > 0.35 && a.arousal < 0.35) step = 'Repose';
  else if (a.sluggish > 0.25) step = 'Subvert';
  else if (a.detached > 0.15) step = 'Tend';
  else if (a.unsteady > 0.4) step = 'Mend';
  else step = pressure > 0.2 || a.arousal > 0.25 ? 'Tend' : 'Repose';

  const pair = PAIRS.find((p) => p.includes(step)) || [step, step];
  return {
    step,
    pair: `${pair[0]}/${pair[1]}`,
    complement: pair[0] === step ? pair[1] : pair[0],
    weight: WEIGHT[step],
    shape: SHAPE[step],
    pressure: +pressure.toFixed(3),
    read: {
      arousal: +a.arousal.toFixed(3),
      stress: +a.stress.toFixed(3),
      uninhibited: +a.uninhibited.toFixed(3),
      detached: +a.detached.toFixed(3),
      sluggish: +a.sluggish.toFixed(3),
      unsteady: +a.unsteady.toFixed(3),
    },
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
    this.loop = {
      step: 'Tend', pair: 'Tend/Mend', complement: 'Mend',
      weight: 1, shape: SHAPE.Tend, pressure: 0,
      read: { arousal: 0, stress: 0, uninhibited: 0, detached: 0, sluggish: 0, unsteady: 0 },
    };
    this.affect = affect_of(null);
    this.holds = { step: 'Tend', since: 0, switches: 0 };
  }

  reset() {
    if (this.inner && this.inner.reset) this.inner.reset();
    this.t = 0;
    this.holds = { step: this.loop.step, since: 0, switches: 0 };
  }

  axes(self, foe, dt) {
    const a = this.inner.axes(self, foe, dt);
    const chem = self && self.tissue && self.tissue.chem;
    this.t += dt;

    if (chem && chem.metrics) {
      this.affect = affect_of(chem);
      const line = foe && foe.hands
        ? foe.hands.find((h) => h.phase === 'windup' || h.phase === 'extend')
        : null;
      const next = pick(this.affect, {
        hp: self.tissue.hp(),
        foe_hp: foe && foe.tissue ? foe.tissue.hp() : 100,
        lane: self.lane,
        foe_winding: !!line,
      });
      if (next.step !== this.loop.step) {
        this.holds = { step: next.step, since: this.t, switches: this.holds.switches + 1 };
      }
      this.loop = next;
    }

    const s = this.loop.shape;
    if (a && self && self.hands_idle && !self.roll) {
      a.x = Math.max(-1, Math.min(1, (a.x || 0) + s.advance * 0.45));
      if (this.loop.step === 'Realign') {
        // realign walks BACK TO THE MIDDLE, never further out: a body left to step
        // away from its own lane never comes back, and the loop then keeps picking
        // Realign — which is how both bots ended up circling each other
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
