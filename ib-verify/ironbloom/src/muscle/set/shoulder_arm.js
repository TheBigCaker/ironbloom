// SHOULDER + ARM, named one by one.
//
// The four measured bellies of these two regions — deltoid (494 cm^3), biceps
// brachii (204), brachialis (159), triceps brachii (496) — stay in src/muscle.js at
// their MRI volumes and are not repeated here. Everything else in the two regions is
// below. Each replaced id is the parent whose mass it carries, so the regional
// total does not move:
//   shoulder  0.524 (deltoid, kept) + 0.440 (cuff, teres major, coracobrachialis)
//   arm       0.216 + 0.169 + 0.526 (kept) + 0.015 (anconeus series)
//   per side  0.964 + 0.926 = 1.890  →  3.780 kg both sides.
//
// The shoulder girdle's other movers (trapezius, rhomboids, levator scapulae,
// serratus anterior, pectoralis minor) are trunk entries: they run from the spine
// or ribs, so they live in that region's set, not here.
export const BUDGET = 3.780;

export const REPLACES = [
  'supraspinatus', 'infraspinatus', 'teres_minor', 'teres_major',
  'subscapularis', 'coracobrachialis', 'anconeus',
];

export const MUSCLES = [
  // ---- shoulder: the cuff, and the two teres --------------------------------
  // Masses are the library's existing shoulder series, unchanged; the cuff is not
  // segmented in Riem, so these are Holzbaur 2007 upper-limb proportions.
  { id: 'supraspinatus', name: 'supraspinatus', region: 'shoulder', origin: 'scapula_spine', insert: 'humerus', side: true, mass: 0.050, force: 0.085, groups: 1, t0: 0.10, t1: 0.55, est: 'rotator cuff series, superspinous fossa to the greater tubercle' },
  { id: 'infraspinatus', name: 'infraspinatus', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, mass: 0.100, force: 0.170, groups: 1, t0: 0.08, t1: 0.70, est: 'rotator cuff series, infraspinous fossa' },
  { id: 'teres_minor', name: 'teres minor', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, mass: 0.030, force: 0.051, groups: 1, t0: 0.12, t1: 0.66, est: 'rotator cuff series, lateral border of the scapula' },
  { id: 'subscapularis', name: 'subscapularis', region: 'shoulder', origin: 'scapula_spine', insert: 'humerus', side: true, mass: 0.150, force: 0.255, groups: 1, t0: 0.08, t1: 0.62, est: 'rotator cuff series, the largest cuff belly, anterior scapula' },
  { id: 'teres_major', name: 'teres major', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, mass: 0.070, force: 0.119, groups: 1, t0: 0.15, t1: 0.48, est: 'scapular series, inferior angle to the bicipital groove' },
  { id: 'coracobrachialis', name: 'coracobrachialis', region: 'shoulder', origin: 'acromion', insert: 'humerus', side: true, mass: 0.040, force: 0.068, groups: 1, t0: 0.10, t1: 0.60, est: 'brachial series, coracoid to the medial humerus' },

  // ---- arm: the elbow series ------------------------------------------------
  // The three measured arm bellies stay in the library; the elbow series is 15 g,
  // split here into the muscle and its capsular slip.
  { id: 'anconeus', name: 'anconeus', region: 'arm', origin: 'epicondyle_lat', insert: 'olecranon', side: true, mass: 0.012, force: 0.020, groups: 1, t0: 0.15, t1: 0.55, est: 'elbow series, split of the 15 g elbow total' },
  { id: 'articularis_cubiti', name: 'articularis cubiti', region: 'arm', origin: 'humerus', insert: 'olecranon', side: true, mass: 0.003, force: 0.008, groups: 1, t0: 0.55, t1: 0.95, est: 'elbow series, split of the 15 g elbow total; capsular slip (subanconeus)' },
];
