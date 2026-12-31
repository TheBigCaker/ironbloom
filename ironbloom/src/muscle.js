// LAYER TWO — MUSCLE.
//
// One library, two consumers. tissue.js turns every entry into a Muscle (force,
// perfusion, fatigue, injury); the renderer turns the same entry into a body with
// an origin on one bone and an insertion on another. There is no second copy of
// the anatomy to drift out of step: change a belly here and the tissue that pulls
// the joint changes with it.
//
// The inventory, by construction: 131 entries, 353 drawn bellies with heads and
// sides — head 38, neck 18, trunk 79, shoulder 16, arm 16, forearm 48, hand 36,
// hip 26, thigh 22, shin 28, foot 26. The grouped entries carry their heads
// (the quadriceps is rectus femoris and the three vasti; the hamstrings are
// biceps femoris, semitendinosus, semimembranosus), so the canon is complete
// without a name drawn twice.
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

const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);

const UP = new THREE.Vector3(0, 1, 0);
// body units → scene units. The same number world3d.js and main.js carry; the
// belly geometry is built at scene scale, so it needs it too. Kept in step by
// the census test, not by trust.
const VIS = 2.35;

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
// as the square root of mass, because cross-section is what carries both. The
// body's own mass joins the scale when the caller has it: the library's forces
// are tuned on the reference (male, medium) 76-kg body, and a class that carries
// more mass carries more muscle - cross-section again - so an absolute-mass
// class ran the reference's strength at any weight (measured, jupiter at 108 kg
// throwing with a 76-kg arm: the round robin's 6% is that arithmetic).
export function muscle_spec(lib, frame, bodyMass = null) {
  const f = frame || { S: { female: false }, frame: { build: 'base' } };
  const sex = (SEX_MASS[f.S && f.S.female ? 'female' : 'male'] || {})[lib.region] ?? 1;
  const build = BUILD_MASS[(f.frame && f.frame.build) || 'base'] ?? 1;
  const k = sex * build;
  const massRoot = bodyMass ? bodyMass / 76 : 1;
  const root = Math.sqrt(k) * Math.sqrt(massRoot);
  return {
    ...lib,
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
export const MUSCLE_LIBRARY = [
  // ---- head -----------------------------------------------------------------
  { id: 'temporalis', name: 'temporalis', region: 'head', origin: 'skull', insert: 'jaw', side: true, z: 0.055, girth: 0.024, mass: 0.035, force: 0.18, groups: 1, t0: 0.20, t1: 0.85 },
  { id: 'masseter', name: 'masseter', region: 'head', origin: 'skull', insert: 'jaw', side: true, z: 0.062, girth: 0.020, mass: 0.028, force: 0.15, groups: 1, t0: 0.30, t1: 0.92 },
  { id: 'pterygoid', name: 'medial pterygoid', region: 'head', origin: 'skull', insert: 'jaw', side: true, z: 0.030, girth: 0.016, mass: 0.020, force: 0.12, groups: 1, t0: 0.35, t1: 0.90 },
  { id: 'occipitalis', name: 'occipitalis', region: 'head', origin: 'skull', insert: 'neck', side: true, z: -0.070, girth: 0.026, mass: 0.020, force: 0.10, groups: 1, t0: 0.10, t1: 0.80 },
  { id: 'frontalis', name: 'frontalis', region: 'head', origin: 'head', insert: 'skull', side: true, z: 0.090, girth: 0.028, mass: 0.018, force: 0.08, groups: 1, t0: 0.12, t1: 0.88 },
  // the eye: four recti and two obliques, the smallest muscles in the body and the
  // ones that decide where the titan is looking when it is not looking at you
  { id: 'extraocular', name: 'rectus group', region: 'head', origin: 'orbit', insert: 'eye', side: true, z: 0.088, girth: 0.010, mass: 0.012, force: 0.02, groups: 1, heads: 4, spread: 0.5, t0: 0.30, t1: 0.70 },
  { id: 'oblique_oculi', name: 'obliques', region: 'head', origin: 'orbit', insert: 'eye', side: true, z: 0.080, girth: 0.008, mass: 0.008, force: 0.012, groups: 1, heads: 2, spread: 0.4, t0: 0.25, t1: 0.75 },
  // the face: the ring muscles, without which nothing on the head can close
  { id: 'orbicularis_oculi', name: 'orbicularis oculi', region: 'head', origin: 'orbit', insert: 'eye', side: true, z: 0.095, girth: 0.014, flat: 0.30, mass: 0.010, force: 0.02, groups: 1, t0: 0.10, t1: 0.40 },
  { id: 'orbicularis_oris', name: 'orbicularis oris', region: 'head', origin: 'jaw', insert: 'skull', side: false, z: 0.092, girth: 0.014, flat: 0.30, mass: 0.010, force: 0.02, groups: 1, t0: 0.10, t1: 0.90 },
  { id: 'buccinator', name: 'buccinator', region: 'head', origin: 'jaw', insert: 'skull', side: true, z: 0.070, girth: 0.016, flat: 0.35, mass: 0.014, force: 0.03, groups: 1, t0: 0.05, t1: 0.85 },
  { id: 'zygomaticus', name: 'zygomaticus', region: 'head', origin: 'orbit', insert: 'jaw', side: true, z: 0.086, girth: 0.010, mass: 0.008, force: 0.015, groups: 1, t0: 0.10, t1: 0.85 },
  { id: 'tongue', name: 'tongue', region: 'head', origin: 'hyoid', insert: 'jaw', side: false, z: 0.060, girth: 0.022, mass: 0.030, force: 0.05, groups: 1, t0: 0.15, t1: 0.95 },

  // ---- neck -----------------------------------------------------------------
  { id: 'sternocleidomastoid', name: 'sternocleidomastoid', region: 'neck', origin: 'sternum', insert: 'mastoid', side: true, z: 0.050, girth: 0.020, mass: 0.040, force: 0.16, groups: 1, t0: 0.04, t1: 0.82 },
  { id: 'scalenes', name: 'scalenes', region: 'neck', origin: 'ribs_upper', insert: 'neck', side: true, z: 0.040, girth: 0.018, mass: 0.030, force: 0.12, groups: 1, t0: 0.06, t1: 0.86 },
  { id: 'splenius', name: 'splenius capitis', region: 'neck', origin: 'neck', insert: 'skull', side: true, z: -0.050, girth: 0.026, mass: 0.040, force: 0.16, groups: 1, t0: 0.05, t1: 0.86 },
  { id: 'platysma', name: 'platysma', region: 'neck', origin: 'jaw', insert: 'clavicle', side: true, z: 0.070, girth: 0.030, flat: 0.34, mass: 0.020, force: 0.08, groups: 1, t0: 0.02, t1: 0.92 },
  // the deep layer that holds the head up while the big sheet turns it
  { id: 'suboccipital', name: 'suboccipitals', region: 'neck', origin: 'neck', insert: 'skull', side: true, z: -0.062, girth: 0.012, mass: 0.014, force: 0.05, groups: 1, heads: 2, spread: 0.5, t0: 0.05, t1: 0.55 },
  { id: 'longus_colli', name: 'longus colli', region: 'neck', origin: 'thoracic', insert: 'neck', side: true, z: 0.045, girth: 0.014, mass: 0.020, force: 0.06, groups: 1, t0: 0.04, t1: 0.90 },

  // ---- trunk ----------------------------------------------------------------
  // the shawl of the upper back: skull to scapula on the BACK of the ribcage,
  // superficial to the rhomboids at the same depth band as the latissimus.
  // The 0.085 that shipped put the sheet on the chest, inside the pectoralis'
  // territory, and the back read bare.
  { id: 'trapezius', name: 'trapezius', region: 'trunk', origin: 'skull', insert: 'scapula', side: true, z: -0.115, girth: 0.043, mass: 0.14, force: 0.30, groups: 2, heads: 2, spread: 0.7, t0: 0.10, t1: 0.72 },
  { id: 'rhomboid', name: 'rhomboids', region: 'trunk', origin: 'spine', insert: 'scapula', side: true, z: -0.090, girth: 0.028, mass: 0.060, force: 0.20, groups: 1, t0: 0.05, t1: 0.88 },
  { id: 'levator_scapulae', name: 'levator scapulae', region: 'trunk', origin: 'neck', insert: 'scapula', side: true, z: -0.060, girth: 0.024, mass: 0.040, force: 0.16, groups: 1, t0: 0.06, t1: 0.86 },
  { id: 'pectoralis', name: 'pectoralis major', region: 'trunk', origin: 'sternum', insert: 'humerus', side: true, z: 0.115, girth: 0.050, mass: 0.28, force: 0.50, groups: 2, heads: 2, spread: 0.75, t0: 0.04, t1: 0.78 },
  { id: 'pectoralis_minor', name: 'pectoralis minor', region: 'trunk', origin: 'ribs_upper', insert: 'scapula', side: true, z: 0.100, girth: 0.022, mass: 0.050, force: 0.16, groups: 1, t0: 0.08, t1: 0.86 },
  { id: 'latissimus', name: 'latissimus dorsi', region: 'trunk', origin: 'lumbar', insert: 'humerus', side: true, z: -0.115, girth: 0.048, mass: 0.26, force: 0.45, groups: 2, t0: 0.05, t1: 0.80 },
  { id: 'serratus', name: 'serratus anterior', region: 'trunk', origin: 'ribs', insert: 'scapula', side: true, z: 0.110, girth: 0.030, mass: 0.10, force: 0.22, groups: 1, heads: 3, spread: 0.9, t0: 0.08, t1: 0.84 },
  { id: 'serratus_posterior', name: 'serratus posterior', region: 'trunk', origin: 'spine', insert: 'ribs', side: true, z: -0.080, girth: 0.026, mass: 0.050, force: 0.14, groups: 1, t0: 0.10, t1: 0.86 },
  // the erector spinae is its three named columns, not a fourth muscle — the
  // columns below carry its 0.24 mass and 0.35 force between them, so the back
  // is not double-counted
  { id: 'multifidus', name: 'multifidus', region: 'trunk', origin: 'sacrum', insert: 'lumbar', side: true, z: -0.045, girth: 0.022, mass: 0.080, force: 0.18, groups: 1, t0: 0.05, t1: 0.90 },
  { id: 'rectus_abdominis', name: 'rectus abdominis', region: 'trunk', origin: 'pubis', insert: 'sternum', side: true, z: 0.125, girth: 0.032, mass: 0.18, force: 0.30, groups: 2, heads: 2, spread: 0.55, t0: 0.04, t1: 0.88 },
  { id: 'obliques', name: 'external oblique', region: 'trunk', origin: 'pelvis', insert: 'ribs', side: true, z: 0.105, girth: 0.036, mass: 0.20, force: 0.35, groups: 2, t0: 0.04, t1: 0.86 },
  { id: 'transversus', name: 'transversus abdominis', region: 'trunk', origin: 'pelvis', insert: 'ribs_lower', side: true, z: 0.070, girth: 0.026, flat: 0.55, mass: 0.080, force: 0.16, groups: 1, t0: 0.04, t1: 0.90 },
  { id: 'quadratus_lumborum', name: 'quadratus lumborum', region: 'trunk', origin: 'pelvis', insert: 'ribs_lower', side: true, z: -0.050, girth: 0.024, flat: 0.6, mass: 0.060, force: 0.18, groups: 1, t0: 0.06, t1: 0.88 },
  { id: 'diaphragm', name: 'diaphragm', region: 'trunk', origin: 'sternum_low', insert: 'lumbar', side: false, z: 0.0, girth: 0.105, flat: 0.42, mass: 0.10, force: 0.20, groups: 1, t0: 0.10, t1: 0.90 },
  { id: 'intercostals', name: 'external intercostals', region: 'trunk', origin: 'ribs_upper', insert: 'ribs_lower', side: true, z: 0.105, girth: 0.030, flat: 0.45, mass: 0.06, force: 0.14, groups: 1, heads: 3, spread: 0.9, t0: 0.02, t1: 0.98 },
  { id: 'intercostals_deep', name: 'internal intercostals', region: 'trunk', origin: 'ribs_lower', insert: 'ribs', side: true, z: 0.085, girth: 0.026, flat: 0.45, mass: 0.05, force: 0.12, groups: 1, heads: 3, spread: 0.9, t0: 0.02, t1: 0.98 },
  // the floor of the trunk: without it the pelvis has no bottom and the gut would
  // fall through the ring the hips are built around
  { id: 'pelvic_floor', name: 'levator ani', region: 'trunk', origin: 'coccyx', insert: 'pubis', side: true, z: 0.030, girth: 0.030, flat: 0.50, mass: 0.050, force: 0.10, groups: 1, heads: 2, spread: 0.7, t0: 0.10, t1: 0.85 },

  // ---- shoulder -------------------------------------------------------------
  { id: 'deltoid', name: 'deltoid', region: 'shoulder', origin: 'clavicle', insert: 'humerus', side: true, girth: 0.046, mass: 0.22, force: 0.55, groups: 2, heads: 3, spread: 0.85, t0: 0.06, t1: 0.80 },
  { id: 'supraspinatus', name: 'supraspinatus', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, girth: 0.020, mass: 0.040, force: 0.16, groups: 1, t0: 0.10, t1: 0.55 },
  { id: 'infraspinatus', name: 'infraspinatus', region: 'shoulder', origin: 'scapula_spine', insert: 'humerus', side: true, girth: 0.024, mass: 0.060, force: 0.20, groups: 1, t0: 0.08, t1: 0.70 },
  { id: 'teres_minor', name: 'teres minor', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, girth: 0.018, mass: 0.030, force: 0.14, groups: 1, t0: 0.12, t1: 0.66 },
  { id: 'teres_major', name: 'teres major', region: 'shoulder', origin: 'scapula', insert: 'humerus', side: true, girth: 0.022, mass: 0.050, force: 0.18, groups: 1, t0: 0.15, t1: 0.48 },
  { id: 'subscapularis', name: 'subscapularis', region: 'shoulder', origin: 'scapula_spine', insert: 'humerus', side: true, girth: 0.022, mass: 0.050, force: 0.18, groups: 1, t0: 0.10, t1: 0.62 },

  // ---- arm ------------------------------------------------------------------
  { id: 'biceps', name: 'biceps brachii', region: 'arm', origin: 'shoulder', insert: 'radius', side: true, girth: 0.034, mass: 0.14, force: 0.70, groups: 2, heads: 2, spread: 0.55, t0: 0.06, t1: 0.86 },
  { id: 'brachialis', name: 'brachialis', region: 'arm', origin: 'humerus', insert: 'radius', side: true, girth: 0.026, mass: 0.080, force: 0.40, groups: 1, t0: 0.25, t1: 0.90 },
  { id: 'triceps', name: 'triceps brachii', region: 'arm', origin: 'shoulder', insert: 'olecranon', side: true, girth: 0.033, mass: 0.16, force: 0.75, groups: 2, heads: 3, spread: 0.75, t0: 0.06, t1: 0.90 },
  { id: 'coracobrachialis', name: 'coracobrachialis', region: 'arm', origin: 'scapula', insert: 'humerus', side: true, girth: 0.018, mass: 0.040, force: 0.14, groups: 1, t0: 0.04, t1: 0.55 },

  // ---- forearm --------------------------------------------------------------
  { id: 'brachioradialis', name: 'brachioradialis', region: 'forearm', origin: 'humerus', insert: 'wrist', side: true, girth: 0.022, mass: 0.050, force: 0.20, groups: 1, t0: 0.10, t1: 0.92 },
  { id: 'forearm_flexor', name: 'forearm flexors', region: 'forearm', origin: 'elbow', insert: 'wrist', side: true, girth: 0.028, mass: 0.090, force: 0.50, groups: 2, heads: 2, spread: 0.6, t0: 0.06, t1: 0.86 },
  { id: 'forearm_extensor', name: 'forearm extensors', region: 'forearm', origin: 'elbow', insert: 'wrist', side: true, girth: 0.025, mass: 0.070, force: 0.45, groups: 2, heads: 2, spread: 0.6, t0: 0.06, t1: 0.86 },
  { id: 'pronator_teres', name: 'pronator teres', region: 'forearm', origin: 'elbow', insert: 'radius', side: true, girth: 0.016, mass: 0.030, force: 0.12, groups: 1, t0: 0.06, t1: 0.60 },
  { id: 'supinator', name: 'supinator', region: 'forearm', origin: 'elbow', insert: 'radius', side: true, girth: 0.016, mass: 0.030, force: 0.12, groups: 1, t0: 0.08, t1: 0.50 },

  // ---- hand -----------------------------------------------------------------
  { id: 'thenar', name: 'thenar group', region: 'hand', origin: 'wrist', insert: 'palm', side: true, girth: 0.016, mass: 0.020, force: 0.10, groups: 1, t0: 0.10, t1: 0.70 },
  { id: 'hypothenar', name: 'hypothenar group', region: 'hand', origin: 'wrist', insert: 'palm', side: true, girth: 0.014, mass: 0.015, force: 0.08, groups: 1, t0: 0.15, t1: 0.75 },
  { id: 'intrinsic_hand', name: 'intrinsic hand', region: 'hand', origin: 'wrist', insert: 'hand', side: true, girth: 0.020, mass: 0.040, force: 0.20, groups: 1, t0: 0.10, t1: 0.90 },
  // the two that make a grip a grip: lumbricals uncurl, interossei spread
  { id: 'lumbricals', name: 'lumbricals', region: 'hand', origin: 'palm', insert: 'fingers', side: true, girth: 0.007, mass: 0.008, force: 0.04, groups: 1, heads: 4, spread: 0.6, t0: 0.35, t1: 0.95 },
  { id: 'interossei', name: 'interossei', region: 'hand', origin: 'palm', insert: 'fingers', side: true, girth: 0.008, mass: 0.010, force: 0.05, groups: 1, heads: 4, spread: 0.7, t0: 0.40, t1: 0.95 },

  // ---- hip ------------------------------------------------------------------
  { id: 'glute', name: 'gluteus maximus', region: 'hip', origin: 'sacrum', insert: 'femur', side: true, z: -0.085, girth: 0.056, mass: 0.30, force: 1.15, groups: 2, heads: 2, spread: 0.7, t0: 0.06, t1: 0.80 },
  { id: 'gluteus_medius', name: 'gluteus medius', region: 'hip', origin: 'pelvis', insert: 'femur', side: true, z: -0.075, girth: 0.040, mass: 0.16, force: 0.35, groups: 2, t0: 0.08, t1: 0.84 },
  { id: 'gluteus_minimus', name: 'gluteus minimus', region: 'hip', origin: 'pelvis', insert: 'femur', side: true, z: -0.060, girth: 0.024, mass: 0.060, force: 0.16, groups: 1, t0: 0.12, t1: 0.82 },
  { id: 'piriformis', name: 'piriformis', region: 'hip', origin: 'sacrum', insert: 'femur', side: true, z: -0.070, girth: 0.020, mass: 0.040, force: 0.12, groups: 1, t0: 0.12, t1: 0.70 },
  { id: 'iliopsoas', name: 'iliopsoas', region: 'hip', origin: 'lumbar', insert: 'femur', side: true, z: 0.055, girth: 0.032, mass: 0.14, force: 0.90, groups: 2, t0: 0.04, t1: 0.80 },
  { id: 'tfl', name: 'tensor fasciae latae', region: 'hip', origin: 'pelvis', insert: 'knee', side: true, girth: 0.022, mass: 0.060, force: 0.20, groups: 1, t0: 0.02, t1: 0.42 },
  { id: 'pectineus', name: 'pectineus', region: 'hip', origin: 'pubis', insert: 'femur_med', side: true, girth: 0.020, mass: 0.050, force: 0.16, groups: 1, t0: 0.06, t1: 0.70 },
  { id: 'obturator', name: 'obturator internus', region: 'hip', origin: 'ischium', insert: 'femur', side: true, z: -0.060, girth: 0.020, mass: 0.050, force: 0.12, groups: 1, t0: 0.14, t1: 0.74 },
  // the short rotators: the ones that actually hold the head of the femur in the
  // socket when the leg is loaded, which the big glutes cannot do
  { id: 'gemelli', name: 'gemelli', region: 'hip', origin: 'ischium', insert: 'gt', side: true, z: -0.052, girth: 0.014, mass: 0.022, force: 0.07, groups: 1, heads: 2, spread: 0.4, t0: 0.10, t1: 0.60 },
  { id: 'quadratus_femoris', name: 'quadratus femoris', region: 'hip', origin: 'ischium', insert: 'gt', side: true, z: -0.030, girth: 0.018, mass: 0.030, force: 0.09, groups: 1, t0: 0.08, t1: 0.62 },

  // ---- thigh ----------------------------------------------------------------
  { id: 'quadriceps', name: 'quadriceps femoris', region: 'thigh', origin: 'hip', insert: 'knee', side: true, girth: 0.056, mass: 0.72, force: 1.30, groups: 3, heads: 4, spread: 0.95, t0: 0.04, t1: 0.88 },
  { id: 'hamstring', name: 'hamstrings', region: 'thigh', origin: 'ischium', insert: 'tibia', side: true, girth: 0.046, mass: 0.40, force: 1.00, groups: 2, heads: 3, spread: 0.85, t0: 0.04, t1: 0.86 },
  { id: 'sartorius', name: 'sartorius', region: 'thigh', origin: 'hip', insert: 'knee', side: true, girth: 0.014, mass: 0.040, force: 0.14, groups: 1, t0: 0.02, t1: 0.96 },
  { id: 'gracilis', name: 'gracilis', region: 'thigh', origin: 'pubis', insert: 'tibia', side: true, girth: 0.016, mass: 0.040, force: 0.14, groups: 1, t0: 0.03, t1: 0.92 },
  { id: 'adductors', name: 'adductor group', region: 'thigh', origin: 'pubis', insert: 'femur', side: true, girth: 0.040, mass: 0.20, force: 0.40, groups: 2, heads: 2, spread: 0.7, t0: 0.06, t1: 0.84 },

  // ---- shin -----------------------------------------------------------------
  { id: 'gastrocnemius', name: 'gastrocnemius', region: 'shin', origin: 'knee', insert: 'heel', side: true, girth: 0.043, mass: 0.28, force: 0.80, groups: 2, heads: 2, spread: 0.7, t0: 0.04, t1: 0.84 },
  { id: 'soleus', name: 'soleus', region: 'shin', origin: 'tibia', insert: 'heel', side: true, girth: 0.038, mass: 0.24, force: 0.70, groups: 1, t0: 0.06, t1: 0.88 },
  { id: 'plantaris', name: 'plantaris', region: 'shin', origin: 'knee_back', insert: 'heel', side: true, girth: 0.012, mass: 0.015, force: 0.06, groups: 1, t0: 0.06, t1: 0.96 },
  { id: 'tibialis', name: 'tibialis anterior', region: 'shin', origin: 'tibia', insert: 'midfoot', side: true, girth: 0.024, mass: 0.10, force: 0.45, groups: 1, t0: 0.06, t1: 0.86 },
  { id: 'tibialis_posterior', name: 'tibialis posterior', region: 'shin', origin: 'tibia_low', insert: 'midfoot', side: true, girth: 0.020, mass: 0.060, force: 0.22, groups: 1, t0: 0.04, t1: 0.86 },
  { id: 'peroneus', name: 'peroneus longus', region: 'shin', origin: 'tibia', insert: 'midfoot', side: true, girth: 0.020, mass: 0.060, force: 0.25, groups: 1, t0: 0.10, t1: 0.88 },
  { id: 'peroneus_brevis', name: 'peroneus brevis', region: 'shin', origin: 'fibula', insert: 'midfoot', side: true, girth: 0.016, mass: 0.040, force: 0.16, groups: 1, t0: 0.10, t1: 0.86 },
  { id: 'extensor_digitorum', name: 'extensor digitorum longus', region: 'shin', origin: 'tibia', insert: 'toe', side: true, girth: 0.018, mass: 0.050, force: 0.18, groups: 1, t0: 0.08, t1: 0.88 },
  { id: 'flexor_digitorum', name: 'flexor digitorum longus', region: 'shin', origin: 'tibia_low', insert: 'toe', side: true, girth: 0.018, mass: 0.050, force: 0.18, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'popliteus', name: 'popliteus', region: 'shin', origin: 'knee_back', insert: 'tibia', side: true, girth: 0.016, mass: 0.030, force: 0.10, groups: 1, t0: 0.10, t1: 0.55 },

  // ---- foot -----------------------------------------------------------------
  { id: 'extensor_brevis', name: 'extensor digitorum brevis', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, girth: 0.014, mass: 0.020, force: 0.08, groups: 1, t0: 0.10, t1: 0.80 },
  { id: 'abductor_hallucis', name: 'abductor hallucis', region: 'foot', origin: 'heel', insert: 'toe', side: true, girth: 0.016, mass: 0.030, force: 0.10, groups: 1, t0: 0.06, t1: 0.86 },
  { id: 'flexor_brevis', name: 'flexor digitorum brevis', region: 'foot', origin: 'heel', insert: 'midfoot', side: true, girth: 0.014, mass: 0.020, force: 0.08, groups: 1, t0: 0.08, t1: 0.82 },
  { id: 'quadratus_plantae', name: 'quadratus plantae', region: 'foot', origin: 'heel', insert: 'midfoot', side: true, girth: 0.012, mass: 0.015, force: 0.06, groups: 1, t0: 0.10, t1: 0.78 },
  { id: 'foot_interossei', name: 'foot interossei', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, girth: 0.008, mass: 0.012, force: 0.05, groups: 1, heads: 2, spread: 0.6, t0: 0.35, t1: 0.92 },

  // ---- the rest of the inventory --------------------------------------------
  // The first pass carried the groups a fighter pulls with; a body carries the
  // whole canon. These are the named muscles the grouped entries stood in for
  // (each with its own origin and insertion, so the layer reads as anatomy and
  // not as a summary), authored to the same table: girth in body units, mass in
  // kilograms at the reference frame, force the spec the contractile model rates.
  // ---- head: the face beyond the ring muscles
  { id: 'corrugator', name: 'corrugator supercilii', region: 'head', origin: 'skull', insert: 'orbit', side: true, z: 0.088, girth: 0.008, mass: 0.001, force: 0.012, groups: 1, t0: 0.15, t1: 0.85 },
  { id: 'nasalis', name: 'nasalis', region: 'head', origin: 'orbit', insert: 'jaw', side: true, z: 0.085, girth: 0.008, mass: 0.001, force: 0.010, groups: 1, t0: 0.12, t1: 0.88 },
  { id: 'mentalis', name: 'mentalis', region: 'head', origin: 'jaw', insert: 'skull', side: true, z: 0.070, girth: 0.008, mass: 0.002, force: 0.010, groups: 1, t0: 0.15, t1: 0.85 },
  { id: 'risorius', name: 'risorius', region: 'head', origin: 'skull', insert: 'jaw', side: true, z: 0.072, girth: 0.008, mass: 0.001, force: 0.010, groups: 1, t0: 0.10, t1: 0.90 },
  // ---- neck: the strap and the infrahyoids
  { id: 'omohyoid', name: 'omohyoid', region: 'neck', origin: 'scapula', insert: 'hyoid', side: true, z: 0.040, girth: 0.010, mass: 0.008, force: 0.03, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'sternohyoid', name: 'sternohyoid', region: 'neck', origin: 'sternum', insert: 'hyoid', side: true, z: 0.035, girth: 0.010, mass: 0.008, force: 0.03, groups: 1, t0: 0.06, t1: 0.90 },
  // ---- spine: the erector spinae is three columns and a deep rotator set
  { id: 'iliocostalis', name: 'iliocostalis', region: 'trunk', origin: 'sacrum', insert: 'ribs', side: true, z: -0.075, girth: 0.022, mass: 0.090, force: 0.14, groups: 1, t0: 0.05, t1: 0.90 },
  { id: 'longissimus', name: 'longissimus', region: 'trunk', origin: 'sacrum', insert: 'ribs_upper', side: true, z: -0.070, girth: 0.024, mass: 0.110, force: 0.16, groups: 1, t0: 0.05, t1: 0.90 },
  { id: 'spinalis', name: 'spinalis', region: 'trunk', origin: 'lumbar', insert: 'ribs_upper', side: true, z: -0.055, girth: 0.016, mass: 0.040, force: 0.05, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'splenius_cervicis', name: 'splenius cervicis', region: 'trunk', origin: 'spine', insert: 'neck', side: true, z: -0.058, girth: 0.018, mass: 0.040, force: 0.10, groups: 1, t0: 0.06, t1: 0.88 },
  { id: 'rotatores', name: 'rotatores', region: 'trunk', origin: 'sacrum', insert: 'lumbar', side: true, z: -0.040, girth: 0.010, mass: 0.020, force: 0.05, groups: 1, heads: 2, spread: 0.4, t0: 0.08, t1: 0.92 },
  { id: 'interspinales', name: 'interspinales', region: 'trunk', origin: 'lumbar', insert: 'thoracic', side: true, z: -0.032, girth: 0.008, mass: 0.012, force: 0.03, groups: 1, t0: 0.10, t1: 0.90 },
  // ---- thorax: the deep respiratory and clavicular layer
  { id: 'subclavius', name: 'subclavius', region: 'trunk', origin: 'ribs_upper', insert: 'clavicle', side: true, z: 0.045, girth: 0.012, mass: 0.015, force: 0.05, groups: 1, t0: 0.10, t1: 0.88 },
  { id: 'subcostales', name: 'subcostales', region: 'trunk', origin: 'ribs_lower', insert: 'ribs', side: true, z: -0.095, girth: 0.012, mass: 0.012, force: 0.04, groups: 1, t0: 0.10, t1: 0.90 },
  { id: 'transversus_thoracis', name: 'transversus thoracis', region: 'trunk', origin: 'sternum_low', insert: 'ribs', side: true, z: -0.088, girth: 0.014, mass: 0.014, force: 0.04, groups: 1, t0: 0.10, t1: 0.90 },
  { id: 'levatores_costarum', name: 'levatores costarum', region: 'trunk', origin: 'spine', insert: 'ribs', side: true, z: -0.082, girth: 0.011, mass: 0.012, force: 0.035, groups: 1, heads: 2, spread: 0.4, t0: 0.10, t1: 0.90 },
  // ---- abdomen: the small sheet under the rectus
  { id: 'pyramidalis', name: 'pyramidalis', region: 'trunk', origin: 'pubis', insert: 'sternum_low', side: true, z: 0.118, girth: 0.010, mass: 0.006, force: 0.02, groups: 1, t0: 0.10, t1: 0.90 },
  // ---- pelvis: the rotator that wraps from the inside
  { id: 'obturator_externus', name: 'obturator externus', region: 'hip', origin: 'pubis', insert: 'femur_med', side: true, z: 0.040, girth: 0.016, mass: 0.022, force: 0.08, groups: 1, t0: 0.08, t1: 0.84 },
  // ---- arm: the small extensor at the elbow
  { id: 'anconeus', name: 'anconeus', region: 'arm', origin: 'humerus', insert: 'olecranon', side: true, girth: 0.012, mass: 0.012, force: 0.06, groups: 1, t0: 0.10, t1: 0.85 },
  // ---- forearm: the named columns the flexor/extensor groups summarised
  { id: 'flexor_carpi_radialis', name: 'flexor carpi radialis', region: 'forearm', origin: 'elbow', insert: 'wrist', side: true, girth: 0.016, mass: 0.030, force: 0.18, groups: 1, t0: 0.06, t1: 0.88 },
  { id: 'flexor_carpi_ulnaris', name: 'flexor carpi ulnaris', region: 'forearm', origin: 'elbow', insert: 'wrist', side: true, girth: 0.016, mass: 0.030, force: 0.18, groups: 1, t0: 0.06, t1: 0.88 },
  { id: 'palmaris_longus', name: 'palmaris longus', region: 'forearm', origin: 'elbow', insert: 'wrist', side: true, girth: 0.010, mass: 0.014, force: 0.08, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'flexor_digitorum_superficialis', name: 'flexor digitorum superficialis', region: 'forearm', origin: 'elbow', insert: 'fingers', side: true, girth: 0.020, mass: 0.045, force: 0.22, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'flexor_digitorum_profundus', name: 'flexor digitorum profundus', region: 'forearm', origin: 'elbow', insert: 'fingers', side: true, girth: 0.018, mass: 0.040, force: 0.20, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'flexor_pollicis_longus', name: 'flexor pollicis longus', region: 'forearm', origin: 'elbow', insert: 'palm', side: true, girth: 0.012, mass: 0.020, force: 0.12, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'extensor_carpi_radialis_longus', name: 'extensor carpi radialis longus', region: 'forearm', origin: 'humerus', insert: 'wrist', side: true, girth: 0.015, mass: 0.028, force: 0.16, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'extensor_carpi_radialis_brevis', name: 'extensor carpi radialis brevis', region: 'forearm', origin: 'elbow', insert: 'wrist', side: true, girth: 0.013, mass: 0.022, force: 0.14, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'extensor_carpi_ulnaris', name: 'extensor carpi ulnaris', region: 'forearm', origin: 'elbow', insert: 'wrist', side: true, girth: 0.014, mass: 0.024, force: 0.14, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'extensor_digitorum_communis', name: 'extensor digitorum', region: 'forearm', origin: 'elbow', insert: 'fingers', side: true, girth: 0.018, mass: 0.036, force: 0.16, groups: 1, heads: 4, spread: 0.7, t0: 0.06, t1: 0.90 },
  { id: 'extensor_digiti_minimi', name: 'extensor digiti minimi', region: 'forearm', origin: 'elbow', insert: 'fingers', side: true, girth: 0.009, mass: 0.008, force: 0.05, groups: 1, t0: 0.08, t1: 0.90 },
  { id: 'extensor_pollicis', name: 'extensor pollicis', region: 'forearm', origin: 'elbow', insert: 'palm', side: true, girth: 0.010, mass: 0.014, force: 0.08, groups: 1, heads: 2, spread: 0.5, t0: 0.08, t1: 0.90 },
  { id: 'abductor_pollicis_longus', name: 'abductor pollicis longus', region: 'forearm', origin: 'elbow', insert: 'palm', side: true, girth: 0.011, mass: 0.016, force: 0.08, groups: 1, t0: 0.06, t1: 0.88 },
  // ---- hand: the thenar and hypothenar groups, named
  { id: 'abductor_pollicis_brevis', name: 'abductor pollicis brevis', region: 'hand', origin: 'wrist', insert: 'palm', side: true, girth: 0.010, mass: 0.008, force: 0.05, groups: 1, t0: 0.10, t1: 0.80 },
  { id: 'flexor_pollicis_brevis', name: 'flexor pollicis brevis', region: 'hand', origin: 'wrist', insert: 'palm', side: true, girth: 0.009, mass: 0.007, force: 0.04, groups: 1, t0: 0.10, t1: 0.80 },
  { id: 'opponens_pollicis', name: 'opponens pollicis', region: 'hand', origin: 'wrist', insert: 'palm', side: true, girth: 0.009, mass: 0.007, force: 0.04, groups: 1, t0: 0.10, t1: 0.80 },
  { id: 'adductor_pollicis', name: 'adductor pollicis', region: 'hand', origin: 'palm', insert: 'fingers', side: true, girth: 0.011, mass: 0.010, force: 0.06, groups: 1, t0: 0.10, t1: 0.85 },
  { id: 'abductor_digiti_minimi', name: 'abductor digiti minimi', region: 'hand', origin: 'wrist', insert: 'palm', side: true, girth: 0.009, mass: 0.007, force: 0.04, groups: 1, t0: 0.10, t1: 0.80 },
  { id: 'flexor_digiti_minimi', name: 'flexor digiti minimi', region: 'hand', origin: 'wrist', insert: 'palm', side: true, girth: 0.008, mass: 0.005, force: 0.03, groups: 1, t0: 0.10, t1: 0.80 },
  { id: 'opponens_digiti_minimi', name: 'opponens digiti minimi', region: 'hand', origin: 'wrist', insert: 'palm', side: true, girth: 0.008, mass: 0.005, force: 0.03, groups: 1, t0: 0.10, t1: 0.80 },
  // ---- leg: the missing tendons of the toe line
  { id: 'extensor_hallucis_longus', name: 'extensor hallucis longus', region: 'shin', origin: 'tibia', insert: 'toe', side: true, girth: 0.011, mass: 0.020, force: 0.10, groups: 1, t0: 0.06, t1: 0.88 },
  { id: 'flexor_hallucis_longus', name: 'flexor hallucis longus', region: 'shin', origin: 'tibia_low', insert: 'toe', side: true, girth: 0.014, mass: 0.030, force: 0.14, groups: 1, t0: 0.06, t1: 0.90 },
  { id: 'peroneus_tertius', name: 'peroneus tertius', region: 'shin', origin: 'fibula', insert: 'midfoot', side: true, girth: 0.009, mass: 0.010, force: 0.06, groups: 1, t0: 0.08, t1: 0.88 },
  // ---- foot: the last intrinsic layers
  { id: 'abductor_digiti_minimi_pedis', name: 'abductor digiti minimi (pedis)', region: 'foot', origin: 'heel', insert: 'toe', side: true, girth: 0.012, mass: 0.014, force: 0.06, groups: 1, t0: 0.08, t1: 0.86 },
  { id: 'flexor_hallucis_brevis', name: 'flexor hallucis brevis', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, girth: 0.011, mass: 0.012, force: 0.06, groups: 1, t0: 0.08, t1: 0.86 },
  { id: 'adductor_hallucis', name: 'adductor hallucis', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, girth: 0.010, mass: 0.010, force: 0.05, groups: 1, t0: 0.10, t1: 0.88 },
  { id: 'lumbricalis_pedis', name: 'lumbricals of the foot', region: 'foot', origin: 'midfoot', insert: 'toe', side: true, girth: 0.006, mass: 0.006, force: 0.03, groups: 1, heads: 4, spread: 0.5, t0: 0.20, t1: 0.92 },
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
// A belly is a loft, not a balloon: authored 0..1 along +Y — origin tendon, the
// belly filling its compartment, insertion tendon — with the radii, the fan of
// a compound muscle's heads and the tendon cords baked into the geometry, so
// what the pose layer does is hang one end on each joint and stretch. The
// tendons are part of the same surface: the t0/t1 gap in the library is not
// empty space, it is where the tendon lives, and a belly floating between two
// shortened endpoints is a belly attached to nothing.
//
// One geometry per belly (per head of a compound muscle), built from the same
// spec the simulation pulls the joint with — a bigger muscle really is a bigger
// body on screen, and nothing downstream can drift out of the anatomy.
const MUSCLE_SURFACE = new THREE.Color(0x94403a);   // a belly at the surface
const MUSCLE_DEEP = new THREE.Color(0x74302c);      // a belly under one
const TENDON = new THREE.Color(0xd6cabb);           // the cords that attach

function belly_geometry(m, head, heads) {
  const span = m.span || REGION_SPAN[m.region] || 0.35;
  const aspect = (m.girth || 0.03) / Math.max(0.08, span);
  const t0 = m.t0 ?? 0.08, t1 = m.t1 ?? 0.90;
  const flat = m.flat ?? 0.78;
  // the heads of one muscle share its volume: shrink them slowly as they fan
  const headsK = 1 / Math.pow(heads, 0.3);
  const rBelly = (m.girth || 0.03) * 0.82 * VIS * headsK;
  const rTendon = Math.max(0.006, (m.girth || 0.03) * 0.20) * VIS;
  // thin straps read as straps, thick bellies fill their compartment
  const k = clamp(0.92 - aspect * 3.4, 0.34, 1.05);
  const rings = (m.girth || 0) > 0.045 ? 13 : (m.girth || 0) > 0.028 ? 11 : 9;
  const seg = (m.girth || 0) > 0.04 ? 14 : 12;
  // the fan of a compound muscle: full spread at its own origin, one shared
  // insertion where the heads converge onto the common tendon
  const spread = (m.spread || 0.6) * (m.girth || 0.03) * 0.82 * VIS * (heads > 1 ? 0.45 : 0);
  const ang = heads > 1 ? ((head + 0.5) / heads) * Math.PI * 2 : 0;
  const ox = Math.cos(ang) * spread, oz = Math.sin(ang) * spread;
  const converge = (u) => 1 - clamp((u - t0) / Math.max(1e-3, t1 - t0), 0, 1);
  const offX = (u) => ox * converge(u);
  const offZ = (u) => oz * converge(u);

  const base = (m.z != null && m.z < 0) ? MUSCLE_DEEP : MUSCLE_SURFACE;
  // a head off the midline tints a hair darker, so a fanned thigh reads as
  // four bellies and not one red log
  const tint = heads > 1 ? 0.96 + 0.08 * (head / heads) : 1;

  const pos = [], col = [], idx = [];
  for (let r = 0; r < rings; r++) {
    const u = r / (rings - 1);
    const b = (u - t0) / Math.max(1e-3, t1 - t0);
    const inBelly = b > 0 && b < 1;
    const bulge = inBelly ? Math.pow(Math.sin(Math.PI * b), k) : 0;
    const rad = (rTendon * (1 - bulge) + rBelly * bulge)
      * Math.sin(Math.min(1, Math.min(u, 1 - u) / 0.06) * Math.PI / 2);
    const cx = offX(u), cz = offZ(u);
    const isTendon = u < t0 * 0.85 || u > t1 * 1.15;
    const c = isTendon ? TENDON : base.clone().multiplyScalar(tint);
    for (let j = 0; j < seg; j++) {
      const a = (j / seg) * Math.PI * 2;
      pos.push(cx + Math.cos(a) * rad, u, cz + Math.sin(a) * rad * flat);
      col.push(c.r, c.g, c.b);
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
  g.setAttribute('color', new THREE.Float32BufferAttribute(col, 3));
  g.setIndex(idx);
  g.computeVertexNormals();
  return g;
}

export function build_muscle_layer(frame) {
  const f = frame && frame.S ? frame : frame_of(frame || {});
  const group = new THREE.Group();
  group.name = 'muscles';
  group.visible = false;
  // one material, vertex-coloured: the belly tones and the tendon cords live in
  // the geometry, so every belly can be its own shape at no extra draw cost
  const mat = new THREE.MeshStandardMaterial({
    vertexColors: true, metalness: 0.06, roughness: 0.56, side: THREE.DoubleSide,
  });
  const parts = [];
  const geoCache = new Map();
  let tris = 0;
  for (const lib of MUSCLE_LIBRARY) {
    const m = muscle_spec(lib, f);
    const heads = m.heads || 1;
    for (const side of (m.side ? [0, 1] : [null])) {
      for (let h = 0; h < heads; h++) {
        const key = m.id + (heads > 1 ? ':' + h : '');
        let geo = geoCache.get(key);
        if (!geo) {
          geo = belly_geometry(m, h, heads);
          geoCache.set(key, geo);
        }
        tris += geo.index.count / 3;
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
  const sheaths = build_fascia_sheaths(f);
  for (const s of sheaths.parts) group.add(s.mesh);
  return { group, parts, mat, tris: Math.round(tris), sheaths };
}

// ---- the fascia that makes a body out of bellies ---------------------------
// A compartment is not a bundle of cords with bone showing between them: the
// deep fascia (brachial, antebrachial, fascia lata, crural) wraps each muscle
// group into one mass, and it is that wrapper the eye reads as a body. The
// sheath's radius is not invented: it is the outer envelope of the bellies it
// wraps, so the compartment is exactly as big as the muscle inside it says.
// The fascia is its own tissue class (tissue.js layer 6) and binds there.
const FASCIA_COMPARTMENTS = [
  { id: 'brachial', region: 'arm', from: 'shoulder', to: 'elbow' },
  { id: 'antebrachial', region: 'forearm', from: 'elbow', to: 'wrist' },
  { id: 'lata', region: 'thigh', from: 'hip', to: 'knee' },
  { id: 'crural', region: 'shin', from: 'knee', to: 'ankle' },
];

// the flat sheets, not the limb sleeves: the thoracolumbar fascia strung down
// the back of the trunk, the plantar aponeurosis under the foot. A sheet is
// spanned like a sleeve but rides a body-unit depth of its own.
const FASCIA_SHEETS = [
  { id: 'thoracolumbar', from: 'sacrum', to: 'thoracic', z: -0.095, w: 0.17, side: [null] },
  { id: 'plantar', from: 'heel', to: 'toe', z: null, w: 0.075, side: [0, 1] },
];

// the outer envelope a compartment's own bellies make, in scene units — the
// number the fascia sleeve wraps at, the skin hugs, and nothing else may
// invent twice
export function compartment_radius(region, f) {
  let outer = 0;
  for (const x of MUSCLE_LIBRARY.filter((y) => y.region === region)) {
    const m = muscle_spec(x, f);
    const heads = m.heads || 1;
    const rBelly = (m.girth || 0.03) * 0.82 * VIS / Math.pow(heads, 0.3);
    const fan = heads > 1 ? (m.spread || 0.6) * (m.girth || 0.03) * 0.82 * VIS * 0.45 : 0;
    outer = Math.max(outer, rBelly + fan * 0.9);
  }
  return outer;
}

function build_fascia_sheaths(f) {
  const sheaths = [];
  const mat = new THREE.MeshStandardMaterial({
    color: 0xc7b299, metalness: 0.03, roughness: 0.5, side: THREE.DoubleSide,
    transparent: true, opacity: 0.3, depthWrite: false,
  });
  for (const c of FASCIA_COMPARTMENTS) {
    const lib = MUSCLE_LIBRARY.filter((x) => x.region === c.region);
    for (const side of [0, 1]) {
      // the envelope of the bellies it wraps: the widest belly radius plus its
      // share of the fan, with a sheath's own thin wall over that
      const outer = compartment_radius(c.region, f);
      if (outer <= 0) continue;
      // close-fitting: the sheath is the skin of the compartment, not a sleeve
      // around it — it fills the gaps between the bellies and nothing more
      const r = outer * 1.02;
      // the sheath tapers toward its joints: it is a sleeve, not a cylinder
      const rings = 10, seg = 14;
      const pos = [], idx = [];
      for (let i = 0; i < rings; i++) {
        const u = i / (rings - 1);
        const profile = 0.80 + 0.20 * Math.sin(Math.PI * clamp(u, 0, 1));
        for (let j = 0; j < seg; j++) {
          const a = (j / seg) * Math.PI * 2;
          pos.push(Math.cos(a) * r * profile, u, Math.sin(a) * r * profile * 0.9);
        }
      }
      for (let i = 0; i < rings - 1; i++) {
        for (let j = 0; j < seg; j++) {
          const a = i * seg + j, b = i * seg + ((j + 1) % seg);
          const cc = (i + 1) * seg + j, d = (i + 1) * seg + ((j + 1) % seg);
          idx.push(a, cc, d, a, d, b);
        }
      }
      const g = new THREE.BufferGeometry();
      g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
      g.setIndex(idx);
      g.computeVertexNormals();
      const mesh = new THREE.Mesh(g, mat);
      mesh.name = `fascia:${c.id}:${side}`;
      mesh.userData.fascia = c.id;
      mesh.visible = true;
      sheaths.push({ mesh, origin: c.from, insert: c.to, side, id: c.id });
    }
  }
  // the sheets: a flat span, the width carried in the geometry, the depth in
  // body units for the trunk sheet and the limb plane for the plantar
  for (const s of FASCIA_SHEETS) {
    for (const side of s.side) {
      const w = s.w * VIS, t = 0.012 * VIS;
      const rings = 8, seg = 10;
      const pos = [], idx = [];
      for (let i = 0; i < rings; i++) {
        const u = i / (rings - 1);
        const profile = 0.90 + 0.10 * Math.sin(Math.PI * clamp(u, 0, 1));
        for (let j = 0; j < seg; j++) {
          const a = (j / (seg - 1)) * Math.PI - Math.PI / 2;   // half-cylinder: a sheet, not a tube
          pos.push(Math.cos(a) * w * 0.5 * profile, u, Math.sin(a) * t * 0.5 * profile);
        }
      }
      for (let i = 0; i < rings - 1; i++) {
        for (let j = 0; j < seg - 1; j++) {
          const a = i * seg + j, b = i * seg + j + 1, cc = (i + 1) * seg + j, d = (i + 1) * seg + j + 1;
          idx.push(a, cc, d, a, d, b);
        }
      }
      const g = new THREE.BufferGeometry();
      g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
      g.setIndex(idx);
      g.computeVertexNormals();
      const mesh = new THREE.Mesh(g, mat);
      mesh.name = `fascia:${s.id}${side === null ? '' : ':' + side}`;
      mesh.userData.fascia = s.id;
      mesh.visible = true;
      sheaths.push({ mesh, origin: s.from, insert: s.to, side, id: s.id, z: s.z });
    }
  }
  return { parts: sheaths, mat };
}

// Pose every belly between the two joints it spans, in the mech's own root space.
// The joints come from the same solve the bones use, so a muscle cannot be on a
// bone that is not where the body thinks it is. The belly's own geometry already
// carries its tendons and its heads' fan; the pose only hangs origin on joint
// and insertion on joint and stretches — like bone_to does for a long bone.
export function pose_muscle_layer(layer, joints, { root_x, VIS, depth }) {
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
    const dx = B.x - A.x, dy = B.y - A.y;
    const len = Math.hypot(dx, dy);
    if (len < 1e-4) { p.mesh.visible = false; continue; }
    // Torso bellies belong on the ribcage, not out in the arm plane: an entry with
    // its own z sits exactly there, on both sides. Limb muscles have no z of their
    // own and follow the limb's depth, mirrored per side.
    //
    // THE Z IS A BODY UNIT, LIKE THE GIRTH IT SITS BESIDE. The library says a
    // pectoralis hangs 0.115 off the sternum line, and the ribcage the skeleton
    // builds is 0.23 deep at the chest — so a z handed to the renderer raw put
    // the whole trunk sheet INSIDE the ribcage volume, and the front of the body
    // read bare. Scale it like every other body-unit number in this layer.
    let z = p.m.z != null
      ? p.m.z * VIS
      : (p.side === null ? 0 : (p.side ? depth : -depth));
    p.mesh.position.set((A.x - root_x) * VIS, A.y * VIS, z);
    p.mesh.quaternion.setFromUnitVectors(UP, new THREE.Vector3(dx, dy, 0).normalize());
    p.mesh.scale.set(1, len * VIS, 1);
    p.mesh.visible = true;
  }
  // the fascia sheaths ride the same solve: a sleeve over each limb
  // compartment, hung joint to joint at the limb's own depth — and a flat
  // sheet at the body-unit depth its entry names, the thoracolumbar on the
  // back of the trunk, the plantar under the foot
  for (const s of layer.sheaths ? layer.sheaths.parts : []) {
    const A = at(s.origin, s.side), B = at(s.insert, s.side);
    if (!A || !B) { s.mesh.visible = false; continue; }
    const dx = B.x - A.x, dy = B.y - A.y;
    const len = Math.hypot(dx, dy);
    if (len < 1e-4) { s.mesh.visible = false; continue; }
    const z = s.z != null ? s.z * VIS : (s.side ? depth : -depth);
    s.mesh.position.set((A.x - root_x) * VIS, A.y * VIS, z);
    s.mesh.quaternion.setFromUnitVectors(UP, new THREE.Vector3(dx, dy, 0).normalize());
    s.mesh.scale.set(1, len * VIS, 1);
    s.mesh.visible = true;
  }
}
