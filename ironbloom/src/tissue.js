// THE BODY IS TISSUE.
//
// Everything here descends from Tissue. A fighter is not a rigid stick with joint
// angles: it is bone wrapped in fascia, pulled by muscle strands, fed by vessels,
// switched by nerves and dosed by glands. Movement is what happens when those
// tissues agree.
//
// The order the body obeys is the order the dojo teaches:
//   the hip rotates  →  the knee RELEASES  →  the ankle RELEASES  →  the mass moves
// Nothing reaches. The pelvis turns, and the leg answers because it is tied to it.
// The same chain runs in the arm: shoulder → elbow releases → wrist releases.
//
// A "strand" here is a muscle group, not a fibre: a forearm has two of them, and
// each is its own object with its own force, activation and perfusion.

import { MUSCLE_LIBRARY, fibre_census, muscle_spec, sarcomere_force, SARCOMERE_REST } from './muscle.js';
import { Organ, organ_specs } from './organs.js';
import { frame_of } from './skeleton.js';
import { Chem, CHEM_INDEX } from './chem.js';

const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);
const lerp = (a, b, t) => a + (b - a) * t;

// ---- body tissue classes ---------------------------------------------------
// The interior is built in layers over the bone, and each layer is a class of its
// own: bone, muscle, vessel, gland, nerve, fascia. A body part is a CHILD of its
// class — every vertebra, every belly, every nerve trunk is one object in one of
// these lists — so "what is in the muscle layer" is a question the body can
// answer without being asked about its meshes.
export const LAYER_ORDER = ['bone', 'muscle', 'vein', 'endocrine', 'nerve', 'fascia', 'shared'];

export class TissueClass {
  constructor(id, label, { layer = 0 } = {}) {
    this.id = id;
    this.label = label;
    this.layer = layer;
    this.children = [];   // tissue objects, one per body part
    this.parts = [];      // the scene nodes that draw them, bound by the renderer
  }

  adopt(t) {
    if (t && !this.children.includes(t)) {
      this.children.push(t);
      t.tissue_class = this.id;
      t.parent = this;
    }
    return t;
  }

  // a drawn bone or belly is not a tissue object, but it belongs to the class
  bind(node) {
    if (!node) return node;
    node.userData.tissue_class = this.id;
    this.parts.push(node);
    return node;
  }

  get count() { return this.children.length; }
  get integrity() {
    return this.children.length ? this.children.reduce((n, t) => n + t.integrity, 0) / this.children.length : 1;
  }
  get volume() { return this.children.reduce((n, t) => n + (t.volume || 0), 0); }
}

export class BodyTissueClasses {
  constructor() {
    this.bone = new TissueClass('bone', 'bone', { layer: 1 });
    this.muscle = new TissueClass('muscle', 'muscle', { layer: 2 });
    this.vein = new TissueClass('vein', 'vessel', { layer: 3 });
    this.endocrine = new TissueClass('endocrine', 'endocrine gland', { layer: 4 });
    this.nerve = new TissueClass('nerve', 'nerve', { layer: 5 });
    this.fascia = new TissueClass('fascia', 'fascia', { layer: 6 });
    this.shared = new TissueClass('shared', 'shared (tendon, cartilage, capsule, ligament, skin)', { layer: 7 });
    // the viscera sit deep, under the muscle: the manifesto's organ chart
    this.organ = new TissueClass('organ', 'organ', { layer: 2.5 });
    this.all = [this.bone, this.muscle, this.organ, this.vein, this.endocrine, this.nerve, this.fascia, this.shared];
  }
  of(id) { return this.all.find((c) => c.id === id); }
}

// ---- the base object ------------------------------------------------------
export class Tissue {
  constructor(name, opts = {}) {
    this.name = name;
    this.kind = opts.kind || 'tissue';
    this.volume = opts.volume ?? 1;        // litres, very roughly
    this.blood = 1;                        // perfusion, 0..1
    this.load = 0;                         // current mechanical load, 0..1.5
    this.integrity = 1;                    // 0 = torn
    this.pain = 0;                         // gates endocrine response
  }

  get alive() { return this.integrity > 0; }

  // every tissue is fed: vessels deliver, demand rises with load
  perfuse(dt, supply = 1) {
    const demand = 0.4 + this.load * 0.45;
    this.blood = clamp(this.blood + (supply - this.blood * demand) * dt * 1.9, 0.05, 1);
    this.pain = Math.max(0, this.pain - dt * 0.8);
    return this.blood;
  }

  strain(amount) { this.load = clamp(this.load + amount, 0, 1.5); }
  unload(dt) { this.load = Math.max(0, this.load - dt * 1.5); }
  update(dt, supply = 1) { this.unload(dt); this.perfuse(dt, supply); }
}

// ---- the physical make of a tissue ----------------------------------------
// Every tissue carries its own physical attributes: mass out of its own
// volume at its kind's density, stiffness and damping as a contact partner,
// and the load its kind tolerates before the contact hurts. The numbers are
// the tissue kinds' own, applied once the body is built (a class may keep its
// own more specific constant: the tendon's yield, the bone's load_limit, the
// muscle's 1.06 — those stand).
export const TISSUE_PHYSICS = {
  bone:      { density: 1.90, stiffness: 12,  damping: 0.8,  tolerance: 2.0 },
  muscle:    { density: 1.06, stiffness: 5,   damping: 1.2,  tolerance: 1.5 },
  tendon:    { density: 1.10, stiffness: 10,  damping: 0.6,  tolerance: 1.0 },
  cartilage: { density: 1.10, stiffness: 8,   damping: 0.9,  tolerance: 0.9 },
  capsule:   { density: 1.04, stiffness: 4,   damping: 1.0,  tolerance: 1.0 },
  ligament:  { density: 1.10, stiffness: 6,   damping: 0.7,  tolerance: 1.0 },
  skin:      { density: 0.90, stiffness: 1.5, damping: 0.5,  tolerance: 1.0 },
  fascia:    { density: 0.93, stiffness: 3,   damping: 0.8,  tolerance: 1.0 },
  vein:      { density: 1.06, stiffness: 2,   damping: 1.1,  tolerance: 1.1 },
  nerve:     { density: 1.04, stiffness: 0.8, damping: 1.4,  tolerance: 1.0 },
  endocrine: { density: 1.05, stiffness: 1,   damping: 1.0,  tolerance: 1.0 },
  organ:     { density: 1.06, stiffness: 2.5, damping: 1.1,  tolerance: 1.2 },
  tissue:    { density: 1.00, stiffness: 2,   damping: 1.0,  tolerance: 1.0 },
};

// ---- bone ----------------------------------------------------------------
// Length and a joint. A bone does not move itself; it transmits what muscle and
// gravity put through it, and it has a stop.
export class Bone extends Tissue {
  constructor(name, { length = 0.45, limit = 1.4, load_limit = 5 } = {}) {
    super(name, { kind: 'bone', volume: length * 0.32 });
    this.length = length;
    this.limit = limit;            // radians of articulation
    this.load_limit = load_limit;  // multiples of body weight before it breaks
    this.angle = 0;
    this.joint = name;
  }

  articulate(angle) { this.angle = clamp(angle, -this.limit, this.limit); return this.angle; }

  // the moment a force at this angle puts through the joint
  moment(force) { return force * Math.abs(Math.sin(this.angle + 0.35)) * this.length; }

  bear(force, dt) {
    this.strain(force * 0.1 * dt); // a rate, like every tissue's load
    if (force > this.load_limit) this.integrity = Math.max(0, this.integrity - dt * 2);
    return this.integrity;
  }
}

// ---- muscle --------------------------------------------------------------
// A muscle is a bundle of strands. Each strand has its own activation, its own
// share of the force, and its own perfusion lag. Force falls off when the strand
// is too short or too long, and it needs arterial blood to keep pulling.
export class Muscle extends Tissue {
  constructor(name, { groups = 2, max_force = 1, optimum = 1, lib = null, ...rest } = {}) {
    super(name, { kind: 'muscle', volume: lib ? lib.mass / 1.06 : 0.4 + groups * 0.12, ...rest });
    this.max_force = max_force;
    this.optimum = optimum;
    this.lib = lib;
    this.strands = Array.from({ length: groups }, (_, i) => ({
      i, activation: 0, share: 1 / groups, length: optimum, tone: 0,
    }));
    // The fibres under the strands. Cohorts are simulated, the counts are anatomy:
    // a belly is fascicles → fibres → myofibrils → sarcomeres, and the last of
    // those is a number no phone is going to hold as objects.
    const census = lib ? fibre_census(lib) : null;
    this.fascicles = census ? census.fascicles : 0;
    this.fibres = census ? census.fibres : 0;
    this.myofibrils = census ? census.myofibrils : 0;
    this.sarcomeres = census ? census.sarcomeres : 0;
    this.cohorts = new Float32Array(Math.max(1, Math.min(24, this.fascicles || groups)));
    this.fatigue = 0;
  }

  // what the actin and myosin are doing at the current length, plus titin
  get filament_force() { return sarcomere_force(SARCOMERE_REST); }
  get fibre_activation() {
    if (!this.cohorts.length) return 0;
    let a = 0;
    for (const c of this.cohorts) a += c;
    return a / this.cohorts.length;
  }

  // recruit a strand: proximal fibres take the load before distal ones
  recruit(i, amount, dt, rate = 9) {
    const s = this.strands[i];
    if (!s) return;
    s.activation = lerp(s.activation, clamp(amount, 0, 1), clamp(dt * rate, 0, 1));
  }

