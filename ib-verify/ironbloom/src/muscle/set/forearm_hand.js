// Forearm and hand: the named muscles the base library folds into groups.
//
// Budget: forearm 1.184 kg both sides + hand 0.072 kg both sides = 1.256 kg.
// The nine measured forearm entries (brachioradialis, extensor carpi radialis,
// extensor digitorum, flexor carpi radialis, flexor carpi ulnaris, FDS, FDP, FPL,
// pronator quadratus) sum to 1.044 kg both sides. They are restated here verbatim
// (same ids, vol, src and mass, so mass = rho * vol still holds) and listed in
// REPLACES so the merge drops the base copies instead of doubling them. That
// leaves 0.140 kg both sides for the nine unmeasured forearm muscles: ECU,
// palmaris longus, pronator teres and supinator (re-authored `est` shares from
// the base library) together with the five missing deep extensors.
//
// The four measured hand groups (thenar 13.5 cm^3, hypothenar 9, interossei 7.9,
// lumbricals 4.1 per hand) are split into their named muscles. Each split keeps
// the parent's measured total; the shares are estimates and say so. Adductor
// pollicis sits in the thenar pool and palmaris brevis in the hypothenar pool,
// which is where their tissue lives.

export const BUDGET = 1.256; // kg, both sides, at the reference frame

export const REPLACES = [
  // measured hand groups, decomposed into named muscles
  'thenar', 'hypothenar', 'interossei', 'lumbricals_hand',
  // unmeasured forearm shares, re-authored inside the same regional total
  'extensor_carpi_ulnaris', 'pronator_teres', 'palmaris_longus', 'supinator',
  // measured forearm entries, restated verbatim so this file carries the budget
  'brachioradialis', 'extensor_carpi_radialis', 'extensor_digitorum',
  'flexor_carpi_radialis', 'flexor_carpi_ulnaris',
  'flexor_digitorum_superficialis', 'flexor_digitorum_profundus',
  'flexor_pollicis_longus', 'pronator_quadratus',
];

