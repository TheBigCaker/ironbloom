// THE COMPLETE HEAD, muscle by muscle.
//
// The base library kept the head as nine group entries (pterygoid, extraocular,
// the facial sheets); this file is every named belly in the head, and those nine
// groups are listed in REPLACES and deleted by the merge.
//
// Masses: kg of contractile tissue per side at the reference male. The region's
// budget is 0.457 kg both sides; temporalis (0.104) and masseter (0.064) are
// measured and stay in the base library, so they hold 0.168 of it. This file
// carries the other 0.289: 0.109 for the tongue (the measured 103 cm3, split
// across its eight named bellies) and 0.180 for every other head muscle, which is
// exactly what the nine replaced group entries held. The five suprahyoids are
// owned by the neck set (they sit in the neck). The auricular slips (three
// extrinsic, six intrinsic) are inside that 0.180 kg.
//
// The measured tongue is one organ, not eight: its 103 cm3 is divided among the
// genioglossus, hyoglossus, styloglossus, palatoglossus and the four intrinsic
// muscles so the rows sum to the measured volume exactly. The split between them
// is an estimate; the total is not, and no gram is counted twice.
export const BUDGET = 0.457;       // kg, both sides, whole head region
export const SET = 0.289;          // kg, both sides: 0.180 head + 0.109 tongue
export const REPLACES = [
  'pterygoid', 'occipitalis', 'frontalis', 'extraocular', 'oblique_oculi',
  'orbicularis_oculi', 'orbicularis_oris', 'buccinator', 'zygomaticus', 'tongue',
];