  get activation() {
    let a = 0;
    for (const s of this.strands) a += s.share * s.activation;
    return a;
  }

  // force-length: a shortened or overstretched strand cannot pull
  curve(len) { const d = (len - this.optimum) / 0.55; return clamp(1 - d * d * 0.8, 0.05, 1); }

  force(hormone = 1) {
    let f = 0;
    for (const s of this.strands) {
      f += s.share * s.activation * this.curve(s.length) * this.max_force;
    }
    // perfusion is not a multiplier you can ignore: a dry muscle pulls weakly,
    // and torn tissue pulls less again
    return f * (0.45 + 0.55 * this.blood) * hormone * (0.35 + 0.65 * this.integrity);
  }

  update(dt, supply = 1) {
    this.perfuse(dt, supply);
    const a = this.activation;
    // the cohorts follow the belly, proximal fibres before distal ones
    for (let c = 0; c < this.cohorts.length; c++) {
      const gate = c / Math.max(1, this.cohorts.length - 1);
      this.cohorts[c] = lerp(this.cohorts[c], clamp(a * (1 - gate * 0.30), 0, 1), clamp(dt * 6, 0, 1));
    }
    this.strain(a * 0.5);
    // sustained maximal work burns the local supply down
    // a walk is not a sprint: fatigue only accrues near maximal recruitment, so
    // ordinary gait keeps its perfusion and only hard, sustained work dries out
    this.fatigue = clamp(this.fatigue + (a > 0.95 ? dt * 0.3 : -dt * 0.35), 0, 1);
    this.blood = clamp(this.blood - this.fatigue * dt * 0.12, 0.05, 1);
    super.unload(dt);
  }
}

// ---- fascia --------------------------------------------------------------
// The sheet that ties neighbouring tissues together. This is why the spine moves
// as one column and why a hip rotation can lift a knee: the pull does not stop at
// the joint, it is carried through the sheet.
export class Fascia extends Tissue {
  constructor(name, { compliance = 0.35 } = {}) {
    super(name, { kind: 'fascia', volume: 0.3 });
    this.base_compliance = compliance;
    this.compliance = compliance;
    // the 48-chem's hydrostatia, applied every frame by Anatomy.drive:
    //   gain       resting fascial tonus (1 = untouched)
    //   compliance is rewritten from base_compliance by the same reading
    this.gain = 1;
    this.links = [];
  }

  tie(tissue, weight = 1) { this.links.push({ tissue, weight }); return this; }

  // pull on every linked tissue, returning the tension each one feels. A dry,
  // cortisol-tight sheet transmits more of what the muscle puts into it; a
  // hydrated one gives, which is the whole reason a relaxed body moves as a unit
  // and a braced one moves a joint at a time.
  transmit(dt, tension) {
    const out = [];
    for (const l of this.links) {
      const t = tension * this.gain * l.weight * (1 - this.compliance * 0.5);
      l.tissue.strain(t * 0.4);
      out.push({ tissue: l.tissue.name, tension: +t.toFixed(3) });
    }
    return out;
  }

  get tension() { return this.links.reduce((s, l) => s + l.tissue.load * l.weight, 0); }
}

// ---- nerve ---------------------------------------------------------------
// A signal has a distance to travel. That latency is the whole reason the knee
// releases before the ankle: the command is issued at the spine and arrives at
// the hip first, the knee next, the ankle last.
//
// The spine's own output, in the counts the body is built to: 8 cervical,
// 12 thoracic, 5 lumbar, 5 sacral, 1 coccygeal — 31 pairs. The renderer reads
// the same table, so a segment on screen is a nerve in the body.
export const SPINAL_FAMILIES = [
  ['cervical', 8],
  ['thoracic', 12],
  ['lumbar', 5],
  ['sacral', 5],
  ['coccygeal', 1],
];

export class Nerve extends Tissue {
  constructor(name, { length = 1.0, velocity = 55, targets = [] } = {}) {
    super(name, { kind: 'nerve', volume: 0.12 });
    this.length = length;
    this.velocity = velocity;      // m/s of conduction through the control bus
    this.targets = targets;
    this.queue = [];
    this.fired = [];
    this.recruited = 0;
  }

  // a damaged nerve conducts slower: this is how a hurt body answers late
  get latency() { return (this.length / this.velocity) * (1 + (1 - this.integrity) * 2.5); }

  // dispatch a command toward a target; it arrives after conduction time
  dispatch(clock, target, amount) {
    this.queue.push({ at: clock + this.latency, target, amount });
  }

  poll(clock) {
    this.fired.length = 0;
    const keep = [];
    for (const q of this.queue) {
      if (clock >= q.at) { this.fired.push(q); this.recruited++; }
      else keep.push(q);
    }
    this.queue = keep;
    return this.fired;
  }

  update(dt, supply = 1) { this.perfuse(dt, supply); this.strain(this.queue.length * 0.02); this.unload(dt); }
}

// ---- vein ----------------------------------------------------------------
// A vessel bed feeding a region. Blood is the currency every muscle spends.
export class Vein extends Tissue {
  constructor(name, { region = 'leg', flow = 1 } = {}) {
    super(name, { kind: 'vein', volume: 0.6 });
    this.region = region;
    this.flow = flow;
    // the 48-chem's answer to "is there blood to give": volume, pressure,
    // ATP, nitric oxide down; cortisol, adenosine, cytokines up. 1 = baseline.
    this.supply_bias = 1;
  }

  // how much a region can be supplied this frame, given its demand
  deliver(dt, demand) {
    const supply = clamp((this.flow * this.supply_bias - demand * 0.35 + this.blood * 0.3) * (0.4 + 0.6 * this.integrity), 0.05, 1.2);
    this.blood = clamp(this.blood + (1 - this.blood) * dt * 0.6, 0.05, 1);
    return supply;
  }
}

// ---- endocrine -----------------------------------------------------------
// THE GLAND IS A VIEW ONTO THE CHEMISTRY.
//
// It used to hold three floats that decayed on their own. Now the 48-species
// kernel is the organ, and these three names are getters onto species C8, C9 and
// C29. Nothing that consumed the old shape had to change: `tone`, `pain_gate`,
// `Muscle.force(hormone)` and the HUD all read the same three names, and a bolus
// is still a `pulse`. What changed is where the value comes from and that decay
// is now the kernel's own golden-ratio rate instead of a hand-picked 0.42.
const HORMONE_SPECIES = { adrenaline: 8, cortisol: 9, endorphin: 29 };
const HORMONE_SPAN = { adrenaline: 3, cortisol: 4, endorphin: 3 };

export class Endocrine extends Tissue {
  constructor(name = 'adrenal', chem = null) {
    super(name, { kind: 'endocrine', volume: 0.05 });
    this.chem = chem;
    // read-only view: baseline is 0 on every hormone, so a fresh body has exactly
    // the tone and pain gate it had before this was wired. The getters close over
    // the gland rather than using `this`, which inside an object literal is the
    // hormones object and has no chemistry behind it.
    const gland = this;
    this.hormones = {
      get adrenaline() { return view(gland, 'adrenaline'); },
      get cortisol() { return view(gland, 'cortisol'); },
      get endorphin() { return view(gland, 'endorphin'); },
    };
  }

  // a bolus into the species itself. The kernel decays it at its own rate, so the
  // gland no longer needs a decay term of its own.
  pulse(kind, amount) {
    const i = HORMONE_SPECIES[kind];
    if (!i || !this.chem) return;
    this.chem.C[i] = Math.min(6, this.chem.C[i] + amount * 1.6);
  }

  update(dt) {
    this.perfuse(dt);
  }

  // adrenaline raises the ceiling on force; endorphins buy back some pain
  get tone() { return 1 + 0.2 * this.hormones.adrenaline; }
  get pain_gate() { return 1 - 0.3 * this.hormones.endorphin; }

  // THE SUBSTRATE AXES. Each reads the 48 at its own address, setpoint-
  // normalized like the source's own derived variables. The spans are the
  // working range above baseline the kernel's couplings actually produce.
  // THE DEADBAND. The kernel's electrolytes settle just under their
  // setpoints inside a short horizon (the delta terms decay against inputs
  // at maintenance): a body in its first minute of fighting is not sick.
  // Each axis reads its deviation with a deadband, so the tone is exactly 1
  // while the species is near baseline and bites only when the fight's own
  // couplings (cortisol, heat, long activity) genuinely drag it.
  thyroid_tone() {
    if (!this.chem) return 1;
    const t3 = this.chem.C[CHEM_INDEX.T3], t4 = this.chem.C[CHEM_INDEX.T4];
    const dev = ((t3 - 1) + (t4 - 1)) / 1.6;
    return 1 + (dev > 0 ? Math.min(dev, 0.6) : Math.min(0, dev + 0.12));
  }
  pituitary_tone() {
    if (!this.chem) return 1;
    const dev = (this.chem.C[CHEM_INDEX.GrowthHormone] - 1) / 1.5;
    return 1 + (dev > 0 ? Math.min(dev, 0.5) : Math.min(0, dev + 0.10));
  }
  parathyroid_tone() {
    if (!this.chem) return 1;
    const dev = this.chem.C[CHEM_INDEX.Calcium] / 2.4 - 1;
    return 1 + (dev > 0 ? Math.min(dev, 0.4) : Math.min(0, dev + 0.10));
  }
}

// a species as 0..1 above its own baseline: 1.0 in the kernel reads as 0 here, so
// wiring the chemistry in does not move a body that is at rest by one thousandth
function view(gland, kind) {
  const c = gland.chem;
  if (!c) return 0;
  const raw = c.C[HORMONE_SPECIES[kind]] - 1;
  return clamp(raw / HORMONE_SPAN[kind], 0, 1);
}

