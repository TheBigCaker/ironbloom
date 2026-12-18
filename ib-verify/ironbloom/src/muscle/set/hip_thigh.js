// HIP AND THIGH — the complete named set.
//
// The hip was the last region still carrying group entries: the short external
// rotators were one "gemelli" belly, and the pelvis had no obturator named at
// all. Every named muscle of both regions is its own entry here. The measured
// entries (gluteus maximus, medius, minimus, psoas major, iliacus, the four
// quadriceps heads, the four hamstrings, gracilis, adductor magnus/longus/brevis)
// stay in src/muscle.js and are not repeated.
//
// Masses are kg of contractile tissue per side at the reference male. The hip's
// estimated pool is 0.177 kg per side (the seven groups below); this file spends
// exactly that, so the merged hip still totals 4.610 kg both sides. The thigh adds
// only the capsular muscle the quadriceps leaves out, paid for out of sartorius.
export const BUDGET = 13.460;

export const REPLACES = [
  'piriformis', 'obturator_internus', 'obturator_externus', 'gemelli', 'quadratus_femoris',
  'tfl', 'pectineus',
];

export const MUSCLES = [
  // ---- hip: the short rotators, individually -------------------------------
  { id: 'piriformis', name: 'piriformis', region: 'hip', origin: 'sacral_crest', insert: 'gt', side: true, offset: 0.0298, mass: 0.020, force: 0.05, groups: 1, t0: 0.12, t1: 0.70, est: 'short rotator series' },
  { id: 'obturator_internus', name: 'obturator internus', region: 'hip', origin: 'pelvis', insert: 'gt', side: true, offset: 0.0255, mass: 0.020, force: 0.05, groups: 1, t0: 0.14, t1: 0.74, est: 'short rotator series' },
  { id: 'obturator_externus', name: 'obturator externus', region: 'hip', origin: 'pubis', insert: 'gt', side: true, offset: 0.0234, mass: 0.025, force: 0.06, groups: 1, t0: 0.12, t1: 0.74, est: 'short rotator series' },
  { id: 'gemellus_superior', name: 'superior gemellus', region: 'hip', origin: 'ischial_tuberosity', insert: 'gt', side: true, offset: 0.0238, mass: 0.006, force: 0.012, groups: 1, t0: 0.12, t1: 0.62, est: 'half the gemelli series' },
  { id: 'gemellus_inferior', name: 'inferior gemellus', region: 'hip', origin: 'ischial_tuberosity', insert: 'gt', side: true, offset: 0.0204, mass: 0.006, force: 0.012, groups: 1, t0: 0.12, t1: 0.62, est: 'half the gemelli series' },
  { id: 'quadratus_femoris', name: 'quadratus femoris', region: 'hip', origin: 'ischial_tuberosity', insert: 'gt', side: true, offset: 0.0128, mass: 0.020, force: 0.05, groups: 1, t0: 0.08, t1: 0.62, est: 'short rotator series' },
  { id: 'tfl', name: 'tensor fasciae latae', region: 'hip', origin: 'iliac_crest', insert: 'gerdy', side: true, mass: 0.040, force: 0.10, groups: 1, t0: 0.02, t1: 0.42, est: 'gluteal series' },
  { id: 'pectineus', name: 'pectineus', region: 'hip', origin: 'pubic_crest', insert: 'linea_aspera', side: true, mass: 0.034, force: 0.09, groups: 1, t0: 0.06, t1: 0.70, est: 'adductor series' },
  // Psoas minor is its own TA muscle, present in about 60% of people: a long
  // tendon with a short belly on the front of psoas major. It is paid for out of
  // pectineus, the nearest estimated hip entry, so the hip total is unchanged.
  { id: 'psoas_minor', name: 'psoas minor', region: 'hip', origin: 'lumbar', insert: 'pubic_crest', side: true, offset: 0.0213, mass: 0.006, force: 0.010, groups: 1, t0: 0.10, t1: 0.75, est: 'prevertebral series, present in about 60%' },

  // ---- thigh: the one belly the quadriceps does not cover -------------------
  { id: 'articularis_genus', name: 'articularis genus', region: 'thigh', origin: 'femur_low', insert: 'knee', side: true, mass: 0.005, force: 0.009, groups: 1, t0: 0.24, t1: 0.78, est: 'knee series, capsular muscle paid out of sartorius' },
];
