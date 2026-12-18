// LAYER TWO — MUSCLE.
//
// One library, two consumers. tissue.js turns every entry into a Muscle (force,
// perfusion, fatigue, injury); the renderer turns the same entry into a body with
// an origin on one bone and an insertion on another. There is no second copy of
// the anatomy to drift out of step: change a belly here and the tissue that pulls
// the joint changes with it.
//
// A muscle is not one thing. In order, smallest first:
//   sarcomere → myofibril → fibre → fascicle → belly
// The simulation keeps cohorts at the fascicle end of that tree; the counts below
// are anatomy, computed from the belly's own length and mass, not invented. At the
// sarcomere level a single body holds ~10^15–10^18 of them — the reason the deepest
// layer is a model with a count, not a million objects on a phone.
//
// SEX AND BUILD ARE MASS, NOT COLOUR. A female frame is not a male frame with a
// different pelvis: she carries less contractile tissue overall and the loss is
// not spread evenly. The shoulder and upper arm give up the most, the hip and
// thigh the least, which is the silhouette the skeleton is already drawn on.
// Everything downstream — girth, fibre count, force — comes out of that one table.
import * as THREE from '../vendor/three.module.js';
import { frame_of } from './skeleton.js';
import { SETS } from './muscle/set/index.js';
import { belly_offset } from './muscle/lateral.js';

const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);

const UP = new THREE.Vector3(0, 1, 0);

// ---- the sliding filament --------------------------------------------------
// Myosin heads can only grab actin where the two filaments overlap, so force falls
// away at both short and long lengths; titin is the spring that resists a stretch
// even with no cross-bridge at all. Two terms, and the curve is the real one.
export const SARCOMERE_REST = 2.2;      // µm, the length a belly sits at at rest
export function sarcomere_force(um = SARCOMERE_REST) {
  const overlap = clamp(1 - Math.abs(um - 2.4) / 1.2, 0, 1);
  const titin = um > 2.6 ? Math.pow((um - 2.6) / 1.0, 2) * 0.8 : 0;
  return 1.15 * overlap * overlap + titin;
}

// ---- how much muscle a frame carries, by region ----------------------------
// Fractions of the reference (male, medium) mass. Female values are the well
// documented pattern: ~72% of the male total at matched size, with the upper body
// giving up far more than the lower. Builds are the stature axis, not sex.
const SEX_MASS = {
  male: {
    head: 1.00, neck: 1.00, trunk: 1.00, shoulder: 1.00, arm: 1.00, forearm: 1.00,
    hand: 1.00, hip: 1.00, thigh: 1.00, shin: 1.00, foot: 1.00,
  },
  female: {
    head: 0.86, neck: 0.81, trunk: 0.77, shoulder: 0.55, arm: 0.58, forearm: 0.60,
    hand: 0.70, hip: 0.84, thigh: 0.74, shin: 0.76, foot: 0.77,
  },
};
const BUILD_MASS = { base: 1.00, tall: 0.90, stout: 1.14 };

// How long a belly in each region is, joint to joint, in body units. Fibre count
// needs the span (cross-section = volume ÷ length), so this is anatomy too.
const REGION_SPAN = {
  head: 0.09, neck: 0.16, trunk: 0.36, shoulder: 0.13, arm: 0.30, forearm: 0.27,
  hand: 0.11, hip: 0.24, thigh: 0.46, shin: 0.42, foot: 0.13,
};

// One spec per belly: the library entry scaled to this frame. Girth and force go
// as the square root of mass, because cross-section is what carries both.
export function muscle_spec(lib, frame) {
  const f = frame || { S: { female: false }, frame: { build: 'base' } };
  const sex = (SEX_MASS[f.S && f.S.female ? 'female' : 'male'] || {})[lib.region] ?? 1;
  const build = BUILD_MASS[(f.frame && f.frame.build) || 'base'] ?? 1;
  const k = sex * build;
  const root = Math.sqrt(k);
  return {
    ...lib,
    offset: belly_offset(lib),
    span: lib.span ?? REGION_SPAN[lib.region] ?? 0.35,
    mass: +(lib.mass * k).toFixed(4),
    girth: +(lib.girth * root).toFixed(4),
    force: +(lib.force * root).toFixed(4),
  };
}

// The muscle this frame actually has, region by region — the number that has to
// differ between Apollo/Jupiter/Susanoo and Persephone.
export function muscle_table(frame) {
  const f = frame && frame.S ? frame : frame_of(frame || {});
  const by = {};
  let total = 0;
  for (const lib of MUSCLE_LIBRARY) {
    if (lib.summary) continue;
    const s = muscle_spec(lib, f);
    const n = lib.side ? 2 : 1;
    by[lib.region] = +((by[lib.region] || 0) + s.mass * n).toFixed(3);
    total += s.mass * n;
  }
  return { total: +total.toFixed(2), by_region: by };
}