// ---- shared children -----------------------------------------------------
// A child with two or more parents: a tendon belongs to a muscle AND to a bone,
// cartilage to two bones, skin to nerve, vessel and fascia. JavaScript has no
// multiple inheritance, so a SharedTissue holds its parents and hangs itself off
// each of them — the object really is shared, not copied.
export class SharedTissue extends Tissue {
  constructor(name, { parents = [], kind = 'shared', ...rest } = {}) {
    super(name, { kind, ...rest });
    this.parents = [];
    this.tension = 0;
    this.strain_rate = 0;
    for (const p of parents) this.attach(p);
  }

  attach(parent, weight = 1) {
    if (!parent || this.parents.some((x) => x.tissue === parent)) return this;
    this.parents.push({ tissue: parent, weight });
    parent.shared = (parent.shared || []).concat(this);
    return this;
  }

  get shared_with() { return this.parents.map((p) => p.tissue.name); }

  // what the parents put through it: this is why a tendon has no force of its own
  update(dt, supply = 1) {
    let pull = 0;
    for (const p of this.parents) pull += (p.tissue.load || 0) * p.weight;
    this.tension = pull / Math.max(1, this.parents.length);
    // the tissue's own load trails what it transmits, a first-order lag: it
    // settles at 0.40 of the tension it carries. The old strain line
    // (tension * 0.6) as a rate could never hold a load — 0.6 * tension is
    // at most 0.9/s against the 1.5/s linear unload — and as a fixed
    // per-call step it pins the load at the 1.5 clamp in a frame. The lag's
    // share has to stay under 0.41: the bout regime drives every prime
    // mover to the 1.5 clamp, so any larger share overworks every tendon
    // past the 0.62 yield in every bout and flips the fight balance.
    // the lag is slow on purpose: strain put into the tissue from outside
    // (a hit, a guard's forced load) has to persist and cost, not vanish in
    // a frame — a tendon walks off a stretch over seconds, not instantly
    this.load = clamp(this.load + (this.tension * 0.40 - this.load) * dt * 0.1, 0, 1.5);
    // the lag owns the load: what a tendon carries is what it transmits, not
    // something it rests off, so the linear unload in Tissue.update is left
    // out here — perfusion still runs on the same clock
    this.perfuse(dt, supply);
    return this.tension;
  }
}

// muscle → bone: carries the pull, and takes the stretch when the bone stops short
export class Tendon extends SharedTissue {
  constructor(name, muscle, bone) {
    super(name, { parents: [muscle, bone], kind: 'tendon', volume: 0.07 });
    this.yield = 0.62;
  }
  get carrying() { return this.tension >= 0; }
  get overworked() { return this.load > this.yield; }
  // A tendon stretched past yield stops transmitting what the muscle makes: the
  // rest of the pull goes into lengthening the tissue instead of moving the bone.
  get efficiency() {
    const over = Math.max(0, this.load - this.yield) / Math.max(0.01, 1 - this.yield);
    return clamp(1 - 0.65 * over - (1 - this.integrity) * 0.5, 0.15, 1);
  }
  get stretch() { return +(Math.max(0, this.load - this.yield) * 0.12).toFixed(3); }
}

// bone → bone: cushions the joint and spreads the contact load
export class Cartilage extends SharedTissue {
  constructor(name, boneA, boneB) {
    super(name, { parents: [boneA, boneB], kind: 'cartilage', volume: 0.05 });
    this.wear = 0;
  }
  update(dt, supply = 1) { super.update(dt, supply); this.wear = clamp(this.wear + Math.max(0, this.load - this.tolerance) * dt * 0.06, 0, 1); return this.tension; }
  // worn cartilage drags: the joint loses a share of the force put through it
  get efficiency() { return clamp(1 - this.wear * 0.55, 0.35, 1); }
}

// two bones and the nerve that reports the angle: this is proprioception
export class JointCapsule extends SharedTissue {
  constructor(name, boneA, boneB, nerve) {
    super(name, { parents: [boneA, boneB, nerve], kind: 'capsule', volume: 0.04 });
  }
  // the angle the capsule reports back up the nerve
  get sense() {
    const [a, b] = this.parents;
    return +(Math.abs((a.tissue.angle || 0) - (b.tissue.angle || 0))).toFixed(3);
  }
}

// bone → bone, passive: stops the joint opening the wrong way
export class Ligament extends SharedTissue {
  constructor(name, boneA, boneB) {
    super(name, { parents: [boneA, boneB], kind: 'ligament', volume: 0.04 });
    this.slack = 0.2;
  }
  get holding() { return this.tension > this.slack; }
}

// fascia → nerve → vessel: what covers, feels and feeds the surface
export class Skin extends SharedTissue {
  constructor(name, fascia, nerve, vein) {
    super(name, { parents: [fascia, nerve, vein], kind: 'skin', volume: 0.9 });
    this.bruise = 0;
  }
  update(dt, supply = 1) { super.update(dt, supply); this.bruise = Math.max(0, this.bruise - dt * 0.15); return this.tension; }
}

