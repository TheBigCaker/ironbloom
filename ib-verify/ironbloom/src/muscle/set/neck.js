// THE NECK, IN FULL.
//
// The library used to hold seven neck groups standing in for the whole region.
// This set names every muscle the neck actually has: the superficial sheet, the
// scalene and prevertebral series, the six suboccipital muscles, the hyoid
// muscles, and the pharynx and larynx that the throat carries.
//
// BUDGET is the region's share of the reference body's contractile mass, both
// sides (kg). The sternocleidomastoid is already in the measured library at
// 0.060 kg per side and is NOT replaced, so this file must sum to
// 0.550 - 2 * 0.060 = 0.430 kg. Every entry's mass is a share of that budget,
// placed by the muscle's relative cross-section: the measured rows are the only
// ones that claim a measured volume, and nothing here claims one.
//
// Anchors are the coarse joints the shared solve carries. The larynx and the
// pharynx have no joints of their own at this resolution, so they span the
// neck-to-hyoid line at their own depths; the note on each row says so.
export const REGION = 'neck';
export const BUDGET = 0.430;            // kg both sides; + 0.120 SCM = 0.550
export const REPLACES = [
  'scalenes', 'splenius', 'semispinalis_capitis', 'longus_colli',
  'longus_capitis', 'platysma', 'suboccipital',
];

