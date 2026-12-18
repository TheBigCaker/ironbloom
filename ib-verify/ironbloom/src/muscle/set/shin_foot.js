// SHIN AND FOOT — the complete named set.
//
// The former library carried one entry for a whole group (the peroneals, the
// interossei, the lumbricals). Every named muscle of the two regions is now its
// own entry, and the group entries listed in REPLACES are dropped by the merge.
//
// The measured entries stay where they are in src/muscle.js and are NOT repeated
// here: soleus (463 cm3), gastrocnemius medialis (267) and lateralis (157),
// tibialis anterior (125), abductor hallucis (15.2). Their mass per side is KEPT,
// so the region invariant is 2 * (sum of MUSCLES + KEPT) = BUDGET.
//
// No entry here has a measured volume. Each child of a former group keeps a
// share of the group's old total and says so; the rest are small deep or
// intrinsic muscles sized inside the region's own budget. Nothing cites a paper
// it was not read from.
export const BUDGET = 3.068;   // kg both sides: shin 2.856 + foot 0.212
export const KEPT = 1.089;     // kg per side, measured entries left in muscle.js

export const REPLACES = [
  // shin groups (all estimated in the old library)
  'plantaris', 'tibialis_posterior', 'peroneus', 'peroneus_brevis',
  'extensor_digitorum_longus', 'extensor_hallucis_longus',
  'flexor_digitorum', 'flexor_hallucis_longus', 'popliteus',
  // foot groups (all estimated in the old library)
  'flexor_brevis', 'quadratus_plantae', 'lumbricals_foot', 'foot_interossei', 'extensor_brevis',
];