// ---- the anatomical body -------------------------------------------------
// The tissues placed where a human body puts them, sized for a mech. This is the
// inventory the rest of the game asks questions of.
export class Anatomy {
  constructor(body = {}, cls = null) {
    const hip = body.hip_h ?? 0.94;
    this.clock = 0;
    this.body = body;
    // the frame decides how much muscle each region carries: a female body is not
    // a male body with a different pelvis, it is a different mass distribution
    this.frame = frame_of(cls || {});
    // the tissue classes the whole interior is built out of
    this.classes = new BodyTissueClasses();

    // ---- bones: a spine column, a pelvis, two legs, two arms, a skull
    this.bones = {
      pelvis: new Bone('pelvis', { length: hip * 0.22, limit: 0.5 }),
      spine: Array.from({ length: 5 }, (_, i) => new Bone(`spine-${i + 1}`, { length: hip * 0.12, limit: 0.22 })),
      skull: new Bone('skull', { length: 0.24, limit: 1.2 }),
      clavicle: [0, 1].map((i) => new Bone(`clavicle-${i}`, { length: 0.22, limit: 0.6 })),
      femur: [0, 1].map((i) => new Bone(`femur-${i}`, { length: body.thigh ?? 0.45, limit: 0.9 })),
      tibia: [0, 1].map((i) => new Bone(`tibia-${i}`, { length: body.shin ?? 0.43, limit: 1.1 })),
      foot: [0, 1].map((i) => new Bone(`foot-${i}`, { length: body.foot_len ?? 0.25, limit: 0.7 })),
      humerus: [0, 1].map((i) => new Bone(`humerus-${i}`, { length: 0.34, limit: 1.6 })),
      radius: [0, 1].map((i) => new Bone(`radius-${i}`, { length: 0.30, limit: 1.5 })),
      hand: [0, 1].map((i) => new Bone(`hand-${i}`, { length: 0.14, limit: 0.9 })),
    };

    // ---- muscles: one instance per library entry, per side ------------------
    // The library is the same one the renderer builds bellies from, so every
    // muscle that pulls is a muscle that can be seen, and every belly on screen
    // has force behind it.
    this.muscles = {};
    for (const lib of MUSCLE_LIBRARY) {
      const n = lib.side ? 2 : 1;
      const spec = muscle_spec(lib, this.frame, body.mass ?? 76);
      this.muscles[lib.id] = Array.from({ length: n }, (_, i) => new Muscle(
        n > 1 ? `${lib.id}-${i}` : lib.id,
        { groups: spec.groups || 2, max_force: spec.force ?? 0.6, lib: spec },
      ));
    }

    // ---- vessels: leg and arm beds ------------------------------------------
    // The beds the drawn venous tree hangs from: every vessel on screen is one
    // of these (viscera.js draws the same list), and the trunks mirror the
    // names the organ table feeds by. Flow is what the bed carries.
    this.veins = {
      vena_cava: new Vein('vena_cava', { region: 'trunk', flow: 1.0 }),
      portal: new Vein('portal', { region: 'abdomen', flow: 0.9 }),
      jugular: [0, 1].map((i) => new Vein(`jugular-${i}`, { region: 'neck', flow: 0.8 })),
      subclavian: [0, 1].map((i) => new Vein(`subclavian-${i}`, { region: 'arm', flow: 0.85 })),
      iliac: [0, 1].map((i) => new Vein(`iliac-${i}`, { region: 'leg', flow: 0.9 })),
      renal: [0, 1].map((i) => new Vein(`renal-${i}`, { region: 'abdomen', flow: 0.8 })),
      femoral: [0, 1].map((i) => new Vein(`femoral-${i}`, { region: 'leg', flow: 1.0 })),
      great_saphenous: [0, 1].map((i) => new Vein(`great_saphenous-${i}`, { region: 'leg', flow: 0.7 })),
      posterior_tibial: [0, 1].map((i) => new Vein(`posterior_tibial-${i}`, { region: 'leg', flow: 0.6 })),
      brachial: [0, 1].map((i) => new Vein(`brachial-${i}`, { region: 'arm', flow: 0.85 })),
    };

    // ---- nerves: the length that matters is the distance from the spine ----
    // The limb trunks the release chain reads, plus the cranial and autonomic
    // lines the organ table names as its own nerve supply — vagus, optic,
    // trigeminal, cardiac, phrenic. The new ones are substrate: the drive
    // loop still reads the trunks it always read.
    const hipLen = hip * 1.02;
    const kneeLen = hipLen + (body.thigh ?? 0.45) * 1.0;
    const ankleLen = kneeLen + (body.shin ?? 0.43) * 1.0;
    this.nerves = {
      femoral: [0, 1].map((i) => new Nerve(`femoral-${i}`, { length: hipLen, velocity: 52 })),
      sciatic: [0, 1].map((i) => new Nerve(`sciatic-${i}`, { length: kneeLen, velocity: 50 })),
      tibial: [0, 1].map((i) => new Nerve(`tibial-${i}`, { length: ankleLen, velocity: 48 })),
      brachial: [0, 1].map((i) => new Nerve(`brachial-${i}`, { length: 0.5, velocity: 55 })),
      radial: [0, 1].map((i) => new Nerve(`radial-${i}`, { length: 0.86, velocity: 55 })),
      median: [0, 1].map((i) => new Nerve(`median-${i}`, { length: 0.94, velocity: 55 })),
      vagus: [0, 1].map((i) => new Nerve(`vagus-${i}`, { length: 0.90, velocity: 8 })),
      optic: [0, 1].map((i) => new Nerve(`optic-${i}`, { length: 0.06, velocity: 30 })),
      trigeminal: [0, 1].map((i) => new Nerve(`trigeminal-${i}`, { length: 0.10, velocity: 28 })),
      olfactory: [0, 1].map((i) => new Nerve(`olfactory-${i}`, { length: 0.04, velocity: 22 })),
      oculomotor: [0, 1].map((i) => new Nerve(`oculomotor-${i}`, { length: 0.05, velocity: 40 })),
      trochlear: [0, 1].map((i) => new Nerve(`trochlear-${i}`, { length: 0.05, velocity: 40 })),
      abducens: [0, 1].map((i) => new Nerve(`abducens-${i}`, { length: 0.05, velocity: 40 })),
      facial: [0, 1].map((i) => new Nerve(`facial-${i}`, { length: 0.09, velocity: 38 })),
      vestibulocochlear: [0, 1].map((i) => new Nerve(`vestibulocochlear-${i}`, { length: 0.04, velocity: 30 })),
      glossopharyngeal: [0, 1].map((i) => new Nerve(`glossopharyngeal-${i}`, { length: 0.08, velocity: 32 })),
      accessory: [0, 1].map((i) => new Nerve(`accessory-${i}`, { length: 0.14, velocity: 42 })),
      hypoglossal: [0, 1].map((i) => new Nerve(`hypoglossal-${i}`, { length: 0.08, velocity: 38 })),
      cardiac: new Nerve('cardiac', { length: 0.25, velocity: 4 }),
      phrenic: [0, 1].map((i) => new Nerve(`phrenic-${i}`, { length: 0.30, velocity: 40 })),
      // the 31 spinal pairs, one nerve a segment a side — 8 cervical, 12
      // thoracic, 5 lumbar, 5 sacral, 1 coccygeal: the count the body is
      // built to, exported so the draw reads the same table
      ...(SPINAL_FAMILIES.flatMap(([family, count]) => Array.from({ length: count }, (_, i) =>
        [0, 1].map((side) => new Nerve(`${family}_spinal-${i + 1}-${side}`, {
          length: hipLen + i * 0.02, velocity: 50,
        }))
      )).flat(2)),
    };

    // ---- fascia: the sheets that make the column move as one ---------------
    this.fascia = {
      thoracolumbar: new Fascia('thoracolumbar', { compliance: 0.3 }),
      iliotibial: [0, 1].map((i) => new Fascia(`iliotibial-${i}`, { compliance: 0.4 })),
      brachial: [0, 1].map((i) => new Fascia(`brachial-${i}`, { compliance: 0.35 })),
      antebrachial: [0, 1].map((i) => new Fascia(`antebrachial-${i}`, { compliance: 0.38 })),
      crural: [0, 1].map((i) => new Fascia(`crural-${i}`, { compliance: 0.42 })),
      plantar: [0, 1].map((i) => new Fascia(`plantar-${i}`, { compliance: 0.5 })),
    };

    // the sheets are tied to what they wrap: this is the coupling that lets a hip
    // rotation arrive at the knee without a separate command
    for (let i = 0; i < 2; i++) {
      this.fascia.thoracolumbar.tie(this.muscles.glute[i], 0.8);
      this.fascia.thoracolumbar.tie(this.muscles.iliopsoas[i], 0.6);
      this.fascia.iliotibial[i].tie(this.muscles.quadriceps[i], 0.7);
      this.fascia.iliotibial[i].tie(this.bones.tibia[i], 0.5);
      this.fascia.plantar[i].tie(this.muscles.soleus[i], 0.6);
      this.fascia.brachial[i].tie(this.muscles.biceps[i], 0.7);
      // the two sheets the body carried but never wired: the forearm's
      // antebrachial over its flexors and extensors, the shin's crural over
      // the calf it wraps
      this.fascia.antebrachial[i].tie(this.muscles.forearm_flexor[i], 0.6);
      this.fascia.antebrachial[i].tie(this.muscles.forearm_extensor[i], 0.5);
      this.fascia.crural[i].tie(this.muscles.gastrocnemius[i], 0.5);
      this.fascia.crural[i].tie(this.muscles.soleus[i], 0.5);
      this.fascia.crural[i].tie(this.muscles.tibialis[i], 0.4);
    }

    // ---- the 48-chem: the body's chemistry, on its own fixed clock ----------
    // One kernel per body. It is stepped at CHEM_HZ from Anatomy.drive, never per
    // frame, so the same fight at 144 fps and at 30 fps has the same chemistry.
    this.chem = new Chem();
    this.chem_dt = 0.05;          // 20 Hz
    this.chem_acc = 0;
    this.chem_steps = 0;
    this.hyd = this.chem.hydro(); // hydrostatia reading: all 1.0 at baseline

    this.endocrine = new Endocrine('adrenal', this.chem);
    // the other glands: the same view-onto-the-chemistry shape, at their own
    // addresses. The adrenal view stays the one the drive loop reads; these
    // are substrate until a subsystem asks them for a tone.
    this.glands = {
      thyroid: new Endocrine('thyroid', this.chem),
      pituitary: new Endocrine('pituitary', this.chem),
      parathyroid: [0, 1].map((i) => new Endocrine(`parathyroid-${i}`, this.chem)),
    };

    // ---- shared children: every one of these has two or more parents
    this.tendons = {};
    this.cartilage = {};
    this.capsules = {};
    this.ligaments = {};
    this.skin = {};
    for (let i = 0; i < 2; i++) {
      this.tendons[`glute-${i}`] = new Tendon(`tendon-glute-${i}`, this.muscles.glute[i], this.bones.femur[i]);
      this.tendons[`quad-${i}`] = new Tendon(`tendon-quad-${i}`, this.muscles.quadriceps[i], this.bones.tibia[i]);
      this.tendons[`gastroc-${i}`] = new Tendon(`tendon-gastroc-${i}`, this.muscles.gastrocnemius[i], this.bones.foot[i]);
      this.tendons[`biceps-${i}`] = new Tendon(`tendon-biceps-${i}`, this.muscles.biceps[i], this.bones.radius[i]);
      this.tendons[`flexor-${i}`] = new Tendon(`tendon-flexor-${i}`, this.muscles.forearm_flexor[i], this.bones.hand[i]);
      this.cartilage[`knee-${i}`] = new Cartilage(`cartilage-knee-${i}`, this.bones.femur[i], this.bones.tibia[i]);
      this.cartilage[`hip-${i}`] = new Cartilage(`cartilage-hip-${i}`, this.bones.pelvis, this.bones.femur[i]);
      this.capsules[`knee-${i}`] = new JointCapsule(`capsule-knee-${i}`, this.bones.femur[i], this.bones.tibia[i], this.nerves.sciatic[i]);
      this.capsules[`elbow-${i}`] = new JointCapsule(`capsule-elbow-${i}`, this.bones.humerus[i], this.bones.radius[i], this.nerves.median[i]);
      this.ligaments[`knee-${i}`] = new Ligament(`ligament-knee-${i}`, this.bones.femur[i], this.bones.tibia[i]);
      this.skin[`leg-${i}`] = new Skin(`skin-leg-${i}`, this.fascia.iliotibial[i], this.nerves.tibial[i], this.veins.femoral[i]);
      this.skin[`arm-${i}`] = new Skin(`skin-arm-${i}`, this.fascia.brachial[i], this.nerves.radial[i], this.veins.brachial[i]);
    }
    this.all_shared = [
      ...Object.values(this.tendons), ...Object.values(this.cartilage),
      ...Object.values(this.capsules), ...Object.values(this.ligaments),
      ...Object.values(this.skin),
    ];
    // ---- THE WINGS ARE TISSUE. A wing is a limb of its own (the skeleton
    // builds its bones, the anchor table offers its root), so the organ stack
    // owes it the same interior: its own bones in the bone class, its own
    // joint capsules, its own quill tissue fed off the arm's vascular bed.
    // The perfusion clock is the body's; the load is the beat's.
    this.wings = cls && cls.wings ? [0, 1].map((i) => {
      const humerus = new Bone('wing-humerus-' + i, { length: 0.22, limit: 1.2, load_limit: 3 });
      const radius = new Bone('wing-radius-' + i, { length: 0.20, limit: 1.0, load_limit: 2.5 });
      const manus = new Bone('wing-manus-' + i, { length: 0.09, limit: 0.8, load_limit: 1.5 });
      // a quill is keratin: the same class a skin is (fed off the bed it
      // hangs from), at a shaft's own volume — the fan is nine shafts
      const quills = Array.from({ length: 9 }, (_, k) => {
        const q = new Skin('quill-' + i + '-' + k, this.fascia.brachial[i], this.nerves.radial[i], this.veins.brachial[i]);
        q.volume = 0.02;
        return q;
      });
      const joints = [0, 1, 2].map((k) => new JointCapsule(
        'wing-capsule-' + i + '-' + k,
        k === 0 ? humerus : radius, k === 0 ? radius : manus, this.nerves.median[i]));
      return { humerus, radius, manus, quills, joints };
    }) : null;
    this.arm_stamps = [{}, {}];
    // live joint state: these angles are what the steel actually hangs off
    this.arm = [0, 1].map(() => ({ shoulder: 0, elbow: 0, wrist: 0, w_shoulder: 0, w_elbow: 0, w_wrist: 0, dir: { x: 1, y: 0 }, reach: 1, aligned: 1, eff: 1 }));
    this.leg = [0, 1].map(() => ({ hip: 0, knee: 0.15, ankle: 0.08, w_hip: 0, w_knee: 0, w_ankle: 0, eff: 1 }));

    // per-side state of the release chain
    this.release = [
      { knee: -1, ankle: -1, hip: -1 },
      { knee: -1, ankle: -1, hip: -1 },
    ];
    this.last_order = null;
    this.force = 1;

    // Every object joins its class. A body part is not "a mesh near a joint": it
    // is a child of bone, muscle, vessel, gland, nerve or fascia, and the renderer
    // binds its drawn geometry into the same class.
    const flat = (o) => Object.values(o).flat();
    for (const b of flat(this.bones)) this.classes.bone.adopt(b);
    for (const m of flat(this.muscles)) this.classes.muscle.adopt(m);
    // the organ layer: the shared Susanoo base plus this Corps' variants
    this.organs = organ_specs(cls).map((s) => new Organ(s));
    for (const o of this.organs) this.classes.organ.adopt(o);
    for (const v of flat(this.veins)) this.classes.vein.adopt(v);
    for (const n of flat(this.nerves)) this.classes.nerve.adopt(n);
    for (const f of flat(this.fascia)) this.classes.fascia.adopt(f);
    this.classes.endocrine.adopt(this.endocrine);
    for (const g of Object.values(this.glands).flat()) this.classes.endocrine.adopt(g);
    for (const t of this.all_shared) (this.classes[t.kind] || this.classes.shared).adopt(t);
    for (const w of this.wings || []) {
      for (const b of [w.humerus, w.radius, w.manus]) this.classes.bone.adopt(b);
      for (const q of w.quills) (this.classes[q.kind] || this.classes.shared).adopt(q);
      for (const c of w.joints) (this.classes[c.kind] || this.classes.shared).adopt(c);
    }
    this.apply_physics();
    this.build_contacts();
  }

