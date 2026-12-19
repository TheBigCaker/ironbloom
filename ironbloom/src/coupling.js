// Behaviour ⇄ chemistry.
//
// The loop reads the body's chemistry and picks a state from it. This file closes
// the other direction: the state the loop is holding writes back into the kernel's
// own inputs, so what a body is doing becomes part of what a body is made of, and
// the next frame's decision is read off a chemistry the last decision helped shape.
//
// THE QUADRILATERAL, IN THREE DIMENSIONS. Four policies — the four pairs — are the
// four corners of a tetrahedron in the three axes the chemistry moves along: heat
// (a_arous deficit), stress (c_str deficit), load (d_drv deficit). The corners are
// (±1, ±1, ±1) with a positive sign product, the only way to put four points
// equidistant from each other in three axes:
//
//   engage   (+1, +1, +1)  Tend / Mend      press or repair
//   line     (+1, -1, -1)  Rebuke / Repose  strike or hold
//   round    (-1, +1, -1)  Subvert / Submit go round or yield
//   posture  (-1, -1, +1)  Redress / Realign correct stance or place
//
// WHICH CORNER GETS WHICH PAIR IS A CHOICE, NOT A MEASUREMENT. The pairs' measured
// signatures (PULL in loop.js) do not fall on four separated regions, so no
// tetrahedron can be fitted to them; the corners are placed by what each pair does,
// and that assignment is the open question (§12).
//
// posterior ∝ prior × likelihood, a Gaussian on the squared distance, so one axis
// out cannot outvote the other two. Two updates move the prior: an ACTION raises
// the corner it is in (self-reinforcement, with a decay to uniform underneath), and
// a REACTION — being struck — crosses the quadrilateral's other diagonal and flattens
// the prior toward uniform, which is Bayes saying the evidence no longer separates
// the corners.

export const KEYS = ['engage', 'line', 'round', 'posture'];

export const CORNERS = {
  engage: [1, 1, 1],
  line: [1, -1, -1],
  round: [-1, 1, -1],
  posture: [-1, -1, 1],
};

export const PAIR_OF = {
  Tend: 'engage', Mend: 'engage',
  Rebuke: 'line', Repose: 'line',
  Subvert: 'round', Submit: 'round',
  Redress: 'posture', Realign: 'posture',
};

// the other diagonal of the quadrilateral: 0↔2, 1↔3
export const OPPOSITE = { engage: 'round', round: 'engage', line: 'posture', posture: 'line' };

const UNIFORM = 0.25;
// the states whose job is to stop the exchange rather than make it
const REPAIR = new Set(['Mend', 'Realign']);
const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);

export class Belief {
  constructor({ sigma = 0.9, gain = 0.9, decay = 0.45, mix = 0.55 } = {}) {
    this.sigma = sigma;
    this.gain = gain;
    this.decay = decay;
    this.mix = mix;
    this.prior = { engage: UNIFORM, line: UNIFORM, round: UNIFORM, posture: UNIFORM };
    this.posterior = { ...this.prior };
    this.likelihood = { ...this.prior };
    this.holding = null;
    this.step = null;
  }

  // axes: heat, stress, load, each 0..1 as the loop reads them
  observe(axes, dt = 0) {
    const f = [2 * clamp(axes.heat, 0, 1) - 1, 2 * clamp(axes.stress, 0, 1) - 1, 2 * clamp(axes.load, 0, 1) - 1];
    const denom = 2 * this.sigma * this.sigma;
    let z = 0;
    for (const k of KEYS) {
      const c = CORNERS[k];
      let d2 = 0;
      for (let i = 0; i < 3; i++) d2 += (f[i] - c[i]) * (f[i] - c[i]);
      const l = Math.exp(-d2 / denom);
      this.likelihood[k] = l;
      this.posterior[k] = (this.prior[k] || 0) * l;
      z += this.posterior[k];
    }
    // a frame with no direction at all is not evidence: keep the prior
    if (z <= 1e-12) {
      for (const k of KEYS) this.posterior[k] = this.prior[k];
    } else {
      for (const k of KEYS) this.posterior[k] /= z;
    }
    if (dt > 0) this.move(dt);
    return this.posterior;
  }

  // one tick of the prior: the corner being held votes for itself, everything
  // drifts back toward uniform
  move(dt) {
    const held = this.holding;
    for (const k of KEYS) {
      let p = this.prior[k] || UNIFORM;
      if (k === held) p += this.gain * dt;
      p += (UNIFORM - p) * Math.min(1, this.decay * dt);
      this.prior[k] = p;
    }
    return this.normalise();
  }

  // an action: this corner is what the body is doing now. The state that put it
  // there is kept as well, because a repair is not a press even when they share a
  // corner: Mend and Tend both sit on `engage`, and one of them must not ask its
  // own chemistry for heat.
  reinforce(vertex, step) {
    if (CORNERS[vertex]) this.holding = vertex;
    if (step) this.step = step;
    return this.prior;
  }