// ---- the library -----------------------------------------------------------
// origin / insert name joints the renderer solves from the posed frame (see
// pose_endoframe); `t0`/`t1` shorten the belly away from the joint so it does not
// swallow the bone ends; `girth` is the belly's radius in body units; `mass` is
// kilograms of contractile tissue at the reference frame, which is what the fibre
// count is derived from; `heads` are the separate bellies of a compound muscle,
// drawn as one tissue object because they pull together.
//
// ids the simulation already drives (glute, quadriceps, biceps …) keep their names:
// the contractile model can change its shape, not its identity.
const BASE_LIBRARY = [
  // ---- head -----------------------------------------------------------------
  // Masseter and temporalis are MRI volumes (Ng 2009: 30 and 49 cm^3 per side);
  // tongue is 103 cm^3 whole (MRI, structural volume); the extraocular recti are
  // 0.69-0.73 cm^3 each, so six muscles per orbit are ~4 cm^3.
  { id: 'temporalis', name: 'temporalis', region: 'head', origin: 'skull', insert: 'angle_mandible', side: true, z: 0.055, mass: 0.052, force: 0.11, groups: 1, t0: 0.20, t1: 0.85, vol: 49, src: 'Ng 2009 MRI' },
  { id: 'masseter', name: 'masseter', region: 'head', origin: 'zygomatic_arch', insert: 'angle_mandible', side: true, z: 0.062, mass: 0.032, force: 0.09, groups: 1, t0: 0.30, t1: 0.92, vol: 30, src: 'Ng 2009 MRI' },
  { id: 'pterygoid', name: 'medial and lateral pterygoid', region: 'head', origin: 'skull', insert: 'angle_mandible', side: true, z: 0.030, mass: 0.035, force: 0.09, groups: 1, heads: 2, spread: 0.5, t0: 0.35, t1: 0.90, est: 'masticatory series, half of temporalis' },
  { id: 'occipitalis', name: 'occipitalis', region: 'head', origin: 'nuchal_line', insert: 'skull', side: true, z: -0.070, mass: 0.010, force: 0.03, groups: 1, t0: 0.10, t1: 0.80, est: 'galea sheet' },
  { id: 'frontalis', name: 'frontalis', region: 'head', origin: 'head', insert: 'skull', side: true, z: 0.090, mass: 0.010, force: 0.03, groups: 1, t0: 0.12, t1: 0.88, est: 'galea sheet' },
  { id: 'extraocular', name: 'rectus group', region: 'head', origin: 'orbit', insert: 'eye', side: true, z: 0.088, mass: 0.004, force: 0.01, groups: 1, heads: 4, spread: 0.5, t0: 0.30, t1: 0.70, vol: 3.8, src: 'MRI 1993, rectus 0.7 cm3 each' },
  { id: 'oblique_oculi', name: 'obliques', region: 'head', origin: 'orbit', insert: 'eye', side: true, z: 0.080, mass: 0.003, force: 0.008, groups: 1, heads: 2, spread: 0.4, t0: 0.25, t1: 0.75, est: 'extraocular series' },
  { id: 'orbicularis_oculi', name: 'orbicularis oculi', region: 'head', origin: 'orbit', insert: 'eye', side: true, z: 0.095, mass: 0.008, force: 0.02, groups: 1, t0: 0.10, t1: 0.40, est: 'facial sheet' },
  { id: 'orbicularis_oris', name: 'orbicularis oris', region: 'head', origin: 'jaw', insert: 'skull', side: false, z: 0.092, mass: 0.008, force: 0.02, groups: 1, t0: 0.10, t1: 0.90, est: 'facial sheet' },
  { id: 'buccinator', name: 'buccinator', region: 'head', origin: 'jaw', insert: 'zygomatic_arch', side: true, z: 0.070, mass: 0.010, force: 0.02, groups: 1, t0: 0.05, t1: 0.85, est: 'facial sheet' },
  { id: 'zygomaticus', name: 'zygomaticus', region: 'head', origin: 'zygomatic_arch', insert: 'jaw', side: true, z: 0.086, mass: 0.006, force: 0.012, groups: 1, t0: 0.10, t1: 0.85, est: 'facial sheet' },
  { id: 'tongue', name: 'tongue', region: 'head', origin: 'hyoid', insert: 'jaw', side: false, z: 0.060, mass: 0.109, force: 0.18, groups: 1, t0: 0.15, t1: 0.95, vol: 103, src: 'MRI structural volume' },

  // ---- neck -----------------------------------------------------------------
  // Sternocleidomastoid is 14.0% of a 813.9 cm^3 male neck (C1-T2 MRI), ~114 cm^3
  // bilateral.
  { id: 'sternocleidomastoid', name: 'sternocleidomastoid', region: 'neck', origin: 'sternum', insert: 'mastoid', side: true, z: 0.050, mass: 0.06, force: 0.14, groups: 1, t0: 0.04, t1: 0.82, vol: 57, src: 'neck MRI, 14% of neck volume' },
  { id: 'scalenes', name: 'scalenes', region: 'neck', origin: 'rib_1', insert: 'neck', side: true, z: 0.040, mass: 0.035, force: 0.08, groups: 1, heads: 3, spread: 0.6, t0: 0.06, t1: 0.86, est: 'neck series' },
  { id: 'splenius', name: 'splenius capitis', region: 'neck', origin: 'neck', insert: 'nuchal_line', side: true, z: -0.050, mass: 0.050, force: 0.11, groups: 1, t0: 0.05, t1: 0.86, est: 'neck series' },
  { id: 'semispinalis_capitis', name: 'semispinalis capitis', region: 'neck', origin: 'thoracic', insert: 'nuchal_line', side: true, z: -0.058, mass: 0.060, force: 0.13, groups: 1, t0: 0.04, t1: 0.88, est: 'neck series' },
  { id: 'longus_colli', name: 'longus colli', region: 'neck', origin: 'thoracic', insert: 'neck', side: true, z: 0.045, mass: 0.025, force: 0.05, groups: 1, t0: 0.04, t1: 0.90, est: 'prevertebral series' },
  { id: 'longus_capitis', name: 'longus capitis', region: 'neck', origin: 'neck_base', insert: 'skull', side: true, z: 0.042, mass: 0.015, force: 0.03, groups: 1, t0: 0.05, t1: 0.92, est: 'prevertebral series' },
  { id: 'platysma', name: 'platysma', region: 'neck', origin: 'jaw', insert: 'clavicle', side: true, z: 0.070, mass: 0.015, force: 0.03, groups: 1, t0: 0.02, t1: 0.92, est: 'skin sheet' },
  { id: 'suboccipital', name: 'suboccipitals', region: 'neck', origin: 'neck', insert: 'nuchal_line', side: true, z: -0.062, mass: 0.015, force: 0.03, groups: 1, heads: 4, spread: 0.5, t0: 0.05, t1: 0.55, est: 'deep neck series' },

  // ---- trunk ----------------------------------------------------------------
  // Trapezius 265, latissimus 497, pectoralis major 424, erector spinae 552,
  // multifidus 223, rectus abdominis 279, external oblique 203 cm^3: all MRI
  // (Riem 2025), divided by two for one side.
  { id: 'trapezius', name: 'trapezius', region: 'trunk', origin: 'nuchal_line', insert: 'acromion', side: true, z: 0.085, mass: 0.281, force: 0.28, groups: 2, heads: 3, spread: 0.7, t0: 0.10, t1: 0.72, vol: 265, src: 'Riem 2025 MRI' },
  { id: 'rhomboid', name: 'rhomboids', region: 'trunk', origin: 'thoracic', insert: 'scapula_spine', side: true, z: -0.090, mass: 0.070, force: 0.14, groups: 1, t0: 0.05, t1: 0.88, est: 'paravertebral series' },
  { id: 'levator_scapulae', name: 'levator scapulae', region: 'trunk', origin: 'neck', insert: 'scapula', side: true, z: -0.060, mass: 0.055, force: 0.11, groups: 1, t0: 0.06, t1: 0.86, est: 'paravertebral series' },
  { id: 'pectoralis', name: 'pectoralis major', region: 'trunk', origin: 'sternum', insert: 'humerus', side: true, z: 0.115, mass: 0.449, force: 0.45, groups: 2, heads: 2, spread: 0.75, t0: 0.04, t1: 0.78, vol: 424, src: 'Riem 2025 MRI' },
  { id: 'pectoralis_minor', name: 'pectoralis minor', region: 'trunk', origin: 'ribs_upper', insert: 'scapula', side: true, z: 0.100, mass: 0.045, force: 0.09, groups: 1, t0: 0.08, t1: 0.86, est: 'pectoral series' },
  { id: 'latissimus', name: 'latissimus dorsi', region: 'trunk', origin: 'lumbar', insert: 'humerus', side: true, z: -0.115, mass: 0.527, force: 0.45, groups: 2, t0: 0.05, t1: 0.80, vol: 497, src: 'Riem 2025 MRI' },
  { id: 'serratus', name: 'serratus anterior', region: 'trunk', origin: 'ribs', insert: 'scapula', side: true, z: 0.110, mass: 0.110, force: 0.22, groups: 1, heads: 3, spread: 0.9, t0: 0.08, t1: 0.84, est: 'lateral chest series' },
  { id: 'serratus_posterior', name: 'serratus posterior', region: 'trunk', origin: 'thoracic', insert: 'ribs', side: true, z: -0.080, mass: 0.030, force: 0.06, groups: 1, heads: 2, spread: 0.6, t0: 0.10, t1: 0.86, est: 'respiratory series' },
  { id: 'erector_spinae', name: 'erector spinae', region: 'trunk', origin: 'sacral_crest', insert: 'ribs', side: true, z: -0.065, mass: 0.585, force: 0.50, groups: 2, heads: 3, spread: 0.8, t0: 0.04, t1: 0.90, vol: 552, src: 'Riem 2025 MRI' },
  { id: 'multifidus', name: 'multifidus', region: 'trunk', origin: 'sacral_crest', insert: 'thoracic', side: true, z: -0.045, mass: 0.236, force: 0.22, groups: 1, t0: 0.05, t1: 0.90, vol: 223, src: 'Riem 2025 MRI' },
  { id: 'rectus_abdominis', name: 'rectus abdominis', region: 'trunk', origin: 'symphysis', insert: 'sternum_low', side: true, z: 0.125, mass: 0.296, force: 0.28, groups: 2, heads: 4, spread: 0.55, t0: 0.04, t1: 0.88, vol: 279, src: 'Riem 2025 MRI' },
  { id: 'obliques', name: 'external oblique', region: 'trunk', origin: 'ribs_lower', insert: 'iliac_crest', side: true, z: 0.105, mass: 0.215, force: 0.22, groups: 2, t0: 0.04, t1: 0.86, vol: 203, src: 'Riem 2025 MRI' },
  { id: 'obliques_internal', name: 'internal oblique', region: 'trunk', origin: 'iliac_crest', insert: 'ribs_lower', side: true, z: 0.095, mass: 0.105, force: 0.21, groups: 2, t0: 0.04, t1: 0.86, est: 'abdominal wall series, matched to external oblique' },
  { id: 'transversus', name: 'transversus abdominis', region: 'trunk', origin: 'iliac_crest', insert: 'costal_margin', side: true, z: 0.070, mass: 0.065, force: 0.12, groups: 1, t0: 0.04, t1: 0.90, est: 'abdominal wall series' },
  { id: 'quadratus_lumborum', name: 'quadratus lumborum', region: 'trunk', origin: 'iliac_crest', insert: 'rib_12', side: true, z: -0.050, mass: 0.070, force: 0.14, groups: 1, t0: 0.06, t1: 0.88, est: 'paravertebral series' },
  { id: 'diaphragm', name: 'diaphragm', region: 'trunk', origin: 'sternum_low', insert: 'lumbar', side: false, z: 0.0, mass: 0.215, force: 0.30, groups: 1, t0: 0.10, t1: 0.90, vol: 203, src: 'necropsy 215 g' },
  { id: 'intercostals', name: 'external intercostals', region: 'trunk', origin: 'ribs_upper', insert: 'ribs_lower', side: true, z: 0.105, mass: 0.19, force: 0.30, groups: 1, heads: 3, spread: 0.9, t0: 0.02, t1: 0.98, vol: 179, src: 'cadaver 358 g total, age-corrected' },
  { id: 'intercostals_deep', name: 'internal intercostals', region: 'trunk', origin: 'ribs_lower', insert: 'ribs', side: true, z: 0.085, mass: 0.095, force: 0.16, groups: 1, heads: 3, spread: 0.9, t0: 0.02, t1: 0.98, est: 'half the external layer' },
  { id: 'pelvic_floor', name: 'levator ani', region: 'trunk', origin: 'coccyx', insert: 'pubis', side: true, z: 0.030, mass: 0.030, force: 0.06, groups: 1, heads: 2, spread: 0.7, t0: 0.10, t1: 0.85, est: 'pelvic floor series' },

  // ---- shoulder -------------------------------------------------------------
  // Deltoid 494 cm^3 MRI. The cuff is not segmented in Riem, so it takes the
  // rotator-cuff share of an upper limb (Holzbaur 2007 proportions).
  { id: 'deltoid', name: 'deltoid', region: 'shoulder', origin: 'acromion', insert: 'humerus', side: true, mass: 0.524, force: 0.52, groups: 2, heads: 3, spread: 0.85, t0: 0.06, t1: 0.80, vol: 494, src: 'Riem 2025 MRI' },
  { id: 'supraspinatus', name: 'supraspinatus', region: 'shoulder', origin: 'scapula_spine', insert: 'humerus', side: true, mass: 0.050, force: 0.10, groups: 1, t0: 0.10, t1: 0.55, est: 'rotator cuff series' },
  { id: 'infraspinatus', name: 'infraspinatus', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, mass: 0.100, force: 0.20, groups: 1, t0: 0.08, t1: 0.70, est: 'rotator cuff series' },
  { id: 'teres_minor', name: 'teres minor', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, mass: 0.030, force: 0.06, groups: 1, t0: 0.12, t1: 0.66, est: 'rotator cuff series' },
  { id: 'teres_major', name: 'teres major', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, mass: 0.070, force: 0.14, groups: 1, t0: 0.15, t1: 0.48, est: 'scapular series' },
  { id: 'subscapularis', name: 'subscapularis', region: 'shoulder', origin: 'scapula_spine', insert: 'humerus', side: true, mass: 0.150, force: 0.30, groups: 1, t0: 0.08, t1: 0.62, est: 'rotator cuff series' },
  { id: 'coracobrachialis', name: 'coracobrachialis', region: 'shoulder', origin: 'acromion', insert: 'humerus', side: true, mass: 0.040, force: 0.08, groups: 1, t0: 0.10, t1: 0.60, est: 'brachial series' },

  // ---- arm ------------------------------------------------------------------
  // Biceps 204, brachialis 159, triceps 496 cm^3 MRI.
  { id: 'biceps', name: 'biceps brachii', region: 'arm', origin: 'acromion', insert: 'radial_tuberosity', side: true, mass: 0.216, force: 0.25, groups: 1, heads: 2, spread: 0.35, t0: 0.06, t1: 0.86, vol: 204, src: 'Riem 2025 MRI' },
  { id: 'brachialis', name: 'brachialis', region: 'arm', origin: 'humerus', insert: 'coronoid', side: true, mass: 0.169, force: 0.20, groups: 1, t0: 0.10, t1: 0.86, vol: 159, src: 'Riem 2025 MRI' },
  { id: 'triceps', name: 'triceps brachii', region: 'arm', origin: 'acromion', insert: 'olecranon', side: true, mass: 0.526, force: 0.55, groups: 1, heads: 3, spread: 0.55, t0: 0.05, t1: 0.86, vol: 496, src: 'Riem 2025 MRI' },
  { id: 'anconeus', name: 'anconeus', region: 'arm', origin: 'epicondyle_lat', insert: 'olecranon', side: true, mass: 0.015, force: 0.04, groups: 1, t0: 0.15, t1: 0.55, est: 'elbow series' },

  // ---- forearm --------------------------------------------------------------
  // Measured rows: FCR+palmaris 62, FDS 79, FCU 46, FDP 103, FPL 19, pronator
  // quadratus 10, ECR 70, deep extensors 38, brachioradialis 82 cm^3.
  { id: 'brachioradialis', name: 'brachioradialis', region: 'forearm', origin: 'epicondyle_lat', insert: 'wrist_radial', side: true, mass: 0.087, force: 0.10, groups: 1, t0: 0.06, t1: 0.88, vol: 82, src: 'Riem 2025 MRI' },
  { id: 'extensor_carpi_radialis', name: 'extensor carpi radialis', region: 'forearm', origin: 'epicondyle_lat', insert: 'metacarpal_heads', side: true, mass: 0.074, force: 0.09, groups: 1, heads: 2, spread: 0.3, t0: 0.06, t1: 0.86, vol: 70, src: 'Riem 2025 MRI' },
  { id: 'extensor_carpi_ulnaris', name: 'extensor carpi ulnaris', region: 'forearm', origin: 'epicondyle_lat', insert: 'wrist_ulnar', side: true, mass: 0.020, force: 0.05, groups: 1, t0: 0.08, t1: 0.88, est: 'extensor series' },
  { id: 'extensor_digitorum', name: 'extensor digitorum', region: 'forearm', origin: 'epicondyle_lat', insert: 'fingers', side: true, mass: 0.04, force: 0.08, groups: 1, heads: 3, spread: 0.4, t0: 0.06, t1: 0.90, vol: 38, src: 'Riem 2025 MRI, deep extensors' },
  { id: 'flexor_carpi_radialis', name: 'flexor carpi radialis', region: 'forearm', origin: 'epicondyle_med', insert: 'metacarpal_heads', side: true, mass: 0.048, force: 0.07, groups: 1, t0: 0.06, t1: 0.88, vol: 45, src: 'Riem 2025 MRI, FCR with palmaris' },
  { id: 'flexor_carpi_ulnaris', name: 'flexor carpi ulnaris', region: 'forearm', origin: 'epicondyle_med', insert: 'wrist_ulnar', side: true, mass: 0.049, force: 0.06, groups: 1, heads: 2, spread: 0.3, t0: 0.04, t1: 0.88, vol: 46, src: 'Riem 2025 MRI' },
  { id: 'palmaris_longus', name: 'palmaris longus', region: 'forearm', origin: 'epicondyle_med', insert: 'palm', side: true, mass: 0.005, force: 0.015, groups: 1, t0: 0.06, t1: 0.94, est: 'small forearm series' },
  { id: 'flexor_digitorum_superficialis', name: 'flexor digitorum superficialis', region: 'forearm', origin: 'epicondyle_med', insert: 'fingers', side: true, mass: 0.084, force: 0.10, groups: 1, heads: 4, spread: 0.4, t0: 0.05, t1: 0.90, vol: 79, src: 'Riem 2025 MRI' },
  { id: 'flexor_digitorum_profundus', name: 'flexor digitorum profundus', region: 'forearm', origin: 'radius', insert: 'fingers', side: true, mass: 0.109, force: 0.12, groups: 1, heads: 4, spread: 0.4, t0: 0.05, t1: 0.90, vol: 103, src: 'Riem 2025 MRI' },
  { id: 'flexor_pollicis_longus', name: 'flexor pollicis longus', region: 'forearm', origin: 'radius', insert: 'palm', side: true, mass: 0.02, force: 0.03, groups: 1, t0: 0.08, t1: 0.92, vol: 19, src: 'Riem 2025 MRI' },
  { id: 'pronator_teres', name: 'pronator teres', region: 'forearm', origin: 'epicondyle_med', insert: 'wrist_radial', side: true, mass: 0.025, force: 0.06, groups: 1, heads: 2, spread: 0.3, t0: 0.08, t1: 0.92, est: 'forearm series' },
  { id: 'pronator_quadratus', name: 'pronator quadratus', region: 'forearm', origin: 'radius', insert: 'wrist_ulnar', side: true, mass: 0.011, force: 0.02, groups: 1, t0: 0.35, t1: 0.90, vol: 10, src: 'Riem 2025 MRI' },
  { id: 'supinator', name: 'supinator', region: 'forearm', origin: 'epicondyle_lat', insert: 'radial_tuberosity', side: true, mass: 0.020, force: 0.05, groups: 1, t0: 0.12, t1: 0.70, est: 'forearm series' },

  // ---- hand -----------------------------------------------------------------
  // 54.5 cm^3 of measured intrinsic muscle per hand: thenar, hypothenar, first
  // dorsal interosseous and lumbricals.
  { id: 'thenar', name: 'thenar group', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.014, force: 0.05, groups: 1, heads: 3, spread: 0.5, t0: 0.20, t1: 0.92, vol: 13.5, src: 'cadaver hand, FPB/APB/opponens' },
  { id: 'hypothenar', name: 'hypothenar group', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.01, force: 0.04, groups: 1, heads: 3, spread: 0.5, t0: 0.20, t1: 0.92, vol: 9, src: 'cadaver hand' },
  { id: 'interossei', name: 'interossei', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.008, force: 0.04, groups: 1, heads: 4, spread: 0.7, t0: 0.40, t1: 0.95, vol: 7.9, src: 'cadaver hand, first dorsal' },
  { id: 'lumbricals_hand', name: 'lumbricals', region: 'hand', origin: 'palm', insert: 'fingers', side: true, mass: 0.004, force: 0.02, groups: 1, heads: 4, spread: 0.6, t0: 0.35, t1: 0.92, vol: 4.1, src: 'cadaver hand' },

  // ---- hip ------------------------------------------------------------------
  // Gluteus maximus 1017, medius 377, minimus 110, psoas 302, iliacus 201 cm^3.
  { id: 'glute', name: 'gluteus maximus', region: 'hip', origin: 'sacral_crest', insert: 'gt', side: true, z: -0.085, mass: 1.078, force: 1.10, groups: 2, heads: 2, spread: 0.7, t0: 0.06, t1: 0.80, vol: 1017, src: 'Riem 2025 MRI' },
  { id: 'gluteus_medius', name: 'gluteus medius', region: 'hip', origin: 'iliac_crest', insert: 'gt', side: true, z: -0.075, mass: 0.4, force: 0.45, groups: 2, t0: 0.08, t1: 0.84, vol: 377, src: 'Riem 2025 MRI' },
  { id: 'gluteus_minimus', name: 'gluteus minimus', region: 'hip', origin: 'iliac_crest', insert: 'gt', side: true, z: -0.060, mass: 0.117, force: 0.15, groups: 1, t0: 0.12, t1: 0.82, vol: 110, src: 'Riem 2025 MRI' },
  { id: 'piriformis', name: 'piriformis', region: 'hip', origin: 'sacral_crest', insert: 'gt', side: true, z: -0.070, mass: 0.020, force: 0.05, groups: 1, t0: 0.12, t1: 0.70, est: 'short rotator series' },
  { id: 'obturator_internus', name: 'obturator internus', region: 'hip', origin: 'pelvis', insert: 'gt', side: true, z: 0.060, mass: 0.020, force: 0.05, groups: 1, t0: 0.14, t1: 0.74, est: 'short rotator series' },
  { id: 'obturator_externus', name: 'obturator externus', region: 'hip', origin: 'pubis', insert: 'gt', side: true, z: 0.055, mass: 0.025, force: 0.06, groups: 1, t0: 0.12, t1: 0.74, est: 'short rotator series' },
  { id: 'gemelli', name: 'gemelli', region: 'hip', origin: 'ischial_tuberosity', insert: 'gt', side: true, z: 0.052, mass: 0.012, force: 0.03, groups: 1, heads: 2, spread: 0.4, t0: 0.10, t1: 0.60, est: 'short rotator series' },
  { id: 'quadratus_femoris', name: 'quadratus femoris', region: 'hip', origin: 'ischial_tuberosity', insert: 'gt', side: true, z: -0.030, mass: 0.020, force: 0.05, groups: 1, t0: 0.08, t1: 0.62, est: 'short rotator series' },
  { id: 'psoas_major', name: 'psoas major', region: 'hip', origin: 'lumbar', insert: 'femur_med', side: true, z: 0.055, mass: 0.32, force: 0.50, groups: 2, t0: 0.04, t1: 0.80, vol: 302, src: 'Riem 2025 MRI' },
  { id: 'iliacus', name: 'iliacus', region: 'hip', origin: 'iliac_crest', insert: 'femur_med', side: true, z: 0.045, mass: 0.213, force: 0.32, groups: 1, t0: 0.04, t1: 0.78, vol: 201, src: 'Riem 2025 MRI' },
  { id: 'tfl', name: 'tensor fasciae latae', region: 'hip', origin: 'iliac_crest', insert: 'gerdy', side: true, mass: 0.040, force: 0.10, groups: 1, t0: 0.02, t1: 0.42, est: 'gluteal series' },
  { id: 'pectineus', name: 'pectineus', region: 'hip', origin: 'pubic_crest', insert: 'linea_aspera', side: true, mass: 0.040, force: 0.10, groups: 1, t0: 0.06, t1: 0.70, est: 'adductor series' },

  // ---- thigh ----------------------------------------------------------------
  // The four quadriceps heads and the four hamstrings as separate MRI volumes.
  { id: 'rectus_femoris', name: 'rectus femoris', region: 'thigh', origin: 'iliac_crest', insert: 'knee', side: true, mass: 0.318, force: 0.35, groups: 1, t0: 0.04, t1: 0.88, vol: 300, src: 'Riem 2025 MRI' },
  { id: 'vastus_lateralis', name: 'vastus lateralis', region: 'thigh', origin: 'linea_aspera', insert: 'knee', side: true, mass: 1.135, force: 1.20, groups: 1, t0: 0.04, t1: 0.88, vol: 1071, src: 'Riem 2025 MRI' },
  { id: 'vastus_intermedius', name: 'vastus intermedius', region: 'thigh', origin: 'femur', insert: 'knee', side: true, mass: 0.312, force: 0.34, groups: 1, t0: 0.06, t1: 0.88, vol: 294, src: 'Riem 2025 MRI' },
  { id: 'vastus_medialis', name: 'vastus medialis', region: 'thigh', origin: 'linea_aspera', insert: 'knee', side: true, mass: 0.582, force: 0.62, groups: 1, t0: 0.04, t1: 0.90, vol: 549, src: 'Riem 2025 MRI' },
  { id: 'biceps_femoris_long', name: 'biceps femoris, long head', region: 'thigh', origin: 'ischial_tuberosity', insert: 'fibular_head', side: true, mass: 0.238, force: 0.28, groups: 1, t0: 0.04, t1: 0.86, vol: 225, src: 'Riem 2025 MRI' },
  { id: 'biceps_femoris_short', name: 'biceps femoris, short head', region: 'thigh', origin: 'linea_aspera', insert: 'fibular_head', side: true, mass: 0.121, force: 0.15, groups: 1, t0: 0.10, t1: 0.86, vol: 114, src: 'Riem 2025 MRI' },
  { id: 'semitendinosus', name: 'semitendinosus', region: 'thigh', origin: 'ischial_tuberosity', insert: 'tibial_tuberosity', side: true, mass: 0.227, force: 0.27, groups: 1, t0: 0.04, t1: 0.90, vol: 214, src: 'Riem 2025 MRI' },
  { id: 'semimembranosus', name: 'semimembranosus', region: 'thigh', origin: 'ischial_tuberosity', insert: 'tibia', side: true, mass: 0.283, force: 0.33, groups: 1, t0: 0.04, t1: 0.88, vol: 267, src: 'Riem 2025 MRI' },
  { id: 'sartorius', name: 'sartorius', region: 'thigh', origin: 'iliac_crest', insert: 'tibial_tuberosity', side: true, mass: 0.055, force: 0.13, groups: 1, t0: 0.02, t1: 0.96, est: 'adductor series' },
  { id: 'gracilis', name: 'gracilis', region: 'thigh', origin: 'symphysis', insert: 'tibial_tuberosity', side: true, mass: 0.125, force: 0.14, groups: 1, t0: 0.03, t1: 0.92, vol: 118, src: 'Riem 2025 MRI' },
  { id: 'adductors', name: 'adductor magnus', region: 'thigh', origin: 'ischial_tuberosity', insert: 'linea_aspera', side: true, mass: 0.703, force: 0.75, groups: 2, t0: 0.06, t1: 0.84, vol: 663, src: 'Riem 2025 MRI' },
  { id: 'adductor_longus', name: 'adductor longus', region: 'thigh', origin: 'pubic_crest', insert: 'linea_aspera', side: true, mass: 0.204, force: 0.22, groups: 1, t0: 0.06, t1: 0.80, vol: 192, src: 'Riem 2025 MRI' },
  { id: 'adductor_brevis', name: 'adductor brevis', region: 'thigh', origin: 'pubic_crest', insert: 'linea_aspera', side: true, mass: 0.117, force: 0.13, groups: 1, t0: 0.06, t1: 0.74, vol: 110, src: 'Riem 2025 MRI' },

  // ---- shin -----------------------------------------------------------------
  // Soleus 463, gastrocnemius medial 267 and lateral 157, tibialis anterior 125.
  { id: 'gastrocnemius_medialis', name: 'gastrocnemius, medial head', region: 'shin', origin: 'knee', insert: 'calcaneal_tuberosity', side: true, mass: 0.283, force: 0.36, groups: 1, t0: 0.04, t1: 0.84, vol: 267, src: 'Riem 2025 MRI' },
  { id: 'gastrocnemius_lateralis', name: 'gastrocnemius, lateral head', region: 'shin', origin: 'knee_back', insert: 'calcaneal_tuberosity', side: true, mass: 0.166, force: 0.21, groups: 1, t0: 0.04, t1: 0.84, vol: 157, src: 'Riem 2025 MRI' },
  { id: 'soleus', name: 'soleus', region: 'shin', origin: 'tibia', insert: 'calcaneal_tuberosity', side: true, mass: 0.491, force: 0.60, groups: 1, t0: 0.06, t1: 0.88, vol: 463, src: 'Riem 2025 MRI' },
  { id: 'plantaris', name: 'plantaris', region: 'shin', origin: 'knee_back', insert: 'calcaneal_tuberosity', side: true, mass: 0.010, force: 0.03, groups: 1, t0: 0.06, t1: 0.96, est: 'small shank series' },
  { id: 'tibialis', name: 'tibialis anterior', region: 'shin', origin: 'tibia', insert: 'navicular', side: true, mass: 0.133, force: 0.18, groups: 1, t0: 0.06, t1: 0.86, vol: 125, src: 'Riem 2025 MRI' },
  { id: 'tibialis_posterior', name: 'tibialis posterior', region: 'shin', origin: 'tibia_low', insert: 'navicular', side: true, mass: 0.080, force: 0.20, groups: 1, t0: 0.04, t1: 0.86, est: 'deep posterior series' },
  { id: 'peroneus', name: 'peroneus longus', region: 'shin', origin: 'fibular_head', insert: 'navicular', side: true, mass: 0.070, force: 0.18, groups: 1, t0: 0.10, t1: 0.88, est: 'lateral shank series' },
  { id: 'peroneus_brevis', name: 'peroneus brevis', region: 'shin', origin: 'fibula', insert: 'midfoot', side: true, mass: 0.035, force: 0.09, groups: 1, t0: 0.10, t1: 0.86, est: 'lateral shank series' },
  { id: 'extensor_digitorum_longus', name: 'extensor digitorum longus', region: 'shin', origin: 'tibia', insert: 'toe', side: true, mass: 0.045, force: 0.11, groups: 1, heads: 4, spread: 0.4, t0: 0.08, t1: 0.88, est: 'anterior shank series' },
  { id: 'extensor_hallucis_longus', name: 'extensor hallucis longus', region: 'shin', origin: 'fibula', insert: 'hallux', side: true, mass: 0.020, force: 0.05, groups: 1, t0: 0.08, t1: 0.88, est: 'anterior shank series' },
  { id: 'flexor_digitorum', name: 'flexor digitorum longus', region: 'shin', origin: 'tibia_low', insert: 'toe', side: true, mass: 0.045, force: 0.11, groups: 1, heads: 4, spread: 0.4, t0: 0.06, t1: 0.90, est: 'deep posterior series' },
  { id: 'flexor_hallucis_longus', name: 'flexor hallucis longus', region: 'shin', origin: 'fibula', insert: 'hallux', side: true, mass: 0.030, force: 0.08, groups: 1, t0: 0.06, t1: 0.90, est: 'deep posterior series' },
  { id: 'popliteus', name: 'popliteus', region: 'shin', origin: 'knee_back', insert: 'tibia', side: true, mass: 0.020, force: 0.05, groups: 1, t0: 0.10, t1: 0.55, est: 'knee series' },

  // ---- foot -----------------------------------------------------------------
  // 113.3 cm^3 of plantar intrinsic muscle per foot.
  { id: 'abductor_hallucis', name: 'abductor hallucis', region: 'foot', origin: 'calcaneal_tuberosity', insert: 'hallux', side: true, mass: 0.016, force: 0.07, groups: 1, t0: 0.06, t1: 0.86, vol: 15.2, src: 'cadaver foot' },
  { id: 'flexor_brevis', name: 'flexor digitorum brevis', region: 'foot', origin: 'calcaneal_tuberosity', insert: 'toe', side: true, mass: 0.025, force: 0.06, groups: 1, heads: 4, spread: 0.4, t0: 0.08, t1: 0.82, est: 'plantar series' },
  { id: 'quadratus_plantae', name: 'quadratus plantae', region: 'foot', origin: 'calcaneal_tuberosity', insert: 'toe', side: true, mass: 0.015, force: 0.04, groups: 1, t0: 0.10, t1: 0.78, est: 'plantar series' },
  { id: 'lumbricals_foot', name: 'lumbricals of the foot', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.010, force: 0.03, groups: 1, heads: 4, spread: 0.5, t0: 0.30, t1: 0.92, est: 'plantar series' },
  { id: 'foot_interossei', name: 'foot interossei', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.025, force: 0.06, groups: 1, heads: 4, spread: 0.6, t0: 0.35, t1: 0.92, est: 'plantar series' },
  { id: 'extensor_brevis', name: 'extensor digitorum brevis', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, mass: 0.015, force: 0.04, groups: 1, t0: 0.10, t1: 0.80, est: 'dorsal foot series' },

  // ---- control groups -------------------------------------------------------
  // The tissue model drives a limb by muscle GROUP (quadriceps, hamstrings,
  // gastrocnemius, iliopsoas, the forearm flexor and extensor masses). Those are
  // controllers, not anatomy: the part table and the drawn layer use the measured
  // heads above, and these summaries exist so the existing tissue code keeps its
  // names. They are excluded from the part count and from the drawn belly layer.
  { id: 'quadriceps', name: 'quadriceps femoris (control group)', region: 'thigh', origin: 'hip', insert: 'knee', side: true, mass: 1.174, force: 2.51, groups: 3, summary: true },
  { id: 'hamstring', name: 'hamstrings (control group)', region: 'thigh', origin: 'ischial_tuberosity', insert: 'tibia', side: true, mass: 0.434, force: 1.03, groups: 2, summary: true },
  { id: 'gastrocnemius', name: 'gastrocnemius (control group)', region: 'shin', origin: 'knee', insert: 'calcaneal_tuberosity', side: true, mass: 0.225, force: 0.57, groups: 2, summary: true },
  { id: 'iliopsoas', name: 'iliopsoas (control group)', region: 'hip', origin: 'lumbar', insert: 'femur_med', side: true, mass: 0.533, force: 0.82, groups: 2, summary: true },
  { id: 'forearm_flexor', name: 'forearm flexor mass (control group)', region: 'forearm', origin: 'epicondyle_med', insert: 'fingers', side: true, mass: 0.351, force: 0.48, groups: 2, summary: true },
  { id: 'forearm_extensor', name: 'forearm extensor mass (control group)', region: 'forearm', origin: 'epicondyle_lat', insert: 'wrist_ulnar', side: true, mass: 0.241, force: 0.37, groups: 2, summary: true },

];

