// THE TRUNK SET — the named muscles of the back, thorax, abdominal wall and
// pelvic floor, one entry per muscle instead of one per group.
//
// Regional budget is the trunk's share of the reference body's contractile mass,
// 7.123 kg both sides. The entries this file replaces were a mixture of measured
// groups and estimates, so the split honours each parent's total:
//   erector spinae 0.585 (Riem 2025 MRI, 552 cm^3) and external oblique 0.215 are
//   divided among their named members and the members sum to the parent;
//   multifidus 0.236 keeps its measured mass as one entry;
//   external intercostals keeps its 0.19 (cadaver 358 g total, age-corrected);
//   everything that was previously an estimate (internal/innermost intercostals,
//   rhomboids, serratus, levator scapulae, pectoralis minor, the oblique and
//   transversus layers, quadratus lumborum, the pelvic floor) is re-estimated, and
//   the genuinely missing members — the rotatores, semispinalis thoracis,
//   interspinales, intertransversarii, levatores costarum, subcostales,
//   transversus thoracis, subclavius, pyramidalis and the perineal muscles — take
//   their share of that same estimated pool. No entry claims a source it does not
//   have: `est` says what the number rests on.
//
// origin/insert are joint names the shared solve returns and ANCHOR_BONE resolves,
// so a belly starts and ends on bones the frame actually has. z is the torso's own
// depth: negative behind the spine, positive in front of it.

// the region's budget is 7.123 kg both sides; five measured entries stay in
// src/muscle.js and are NOT replaced, so this file carries the rest:
//   HELD_MASS 3.321 + MUSCLES 3.802 = 7.123
export const BUDGET = 7.123;
export const HELD = ['trapezius', 'pectoralis', 'latissimus', 'rectus_abdominis', 'diaphragm'];
export const HELD_MASS = 3.321;
export const REPLACES = [
  'erector_spinae', 'multifidus', 'intercostals', 'intercostals_deep',
  'obliques', 'obliques_internal', 'transversus', 'quadratus_lumborum',
  'rhomboid', 'serratus', 'serratus_posterior', 'pectoralis_minor',
  'levator_scapulae', 'pelvic_floor',
];