  // ---- the contact physics -------------------------------------------------
  // Every tissue carries its own physical make and touches what it physically
  // touches: the tendon its muscle and bone, the cartilage the two bones it
  // cushions, the capsule the bones and the nerve that reads the angle, the
  // skin the sheet, the nerve and the vessel it lies over, the organ the
  // nerve and artery its spec names, the gland what it sits on. At the tissue
  // tick the load differential flows along each contact — a stiff pair
  // exchanges fast, an unequal-mass pair slow — and load past a kind's
  // tolerance turns into pain the chemistry can feel and wear the tissue
  // keeps.
  apply_physics() {
    // the organs and the glands are their own classes outside tissues() —
    // they carry the same physical make and the same contact surface
    this.all_tissues = [
      ...this.tissues(), ...this.organs, ...Object.values(this.glands).flat(),
    ];
    for (const t of this.all_tissues) {
      const ph = TISSUE_PHYSICS[t.kind] || TISSUE_PHYSICS.tissue;
      t.density = ph.density;
      t.mass = t.volume * ph.density;
      t.stiffness = ph.stiffness;
      t.damping = ph.damping;
      t.tolerance = ph.tolerance;
      t.contacts = t.contacts || [];
      // the organ is its own class with its own fields: it carries load, but
      // the contact exchange needs the same strain surface every tissue has.
      // Its load already relaxes toward its metabolic demand in perfuse().
      if (typeof t.strain !== 'function') {
        t.strain = (amount) => { t.load = clamp(t.load + amount, 0, 1.5); };
      }
    }
  }

  build_contacts() {
    this.contact_pairs = [];
    const seen = new Set();
    const touch = (a, b) => {
      if (!a || !b || a === b) return;
      const key = a.name < b.name ? `${a.name}|${b.name}` : `${b.name}|${a.name}`;
      if (seen.has(key)) return;
      seen.add(key);
      (a.contacts = a.contacts || []).push(b);
      (b.contacts = b.contacts || []).push(a);
      this.contact_pairs.push([a, b]);
    };
    // the shared tissues are NOT exchange pairs with their own parents: the
    // tendon already reads its muscle and bone through the tension path in
    // SharedTissue.update, the capsule its bones and nerve, the skin its
    // sheet and bed — the same contact counted twice would pump the shared
    // tissue to its parents' load and hold every tendon past yield. Their
    // series contacts live in the tension path; the exchange below carries
    // the contacts no other channel covers.
    // an organ touches the nerve its spec names, when the body owns that
    // nerve, and the artery organ when the spec says aorta
    for (const o of this.organs) {
      const n = this.nerves[o.nerve];
      if (n) for (const t of (Array.isArray(n) ? n : [n])) touch(o, t);
      if (o.vessel === 'aorta') {
        const art = this.organs.find((x) => x.id === 'artery');
        if (art && art !== o) touch(o, art);
      }
    }
    // a gland touches what it sits on, and pours into the great return
    const organ_by = (id) => this.organs.find((x) => x.id === id);
    const NEIGHBOURS = {
      pituitary: ['pineal', 'sensorium'],
      thyroid: ['maw', 'esophagus', 'stomach_1'],
      parathyroid: ['maw', 'esophagus'],
      adrenal: ['kidneys'],
    };
    for (const g of Object.values(this.glands).flat()) {
      const id = g.name.replace(/-\d+$/, '');
      for (const nb of (NEIGHBOURS[id] || [])) {
        const o = organ_by(nb);
        if (o) touch(g, o);
      }
      if (this.veins.vena_cava) touch(g, this.veins.vena_cava);
    }
  }

  couple(dt) {
    for (const [a, b] of this.contact_pairs) {
      const x = a.load - b.load;
      if (Math.abs(x) < 1e-4) continue;
      // contact stiffness is the pair's own harmonic mean; a heavier pair
      // exchanges slower, because the exchange reads both masses
      const k = (a.stiffness * b.stiffness) / (a.stiffness + b.stiffness);
      const inertia = (2 * Math.min(a.mass, b.mass)) / ((a.mass + b.mass) || 1);
      const f = Math.min(k * Math.abs(x) * dt * inertia, Math.abs(x) * 0.12);
      // a contact transmits only what the receiving tissue can carry: a body
      // at its own limit does not absorb its neighbour's load, it sheds —
      // without this the exchange pumps a saturated drive into every thin
      // tissue and the whole body grinds
      if (x > 0) {
        const f2 = Math.min(f, Math.max(0, b.tolerance - b.load));
        if (f2 > 0) { a.strain(-f2); b.strain(f2); }
      } else {
        const f2 = Math.min(f, Math.max(0, a.tolerance - a.load));
        if (f2 > 0) { b.strain(-f2); a.strain(f2); }
      }
    }
    // load past what the kind tolerates: pain the chemistry reads, wear the
    // tissue keeps
    for (const t of this.all_tissues) {
      const over = t.load - t.tolerance;
      if (over > 0) {
        t.pain = Math.min(1, t.pain + over * dt * 2.2);
        t.integrity = Math.max(0, t.integrity - over * dt * 0.01);
      }
    }
  }

  physics_report() {
    const t = this.all_tissues;
    const strained = t.filter((x) => x.load > 0.05).length;
    const mean_load = t.reduce((n, x) => n + x.load, 0) / t.length;
    const mean_contacts = t.reduce((n, x) => n + (x.contacts ? x.contacts.length : 0), 0) / t.length;
    return {
      contacts: this.contact_pairs.length,
      strained,
      mean_load: +mean_load.toFixed(3),
      mean_contacts: +mean_contacts.toFixed(2),
    };
  }

  // what is in a layer, and which parts of the body make it up
  layer(id) {
    const c = this.classes.of(id);
    if (!c) return null;
    return {
      id: c.id, label: c.label, layer: c.layer,
      children: c.count,
      drawn: c.parts.length,
      volume: +c.volume.toFixed(2),
      parts: [...new Set(c.children.map((t) => t.name.replace(/-\d+$/, '')))],
    };
  }