// ---- the complete set ------------------------------------------------------
// The base above is the measured anatomy and the controllers. The seven region
// files under ./muscle/set are every named belly the base still carried as a
// group: their members replace the group entries and are appended here, so the
// library is one list with no second copy of the anatomy to drift.
const REPLACED = new Set(SETS.flatMap((s) => s.REPLACES || []));
export const MUSCLE_LIBRARY = [
  ...BASE_LIBRARY.filter((e) => !REPLACED.has(e.id)),
  ...SETS.flatMap((s) => s.MUSCLES),
];

// ---- the fibre hierarchy ---------------------------------------------------
// A fascicle holds ~240 fibres; a fibre is one cell with ~900 myofibrils in it;
// a myofibril is a chain of 2.5 µm sarcomeres. Every number below comes out of the
// belly's own mass and span, so a bigger muscle really does hold more.
export function fibre_census(m) {
  const mass = Math.max(0.01, m.mass || 0.1);              // kg of contractile tissue
  const span_m = Math.max(0.05, (m.span || 0.35) * 2.35);  // joint-to-joint, metres
  const volume = mass / 1060;                              // m³, muscle density
  const area = volume / (span_m * 0.82);                   // physiological cross-section
  const FIBRE_AREA = Math.PI * Math.pow(25e-6, 2);         // one 50 µm fibre
  const fibres = Math.round(Math.max(2000, area / FIBRE_AREA));
  const fascicles = Math.max(2, Math.round(fibres / 240));
  const myofibrils = fibres * 900;                         // per fibre cell
  const sarcomeres_per = Math.max(1200, Math.round((span_m * 1e6) / 2.5));
  return { fascicles, per_fascicle: 240, fibres, myofibrils, sarcomeres_per, sarcomeres: myofibrils * sarcomeres_per };
}