export const MUSCLES = [
  // ---- forearm, measured (Riem 2025 MRI volumes, restated verbatim) ---------
  { id: 'brachioradialis', name: 'brachioradialis', region: 'forearm', origin: 'epicondyle_lat', insert: 'wrist_radial', side: true, mass: 0.087, force: 0.10, groups: 1, t0: 0.06, t1: 0.88, vol: 82, src: 'Riem 2025 MRI' },
  // The radial extensors are one 70 cm3 MRI volume; they are two named muscles,
  // so the volume is split across the two bellies (30 long / 40 short) and both
  // rows stay mass = rho * vol. The split itself is an estimate, and says so.
  { id: 'extensor_carpi_radialis_longus', name: 'extensor carpi radialis longus', region: 'forearm', origin: 'epicondyle_lat', insert: 'metacarpal_heads', side: true, mass: 0.0318, force: 0.040, groups: 1, t0: 0.06, t1: 0.86, vol: 30, src: 'Riem 2025 MRI, 70 cm3 radial extensors', est: 'split of the measured radial extensor volume, 30 of 70 cm3' },
  { id: 'extensor_carpi_radialis_brevis', name: 'extensor carpi radialis brevis', region: 'forearm', origin: 'epicondyle_lat', insert: 'metacarpal_heads', side: true, mass: 0.0424, force: 0.053, groups: 1, t0: 0.06, t1: 0.84, vol: 40, src: 'Riem 2025 MRI, 70 cm3 radial extensors', est: 'split of the measured radial extensor volume, 40 of 70 cm3' },
  { id: 'extensor_digitorum', name: 'extensor digitorum', region: 'forearm', origin: 'epicondyle_lat', insert: 'fingers', side: true, mass: 0.04, force: 0.08, groups: 1, heads: 3, spread: 0.4, t0: 0.06, t1: 0.90, vol: 38, src: 'Riem 2025 MRI, deep extensors' },
  { id: 'flexor_carpi_radialis', name: 'flexor carpi radialis', region: 'forearm', origin: 'epicondyle_med', insert: 'metacarpal_heads', side: true, mass: 0.048, force: 0.07, groups: 1, t0: 0.06, t1: 0.88, vol: 45, src: 'Riem 2025 MRI, FCR with palmaris' },
  { id: 'flexor_carpi_ulnaris', name: 'flexor carpi ulnaris', region: 'forearm', origin: 'epicondyle_med', insert: 'wrist_ulnar', side: true, mass: 0.049, force: 0.06, groups: 1, heads: 2, spread: 0.3, t0: 0.04, t1: 0.88, vol: 46, src: 'Riem 2025 MRI' },
  { id: 'flexor_digitorum_superficialis', name: 'flexor digitorum superficialis', region: 'forearm', origin: 'epicondyle_med', insert: 'fingers', side: true, mass: 0.084, force: 0.10, groups: 1, heads: 4, spread: 0.4, t0: 0.05, t1: 0.90, vol: 79, src: 'Riem 2025 MRI' },
  { id: 'flexor_digitorum_profundus', name: 'flexor digitorum profundus', region: 'forearm', origin: 'radius', insert: 'fingers', side: true, mass: 0.109, force: 0.12, groups: 1, heads: 4, spread: 0.4, t0: 0.05, t1: 0.90, vol: 103, src: 'Riem 2025 MRI' },
  { id: 'flexor_pollicis_longus', name: 'flexor pollicis longus', region: 'forearm', origin: 'radius', insert: 'palm', side: true, mass: 0.02, force: 0.03, groups: 1, t0: 0.08, t1: 0.92, vol: 19, src: 'Riem 2025 MRI' },
  { id: 'pronator_quadratus', name: 'pronator quadratus', region: 'forearm', origin: 'radius', insert: 'wrist_ulnar', side: true, mass: 0.011, force: 0.02, groups: 1, t0: 0.35, t1: 0.90, vol: 10, src: 'Riem 2025 MRI' },

  // ---- forearm, extensor side ----------------------------------------------
  { id: 'extensor_carpi_ulnaris', name: 'extensor carpi ulnaris', region: 'forearm', origin: 'epicondyle_lat', insert: 'wrist_ulnar', side: true, mass: 0.011, force: 0.019, groups: 1, heads: 2, spread: 0.3, t0: 0.08, t1: 0.88, est: 'extensor series share, measured forearm total held' },
  { id: 'extensor_digiti_minimi', name: 'extensor digiti minimi', region: 'forearm', origin: 'epicondyle_lat', insert: 'fingers', side: true, mass: 0.008, force: 0.014, groups: 1, t0: 0.06, t1: 0.90, est: 'deep extensor series, one digital slip' },
  { id: 'extensor_indicis', name: 'extensor indicis', region: 'forearm', origin: 'radius', insert: 'fingers', side: true, mass: 0.005, force: 0.009, groups: 1, t0: 0.08, t1: 0.92, est: 'deep extensor series, index slip' },
  { id: 'abductor_pollicis_longus', name: 'abductor pollicis longus', region: 'forearm', origin: 'radius', insert: 'palm', side: true, mass: 0.010, force: 0.017, groups: 1, t0: 0.06, t1: 0.86, est: 'deep extensor series, thumb ray' },
  { id: 'extensor_pollicis_longus', name: 'extensor pollicis longus', region: 'forearm', origin: 'radius', insert: 'fingers', side: true, mass: 0.006, force: 0.010, groups: 1, t0: 0.06, t1: 0.88, est: 'deep extensor series, thumb ray' },
  { id: 'extensor_pollicis_brevis', name: 'extensor pollicis brevis', region: 'forearm', origin: 'radius', insert: 'palm', side: true, mass: 0.003, force: 0.005, groups: 1, t0: 0.10, t1: 0.55, est: 'deep extensor series, thumb ray' },

  // ---- forearm, flexor and pronator side ------------------------------------
  { id: 'palmaris_longus', name: 'palmaris longus', region: 'forearm', origin: 'epicondyle_med', insert: 'palm', side: true, mass: 0.003, force: 0.005, groups: 1, t0: 0.10, t1: 0.55, est: 'palmaris series, small forearm share' },
  { id: 'pronator_teres', name: 'pronator teres', region: 'forearm', origin: 'epicondyle_med', insert: 'wrist_radial', side: true, mass: 0.014, force: 0.024, groups: 1, heads: 2, spread: 0.3, t0: 0.08, t1: 0.92, est: 'pronator series' },
  { id: 'supinator', name: 'supinator', region: 'forearm', origin: 'epicondyle_lat', insert: 'radial_tuberosity', side: true, mass: 0.010, force: 0.017, groups: 1, t0: 0.12, t1: 0.70, est: 'supinator series' },

  // ---- hand: thenar compartment (parent 0.014 kg = 13.5 cm^3 measured) ------
  { id: 'abductor_pollicis_brevis', name: 'abductor pollicis brevis', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.0055, force: 0.009, groups: 1, t0: 0.14, t1: 0.40, est: 'split of thenar measured 13.5 cm3 total' },
  { id: 'flexor_pollicis_brevis', name: 'flexor pollicis brevis', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.0035, force: 0.006, groups: 1, heads: 2, spread: 0.3, t0: 0.14, t1: 0.38, est: 'split of thenar measured 13.5 cm3 total' },
  { id: 'opponens_pollicis', name: 'opponens pollicis', region: 'hand', origin: 'palm', insert: 'metacarpal_heads', side: true, mass: 0.003, force: 0.005, groups: 1, t0: 0.16, t1: 0.40, est: 'split of thenar measured 13.5 cm3 total' },
  { id: 'adductor_pollicis', name: 'adductor pollicis', region: 'hand', origin: 'metacarpal_heads', insert: 'fingers', side: true, mass: 0.002, force: 0.004, groups: 1, heads: 2, spread: 0.4, t0: 0.16, t1: 0.36, est: 'split of thenar measured 13.5 cm3 total, deep plane' },

  // ---- hand: hypothenar compartment (parent 0.010 kg = 9 cm^3 measured) -----
  { id: 'abductor_digiti_minimi_hand', name: 'abductor digiti minimi', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.004, force: 0.007, groups: 1, t0: 0.14, t1: 0.40, est: 'split of hypothenar measured 9 cm3 total' },
  { id: 'flexor_digiti_minimi_brevis_hand', name: 'flexor digiti minimi brevis', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.003, force: 0.005, groups: 1, t0: 0.14, t1: 0.38, est: 'split of hypothenar measured 9 cm3 total' },
  { id: 'opponens_digiti_minimi', name: 'opponens digiti minimi', region: 'hand', origin: 'palm', insert: 'metacarpal_heads', side: true, mass: 0.002, force: 0.004, groups: 1, t0: 0.16, t1: 0.40, est: 'split of hypothenar measured 9 cm3 total' },
  { id: 'palmaris_brevis', name: 'palmaris brevis', region: 'hand', origin: 'palm', insert: 'hand', side: true, mass: 0.001, force: 0.004, groups: 1, t0: 0.10, t1: 0.55, est: 'split of hypothenar measured 9 cm3 total, subcutaneous sheet' },

  // ---- hand: interossei (parent 0.008 kg = 7.9 cm^3 measured) ---------------
  { id: 'dorsal_interossei_1', name: 'first dorsal interosseous', region: 'hand', origin: 'metacarpal_heads', insert: 'fingers', side: true, mass: 0.0014, force: 0.004, groups: 1, t0: 0.12, t1: 0.34, est: 'split of interossei measured 7.9 cm3 total' },
  { id: 'dorsal_interossei_2', name: 'second dorsal interosseous', region: 'hand', origin: 'metacarpal_heads', insert: 'fingers', side: true, mass: 0.0014, force: 0.004, groups: 1, t0: 0.13, t1: 0.35, est: 'split of interossei measured 7.9 cm3 total' },
  { id: 'dorsal_interossei_3', name: 'third dorsal interosseous', region: 'hand', origin: 'metacarpal_heads', insert: 'fingers', side: true, mass: 0.0014, force: 0.004, groups: 1, t0: 0.14, t1: 0.36, est: 'split of interossei measured 7.9 cm3 total' },
  { id: 'dorsal_interossei_4', name: 'fourth dorsal interosseous', region: 'hand', origin: 'metacarpal_heads', insert: 'fingers', side: true, mass: 0.0014, force: 0.004, groups: 1, t0: 0.15, t1: 0.37, est: 'split of interossei measured 7.9 cm3 total' },
  { id: 'palmar_interossei_1', name: 'first palmar interosseous', region: 'hand', origin: 'metacarpal_heads', insert: 'fingers', side: true, mass: 0.0008, force: 0.004, groups: 1, t0: 0.13, t1: 0.33, est: 'split of interossei measured 7.9 cm3 total' },
  { id: 'palmar_interossei_2', name: 'second palmar interosseous', region: 'hand', origin: 'metacarpal_heads', insert: 'fingers', side: true, mass: 0.0008, force: 0.004, groups: 1, t0: 0.14, t1: 0.34, est: 'split of interossei measured 7.9 cm3 total' },
  { id: 'palmar_interossei_3', name: 'third palmar interosseous', region: 'hand', origin: 'metacarpal_heads', insert: 'fingers', side: true, mass: 0.0008, force: 0.004, groups: 1, t0: 0.15, t1: 0.35, est: 'split of interossei measured 7.9 cm3 total' },

  // ---- hand: lumbricals (parent 0.004 kg = 4.1 cm^3 measured) ---------------
  { id: 'lumbrical_hand_1', name: 'first lumbrical', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.001, force: 0.004, groups: 1, t0: 0.10, t1: 0.30, est: 'split of hand lumbricals measured 4.1 cm3 total' },
  { id: 'lumbrical_hand_2', name: 'second lumbrical', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.001, force: 0.004, groups: 1, t0: 0.11, t1: 0.31, est: 'split of hand lumbricals measured 4.1 cm3 total' },
  { id: 'lumbrical_hand_3', name: 'third lumbrical', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.001, force: 0.004, groups: 1, t0: 0.12, t1: 0.32, est: 'split of hand lumbricals measured 4.1 cm3 total' },
  { id: 'lumbrical_hand_4', name: 'fourth lumbrical', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.001, force: 0.004, groups: 1, t0: 0.13, t1: 0.33, est: 'split of hand lumbricals measured 4.1 cm3 total' },
];