export const MUSCLES = [
  // ---- scalp ----------------------------------------------------------------
  { id: 'frontalis', name: 'frontalis', region: 'head', origin: 'head', insert: 'skull', side: true, offset: 0.0383, mass: 0.0062, force: 0.0077, groups: 1, t0: 0.15, t1: 0.85, est: 'frontal belly of occipitofrontalis, galea sheet' },
  { id: 'occipitalis', name: 'occipitalis', region: 'head', origin: 'nuchal_line', insert: 'skull', side: true, offset: 0.0298, mass: 0.0048, force: 0.006, groups: 1, t0: 0.15, t1: 0.85, est: 'occipital belly of occipitofrontalis, galea sheet' },
  { id: 'temporoparietalis', name: 'temporoparietalis', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.0191, mass: 0.0007, force: 0.004, groups: 1, t0: 0.20, t1: 0.80, est: 'galea sheet, thin auricular plane' },

  // ---- auricle: the three extrinsic slips and the six intrinsic muscles ------
  // TA names all nine; each is a few hundred milligrams, which is why they were
  // never in the group entries. The extrinsic three move the whole auricle, the
  // intrinsic six are the small cartilaginous folds inside it.
  { id: 'auricularis_anterior', name: 'auricularis anterior', region: 'head', origin: 'head', insert: 'skull', side: true, offset: 0.070, mass: 0.0007, force: 0.004, groups: 1, t0: 0.15, t1: 0.55, est: 'auricular sheet, anterior slip' },
  { id: 'auricularis_superior', name: 'auricularis superior', region: 'head', origin: 'head', insert: 'skull', side: true, offset: 0.070, mass: 0.0010, force: 0.004, groups: 1, t0: 0.15, t1: 0.55, est: 'auricular sheet, the largest of the three' },
  { id: 'auricularis_posterior', name: 'auricularis posterior', region: 'head', origin: 'mastoid', insert: 'skull', side: true, offset: 0.070, mass: 0.0007, force: 0.004, groups: 1, t0: 0.15, t1: 0.55, est: 'auricular sheet, posterior slip' },
  { id: 'helicis_major', name: 'helicis major', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.070, mass: 0.0004, force: 0.004, groups: 1, t0: 0.20, t1: 0.45, est: 'intrinsic auricular series, spine of the helix' },
  { id: 'helicis_minor', name: 'helicis minor', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.070, mass: 0.0002, force: 0.004, groups: 1, t0: 0.20, t1: 0.42, est: 'intrinsic auricular series, crus of the helix' },
  { id: 'tragicus', name: 'tragicus', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.070, mass: 0.0004, force: 0.004, groups: 1, t0: 0.20, t1: 0.45, est: 'intrinsic auricular series, on the tragus' },
  { id: 'antitragicus', name: 'antitragicus', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.070, mass: 0.0002, force: 0.004, groups: 1, t0: 0.20, t1: 0.45, est: 'intrinsic auricular series, on the antitragus' },
  { id: 'obliquus_auriculae', name: 'obliquus auriculae', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.070, mass: 0.0002, force: 0.004, groups: 1, t0: 0.25, t1: 0.55, est: 'intrinsic auricular series, oblique fold' },
  { id: 'transversus_auriculae', name: 'transversus auriculae', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.070, mass: 0.0002, force: 0.004, groups: 1, t0: 0.25, t1: 0.55, est: 'intrinsic auricular series, transverse fold' },

  // ---- nose and brow --------------------------------------------------------
  { id: 'procerus', name: 'procerus', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.0404, mass: 0.0007, force: 0.004, groups: 1, t0: 0.10, t1: 0.55, est: 'nasal sheet' },
  { id: 'nasalis', name: 'nasalis', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.0417, mass: 0.0018, force: 0.004, groups: 1, t0: 0.10, t1: 0.60, est: 'nasal sheet, compressor and dilator' },
  { id: 'depressor_septi_nasi', name: 'depressor septi nasi', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.0417, mass: 0.0004, force: 0.004, groups: 1, t0: 0.10, t1: 0.45, est: 'nasal sheet, smallest belly' },
  { id: 'corrugator_supercilii', name: 'corrugator supercilii', region: 'head', origin: 'orbit', insert: 'head', side: true, offset: 0.0396, mass: 0.0011, force: 0.004, groups: 1, t0: 0.10, t1: 0.55, est: 'brow sheet' },
  { id: 'depressor_supercilii', name: 'depressor supercilii', region: 'head', origin: 'orbit', insert: 'head', side: true, offset: 0.04, mass: 0.0007, force: 0.004, groups: 1, t0: 0.10, t1: 0.50, est: 'brow sheet, with orbicularis oculi' },

  // ---- eyelids and orbit ----------------------------------------------------
  { id: 'orbicularis_oculi', name: 'orbicularis oculi', region: 'head', origin: 'orbit', insert: 'eye', side: true, offset: 0.0404, mass: 0.0024, force: 0.005, groups: 1, heads: 2, spread: 0.3, t0: 0.10, t1: 0.45, est: 'orbital and palpebral sheets (share cut to fund the auricular slips)' },
  { id: 'levator_palpebrae', name: 'levator palpebrae superioris', region: 'head', origin: 'orbit', insert: 'eye', side: true, offset: 0.0383, mass: 0.0011, force: 0.004, groups: 1, t0: 0.25, t1: 0.65, est: 'orbital series' },
  { id: 'superior_rectus', name: 'superior rectus', region: 'head', origin: 'orbit', insert: 'eye', side: true, offset: 0.0374, mass: 0.0011, force: 0.004, groups: 1, t0: 0.30, t1: 0.70, est: 'extraocular rectus, 0.7 cm3 each' },
  { id: 'inferior_rectus', name: 'inferior rectus', region: 'head', origin: 'orbit', insert: 'eye', side: true, offset: 0.0349, mass: 0.0011, force: 0.004, groups: 1, t0: 0.30, t1: 0.70, est: 'extraocular rectus, 0.7 cm3 each' },
  { id: 'medial_rectus', name: 'medial rectus', region: 'head', origin: 'orbit', insert: 'eye', side: true, offset: 0.0366, mass: 0.0011, force: 0.004, groups: 1, t0: 0.30, t1: 0.70, est: 'extraocular rectus, 0.7 cm3 each' },
  { id: 'lateral_rectus', name: 'lateral rectus', region: 'head', origin: 'orbit', insert: 'eye', side: true, offset: 0.0366, mass: 0.0011, force: 0.004, groups: 1, t0: 0.30, t1: 0.70, est: 'extraocular rectus, 0.7 cm3 each' },
  { id: 'superior_oblique', name: 'superior oblique', region: 'head', origin: 'orbit', insert: 'eye', side: true, offset: 0.0383, mass: 0.0007, force: 0.004, groups: 1, t0: 0.35, t1: 0.75, est: 'extraocular oblique, ~0.4 cm3' },
  { id: 'inferior_oblique', name: 'inferior oblique', region: 'head', origin: 'orbit', insert: 'eye', side: true, offset: 0.0332, mass: 0.0007, force: 0.004, groups: 1, t0: 0.30, t1: 0.70, est: 'extraocular oblique, ~0.4 cm3' },

  // ---- midface elevators ----------------------------------------------------
  { id: 'levator_labii_superioris', name: 'levator labii superioris', region: 'head', origin: 'orbit', insert: 'jaw', side: true, offset: 0.0362, mass: 0.0013, force: 0.004, groups: 1, t0: 0.15, t1: 0.85, est: 'midface sheet' },
  { id: 'levator_labii_superioris_alaeque_nasi', name: 'levator labii superioris alaeque nasi', region: 'head', origin: 'orbit', insert: 'jaw', side: true, offset: 0.0391, mass: 0.0013, force: 0.004, groups: 1, t0: 0.15, t1: 0.85, est: 'midface sheet, medial slip' },
  { id: 'zygomaticus_major', name: 'zygomaticus major', region: 'head', origin: 'zygomatic_arch', insert: 'jaw', side: true, offset: 0.0366, mass: 0.0014, force: 0.004, groups: 1, t0: 0.15, t1: 0.85, est: 'midface sheet' },
  { id: 'zygomaticus_minor', name: 'zygomaticus minor', region: 'head', origin: 'zygomatic_arch', insert: 'jaw', side: true, offset: 0.0357, mass: 0.0016, force: 0.004, groups: 1, t0: 0.15, t1: 0.85, est: 'midface sheet, half zygomaticus major' },
  { id: 'levator_anguli_oris', name: 'levator anguli oris', region: 'head', origin: 'zygomatic_arch', insert: 'jaw', side: true, offset: 0.034, mass: 0.0013, force: 0.004, groups: 1, t0: 0.20, t1: 0.85, est: 'midface sheet, deep plane' },
  { id: 'risorius', name: 'risorius', region: 'head', origin: 'zygomatic_arch', insert: 'jaw', side: true, offset: 0.0332, mass: 0.0010, force: 0.004, groups: 1, t0: 0.10, t1: 0.85, est: 'superficial facial sheet' },

  // ---- depressors -----------------------------------------------------------
  { id: 'depressor_anguli_oris', name: 'depressor anguli oris', region: 'head', origin: 'jaw', insert: 'angle_mandible', side: true, offset: 0.025, mass: 0.0013, force: 0.004, groups: 1, t0: 0.20, t1: 0.80, est: 'lower facial sheet' },
  { id: 'depressor_labii_inferioris', name: 'depressor labii inferioris', region: 'head', origin: 'jaw', insert: 'angle_mandible', side: true, offset: 0.025, mass: 0.0011, force: 0.004, groups: 1, t0: 0.20, t1: 0.80, est: 'lower facial sheet' },
  { id: 'mentalis', name: 'mentalis', region: 'head', origin: 'jaw', insert: 'angle_mandible', side: false, mass: 0.0011, force: 0.004, groups: 1, t0: 0.15, t1: 0.75, est: 'chin sheet' },
  { id: 'transversus_menti', name: 'transversus menti', region: 'head', origin: 'jaw', insert: 'angle_mandible', side: false, offset: 0.0289, mass: 0.0006, force: 0.004, groups: 1, t0: 0.20, t1: 0.75, est: 'chin sheet, the transverse band of the depressor angle (present in about 60%)' },

  // ---- perioral -------------------------------------------------------------
  { id: 'orbicularis_oris', name: 'orbicularis oris', region: 'head', origin: 'jaw', insert: 'skull', side: false, offset: 0.0391, mass: 0.0057, force: 0.0085, groups: 1, heads: 2, spread: 0.4, t0: 0.10, t1: 0.60, est: 'perioral sphincter sheet' },
  { id: 'buccinator', name: 'buccinator', region: 'head', origin: 'jaw', insert: 'zygomatic_arch', side: true, offset: 0.0298, mass: 0.0024, force: 0.0044, groups: 1, t0: 0.10, t1: 0.80, est: 'cheek sheet, pressed to the teeth (share cut to fund the auricular slips)' },

  // ---- masticatory (pterygoids; temporalis and masseter are measured) --------
  { id: 'medial_pterygoid', name: 'medial pterygoid', region: 'head', origin: 'skull', insert: 'angle_mandible', side: true, offset: 0.0128, mass: 0.0213, force: 0.0264, groups: 1, heads: 2, spread: 0.4, t0: 0.35, t1: 0.90, est: 'pterygoid share of the masticatory series' },
  { id: 'lateral_pterygoid', name: 'lateral pterygoid', region: 'head', origin: 'skull', insert: 'jaw', side: true, offset: 0.0149, mass: 0.0172, force: 0.0213, groups: 1, heads: 2, spread: 0.4, t0: 0.35, t1: 0.85, est: 'pterygoid share of the masticatory series' },

  // ---- soft palate and middle ear -------------------------------------------
  { id: 'tensor_veli_palatini', name: 'tensor veli palatini', region: 'head', origin: 'skull', insert: 'hyoid', side: true, offset: 0.015, mass: 0.0017, force: 0.004, groups: 1, t0: 0.25, t1: 0.80, est: 'palatal series' },
  { id: 'levator_veli_palatini', name: 'levator veli palatini', region: 'head', origin: 'skull', insert: 'hyoid', side: true, offset: 0.015, mass: 0.0025, force: 0.004, groups: 1, t0: 0.20, t1: 0.85, est: 'palatal series, twice the tensor' },
  { id: 'uvulae', name: 'musculus uvulae', region: 'head', origin: 'skull', insert: 'hyoid', side: false, offset: 0.0298, mass: 0.0007, force: 0.004, groups: 1, t0: 0.30, t1: 0.80, est: 'palatal series, the uvular slip' },
  { id: 'tensor_tympani', name: 'tensor tympani', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.030, mass: 0.0006, force: 0.004, groups: 1, t0: 0.20, t1: 0.60, est: 'middle-ear series, smallest bellies' },
  { id: 'stapedius', name: 'stapedius', region: 'head', origin: 'skull', insert: 'head', side: true, offset: 0.030, mass: 0.0002, force: 0.004, groups: 1, t0: 0.20, t1: 0.55, est: 'middle-ear series, the smallest muscle in the body' },

  // ---- suprahyoid -----------------------------------------------------------

  // ---- tongue (extrinsic; the measured tongue volume already holds them) -----
  { id: 'genioglossus', name: 'genioglossus', region: 'head', origin: 'jaw', insert: 'hyoid', side: false, offset: 0.0255, mass: 0.028, force: 0.035, groups: 1, heads: 2, spread: 0.4, t0: 0.15, t1: 0.90, est: 'share of the measured 103 cm3 tongue volume' },
  { id: 'hyoglossus', name: 'hyoglossus', region: 'head', origin: 'hyoid', insert: 'jaw', side: false, offset: 0.0238, mass: 0.014, force: 0.018, groups: 1, t0: 0.20, t1: 0.90, est: 'share of the measured 103 cm3 tongue volume' },
  { id: 'styloglossus', name: 'styloglossus', region: 'head', origin: 'mastoid', insert: 'hyoid', side: false, offset: 0.0213, mass: 0.008, force: 0.010, groups: 1, t0: 0.25, t1: 0.90, est: 'share of the measured 103 cm3 tongue volume' },
  { id: 'palatoglossus', name: 'palatoglossus', region: 'head', origin: 'skull', insert: 'hyoid', side: false, offset: 0.0264, mass: 0.005, force: 0.006, groups: 1, t0: 0.25, t1: 0.90, est: 'share of the measured 103 cm3 tongue volume, palatal arch' },

  // ---- tongue, intrinsic ----------------------------------------------------
  // The four intrinsic muscles are the tongue's own flesh, inside the measured
  // 103 cm3; they are named here so the tongue is not a single anonymous body.
  { id: 'superior_longitudinal_lingual', name: 'superior longitudinal lingual', region: 'head', origin: 'jaw', insert: 'hyoid', side: false, offset: 0.0247, mass: 0.022, force: 0.028, groups: 1, t0: 0.10, t1: 0.95, est: 'share of the measured 103 cm3 tongue volume, intrinsic' },
  { id: 'inferior_longitudinal_lingual', name: 'inferior longitudinal lingual', region: 'head', origin: 'jaw', insert: 'hyoid', side: false, offset: 0.0221, mass: 0.014, force: 0.018, groups: 1, t0: 0.10, t1: 0.95, est: 'share of the measured 103 cm3 tongue volume, intrinsic' },
  { id: 'transversus_linguae', name: 'transversus linguae', region: 'head', origin: 'jaw', insert: 'hyoid', side: false, offset: 0.0238, mass: 0.011, force: 0.014, groups: 1, t0: 0.20, t1: 0.85, est: 'share of the measured 103 cm3 tongue volume, intrinsic' },
  { id: 'verticalis_linguae', name: 'verticalis linguae', region: 'head', origin: 'jaw', insert: 'hyoid', side: false, offset: 0.0255, mass: 0.007, force: 0.009, groups: 1, t0: 0.20, t1: 0.85, est: 'share of the measured 103 cm3 tongue volume, intrinsic' },
];