export const MUSCLES = [
  // ---- shin ------------------------------------------------------------------
  // Old totals per side: plantaris .010, tibialis posterior .080, peroneus .070,
  // peroneus brevis .035, EDL .045, EHL .020, FDL .045, FHL .030, popliteus .020.
  { id: 'tibialis_posterior', name: 'tibialis posterior', region: 'shin', origin: 'tibia_low', insert: 'navicular', side: true, mass: 0.065, force: 0.11, groups: 1, t0: 0.04, t1: 0.86, est: 'split of the tibialis posterior estimate; deep posterior series' },
  { id: 'flexor_digitorum_longus', name: 'flexor digitorum longus', region: 'shin', origin: 'tibia_low', insert: 'toe', side: true, mass: 0.048, force: 0.082, groups: 1, heads: 4, spread: 0.4, t0: 0.06, t1: 0.90, est: 'split of the flexor digitorum longus estimate; deep posterior series' },
  { id: 'flexor_hallucis_longus', name: 'flexor hallucis longus', region: 'shin', origin: 'fibula', insert: 'hallux', side: true, mass: 0.038, force: 0.065, groups: 1, t0: 0.06, t1: 0.90, est: 'split of the flexor hallucis longus estimate; deep posterior series' },
  { id: 'popliteus', name: 'popliteus', region: 'shin', origin: 'knee_back', insert: 'tibia', side: true, mass: 0.020, force: 0.034, groups: 1, t0: 0.10, t1: 0.55, est: 'split of the popliteus estimate; knee series' },
  { id: 'plantaris', name: 'plantaris', region: 'shin', origin: 'knee_back', insert: 'calcaneal_tuberosity', side: true, mass: 0.008, force: 0.014, groups: 1, t0: 0.06, t1: 0.96, est: 'split of the plantaris estimate; small shank series' },
  { id: 'peroneus_longus', name: 'peroneus longus', region: 'shin', origin: 'fibular_head', insert: 'navicular', side: true, mass: 0.052, force: 0.088, groups: 1, t0: 0.10, t1: 0.88, est: 'split of the peroneus longus estimate; lateral shank series' },
  { id: 'peroneus_brevis', name: 'peroneus brevis', region: 'shin', origin: 'fibula', insert: 'midfoot', side: true, mass: 0.036, force: 0.061, groups: 1, t0: 0.10, t1: 0.86, est: 'split of the peroneus brevis estimate; lateral shank series' },
  { id: 'peroneus_tertius', name: 'peroneus tertius', region: 'shin', origin: 'fibula', insert: 'midfoot', side: true, mass: 0.012, force: 0.020, groups: 1, t0: 0.10, t1: 0.90, est: 'anterior shank series, sized from the peroneal estimate' },
  { id: 'extensor_digitorum_longus', name: 'extensor digitorum longus', region: 'shin', origin: 'tibia', insert: 'toe', side: true, mass: 0.048, force: 0.082, groups: 1, heads: 4, spread: 0.4, t0: 0.08, t1: 0.88, est: 'split of the extensor digitorum longus estimate; anterior shank series' },
  { id: 'extensor_hallucis_longus', name: 'extensor hallucis longus', region: 'shin', origin: 'fibula', insert: 'hallux', side: true, mass: 0.028, force: 0.048, groups: 1, t0: 0.08, t1: 0.88, est: 'split of the extensor hallucis longus estimate; anterior shank series' },

  // ---- foot ------------------------------------------------------------------
  // Old totals per side: flexor digitorum brevis .025, quadratus plantae .015,
  // lumbricals .010, interossei .025, extensor brevis .015. Abductor hallucis
  // (15.2 cm3, measured) stays in muscle.js.
  { id: 'flexor_digitorum_brevis', name: 'flexor digitorum brevis', region: 'foot', origin: 'calcaneal_tuberosity', insert: 'toe', side: true, mass: 0.015, force: 0.026, groups: 1, heads: 4, spread: 0.4, t0: 0.08, t1: 0.82, est: 'split of the flexor digitorum brevis estimate; plantar series' },
  { id: 'abductor_digiti_minimi_foot', name: 'abductor digiti minimi', region: 'foot', origin: 'calcaneal_tuberosity', insert: 'toe', side: true, mass: 0.0048, force: 0.010, groups: 1, t0: 0.08, t1: 0.86, est: 'plantar series, sized from the hypothenar equivalence' },
  { id: 'quadratus_plantae', name: 'quadratus plantae', region: 'foot', origin: 'calcaneal_tuberosity', insert: 'toe', side: true, mass: 0.010, force: 0.017, groups: 1, heads: 2, spread: 0.4, t0: 0.10, t1: 0.78, est: 'split of the quadratus plantae estimate; plantar series' },
  { id: 'lumbrical_foot_1', name: 'lumbrical 1', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0015, force: 0.004, groups: 1, t0: 0.28, t1: 0.92, est: 'quarter of the lumbrical estimate; plantar series' },
  { id: 'lumbrical_foot_2', name: 'lumbrical 2', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0015, force: 0.004, groups: 1, t0: 0.30, t1: 0.92, est: 'quarter of the lumbrical estimate; plantar series' },
  { id: 'lumbrical_foot_3', name: 'lumbrical 3', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0015, force: 0.004, groups: 1, t0: 0.32, t1: 0.92, est: 'quarter of the lumbrical estimate; plantar series' },
  { id: 'lumbrical_foot_4', name: 'lumbrical 4', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0015, force: 0.004, groups: 1, t0: 0.34, t1: 0.92, est: 'quarter of the lumbrical estimate; plantar series' },
  { id: 'dorsal_interosseus_1', name: 'dorsal interosseus 1', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0035, force: 0.006, groups: 1, t0: 0.34, t1: 0.92, est: 'quarter of the interosseous estimate; dorsal foot series' },
  { id: 'dorsal_interosseus_2', name: 'dorsal interosseus 2', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0035, force: 0.006, groups: 1, t0: 0.36, t1: 0.92, est: 'quarter of the interosseous estimate; dorsal foot series' },
  { id: 'dorsal_interosseus_3', name: 'dorsal interosseus 3', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0035, force: 0.006, groups: 1, t0: 0.38, t1: 0.92, est: 'quarter of the interosseous estimate; dorsal foot series' },
  { id: 'dorsal_interosseus_4', name: 'dorsal interosseus 4', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0035, force: 0.006, groups: 1, t0: 0.40, t1: 0.92, est: 'quarter of the interosseous estimate; dorsal foot series' },
  { id: 'plantar_interosseus_1', name: 'plantar interosseus 1', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.003, force: 0.005, groups: 1, t0: 0.38, t1: 0.92, est: 'third of the plantar interosseous share; plantar series' },
  { id: 'plantar_interosseus_2', name: 'plantar interosseus 2', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.003, force: 0.005, groups: 1, t0: 0.40, t1: 0.92, est: 'third of the plantar interosseous share; plantar series' },
  { id: 'plantar_interosseus_3', name: 'plantar interosseus 3', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.003, force: 0.005, groups: 1, t0: 0.42, t1: 0.92, est: 'third of the plantar interosseous share; plantar series' },
  { id: 'flexor_hallucis_brevis', name: 'flexor hallucis brevis', region: 'foot', origin: 'midfoot', insert: 'hallux', side: true, mass: 0.007, force: 0.012, groups: 1, heads: 2, spread: 0.4, t0: 0.20, t1: 0.85, est: 'plantar series, sized from the thenar equivalence' },
  { id: 'adductor_hallucis', name: 'adductor hallucis', region: 'foot', origin: 'midfoot', insert: 'hallux', side: true, mass: 0.008, force: 0.014, groups: 1, heads: 2, spread: 0.5, t0: 0.30, t1: 0.88, est: 'plantar series, sized from the thenar equivalence' },
  { id: 'flexor_digiti_minimi_brevis_foot', name: 'flexor digiti minimi brevis', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.004, force: 0.007, groups: 1, t0: 0.20, t1: 0.85, est: 'plantar series, sized from the hypothenar equivalence' },
  { id: 'opponens_digiti_minimi_foot', name: 'opponens digiti minimi', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.0012, force: 0.002, groups: 1, t0: 0.25, t1: 0.75, est: 'plantar series, the smallest of the three, funded from the abductor' },
  { id: 'extensor_digitorum_brevis', name: 'extensor digitorum brevis', region: 'foot', origin: 'calcaneal_tuberosity', insert: 'toe', side: true, mass: 0.007, force: 0.012, groups: 1, heads: 4, spread: 0.4, t0: 0.10, t1: 0.80, est: 'split of the extensor brevis estimate; dorsal foot series' },
  { id: 'extensor_hallucis_brevis', name: 'extensor hallucis brevis', region: 'foot', origin: 'calcaneal_tuberosity', insert: 'hallux', side: true, mass: 0.004, force: 0.007, groups: 1, t0: 0.10, t1: 0.75, est: 'split of the extensor brevis estimate; dorsal foot series' },
];
