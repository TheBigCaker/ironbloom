// LATERALITY, ONE OWNER.
//
// The body faces +X, so left and right are ±Z. A sided belly is mirrored about the
// midline by one number, its `offset` in metres of the sim body: the part table and
// the renderer's muscle overlay both read it here, so the left and right of a
// muscle cannot be the same body built twice, and there is no second unit to
// convert and no second place a lateral position is decided.
//
// A sided belly that states no offset sits on its region's plane:
//   * the limbs and girdles: LIMB_PLANE, the near/far bed the overlay draws a limb
//     in (DEPTH / VIS_DRAW), so the table and the drawing agree;
//   * head, neck and trunk: AXIAL_PLANE, taken off the drawn chassis rather than
//     chosen. Over the reference skeleton's own axial vertices the median |z| is
//     0.033 m in the head, 0.026 in the neck and 0.059 in the trunk, and the 90th
//     percentile is 0.060, 0.053 and 0.157 (the ribs flare wide). The constants sit
//     between those: on the bone, inside the skin, not on the midline.
//     tools/axial-measure.mjs prints the measurement and the test
//     'the axial plane sits inside the drawn skeleton' holds the constants to it.
import { DEPTH, VIS_DRAW } from '../endoframe.js';

export const LIMB_PLANE = DEPTH / VIS_DRAW;   // 0.119 m: the drawn near/far limb beds
export const AXIAL_PLANE = { head: 0.052, neck: 0.042, trunk: 0.058 };

export function belly_offset(lib) {
  if (!lib.side) return 0;
  return lib.offset ?? AXIAL_PLANE[lib.region] ?? LIMB_PLANE;
}
