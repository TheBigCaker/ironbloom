// ---- the organ layer -------------------------------------------------------
// Source: Sol Mech Manifesto, Volume II Doc 2 (Anatomy & Engineering Audit) and
// Volumes III-V for the other three. Every organ is a real subsystem carrying a
// biological name, and the Susanoo list is the shared base: all four chassis are
// built from those organs, with each Corps renaming or adding the ones its
// metabolism needs. Nothing here is invented — if it is not in the manifesto it is
// not in the body.

export class Organ {
  constructor(spec) {
    this.name = spec.name;
    this.id = spec.id;
    this.kind = 'organ';
    this.region = spec.region;          // where in the body it sits
    this.role = spec.role;              // what the subsystem does
    this.volume = spec.volume;          // litres, roughly, against the chassis
    this.blood = 1;                     // perfusion, 0..1 — the vessels feed it
    this.load = 0;                      // metabolic demand, 0..1.5
    this.integrity = 1;
    this.pain = 0;
    this.nerve = spec.nerve || 'vagus';
    this.vessel = spec.vessel || 'aorta';
    this.supply = 1;
  }

  get alive() { return this.integrity > 0; }

  // an organ is fed by its artery and asked for output by its nerve: the supply is
  // whichever is scarcer, which is why a torn vessel starves a healthy organ
  perfuse(dt, demand = 0) {
    this.load = Math.min(1.5, this.load + (demand - this.load) * Math.min(1, dt * 2.4));
    const need = 0.25 + this.load * 0.85;
    this.blood = Math.min(1, this.blood + (this.supply - this.blood) * Math.min(1, dt * 1.8));
    this.supply = Math.max(0, Math.min(1, 0.55 + this.blood * 0.5 - (need - 1) * 0.4));
    this.output = Math.max(0, Math.min(1.25, this.blood * this.integrity * (1 - Math.max(0, this.load - 1) * 0.6)));
    return this.output;
  }

  injure(power) {
    this.integrity = Math.max(0, this.integrity - power * 0.0016);
    this.pain = 1;
    return this.integrity;
  }
}

// The shared base: Unit 00-E Susanoo's audit, throat to feet. Ids are stable so a
// titan can rename an organ without changing its slot in the body.
const BASE = [
  { id: 'pineal', name: 'Pineal Gland', region: 'head', role: 'black box — flight recorder', volume: 0.4, nerve: 'optic', vessel: 'carotid' },
  { id: 'sensorium', name: 'Sensorium', region: 'head', role: 'face — lidar, thermal, ground radar', volume: 1.2, nerve: 'optic', vessel: 'carotid' },
  { id: 'maw', name: 'Maw', region: 'neck', role: 'omni-intake, tungsten-carbide drums', volume: 6.0, nerve: 'trigeminal', vessel: 'carotid' },
  { id: 'esophagus', name: 'Esophagus', region: 'neck', role: 'kiln — flash torrefaction', volume: 4.5, nerve: 'vagus', vessel: 'carotid' },
  { id: 'stomach_1', name: 'Throat (Stomach 1)', region: 'neck', role: 'gasifier — base load fuel', volume: 8.0, nerve: 'vagus', vessel: 'aorta' },
  { id: 'cecum', name: 'Cecum', region: 'abdomen', role: 'sealed anaerobic tank — silent hydrogen', volume: 5.0, nerve: 'vagus', vessel: 'mesenteric' },
  { id: 'eden_core', name: 'Eden Core', region: 'thorax', role: 'life support farm — chicken, rice, algae', volume: 22.0, nerve: 'vagus', vessel: 'aorta' },
  { id: 'thymus', name: 'Thymus', region: 'thorax', role: 'AI governor and electronic warfare', volume: 2.0, nerve: 'vagus', vessel: 'aorta' },
  { id: 'heart', name: 'Cistern (the Heart)', region: 'thorax', role: 'fluid sphere — pilot cockpit and cardiac output', volume: 9.0, nerve: 'cardiac', vessel: 'aorta' },
  { id: 'stomach_2', name: 'Gizzard (Stomach 2)', region: 'abdomen', role: 'macerator and sorter', volume: 7.0, nerve: 'vagus', vessel: 'mesenteric' },
  { id: 'liver', name: 'Liver', region: 'abdomen', role: 'refinery — oil press and larvae', volume: 14.0, nerve: 'vagus', vessel: 'portal' },
  { id: 'spleen', name: 'Spleen', region: 'abdomen', role: 'foundry — wire-arc printer', volume: 6.0, nerve: 'vagus', vessel: 'splenic' },
  { id: 'omentum', name: 'Omentum', region: 'abdomen', role: 'chiller — turbo-expander, cryo-coolant', volume: 3.0, nerve: 'vagus', vessel: 'mesenteric' },
  { id: 'pancreas', name: 'Pancreas', region: 'abdomen', role: 'Hourglass — sand battery, silent steam', volume: 4.0, nerve: 'vagus', vessel: 'mesenteric' },
  { id: 'kidneys', name: 'Kidneys', region: 'abdomen', role: 'hydrolysis — hydrogen from scrap', volume: 3.5, nerve: 'vagus', vessel: 'renal' },
  { id: 'artery', name: '9-Ply Immortal Artery', region: 'trunk', role: 'active thermal railgun — heat out, power in', volume: 11.0, nerve: 'vagus', vessel: 'aorta' },
];