export function muscle_census(frame) {
  const f = frame && frame.S ? frame : frame_of(frame || {});
  const out = { groups: MUSCLE_LIBRARY.length, bellies: 0, fascicles: 0, fibres: 0, myofibrils: 0, sarcomeres: 0, mass: 0 };
  for (const lib of MUSCLE_LIBRARY) {
    if (lib.summary) continue;
    const m = muscle_spec(lib, f);
    const c = fibre_census(m);
    const n = lib.side ? 2 : 1;
    out.bellies += n * (lib.heads || 1);
    out.mass += m.mass * n;
    out.fascicles += c.fascicles * n;
    out.fibres += c.fibres * n;
    out.myofibrils += c.myofibrils * n;
    out.sarcomeres += c.sarcomeres * n;
  }
  out.mass = +out.mass.toFixed(2);
  return out;
}

// ---- the bodies ------------------------------------------------------------
// A spindle: round across, flatter front to back, thick in the belly and tapering
// to the tendon at both ends. Authored 0..1 along +Y with unit radius.
function spindle_geo(rings = 8, seg = 10) {
  const pos = [], idx = [];
  for (let r = 0; r < rings; r++) {
    const u = r / (rings - 1);
    const k = Math.pow(Math.sin(Math.PI * (0.08 + 0.84 * u)), 0.62);
    for (let j = 0; j < seg; j++) {
      const a = (j / seg) * Math.PI * 2;
      pos.push(Math.cos(a) * k, u, Math.sin(a) * k * 0.78);
    }
  }
  for (let r = 0; r < rings - 1; r++) {
    for (let j = 0; j < seg; j++) {
      const a = r * seg + j, b = r * seg + ((j + 1) % seg);
      const c = (r + 1) * seg + j, d = (r + 1) * seg + ((j + 1) % seg);
      idx.push(a, c, d, a, d, b);
    }
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
  g.setIndex(idx);
  g.computeVertexNormals();
  return g;
}

export function build_muscle_layer(frame) {
  const f = frame && frame.S ? frame : frame_of(frame || {});
  const group = new THREE.Group();
  group.name = 'muscles';
  group.visible = false;
  const mat = new THREE.MeshStandardMaterial({
    color: 0x8f3b33, metalness: 0.06, roughness: 0.56, side: THREE.DoubleSide,
  });
  const geo = spindle_geo();
  const parts = [];
  for (const lib of MUSCLE_LIBRARY) {
    if (lib.summary) continue;
    const m = muscle_spec(lib, f);
    const heads = m.heads || 1;
    for (const side of (m.side ? [0, 1] : [null])) {
      for (let h = 0; h < heads; h++) {
        const mesh = new THREE.Mesh(geo, mat);
        mesh.name = `muscle:${m.id}${side === null ? '' : ':' + side}${heads > 1 ? ':' + h : ''}`;
        mesh.userData.muscle = m.id;
        mesh.userData.head = h;
        mesh.visible = true;
        group.add(mesh);
        parts.push({ m, side, head: h, mesh });
      }
    }
  }
  return { group, parts, mat, tris: Math.round((geo.index.count / 3) * parts.length) };
}

// Pose every belly between the two joints it spans, in the mech's own root space.
// The joints come from the same solve the bones use, so a muscle cannot be on a
// bone that is not where the body thinks it is. Compound muscles fan their heads
// around the bone axis: four quadriceps heads read as a thigh, not a sausage.
export function pose_muscle_layer(layer, joints, { root_x, VIS }) {
  if (!layer) return;
  const at = (name, side) => {
    const j = joints[name];
    if (!j) return null;
    return Array.isArray(j) ? (side === null ? j[0] : j[side]) : j;
  };
  for (const p of layer.parts) {
    const A = at(p.m.origin, p.side);
    const B = at(p.m.insert, p.side);
    if (!A || !B) { p.mesh.visible = false; continue; }
    const t0 = p.m.t0 ?? 0.08, t1 = p.m.t1 ?? 0.90;
    const ax = A.x + (B.x - A.x) * t0, ay = A.y + (B.y - A.y) * t0;
    const bx = A.x + (B.x - A.x) * t1, by = A.y + (B.y - A.y) * t1;
    const dx = bx - ax, dy = by - ay;
    const len = Math.hypot(dx, dy);
    if (len < 1e-4) { p.mesh.visible = false; continue; }
    // one mirrored offset, from lateral.js: metres of the sim body, drawn at VIS
    const z = p.side === null ? 0 : (p.side ? p.m.offset : -p.m.offset) * VIS;
    // a belly is not a balloon: it fills its own compartment and stops
    const g = (p.m.girth || 0.03) * 0.82 * VIS;
    const heads = p.m.heads || 1;
    // the heads of one muscle share its volume and must overlap into a single
    // belly: shrink them slowly, and keep the fan inside the compartment
    const gh = g / Math.pow(heads, 0.3);
    // fan the heads around the bone: offset across the limb and through it
    const px = -dy / len, py = dx / len;
    const spread = (p.m.spread || 0.6) * ((p.m.girth || 0.03) * 0.82) * (heads > 1 ? 0.45 : 0);
    const ang = heads > 1 ? ((p.head + 0.5) / heads) * Math.PI * 2 : 0;
    const ox = Math.cos(ang) * spread, oz = Math.sin(ang) * spread;
    p.mesh.position.set((ax - root_x) * VIS + px * ox * VIS, ay * VIS + py * ox * VIS, z + oz * VIS);
    p.mesh.quaternion.setFromUnitVectors(UP, new THREE.Vector3(dx, dy, 0).normalize());
    p.mesh.scale.set(gh, len * VIS, gh * (p.m.flat ?? 0.78));
    p.mesh.visible = true;
  }
}