  // ---- the chain -------------------------------------------------------
  // Drive the body from a command. Nothing here reaches: the hip turns first, the
  // knee release is a consequence that arrives one conduction time later, the
  // ankle one more, and only then does the mass travel.
  drive(fighter, a, dt) {
    this.clock = fighter.clock;
    const tension = Math.abs(a.x) * 0.5 + (a.y > 0.3 ? 0.2 : 0);

    // ---- the chemistry, before the tissues ask anything of it ---------------
    // Fixed-step, so effort spent at 30 fps and at 144 fps costs the same blood.
    this.chem_acc += dt;
    if (this.chem_acc >= this.chem_dt) {
      // the contacts exchange before the chemistry reads: this tick's load
      // and this tick's pain are the ones the kernel should feel
      this.couple(this.chem_dt);
      const inputs = this.chem_inputs(a, tension);
      while (this.chem_acc >= this.chem_dt) {
        this.chem.step(this.chem_dt, inputs);
        this.chem_acc -= this.chem_dt;
        this.chem_steps++;
      }
    }
    this.step_affect(dt);
    const hyd = this.hyd = this.chem.hydro();

    // HYDROSTATIA. The fluid column is what the sheets are holding up and what the
    // vessels have to give: a body that is dry, cortisol-tight and out of ATP sends
    // more of every pull through its fascia and feeds less blood to the muscle that
    // is pulling. Both numbers are 1.0 at baseline, so this is a drift, not a tax.
    for (const f of [this.fascia.thoracolumbar, ...this.fascia.iliotibial,
      ...this.fascia.brachial, ...this.fascia.plantar,
      ...this.fascia.antebrachial, ...this.fascia.crural]) {
      f.compliance = clamp(f.base_compliance * hyd.compliance, 0.02, 0.95);
      // the resting tonus is the same reading: a taut sheet does not absorb, it
      // transmits, and the joint answers instead of the column.
      //
      // The kernel's tension saturates at its own 2.0 ceiling within a few strikes
      // of an ordinary exchange, and chem.js is the source's arithmetic verbatim —
      // so the loosening lives HERE, on the way out, not in the kernel. The sheet
      // follows 0.8 of the tension's excursion above baseline: a plain walk leaves
      // it at 1.0, an ordinary burst puts it near 1.05, and even a fully saturated
      // reading lands at 1.8 instead of pinning the gain at its ceiling.
      const taut = 1 + (hyd.tension - 1) * 0.8;
      f.gain = clamp(taut, 0.4, 2.6);
    }
    for (const v of [...this.veins.femoral, ...this.veins.brachial]) {
      v.supply_bias = hyd.supply * clamp(0.85 + 0.15 * hyd.pressure, 0.5, 1.2);
    }

    for (let i = 0; i < 2; i++) {
      const side = i;
      const vein = this.veins.femoral[i];
      const supply = vein.deliver(dt, tension);
      const glute = this.muscles.glute[i];
      const quad = this.muscles.quadriceps[i];
      const ham = this.muscles.hamstring[i];
      const gas = this.muscles.gastrocnemius[i];
      const sol = this.muscles.soleus[i];
      const tib = this.muscles.tibialis[i];

      // 1. the hip leads. The stick is a rotation of the pelvis, not a foot command
      const hip_drive = clamp(Math.abs(a.x) * (a.x * (i === 0 ? -1 : 1) > 0 ? 1 : 0.55), 0, 1);
      glute.recruit(0, hip_drive, dt);
      glute.recruit(1, hip_drive * 0.7, dt);
      ham.recruit(0, hip_drive * 0.8, dt);
      iliopsoas_recruit(this.muscles.iliopsoas[i], hip_drive * 0.5, dt);

      // 2. the knee releases: scheduled by the femoral nerve, arrives late
      const want_lift = i === 0 ? (a.lf || a.lk) : (a.rf || a.rk);
      const rel = this.release[i];
      if (want_lift && rel.knee < 0) {
        rel.hip = this.clock;
        rel.knee = this.clock + this.nerves.femoral[i].latency;
        rel.ankle = rel.knee + this.nerves.tibial[i].latency;
        this.nerves.femoral[i].dispatch(this.clock, 'knee', 1);
        this.nerves.sciatic[i].dispatch(this.clock, 'quad', 0.6);
        this.nerves.tibial[i].dispatch(this.clock, 'ankle', 1);
      }
      if (!want_lift && rel.knee > 0 && this.clock > rel.ankle) {
        rel.knee = -1; rel.ankle = -1; rel.hip = -1;
      }
      const knee_open = rel.knee > 0 && this.clock >= rel.knee;
      const ankle_open = rel.ankle > 0 && this.clock >= rel.ankle;

      // 3. the muscles that follow the release
      quad.recruit(0, knee_open ? 0.55 : 0.3, dt);
      gas.recruit(0, ankle_open ? 0.6 : 0.25, dt);
      sol.recruit(0, ankle_open ? 0.4 : 0.2, dt);
      tib.recruit(0, knee_open ? 0.5 : 0.15, dt);

      this.nerves.femoral[i].poll(this.clock);
      this.nerves.sciatic[i].poll(this.clock);
      this.nerves.tibial[i].poll(this.clock);

      // fascia carries the pull from the pelvis into the leg
      this.fascia.thoracolumbar.transmit(dt, hip_drive * 0.5);
      this.fascia.iliotibial[i].transmit(dt, quad.force() * 0.3);

      const pull = (glute.force() + quad.force() + gas.force() + sol.force()) / 4;
      for (const t of [vein, glute, quad, ham, gas, sol, tib]) t.update(dt, supply);
      // the contact layer runs with the leg: the tendon takes the pull, the
      // cartilage the joint's load, the capsule and ligament the angle's
      // excursion, the skin drinks from the same bed
      for (const s of [this.tendons[`glute-${i}`], this.tendons[`quad-${i}`],
        this.tendons[`gastroc-${i}`], this.cartilage[`knee-${i}`], this.cartilage[`hip-${i}`],
        this.capsules[`knee-${i}`], this.ligaments[`knee-${i}`], this.skin[`leg-${i}`]]) s.update(dt, supply);
      this.fascia.plantar[i].transmit(dt, sol.force() * 0.3);
      this.fascia.crural[i].transmit(dt, (gas.force() + sol.force() + tib.force()) * 0.2);
      this.bones.femur[i].articulate(hip_drive * 0.4 + (knee_open ? 0.3 : 0));
      this.bones.tibia[i].articulate(ankle_open ? 0.55 : 0.2);
      if (pull > 0) this.bones.femur[i].bear(pull * 0.6, dt);

      this.side_pull = (this.side_pull || [0, 0]);
      this.side_pull[i] = pull;
      this.leg_state(i, a.x, want_lift && ankle_open, dt);
      this.leg[i].ankle_open = !!ankle_open;
    }

    // the arm chain: shoulder → elbow releases → wrist releases
    for (let i = 0; i < 2; i++) {
      const elbow_held = i === 0 ? a.le : a.re;
      const hand = i === 0 ? (a.lh || a.lh_down) : (a.rh || a.rh_down);
      const delt = this.muscles.deltoid[i];
      const biceps = this.muscles.biceps[i];
      const triceps = this.muscles.triceps[i];
      const flex = this.muscles.forearm_flexor[i];
      const ext = this.muscles.forearm_extensor[i];
      delt.recruit(0, hand ? 0.8 : 0.25, dt);
      delt.recruit(1, hand ? 0.5 : 0.2, dt);
      if (hand) {
        this.nerves.brachial[i].dispatch(this.clock, 'elbow', 1);
        this.nerves.radial[i].dispatch(this.clock, 'wrist', 1);
        this.nerves.median[i].dispatch(this.clock, 'grip', 0.8);
      }
      const elbow_open = this.nerves.brachial[i].poll(this.clock).length > 0;
      const wrist_open = this.nerves.median[i].poll(this.clock).length > 0;
      this.nerves.radial[i].poll(this.clock);
      biceps.recruit(0, elbow_held ? 0.8 : 0.35, dt);
      triceps.recruit(0, elbow_held ? 0.3 : 0.6, dt);
      flex.recruit(0, elbow_open ? 0.6 : 0.25, dt);
      flex.recruit(1, elbow_open ? 0.45 : 0.2, dt);
      ext.recruit(0, wrist_open ? 0.5 : 0.2, dt);
      ext.recruit(1, wrist_open ? 0.4 : 0.15, dt);
      this.fascia.brachial[i].transmit(dt, biceps.force() * 0.25);
      const supply = this.veins.brachial[i].deliver(dt, hand ? 0.7 : 0.2);
      for (const t of [biceps, triceps, flex, ext, delt, this.veins.brachial[i]]) t.update(dt, supply);
      for (const s of [this.tendons[`biceps-${i}`], this.tendons[`flexor-${i}`],
        this.capsules[`elbow-${i}`], this.skin[`arm-${i}`]]) s.update(dt, supply);
      this.fascia.antebrachial[i].transmit(dt, (flex.force() + ext.force()) * 0.22);
    }

    // THE WING IS FED. The wing rides the arm's vascular bed — the same
    // subclavian trunk feeds its own chain — so the perfusion clock is the
    // body's and the demand is the beat's: a wing that works drinks, a wing
    // that rests does not, and the humerus bears the stroke the way the
    // femur bears the stride.
    for (let wi = 0; wi < (this.wings || []).length; wi++) {
      const w = this.wings[wi];
      const beating = !!(fighter.wing_line && fighter.wing_line.phase !== 'idle');
      const w_supply = this.veins.brachial[wi].deliver(dt, beating ? 0.5 : 0.15);
      for (const t of [w.humerus, w.radius, w.manus, ...w.quills, ...w.joints]) t.update(dt, w_supply);
      w.humerus.bear(beating ? 1.2 : 0.2, dt);
    }

    this.endocrine.update(dt);

    // force available to the body this frame: what the stance leg can actually pull
    // Force available to the body is the leg muscles' own perfusion, raised by
    // whatever the gland is putting out, and cut down by anything the shared
    // tissues are failing to carry. No speed constant enters this number.
    let blood = 0, n = 0, eff = 0;
    for (let i = 0; i < 2; i++) {
      for (const m of [this.muscles.glute[i], this.muscles.quadriceps[i], this.muscles.gastrocnemius[i], this.muscles.soleus[i]]) {
        blood += m.blood; n++;
      }
      eff += this.tendon_eff(i) * 0.5 + this.joint_eff(i) * 0.5;
    }
    eff /= 2;
    // THE 48 SETS THE CEILING. The thyroid axis (T3, T4) and the serum
    // calcium are the kernel's own species at their own setpoints; their
    // tones move the force ceiling with the fight's own chemistry, and a
    // long match drags them through cortisol and activity exactly as the
    // source's coupling terms say (dc[45] -= 0.05*cortisol,
    // dc[41] -= 0.05*cortisol). At baseline the multipliers are 1.0: a fresh
    // body fights with exactly the force it had before this was wired.
    const thy = this.glands.thyroid ? this.glands.thyroid.thyroid_tone() : 1;
    const cal = this.glands.parathyroid ? this.glands.parathyroid[0].parathyroid_tone() : 1;
    const pit = this.glands.pituitary ? this.glands.pituitary.pituitary_tone() : 1;
    this.force = clamp((blood / n) * eff * this.endocrine.tone
      * (0.80 + 0.20 * thy) * (0.85 + 0.15 * cal) * (0.90 + 0.10 * pit), 0.2, 1.25);
    // the organs are fed on the same clock, and a heart that cannot perfuse is a
    // body that cannot drive: the Cistern caps what the muscles are allowed
    for (const o of this.organs) o.perfuse(dt, 0.35 + tension * 0.4);
    // integrity, not perfusion: output saturates near 1 as soon as the blood is
    // back, so the heart's damage has to bite through the organ itself or a chest
    // hit costs the body nothing at all
    const heart = this.organs.find((o) => o.id === 'heart');
    if (heart) this.force *= 0.70 + 0.30 * heart.integrity;

    return {
      force: this.force,
      leg: this.leg,
      released: [
        this.release[0].knee > 0 && this.clock >= this.release[0].knee,
        this.release[1].knee > 0 && this.clock >= this.release[1].knee,
      ],
      hip: this.release.map((r) => (r.hip > 0 ? +(this.clock - r.hip).toFixed(3) : -1)),
    };
  }