// What each Corps changes. Susanoo is the base, untouched.
const VARIANTS = {
  susanoo: {},
  jupiter: {
    stomach_2: { name: 'Crucible (stomach)', role: 'plasma arc furnace — smelting stomach' },
    liver: { name: 'Separator (liver)', role: 'centrifugal density sorter' },
    spleen: { name: 'Foundry (spleen)', role: 'continuous caster' },
    kidneys: { name: 'Fixer (kidney)', role: 'nitrogen arc reactor' },
    extra: [
      { id: 'spike', name: 'The Spike', region: 'thorax', role: 'geothermal energy harvester', volume: 5.0, nerve: 'vagus', vessel: 'aorta' },
      { id: 'slab', name: 'The Slab (skin)', region: 'trunk', role: 'heavy dermis — the stone', volume: 8.0, nerve: 'somatic', vessel: 'cutaneous' },
    ],
  },
  persephone: {
    stomach_2: { name: 'Mulcher (gut)', role: 'anaerobic digester' },
    artery: { name: 'The Vats (blood)', role: 'microbial synthesis array' },
    extra: [
      { id: 'womb', name: 'The Womb', region: 'abdomen', role: 'cryo-genetic bank', volume: 4.0, nerve: 'vagus', vessel: 'uterine' },
      { id: 'loom', name: 'Loom Arm', region: 'thorax', role: 'manufacturing and textiles', volume: 3.0, nerve: 'brachial', vessel: 'aorta' },
    ],
  },
  apollo: {
    eden_core: { name: 'Lungs (cloud harvester)', role: 'condenses water out of the air' },
    thymus: { name: 'Oracle (brain)', role: 'stratospheric server and forecast' },
    extra: [
      { id: 'wings', name: 'Wings', region: 'trunk', role: 'solar array', volume: 7.0, nerve: 'somatic', vessel: 'aorta' },
      { id: 'beam', name: 'The Beam', region: 'thorax', role: 'power transmitter', volume: 2.5, nerve: 'vagus', vessel: 'aorta' },
    ],
  },
};

// The organ set for one chassis: the shared base, renamed and extended by Corps.
export function organ_specs(cls) {
  // takes either the class or the frame record: the anatomy holds the frame
  const id = (cls && (cls.id || (cls.frame && cls.frame.id))) || 'susanoo';
  const variant = VARIANTS[id] || {};
  const list = BASE.map((o) => {
    const v = variant[o.id];
    return v ? { ...o, ...v, base: o.name } : { ...o, base: o.name };
  });
  for (const o of variant.extra || []) list.push({ ...o, base: null });
  return list;
}

// one line per organ, for the tests and the HUD
export function organ_report(organs) {
  const list = Array.isArray(organs) ? organs : Object.values(organs);
  return {
    count: list.length,
    volume: +list.reduce((n, o) => n + o.volume, 0).toFixed(1),
    regions: list.reduce((acc, o) => { acc[o.region] = (acc[o.region] || 0) + 1; return acc; }, {}),
    output: +(list.reduce((n, o) => n + o.output, 0) / Math.max(1, list.length)).toFixed(2),
    intact: list.every((o) => o.integrity > 0),
  };
}