export const MUSCLES = [
  // ---- erector spinae, split from the measured 552 cm^3 ----------------
  { id: 'spinalis_thoracis', name: 'spinalis thoracis', region: 'trunk', origin: 'lumbar', insert: 'thoracic', side: true, offset: 0.0255, mass: 0.055, force: 0.094, groups: 1, t0: 0.05, t1: 0.88, est: 'split of erector spinae measured total' },
  { id: 'spinalis_cervicis', name: 'spinalis cervicis', region: 'trunk', origin: 'thoracic', insert: 'neck_base', side: true, offset: 0.0247, mass: 0.012, force: 0.020, groups: 1, t0: 0.10, t1: 0.82, est: 'split of erector spinae measured total' },
  { id: 'longissimus_thoracis', name: 'longissimus thoracis', region: 'trunk', origin: 'sacral_crest', insert: 'ribs_lower', side: true, offset: 0.0277, mass: 0.245, force: 0.417, groups: 2, t0: 0.04, t1: 0.90, est: 'split of erector spinae measured total' },
  { id: 'longissimus_cervicis', name: 'longissimus cervicis', region: 'trunk', origin: 'thoracic', insert: 'neck', side: true, offset: 0.0247, mass: 0.045, force: 0.077, groups: 1, t0: 0.06, t1: 0.86, est: 'split of erector spinae measured total' },
  { id: 'longissimus_capitis', name: 'longissimus capitis', region: 'trunk', origin: 'thoracic', insert: 'nuchal_line', side: true, offset: 0.0234, mass: 0.040, force: 0.068, groups: 1, t0: 0.04, t1: 0.82, est: 'split of erector spinae measured total' },
  { id: 'iliocostalis_lumborum', name: 'iliocostalis lumborum', region: 'trunk', origin: 'sacral_crest', insert: 'ribs_lower', side: true, offset: 0.0319, mass: 0.105, force: 0.179, groups: 2, t0: 0.04, t1: 0.86, est: 'split of erector spinae measured total' },
  { id: 'iliocostalis_thoracis', name: 'iliocostalis thoracis', region: 'trunk', origin: 'ribs_lower', insert: 'ribs_upper', side: true, offset: 0.034, mass: 0.060, force: 0.102, groups: 1, t0: 0.06, t1: 0.88, est: 'split of erector spinae measured total' },
  { id: 'iliocostalis_cervicis', name: 'iliocostalis cervicis', region: 'trunk', origin: 'ribs_upper', insert: 'neck', side: true, offset: 0.0298, mass: 0.023, force: 0.039, groups: 1, t0: 0.08, t1: 0.86, est: 'split of erector spinae measured total' },

  // ---- transversospinal system ----------------------------------------
  { id: 'multifidus', name: 'multifidus', region: 'trunk', origin: 'sacral_crest', insert: 'thoracic', side: true, offset: 0.0191, mass: 0.236, force: 0.401, groups: 1, t0: 0.05, t1: 0.90, est: 'measured total held as one entry' },
  { id: 'semispinalis_thoracis', name: 'semispinalis thoracis', region: 'trunk', origin: 'thoracic', insert: 'neck_base', side: true, offset: 0.0204, mass: 0.038, force: 0.065, groups: 1, t0: 0.06, t1: 0.88, est: 'depth series, thinned from multifidus' },
  { id: 'rotatores_breves', name: 'rotatores breves', region: 'trunk', origin: 'thoracic', insert: 'spine', side: true, offset: 0.017, mass: 0.018, force: 0.031, groups: 1, heads: 11, spread: 0.3, t0: 0.10, t1: 0.55, est: 'depth series, one belly per thoracic level' },
  { id: 'rotatores_longi', name: 'rotatores longi', region: 'trunk', origin: 'lumbar', insert: 'thoracic', side: true, offset: 0.0179, mass: 0.012, force: 0.020, groups: 1, heads: 4, spread: 0.3, t0: 0.10, t1: 0.62, est: 'depth series, skipped-level rotatores' },
  { id: 'interspinales', name: 'interspinales', region: 'trunk', origin: 'spine', insert: 'thoracic', side: true, offset: 0.0128, mass: 0.010, force: 0.017, groups: 1, heads: 6, spread: 0.3, t0: 0.15, t1: 0.60, est: 'short segmental series' },
  { id: 'intertransversarii', name: 'intertransversarii', region: 'trunk', origin: 'lumbar', insert: 'spine', side: true, offset: 0.0149, mass: 0.010, force: 0.017, groups: 1, heads: 5, spread: 0.4, t0: 0.15, t1: 0.58, est: 'short segmental series' },
  { id: 'levatores_costarum', name: 'levatores costarum', region: 'trunk', origin: 'thoracic', insert: 'ribs_upper', side: true, offset: 0.0213, mass: 0.016, force: 0.027, groups: 1, heads: 6, spread: 0.5, t0: 0.06, t1: 0.55, est: 'segmental series, one belly per rib' },

  // ---- thoracic wall ---------------------------------------------------
  { id: 'intercostals_external', name: 'external intercostals', region: 'trunk', origin: 'ribs_upper', insert: 'ribs_lower', side: true, offset: 0.0447, mass: 0.190, force: 0.323, groups: 1, heads: 11, spread: 0.9, t0: 0.02, t1: 0.95, est: 'held from cadaver 358 g total, age-corrected' },
  { id: 'intercostals_internal', name: 'internal intercostals', region: 'trunk', origin: 'ribs_lower', insert: 'ribs_upper', side: true, offset: 0.0383, mass: 0.055, force: 0.094, groups: 1, heads: 11, spread: 0.9, t0: 0.02, t1: 0.95, est: 'second intercostal layer, thinned from the external' },
  { id: 'intercostals_innermost', name: 'innermost intercostals', region: 'trunk', origin: 'costal_margin', insert: 'ribs_upper', side: true, offset: 0.0332, mass: 0.022, force: 0.037, groups: 1, heads: 11, spread: 0.8, t0: 0.04, t1: 0.95, est: 'third intercostal layer' },
  { id: 'subcostales', name: 'subcostales', region: 'trunk', origin: 'rib_12', insert: 'ribs_upper', side: true, offset: 0.0306, mass: 0.014, force: 0.024, groups: 1, heads: 3, spread: 0.6, t0: 0.10, t1: 0.62, est: 'posterior thoracic wall series' },
  { id: 'transversus_thoracis', name: 'transversus thoracis', region: 'trunk', origin: 'sternum_low', insert: 'ribs_lower', side: true, offset: 0.0255, mass: 0.014, force: 0.024, groups: 1, heads: 4, spread: 0.7, t0: 0.08, t1: 0.55, est: 'anterior thoracic wall series' },
  { id: 'serratus_posterior_superior', name: 'serratus posterior superior', region: 'trunk', origin: 'neck_base', insert: 'ribs_upper', side: true, offset: 0.034, mass: 0.014, force: 0.024, groups: 1, heads: 4, spread: 0.6, t0: 0.08, t1: 0.86, est: 'respiratory series, upper slip' },
  { id: 'serratus_posterior_inferior', name: 'serratus posterior inferior', region: 'trunk', origin: 'thoracic', insert: 'ribs_lower', side: true, offset: 0.034, mass: 0.018, force: 0.031, groups: 1, heads: 4, spread: 0.6, t0: 0.08, t1: 0.88, est: 'respiratory series, lower slip' },

  // ---- shoulder girdle, thoracic side ---------------------------------
  { id: 'serratus_anterior', name: 'serratus anterior', region: 'trunk', origin: 'ribs_upper', insert: 'scapula', side: true, offset: 0.0468, mass: 0.084, force: 0.143, groups: 1, heads: 9, spread: 0.9, t0: 0.08, t1: 0.84, est: 'lateral chest series, one digit per rib' },
  { id: 'rhomboid_major', name: 'rhomboid major', region: 'trunk', origin: 'thoracic', insert: 'scapula_spine', side: true, offset: 0.0383, mass: 0.040, force: 0.068, groups: 1, t0: 0.05, t1: 0.86, est: 'paravertebral sheet' },
  { id: 'rhomboid_minor', name: 'rhomboid minor', region: 'trunk', origin: 'neck_base', insert: 'scapula_spine', side: true, offset: 0.0362, mass: 0.018, force: 0.031, groups: 1, t0: 0.08, t1: 0.70, est: 'paravertebral sheet, upper slip' },
  { id: 'levator_scapulae', name: 'levator scapulae', region: 'trunk', origin: 'neck', insert: 'scapula', side: true, offset: 0.0255, mass: 0.040, force: 0.068, groups: 1, heads: 4, spread: 0.4, t0: 0.06, t1: 0.86, est: 'paravertebral series' },
  { id: 'pectoralis_minor', name: 'pectoralis minor', region: 'trunk', origin: 'ribs_upper', insert: 'scapula', side: true, offset: 0.0426, mass: 0.032, force: 0.054, groups: 1, heads: 3, spread: 0.4, t0: 0.08, t1: 0.86, est: 'pectoral series' },
  { id: 'subclavius', name: 'subclavius', region: 'trunk', origin: 'rib_1', insert: 'clavicle', side: true, offset: 0.0362, mass: 0.006, force: 0.010, groups: 1, t0: 0.10, t1: 0.70, est: 'small girdle series' },

  // ---- abdominal wall --------------------------------------------------
  { id: 'obliques_external', name: 'external oblique', region: 'trunk', origin: 'ribs_lower', insert: 'iliac_crest', side: true, offset: 0.0447, mass: 0.215, force: 0.366, groups: 2, t0: 0.04, t1: 0.86, est: 'held from measured total' },
  { id: 'obliques_internal', name: 'internal oblique', region: 'trunk', origin: 'iliac_crest', insert: 'ribs_lower', side: true, offset: 0.0404, mass: 0.069, force: 0.117, groups: 2, t0: 0.04, t1: 0.86, est: 'abdominal wall series, matched to external oblique' },
  { id: 'transversus_abdominis', name: 'transversus abdominis', region: 'trunk', origin: 'iliac_crest', insert: 'costal_margin', side: true, offset: 0.0298, mass: 0.045, force: 0.077, groups: 1, t0: 0.04, t1: 0.90, est: 'abdominal wall series, deepest layer' },
  { id: 'pyramidalis', name: 'pyramidalis', region: 'trunk', origin: 'pubic_crest', insert: 'navel', side: true, offset: 0.0426, mass: 0.008, force: 0.014, groups: 1, t0: 0.10, t1: 0.75, est: 'small abdominal series' },
  { id: 'quadratus_lumborum', name: 'quadratus lumborum', region: 'trunk', origin: 'iliac_crest', insert: 'rib_12', side: true, offset: 0.0213, mass: 0.048, force: 0.082, groups: 1, t0: 0.06, t1: 0.88, est: 'paravertebral series' },

  // ---- pelvic floor and perineum ---------------------------------------
  { id: 'levator_ani', name: 'levator ani', region: 'trunk', origin: 'pubic_crest', insert: 'coccyx', side: true, offset: 0.0128, mass: 0.009, force: 0.020, groups: 1, t0: 0.10, t1: 0.85, est: 'pelvic floor series' },
  { id: 'coccygeus', name: 'coccygeus', region: 'trunk', origin: 'coccyx', insert: 'ischial_tuberosity', side: true, offset: 0.0085, mass: 0.003, force: 0.010, groups: 1, t0: 0.10, t1: 0.60, est: 'pelvic floor series, posterior' },
  { id: 'iliococcygeus', name: 'iliococcygeus', region: 'trunk', origin: 'ischial_tuberosity', insert: 'coccyx', side: true, offset: 0.0085, mass: 0.004, force: 0.010, groups: 1, t0: 0.10, t1: 0.70, est: 'pelvic floor series, lateral' },
  { id: 'puborectalis', name: 'puborectalis', region: 'trunk', origin: 'pubic_crest', insert: 'sacrum', side: true, offset: 0.0106, mass: 0.0035, force: 0.010, groups: 1, t0: 0.12, t1: 0.78, est: 'pelvic floor series, sphincteric sling' },
  { id: 'pubococcygeus', name: 'pubococcygeus', region: 'trunk', origin: 'symphysis', insert: 'coccyx', side: true, offset: 0.0094, mass: 0.002, force: 0.010, groups: 1, t0: 0.12, t1: 0.80, est: 'pelvic floor series, anterior' },
  { id: 'sphincter_ani_externus', name: 'sphincter ani externus', region: 'trunk', origin: 'coccyx', insert: 'symphysis', side: true, offset: 0.0085, mass: 0.006, force: 0.010, groups: 1, t0: 0.15, t1: 0.85, est: 'perineal ring series' },
  { id: 'bulbospongiosus', name: 'bulbospongiosus', region: 'trunk', origin: 'symphysis', insert: 'ischial_tuberosity', side: true, offset: 0.0128, mass: 0.004, force: 0.010, groups: 1, t0: 0.12, t1: 0.82, est: 'perineal series' },
  { id: 'ischiocavernosus', name: 'ischiocavernosus', region: 'trunk', origin: 'ischial_tuberosity', insert: 'symphysis', side: true, offset: 0.0119, mass: 0.003, force: 0.010, groups: 1, t0: 0.12, t1: 0.78, est: 'perineal series' },
  { id: 'transverse_perinei_superficial', name: 'superficial transverse perinei', region: 'trunk', origin: 'ischial_tuberosity', insert: 'coccyx', side: true, offset: 0.0102, mass: 0.002, force: 0.010, groups: 1, t0: 0.15, t1: 0.80, est: 'perineal series' },
  { id: 'transverse_perinei_deep', name: 'deep transverse perinei', region: 'trunk', origin: 'ischial_tuberosity', insert: 'pubic_crest', side: true, offset: 0.0094, mass: 0.002, force: 0.010, groups: 1, t0: 0.15, t1: 0.80, est: 'perineal series, deep layer' },
  // The two named muscles of the pelvic outlet that the perineal ring did not
  // carry: the cremaster (a sheet of the internal oblique, present in most men)
  // and the external urethral sphincter (striated, so it belongs here rather than
  // with the smooth internal sphincter). Masses come out of the levator and
  // perineal pool, which is where their tissue sits.
  { id: 'cremaster', name: 'cremaster', region: 'trunk', origin: 'pubic_crest', insert: 'pubis', side: true, offset: 0.0085, mass: 0.003, force: 0.005, groups: 1, t0: 0.05, t1: 0.55, est: 'perineal series, the obliquus internus slip around the cord' },
  { id: 'sphincter_urethrae', name: 'external urethral sphincter', region: 'trunk', origin: 'symphysis', insert: 'pubis', side: false, offset: 0.0077, mass: 0.005, force: 0.008, groups: 1, t0: 0.10, t1: 0.85, est: 'perineal series, the striated sphincter of the membranous urethra' },
];