  // What the fight is putting through this body, in the 48's own vocabulary.
  // Phase 2 stays inside the body: effort, pain, injury, breath. Threat, reward
  // and novelty belong to the bot's affect and are wired in a later phase — this
  // deliberately feeds the chemistry nothing it could not feel from inside.
  // THE AFFECT DECAYS. Threat burns off faster than reward fades: the alarm
  // is for now, the satisfaction lingers.
  step_affect(dt) {
    this.body.threat = Math.max(0, (this.body.threat || 0) - dt * 0.55);
    this.body.reward = Math.max(0, (this.body.reward || 0) - dt * 0.4);
  }

  chem_inputs(a, tension) {
    let pain = 0;
    for (const x of this.tissues()) if (x.pain > pain) pain = x.pain;
    const injury = clamp(1 - this.hp() / 100, 0, 1);
    const effort = clamp(Math.abs(a.x) * 0.6 + Math.abs(a.y) * 0.5 + ((a.lh || a.rh) ? 0.2 : 0), 0, 1.5);
    return {
      ActivityDemand: clamp(tension * 1.6 + effort * 0.6, 0, 1.5),
      PainLoad: clamp(pain * 0.8 + injury * 0.6, 0, 1.2),
      InflammatoryLoad: clamp(injury * 1.2, 0, 1),
      BreathDrive: clamp(0.4 + effort * 0.9, 0.05, 1.3),
      Threat: clamp(this.body.threat || 0, 0, 1.5),
      Reward: clamp(this.body.reward || 0, 0, 1.2),
      Novelty: 0,
    };
  }

  // how much the i-side tendons and joints can actually carry
  tendon_eff(i) {
    const t = this.tendons;
    return clamp(((t[`glute-${i}`].efficiency + t[`quad-${i}`].efficiency
      + t[`gastroc-${i}`].efficiency) / 3), 0.15, 1);
  }
  joint_eff(i) {
    const c = this.cartilage;
    return clamp((c[`knee-${i}`].efficiency + c[`hip-${i}`].efficiency) / 2, 0.25, 1);
  }
  arm_eff(i) {
    const t = this.tendons;
    return clamp((t[`biceps-${i}`].efficiency + t[`flexor-${i}`].efficiency) / 2, 0.15, 1);
  }

  // ---- articulation -------------------------------------------------------
  // The arm is three joints, not a direction. The shoulder turns toward the cut,
  // the elbow follows it, the wrist follows the elbow — each one driven by its own
  // muscle pair through its own tendon. A weak or stretched link shows up as an
  // arm that cannot line the steel up.
  arm_state(i, target, held, dt) {
    const st = this.arm[i];
    const delt = this.muscles.deltoid[i];
    const tri = this.muscles.triceps[i];
    const flex = this.muscles.forearm_flexor[i];
    const eff = this.arm_eff(i);
    const tgt = Math.atan2(target.y, target.x);
    const bend = held ? 0.8 : 0.34;
    // the elbow and wrist bend away from the line and come back to it: the arm
    // travels through a bend, it does not teleport to the aim
    const elbow_t = tgt + bend;
    const wrist_t = elbow_t - bend;

    // the rates are the old servo's speeds raised onto the pendulum's clock: a
    // bounded-rate walk covered a small step in step/rate seconds, where the
    // pendulum needs half a natural period whatever the step — 16/11/8 could not
    // answer the aim inside the arm's own probe windows. 34/24/30 arrive where
    // the servo did, with the momentum and the overshoot the servo lacked.
    const sh_rate = 34 * (0.4 + 0.6 * delt.activation) * eff;
    const el_rate = 24 * (0.3 + 0.7 * tri.activation) * eff;
    const wr_rate = 30 * (0.3 + 0.7 * flex.activation) * eff;

    // each joint swings on its own mass: the spring drives it toward the aim,
    // gravity weighs the segment it carries (world-angle chain: -G*cos), and the
    // settle is under-damped on purpose - the arm arrives through the aim, not
    // at it. The gravity scale follows the segment: the whole arm on the
    // shoulder, the forearm on the elbow, the handful on the wrist.
    [st.shoulder, st.w_shoulder] = swing(st.shoulder, st.w_shoulder, tgt, sh_rate, -8 * Math.cos(st.shoulder), dt);
    [st.elbow, st.w_elbow] = swing(st.elbow, st.w_elbow, tgt + bend, el_rate, -4 * Math.cos(st.elbow), dt);
    [st.wrist, st.w_wrist] = swing(st.wrist, st.w_wrist, wrist_t, wr_rate, -1.5 * Math.cos(st.wrist), dt);
    st.eff = eff;

    // the steel points where the wrist points, and reaches as far as the arm is
    // willing to straighten
    const align = 1 - clamp(Math.abs(st.wrist - tgt) / 1.2, 0, 1);
    st.aligned = +align.toFixed(3);
    st.reach = 0.72 + 0.28 * align;
    st.dir = { x: Math.cos(st.wrist), y: Math.sin(st.wrist) };
    return st;
  }

  // The leg chain: hip turns, knee follows, ankle follows. The stride is the hip's
  // angle, so a stiff tendon or a worn knee shortens the step itself.
  leg_state(i, drive, want_lift, dt) {
    const st = this.leg[i];
    const eff = this.tendon_eff(i) * 0.5 + this.joint_eff(i) * 0.5;
    const hip_t = clamp(drive, -1, 1) * (this.body.hip_swing || 0.42);
    st.hip_t = hip_t;   // the commanded swing, kept beside the chain's own angle:
                        // the physics body reads the command, not its own output
    const knee_t = want_lift ? 0.9 : 0.15;
    const ankle_t = want_lift ? 0.55 : 0.08;
    // the leg swings from the hip the way the arm swings from the shoulder, on
    // the chain read from the hang (-G*sin): the stride is the hip's arc, so the
    // step now carries the leg's momentum through it and settles through its own
    // limit. Gravity scale follows the segment: the whole leg on the hip, the
    // shank on the knee, the foot on the ankle.
    [st.hip, st.w_hip] = swing(st.hip, st.w_hip, hip_t, 20 * eff, -3 * Math.sin(st.hip), dt);
    [st.knee, st.w_knee] = swing(st.knee, st.w_knee, knee_t, 14 * eff, -2.5 * Math.sin(st.knee), dt);
    // the ankle swings at twice the old servo rate: the stride's push reads the
    // ankle against its 0.55 plantarflex target every beat, and a half-period of
    // 10 rad/s lagged half the step behind it
    [st.ankle, st.w_ankle] = swing(st.ankle, st.w_ankle, ankle_t, 28 * eff, -1 * Math.sin(st.ankle), dt);
    st.eff = +eff.toFixed(2);
    return st;
  }

  // The arm chain, on the same principle as the leg: the shoulder rotates, the
  // elbow release arrives on brachial latency, the wrist one median latency later.
  arm_chain(i, clock) {
    const shoulder = clock;
    const elbow = clock + this.nerves.brachial[i].latency;
    const wrist = elbow + this.nerves.median[i].latency;
    this.arm_stamps[i] = { shoulder, elbow, wrist };
    return this.arm_stamps[i];
  }

