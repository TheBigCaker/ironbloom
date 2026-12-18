// The seven region files that complete the muscle library.
//
// Each one exports MUSCLES (every named belly the base library still carried as a
// group, plus the ones it never named) and REPLACES (the group ids the merge must
// delete so no belly is counted twice). Order is anatomical, head to foot.
import * as head from './head.js';
import * as neck from './neck.js';
import * as trunk from './trunk.js';
import * as shoulder_arm from './shoulder_arm.js';
import * as forearm_hand from './forearm_hand.js';
import * as hip_thigh from './hip_thigh.js';
import * as shin_foot from './shin_foot.js';

export const SETS = [head, neck, trunk, shoulder_arm, forearm_hand, hip_thigh, shin_foot];