export const MUSCLES = [
  // ---- superficial sheet -----------------------------------------------------
  { id: 'platysma', name: 'platysma', region: 'neck', origin: 'jaw', insert: 'clavicle', side: true, offset: 0.0298, mass: 0.008, force: 0.0136, groups: 1, t0: 0.02, t1: 0.92, est: 'skin sheet, scaled to the neck budget' },

  // ---- scalenes --------------------------------------------------------------
  // C3-C6 transverse processes to the first rib; the posterior belly reaches rib 2,
  // which this frame does not anchor separately.
  { id: 'scalenus_anterior', name: 'scalenus anterior', region: 'neck', origin: 'neck', insert: 'rib_1', side: true, offset: 0.0128, mass: 0.010, force: 0.017, groups: 1, t0: 0.06, t1: 0.88, est: 'scalene series, split of the scalenes total' },
  { id: 'scalenus_medius', name: 'scalenus medius', region: 'neck', origin: 'neck', insert: 'rib_1', side: true, offset: 0.017, mass: 0.013, force: 0.0221, groups: 1, t0: 0.06, t1: 0.88, est: 'scalene series, split of the scalenes total' },
  { id: 'scalenus_posterior', name: 'scalenus posterior', region: 'neck', origin: 'neck', insert: 'rib_1', side: true, offset: 0.0128, mass: 0.008, force: 0.0136, groups: 1, t0: 0.08, t1: 0.90, est: 'scalene series, split of the scalenes total' },

  // ---- splenius series -------------------------------------------------------
  { id: 'splenius_capitis', name: 'splenius capitis', region: 'neck', origin: 'neck', insert: 'nuchal_line', side: true, offset: 0.0191, mass: 0.020, force: 0.034, groups: 1, t0: 0.05, t1: 0.86, est: 'paravertebral series, split of the splenius total' },
  { id: 'splenius_cervicis', name: 'splenius cervicis', region: 'neck', origin: 'thoracic', insert: 'neck', side: true, offset: 0.017, mass: 0.011, force: 0.0187, groups: 1, t0: 0.08, t1: 0.88, est: 'paravertebral series, split of the splenius total' },

  // ---- semispinalis series ---------------------------------------------------
  { id: 'semispinalis_capitis', name: 'semispinalis capitis', region: 'neck', origin: 'thoracic', insert: 'nuchal_line', side: true, offset: 0.0221, mass: 0.021, force: 0.0357, groups: 1, t0: 0.04, t1: 0.88, est: 'paravertebral series, split of the semispinalis total' },
  { id: 'semispinalis_cervicis', name: 'semispinalis cervicis', region: 'neck', origin: 'thoracic', insert: 'neck', side: true, offset: 0.0204, mass: 0.012, force: 0.0204, groups: 1, t0: 0.06, t1: 0.86, est: 'paravertebral series, split of the semispinalis total' },

  // ---- prevertebral and suboccipital ----------------------------------------
  { id: 'longus_colli', name: 'longus colli', region: 'neck', origin: 'thoracic', insert: 'neck', side: true, offset: 0.017, mass: 0.010, force: 0.017, groups: 1, t0: 0.04, t1: 0.90, est: 'prevertebral series, split of the longus colli total' },
  { id: 'longus_capitis', name: 'longus capitis', region: 'neck', origin: 'neck', insert: 'skull', side: true, offset: 0.0153, mass: 0.007, force: 0.0119, groups: 1, t0: 0.05, t1: 0.92, est: 'prevertebral series, split of the longus capitis total' },
  { id: 'rectus_capitis_anterior', name: 'rectus capitis anterior', region: 'neck', origin: 'neck', insert: 'skull', side: true, offset: 0.0128, mass: 0.003, force: 0.0051, groups: 1, t0: 0.10, t1: 0.60, est: 'suboccipital series' },
  { id: 'rectus_capitis_lateralis', name: 'rectus capitis lateralis', region: 'neck', origin: 'neck', insert: 'mastoid', side: true, offset: 0.0094, mass: 0.002, force: 0.004, groups: 1, t0: 0.10, t1: 0.55, est: 'suboccipital series' },
  { id: 'obliquus_capitis_superior', name: 'obliquus capitis superior', region: 'neck', origin: 'neck', insert: 'nuchal_line', side: true, offset: 0.0145, mass: 0.003, force: 0.0051, groups: 1, t0: 0.05, t1: 0.45, est: 'suboccipital series, C1 to the occiput' },
  { id: 'obliquus_capitis_inferior', name: 'obliquus capitis inferior', region: 'neck', origin: 'neck', insert: 'mastoid', side: true, offset: 0.017, mass: 0.003, force: 0.0051, groups: 1, t0: 0.10, t1: 0.50, est: 'suboccipital series, the axis to the atlas, stylised on the mastoid anchor' },
  { id: 'rectus_capitis_posterior_major', name: 'rectus capitis posterior major', region: 'neck', origin: 'neck', insert: 'nuchal_line', side: true, offset: 0.0187, mass: 0.003, force: 0.0051, groups: 1, t0: 0.06, t1: 0.50, est: 'suboccipital series' },
  { id: 'rectus_capitis_posterior_minor', name: 'rectus capitis posterior minor', region: 'neck', origin: 'neck', insert: 'nuchal_line', side: true, offset: 0.0153, mass: 0.002, force: 0.004, groups: 1, t0: 0.08, t1: 0.46, est: 'suboccipital series' },

  // ---- suprahyoid ------------------------------------------------------------
  { id: 'digastric_anterior', name: 'digastric, anterior belly', region: 'neck', origin: 'jaw', insert: 'hyoid', side: true, offset: 0.0145, mass: 0.006, force: 0.0102, groups: 1, t0: 0.10, t1: 0.80, est: 'suprahyoid series' },
  { id: 'digastric_posterior', name: 'digastric, posterior belly', region: 'neck', origin: 'mastoid', insert: 'hyoid', side: true, offset: 0.0051, mass: 0.004, force: 0.0068, groups: 1, t0: 0.10, t1: 0.80, est: 'suprahyoid series' },
  { id: 'stylohyoid', name: 'stylohyoid', region: 'neck', origin: 'mastoid', insert: 'hyoid', side: true, offset: 0.0026, mass: 0.002, force: 0.004, groups: 1, t0: 0.08, t1: 0.72, est: 'suprahyoid series' },
  { id: 'mylohyoid', name: 'mylohyoid', region: 'neck', origin: 'jaw', insert: 'hyoid', side: true, offset: 0.0196, mass: 0.007, force: 0.0119, groups: 1, t0: 0.12, t1: 0.78, est: 'suprahyoid series, the floor of the mouth' },
  { id: 'geniohyoid', name: 'geniohyoid', region: 'neck', origin: 'jaw', insert: 'hyoid', side: true, offset: 0.0213, mass: 0.003, force: 0.0051, groups: 1, t0: 0.15, t1: 0.70, est: 'suprahyoid series' },

  // ---- infrahyoid ------------------------------------------------------------
  { id: 'sternohyoid', name: 'sternohyoid', region: 'neck', origin: 'sternum', insert: 'hyoid', side: true, offset: 0.0196, mass: 0.006, force: 0.0102, groups: 1, t0: 0.04, t1: 0.86, est: 'infrahyoid strap series' },
  { id: 'sternothyroid', name: 'sternothyroid', region: 'neck', origin: 'sternum', insert: 'neck', side: true, offset: 0.017, mass: 0.004, force: 0.0068, groups: 1, t0: 0.06, t1: 0.82, est: 'infrahyoid strap series, to the larynx' },
  { id: 'thyrohyoid', name: 'thyrohyoid', region: 'neck', origin: 'neck', insert: 'hyoid', side: true, offset: 0.0187, mass: 0.003, force: 0.0051, groups: 1, t0: 0.10, t1: 0.60, est: 'infrahyoid strap series, larynx to hyoid' },
  { id: 'omohyoid', name: 'omohyoid', region: 'neck', origin: 'scapula', insert: 'hyoid', side: true, offset: 0.0085, mass: 0.004, force: 0.0068, groups: 1, t0: 0.05, t1: 0.88, est: 'infrahyoid strap series, scapular belly to the intermediate tendon' },

  // ---- pharynx ---------------------------------------------------------------
  // The constrictors wrap a tube this frame does not carry; each spans the
  // hyoid-to-neck line at its own depth and is trimmed to its own third.
  { id: 'superior_constrictor', name: 'superior pharyngeal constrictor', region: 'neck', origin: 'hyoid', insert: 'neck', side: true, offset: 0.0128, mass: 0.005, force: 0.0085, groups: 1, t0: 0.15, t1: 0.85, est: 'pharyngeal tube series, stylised on the hyoid-neck line' },
  { id: 'middle_constrictor', name: 'middle pharyngeal constrictor', region: 'neck', origin: 'hyoid', insert: 'neck', side: true, offset: 0.0102, mass: 0.004, force: 0.0068, groups: 1, t0: 0.25, t1: 0.85, est: 'pharyngeal tube series' },
  { id: 'inferior_constrictor', name: 'inferior pharyngeal constrictor', region: 'neck', origin: 'neck', insert: 'neck_base', side: true, offset: 0.0085, mass: 0.005, force: 0.0085, groups: 1, t0: 0.10, t1: 0.80, est: 'pharyngeal tube series, larynx to the cricoid level' },
  { id: 'stylopharyngeus', name: 'stylopharyngeus', region: 'neck', origin: 'mastoid', insert: 'neck', side: true, offset: 0.0068, mass: 0.002, force: 0.004, groups: 1, t0: 0.10, t1: 0.85, est: 'pharyngeal elevator series' },
  { id: 'salpingopharyngeus', name: 'salpingopharyngeus', region: 'neck', origin: 'neck', insert: 'hyoid', side: true, offset: 0.0077, mass: 0.001, force: 0.004, groups: 1, t0: 0.20, t1: 0.80, est: 'pharyngeal elevator series, the Eustachian fold' },
  { id: 'palatopharyngeus', name: 'palatopharyngeus', region: 'neck', origin: 'neck', insert: 'hyoid', side: true, offset: 0.0094, mass: 0.003, force: 0.0051, groups: 1, t0: 0.15, t1: 0.85, est: 'pharyngeal elevator series, soft palate to the pharynx' },

  // ---- larynx ----------------------------------------------------------------
  // Laryngeal muscles are 1-6 g each and have no joints at this resolution: each
  // is a short belly on the cricoid-thyroid-hyoid line, at its own depth.
  { id: 'cricothyroid', name: 'cricothyroid', region: 'neck', origin: 'neck', insert: 'hyoid', side: true, offset: 0.0145, mass: 0.004, force: 0.0068, groups: 1, t0: 0.35, t1: 0.78, est: 'laryngeal series, cricoid to thyroid' },
  { id: 'posterior_cricoarytenoid', name: 'posterior cricoarytenoid', region: 'neck', origin: 'neck', insert: 'hyoid', side: true, offset: 0.0136, mass: 0.003, force: 0.0051, groups: 1, t0: 0.45, t1: 0.80, est: 'laryngeal series, the only abductor of the folds' },
  { id: 'lateral_cricoarytenoid', name: 'lateral cricoarytenoid', region: 'neck', origin: 'neck', insert: 'hyoid', side: true, offset: 0.0034, mass: 0.003, force: 0.0051, groups: 1, t0: 0.45, t1: 0.80, est: 'laryngeal series' },
  { id: 'arytenoideus', name: 'arytenoideus', region: 'neck', origin: 'neck', insert: 'hyoid', side: true, offset: 0.0085, mass: 0.002, force: 0.004, groups: 1, t0: 0.55, t1: 0.85, est: 'laryngeal series, the transverse and oblique pair' },
  { id: 'thyroarytenoid', name: 'thyroarytenoid', region: 'neck', origin: 'hyoid', insert: 'neck', side: true, offset: 0.0051, mass: 0.005, force: 0.0085, groups: 1, t0: 0.40, t1: 0.82, est: 'laryngeal series' },
  { id: 'vocalis', name: 'vocalis', region: 'neck', origin: 'hyoid', insert: 'neck', side: true, offset: 0.0017, mass: 0.003, force: 0.0051, groups: 1, t0: 0.50, t1: 0.85, est: 'laryngeal series, the medial thyroarytenoid fibres' },
];