  // ---- damage: one number per tissue, and the body's health is their average --
  // A hit does not come off a single bar. It lands on a region and tears the
  // tissues there; the bar you see is the mean health of every tissue in the body,
  // and every torn one does its job worse.
  tissues() {
    return [
      ...Object.values(this.bones).flat(),
      ...Object.values(this.muscles).flat(),
      ...Object.values(this.nerves).flat(),
      ...Object.values(this.veins).flat(),
      ...Object.values(this.fascia).flat(),
      ...this.all_shared,
      ...this.wing_tissues(),
      this.endocrine,
    ];
  }

  // the wing's tissue list, for the inventory and the tick alike
  wing_tissues() {
    return (this.wings || []).flatMap((w) => [w.humerus, w.radius, w.manus, ...w.quills, ...w.joints]);
  }

  // how whole the wing is: the guard scales by it, and a torn wing covers
  // the body proportionally less
  get wing_state() {
    const list = this.wing_tissues();
    return list.length ? list.reduce((n2, t) => n2 + t.integrity, 0) / list.length : 1;
  }

  // WHAT THE WING PAYS. The share of a blow the wing kept off the body is
  // paid in feather and bone: integrity, pain, and the adrenaline pulse the
  // chemistry reads. The same scale a body blow charges its tissues with.
  wing_damage(power) {
    if (!this.wings) return;
    for (const t of this.wing_tissues()) {
      t.integrity = clamp(t.integrity - power * 0.030, 0, 1);
      t.pain = 1;
    }
    this.endocrine.pulse('adrenaline', clamp(power / 45, 0.05, 0.8));
  }

  hp() {
    // the body's integrity is the integrity of its substance, not a head-count
    // of its parts: every tissue is weighed by the volume it claims, so
    // reading the body in finer detail — a nerve a segment, a gland, a vein
    // bed — does not make it read tougher. A flat mean did exactly that:
    // every part added at integrity 1 diluted every wound, and the damage the
    // same blow did shrank as the inventory grew.
    const t = this.tissues();
    let sum = 0, vol = 0;
    for (const x of t) {
      const v = x.volume > 0 ? x.volume : 0;
      sum += clamp(x.integrity, 0, 1) * v;
      vol += v;
    }
    return +((sum / Math.max(vol, 1e-9)) * 100).toFixed(2);
  }

  region_tissues(region) {
    const B = this.bones, M = this.muscles, N = this.nerves, V = this.veins, F = this.fascia;
    const side = region && region.side === 1 ? 1 : 0;
    switch (region && region.part) {
      case 'head':
        // the neck's own segment: a head blow shakes the cervical spine
        return [B.skull, B.spine[4], this.endocrine];
      case 'legs':
        // the lumbar carries the hip drive: a low blow shakes the base of the
        // column the stride hangs from
        return [B.femur[side], B.tibia[side], B.foot[side], B.spine[0], B.spine[1],
          M.glute[side], M.quadriceps[side],
          M.hamstring[side], M.gastrocnemius[side], M.soleus[side], N.sciatic[side], N.tibial[side],
          V.femoral[side], F.iliotibial[side], F.plantar[side],
          this.tendons[`quad-${side}`], this.tendons[`gastroc-${side}`],
          this.cartilage[`knee-${side}`], this.cartilage[`hip-${side}`],
          this.capsules[`knee-${side}`], this.ligaments[`knee-${side}`], this.skin[`leg-${side}`]];
      case 'arm':
        return [B.humerus[side], B.radius[side], B.hand[side], M.deltoid[side], M.biceps[side],
          M.triceps[side], M.forearm_flexor[side], M.forearm_extensor[side], N.brachial[side],
          N.radial[side], N.median[side], V.brachial[side], F.brachial[side],
          this.tendons[`biceps-${side}`], this.tendons[`flexor-${side}`],
          this.capsules[`elbow-${side}`], this.skin[`arm-${side}`]];
      default:
        return [B.pelvis, B.spine[2], B.spine[3], B.clavicle[side], M.deltoid[side],
          M.glute[side], N.femoral[side], F.thoracolumbar, this.endocrine,
          this.skin[`leg-${side}`]];
    }
  }

  // power → tissue damage. The region takes the blow; the whole body takes a
  // little shock, which is why a mean falls even on a clean hit.
  damage(power, region = { part: 'chest', side: 0 }) {
    const scale = 0.030;
    for (const t of this.region_tissues(region)) {
      t.integrity = clamp(t.integrity - power * scale, 0, 1);
      t.pain = 1;
    }
    for (const t of this.tissues()) {
      t.integrity = clamp(t.integrity - power * 0.004, 0, 1);
    }
    // the blow reaches what is behind the muscle: a hit to the chest is a hit to
    // the Cistern, a hit to the belly is a hit to the refinery behind it
    const reached = { head: ['head'], chest: ['thorax'], legs: ['trunk'], arms: ['trunk'] }[region.part] || [];
    for (const o of this.organs) if (reached.includes(o.region)) o.injure(power);
    this.endocrine.pulse('adrenaline', clamp(power / 45, 0.05, 0.8));
    this.endocrine.pulse('endorphin', clamp(power / 90, 0.02, 0.4));
    return this.hp();
  }

  // WHAT THE BRAMBLE GIVES BACK. The wall is grown out of her whole body, so what
  // it pays back is the whole body and not a region: every tissue takes its share.
  // Healing "the chest" was wrong twice over — the wall is usually standing in
  // front of that chest, so the graft landed on the tissue the wall had just kept
  // whole, and the bar (a mean over every tissue) barely moved. A graft, not a
  // regeneration, and the same global scale a blow reaches the body with.
  heal(power) {
    if (!(power > 0)) return this.hp();
    const t = this.tissues();
    let deficit = 0;
    for (const x of t) deficit += Math.max(0, 1 - x.integrity);
    if (deficit <= 0) return this.hp();
    // A point of the wall's health is a hundredth of her bar, and it is spent on the
    // tissues that are short, in proportion to how short they are. A uniform spread
    // was worse than useless: damage concentrates in a few tissues, so a graft given
    // to everything landed almost entirely on tissue that was already whole.
    const add = (power / 100) * t.length;
    for (const x of t) {
      const short = Math.max(0, 1 - x.integrity);
      if (short <= 0) continue;
      x.integrity = clamp(x.integrity + add * (short / deficit), 0, 1);
    }
    return this.hp();
  }

  // a hit is not just damage: the gland answers it
  hit(power) {
    this.endocrine.pulse('adrenaline', clamp(power / 45, 0.05, 0.8));
    this.endocrine.pulse('endorphin', clamp(power / 90, 0.02, 0.4));
    for (const m of Object.values(this.muscles)) for (const g of m) g.strain(power / 120);
  }

  // what the tests and the HUD ask: is the body built out of everything it should be
  report() {
    const flat = (o) => Object.values(o).flat();
    const muscles = flat(this.muscles);
    return {
      bones: flat(this.bones).length,
      muscles: muscles.length,
      frame: `${this.frame.frame.id}`,
      muscle_mass: +muscles.reduce((n, m) => n + m.volume * 1.06, 0).toFixed(2),
      strands: muscles.reduce((n, m) => n + m.strands.length, 0),
      fascicles: muscles.reduce((n, m) => n + m.fascicles, 0),
      fibres: muscles.reduce((n, m) => n + m.fibres, 0),
      myofibrils: muscles.reduce((n, m) => n + m.myofibrils, 0),
      sarcomeres: muscles.reduce((n, m) => n + m.sarcomeres, 0),
      nerves: flat(this.nerves).length,
      vessels: flat(this.veins).length,
      fasciae: flat(this.fascia).length,
      glands: 1,
      organs: this.organs.length,
      organ_volume: +this.organs.reduce((n, o) => n + o.volume, 0).toFixed(1),
      organ_regions: this.organs.reduce((acc, o) => { acc[o.region] = (acc[o.region] || 0) + 1; return acc; }, {}),
      tendons: Object.keys(this.tendons).length,
      cartilage: Object.keys(this.cartilage).length,
      capsules: Object.keys(this.capsules).length,
      ligaments: Object.keys(this.ligaments).length,
      skin: Object.keys(this.skin).length,
      shared: this.all_shared.length,
      shared_parents: this.all_shared.every((t) => t.parents.length >= 2),
      force: +this.force.toFixed(2),
      hp: this.hp(),
      adrenaline: +this.endocrine.hormones.adrenaline.toFixed(2),
      perfusion: +(muscles.reduce((n, m) => n + m.blood, 0) / muscles.length).toFixed(2),
    };
  }
}

// A JOINT IS A PENDULUM, NOT A POSITION SERVO. The old approach() walked an
// angle at a bounded rate and stopped dead on it - no momentum, no overshoot,
// no weight: a marionette, filmed. A limb is a mass on the muscle's spring:
// it carries its angular velocity through the arc, settles through the target
// under-damped (zeta = 0.45), and sags on its own weight when the muscle is
// slack. The rate is the old servo's angular speed and the spring constant is
// its square, so the pendulum arrives on the clock the servo kept. `g` is the
// gravity torque on the joint (-G*cos for a chain read off the world, -G*sin
// for a chain read off the hang).
function swing(v, w, target, rate, g, dt) {
  const k = rate * rate;
  // the stiffest joint here is 34 rad/s on a 1/120 s step: half a period per
  // substep keeps the settle honest instead of numerically hot
  const sub = Math.max(1, Math.ceil((rate * dt) / 0.25));
  const h = dt / sub;
  for (let i = 0; i < sub; i++) {
    w += (k * (target - v) - 0.9 * rate * w + g) * h;
    v += w * h;
  }
  return [v, w];
}

function iliopsoas_recruit(m, amount, dt) {
  m.recruit(0, amount, dt);
  m.recruit(1, amount * 0.6, dt);
}