  // a reaction: the action it reinforced stops being supported. Mass crosses the
  // other diagonal and the whole thing moves toward uniform.
  break(strength = 0.5) {
    const s = clamp(strength, 0, 1) * this.mix;
    if (s <= 0) return this.prior;
    const next = {};
    for (const k of KEYS) {
      const own = this.prior[k] || UNIFORM;
      const across = this.prior[OPPOSITE[k]] || UNIFORM;
      next[k] = own * (1 - s) + across * s;
      next[k] = next[k] * (1 - 0.5 * s) + UNIFORM * (0.5 * s);
    }
    let z = 0;
    for (const k of KEYS) z += next[k];
    for (const k of KEYS) this.prior[k] = z > 1e-12 ? next[k] / z : UNIFORM;
    this.holding = null;
    this.step = null;
    return this.prior;
  }

  normalise() {
    let z = 0;
    for (const k of KEYS) z += this.prior[k] || 0;
    for (const k of KEYS) this.prior[k] = z > 1e-12 ? (this.prior[k] || 0) / z : UNIFORM;
    return this.prior;
  }

  // What the body is asking of its own chemistry, CENTRED ON ZERO. A belief spread
  // evenly over the four corners asks for nothing: without the centring every body
  // in every state was asking for heat, which is a tax on the fight rather than a
  // voice in it.
  demand() {
    const v = [0, 0, 0];
    for (const k of KEYS) {
      const c = CORNERS[k];
      const w = this.posterior[k] || 0;
      for (let i = 0; i < 3; i++) v[i] += w * (c[i] + 1) / 2;
    }
    return { heat: v[0] - 0.5, stress: v[1] - 0.5, load: v[2] - 0.5 };
  }

  // THE KERNEL'S OWN INPUTS, WITH THE BELIEF ADDED. tissue.js hands the kernel
  // Threat: 0, Reward: 0, Novelty: 0 — the three the chemistry is most sensitive to
  // were never driven at all. Heat is a threat, stress is pain and less safety, and
  // available drive is focused training and breath. The gains are small next to the
  // kernel's own coefficients on purpose: at four times these values the coupling
  // stopped being a voice and became the driver (Tend 5.4% → 44.0%, Realign 14.2% →
  // 0.4%, Submit 6.7% → 0.0%).
  inputs(base = {}) {
    const d = this.demand();
    // A REPAIR IS NOT A PRESS. Mend and Tend share the `engage` corner, and reading
    // the corner alone had Mend asking its own chemistry for heat — a body that is
    // repairing, buying arousal it does not want. On the loop as it shipped, Mend
    // opened the gap by 2.4 mm/s; with the unflipped demand it opened it by 0.15,
    // i.e. the repair state walked back into the exchange. The repair states ask for
    // the opposite of heat: less activity, not more, and no threat at all.
    // The flip is on Threat ONLY. Flipping ActivityDemand too was the runaway: a
    // body in Mend asked for less activity, which lowered its own arousal, which
    // read as the engage corner again, which kept it in Mend — Mend held 27–32% of
    // two of three fights and stopped giving ground at all (−0.00131 m/frame). A
    // repairing body not raising its own alarm is a statement about fear; how much
    // work it asks of itself is the loop's to decide.
    const heat = REPAIR.has(this.step) ? -d.heat : d.heat;
    const out = { ...base };
    out.Threat = clamp((base.Threat || 0) + 0.20 * Math.max(0, heat), 0, 1);
    out.ActivityDemand = clamp((base.ActivityDemand || 0) + 0.10 * d.heat, 0, 1.5);
    out.PainLoad = clamp((base.PainLoad || 0) + 0.10 * Math.max(0, d.stress), 0, 1.2);
    out.SocialSafety = clamp((base.SocialSafety === undefined ? 1 : base.SocialSafety) - 0.08 * Math.max(0, d.stress), 0, 1);
    out.FocusedTraining = clamp((base.FocusedTraining || 0) + 0.12 * Math.max(0, d.load), 0, 1);
    out.BreathDrive = clamp((base.BreathDrive === undefined ? 0.1 : base.BreathDrive) + 0.06 * d.load, 0.05, 1.3);
    return out;
  }
}

// Attach a belief to one body's kernel. Wrapping the INSTANCE keeps chem.js
// verbatim — that file is the ported artefact and nothing in it is allowed to learn
// what a fighter is — and it is the same route pad.js takes to the tissue.
export function attach(chem, belief) {
  if (!chem || !belief || typeof chem.step !== 'function') return chem;
  if (chem.__belief === belief) return chem;
  const raw = chem.step.bind(chem);
  chem.step = (dt, inputs) => raw(dt, belief.inputs(inputs || {}));
  chem.__belief = belief;
  chem.__raw_step = raw;
  return chem;
}

export function detach(chem) {
  if (chem && chem.__raw_step) {
    chem.step = chem.__raw_step;
    delete chem.__belief;
    delete chem.__raw_step;
  }
  return chem;
}

export default Belief;
