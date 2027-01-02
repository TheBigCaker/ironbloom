// physique.js â€” THE FIGHTER'S BODY, BUILT AS MATTER.
//
// THE TRUNK IS ONE BODY. Pelvis, lumbar column, thorax and skull ride as a
// single composite â€” the physics never bends the column (the pose does, as
// it always has); what the physics owns is the trunk's MASS: 0.568 of the
// body by the anatomy's own shares, its centre of mass 0.19 above the hip
// line, its inertia the trunk's real second moment about that line. Every
// limb hangs from it as matter hangs from matter:
//
//   root (the trunk composite)
//   â”œâ”€ thigh â”€â”€ shank â”€â”€ foot        (Ã—2, the legs)
//   â””â”€ upper arm â”€â”€ forearm â”€â”€ hand  (Ã—2, the arms)
//
// Each segment's mass is its anthropometric share of the body's mass
// (dynamics.js's MASS_SHARE). The joints are hinges with the bones' own
// limits. The driven channels â€” pad, keyboard, brains â€” speak to the
// muscles; the muscles load the joints; the physics answers with the angles
// the masses take. Gravity is WORLD.gravity on every segment; the old
// servo chains' hardcoded per-joint gravity scales (-8Â·cos, -3Â·sin â€¦) are
// gone, replaced by the real mÂ·gÂ·r moments (documented old â†’ new).
//
// THE HIP'S HOLD IS THE STANDING BODY'S SECRET. The hip muscles' targets
// are written in the world's own frame â€” hold the thigh vertical, whatever
// the trunk's pitch â€” so the trunk that pitches is brought back by the
// thighs' reaction against the planted feet. That co-contraction is the
// real mechanism a standing body stands by, and it is why a body whose
// legs are gone cannot stand.

import { Dynamics, Segment, MASS_SHARE, SOLE_SLIP_BAND } from './dynamics.js';
import { WORLD, WEAPONS, UNARMED, CUTS } from './config.js';
import { ANCHORS } from './anchor.js';

const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);
const lerp = (a, b, t) => a + (b - a) * t;
const V = (x, y) => ({ x, y });

// the muscle's torque cap, in the solver's own units: a healthy muscle
// delivers far more than the PD ever asks â€” the cap is what a ruined limb
// meets (the weakness is the gain's fall, the cap is the wall behind it).
const MUSCLE_TORQUE = {
  shoulder: 300, elbow: 160, wrist: 60,
  hip: 900, knee: 900,
  // THE ANKLE'S CAP IS THE COP'S OWN MOMENT, NOT THE MUSCLE'S FANTASY.
  // The old 520 let the ankle servo ask the leg chain for 5x what the
  // sole's COP can anchor (a flat sole's COP shifts ~half a foot length,
  // 0.105 m, along the floor - at the body's weight that is ~104 N*m of
  // ground moment, and the load's own moment about the ankle the servo
  // must hold is the same 104-200). Measured through the pelvis fold:
  // with the ankle muscles muted the walk's fold vanished outright (the
  // root stayed within +/-0.06 rad for its whole first second; every
  // other group's ablation left the fold standing) - the ankles were the
  // fold's pump, the servo's over-cap chasing tilts the sole cannot
  // deliver and pumping the excess up the knee and hip chain into the
  // pelvis. A bisect on the cap: 520 folded to 1.64 rad by 1.5 s, 300
  // held both bodies within 0.55 rad to 1.5 s (120 softened the strut
  // and the fold returned at 1.57). 300 is the measured ceiling that
  // keeps the sole's hold and stops the pump. (old->new: the ankle's
  // muscle cap 520 -> 300, the COP's anchored share.)
  ankle: 300,
  spine: 700, neck: 150,   // the erector spinae hold the chest over the pelvis
};

// the muscle's own stiffness, torque per radian of its joint's error â€” the
// statics each joint must actually carry, priced in the body's own units
// (the hip holds the trunk against gravity's topple; the ankle carries the
// body's moment over its own small lever; the wrist carries a hand). New
// constants, documented: the old kinematic chassis never carried load, so
// it had no number for this.
const KP = {
  hip: 5000, knee: 3600, ankle: 2200,
  shoulder: 350, elbow: 150, wrist: 15,
  spine: 5000, neck: 800,  // the trunk's pitch is held at the lumbar hinge
};

// the balance strategies' own gains. The hip's strategy rides the trunk's
// lean into the hip's target (radians of thigh correction per radian of
// lean â€” 1.0 keeps the thigh vertical in the world, so the correction's
// pair torque rights the trunk through the planted chain); the ankle's
// strategy rides the COM's line over the support (radians of
// plantarflexion per metre of COM lead â€” the CoP chases the COM). New
// constants, documented: the standing body is an inverted pendulum and the
// old chassis never had to hold one.
export const PHYS_GAINS = {
  lean: 0.0, cop: 6, copDamp: 1.0, pitchDamp: 0, hipK: 1.0, push: 0.0, spineUp: 1.0, copHip: 1500, gaitLean: 0.12,
  // THE PUSH-OFF, TUNED ON. The calf's late-stance fire was built with
  // its gain at 0.0 - the sole-rock walk never needed it (the blind
  // ankle's passive heel rise did the roll). The flat-sole mesh holds
  // the sole flat until the roll release, and measured the stride's
  // travel fell short of the passage's own plan every cycle - the COM
  // advanced ~0.08 m of the plan's 0.10, the deficit accumulated, and
  // the lift's window closed on stride four. The calf's own fire is
  // the designed push whose moment pitches the trunk FORWARD and whose
  // ground reaction runs up ahead of the COM (kept at 0.0: tested 0.2 with the roll release and the walk ran past its own catch; revisit after the mesh settles).
  // THE STANCE CONTROLLER's gains (new with the controller; nothing moved):
  // kx/kv own the COM's passage through the COP (rad of ankle trim per metre
  // and per m/s of passage error), kp/kw own the pelvis's pitch through the
  // stance hip's commanded offset (dimensionless rad of target per rad and
  // per rad/s of pitch error, divided by the hip's own kp), kc/kvh are the
  // hip strategy's own share (Nm per metre and per m/s of the COM's passage
  // error, also divided by the hip's kp), vdes is the pace a full drive
  // asks the passage to hold (m/s).
  stance: { kx: 8, kv: 0.4, kp: 600, kw: 600, kc: 800, kvh: 80, vdes: 0.3,
    // THE COP TRIM'S BIAS (new with the trim; nothing moved): the flat-sole
    // ankle hold took the sole's heel-toe rock - the base walk's own
    // balance channel - away, and the trim path carries its replacement.
    // copBias is the stride's own static ankle torque in N*m (mirroring
    // with facing, applied as -facing*copBias/KP.ankle radians of the
    // planted ankle's target); copKI is the trim follower's integral
    // gain, N*m per (rad*s) of the trunk's lean.
    copBias: 175, copKI: 800 },
};

// the joint limits, in each joint's own relative angle. The hinges measured
// from the standing rest; the hip, the knee and the ankle are handed hinges
// whose limits mirror with the facing (a knee bends heel-back, whichever way
// the body faces). The hip's flexion (2.2 rad, the thigh to the chest) and
// extension (0.5 rad) and the knee's flexion (2.4 rad) are the bones' own
// ranges: the old symmetric 0.9 rad hip (51.6 deg either way) and 1.1 rad
// knee could not fold a supine body's leg under its pelvis at all - the
// foot could not reach the floor beside the hip - so no rise from the floor
// was geometrically possible. (old->new: LIM.hipSwing 0.9 symmetric, kneeFlex
// 1.1 -> hipFlex 2.2 / hipExt 0.5, kneeFlex 2.4, mirrored with the facing.)
// BODY.hip_swing stays the drive's range inside the hip's.
// THE TRUNK'S FRAME, in the old trunk rod's coordinates (local +x runs up
// from the hip line's âˆ’0.19 to the skull's +0.665). The three trunk rods and
// every anchor conversion derive from this one table.
const TRUNK = { hip: -0.19, abdLo: -0.45, abdHi: 0.06, thxLo: 0.06, thxHi: 0.40, headTop: 0.665, shoulder: 0.25 };

const LIM = {
  shoulderSpread: 2.6,
  elbow: [0, 2.4],
  wrist: [-1.3, 1.3],
  hipFlex: 2.2,
  hipExt: 0.5,
  kneeFlex: 2.4,
  ankleSwing: 0.7,
};

export class Physique {
  constructor(fighter, world = null) {
    this.f = fighter;
    const b = fighter.body;
    const M = b.mass;
    const facing = fighter.facing;
    this.facing = facing;
    // A MATCH SHARES ONE WORLD. Two bodies in a ring meet as matter: the match
    // builds one Dynamics and hands it to both physiques, so the cross-body
    // contacts and the grips live in the same solve. A fighter built alone
    // (tests, the target range) owns its own world and steps it.
    this.dyn = world || new Dynamics({ gravity: WORLD.gravity });
    this.shared = !!world;

    // THE BODY'S OWN MASS, NOT THE WORLD'S. The dyn is SHARED between
    // both fighters (the cross-body contacts and the grips live in one
    // solve), so a mass sum over dyn.segments counts the OTHER body too:
    // the fighter built first captured half the world's mass, the fighter
    // built second the whole - measured (apollo v apollo): the +x body's
    // bodyMass read 66.0 with its own segments honestly totaling 66.0,
    // the -x body's read 132.0 (both bodies in the shared dyn) - every
    // controller prior sized by the read (the sole floors, the friction
    // cone's massRatio, the pitch caps) ran at half weight on one body
    // and full on the other, purely by build order. The builder records
    // its own segments; the body's mass is its own.
    // (old->new: bodyMass = the shared dyn's whole segment list -> the
    // physique's own recorded segments.)
    const ownSegs = [];
    const seg = (share, len, extra = {}) => {
      const s2 = this.dyn.add(new Segment({ mass: share * M, length: len, ...extra }));
      ownSegs.push(s2);
      return s2;
    };

    // THE PLACEMENT IS EXACT FK: every child's centre of mass is placed from
    // its parent's own anchor point, so the constraints wake with zero
    // position error â€” a body does not begin its life being yanked together.
    const place = (parent, pLocal, child, cLocal, worldAngle) => {
      const a = parent.point(pLocal.x, pLocal.y);
      const c = Math.cos(worldAngle), s2 = Math.sin(worldAngle);
      child.x = a.x - (cLocal.x * c - cLocal.y * s2);
      child.y = a.y - (cLocal.x * s2 + cLocal.y * c);
      child.a = worldAngle;
    };

    const hipY = b.hip_h;
    const HANG = -Math.PI / 2, STAND = Math.PI / 2;

    // ---------- the trunk: the spine is a chain -----------------------------
    // THE TRUNK IS THREE RODS ON TWO HINGES, not one rod: the abdomen (the
    // pelvis and the lumbar column), the thorax (the chest, the shoulders and
    // the thoracic column), and the head on its neck. A one-rod trunk had no
    // joint its push-pitch could load and no muscle to hold its chest up â€”
    // every stance push bought a backward somersault. The spine's hinges are
    // where the trunk's pitch now lives: the erector PDs hold the chest over
    // the pelvis, the tissue's own curl (the roll's tuck) bends them, and the
    // walk's lean is the lumbar's forward pitch. rod local +x runs UP each
    // rod; the abdomen's frame keeps the old trunk's coordinates (hips at
    // âˆ’0.19 along the old rod, so the legs and the landing bookkeeping keep
    // their anchors).
    const hipDrop = -TRUNK.hip, shoulderUp = TRUNK.shoulder, crown = TRUNK.headTop - 0.19 - 0.065;
    const ABD_HI = TRUNK.abdHi, THX_LO = TRUNK.thxLo, THX_HI = TRUNK.thxHi, THX_MID = (THX_LO + THX_HI) / 2,
      ABD_MID = (TRUNK.abdLo + ABD_HI) / 2, HEAD_MID = (THX_HI + TRUNK.headTop) / 2;
    this.root = seg(MASS_SHARE.pelvis + MASS_SHARE.abdomen, ABD_HI - TRUNK.abdLo,
      { x: fighter.x, y: hipY + hipDrop + ABD_MID, angle: STAND });
    // the abdomen's second moment about its own centre: the pelvis's disc and
    // the lumbar column's rod, at their distances along the old trunk frame
    this.root.I = M * (
      MASS_SHARE.pelvis * (Math.pow(TRUNK.hip - ABD_MID, 2) + 0.14 * 0.14 / 12)
      + MASS_SHARE.abdomen * (Math.pow((TRUNK.hip + ABD_HI) / 2 - ABD_MID, 2) + Math.pow(ABD_HI - TRUNK.hip, 2) / 12)
    );
    this.thorax = seg(MASS_SHARE.thorax, THX_HI - THX_LO,
      { x: fighter.x, y: hipY + hipDrop + THX_MID, angle: STAND });
    this.thorax.I = M * MASS_SHARE.thorax * ((THX_HI - THX_LO) * (THX_HI - THX_LO) / 12 + 0.09 * 0.09 / 12 * 2);
    this.head = seg(MASS_SHARE.head, TRUNK.headTop - THX_HI,
      { x: fighter.x, y: hipY + hipDrop + HEAD_MID, angle: STAND });

    // ---------- the spine's hinges -----------------------------------------
    // the lumbar hinge (the abdomenâ†’thorax boundary) and the cervical (the
    // thoraxâ†’neck): the trunk's pitch lives here now
    this.lumbar = this.dyn.joint({
      parent: this.root, child: this.thorax,
      pLocal: { x: ABD_HI - ABD_MID, y: 0 },
      cLocal: { x: -(THX_HI - THX_LO) / 2, y: 0 },
      // THE LUMBAR'S RANGE IS THE SPINE'S OWN. The old hinge allowed 0.55 of
      // flexion and 0.20 of extension - a fifth of what a real lumbar
      // extends - and the extension side is the one the balance reads: the
      // chest's counter-lean is the trunk's own COM recovery (the erector's
      // reaction leans the chest back, the trunk's mass moves over the
      // sole, the column's moment about its own edge reverses), and it was
      // capped a fifth short exactly when the fold needed it - measured,
      // jupiter's fold ran to -1.48 with the chest pinned at its 0.20
      // counter-lean, the servo's target 1.5 rad past the hinge. A real
      // lumbar flexes ~0.9 rad and extends ~0.35. (old->new: the lumbar's
      // hinge -0.55/+0.20 -> -0.90/+0.35.)
      min: -0.90, max: 0.35,
    });
    this.cervical = this.dyn.joint({
      parent: this.thorax, child: this.head,
      pLocal: { x: THX_HI - THX_MID, y: 0 },
      cLocal: { x: -(TRUNK.headTop - THX_HI) / 2, y: 0 },
      min: -0.5, max: 0.3,
    });

    // ---------- the arms ----------------------------------------------------
    this.arms = [0, 1].map((i) => {
      const up = seg(MASS_SHARE.upper_arm, 0.34, {});
      const fore = seg(MASS_SHARE.forearm, 0.30, {});
      const hand = seg(MASS_SHARE.hand, 0.14, {});
      place(this.thorax, { x: shoulderUp - THX_MID, y: (i ? 0.03 : -0.03) * facing }, up, { x: -0.17, y: 0 }, HANG);
      place(up, { x: 0.17, y: 0 }, fore, { x: -0.15, y: 0 }, HANG);
      place(fore, { x: 0.15, y: 0 }, hand, { x: -0.07, y: 0 }, HANG);
      return { up, fore, hand };
    });

    // ---------- the legs ----------------------------------------------------
    const ankleH = b.hip_h - b.thigh - b.shin;   // the ankle's own height above the sole
    this.ankleH = ankleH;                        // read back by the descent's IK and the plant's state gate
    this.legs = [0, 1].map((i) => {
      const side = i === 0 ? -1 : 1;
      const thigh = seg(MASS_SHARE.thigh, b.thigh, {});
      const shank = seg(MASS_SHARE.shank, b.shin, {});
      const foot = seg(MASS_SHARE.foot, b.foot_len, {});
      place(this.root, { x: TRUNK.hip - ABD_MID, y: side * 0.07 }, thigh, { x: -b.thigh / 2, y: 0 }, HANG);
      place(thigh, { x: b.thigh / 2, y: 0 }, shank, { x: -b.shin / 2, y: 0 }, HANG);
      // THE ANKLE STANDS OVER THE SOLE'S CENTER, a hair behind it - the natural
      // foot: the old anchor hung the ankle a fifth of the sole from its heel,
      // so the spawn put the body's whole mass 0.07 m from its support's edge
      // and the first second of every bout was the catch of a fall the pose
      // itself had made (old->new: the foot's anchor -foot_len/2+0.05 ->
      // -0.02, the ankle over the sole's center).
      place(shank, { x: b.shin / 2, y: 0 }, foot, { x: -0.02, y: 0 }, facing > 0 ? 0 : -Math.PI);
      // THE SOLE'S ROCKER INERTIA. The foot's rod inertia would make every
      // sole impulse spin it violently (a point impulse against a 0.006
      // inertia kicks the rod a radian per substep); the rocker that meets
      // the floor carries the leg's inertia through the ankle's stiff
      // tendons. Documented solver adaptation.
      foot.I = 0.09 * (b.mass / 78);
      return { thigh, shank, foot, side };
    });

    // ---------- the joints, with the bones' own limits ----------------------
    const J = (spec) => this.dyn.joint(spec);
    const half = (s) => s.len / 2;
    this.hip = [0, 1].map((i) => J({
      parent: this.root, child: this.legs[i].thigh,
      pLocal: { x: TRUNK.hip - ABD_MID, y: this.legs[i].side * 0.07 },
      cLocal: { x: -half(this.legs[i].thigh), y: 0 },
      min: facing > 0 ? -Math.PI - LIM.hipExt : -Math.PI - LIM.hipFlex,
      max: facing > 0 ? -Math.PI + LIM.hipFlex : -Math.PI + LIM.hipExt,
    }));
    this.knee = [0, 1].map((i) => J({
      parent: this.legs[i].thigh, child: this.legs[i].shank, cLocal: { x: -half(this.legs[i].shank), y: 0 },
      min: facing > 0 ? -LIM.kneeFlex : 0, max: facing > 0 ? 0 : LIM.kneeFlex,
    }));
    this.ankle = [0, 1].map((i) => J({
      parent: this.legs[i].shank, child: this.legs[i].foot,
      cLocal: { x: -0.02, y: 0 },
      min: facing * Math.PI / 2 - LIM.ankleSwing, max: facing * Math.PI / 2 + LIM.ankleSwing,
    }));
    const shLim = { min: -Math.PI - LIM.shoulderSpread, max: -Math.PI + LIM.shoulderSpread };
    this.shoulder = [0, 1].map((i) => J({
      parent: this.thorax, child: this.arms[i].up,
      pLocal: { x: shoulderUp - THX_MID, y: (i ? 0.03 : -0.03) * facing },
      cLocal: { x: -half(this.arms[i].up), y: 0 }, ...shLim,
    }));
    this.elbow = [0, 1].map((i) => J({
      parent: this.arms[i].up, child: this.arms[i].fore, cLocal: { x: -half(this.arms[i].fore), y: 0 },
      min: LIM.elbow[0], max: LIM.elbow[1],
    }));
    this.wrist = [0, 1].map((i) => J({
      parent: this.arms[i].fore, child: this.arms[i].hand, cLocal: { x: -half(this.arms[i].hand), y: 0 },
      min: LIM.wrist[0], max: LIM.wrist[1],
    }));

    // ---------- the floor contacts -----------------------------------------
    // the soles: heel and toe of each foot, active only while the foot is
    // planted (the stance bookkeeping toggles them)
    const bodyMass = ownSegs.reduce((m, s) => m + s.m, 0);
    this.bodyMass = bodyMass;
    // THE SOLE'S LOAD, READ HONESTLY. The dig impulses under-read a
    // chained limb's true load 3-13x (the press arrives late through the
    // joint chain and the constraint passes redistribute it) â€” measured,
    // a STANDING body's four sole corners read 60 N under a 1060 N body
    // while standing stably: the physics carries the weight, the
    // bookkeeping doesn't see it. Every controller that sizes an
    // authority by "the sole's measured load" therefore reads
    // max(the settled dig read, the body's weight's share the sole owes
    // by the support's arithmetic): a full share in single support, 0.55
    // in double (the bookkeeping's own load-shift constant). The read is
    // the physics' own prior with the dig's refinement on top.
    this.soleLoad = (i) => {
      const other = this.f.feet[1 - i].planted;
      const share = other ? 0.55 : 1;
      return Math.max(
        (this.soles[i][0].loadLP || 0) + (this.soles[i][1].loadLP || 0),
        9.81 * bodyMass * share);
    };
    // THE SOLE'S RIDE HEIGHT FLIPS WITH THE FOOT'S SPAWN FLIP. The foot rod
    // spawns at angle 0 on an +x-facing body and at -pi on a -x-facing one
    // (the toe has to point at the foe), and a rod flipped by pi maps local
    // +y to world -y: corners placed at ly = -ankleH rode 2*ankleH ABOVE the
    // plane on every -x body â€” measured at the bell, jupiter's toe corner
    // hung 0.156 m off the floor (heel 0.007), the body stood on one heel
    // point, and the first second of every bout was its fall. (new: ly
    // carries the facing, so both corners wake flat on the plane on both
    // sides; old->new: ly -ankleH -> -ankleH*facing.)
    this.soles = [0, 1].map((i) => [
      this.dyn.contactFloor({ seg: this.legs[i].foot, lx: -b.foot_len / 2 + 0.03, ly: -ankleH * facing, mu: WORLD.floor_friction, massRatio: bodyMass / this.legs[i].foot.m }),
      this.dyn.contactFloor({ seg: this.legs[i].foot, lx: b.foot_len / 2 - 0.02, ly: -ankleH * facing, mu: WORLD.floor_friction, massRatio: bodyMass / this.legs[i].foot.m }),
    ]);
    // THE SOLE'S CONE IS THE PAIR'S, NOT TWO INDEPENDENT CORNERS. The
    // heel and the toe of one sole share the friction budget a moment
    // transfer moves between them: as the COM crosses the planted sole
    // the loading corner's cone grows while the unloading corner's decays
    // toward zero, and the boundary's own moment step drives BOTH
    // corners' tangential motion - measured through every stride, the
    // unloading corner's cone starved exactly at the boundary step and
    // the sole's slide fired on the transfer, which is the skate the
    // gait's throttle then read as an overspend that was never the
    // walk's. Coupled, the pair's budget is the Coulomb cone of the sole
    // as one pad: each corner may spend up to mu*max(ownN, mateN), which
    // is always within mu*(N_heel + N_toe) - the sole's own total cone -
    // and the boundary's transfer borrows from the loading corner's spare
    // instead of sliding.
    for (let i = 0; i < 2; i++) {
      this.soles[i][0].mate = this.soles[i][1];
      this.soles[i][1].mate = this.soles[i][0];
    }
    // the trunk's landing points: the pelvis's underside, the chest's front
    // and back faces, the skull's crown. An upright body keeps them all off
    // the plane; a body that tips or falls finds its support on whatever
    // touches. They wake with the down state or a tipped trunk: THE DOWNED
    // BODY LIES ON THESE.
    // THE SOLE'S TWO CORNERS STAND ALONE. The face coupling (the whole sole
    // sharing the deeper corner's load) made the sole a rigid flat pad â€” and
    // a rigid pad cannot shift its pressure: the COP, the one mechanism a
    // stance body balances with, never existed, and every drift of the COM
    // over the sole was an unstoppled fall. Independent corners let the load
    // roll under the body's own weight: the corner the COM passes over digs
    // deeper and carries more, the heel's and toe's normal corrections pull
    // at their own levers, and the balance torque is emergent. Each corner
    // grips within its own load's cone.

    this.landing = [
      // THE TRUNK LANDS ON ITS CRESTS, not on flat iron. The old array
      // pinned the pelvis by two underside corners and the chest by two
      // face corners - a fallen trunk ironed flat by its own floor
      // contacts, every honest roll forbidden geometrically (measured:
      // the wedge held against the servos' window edges, a sustained roll,
      // and a chest sled alike). A body rolls over the glute's crest and
      // the barrel of its chest: one crest contact per member, the pelvis
      // and the chest PIVOT over them instead of pinning under them.
      this.dyn.contactFloor({ seg: this.root, lx: (TRUNK.abdLo + 0.06 + TRUNK.hip - 0.10) / 2 - ABD_MID, ly: 0, mu: 0.7, sled: true, crest: true }),
      this.dyn.contactFloor({ seg: this.thorax, lx: 0.05, ly: 0, mu: 0.7, sled: true, crest: false }),
      this.dyn.contactFloor({ seg: this.head, lx: (TRUNK.headTop - HEAD_MID) - 0.02, ly: 0.02, mu: 0.7, sled: true, crest: false }),
      // THE HANDS. A limb's own contact, like the sole: the prone body's
      // push-up is the get-up's engine and the hand is what presses. They
      // wake with the same downed/tipped rule as the trunk's landings.
      this.dyn.contactFloor({ seg: this.arms[0].hand, lx: this.arms[0].hand.len / 2, ly: 0, mu: 0.7 }),
      this.dyn.contactFloor({ seg: this.arms[1].hand, lx: this.arms[1].hand.len / 2, ly: 0, mu: 0.7 }),
      // THE LIMBS' OWN LANDINGS. A wrapped heap rested on contacts it did
      // not have: the thighs, shanks, upper arms and forearms had no floor
      // points, so a body folded under itself carried its weight on
      // nothing - the registered points stayed above the plane (measured,
      // every trunk landing inactive through whole bouts of rolling) and
      // the heap rolled on until a registered point happened to catch.
      // A real body lies on everything it lies on; the middle of each
      // member is the point that carries it.
      this.dyn.contactFloor({ seg: this.legs[0].thigh, lx: 0, ly: 0, mu: 0.7, sled: true, ghost: true }),
      this.dyn.contactFloor({ seg: this.legs[1].thigh, lx: 0, ly: 0, mu: 0.7, sled: true, ghost: true }),
      this.dyn.contactFloor({ seg: this.legs[0].shank, lx: 0, ly: 0, mu: 0.7, sled: true, ghost: true }),
      this.dyn.contactFloor({ seg: this.legs[1].shank, lx: 0, ly: 0, mu: 0.7, sled: true, ghost: true }),
      this.dyn.contactFloor({ seg: this.arms[0].up, lx: 0, ly: 0, mu: 0.7, sled: true, ghost: true }),
      this.dyn.contactFloor({ seg: this.arms[1].up, lx: 0, ly: 0, mu: 0.7, sled: true, ghost: true }),
      this.dyn.contactFloor({ seg: this.arms[0].fore, lx: 0, ly: 0, mu: 0.7, sled: true, ghost: true }),
      this.dyn.contactFloor({ seg: this.arms[1].fore, lx: 0, ly: 0, mu: 0.7, sled: true, ghost: true }),
    ];
    for (const c of this.landing) c.enabled = false;

    // THE BODY'S OWN SEGMENTS, for the tone's per-segment gate (see the
    // dyn's step): an unconscious body's tissue damps what spins it.
    this.allSegs = [this.root, this.thorax, this.head,
      ...this.legs.flatMap(l => [l.thigh, l.shank, l.foot]),
      ...this.arms.flatMap(a => [a.up, a.fore, a.hand])];
    for (const s of this.allSegs) s.tone = false;
    for (const s of this.allSegs) s.body = this;

    // ---------- the muscles -------------------------------------------------
    // a PD on the joint: torque = KPÂ·(target âˆ’ Ï†) âˆ’ KDÂ·Ï‰_rel, with
    // KD = 1.2Â·âˆš(KPÂ·I_eff) â€” under-damped (Î¶ â‰ˆ 0.6), the settle shape the
    // pendulum comment chose. The weakness channel scales the gain as the
    // square it always was (the old rateÂ² multiplied effÂ²).
    this.hipM = [null, null];   // the hip muscles' own handles (the rise's saturation read)
    const pd = (joint, KP0, cap, relTarget, relVel, extra = null) => {
      const Ieff = joint.child.I + joint.child.m * (joint.child.len * joint.child.len) / 4;
      // a dynamic gain (the arm's weakness-scaled stiffness is a fn) passes
      // its damping through as a fn too, so the two stay in step
      const kd = typeof KP0 === 'function'
        ? () => 1.2 * Math.sqrt(KP0() * Ieff)
        : 1.2 * Math.sqrt(KP0 * Ieff);
      return this.dyn.muscle(joint, {
        kp: KP0, kd, cap,
        target: relTarget,
        extra: extra ? () => extra() : null,
      });
    };
    const relW = (j) => j.child.w - j.parent.w;
    const f = this.f;

    for (let i = 0; i < 2; i++) {
      const act = (id) => (f.tissue.muscles[id][i] ? f.tissue.muscles[id][i].activation : 1);
      const armEff = () => (f.tissue.arm_eff ? f.tissue.arm_eff(i) : 1);
      const weak = (base, kp) => () => {
        const e = armEff();
        const b = typeof base === 'function' ? base() : base;
        const a = 0.5 + 0.5 * b;
        return kp * a * a * e * e;   // the old rateÂ² shape: effÂ² and activationÂ²
      };
      // the legs: the hip's target holds the THIGH-TO-TRUNK angle â€” the
      // thigh is held vertical by the planted chain (sole â†’ ankle â†’ knee,
      // each PD-held), and the trunk is thereby held level by the hips'
      // co-contraction against it: that is the standing body's mechanism
      const legEff = () => (f.tissue.tendon_eff && f.tissue.joint_eff)
        ? (f.tissue.tendon_eff(i) * 0.5 + f.tissue.joint_eff(i) * 0.5) : 1;
      // THE SWING LEG IS A LIGHT LIMB ON A GENTLE SERVO; the stance leg is a
      // force task. A swing driven at stance stiffness (900 Nm on an 8 kg
      // limb) reacted through the pelvis into the planted sole at ~1000 N â€”
      // three times the single-support friction cone â€” and every stride
      // skated its own stance foot out from under the body. The swing's
      // gains drop to a fraction, and the stance cap halves when the other
      // foot is in the air (the cone there is half the weight).
      const swing = () => f.feet[i].planted ? 1 : 0.06;
      // THE DESCENT'S THIGH RETURNS TO THE STANCE'S OWN STRENGTH. The
      // swing's 1/16 gain is for the sweep's flight; the descent is a
      // delivery: measured, the footfall landed 0.09-0.2 m short of the
      // capture's ask every catch with the 1/16 thigh (the knee's own
      // descent already returned to 0.5 for the same reason), the fresh
      // support opened with the COM already ~0.19 m past the sole's
      // centre - past the COP's own ~0.105 m reach - and every stride
      // began unbrakeable. The descent's thigh rides a quarter of stance
      // stiffness through the second half of its own swing, the same
      // share the airborne ankle's fix chose, and the swing's first half
      // keeps the gentle servo.
      // (old->new: the swing hip's gain constant 0.06 -> 0.25 through the
      // descent, sSw > 0.5.)
      const swingGain = () => f.feet[i].planted ? 1
        : ((this.swS && this.swS[i] > 0.5) ? 0.25 : 0.06);
      const bothDown = () => f.feet[0].planted && f.feet[1].planted ? 1 : 0.5;
      // THE HIP STRATEGY, AS A DAMPER: a stride's swing reaction is a torque
      // on a pelvis whose only other anchor is one sole, and the COP's lever
      // (a foot's half-length) cannot buy back what the swing borrows. The
      // planted hip spends a slice of its own torque damping the pelvis's
      // pitch rate â€” the torque's pair goes into the thigh, down the column,
      // into the ground â€” which is the hip strategy a real walker uses.
      // THE STANCE HIP SWEEPS ITS THIGH (the travel's mechanism) while the
      // trunk's pitch is held in the world by the lumbar; the planted hip
      // also spends a slice of its torque damping the pelvis's pitch rate
      // (the hip strategy's damper).
      // THE RISE'S LEG IS A DELIVERY LEG. The swing's gentle gains are for a
      // flight phase a walk paces; the rise's leg plants under the body and
      // vaults - the stance's own strength, on the march's own world target.
      // The march was dead code (riseTWorld written, never read): the old
      // target read hipT alone, and the rise's plan never reached a servo -
      // measured, a body at pitch 1.15 sat at rooty 0.09 with 0 N on the
      // hands and the soles for a 5 s window and never moved.
      // (old->new: the rise's hip target absent -> the march's world target
      // riseTWorld - root.a, the gain swingGain() -> 1 while the rise runs,
      // the cap bothDown() -> 1 while the rise runs.)
      this.hipM[i] = pd(this.hip[i],
        () => KP.hip * PHYS_GAINS.hipK * legEff() * legEff() * (this.rising ? 1 : swingGain()),
        () => {
          if (!this.rising) return MUSCLE_TORQUE.hip * (f.feet[i].planted ? 1 : bothDown());
          // THE PLANTED HIP KEEPS ITS FULL STRENGTH THROUGH THE STRIDE. The
          // shared bothDown gate ran the stance hip at half muscle while its
          // own foot was the only anchor left - and the swing's reaction (the
          // sweep's pair on the pelvis, measured 540 N*m against the stance
          // hip's 450 cap) pumped the pelvis's pitch past every damper's
          // authority: jupiter folded root -0.02 -> -1.5 inside its first
          // second of walking and the gait's own upright gate then locked the
          // stride out for good. A planted leg is the body's one ground anchor;
          // it carries the whole muscle. (old->new: the hip's cap bothDown() ->
          // planted ? 1 : bothDown().)
          // THE WINDOW'S LEGS FOLLOW, THEY DON'T DRIVE. On a freed crest a
          // full-strength hip servo whose error saturates at the park's edge
          // is a 900 N*m motor pointed at the rock (measured, the barrel-roll
          // rode it at w 44). Deep in the heap the legs hold at a hold's
          // strength - the crunch alone drives the rock, the governor holds
          // its pace - and the seat band's own machinery keeps its muscle.
          const pw3 = ((this.root.a - Math.PI / 2 + Math.PI) % (2 * Math.PI) + 2 * Math.PI)
            % (2 * Math.PI) - Math.PI;
          const deep = Math.abs(pw3) > 1.95 && this.root.y < 0.55;
          return MUSCLE_TORQUE.hip * (this.rollSled ? 0.12 : (deep ? 0.15 : 1));
        },
        () => (this.rising && this.riseTWorld != null)
          // THE RISE'S HIP IS THE TRUNK'S OWN RIGHTING SERVO. The pelvis
          // floats between the floor contacts and the planted soles; the
          // march's WORLD plan (the thigh hanging a touch behind vertical,
          // sweeping forward as the rise runs) still owns the ask - but the
          // fallen body's pelvis frame puts that world target outside the
          // hip's reachable window on the wrong side, and the old clamp
          // then pinned the thigh at whichever edge the unwrapped number
          // happened to fall past: the flexion edge for a backward fall
          // (the trunk jammed in the jackknife, measured, rel pegged -4.01
          // with the servo asking 0.02 rad of it) and the extension edge
          // for a forward one. The honest read wraps the difference and
          // picks the wrap BRANCH that sits nearest the hip's own window -
          // the sweep that proceeds through the hang on the fall's own
          // side - then clamps into it. As the trunk rights, the direct
          // branch comes back inside the window and the target settles to
          // the march's own plant.
          ? (() => {
              // THE HIP'S WINDOW, HONESTLY WRAPPED. The fallen body's
              // pelvis frame puts a world target outside the hip's
              // reachable window on the wrong side; the honest read wraps
              // the difference and picks the wrap branch nearest the
              // window - the sweep that proceeds through the hang on the
              // fall's own side.
              const lo = (facing > 0 ? -Math.PI - LIM.hipExt : -Math.PI - LIM.hipFlex) + 0.05;
              const hi = (facing > 0 ? -Math.PI + LIM.hipFlex : -Math.PI + LIM.hipExt) - 0.05;
              const w2 = (x) => { let a = x % (2 * Math.PI); if (a > Math.PI) a -= 2 * Math.PI; else if (a < -Math.PI) a += 2 * Math.PI; return a; };
              const near = (r0) => { const mid = (lo + hi) / 2; return clamp(r0 + 2 * Math.PI * Math.round((mid - r0) / (2 * Math.PI)), lo, hi); };
              // THE SEAT'S OWN LINE. When this leg's sole carries (the
              // corners' load read) AND the line to it points near-down
              // (the pelvis actually over the sole), the thigh's honest
              // ask is its own support line: the world direction from the
              // hip's anchor to the planted sole's center. A pelvis lifted
              // over a sole the thigh does not aim at slides its own seat
              // - measured, the seat's load built in spikes (59-109 N)
              // and never held, because the sweep's ask swung the thigh
              // off its own foot. Aimed at the sole, the thigh IS the
              // column the pelvis rides. A flat body's line is horizontal
              // - pinning to it froze the vault measured - so the seat
              // line owns the ask only inside its near-down band.
              const Nload = (this.soles[i][0].loadLP || 0) + (this.soles[i][1].loadLP || 0);
              if (Nload > 80) {
                const hipPt = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
                const sx = (this.soles[i][0].point().x + this.soles[i][1].point().x) / 2;
                const sy = (this.soles[i][0].point().y + this.soles[i][1].point().y) / 2;
                let rel = w2(Math.atan2(sy - hipPt.y, sx - hipPt.x) - this.root.a);
                while (rel < lo) rel += 2 * Math.PI;
                while (rel > hi) rel -= 2 * Math.PI;
                if (Math.abs(rel - -Math.PI) < 0.6) return clamp(rel, lo, hi);
              }
              // THE VAULT'S ASK IS THE MARCH'S OWN PLAN. The pitch-servo
              // experiment (ask = the plant shifted by the trunk's pitch,
              // braked near upright) measured dead: with the brake zeroed
              // at deep pitch the ask collapsed to the plant, the
              // nearest-branch law then pinned the thigh at the window's
              // extension edge, and the heap froze at pitch 2.4 for five
              // seconds - thigh flat, knees straight, no sweep ever
              // fired (old->new: the vault's pitch ask -> the march's own
              // riseTWorld; the settle's plant pose, then the flexion
              // sweep that brings the sole under the pelvis, is the ask
              // the rise's window was built around).
              // THE SEAT'S LINE OWNS THE WHOLE RISE. The march's clocked
              // plan measured twice dead in the heap: its ask pinned the
              // thigh at a window edge (the nearest-branch wrap) or
              // marched past upright (the gate released late) - the
              // trunk never caught. The honest ask tracks the rise
              // itself: the thigh aims at its own planted sole the whole
              // way up. A flat heap's line is horizontal (the thigh
              // stretches) but the dig's fold swings the sole under,
              // and from the first seat the line steepens as the pelvis
              // lifts - the vault's lift IS the line's steepening.
              // THE SWEEP AND THE CATCH. The march's clocked plan owns
              // the deep heap: its moving ask is the only ask whose
              // reaction actually torques the trunk up (the seat line at
              // a flat heap just stretches the thigh flat - measured,
              // the pitch crept 0.5 rad in five seconds). But the march
              // alone rolled every trunk over the top (pitch 2.0 -> 4.4,
              // nothing braked it). The handoff: above 1.3 the march
              // sweeps the trunk up; below it the seat's own line takes
              // the ask - aimed at the planted sole it points the thigh
              // down, and the extension's reaction is the brake that
              // catches the trunk at upright.
              const pitchW = ((this.root.a - Math.PI / 2 + Math.PI) % (2 * Math.PI) + 2 * Math.PI)
                % (2 * Math.PI) - Math.PI;
              // THE SIT-UP'S ASK IS IN THE TRUNK'S OWN FRAME. The world
              // plan's wrap landed on whichever window edge the trunk's
              // heap put nearest (measured, the thigh pinned at the
              // extension edge or rolled over the top); the fold toward
              // the chest is a REL ask that crosses the whole hip window
              // - the servo tracks a moving ask from the plant through
              // the hang to full flexion, and the fold's own reaction
              // pair torques the trunk up. The sweep runs at the flick's
              // pace and STOPS at the flexion edge (no roll over the
              // top); the seat's line catches the landing below 1.3.
              const situp = Math.min(1, 5.0 * Math.max(0, this.riseT - 0.4));
              // THE DEEP CROUCH IS THE STANDING LAW'S OWN. Past the gate
              // (the pitch inside 1.1) the sweep's ask hands the whole
              // leg to the standing law's own ask - the thigh's hang
              // under the trunk plus the hip's chase that marches the
              // soles under the COM. That is the handoff's design (b):
              // the COM over the soles at the crouch's bottom is the
              // standing law's own equilibrium, not a vault servo's
              // guess. (measured: the seat line's catch held the perch
              // at pitch 0.4-1.5 for half a second and the feet never
              // marched - the COM's line was nobody's job.)
              // THE SIT-UP'S PARKED FOLD CANNOT HOLD THE BODY. The flick's
              // ask parks at the flexion edge (situp saturates at 1) and
              // measured, a trunk heaped at pitch 1.88 froze there forever:
              // the parked fold held the thigh against the chest, the soles
              // never reached the plane (0/0 loads for whole windows), and
              // both legs folded into the dead-circle the earlier layers
              // fixed. Past the sit-up's own finish (~1.5) the seat's line
              // takes the ask - aimed at the sole it seats the sole and the
              // load-gated column finishes the vault. The stance law's ask
              // still owns inside the gate.
              // THE FLAIL'S HIP IS SILENT. A trunk spinning AWAY from
              // upright, or parked deep past the seat band, fed the leg
              // servos' edge asks a constant-direction reaction and the
              // freed crest turned it into a motor (measured, the
              // barrel-roll: pitch wound -22 -> -120 across windows, w
              // 4-44 rad/s). The honest ask in the flail is the servo's own
              // silence - hold the thigh at its present rel; the aimed
              // crunch rights the heap.
              if (this.riseFlail) {
                // THE RAW REL, NEVER THE CLAMP: near() would sit the ask on
                // a window edge, and a spun heap's unwrapped rel is whole
                // turns past that edge - the wrapped error then reads a
                // full-strength slam every frame (measured, the hips pumped
                // the trunk +/-19 rad/s per half-second through the cap).
                // THE TONE SERVES THE MARCH. Past the flick's finish the
                // flail's hold becomes the march's own world plan: the sole
                // has to swing under the COM while the tone damps the spin,
                // and a frozen hold left the soles parked where the heap
                // fell (measured, 0/0 loads through whole windows, the stand
                // propped on its own crest). The soft cap prices the sweep;
                // the march runs inside it.
                if (situp >= 1 && this.riseTWorld != null) {
                  return near(this.riseTWorld - this.root.a);
                }
                return this.flailHold ? clamp(this.flailHold.hip[i], this.hip[i].min, this.hip[i].max) : this.hip[i].phi();
              }
              if (Math.abs(pitchW) < 1.1) {
                return near((-Math.PI + facing * (this.hipT[i] + (this.hipCor ? this.hipCor[i] : 0)))
                  - this.root.a);
              }
              // THE SEAT'S LINE AIMS AT THE PLANE, NOT AT THE AIR. The
              // aim's target is the point the ankle should stand on: the
              // COM's own ground x (the soles march under the COM), never
              // behind the hip's own line (a COM lying over the hip aimed
              // the thigh up-back over the chest - the cannonball), at the
              // ankle's height above the floor (a sole's contact corners
              // read y=0 on the plane, and aiming at y=0 from a hip lying
              // on the plane pointed the thigh flat along the floor: the
              // heel never came under the body). It owns the whole rise
              // past the sit-up's finish (the old 1.95 pitch gate handed
              // the heap to the park at the squat's own pitch, and the
              // park's parked fold stalled the hip mid-window).
              if (situp >= 1) {
                const hipPt = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
                const sy = this.ankleH;
                const comPt = this.com();
                let ax = comPt.x;
                if ((ax - hipPt.x) * facing < 0.15) ax = hipPt.x + facing * 0.15;
                return near(Math.atan2(sy - hipPt.y, ax - hipPt.x) - this.root.a);
              }
              // THE PARK PICKS ITS OWN EDGE. The old park rode facing onto
              // one edge, so a heap lying on the far side got a constant
              // reaction the WRONG way - the pump behind the whip. The park's
              // edge is the one whose reaction torques the trunk the short
              // way toward upright: the pump's sign reads -facing*edge, so
              // the edge takes facing*sign(pitch).
              return near(-Math.PI + facing * Math.sign(pitchW) * (-0.6 + 1.45 * situp));
            })()
          : -Math.PI + facing * (this.hipT[i] + (this.hipCor ? this.hipCor[i] : 0)),
        () => relW(this.hip[i]));

      // THE HEIGHT-HOLD: THE STANCE KNEE IS A TWO-LINK IK SERVO ON THE SOLE'S
      // OWN PLACE. Everything else in the leg is relative â€” the hip holds the
      // trunk's posture, the ankle holds the foot's line â€” so the one joint
      // that must know the WORLD is the knee: its fold is solved, live, from
      // the distance between the pelvis's hip anchor and the foot's ankle
      // point, the fold that puts the sole exactly on the floor under the
      // body's weight (a hair short of it, so the sole presses and the ground
      // reaction exists). At the stride's extremes the reach shortens and the
      // fold deepens â€” the body rides the vault a real pelvis rides â€” and a
      // dead-straight robot column, which holds the body at its exact reach
      // while the sole kisses the floor carrying nothing, is gone: no load,
      // no cone, no COP. Standing keeps the world law that already stands;
      // the lifted knee tucks.
      // THE KNEE IS AN EXTENSOR: a FORCE TASK, not a position servo. The
      // stance knee carries the body's weight as an extension moment sized
      // each substep from the sole's measured load (the contacts' normal
      // impulse) and the leg's live lever (the ground reaction's horizontal
      // offset behind the knee â€” where the knee leads the sole, the weight
      // folds the leg and the quadriceps pays; where the knee trails it,
      // the structure carries itself and the muscle rests). The fold servo
      // rides on top for geometry only, its cap a quarter in a stride so it
      // never out-muscles the support. The height finally has an owner that
      // cannot be out-muscled by a freed DOF, and the pivot over the stance
      // foot becomes the sweep plus the extensor's metered give.
      // THE DESCENT IS A PRECISION TASK: the swing knee's gains come back
      // to half strength for the descent's second half â€” a swing servo at
      // 1/16 strength cannot decelerate a falling foot, and the sole
      // slammed at ~2700 N measured (old->new: the swing's knee gain
      // constant 0.06 -> 0.5 through the descent)
      // THE DESCENT IS A PRECISION TASK: the swing knee's gains come back
      // to half strength for the descent's second half ï¿½ a swing servo at
      // 1/16 strength cannot extend the leg against the swing's own
      // dynamics to deliver the footfall (measured: the foot fell 0.56 m
      // behind the plan with the 1/16 servo) (old->new: the swing's knee
      // gain constant 0.06 -> 0.5 through the descent).
      // the knee's rise: the tuck at the descent's own delivery strength (the
      // swing's 6% could not drive the vault - the sole's load needs its
      // lever's N through the extensor, the same measured pair the descent
      // already returned to 0.5 for)
      pd(this.knee[i], () => KP.knee * legEff() * legEff()        * (this.rising ? 0.5 : (f.feet[i].planted ? swing() : ((this.swS && this.swS[i] > 0.5) ? 0.5 : swing()))),
        () => MUSCLE_TORQUE.knee * (this.rising
          ? ((this.pushCap && this.pushCap[i]) || 1)
          // the push's share owns the rise only: a cap that leaked past
          // the rise measured a whole bout with 342 N*m stance knees -
          // no strides, no strikes, exchanges that never close
          // (old->new: the pushCap read unconditioned -> the rise's own
          // window only).
          : ((this.swS && this.swS[i] > 0.5 && !f.feet[i].planted) ? 1 : bothDown())),
        () => {
          // THE TUMBLE'S LEGS ARE FLAIL: the knee's fold motor (its ask
          // saturated at the unloaded tuck, 450 N*m a leg) pumped the heap
          // through the hips' holds - measured, a fall wound 25 rad/s inside
          // a second of touching. A tumbling body's legs relax: hold the
          // fold where it is until the trunk is back inside the seat band.
          if (this.riseFlail && this.flailHold) return clamp(this.flailHold.knee[i], this.knee[i].min, this.knee[i].max);
          // THE DESCENT IS SERVO'D TO THE FLOOR: the swing's first half
          // tucks the foot clear; the second half solves the fold for the
          // foot's own x at the FLOOR's height â€” the foot descends under
          // servo control and meets the ground with the sole, instead of
          // the old constant tuck that held the foot high until the phase
          // planted it in mid-air and it slammed (~2700 N measured)
          if (!f.feet[i].planted) {
            const sSw = this.swS ? this.swS[i] : 0;
            // THE TUCK'S FOLD IS ANATOMY, AND ANATOMY IS FACING-RELATIVE.
            // The knee's target lives in the joint's world-relative angle
            // (the same convention the descent's own foldPlan converts
            // with -facing, and the stance knee's fold law rides): in that
            // frame a body's OWN flexion reads -facing*(the bend). The
            // tuck's bare -kneeT was f0's flexion and f1's EXTENSION -
            // measured (the mirror rig, apollo v apollo, both sides driven
            // forward): the -x body's swing knee drove -886 N*m against a
            // knee it was straightening, its swing sole stayed LOADED on
            // the floor through the whole flight (the drag the tuck should
            // have cleared), the drag's recoil carried the COM backward
            // out of its own capture's plan, the stance knee folded under
            // the shifted load (+1.0 rad - the scissor), and the body
            // tumbled - every facing -1 forward walk dead by 1 s, every
            // facing +1 walk alive. (old->new: the tuck's target
            // -kneeT[i] -> -facing*kneeT[i], all three blend sites.)
            if (sSw < 0.5) return -facing * this.kneeT[i];
            const Hs = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
            const As = this.legs[i].foot.point(this.ankle[i].cLocal.x, this.ankle[i].cLocal.y);
            // THE DESCENT TARGETS THE SOLE'S PLANE, NOT THE ANKLE: the old
            // target put the ankle itself at y=0, which plants the foot's
            // sole ankleH below the floor. The target is the ankle's own
            // height above the sole, so the descent settles the SOLE onto
            // the plane (old->new: the descent's ankle target y=0 ->
            // y=ankleH).
            // THE DESCENT SERVES THE CAPTURE'S PLAN, NOT THE FOOT'S DRIFT.
            // The fold solve read the foot's own live x (As.x) - whatever
            // the ballistic swing left - so the servo was loyal to the
            // overshoot: measured, the sole landed 0.21-0.39 m past the
            // capture's ask, each stride stood its fresh support further
            // ahead of the COM than the stance's travel could cover, and
            // the deficit toppled the walk backward by stride three. The
            // capture stores its planned footfall (this.landXs[i]); the
            // descent folds the leg to bring the sole down AT the plan
            // (old->new: the descent's fold solve dxs = As.x - Hs.x ->
            // (this.landXs[i] ?? As.x) - Hs.x, the capture's planned x).
            const dxs = ((this.landXs && this.landXs[i] != null) ? this.landXs[i] : As.x) - Hs.x, dys = this.ankleH - Hs.y;
            const Lts = this.legs[i].thigh.len, Lss = this.legs[i].shank.len;
            const cphis = clamp((dxs * dxs + dys * dys - Lts * Lts - Lss * Lss) / (2 * Lts * Lss), -1, 1);
            // THE UNREACHABLE DESCENT HOLDS THE LEG AT STRAIGHT, NOT AT
            // WHATEVER IT IS. The walker is tall: its hip rides at its
            // leg's own reach, so the descent's fold solve (the sole ON the
            // plane under a hip at full height) is out of reach almost
            // every descent frame â€” measured, cphis clamped at 0.999
            // through the whole descent and the old surrender (relW: hold
            // wherever the knee is) left the shank NO servo at all: it
            // unfolded ballistically out of the tuck and the sole arrived
            // at 4-6 m/s, bounced off the plane's positional solve, and
            // the plant gate's vy window (0.3) refused every landing. The
            // stance knee's over-reach law already owns this case (the
            // straight leg's fold, target 0); the descent rides the same
            // law â€” the shank unfolds UNDER SERVO CONTROL to the straight
            // limit and parks there, and the foot's own descent becomes
            // the thigh's sweep, whose cosine ramp already eases the
            // arrival (old->new: the unreachable descent's target relW ->
            // 0, the straight leg's fold).
            if (cphis >= 0.999) {
              // THE UNREACHABLE DESCENT RIDES THE SAME BLEND. The straight
              // leg's fold arrived as a STEP: the frame sSw crossed 0.5 the
              // target jumped tuck -> straight (0.9 rad) while the gain
              // jumped 0.06 -> 0.5 â€” measured, the shank unfolded ~0.5 rad
              // in one frame and the foot launched at 3.8-5 m/s, the sole
              // flew past its own plan and floated above the plane through
              // the held landing window. The straight-leg target eases in
              // on the same smoothstep the reachable fold's plan rides â€”
              // its own rate is zero at the swing's midpoint (old->new:
              // the unreachable descent's target 0 as a step -> 0 blended
              // in from the tuck on the descent's own smoothstep).
              const sDu = clamp((sSw - 0.5) / 0.5, 0, 1);
              const sEu = sDu * sDu * (3 - 2 * sDu);
              return -facing * this.kneeT[i] + facing * this.kneeT[i] * sEu;
            }
            // THE POSE SETTLES BEFORE THE PLANT. The blend's old window ran
            // to the swing's own end (sSw 0.5 -> 1.0), so the target was
            // still moving the frame the foot met the plane - measured, the
            // footfall landed 0.09-0.2 m short of the capture's ask every
            // catch, the fresh support opened with the COM already ~0.19
            // past the sole's centre (the COP's own reach is ~0.105 m of
            // shift), every stride began past its own brake, and the walk
            // folded forward through the support it had just caught. The
            // blend compresses to sSw 0.5 -> 0.85: the descent's pose is
            // the capture's pose by the last 15% of the swing, the foot
            // transits EARLY and arrives settled at the plan.
            // (old->new: the descent's fold blend window 0.5 -> 0.35.)
            const sD = clamp((sSw - 0.5) / 0.35, 0, 1);
            // THE ARRIVAL IS EASED, NOT LINEAR. A linear lerp's target still
            // moves at its full rate the frame the foot meets the plane â€”
            // measured, the sole arrived at 6.6 m/s, the floor's positional
            // solve bounced it back at 15, and the plant gate's vy window
            // (0.3) refused every landing while the body toppled forward
            // past the catch. A smoothstep's own rate is zero at both ends:
            // the target parks the foot ON the plane instead of driving it
            // through (old->new: the descent's fold blend sD linear ->
            // sDÂ·sDÂ·(3 - 2Â·sD)).
            const sE = sD * sD * (3 - 2 * sD);
            const foldPlan = -facing * Math.acos(cphis) * 0.95;
            return -facing * this.kneeT[i] + (foldPlan + facing * this.kneeT[i]) * sE;
          }
          if (!this.gaitOn) {
            // THE BRIDGE-STAND'S KNEE. The fold-then-vault deadlocked: the
            // tuck held the foot off the plane, the sole never carried, the
            // vault never fired - measured, the sole at 0-45 N through a
            // 5 s window, the foot at 0.16-0.35 m above the plane. The
            // designed engine is the knees' own unfold - the soles reach
            // the floor behind the pelvis and the hip's braced extension
            // (the thigh at the limit's own edge, the 900 N*m cap answering
            // the sustained error every frame) drives the pelvis up over
            // them - the descent's own floor-seeking fold solve, at the
            // foot's own x, the sole on the plane. As the pelvis rises the
            // span grows and the fold closes: the knee's extensor IS the
            // vault, no separate state.
            // (old->new: the rise's knee the fold-then-vault on the sole's
            // load -> the descent's fold solve, the sole at its own x on
            // the plane.)
            if (this.rising) {
              // THE KNEE'S RISE IS THE CRAWL'S OWN DIG, then the column.
              // The straight pin held the vault's seat but froze the
              // slide-under: measured, a prone heap pinned the thigh at its
              // flexion edge with the knee straight, and no sweep could
              // bring the sole under the pelvis - the body lay frozen
              // (pitch 2.31, y 0.24, sole 15 N) for the whole window, four
              // rise attempts chained, the vault never firing. The honest
              // sequence is one law: the knee FOLDS while its own sole is
              // unloaded (the crawl's dig - the heel pulled toward the
              // pelvis, the foot arcing under), and holds the STRAIGHT
              // COLUMN the frame the sole carries (the ankle's own window
              // only flattens a sole on a straight leg, so the vault's
              // seat is the loaded leg's column). The dig's own load gate
              // (150 N, the crawl's read) owns the handoff - the same
              // read the down window already holds. (old->new: the rise's
              // knee the straight pin -> the dig-then-column on the sole's
              // own load.)
              // THE KNEE'S RISE IS A BEAT, not a gate. The seat's own
              // touch gate dead-circled twice measured: the fold holds the
              // sole off the plane and the sole can never seat through a
              // fold (the heap froze at pitch 4.66, y 0.42, the glutes
              // carrying 623 N, four rise windows spent). The honest crawl
              // alternates: fold on the beat (the heel pulled under the
              // pelvis), column off the beat (the sole swings down to the
              // plane and the extension's push seats it), legs opposite -
              // the seat arrives through the column, not before it. A sole
              // already on the plane columns at once.
              const beat = Math.floor((this.riseT ?? 0) / 0.55) % 2;
              // THE DIG OWNS THE LOW PELVIS, NOT THE TOUCHING SOLE. The
              // old gate held the dig off any sole touching the plane -
              // a flat-lying body's soles ALWAYS touch, so both knees
              // columned straight forever and the heap froze (measured:
              // pitch 2.4, y 0.25, thorax 596 N on its back, soles 0 N,
              // five seconds no motion - straight legs cannot vault).
              // The crawl digs while the pelvis is DOWN: the seat's own
              // height is the phase. Above the seat's line the column
              // holds and the vault's seat rides it.
              // THE FOLD AND THE PUSH SHARE THE TRUNK'S OWN GATE. The
              // deep heap's fold pulls the heel toward the pelvis (the
              // supine tuck) while the trunk lies past the 1.3 handoff;
              // once the catch's seat line owns the ask, both knees
              // column - the extension from the tuck's fold is the push
              // that lifts the pelvis over the soles and stands the
              // trunk. The gate is the same pitch the hip's ask hands
              // off on: one body, one phase.
              const digPhase = this.root.y < 0.8
                && Math.abs(((this.root.a - Math.PI / 2 + Math.PI) % (2 * Math.PI) + 2 * Math.PI)
                  % (2 * Math.PI) - Math.PI) > 1.5;
              // THE DIG BELONGS TO THE UNLOADED LEG. The old beat folded
              // whichever leg the clock picked, planted or not - measured,
              // a sole seated 0.6 under the pelvis carrying 10 N lost its
              // seat the frame the beat flipped (the fold dumps the seat
              // the column just built). The crawl's own alternation: the
              // planted leg columns through every beat, the loose leg
              // digs on its own beat. The tuck goes DEEP - the heel to
              // the buttock is what seats a sole under a lifted pelvis.
              const load = (this.soles[i][0].loadLP || 0) + (this.soles[i][1].loadLP || 0);
              const digging = (i === (beat ? 1 : 0)) && digPhase && load < 30;
              // THE PUSH YIELDS TO A CARTWHEELING TRUNK. The perch's
              // column measured one violent failure: with the COM still
              // outside the sole line, the extension's push pitched the
              // whole body over its own planted foot (the pitch's rate
              // spiked past 20 rad/s and the heap cartwheeled through
              // its own windows). A rising trunk whose pitch moves
              // faster than its legs can ride gets a HOLD, not a push.
              const pK = ((this.root.a - Math.PI / 2 + Math.PI) % (2 * Math.PI) + 2 * Math.PI)
                % (2 * Math.PI) - Math.PI;
              // THE PUSH WAITS FOR ITS OWN LOAD. The perch's column
              // measured one violent failure: with the COM still outside
              // the sole line, the extension's push pitched the whole
              // body over its own planted foot (the pitch's rate spiked
              // past 20 rad/s - a knee servo's reaction the trunk's
              // balance never asked for). A leg whose sole carries
              // nothing is NOT the support: extending it only vaults the
              // body over its heel. So the column's extension is gated
              // on the leg's own carry - the push belongs to the leg
              // the weight is on.
              // the load's gate belongs to the perch only: a heaped
              // body's non-dig leg must COLUMN (the sole swings down to
              // the plane and the load builds) - the fold's hold kept the
              // sole up in the air forever (measured, 0/0 loads at pitch
              // 1.88: both knees folded, no seat ever built, the same
              // dead-circle the beat's alternation was built to fix).
              if (load < 120 && Math.abs(pK) < 1.5) return -facing * 1.6;
              // the guard lives at the perch only: deep heaps fold (the
              // fall's own spin passes through them); near the seat the
              // cartwheeling trunk's push holds its fold.
              if (Math.abs(pK) < 1.5 && Math.abs(this.root.w) > 3) return 1.2;
              // THE EASE BELONGS TO THE DIGGING LEG ONLY. The old blend
              // folded BOTH knees whenever the pitch sat deep (the ease's
              // own 1.5 gate) - measured, both knees folded at pitch 1.88
              // and the heap froze there forever: two folded legs hold
              // both soles in the air (0/0 loads, no seat ever built, the
              // same dead-circle the beat's alternation exists to break).
              // The beat's own shape is the law: the dig's leg folds (its
              // ask eased to a real tuck), the other leg COLUMNS so its
              // sole swings down to the plane and the load can build.
              const ease = digging
                ? clamp((1.5 - Math.abs(pK)) / 1.5, 0, 1)
                : 0;
              // the push is a force task: a real stand's extension runs
              // near the weight's share (the knee's torque ~ the mass at
              // the thigh's own lever), not the stride's 900 N*m slam -
              // the cap's fn reads the push's share below.
              this.pushCap = this.pushCap || [1, 1];
              this.pushCap[i] = 0.38;
              if (!digging) return -facing * 0.05;
              return -facing * (1.8 * (1 - ease) + 0.05 * ease);
            }
            if (this.f.down > this.f.clock && !this.f.ko)
              return -facing * (((this.soles[i][0].loadLP || 0) + (this.soles[i][1].loadLP || 0)) > 150 ? 0.05 : 1.0);
            return this.legs[i].shank.a - (-Math.PI / 2 + facing * this.hipT[i])
              + (f.crouch_cmd || 0) * 3.2;
          }
          const H = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
          const A = this.legs[i].foot.point(this.ankle[i].cLocal.x, this.ankle[i].cLocal.y);
          const dx = A.x - H.x, dy = A.y - H.y;
          const Lt = this.legs[i].thigh.len, Ls = this.legs[i].shank.len;
          const cphi = clamp((dx * dx + dy * dy - Lt * Lt - Ls * Ls) / (2 * Lt * Ls), -1, 1);
          // THE OVER-REACH IS A STRAIGHT LEG, NOT A FREE HINGE. The old
          // surrender (relW: hold wherever the knee is) left the stance
          // knee with NO position feedback the moment the body's reach
          // demand passed the leg's length â€” measured, the free hinge let
          // the shank swing under the body's own sink, the ankle's servo
          // carried the foot around with it, and the stance sole's corners
          // lifted off the floor (heel 0.13, toe 0.33) while the planted
          // flag still said stance: the support was gone and the stride
          // fell at its first single support. The straight column is the
          // bone's own limit's edge, so the servo now holds the leg AT
          // straight through the over-reach (old->new: the stance knee's
          // over-reach target relW -> 0, the straight leg's fold).
          // THE CROUCH IS THE WALK'S OWN VAULT. This body is tall to its
          // own geometry: hip_h equals ankleH + thigh + shank exactly, so
          // a straight sole-on-plane leg holds the hip AT the leg's full
          // anchor reach â€” measured, the hip anchored at 0.865 against a
          // span limit of 0.78 over a sole plane at 0.08, over-extended
          // ~5 mm at stand, and BOTH knee solves (this stance IK and the
          // swing's descent) clamped at straight every frame: the swing
          // leg landed a rigid ballistic pendulum straight past its
          // footfall and the walk toppled backward by stride three. The
          // vault a real pelvis rides: while the other leg swings at its
          // planned footfall, THIS knee folds the leg's span a hair short
          // (the reach deficit the plan demands beyond the leg's own
          // horizontal span at the live hip height, floored at 0.02 so
          // the sole always presses, capped at 0.03) â€” the hip sinks into
          // reach, the descent's fold solve comes alive, and the swing
          // leg lands FOLDED at its plan instead of straight past it.
          // Post-plant the fold releases exp(-t/0.06): the catch knee
          // extends as the body's weight arrives on it. The fold's own
          // DIRECTION is owned in the stance controller (this.crouchKneeOff,
          // set with the hip's sweep): measured, a knee-only fold folded
          // the leg AROUND the knee â€” the shank swept back, the ankle
          // anchor rose 2-3 cm, the heel lifted off the plane and the
          // body toppled on a toe â€” because the fold's torque pair rotates
          // the shank back AND the thigh forward about the knee, and the
          // hip (the whole body's inertia) is the stiffer end. The vault's
          // split sends half the fold into the hip's back-lean instead:
          // the thigh leans back crouch/2, the pinned ankle leaves the
          // shank forward crouch/2 (dorsiflexion), and the hip descends
          // straight down OVER the sole.
          const foldCur = Math.acos(cphi);
          const crouchOff = this.crouchKneeOff ? this.crouchKneeOff[i] : 0;
          if (cphi >= 0.999) return -facing * crouchOff;
          return -facing * (foldCur * 0.9 + crouchOff) - (f.crouch_cmd || 0) * 3.2;
        }, () => relW(this.knee[i]),
        () => {
          if (!(f.feet[i].planted && this.gaitOn)) return 0;
          // the honest load read (the dig read under-counts a chained
          // limb; see soleLoad)
          const N = this.soleLoad(i);
          // THE LEVER IS THE KNEE'S OWN PLACE. The old read took the
          // THIGH'S MIDPOINT - a swept-back thigh (the whole closing and
          // early-stance geometry) puts its midpoint BEHIND the sole while
          // the knee itself sits ahead of it, so the extensor's own force
          // task read lever 0 and never fired exactly through the phase
          // where the body must be driven forward over the foot - the
          // dwell's travel deficit. The knee-end is the extensor's own
          // named point (the knee-end drives back against the planted
          // sole) (old->new: the extensor's lever thigh.len/2 ->
          // thigh.len, the knee).
          const Kx = this.legs[i].thigh.point(this.legs[i].thigh.len, 0);
          const Sx = (this.soles[i][0].point().x + this.soles[i][1].point().x) / 2;
          const lever = Math.max(0, (Kx.x - Sx) * facing);
          return clamp(N * lever, 0, MUSCLE_TORQUE.knee * 0.9) * facing;
        });
      // THE ANKLE HOLDS THE SHANK VERTICAL IN THE WORLD (the COP's
      // plantarflex bias rides it): the sole's contact flattens the foot, so
      // holding the shank's world angle through the ankle's relative hold is
      // what pins the leg's column to the floor â€” the body's height is the
      // leg's own geometry then, and it cannot bob or skate on a free shank
      // THE ANKLE OBEYS THE SWING'S OWN STRENGTH TOO. It was left at stance
      // stiffness while the hip and knee learned the swing's fraction â€” and a
      // swing ankle holding a toe-point at 2200 Nm kicked its whole reaction
      // up the leg into the pelvis: the stride's own ankle was the body's
      // toppler.
      // THE ANKLE HOLDS THE SOLE FLAT IN THE WORLD. The old target was a
      // shank-tilt-blind constant (rel = pi/2 - facing*ankleT), correct only
      // while the shank hung vertical: measured through a swing whose shank
      // had swept 45 degrees forward, the same constant held the foot at a
      // world angle of -1.9 rad and the toe scraped the floor the whole
      // swing (the sole's toe corner rode the plane at y=0.000 through every
      // swing frame, its normal guard firing 300-500 N into a foot that was
      // supposed to be in the air). The sole's flat pose is a WORLD angle:
      // the ankle's relative target is that flat angle minus the shank's
      // own tilt, so the foot stays level under the leg whatever the leg's
      // sweep does (old->new: rel target pi/2 - facing*ankleT, constant ->
      // -facing*ankleT - shank.a, shank-tracked; identical when the shank
      // hangs vertical, so standing and the planted stance keep their pose).
      // The swing's ankle also gets a quarter of stance stiffness now: with
      // the target tracking the shank the error is small, so the reaction
      // up the chain stays small â€” the old 2200 Nm toppler was a servo
      // fighting a moving leg with a constant target, not stiffness itself
      // (old->new: the airborne ankle's gain share 0.06 -> 0.25).
      // THE ANKLE HOLDS THE SOLE FLAT IN THE WORLD â€” IN THE SWING. The old
      // target was a shank-tilt-blind constant (rel = pi/2 - facing*ankleT),
      // correct only while the shank hung vertical: measured through a swing
      // whose shank had swept 45 degrees forward, the same constant held the
      // foot at a world angle of -1.9 rad and the toe scraped the floor the
      // whole swing (the sole's toe corner rode the plane at y=0.000 through
      // every swing frame, its normal guard firing 300-500 N into a foot
      // that was supposed to be in the air). The swing's ankle therefore
      // tracks the shank: its relative target is the flat sole's world angle
      // minus the shank's own tilt, and it runs at a quarter of stance
      // stiffness (with the target tracking, the error â€” and so the reaction
      // up the chain â€” stays small; the old 2200 Nm toppler was a servo
      // fighting a moving leg with a constant target). THE PLANTED ANKLE
      // KEEPS THE OLD CONSTANT: measured on a leaning stance, the
      // shank-tracked form let the sole rotate with the leg until the COP
      // fell to the heel and the stride toppled backward â€” the planted
      // ankle's toe-dig bias under a leaning leg is the forward brake the
      // balance rides (old->new: one constant target for both states ->
      // the tracked world-flat target for the swing only, the stance's
      // planted ankle keeping pi/2 - facing*ankleT; the airborne gain
      // share 0.06 -> 0.25).
      // THE ANKLE HAS TWO LAWS, ONE PER STATE. THE SWING TRACKS THE SHANK:
      // the old single constant (rel = pi/2 - facing*ankleT) was correct
      // only while the shank hung vertical; measured through a swing whose
      // shank had swept 60 degrees forward, the same constant held the foot
      // at a world angle of -1.9 rad and the toe scraped the floor through
      // every swing frame (the sole's toe corner rode the plane at y=0.000,
      // its mu=0 normal guard firing 300-500 N into an airborne foot). The
      // swing's relative target is the flat sole's world angle minus the
      // shank's own tilt, so the sole stays level under the leg whatever
      // the sweep does, at a quarter of stance stiffness (the target tracks
      // the leg, so the error â€” and the reaction up the chain â€” stays
      // small; the old 2200 Nm toppler was a servo fighting a moving leg
      // with a constant target). THE PLANTED ANKLE KEEPS THE OLD CONSTANT:
      // measured on a leaning stance, the tracked form let the sole rotate
      // with the leg until the COP fell to the heel and the stance toppled
      // â€” the planted ankle's toe-dig bias under a leaning leg is the
      // forward brake the balance rides (old->new: one constant target for
      // both states -> the tracked world-flat target for the swing only,
      // the planted ankle keeping pi/2 - facing*ankleT; the airborne gain
      // share 0.06 -> 0.25).
      // THE ANKLE'S TARGET IS ONE LAW FOR BOTH STATES: rel = pi/2 -
      // facing*ankleT whether planted or swinging. The plant must never
      // step the target: measured, the old swing's pose sat 0.67 rad from
      // the planted form and the plant frame's stiffness flip (1/16 ->
      // full) across that gap spiked ~1500 Nm into the sole ï¿½ the landing
      // read ~2700 N of bookkeeping slam, not impact. One target + a
      // strength split: the swing's ankle runs at a quarter of stance
      // stiffness (old->new: the airborne gain share 0.06 -> 0.25; the
      // target itself unchanged from the original constant form).
      // THE ANKLE HOLDS THE SOLE FLAT IN THE WORLD, NOT PERPENDICULAR TO
      // THE SHANK â€” WHEN STANDING. The old rel target was shank-tilt-blind
      // (rel = pi/2 - facing*ankleT): correct only while the shank hung
      // vertical, and through a stance whose shank tilts the blind target
      // tilts the SOLE by the shank's own tilt â€” measured through the
      // crouch's catch, the heel climbing 0 -> 0.139 m while the sole's
      // tilt ran 0 -> -0.64 rad and the body rocked backward over its own
      // toe. But the WALK leans on that same geometry: the stride's
      // heel-toe rock over the planted sole is part of how the base gait
      // stays up, and forcing the sole flat through every stride broke
      // the walk at t~1.0 (measured). So the sole's world-flat hold is
      // the standing law; the stride keeps the original blind form whose
      // rock the walk already knows how to ride.
      // (old->new: the ankle's rel target pi/2 - facing*ankleT -> the
      // same minus (shank.a + pi/2) â€” the shank's live tilt off
      // vertical â€” only while NOT gaitOn; the gait keeps the old form.)
      // THE ANKLE HOLDS THE SOLE FLAT IN THE WORLD - EVERYWHERE (bisect:
      // COP torque channel OFF).
      // THE ANKLE'S DESCENT IS A PRECISION TASK TOO. The swing ankle's share
      // is 0.06 through the whole swing â€” right for the tuck's clearance,
      // and measured through the descent's second half far too weak to
      // converge the sole onto the planted pose: the rel sat 0.37 rad from
      // the servo's own target while the foot stood on the plane, the
      // plant gate's pose window (0.12) refused it, the phase burned its
      // 0.6 s ceiling and the body pitched forward past the catch. The
      // knee got this exact fix first (its gains return to half strength
      // through the descent); the ankle rides the same schedule
      // (old->new: the airborne ankle's gain share 0.06 -> 0.5 through the
      // descent's second half, sS > 0.5).
      // THE ANKLE'S TARGET MIRRORS WITH THE FOOT'S SPAWN FLIP. The foot rod
      // wakes at angle 0 on an +x-facing body and at -pi on a -x-facing one
      // (the toe points at the foe), so the flat-sole hold's world angle is
      // NOT -facing*ankleT on both sides: on a -x body that target is the
      // rod pointing BACKWARDS, and the servo spent its whole life rotating
      // the foot half a turn â€” through the floor. The sole corners ejected
      // off the plane inside 0.1 s (measured, toe y 0 -> 0.21 m while the
      // knees held 0.00 rad), the column pivoted over the heel and every
      // -x body folded flat by t=1.2 â€” the quiet ring was two heaps and the
      // renders show it. fpi mirrors the hold's both right angles with the
      // rod's flip; on an +x body this is byte-identical to the old form.
      // (old->new: the hold's pi/2 constants -> fpi = facing > 0 ? pi/2 :
      // -pi/2, here and in the two plant-gate wantLi copies below.)
      // the ankle's rise holds the sole flat at the descent's own delivery
      // strength (the swing's 6% left the sole to the floor's whims while
      // the hip's march sought the plant)
      pd(this.ankle[i], () => KP.ankle * legEff() * legEff()        * (this.rising ? 0.5 : (f.feet[i].planted ? 1 : ((this.swS && this.swS[i] > 0.5) ? 0.5 : swing()))),
        () => MUSCLE_TORQUE.ankle * ((f.feet[i].planted && this.gaitOn) ? 1 : bothDown()),
        () => (this.riseFlail && this.flailHold) ? clamp(this.flailHold.ankle[i], this.ankle[i].min, this.ankle[i].max)
          : (facing > 0 ? Math.PI / 2 : -Math.PI / 2) - facing * this.ankleT[i]
          - (this.legs[i].shank.a + Math.PI / 2) * (1 - (this.rollRel ? this.rollRel[i] : 0)),
        () => relW(this.ankle[i]));
      // the arms: the aim is a WORLD angle; the muscle contracts on the
      // joint's relative angle, so the target rides the trunk's own pitch
      pd(this.shoulder[i], weak(() => act('deltoid'), KP.shoulder), MUSCLE_TORQUE.shoulder,
        () => {
          if (this.riseFlail && this.flailHold) return clamp(this.flailHold.shoulder[i], this.shoulder[i].min, this.shoulder[i].max);
          const raw = this.aimW[i] - this.thorax.a;
          if (!(this.gripAim && this.gripAim[i] != null)) return raw;
          const j = this.shoulder[i];
          let tgt = raw;
          if (Number.isFinite(j.min) && Number.isFinite(j.max)) {
            let best = null, bestD = Infinity;
            for (let k = -2; k <= 2; k++) {
              const c = raw + k * 2 * Math.PI;
              if (c >= j.min - 1e-9 && c <= j.max + 1e-9) { const d = Math.abs(c - raw); if (d < bestD) { bestD = d; best = c; } }
            }
            if (best == null) {
              let cd = Infinity;
              for (let k = -2; k <= 2; k++) {
                const c = raw + k * 2 * Math.PI;
                const cl = clamp(c, j.min, j.max);
                const d = Math.abs(cl - c);
                if (d < cd) { cd = d; best = cl; }
              }
            }
            tgt = best;
          }
          const cur = j.phi();
          return cur + clamp(tgt - cur, -0.6, 0.6);
        }, () => relW(this.shoulder[i]));
      pd(this.elbow[i], weak(() => act('triceps'), KP.elbow), MUSCLE_TORQUE.elbow,
        () => (this.riseFlail && this.flailHold) ? clamp(this.flailHold.elbow[i], this.elbow[i].min, this.elbow[i].max) : this.bendW[i], () => relW(this.elbow[i]));
      pd(this.wrist[i], weak(() => act('forearm_flexor'), KP.wrist), MUSCLE_TORQUE.wrist,
        () => (this.gripWrist && this.gripWrist[i] != null) ? this.gripWrist[i] : -this.bendW[i], () => relW(this.wrist[i]));
    }

    // THE ERECTORS. The trunk's pitch is held at the lumbar hinge: the chest
    // rides parallel over the pelvis (the world term), the tissue's own curl
    // bends it (the roll's tuck is now the spine's real flexion), and the
    // walk's forward lean is the lumbar's own pitch â€” a body leaning into its
    // stride leans in the spine, where a trunk can carry it. The neck holds
    // the skull's world pitch and carries the cervical curl.
    const curl = () => clamp((f.spine.l || 0) + (f.spine.t || 0), 0, 0.5);
    // THE CHEST IS HELD UPRIGHT IN THE WORLD, not just parallel over the
    // pelvis: a follower-only lumbar turned every thoracic reaction into a
    // pelvis-pitching impulse and the trunk toppled as a double pendulum.
    // The spineUp term is the erector's own righting against absolute
    // upright; the pelvis's pitch rides the legs, the chest's rides here.
    // THE CHEST IS HELD UPRIGHT IN THE WORLD while standing: the follower
    // term alone turned every thoracic reaction into a pelvis-pitching loop
    // (the pelvis tips back, the follower folds the chest forward after it,
    // the reaction tips the pelvis further); the spineUp term is the
    // erector's own righting against absolute upright, and it is what breaks
    // that loop. IN A STRIDE the world hold becomes the pelvis's
    // destabiliser: the erector's reaction is a torque applied to a pelvis
    // that is mid-swing the lightest loaded link in the chain, and the trunk
    // bought its uprightness with the pelvis's spin. The stride's trunk
    // therefore holds its POSTURE on the pelvis (the lumbar carries the
    // curl and the lean, the pelvis's pitch belongs to the stance leg and
    // the COP), and the world righting returns the frame the stride ends.
    //
    // THE STRIDE'S OWNER OF TRUNK PITCH IS THE PELVIS. The pelvis is the
    // one body whose pitch the stride must pivot â€” a pelvis chained upright
    // through its stance thigh cannot travel over its own foot, and every
    // unlock attempt that left the thorax's world hold in charge traded the
    // march's stability away, because the thorax's hold spends its reaction
    // on a pelvis mid-swing is the lightest loaded link in the chain. So in
    // THE SPINE OWNS THE PELVIS'S PITCH, BOTH STATES. The stride's lumbar
    // target was 0 - the posture rode the pelvis and nothing servod the
    // pelvis's world pitch at all (the stance leg's capped hip offsets were
    // the only channel), and the fold ran away: measured, a walking body's
    // root went -0.02 -> -1.5 inside its first second of stride under every
    // pin (Tend, Submit, free), every class once the walk was honest. The
    // erector spinae hold the pelvis's pitch - the same servo the standing
    // law already runs, the trunk's musculature through the spine chain:
    // the pelvis's world-pitch error feeds the lumbar's rel target, the
    // erector's reaction is a torque on the pelvis, and the planted leg's
    // hip strategy (hipCor, below) takes the dynamics. The chest's own
    // counter-lean is the visible cost, as it is in a real body.
    // (old->new: the stride's lumbar target 0 -> the standing law's
    // (pi/2 - root.a) + spineUp*(pi/2 - thorax.a).)
    pd(this.lumbar, KP.spine, MUSCLE_TORQUE.spine,
      () => {
        // THE DEEP RISE'S OWN HOLD. Between the rock's windows a spun
        // trunk's standing-law ask saturates its clamp into a 700 N*m
        // motor (measured, the spin ran on between windows): deep in the
        // heap the lumbar holds neutral, in the window it holds only the
        // aimed crunch - the rock's one bounded driver.
        if (this.rising) {
          const pw4 = ((this.root.a - Math.PI / 2 + Math.PI) % (2 * Math.PI) + 2 * Math.PI)
            % (2 * Math.PI) - Math.PI;
          if (Math.abs(pw4) > 1.95) {
            // THE RAW REL, NEVER ZERO: a neutral ask is a 700 N*m spring on
            // a spun heap (measured, the lumbar alone wound the trunk to w
            // 81 - the pelvis's own inertia is a kilogram-metre and the
            // spring slams it every frame). The flail's hold is the servo's
            // silence: the present rel, kd damping only.
            if (this.rollSled) return clamp(this.riseCrunch || 0, this.lumbar.min, this.lumbar.max);
            return (this.flailHold && this.riseFlail)
              ? clamp(this.flailHold.lumbar, this.lumbar.min, this.lumbar.max)
              : this.lumbar.phi();
          }
        }
        return clamp((Math.PI / 2 - this.root.a) + PHYS_GAINS.spineUp * (Math.PI / 2 - this.thorax.a)
        - facing * (curl() + PHYS_GAINS.lean * (f.lean_cmd || 0)
          + (this.gaitOn ? PHYS_GAINS.gaitLean : 0))
        + facing * (this.balLean || 0)
        // THE ROLL'S CRUNCH: the roll's own muscle. The launch's
        // injected spin measured eaten by the contact solve every frame
        // (w read ~0 one step later, the heap unmoved) - a velocity the
        // solver can see is dead on arrival. The honest driver is the
        // trunk's own muscle: the lumbar's crunch biases the thorax's
        // rel hold, and the reaction pair on the pelvis is a real
        // torque the floor's friction must answer.
        // the crunch is a gentle rock: the bias 0.7 measured violent
        // (the rock's rate 19 rad/s on a one-crest trunk) - 0.2 asks
        // the crest's tip-over without slamming it. The window's own
        // branch above carries the crunch; the standing law adds none.
        , this.lumbar.min, this.lumbar.max);
      },
      () => relW(this.lumbar));
    pd(this.cervical, KP.neck, MUSCLE_TORQUE.neck,
      () => (Math.PI / 2 - this.thorax.a) - facing * clamp(f.spine.c || 0, 0, 0.4),
      () => relW(this.cervical));

    this.hipT = [0, 0]; this.kneeT = [0.05, 0.05]; this.ankleT = [0, 0];
    this.crouchKneeOff = [0, 0]; this.sCrouchMag = [0, 0];
    this.copBiasRun = [PHYS_GAINS.stance.copBias, PHYS_GAINS.stance.copBias];
    this.leanGain = [0, 0]; this.comX = null;
    this.aimW = [null, null]; this.bendW = [0.34, 0.34];
    this.balance = 0;
  }

  // ---- the muscle program: the channels' targets, read per frame ---------
  program(dt = 1 / 120) {
    const f = this.f, b = f.body, facing = f.facing;

    // THE LEGS' DRIVE â€” the hip's swing from the stance leg's extension, the
    // knee and ankle releases the old schedule ran. command() owns the
    // schedule (nerve latency is the body's own clock); the muscles own the
    // angles. A lifted leg tucks (knee 0.9, ankle 0.55, the old numbers); a
    // planted leg extends into the floor and pushes.
    // THE BALANCE: the trunk's lean rides the hip's target (the hip
    // strategy â€” the correction's torque pairs across the hip and the
    // reaction runs down the planted chain into the floor), and the COM's
    // line over the support rides the stance ankles (the ankle strategy â€”
    // the CoP chases the COM). Both read the honest centre of mass.
    const lean = this.root.a - Math.PI / 2;
    const com = this.com();
    let sx = 0, sn = 0;
    for (let i = 0; i < 2; i++) {
      if (!f.feet[i].planted) continue;
      const heel = this.soles[i][0].point(), toe = this.soles[i][1].point();
      sx += (heel.x + toe.x) / 2; sn++;
    }
    const eX = sn ? com.x - sx / sn : 0;
    // the COM's own rate over the support: the strategy's damping term â€”
    // the pendulum mode of a standing body is otherwise near-undamped
    const comV = (com.x - (this.comX ?? com.x)) / dt;
    this.comV = comV;   // the extensor's meter reads the pace live
    this.comX = com.x;
    // THE PASSAGE'S OWN PACE, MEASURED. The COM's instantaneous rate rides
    // the vault: measured through the stride, the COM swings +/-1 m/s about
    // its mean travel while the passage itself advances a fraction of that
    // â€” every controller that keyed on |comV| read the vault's phase, not
    // the walk's pace (the earned cadence shortened the swing at the vault
    // peaks - exactly when the catch needs the time - and the lift's pace
    // gate stalled on the same swings). The low-passed travel rate is the
    // walk's own speed; the vault's oscillation averages out of it
    // (new: paceLP, an LP at 0.3 s on comV, the mean travel the passage
    // actually keeps).
    this.paceLP = this.paceLP == null ? comV
      : this.paceLP + (comV - this.paceLP) * Math.min(1, dt / 0.3);
    let svx = 0, sn2 = 0;
    for (let i = 0; i < 2; i++) {
      if (!f.feet[i].planted) continue;
      svx += this.legs[i].foot.vx; sn2++;
    }
    const vRel = sn2 ? comV - svx / sn2 : 0;
    // THE STAND'S BALANCE READS THROUGH ITS OWN LOW-PASS. The COM's offset
    // and rate over the support are frame differences off a contact solve
    // whose corners load and unload every substep: read raw they swing
    // +/-0.3 m and +/-5 m/s inside 10 ms, and the balance channels slammed
    // clamp to clamp at ~10 Hz until the body bucked itself off the floor
    // (measured, apollo's root.w swung -1.5 -> +2.7 -> -5.8 -> +9.4 in the
    // first quarter second). An 80 ms LP keeps the strategy's own bandwidth
    // and drops the contact noise. (new with the stand's balance fix.)
    const lp = (cur, v) => (cur == null ? v : cur + (v - cur) * Math.min(1, dt / 0.08));
    this.eXLP = lp(this.eXLP, eX);
    this.wLP = lp(this.wLP, this.root.w);
    this.vRelLP = lp(this.vRelLP, vRel);
    this.balance = eX;
    this.rollRel = [0, 0];
    this.biasRel = [1, 1];
    const act = f.last_act;
    // the walk's direction: the body moves along a.x, the stance leg's push is
    // the thigh extending against the planted foot, the swing leg's swing is
    // the thigh flexing forward. The sole's friction holds the foot; the
    // extension's reaction is what carries the mass â€” that is the whole walk.
    // A.X IS WORLD-SIGNED (the brains write "the foe is at +x, walk at +x"),
    // so the passage's sign folds the facing in HERE, once, and every
    // consumer reads honest: the hip targets enter the world as
    // facing*hipT, the passage's direction (walk, line ~1113) and the
    // COM-over-sole offset (offRem) are world lengths, and the ankle's
    // push leaves as facing*ankleT. The sign used to be bare sign(a.x):
    // written when the stick was facing-local, it made every body facing -x
    // stride AWAY from its own walk command â€” measured in the ring, both
    // titans of a bout backed off each other from the bell (jupiter +0.4 m/s
    // at a -0.35 stick), the gap ran 3.1 -> 6.4 m, no line was ever in
    // reach, the hands never committed, and the fight starved the loop's
    // chemistry cold (arousal 0 on 90% of frames). The weight channel made
    // this exact facing-local mistake once already (body.js, the wc/go
    // split: "a keyboard never noticed, a bot did"); this is its last copy.
    const go = f.last_axes ? f.last_axes.x : 0;
    const goSign = Math.abs(go) < 0.05 ? 0 : Math.sign(go) * facing;
    // THE PHASE'S LEG MAP MIRRORS WITH THE FACING. The legs' anatomical
    // fore/aft assignment flips with the facing (leg 1 is the AFT sole on
    // a +x-facing body and the FORE sole on a -x one - measured, apollo v
    // apollo at the bell: f0's sole-1 center sat AFT of its sole-0, f1's
    // FORE), but the stride's phase-to-leg map did not: the windows
    // (pass-over/closing/swing/landing), the lift's leg choice, and the
    // lift's jump all read the raw leg index. Measured (probe-mirror,
    // apollo v apollo, both sides driven forward): at t 0.05 the +x
    // body's weight already rested on its next-stance sole (the early
    // lift jumped, the swing opened, the walk ran 4.5-8 s) while the -x
    // body's machine asked it to stand on its FORE leg with its weight
    // still AFT - the lift's window shut, the phase crawled through the
    // closing for 0.2+ s, the closing drive's own reaction pumped the
    // fold (e -0.008 -> -0.36 inside the crawl), the capture froze a
    // footfall the body then walked past, the hips slammed to their
    // +/-0.42 stops, and the body tumbled - every facing -1 forward walk
    // dead by 0.8 s in every class, while the same walk on the +x body
    // ran the full bout. The swap mirrors the phase's leg map: leg i's
    // real phase is the phase of its mirrored index.
    // (old->new: the phase-to-leg sites read the raw leg index -> the
    // facing-mirrored index i^legSwap.)
    const legSwap = facing < 0 ? 1 : 0;

    // THE GAIT IS THE PROGRAM'S OWN, AND IT IS A SWEEP. A stride is not a held
    // offset â€” a leg held at full extension would pour its whole reaction into
    // the trunk's pitch and tip the body over its own heels. A real stride
    // sweeps: the stance thigh travels from heel-strike (forward, flexed) to
    // toe-off (back, extended) over its stance, the swing thigh carries back
    // to forward through the air, and the two hips' pitch reactions alternate
    // instead of adding. The gait phase drives both legs off one clock, the
    // swing lifts the sole on the fighter's own planted bookkeeping, and the
    // explicit foot keys still own a lift when the body asks for one. A roll,
    // a grip, a fall or a snare keeps the feet to themselves.
    const a = f.last_axes || {};
    const manual = !!(a.lf || a.lk || a.rf || a.rk);
    // THE FOOT KEYS OWN A LIFT INSIDE THE GAIT. The gaitable check read the
    // keys as MANUAL and switched the whole stride off - the exact reading
    // this block's own design comment names and rejects ("the explicit
    // foot keys still own a lift when the body asks for one"). Measured on
    // the driven walk (the sim's own band shape: held stick, alternating
    // keys): with the gait switched off the manual drive carried no
    // balance machinery at all - the key beats' 0.06 s gaps let the gait
    // flicker on and off (gaitOn 1 at t 0.50 inside a manual walk), the
    // swing's 0.55 toe-point leaked onto planted legs (both ankles asked
    // 0.57 mid-stance, the heels lifted, the support died), the pelvis
    // spun at -10 rad/s by t 0.5, the legs windmilled to -7.3 rad against
    // targets 0.42 off the hang, and travel netted -0.02 m against the
    // band's own 2.7 m ask. The keys now own their lift WITHIN the
    // stride: the gait keeps its stance controller and its catch, and a
    // key's lift jumps the phase to that leg's own swing window (the
    // key-lift jump below) - the stride's clock yields to the body's own
    // beat, the way the lift's state already yields to the controller.
    // (old->new: gaitable !manual -> the keys ride the gait; the key
    // lifts drive the phase, the non-gait branch stays for the gaitless
    // states.)
    // THE RECOVERY'S OWN STRIDE LIVES PAST THE GATE. The stride's own gate
    // locked the machinery out past 1.1 - and measured, a fresh landed
    // stand's lean sits at wrapped pitch ~1.95: the recovery's granted
    // strides could never run, the soles never marched, and the body froze
    // at its lean. The recovery's own grant opens its own window (the
    // pitch's past-gate band to 2.0); the walk's own gate keeps its line.
    const gaitable = (goSign !== 0 || this.recovery > 0) && !f.ko && !(f.down > f.clock) && !f.roll
      && (Math.abs(this.root.a - Math.PI / 2) < 1.1
        || (this.recovery > 0 && Math.abs(this.root.a - Math.PI / 2) < 2.0))
      && !(f.grapple && f.grapple.phase === 'grip');
    const lt = b.lift_time || 0.10;
    const SWING_SHARE = 0.25;                // the swing's share of the stride
    const CLOSING_SHARE = 0.15;              // the closing step's share (new)
    // THE CADENCE IS EARNED. A fixed 0.4 s swing caps the stride's speed at
    // the hip's own reach divided by the cycle: the band's pace needs a
    // quicker stride than a beginner's. The swing's duration shortens as
    // the body's own forward velocity demonstrates the gait can carry it â€”
    // a walker lengthens nothing she cannot land â€” down to the old lt*1.5
    // at a run. THE KEY IS THE PASSAGE'S PACE, NOT THE VAULT'S PHASE: the
    // instantaneous |comV| is the vault's own +/-1 m/s oscillation about
    // the mean travel (measured), so the old key shortened the swing at the
    // vault's peaks - exactly when the catch needs the whole swing to
    // deliver the footfall - and left it long in the vault's troughs. The
    // earned cadence reads the low-passed travel rate: the mean pace the
    // passage actually keeps earns the quicker stride (old->new:
    // strideQuick's key |comV| -> |paceLP|, the same clamp).
    const strideQuick = clamp(1 - Math.abs(this.paceLP ?? comV) / 2.0, 0.3, 1);
    const SWING_T = lt * 4 * strideQuick;    // the swing's own duration
    const T = SWING_T / SWING_SHARE;         // one full stride cycle
    if (gaitable) {
      // a stride STARTS with both legs mid-pass-over, the COM centered
      // the start phase: one leg opens its closing, the other its
      // pass-over â€” both feet planted, neither in its swing window
      if (!this.gaitOn) { this.gaitOn = true; this.gaitPhase = 0.5; this.gaitTime = 0; this.holdTime = 0; }
      this.gaitTime += dt;
      // THE KEY'S LIFT IS THE BODY'S OWN BEAT. A foot key that lifts a
      // planted leg asks for that leg's own swing now: jump the phase so
      // the key's leg enters its swing window - the stride's clock yields
      // to the body's own beat, the same yielding the lift's state gives
      // the controller. The jump reads the key's lift ONCE (the planted
      // -> lifted edge; body.js's own lift handling unplants the foot
      // before physique.step sees it), so a held key does not re-jump the
      // phase every frame.
      this._wasP = this._wasP || [f.feet[0].planted, f.feet[1].planted];
      for (let i = 0; i < 2; i++) {
        const keyLift = !!(i === 0 ? (a.lf || a.lk) : (a.rf || a.rk));
        const phI = (this.gaitPhase + ((i ^ legSwap) ? 0.5 : 0)) % 1;
        const inSwing = phI >= 0.65 && phI < 0.90;
        if (keyLift && !f.feet[i].planted && this._wasP[i] && !inSwing
          && Math.abs(this.root.a - Math.PI / 2) < 1.1) {
          this.gaitPhase = ((0.65 - ((i ^ legSwap) ? 0.5 : 0)) % 1 + 1) % 1;
        }
        this._wasP[i] = f.feet[i].planted;
      }
      // THE BALANCE'S OWN STEP. A stride running through a topple could not
      // arrest it (measured, an armed jupiter's draw pitched the walking
      // body to -1.04 with the stride still on and the stance's own damper
      // outrun; the gate then locked the falling stride out at 1.1 and the
      // body went down to stay down). The recovery is the key-lift's own
      // mechanism with the BALANCE as the key: past a lean the COP cannot
      // brake and still falling, the stride's clock yields and the rear
      // leg - the one on the fall's own side - takes its swing NOW, the
      // capture planting its footfall where the COM's travel asks. A
      // 0.6 s cooldown keeps the yield from re-firing every frame.
      {
        const pitchE = Math.abs(this.root.a - Math.PI / 2);
        if (pitchE > 0.7 && pitchE < 1.1 && Math.abs(this.root.w) > 0.9
          && (!(this.recJumpT > 0) || this.gaitTime - this.recJumpT > 0.6)) {
          const rear = (f.feet[0].x * f.facing < f.feet[1].x * f.facing) ? 0 : 1;
          this.gaitPhase = ((0.65 - ((rear ^ legSwap) ? 0.5 : 0)) % 1 + 1) % 1;
          this.recJumpT = this.gaitTime;
        }
      }
      // THE LIFT IS A STATE, NOT A CLOCK. The phase proposes; the COM
      // decides: the lift fires when the measured offset from the sole
      // that will carry the next swing's load is inside the MEASURED
      // recoverable window (the envelope the march's own successful lifts
      // defined: |offRem| < 0.07 m; the pace gate kept though the data
      // shows it nearly irrelevant), and gated on the closing foot's own
      // DELIVERED CONTACT â€” a sole is closed when it touches the floor at
      // its delivered position, not when a phase says so. Until then the
      // phase clock itself is held (the dwell lives as long as the state
      // needs, to a 0.6 s ceiling so a stalled state cannot stall the
      // walk). The clock yields to the controller; it does not own the
      // lift.
      const ph0pre = (this.gaitPhase + (legSwap ? 0.5 : 0)) % 1, ph1pre = (this.gaitPhase + (legSwap ? 0 : 0.5)) % 1;
      const liftLeg = ph0pre > ph1pre ? 0 : 1;
      const stLeg = 1 - liftLeg;
      const soleSt = (this.soles[stLeg][0].point().x + this.soles[stLeg][1].point().x) / 2;
      const travel = goSign * facing;
      const offRem = (com.x - soleSt) * (travel || 1);
      const closerFace = Math.min(
        this.soles[liftLeg][0].point().y, this.soles[liftLeg][1].point().y);
      const liftInWin = Math.abs(offRem) < 0.07 && closerFace < 0.02
        // THE PACE GATE STARVED THE WALK ITSELF. The gate's last conjunct
        // (|paceLP| < max(0.4, vdes)) measured the travel rate against a
        // fixed floor - but the passage's own plan is what raises the
        // pace: the COM's ramp drags the body toward the sole at the
        // plan's rate, the COM crosses the lift's +/-0.07 m window at the
        // pace that crossing takes, and measured, jupiter's crossing ran
        // 0.40-0.46 m/s - a hair past the gate's 0.4 floor - so the gate
        // refused the lift on the very frame the window was open, the
        // pace kept climbing (no step, the momentum and the topple carry
        // the COM past the sole at 0.7-1.5 m/s), the window never opened
        // again, and the body folded over its own feet: root -0.02 ->
        // -1.5 inside 1.2 s with the phase held at 0.63 the whole time.
        // The gate's own comment already recorded the data calling it
        // nearly irrelevant; what it guards - a lift into a fall the
        // stance cannot catch - is owned by the capture itself, whose
        // plan is solved for the moving COM (com + comV/omega, unclamped
        // in lead) and bounded by the reach disc the leg can deliver. A
        // walker lifts INTO her pace; the catch catches it. (old->new:
        // the lift's pace gate |paceLP| < max(0.4, vdes) -> removed, the
        // capture's reach disc owns the bound.)
      const phL = (this.gaitPhase + ((liftLeg ^ legSwap) ? 0.5 : 0)) % 1;
      const closingDone = phL >= 0.63;
      // THE LIFT'S WINDOW CANNOT DEADLOCK ON A RECEDING COM. The window
      // waits for the COM to arrive over the stance sole - but the
      // closing drive's own reaction can run the COM PAST the window
      // before the gate ever samples it inside, and then the wait has no
      // end: measured (probe-lift, susanoo v jupiter), offRem sat at
      // -0.105 the frame the close's own window opened (already outside
      // the +/-0.07), receded monotonically to -0.92 while the phase
      // held at 0.634 for the hold's whole 0.6 s ceiling, the closing
      // drive stayed live through the stall, and the stalled reaction
      // pumped the fold (e -0.001 -> -0.53 inside the stall; the swing
      // opened at the ceiling's edge with the COM 0.6-0.9 m past the
      // sole at 1.17 m/s, beyond any catch). The body's own answer: the
      // closing foot's unload is the lift's own trigger - a real walker
      // lifts the trailing foot when it is flat and unloaded, not when
      // her COM arrives over the other - so when the close is delivered,
      // the foot is unloaded, the COM sits OUTSIDE the window and is
      // RECEDING from it, the lift is overdue and fires: the swing's own
      // capture, which reads the COM's real momentum rather than the
      // plan's frame, takes the stumble's catch. (old->new: the lift's
      // only trigger |offRem| < 0.07 -> the same OR the overdue arm
      // closingDone && closerFace < 0.02 && |offRem| > 0.07 && receding
      // 5 frames.)
      // THE OUTSIDE WINDOW IS THE STALL. The old count read the offRem's
      // own RECEDE - and measured on a fresh landed stand, the COM sits
      // STATIC 0.2 outside the sole line (the offRem constant, the
      // product zero, the count reset every frame) - the overdue arm
      // never fired, the lift's hold held the phase at 0.63 for whole
      // windows, and the body froze at its lean with the soles never
      // marching. The honest count: the offRem's own frames OUTSIDE the
      // window, receding or static - a stall is a stall.
      this._offRec = Math.abs(offRem) > 0.07 ? (this._offRec || 0) + 1 : 0;
      this._offRemP = offRem;
      const liftOverdue = closingDone && closerFace < 0.02
        && Math.abs(offRem) > 0.07 && this._offRec > 5;
      const liftReady = liftInWin || liftOverdue;
      // THE PLANT IS A STATE TOO. The phase proposes; the foot decides: a
      // landing-window foot plants when its sole is at or above the floor
      // AND its swing pose has converged onto the planted pose (the ankle's
      // relative angle within 0.12 of what the planted ankle's own target
      // asks) AND it is not slamming down. Until then the phase clock is
      // held (the same dwell discipline as the lift, the same 0.6 s
      // ceiling â€” at the ceiling the clock plants the foot anyway, its
      // fallback). Measured without the gate: the plant fired at ph=0.90 on
      // a foot whose swing pose sat 0.67 rad from the planted pose, the
      // plant frame flipped the ankle from a 1/16-strength servo to full
      // stance stiffness across that gap, the torque spike drove the sole
      // flat through its own corners, and the first contact read ~2700 N â€”
      // a slam from bookkeeping, not from impact.
      let landPending = false, landReady = true;
      for (let li = 0; li < 2; li++) {
        const phLi = (this.gaitPhase + ((li ^ legSwap) ? 0.5 : 0)) % 1;
        if (phLi >= 0.90 && !f.feet[li].planted) {
          landPending = true;
          const lowLi = Math.min(this.soles[li][0].point().y, this.soles[li][1].point().y);
          const relLi = this.legs[li].foot.a - this.legs[li].shank.a;
          // THE GATE MEASURES THE POSE THE ANKLE ACTUALLY HOLDS. The old
          // shank-blind form (pi/2 - facing*ankleT) was the ankle's whole
          // law when the target ignored the shank; the flat-sole swap made
          // the held pose shank-tracked (the same minus the shank's live
          // tilt), and measured, the gate's blind constant sat 0.13-0.37
          // rad from the servo's real target â€” the foot stood ON the plane
          // with a small vy and the gate still refused it while the phase's
          // 0.6 s ceiling burned and the body pitched forward past the
          // catch (old->new: the plant gate's wantLi pi/2 - facing*ankleT
          // -> the same minus (shank.a + pi/2), the held form itself).
          const wantLi = (facing > 0 ? Math.PI / 2 : -Math.PI / 2) - facing * this.ankleT[li] - (this.legs[li].shank.a + Math.PI / 2);
          if (!(lowLi >= -0.005 && Math.abs(relLi - wantLi) < 0.12
            && Math.abs(this.legs[li].foot.vy) < 0.3)) landReady = false;
        }
      }
      let hold = false;
      // THE HOLD OWNS THE CLOSING'S WAIT, NOT THE SWING'S RUN: once the
      // lifted leg's own swing window is open (phL >= 0.65) the lift has
      // fired and the dwell's purpose is served ï¿½ measured, the hold kept
      // freezing the phase at the swing's own start (sSw stuck at 0.11 for
      // the hold's whole 0.6 s ceiling), the swing lost a third of its
      // cycle, and the descent never got the time to deliver the footfall
      // (old->new: liftHold = !liftReady && closingDone ->
      // ... && phL < 0.65).
      const liftHold = !liftReady && closingDone && phL < 0.65;
      const plantHold = landPending && !landReady;
      if ((liftHold || plantHold) && this.holdTime < 0.6) {
        hold = true;
        this.holdTime += dt;
      } else if (!(liftHold || plantHold)) this.holdTime = 0;
      // an early lift: the state is ready while the closing still runs â€”
      // jump the phase so the lift's leg enters its swing now
      // THE RESCUE CANNOT WAIT FOR THE GAIT'S AGE. The jump's old
      // gaitTime > 0.3 gate measured the stride's youth, not the body's
      // state - and the fast cycle crosses the lift's window inside that
      // gate: measured, jupiter's T_eff ~0.8 s puts the COM's crossing of
      // the stance sole at t 0.2-0.26 (liftReady true, closing not done,
      // phL > 0.5 - every state condition met), the gate refused the jump,
      // the COM receded past +/-0.07 for good (offRem -0.17 -> -0.94 by
      // 1.4 s), the swing opened only at the 0.6 s hold's ceiling with the
      // COM half a metre past the sole at 0.77 m/s, no reach disc can
      // deliver that catch, and the body toppled about its planted soles
      // (the ankle's COP tops out at N*0.105 ~104 N*m; a COM 0.2 m past
      // the sole carries 208 N*m of topple the COP cannot buy back). The
      // slow-cycle body (susanoo, T ~1.6-3 s) crossed after 0.3 s, its
      // rescue fired, and it walked - the gate was a coin on the cycle's
      // own speed. The state is the condition; the ramp's own readiness is
      // inside liftReady, whose window the ramp itself drags the COM
      // through. (old->new: the early lift's gaitTime > 0.3 gate ->
      // removed, the state owns the jump.)
      // THE JUMP'S WINDOW ENDS WHERE THE CLOSING'S WINDOW ENDS. The old
      // gate cut at closingDone (0.63) - and measured on a fresh landed
      // stand, the phase sat at 0.634 the whole hold's ceiling: the
      // jump's window had JUST closed under the body it was built to
      // rescue, the lift's hold kept the phase pinned there, and the
      // soles never marched. The honest window runs to the closing's
      // own boundary (0.65).
      if (liftReady && phL >= 0.5 && phL < 0.65) {
        this.gaitPhase = ((0.65 - ((liftLeg ^ legSwap) ? 0.5 : 0)) % 1 + 1) % 1;
      }
      // THE CYCLE'S RATE EARNS ITSELF. A heavy body starts slow: the young
      // gait's cycle is stretched (the pass-over's pivot rate scales down
      // with it) until the controller's clamped authority covers the rate
      // the sweep demands, then the duration shortens with demonstrated
      // travel under the earned-cadence law (old->new: the ramp scaled
      // only the amplitude; now it scales the cycle's rate and the
      // amplitude rides the same measured authority).
      const rate = Math.min(1, this.gaitTime / 1.2);
      const T_eff = T / Math.max(1, rate);
      if (!hold) {
        const wasPhase = this.gaitPhase;
        this.gaitPhase = (this.gaitPhase + dt / T_eff) % 1;
        // THE RECOVERY STEP'S OWN BOOKKEEPING: each completed stride cycle
        // spends one of the reflex's strides; when they are spent and the
        // channel's own go is still silent, the gait yields back to the
        // gaitless law on the next gaitable read.
        if (this.recovery > 0 && this.gaitPhase < wasPhase) this.recovery -= 1;
      }
      // THE SWEEP RAMPS IN over the first dwell: the gait's targets arrive
      // whole the frame the stride starts and a stance knee told to fold
      // half a stride in one frame reacts through the shank into the sole â€”
      // the corner digs, the normal walks it back, the position jump reads
      // as upward velocity. The amplitude grows from zero across the first
      // cycle instead.
      const ramp = Math.min(1, this.gaitTime / (T_eff * 0.5));
      f.still = 0;   // a stride is not standing
      for (let i = 0; i < 2; i++) {
        const ph = (this.gaitPhase + ((i ^ legSwap) ? 0.5 : 0)) % 1;
        // THE FOUR WINDOWS (old->new: SWING_SHARE 0.25 with the closing
        // bolted after the swing -> the roles-swapped cycle: pass-over
        // [0,0.50), closing [0.50,0.65), swing [0.65,0.90), landing
        // [0.90,1.00)). THE CLOSING FOOT BECOMES THE SUPPORT: the rear
        // foot walks forward under the COM, the roles swap, and the OTHER
        // (now rear) foot lifts and swings past it. The closing always
        // overlaps the other leg's pass-over (double support); the swing
        // always overlaps the other leg's pass-over (single support, the
        // COM passing over the fixed foot). Every hip target is
        // continuous across every boundary: the foot lands ahead (+amp),
        // the pelvis passes over it during the pass-over (+amp -> -amp),
        // the closing walks it back under the body (-amp -> 0), the
        // swing carries it forward again (0 -> +amp).
        const passOver = ph < 0.50;
        const closing = ph >= 0.50 && ph < 0.65;
        const swinging = ph >= 0.65 && ph < 0.90;
        const landing = ph >= 0.90;
        const sP = ph / 0.50;
        const sC = (ph - 0.50) / 0.15;
        const sS = (ph - 0.65) / 0.25;
        // THE LIFT UNPLANTS ONCE, AT THE SWING'S OWN START: the swing
        // window's unplant ran EVERY frame of the window, so a descent foot
        // that had planted on its own state (the early plant, the plant is
        // a state not a window) was re-lifted the very next frame - measured,
        // the early plant flapped ten times across one descent (t 0.58-0.74),
        // each flap re-capturing the passage from a sole the swing had
        // already dragged 0.02-0.05 m further forward, and the perfect first
        // capture (passOff -0.010) decayed to -0.26 by the flap's end. The
        // unplant owns the LIFT (the window's opening, sS ~ 0); a foot that
        // has already swung past a third of its window and planted on its
        // own state STAYS planted (old->new: the swing window's unplant
        // unconditional -> gated on the swing's own youth, sS <= 0.3).
        if (swinging && f.feet[i].planted && !(this.swS && this.swS[i] > 0.3)) {
          f.feet[i].planted = false;
          f.feet[i].lift = 0;
          f.weight = clamp(f.weight + Math.sign(f.feet[1 - i].side - f.weight) * (b.shift_speed || 4) * dt * 2, -1, 1);
        } else if (landing && !f.feet[i].planted) {
          // the plant's own state gate, per leg: the pose converged onto the
          // planted pose, or the hold's ceiling forces the clock's fallback
          const lowLi = Math.min(this.soles[i][0].point().y, this.soles[i][1].point().y);
          const relLi = this.legs[i].foot.a - this.legs[i].shank.a;
          // the gate measures the pose the flat-sole ankle actually holds
          // (the same fix as the lift-state's landReady check above)
          const wantLi = (facing > 0 ? Math.PI / 2 : -Math.PI / 2) - facing * this.ankleT[i] - (this.legs[i].shank.a + Math.PI / 2);
          const soleCg = (this.soles[i][0].point().x + this.soles[i][1].point().x) / 2;
          const nearPlan = this.landXs == null || this.landXs[i] == null || Math.abs(soleCg - this.landXs[i]) < 1.00;
          const okPose = lowLi >= -0.005 && lowLi <= 0.05 && Math.abs(relLi - wantLi) < 0.12
            && Math.abs(this.legs[i].foot.vy) < 0.3 && nearPlan;
          if (!okPose && this.holdTime < 0.6) continue;
          f.feet[i].planted = true;
          f.feet[i].plantedAt = f.clock;
          f.feet[i].y = 0;
          f.weight = lerp(f.weight, f.feet[i].side * 0.55, 0.4);
          // THE PLAN RE-CAPTURES AT EVERY LANDING: the passage starts from
          // where the body actually stands over the foot that just took
          // the load â€” the once-at-gait-start capture had drifted from the
          // feet by stride three
          const soleC0 = (this.soles[i][0].point().x + this.soles[i][1].point().x) / 2;
          this.passOff = com.x - soleC0;
          {
            const Hp = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
            this.sweepAmp = this.sweepAmp || [null, null];
            this.sweepAmp[i] = clamp(facing * (Math.atan2(this.ankleH - Hp.y, soleC0 - Hp.x)
              - (this.root.a - Math.PI)), -0.6, 0.6);
          }
          // the catch's own honesty: a footfall short of its own plan
          // throttles the stride (the throttle's read, below)
          if (this.landXs && this.landXs[i] != null) {
            this.catchDef = Math.max((this.catchDef ?? 0) * Math.max(0, 1 - dt / 0.4),
              Math.max(0, this.landXs[i] - soleC0) / 0.2);
          }
        } else if (swinging && !f.feet[i].planted && this.swS && this.swS[i] > 0.5) {
          // THE PLANT IS A STATE, NOT A WINDOW (the lift's own principle,
          // landed for the plant): measured through the descent, the foot
          // arrives AT the capture's plan (the sole's center within ~0.01
          // of landX) at sSw 0.58-0.65 with the sole's vy inside the gate's
          // own 0.3 window - and the phase's landing window (0.90) is still
          // 0.25 of a cycle away, so the grounded, unweighted, still-swinging
          // foot SKIDED forward across the floor at 1-2.3 m/s until the
          // window finally planted it 0.2-0.37 m past its own plan, the
          // passage's next capture inherited the skid, the next lift's
          // offRem window (0.07) refused the overshot sole for the hold's
          // whole 0.6 s ceiling, and the body pitched past the stall. The
          // foot decides: a descent foot (sSw > 0.5) whose sole is on the
          // plane, flat against the ankle's own flatten-to-land target, and
          // not slamming, PLANTS NOW - the capture re-anchors at the true
          // footfall and the swing's remaining sweep loads the planted sole
          // instead of dragging it (old->new: the plant fired only in the
          // phase's landing window -> the descent's own state plants it).
          const lowE = Math.min(this.soles[i][0].point().y, this.soles[i][1].point().y);
          const relE = this.legs[i].foot.a - this.legs[i].shank.a;
          const wantE = Math.PI / 2 - (this.legs[i].shank.a + Math.PI / 2);
          const soleCe = (this.soles[i][0].point().x + this.soles[i][1].point().x) / 2;
          const nearPlanE = this.landXs == null || this.landXs[i] == null || Math.abs(soleCe - this.landXs[i]) < 1.00;
          const okE = lowE >= -0.005 && lowE <= 0.05 && Math.abs(relE - wantE) < 0.12
            && Math.abs(this.legs[i].foot.vy) < 0.3 && nearPlanE;
          if (okE) {
            f.feet[i].planted = true;
            f.feet[i].plantedAt = f.clock;
            f.feet[i].y = 0;
            f.weight = lerp(f.weight, f.feet[i].side * 0.55, 0.4);
            const soleC0 = (this.soles[i][0].point().x + this.soles[i][1].point().x) / 2;
            this.passOff = com.x - soleC0;
            {
              const Hp = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
              this.sweepAmp = this.sweepAmp || [null, null];
              this.sweepAmp[i] = clamp(facing * (Math.atan2(this.ankleH - Hp.y, soleC0 - Hp.x)
                - (this.root.a - Math.PI)), -0.6, 0.6);
            }
            // the catch's own honesty: a footfall short of its own plan
            // throttles the stride (the throttle's read, below)
            if (this.landXs && this.landXs[i] != null) {
              this.catchDef = Math.max((this.catchDef ?? 0) * Math.max(0, 1 - dt / 0.4),
                Math.max(0, this.landXs[i] - soleC0) / 0.2);
            }
          }
        }
        // the tissue's own drive scales the stride's amplitude
        const A = (b.hip_swing || 0.42) * (act ? Math.abs(clamp(act.leg[i].hip_t ?? 0, -1, 1)) / (b.hip_swing || 0.42) : 0);
        const amp = Math.min(A, b.hip_swing || 0.42) * ramp * (this.coneThrottle ?? 1);
        this.gaitAmp = amp;
        this.gaitStance = this.gaitStance || [0, 0];
        this.gaitStance[i] = swinging ? -1 : closing ? -2 : (landing ? 1 : sP);
        this.sweepAmp = this.sweepAmp || [null, null];
        const swA = this.sweepAmp[i] != null ? this.sweepAmp[i] : amp * goSign;
        this.hipT[i] = swA
          * (passOver ? (1 - 2 * sP)
            : closing ? (-1 + sC)
            : swinging ? (1 - Math.cos(Math.PI * sS)) / 2
            : 1);
        // THE CROUCH'S VAULT, the height's owner (the knee's fold reads
        // this.crouchKneeOff[i]; see the stance knee's target): while the
        // other leg swings at its planned footfall, this stance knee folds
        // the leg's span a hair short (the plan's reach deficit beyond the
        // leg's own horizontal span at the live hip height, floored at
        // 0.02 so the sole always presses, capped at 0.03, eased in across
        // the swing's first 0.6) so the hip sinks into the swing leg's
        // reach; post-plant the fold releases exp(-t/0.06) as the catch
        // knee takes the weight. Half the fold leans the THIGH back
        // (this line): with the sole pinned, a knee-only fold folded the
        // leg around the knee â€” the shank swept back, the ankle anchor
        // rose 2-3 cm, the heel lifted and the body toppled on a toe â€”
        // the vault's split sends the thigh back crouch/2, the shank
        // forward crouch/2 (the dorsiflexion the pinned ankle's own
        // closure provides), and the hip descends over the sole.
        if (f.feet[i].planted) {
          const jo = 1 - i;
          let crouch = 0;
          if (this.landXs && this.landXs[jo] != null) {
            const swJ = this.swS ? this.swS[jo] : 0;
            if (!f.feet[jo].planted && swJ > 0) {
              const Hj = this.root.point(this.hip[jo].pLocal.x, this.hip[jo].pLocal.y);
              const Ljt = this.legs[jo].thigh.len, Ljs = this.legs[jo].shank.len;
              const dNeed = Math.hypot(this.landXs[jo] - Hj.x, this.ankleH - Hj.y);
              // THE SINK IS THE STRIDE'S OWN GEOMETRY. A real stride passes
              // the pelvis over the planted leg and drops the hip ~8-10 cm
              // doing it - the vault's fold carried a 0.03 cap, a third of
              // the body's own measure, and the capture's reach disc priced
              // the footfall off the same shallow hip: the plan could not ask
              // a stride the leg could deliver at a sunk hip (measured, the
              // disc 0.36 m at the 0.03 sink against the leg's own 0.86 m
              // reach). The cap and the capture's sink are the body's number
              // now. (old->new: the vault fold cap 0.03 -> 0.10.)
              const deficit = clamp(dNeed - (Ljt + Ljs), 0, 0.10);
              const sIn = clamp(swJ / 0.6, 0, 1);
              const sEase = sIn * sIn * (3 - 2 * sIn);
              const Lti = this.legs[i].thigh.len, Lsi = this.legs[i].shank.len;
              const dts = (Lti + Lsi) - deficit * sEase;
              const cphit = clamp((dts * dts - Lti * Lti - Lsi * Lsi) / (2 * Lti * Lsi), -1, 1);
              const Hi = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
              const Ai = this.legs[i].foot.point(this.ankle[i].cLocal.x, this.ankle[i].cLocal.y);
              const dxi = Ai.x - Hi.x, dyi = Ai.y - Hi.y;
              const cphii = clamp((dxi * dxi + dyi * dyi - Lti * Lti - Lsi * Lsi) / (2 * Lti * Lsi), -1, 1);
              crouch = Math.max(0, Math.acos(cphit) - Math.acos(cphii));
              this.sCrouchMag[i] = crouch;
            } else if (this.sCrouchMag[i] > 0 && f.feet[jo].planted && f.feet[jo].plantedAt != null) {
              // THE RELEASE IS EASED, NOT EXPONENTIAL. The exponential's
              // own rate is HIGHEST the frame it starts - the fold
              // released at mag/tau = 0.5 m/s of span extension the frame
              // the catch planted, the stance knee's servo (3600 Nm/rad,
              // damped for the shank it swings, not the body it carries)
              // tracked it with overshoot, and the extension became a leg
              // press: measured, the body left the floor after its own
              // plant - both soles 0.05-0.27 m above the plane through the
              // held landing window while the planted flags said stance,
              // the hip 0.15 m past the leg's own reach, the phase clock
              // frozen waiting for a contact that was in the air. The
              // release rides the same smoothstep discipline every other
              // blend in this walk rides: its rate is zero at both ends,
              // the fold yields over 0.18 s instead of discharging in the
              // first 60 ms (old->new: the vault's release
              // mag*exp(-t/0.06) -> mag*(1 - smoothstep(t/0.18)), the same
              // magnitude, a finite initial rate).
              const sR = clamp((f.clock - f.feet[jo].plantedAt) / 0.18, 0, 1);
              crouch = this.sCrouchMag[i] * (1 - sR * sR * (3 - 2 * sR));
            }
          }
          this.crouchKneeOff[i] = crouch;
        } else this.crouchKneeOff[i] = 0;
        // the sole the COM must be over through the next single support
        const ph0 = (this.gaitPhase + (legSwap ? 0.5 : 0)) % 1, ph1 = (this.gaitPhase + (legSwap ? 0 : 0.5)) % 1;
        const nextSwing = ph0 > ph1 ? 0 : 1;
        const st = 1 - nextSwing;
        const heel2 = this.soles[st][0].point(), toe2 = this.soles[st][1].point();
        const eXst = com.x - (heel2.x + toe2.x) / 2;
        this.copX = eXst;

        // ============ THE STANCE CONTROLLER ============
        // ONE measured state â€” the COM's position and velocity, the
        // pelvis's pitch and pitch rate, the stance sole's center â€” three
        // outputs of one feedback, one owner per coupling: the COP trim
        // owns the COM's PASSAGE, the stance hip's commanded offset owns
        // the pelvis's PITCH, the swing's footfall owns the CATCH. Every
        // reference is a plan of the passage, computed from the phase â€”
        // nothing chases a target that moves with the plant. The height
        // stays owned where it is (the knee's IK hold; the extensor's
        // force task carries the load).
        // THE PASSAGE'S FRAME IS THE TRAVEL'S, NOT THE FACING'S. The old
        // walk = facing*goSign re-localized a world sign: goSign is
        // ALREADY the stick's world direction (sign(axes.x)*facing - the
        // conversion the hips' own sweep rides, the one that fixed "every
        // body facing -x strides AWAY from its own walk command"), and
        // facing*goSign = sign(axes.x) collapses it back to facing-local.
        // Measured (probe-pump/probe-lift, susanoo v jupiter): the drive
        // obeys goSign and carries the COM at +0.11->1.17 m/s while the
        // plan's frame read that same motion as BACKWARD lag - the
        // passage's ramp extended opposite the travel, the pace-deficit
        // gate read the running COM as starving (biasRel pinned 1.00 for
        // 0.9 s straight), the bias pushed into the fall it measured, and
        // every facing -1 body folded inside 1 s in every pairing while
        // its own trim accelerated the runaway. Facing +1 bodies are
        // untouched (facing*goSign = goSign there - the whole f0 history
        // stands). (old->new: walk = facing*goSign -> walk = goSign; the
        // lift's offRem frame factor facing*goSign -> goSign, the bias's
        // push-off and the vault's split ride the same travel frame.)
        const walk = goSign * facing;          // the passage's direction
        this.hipCor = this.hipCor || [0, 0];
        this.gaitMode = this.gaitMode || ['stance', 'stance'];
        this.gaitMode[i] = swinging ? 'swing' : closing ? 'closing' : 'stance';
        // THE STRIDE THROTTLES ITSELF TO ITS OWN FRICTION: a corner whose
        // correction ran to the cone's edge slipped, and the stride's
        // amplitude yields until the ground anchors it again (the closing
        // foot's slip is by design and does not throttle; a foot's first
        // 0.1 s after its own plant is the landing's load transient and
        // does not throttle either - measured, the transient's friction
        // spike ratcheted the throttle to its 0.4 floor every stride and
        // pinned the gait at 40% amplitude, which is what capped the
        // stride's length and held the COM's travel near zero). Detection
        // stays on the contact's own slipped flag: a tangential-velocity
        // test (legs[j].foot.vx * facing < -0.05) was tried and reverted -
        // the walk fell EARLIER, because the stride's real boundary
        // slides are exactly what such a test sees, and softening the
        // guard removed the protection the flag was giving. The slides
        // themselves are the next piece (the boundary moment step vs the
        // COP's lever), not the throttle's job to hide.
        const slipping = (j) => this.gaitMode[j] !== 'closing'
          && f.clock - (f.feet[j].plantedAt ?? -1) > 0.1
          && (this.soles[j][0].slipped || this.soles[j][1].slipped);
        const slipped = slipping(0) || slipping(1);
        this.coneThrottle = this.coneThrottle ?? 1;
        // THE YIELD IS PRICED BY THE CONE'S OWN DEFICIT. The flat -2/s per
        // slipped frame priced a 1.1x overspend and a 3x overspend the
        // same, and the flag itself fired on the sole's own COP rock (the
        // rotation carry the cone does not resist): measured, the stance
        // corners' honest overspends run 1.0-1.5x the budget through a
        // healthy stride, the ratchet drove the throttle to its 0.4 floor
        // within the first strides and pinned the amplitude there for the
        // whole walk. The throttle is the feedback law the design states -
        // the amplitude yields until the ground anchors the stride - so it
        // now reads the measured deficit: the substep's peak translational
        // demand past the cone, as a share of the cone (slipMax/boundRef),
        // and yields at -2/s per unit of deficit; a cone that holds yields
        // nothing and the +0.5/s recovery stands (old->new: the throttle's
        // penalty -2/s flat per slipped frame -> -2/s scaled by the
        // sole's measured cone deficit, the recovery and floor unchanged).
        // THE DEFICIT IS THE LOADED SOLE'S OWN. The raw ratio fires on an
        // unloaded sole's swing-through demand against a gravity-fallback
        // cone (measured, ratios to 15x on feet carrying nothing), and a
        // loaded sole's healthy stride bursts past the band the SOLE_SLIP
        // _BAND comment measures - the deficit is each corner's excess
        // past that band, weighted by the load share its own cone
        // capacity carries.
        const deficit = (j) => {
          const pair = this.soles[j];
          const cap = (pair[0].boundRef || 0) + (pair[1].boundRef || 0);
          if (cap <= 1e-12) return 0;
          let ex = 0;
          for (const sc of pair) {
            const w = (sc.boundRef || 0) / cap;
            ex += w * Math.max(0, (sc.slipMax || 0) / Math.max(1e-9, sc.boundRef || 1) - SOLE_SLIP_BAND);
          }
          return ex;
        };
        const ex = Math.max(
          this.gaitMode[0] !== 'closing' && f.clock - (f.feet[0].plantedAt ?? -1) > 0.1 ? deficit(0) : 0,
          this.gaitMode[1] !== 'closing' && f.clock - (f.feet[1].plantedAt ?? -1) > 0.1 ? deficit(1) : 0);
        this.coneThrottle = clamp(this.coneThrottle + (ex > 0 ? -2 * ex : 0.5) * dt, 0.4, 1);
        if (closing) {
          // THE CLOSING FOOT SLIDES BY DESIGN: the sole lies flat and
          // uncontrolled while the weight rides the other leg
          this.ankleT[i] = 0;
          this.hipCor[i] = 0;
        } else if (swinging) {
          // THE CATCH: the capture point of the same state â€” where the
          // COM will be when this swing's stance takes the load, plus
          // the pace the drive asks for â€” solved into the sweep's
          // amplitude, clamped to the hip's range.
          const legLen = this.legs[i].thigh.len + this.legs[i].shank.len;
          const dtLand = SWING_T * (1 - sS);
          const omega = Math.sqrt(9.81 / 0.9);
          const vDes = walk * PHYS_GAINS.stance.vdes * (amp / (b.hip_swing || 0.42));
          // THE CAPTURE'S OWN PROJECTION, UNCLAMPED IN LEAD. The 0.15 cap
          // was read as the COP's lever, but the lever bounds the COP's
          // shift UNDER THE SOLE at touchdown - and the capture point puts
          // the sole AT the COM's projected stop, COM over sole centre,
          // full lever both ways. The lead (xi - com.x) is a different
          // length entirely, and capping it broke the capture's own
          // arithmetic above ~0.5 m/s: at a 0.7 m/s passage the honest
          // capture point sits com + comV/omega = com + 0.21 past the COM,
          // the cap cut it to 0.15, the sole landed short of the pendulum's
          // own stop, the COM ran past its fresh support and accelerated
          // into the next stride's shortfall - the measured death spiral.
          // The plan's honest bound is the one the freeze below applies:
          // the reach disc around the landing hip, which bounds the lead by
          // what the leg can deliver (old->new: the capture's lead clamp
          // +/-0.15 -> +/-0.5, non-binding; the reach disc owns the bound).
          // THE FOOTFALL LANDS AHEAD OF THE COM'S PLANT POSITION. The old
          // lead priced the LIP's stop margin (comV/omega) and the drive's
          // own push (vDes*dtLand*0.5) but not the COM's own travel
          // through the swing - and the swing is not free: the stance
          // leg's extension drive and the vault's release keep pushing
          // while the swing runs, measured, the COM arrived at the plant
          // 0.15-0.19 m past the sole's centre against a plan that led
          // only 0.11 - the fresh support opened BEHIND the moving COM,
          // past the COP's own ~0.105 m reach, and every stride began
          // unbrakeable. A walker's foot lands ahead of her COM so the
          // support opens in front and the body walks INTO it: the lead
          // now prices the swing's own travel (comV*dtLand*0.5, the front
          // half of the swing's travel) beside the stop margin and the
          // drive's push. (old->new: the capture's lead comV/omega +
          // vDes*dtLand*0.5 -> + comV*dtLand*0.5.)
          // THE PLAN PRICES ITS OWN DELIVERY. The capture's lead asked
          // what the descent's delivery could not always give - measured,
          // the footfall landed 0.09-0.2 m short of its own plan every
          // catch, the fresh support opened behind the moving COM, and
          // the walk folded through supports it had already outrun. The
          // plan now scales its lead by the delivery's own measured
          // honesty (this.catchDef, the shortfall recorded at the plants,
          // normalized against a 0.2 m miss): the plan asks what the leg
          // delivered before, the catches land AT their plans, and the
          // support opens where the plan put it. The walk's own amplitude
          // is not throttled by this - the catch's honesty belongs to the
          // plan's ask, not the stride's intent (the amplitude throttle
          // slowed the walk-in's approach and starved the fight's close
          // passes; measured, the Realign hands' floor fell 3.4% -> 0%).
          // (old->new: the capture's lead uncalibrated -> scaled by
          // clamp(1 - catchDef*0.7, 0.3, 1).)
          const lead = (comV || 0) / omega + comV * dtLand * 0.5
            + vDes * dtLand * 0.5;
          let xi = com.x + clamp(lead * clamp(1 - (this.catchDef ?? 0) * 0.7, 0.3, 1),
            -0.5, 0.5);
          // THE PLAN MUST BE REACHABLE AT THE LANDING'S OWN HIP. The raw
          // capture point is a COM projection; the footfall is delivered by
          // a two-link leg from a hip that will have travelled (the
          // passage's own pace, the LP above) and sunk (the crouch vault's
          // fold, the same 0.10 allowance the crouch block folds to) by the
          // time it lands. A plan outside that disc is not a slower catch,
          // it is an unreachable one: measured, a plan 0.23 m ahead of a
          // hip at its full reach took the descent's straight-leg law, the
          // knee unfolded from the tuck at 4.7 rad/s and the foot stamped
          // the floor 3-4 m/s past its own ask. The freeze clamps the plan
          // into the disc the leg can actually deliver (new: the reach
          // clamp on the frozen footfall, the landing hip projected at the
          // passage's measured pace and the crouch's own fold allowance).
          {
            const Hq0 = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
            // the stride's own hip sink (see the vault's fold above; the
            // capture's disc prices the footfall at the hip the catch will
            // actually sink to; old->new: the capture sink 0.03 -> 0.10)
            const sink = 0.10;
            const HyLand = Hq0.y - sink;
            const dxMax = Math.sqrt(Math.max(0, legLen * legLen
              - (HyLand - this.ankleH) * (HyLand - this.ankleH)));
            const hipLand = Hq0.x + (this.paceLP ?? 0) * dtLand;
            // THE LEAD'S BOUND IS THE LEG'S OWN REACH, NOT A BLANKET. The
            // clamp's 0.9/0.95 haircuts capped every catch at ~0.33 m -
            // a blanket over the body's own geometry. The catch's lead is
            // the swing leg's own reserve: the leg's reach (0.86-0.88 per
            // class) minus the vertical drop the landing pose already
            // spends (the hip's landing height 0.84 over the sole's
            // clearance ankleH ~0.06 = 0.78) - the same dxMax this disc
            // already prices - with the swing leg's own tuck reserve (the
            // span ~0.5 of the reach) unfolding INTO the catch as it
            // delivers. The haircuts cut a catch the leg can make.
            // (old->new: the reach disc's 0.9/0.95 haircuts -> the leg's
            // own horizontal reach, dxMax either way.)
            xi = clamp(xi, hipLand - dxMax, hipLand + dxMax);
          }
          // THE CAPTURE'S PLAN FREEZES AT THE SWING'S OWN START. xi was
          // recomputed from the live COM every swing frame, so a descent
          // serving the plan would chase a moving target at full knee
          // stiffness - a plan is a plan: the footfall is solved once,
          // when this leg's swing opens, and the descent delivers THAT
          // footfall (old->new: landX a single shared live re-read ->
          // landXs[i], per leg, frozen at sS < 0.02).
          this.landXs = this.landXs || [null, null];
          // THE PLAN FREEZES AT THE SWING'S OWN FIRST FRAME. The old window
          // (sS < 0.02) is narrower than one frame's own phase advance: at
          // the earned cadence sS climbs ~0.022 per frame, so the swing's
          // first frame arrived OUTSIDE its own freeze window and the
          // re-capture never fired â€” the descent served the previous
          // stride's stale plan (measured, a plan 0.37 m behind a COM it
          // was supposed to catch, delivered 0.13-0.5 m past its own ask).
          // The swing's own restart is sS running BACKWARD (each swing
          // climbs to ~1 and the next opens at ~0): freeze when the
          // measured sS wraps, or when no plan exists yet (old->new: the
          // freeze window sS < 0.02 -> the sS wrap, the swing's own
          // restart).
          if (this.swS == null || this.swS[i] == null || sS < this.swS[i]
            || this.landXs[i] == null) this.landXs[i] = xi;
          this.landX = xi;

          const want = clamp((xi - this.root.x) / (legLen * (walk || 1)), -0.41, 0.41);
          // THE TOE-POINT RELEASES FOR THE LANDING. The swing's 0.55
          // toe-point is clearance for the tuck's first half; held through
          // the descent it fights the floor itself â€” measured, the sole
          // stood ON the plane while the servo still asked 0.55 rad of
          // toe-point, the ankle's rel sat 0.27 rad from the flat pose the
          // floor permits, and the plant gate's pose window (0.12) refused
          // every landing until the phase's 0.6 s ceiling burned. The bias
          // blends out over the descent's second half, the same schedule
          // the knee's fold lerp rides (old->new: the swing's ankleT 0.55
          // constant -> 0.55Â·(1 - sE), sE the descent's own eased 0.5..1
          // ramp, the same smoothstep the fold blend uses).
          const sDank = clamp((sS - 0.5) / 0.5, 0, 1);
          this.ankleT[i] = 0.55 * (1 - sDank * sDank * (3 - 2 * sDank));
          this.hipCor[i] = 0;
          this.swS = this.swS || [0, 0];
          this.swS[i] = sS;
          // THE FLOOR BACK AT THE PLAN'S OWN SCALE. The 0.25 floor was
          // the old failing capture's crutch: with the honest load reads
          // the capture's own projection is trustworthy, and measured the
          // floor OVERSHOT every footfall - the foot landed ~0.4 ahead of
          // a COM whose plan asked ~0.06, the fresh support stood ahead of
          // the body, and the body fell BACKWARD into the gap each stride
          // (the walk's inverted travel, measured: the COM drifted ~-0.1
          // m/s while the feet walked forward). The floor returns to 0.05
          // - just enough that a stalled capture still lifts a step
          // (old->new: the capture's amplitude floor 0.25 -> 0.05).
          // THE FOOTFALL MUST BE REACHABLE AT THE LANDING'S HEIGHT. The
          // capture point plans where the COM will be; the leg can only
          // deliver what its two links span from the hip's live height down
          // to the sole's plane ï¿½ measured, the plan asked 0.35 m of reach
          // where the standing leg spans 0.26-0.37, the descent's IK
          // surrendered on the over-reach, and the foot arrived 0.56 m
          // BEHIND the plan (the backward walk's own signature). The ask is
          // now clamped to the leg's live span with a 5% margin
          // (old->new: the capture's amplitude clamp asin(want) <= 0.41 ->
          // asin(want) <= the live reach's angle * 0.95).
          const Hy = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y).y;
          const spanX = Math.sqrt(Math.max(0, legLen * legLen
            - (Hy - this.ankleH) * (Hy - this.ankleH))) / legLen;
          this.placeAmp = clamp(Math.asin(clamp(want, -spanX * 0.95, spanX * 0.95)),
            0.05, b.hip_swing || 0.42) * ramp;
          // THE DESCENT'S THIGH IS THE FOOTFALL IK'S OTHER HALF. The knee
          // solve alone sets the leg's REACH; the foot's DIRECTION rides
          // the thigh's angle, and the sweep's plan was never coordinated
          // with the fold - measured, the sole landed at the plan's
          // distance in whatever direction the ballistic thigh pointed.
          // The descent solves BOTH links for the planned footfall: the
          // thigh's world angle from the standard two-link solve (phi the
          // hip-to-footfall direction, beta the thigh's share of the
          // vertex angle), read back through the hip's own rel convention
          // (old->new: the descent's thigh target the sweep's ampEff ->
          // the footfall IK's thigh angle).
          if (sS > 0.5 && this.landXs && this.landXs[i] != null) {
            const Hq = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
            const dxq = this.landXs[i] - Hq.x, dyq = this.ankleH - Hq.y;
            const Lq = this.legs[i].thigh.len, Mq = this.legs[i].shank.len;
            const dq = Math.min(Math.hypot(dxq, dyq), (Lq + Mq) * 0.995);
            const phi = Math.atan2(dyq, dxq);
            const beta = Math.acos(clamp((Lq * Lq + dq * dq - Mq * Mq) / (2 * Lq * dq), -1, 1));
            const thighW = phi + facing * beta;
            // THE HANDOFF IS BLENDED, NOT STEPPED. The footfall IK engaged
            // at sS 0.5 by REPLACING the sweep's target, and the two can sit
            // far apart the frame it fires: measured, the sweep held the
            // thigh at 0.06 rad while the IK's first ask was 0.38 â€” the
            // 0.32-rad step launched the whole leg forward at 3.8 m/s, the
            // straight leg missed the risen hip's floor and the sole
            // floated 0.05-0.14 m above the plane through the held landing
            // window, the bookkeeping planted it half a metre past its own
            // plan and the COM ran away over it. The knee's fold blend
            // already rides a smoothstep for exactly this (its own rate is
            // zero at both ends); the thigh's handoff rides the same
            // schedule â€” the IK's ask eases in across the descent's second
            // half from the sweep's own target (old->new: the descent's
            // thigh target stepped ampEff -> the IK's angle at sS 0.5 ->
            // the same angle blended in on the knee's own smoothstep).
            const sDq = clamp((sS - 0.5) / 0.3, 0, 1);
            const sEq = sDq * sDq * (3 - 2 * sDq);
            const ikT = facing * (thighW - (this.root.a - Math.PI));
            this.hipT[i] += (ikT - this.hipT[i]) * sEq;
          }
        } else {
          // THE PASSAGE (translation): the COM's progress along the sole
          // against the plan, and its pace against the plan â€” the COP
          // trims behind a COM that runs ahead of the passage, ahead of
          // one that lags. The plan starts where the body actually
          // stands.
          const soleC = (this.soles[i][0].point().x + this.soles[i][1].point().x) / 2;
          if (this.passOff == null) this.passOff = eXst;
          // THE PLAN'S RAMP MUST REACH THE SOLE. The 0.10 m ramp was
          // measured on the rock walk, whose step left the COM ~0.07 m
          // behind the fresh sole at the capture; the flat-sole mesh's
          // capture (the same xi, the same clamp) lands the sole ~0.17 m
          // ahead of the COM - measured passOff -0.15..-0.17 every stride
          // - so the old ramp's end target sat 0.07 m BEHIND the sole's
          // center: the plan never asked the COM to cross, the roll
          // release never engaged, and the lift's window deadlocked shut
          // while the trim sat at its ceiling. The ramp now covers the
          // mesh's own step and ends just past the sole's center, where
          // the roll takes the COM the rest of the way (old->new: the
          // passage plan's ramp 0.10 -> 0.22, reaching the sole's center
          // from the mesh's own capture distance).
          const off = this.passOff + 0.22 * (passOver ? sP : 1) * walk;
          const prog = (com.x - (soleC + off)) * walk;
          const vErr = (comV - PHYS_GAINS.stance.vdes * (amp / (b.hip_swing || 0.42)) * (0.25 + 0.75 * (passOver ? sP : 1)) * walk) * walk;
          // THE PASSAGE TRIM'S SIGN IS THE FLAT SOLE'S, NOT THE ROCK'S.
          // The old -kx*prog was tuned on the rock walk, where the trim's
          // ankleT drove the sole's own rock; read as a COP controller on
          // a FLAT sole it is anti-restoring - measured, prog +0.19 (the
          // COM ahead of the plan) delivered ankleT -0.06, the heel-press
          // whose COP sits BEHIND the COM and ACCELERATES the forward
          // fall, and every crossing ran away under it. The restoring sign
          // brakes a COM that runs ahead of the plan and pushes one that
          // lags (old->new: the passage trim -kx*prog - kv*vErr ->
          // +kx*prog + kv*vErr; the copDamp term keeps its sign - the
          // feet's forward slide under the COM is real and the heel-press
          // chases it correctly).
          this.ankleT[i] = clamp(PHYS_GAINS.stance.kx * prog + PHYS_GAINS.stance.kv * vErr, -0.06, 0.06) * goSign
            + clamp(PHYS_GAINS.copDamp * vRel * facing, -0.05, 0.05);
          // THE TRIM'S OUTPUT IS MIRRORED WITH THE BODY. The trim's inputs
          // are travel-frame (prog and vErr ride walk, and vRel is the
          // COM's slide over its own feet) but the ankle's servo consumes
          // the tilt facing-local: the same +ankleT that toe-presses a
          // +x-facing body heel-presses a -x one. The trim was tuned and
          // measured on forward (+x) walkers, where the mirror is
          // identity; read raw by a -x-facing body it is anti-restoring -
          // the same inversion the stand's balance already documented
          // ("the COM sat BEHIND its soles, the chase read it as ahead,
          // trimmed the TOE up"): measured here, f1 - always the backward
          // walker under the loop's spacing - folded root -0.02 -> -1.5
          // inside 1 s in every pairing while its own trim accelerated
          // every crossing, and the baseline probe at dfca5d5 shows the
          // same fold, so this is the walk's own sign, not a new one.
          // (old->new: the passage trim's ankleT raw -> *facing, and the
          // copDamp term vRel -> vRel*facing.)
          // THE COP TRIM'S BIAS. The flat-sole ankle hold pinned the
          // sole's COP at the sole's center and took the heel-toe rock with
          // it ï¿½ the base walk's own balance channel ï¿½ and measured, the
          // mesh without a replacement fell backward inside its first
          // dwell (the COM drifted behind the support, the lift's own
          // window +/-0.07 m never opened, the phase stalled at its 0.6 s
          // ceiling and the body toppled). The replacement rides the TRIM
          // PATH, not a raw torque: measured, a raw extra torque at the
          // ankle was cancelled by the flat-sole servo itself ï¿½ the servo
          // (kp 2200) holds the rel angle the extra is trying to rotate,
          // the two torques met at the cap and the net delivery was ~zero
          // while the column folded ï¿½ so the correction enters as the
          // servo's own target offset, which the servo DELIVERS. The bias
          // is the stride's own static requirement converted to radians:
          // the open-loop scan measured the walk's equilibrium between
          // 170 (backward fall) and 210 N*m (forward fall) of steady ankle
          // torque, and the PD turns target radians into torque at its own
          // KP, so the bias rides in as -facing*bias/KP.ankle (old->new:
          // the raw extra-torque channel (copK 1200, copD 120-500) ->
          // removed; stance table gains copBias 175, copKI 800 new, the
          // trim path carrying the correction).
          // THE STANCE'S ROLL RELEASE. The trim's bias owns the EARLY
          // stance's balance; the LATE stance belongs to the walk's own
          // travel: the base walk's double support rode the rear sole's
          // heel-toe roll (the blind ankle let the sole follow the shank,
          // the heel rose, the column rolled forward over the toe), and
          // the flat-sole hold glued that sole to the floor - measured,
          // the dwelled stride stalled with the COM 0.15 m short of the
          // next stance sole while the trim sat at its ceiling, because
          // two flat soles brace the pelvis and nothing travels. Once the
          // COM is 0.06 m past THIS sole's center, the sole's flat
          // correction releases over a 0.05 m window - the last stretch of
          // the stance only: measured, an early release (0.02) turned the
          // brake itself into an accelerator (the toe-press rolls the sole
          // forward and the body pivots over the toe) and the stride ran
          // past its own catch and the sole
          // rolls with the shank again - the push-off the march travels
          // on (old->new: the planted ankle's flat hold one law for the
          // whole stance -> flat while the COM is behind the sole,
          // shank-tracked roll as the COM passes over).
          const eXleg = (com.x - soleC) * walk;
          // THE FLAT BRAKE'S OWN RANGE ENDS AT THE TOE. The COP's farthest
          // forward shift is the toe corner (0.105 m from the ankle), so
          // the flat sole can decelerate a crossing COM only while the COM
          // is inside that reach - measured, a roll released at eXl 0.06
          // handed the sole to the shank while the COM still had 0.05 m of
          // brakeable arc, and the toe-press brake itself became the roll
          // (the sole rotates toe-down, the heel rises, the body pivots
          // FORWARD over the toe): past the release, NO ankle torque can
          // brake. The roll therefore waits for the toe's own edge
          // (old->new: the roll release eXl 0.06 -> 0.10, the COP's reach).
          this.rollRel[i] = clamp((eXleg - 0.10) / 0.04, 0, 1);
          // THE BIAS IS THE EARLY STANCE'S PUSH, AND ONLY THAT. The column
          // preload (the trim follower's bias) pushes the COM FORWARD -
          // right while the COM is behind the sole entering the stance,
          // poison once it crosses (measured, the bias active through the
          // crossing held the accelerator down while the chase braked and
          // every crossing ran away). The bias fades across the sole's
          // center and the chase (the COP chasing the COM, the statically
          // exact brake) owns the crossing
          // ...AND ONLY WHEN THE WALK LAGS ITS OWN PLAN. The bias at full
          // strength right after the plant killed the fresh catch's own
          // deceleration (measured: the COM's pace ROSE through double
          // support 0.19 -> 0.29 m/s with the sole 0.2 m ahead of it) -
          // the capture places the sole exactly where the pendulum's own
          // arc brakes, and the bias's push is needed only when the COM
          // lags the plan's pace. The gate is the pace deficit itself
          // (old->new: the bias's sole-position fade -> the fade AND the
          // pace-deficit gate clamp(-vErr/0.05, 0, 1)).
          this.biasRel[i] = clamp(1 - (eXleg + 0.02) / 0.08, 0, 1)
            * clamp(-vErr / 0.05, 0, 1);
          // the rolled sole is governed by the standing law's own COP
          // chase (the CoP follows the COM over the sole, ankleT =
          // 0.5*eX + 0.1*vRel in the sole's world frame) - measured, a
          // roll release that simply removed the balance channel let the
          // COM run away forward at 0.34 m/s and the stride toppled past
          // its own catch; the chase is what arrests a running COM, and its gains are priced
          // to bite while the COM is still OVER the sole: the COP can only
          // lead a COM that is within the sole's own reach, so a gentle
          // chase (the standing law's 0.5/0.1) read its brake too late -
          // measured, the COM ran to 0.53 m/s past the sole and no ankle
          // can catch a COM that far gone (old->new: the chase 0.5*eX + 0.1*vRel ->
          // 1.2*eX + 0.3*vRel, clamped +/-0.20)
          // THE CHASE READS THE BODY'S OWN FORE-AFT. The chase's terms are
          // world-x (the COM's offset over the sole, its slide rate) and
          // the ankle's tilt is facing-local: raw, a -x-facing body's own
          // chase accelerated its fall (the stand's fix documented the
          // same inversion - "the COM sat BEHIND its soles, the chase read
          // it as ahead, trimmed the TOE up"; the stride's chase is that
          // inversion's last raw copy).
          // THE CHASE READS THROUGH THE STAND'S OWN LOW-PASS. The contact
          // solve's corners load and unload every substep: the raw offset
          // and slide rate swing +/-0.3 m and +/-5 m/s inside 10 ms (the
          // stand's own measurement), the kp-2200 ankle servo slammed its
          // +/-520 N*m cap to cap at ~10 Hz and the brake averaged to
          // zero - measured here, both ankles pinned at +/-520 with the
          // sign flipping every sample through the fold while no sole
          // held a steady COP. The stand's 80 ms LP is the medicine it
          // already shipped; the stride's chase rides the same filter on
          // its per-sole offset and the stand's own vRelLP.
          // (old->new: the chase's terms raw -> *facing and LP'd: the
          // offset an 80 ms per-sole LP, the rate the stand's vRelLP.)
          this.chaseX = this.chaseX || [null, null];
          this.chaseX[i] = this.chaseX[i] == null ? (com.x - soleC)
            : this.chaseX[i] + ((com.x - soleC) - this.chaseX[i]) * Math.min(1, dt / 0.08);
          const chase = clamp(1.2 * this.chaseX[i] * facing
            + 0.3 * (this.vRelLP ?? vRel) * facing, -0.20, 0.20);
          this.ankleT[i] += this.biasRel[i] * (-goSign * this.copBiasRun[i] / KP.ankle)
            + (1 - this.biasRel[i]) * clamp(chase, -0.20, 0.20);
          // THE BIAS FOLLOWS THE BODY IT CARRIES. The stride's static ankle
          // torque is not one number: the equilibrium shifts as the soles
          // and the sweep change the column's load through the cycle. A
          // slow integral on the trunk's own lean finds it live: a backward
          // lean raises the bias (measured, a steady +100 N*m held a dwell
          // the un-biased channel lost), a forward lean lowers it ï¿½ the
          // classic trim follower under the passage's own faster trim
          // (old->new: the channel's fixed copBias -> copBiasRun[i], an
          // integral at copKI 800 N*m/(rad*s) on the lean, held within +/-150
          // of the table's copBias center).
          this.copBiasRun[i] = clamp(this.copBiasRun[i]
            + PHYS_GAINS.stance.copKI * lean * dt,
            PHYS_GAINS.stance.copBias - 150, PHYS_GAINS.stance.copBias + 150);
          // THE PIVOT (rotation): the pelvis's pitch against the
          // passage's plan, its rate damped â€” delivered as an offset on
          // the stance hip's own target, clamped to what the sole's
          // measured load can anchor (mu*N*L through the hip's own kp).
          // THE PITCH PLAN MIRRORS WITH THE PASSAGE. The plan term is the
          // vault's own forward pitch: a body striding FORWARD leans into
          // the travel, and the plan swung the pelvis one way regardless of
          // direction â€” on a BACKWARD passage (the yield's own give-ground
          // walk, Mend and Submit together a third of a fight) the plan
          // drove the pelvis's pitch the travel was already carrying, and
          // the fold ran away: measured, jupiter yielding at a +0.3 stick
          // folded root -0.02 -> -1.02 inside 0.8 s of its own stride,
          // past the gait's own upright gate, which locked the stride out
          // and left the fold permanent. The plan rides the passage's
          // direction: a backward stride's vault leans out of the travel.
          // (old->new: the pitch plan 0.12*(...) -> the same * goSign â€” the
          // body-relative travel direction; the world walk carries no body
          // frame, and the plan's pitch is a facing-local quantity.)
          const pitchFwd = -(this.root.a - Math.PI / 2) * facing;
          const pitchRate = -this.wLP * facing;
          const pitchErr = goSign * 0.12 * (2 * (passOver ? sP : 1) - 1) - pitchFwd;
          const Nsole = this.soleLoad(i);
          // THE CAP'S LEVER IS THE HIP'S OWN HEIGHT. The comment prices the
          // cap as mu*N*L through the hip's kp, but the formula divided by
          // the kp alone: a capped offset commanded hipCor*KP.hip N*m at the
          // hip joint, and the ground answers a hip torque with a horizontal
          // force of tau over the hip's own height above the sole - so the
          // full cap demanded 0.16*5000/0.86 = 930 N of ground force against
          // a mu*N sole cone of 911 N: the stance leg sat at 102% of its
          // friction before the swing's own reaction arrived, every stance
          // corner's budget ran out, and the cone throttle read a walk that
          // was over-demanded by its own controller (old->new: the pitch
          // cap's missing lever mu*N*0.9/KP.hip -> mu*N*0.9*hipH/KP.hip,
          // hipH the stance hip's live height).
          const hipH = Math.max(0.3, this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y).y);
          // THE PITCH'S CEILING IS THE MUSCLE'S OWN AUTHORITY. The clamp's
          // old 0.16 ceiling sat below the muscle's own 900 N*m / KP.hip =
          // 0.18 rad, so the stride's pitch correction was never allowed
          // the strength the body actually has: measured through the fold,
          // the strategy ran its caps at 0.04-0.13 rad (220-665 N*m)
          // against the sweep's measured 540 N*m reaction and the
          // contact-chain's +/-200-1000 N*m residue - the pelvis's pitch
          // was outbid by the stride's own reactions exactly when the
          // topple needed the hip's full moment. The friction-lever term
          // still prices the SWEEP's share (a leg-angle change is a ground
          // force, and the cone bounds it); the pitch's own righting is
          // the hip's internal pair - the muscle's moment between the
          // thigh and the pelvis, the ground only anchoring the thigh's
          // translation - so its ceiling is the muscle's, not the cone's.
          // (old->new: the pitch cap's ceiling 0.16 -> 0.18, the muscle's
          // own 900 N*m.)
          const pitchCap = clamp(WORLD.floor_friction * Nsole * 0.9 * hipH / KP.hip, 0.02, 0.18);
          this.hipCor[i] = clamp((+PHYS_GAINS.stance.kp * pitchErr - PHYS_GAINS.stance.kw * pitchRate
            + (PHYS_GAINS.stance.kc * prog + PHYS_GAINS.stance.kvh * vErr) * goSign) / KP.hip, -pitchCap, pitchCap);
        }
        // THE LANDING HOLDS THE DESCENT'S OWN POSE. The landing window's
        // hip target is the sweep's profile value (ampEff, full forward),
        // and the leg arrives at that window from the footfall IK's target
        // (the descent's blend, which points at the PLAN): measured, the
        // handoff dropped the thigh 0.29 rad backward the frame the window
        // opened, an unplanted foot still 0.05-0.14 m above the plane
        // (the vault's rise past the leg's own reach) was driven FORWARD
        // at up to 3.9 m/s while the plant gate held the phase, and the
        // sole finally planted far past its own capture. While the landing
        // leg is still UNPLANTED the descent's pose IS the landing's pose:
        // the footfall IK keeps the thigh pointed at the plan until the
        // plant's own state takes the leg (old->new: the landing window's
        // unplanted hip target the sweep's ampEff -> the footfall IK's
        // thigh angle, held to the plant).
        if (landing && !f.feet[i].planted && this.landXs && this.landXs[i] != null) {
          const Hq = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
          const dxq = this.landXs[i] - Hq.x, dyq = this.ankleH - Hq.y;
          const Lq = this.legs[i].thigh.len, Mq = this.legs[i].shank.len;
          const dq = Math.min(Math.hypot(dxq, dyq), (Lq + Mq) * 0.995);
          const phi = Math.atan2(dyq, dxq);
          const beta = Math.acos(clamp((Lq * Lq + dq * dq - Mq * Mq) / (2 * Lq * dq), -1, 1));
          const thighW = phi + facing * beta;
          this.hipT[i] = facing * (thighW - (this.root.a - Math.PI));
        }
        // ============ END THE STANCE CONTROLLER ============
      }
    } else {
      this.gaitOn = false;
      this.gaitPhase = 0;
      this.passOff = null;
      this.placeAmp = null;
      for (let i = 0; i < 2; i++) {
        const lifted = !f.feet[i].planted;
        // THE STANCE LEG EXTENDS (target below the hang: the knee-end drives
        // back against the planted sole, the friction holds, and the pelvis
        // is carried forward over the foot); the swing leg FLEXES through the
        // step. The extension's own reaction pitches the trunk back â€” that
        // pitch is what the hip strategy's lean term is for, not a sign flip.
        const drive = act ? clamp(act.leg[i].hip_t ?? 0, -1, 1) : 0;
        const swingSign = lifted ? 1 : -1;
        // THE CADENCE YIELDS TO THE GATE'S OWN REFUSAL. The loop's cadence
        // oscillation is the stride's plan; a body the gait's 1.1 gate
        // locked (the trunk past the gate) cannot take the stride, yet
        // measured, the drive kept sweeping the hips at full amplitude and
        // the trunk's lean settled at ~1.9 rad for tens of seconds - both
        // fighters bowed backward, the COM balanced over the soles, the
        // exchange's upright nobody's hold. The cadence's amplitude yields
        // as the gate's own line approaches and dies past it: the crawl
        // (the downed body's own walk) keeps its drive whole - the gate
        // owns the stride, not the crawl.
        const crawling0 = (f.down > f.clock && !f.ko) || this.rising;
        const pitch0 = ((this.root.a - Math.PI / 2 + Math.PI) % (2 * Math.PI) + 2 * Math.PI)
          % (2 * Math.PI) - Math.PI;
        const gateGive = crawling0 ? 1 : clamp((1.3 - Math.abs(pitch0)) / 0.5, 0, 1);
        this.hipT[i] = drive * swingSign * goSign * gateGive;
      }
    }

    // THE GET-UP. A body past the gait's own upright gate (|pitch| >= 1.1)
    // had no machinery that could right it: the gait's gate locks the stride
    // out past that angle, the gaitless branch's standing law holds a
    // standing pose on a horizontal trunk, and the body's fall detector
    // re-fired every settle on a trunk that would never come back up - the
    // prone body lay on the floor forever (measured, an armed bout's loser
    // at pitch -1.53, y 0.01, for 90+ s, its fall_out re-armed every 0.25 s,
    // both armed bouts ending as two crawling heaps - the "grapple that two
    // lying bodies still manage" the stand's own comment names). The design
    // already owns the floor machinery - the crawl, the get-up, the pins -
    // and the get-up is the bridge-stand the hip's own range allows: the
    // knees unfold so the soles reach the floor behind the pelvis, the hips
    // hold a braced extension (the thigh 0.55 rad behind the hang, a
    // sustained error the 900 N*m cap answers every frame), and the
    // extension's own reaction - the feet planted, the floor's friction
    // holding them - drives the pelvis up and forward until the trunk
    // crosses back under the gait's own 1.1 gate and the stride's own
    // machinery takes the body back. The kip-up (the legs kicking over the
    // trunk) is anatomic out: the hip's own limit is 0.9 rad each way of
    // the hang and a kick needs two and a half. No pose is ever written:
    // the hips and the knees' own extensor do the lifting, the same
    // muscles that walk. (new; the fall detector in body.js stands down
    // while this runs.)
    const fallen = Math.abs(this.root.a - Math.PI / 2) >= 1.1;
    const downed = f.down > f.clock;
    const gripHeld = f.grapple && f.grapple.phase === 'grip';
    // THE ATTEMPT'S OWN STATE MACHINE. The attempt starts when the body is
    // fallen and off the down timer, and runs to its own window's end (5 s)
    // or until the body stands - upright with the COM over the soles. The
    // pitch's excursions across the 1.1 gate mid-attempt are the machinery's
    // work, not the attempt's failure: the old gate required the pitch past
    // the gate EVERY frame, and the standing law's inability to hold a
    // 1.12 rad lean killed the attempt inside 0.25 s of every dip - the
    // attempts lived 0.11-0.26 s, the march's 0.4 s settle never started,
    // the soles sat at 0-150 N, and the body chained 1.8 s downs at the
    // gate boundary (measured, down 85-89% of every bout's frames).
    // (old->new: the rise's gate per-frame fallen && !down -> the attempt's
    // own state machine, started once, run to its window or a genuine stand.)
    // THE FALL IS REAL BEFORE THE RISE ARMS. A standing body's lean through
    // the fallen gate still carries its sole load (measured, the hinge
    // hold's heel at 2620 N, the lunge's unload one or two frames) - the
    // rise armed on the lean and the heap's own machinery toppled a body
    // the pad still held. The soles' quiet is the fall's own read: unloaded
    // for a fall's airtime (0.12 s), or the down timer's word.
    const soleAll = (this.soles[0][0].loadLP || 0) + (this.soles[0][1].loadLP || 0)
      + (this.soles[1][0].loadLP || 0) + (this.soles[1][1].loadLP || 0);
    if (soleAll > 30) this.soleQuietAt = null;
    else if (this.soleQuietAt == null) this.soleQuietAt = this.f.clock;
    const soleQuiet = this.soleQuietAt != null && this.f.clock - this.soleQuietAt > 0.12;
    // THE BODY'S OWN HEIGHT IS THE FALL'S WORD TOO. The soles' quiet read
    // the fall honestly while the body is airborne, but a body that knelt
    // (measured, the hinge test's shoved body at pelvis 0.067 with its
    // soles reading 43 N of thin dig-churn) never went quiet - the sole
    // load the digs see cannot tell a 43 N kneel from a stance - and the
    // rise waited forever behind a body already on the ground. The pelvis
    // below half the stance's own height is a fallen body whoever's soles
    // say otherwise. (old->new: the rise armed on soleQuiet alone -> on
    // soleQuiet OR the pelvis's own fallen height.)
    const risen = f.hip_h * 0.5;
    const riseStart = fallen && !downed && !f.ko && !f.roll && !gripHeld
      && (soleQuiet || this.root.y < risen);
    const riseRun = this.riseT > 0 && this.riseT < 5 && !f.ko && !f.roll && !gripHeld;
    // the stood criterion: upright with the COM over the soles - the
    // handoff the machinery always aimed for, and the one state the standing
    // law can hold on its own
    const stood = !fallen && Math.abs(this.eXLP ?? eX) < 0.2 && Math.abs(this.vRelLP ?? vRel) < 0.5;
    if (riseStart || (riseRun && !stood)) {
      // A FRESH ATTEMPT OWNS THE WINDOW. riseT is the attempt's own age, not
      // a lifetime total: the old init (fire when riseT was not positive)
      // left a spent window frozen at its 5 s cap, and every attempt after
      // the first was pre-expired - rising false the frame the down handed
      // over, fall_out 0.25 s later, down again. Measured (the quiet tip):
      // a body at pitch 1.15 held riseT 5.25 for the rest of the bout,
      // chaining 1.8 s downs with 0.01 s gaps. (old->new: riseT init
      // !(this.riseT > 0) -> the state machine's own fresh start.)
      if (!riseRun) this.riseT = 0;
      // THE WEDGE'S OWN BREAK. Deep in a flat heap the hip's honest
      // window (its own half-swung range) cannot bring a knee or a sole
      // to the floor while the pelvis lies on the plane - the vault has
      // no seat and no sweep can break the wedge from inside it
      // (measured, the heap frozen at pitch 2.31/4.66 through four rise
      // windows). A real body rolls onto its flank first - the roll is
      // the trunk's own mass moving, the same throw's roll the dodge
      // owns - so the rise arms one roll on a fresh attempt, aimed the
      // short way toward upright, and the vault's servo serves the pose
      // the roll hands over.
      // THE WEDGE'S OWN BREAK, ON THE TRUNK'S OWN PITCH. A heap propped
      // high (the glutes carry it, y 0.31-0.42) is still a heap: the hip's
      // honest window cannot seat a sole while the trunk sits past the
      // gate, and the servos hold their window edges against it (measured,
      // pitch 2.3 and -2.2 held through four rise windows). The roll is
      // the trunk's own mass moving - the throw's roll the dodge owns -
      // armed whenever the trunk sits deep past the gate, aimed the short
      // way toward upright, on its own cooldown; a roll that runs past
      // upright meets a counter-roll, and the vault's servo serves the
      // pose each roll hands over.
      const pitch = ((this.root.a - Math.PI / 2 + Math.PI) % (2 * Math.PI) + 2 * Math.PI)
        % (2 * Math.PI) - Math.PI;
      const rolled = this.riseRollT ?? 0;
      // THE ROLL ARMS MID-ATTEMPT. The old arm owned the attempt's first
      // frame alone (the !riseRun gate) - measured, the trunk crossed the
      // 1.8 gate 80 ms AFTER that frame, so the roll never armed and a
      // heap sitting past the gate at pitch 2.4 froze there for the whole
      // 5 s window, five attempts chained, the sustain never once
      // firing. The fallen trunk owns its roll whenever it sits deep
      // past the gate; the cooldown serializes the rolls, not the
      // attempt's own clock.
      // THE ROLL BREAKS WEDGES, IT DOES NOT DRIVE SPINS. The mid-attempt
      // re-arm plus the released sled measured as a spin motor: a heap
      // that started rolling got another +7 every 0.9 s on mu 0.02 and
      // wound to raw pitch 83 (thirteen rotations, the body drifting
      // through the floor's guards). The roll arms only into a STUCK
      // heap - the trunk's own angular velocity under 0.8 rad/s - and
      // the sustain's window dies the frame the trunk rolls free.
      // the fidget band: a heaped trunk's contacts keep its rate
      // wobbling 1-2 rad/s while wedged (measured); a real spin clears
      // 4 rad/s. Between those, the trunk is stuck enough to roll.
      // THE ROCK IS ONE CREST AND ONE MUSCLE. Three floor contacts
      // along a prone trunk (pelvis, chest, head) pin it like a
      // tripod: measured, the launch's +7 spin read ~0 one frame later
      // even with mu released - the normal impulses, not the friction,
      // were eating the rotation. Worse, the launch as a velocity pump
      // re-armed into a rolling body and wound it to raw pitch 83
      // (thirteen rotations). The honest mechanism: the heap ROCKS -
      // one crest contact carries the pivot (the chest's and head's
      // sleds stand down), mu releases, and the trunk's own muscle
      // (the lumbar's crunch) supplies a bounded torque the contacts
      // must answer. No pump, no wind-up: the torque dies at the
      // servo's cap either way.
      // THE STUCK READ IS DRIFT, NOT RATE. The instantaneous w lies: a
      // spinning trunk's rate dips under 3 at every crest (measured, a
      // bout's body wound raw pitch -149: twenty-four rotations, the
      // rock's window re-arming each dip, the fight one tumbling heap).
      // The honest read is the pitch's own drift over 0.3 s: a wedged
      // heap barely moves its angle; a spinner crosses a radian.
      if (this.risePitchAt == null || this.f.clock - this.risePitchAt > 0.3) {
        this.risePitchAt = this.f.clock;
        this.risePitchPrev = pitch;
      }
      const drift = Math.abs(pitch - (this.risePitchPrev ?? pitch));
      // the drift read alone measured blind to a SLOW spin: a crest
      // riding 0.5 rad/s passes both tests (its 0.3 s drift is 0.15) and
      // the crunch's bias kept feeding the roll - bouts measured at raw
      // pitch -149/+160 again. The honest stuck is BOTH: the drift small
      // AND the rate near zero.
      const stuck = drift < 0.15 && Math.abs(this.root.w) < 0.5;
      // THE ROCK'S WINDOW, WITHOUT ITS MOTOR. The barrel-roll measured
      // with the launch's pump live (the +7 spin re-armed each crest's
      // rate dip); the pump is gone, so the window now only releases the
      // crest (the tripod's three contacts measured pinning a prone
      // trunk flat) and rides the crunch's bounded torque. The drift's
      // read keeps the window off a spinner.
      // THE ROCK'S FAMILY OFF. Re-armed with the launch gone and the
      // crunch's gentle bias, it still measured a barrel-roll (raw pitch
      // -170/+145 across bouts) - the spin's driver is not the window
      // itself: with every gate closed (drift < 0.15 AND |w| < 0.5) a
      // fall's own tumble still sustained ~10 rad/s for the whole rise.
      // The driver is upstream (the leg servos' rel tracking of a
      // spinning trunk is the prime suspect: kp 4000 x a 0.083 rad/frame
      // drift = 332 N*m of whip torque, dwarfing the sled's 71 N*m
      // friction brake). Off until the driver is measured directly.
      const rollWin = this.riseRollT != null && this.f.clock - this.riseRollT < 0.6;
      if (!rollWin && stuck && (this.riseRollT == null || this.f.clock - this.riseRollT > 0.9)) {
        this.riseRollT = this.f.clock;
      }
      // THE FLAIL READ. Deep in the heap, or spinning away from upright,
      // the body is a tumble: every limb servo that drives in that state is
      // a motor pointed at the roll (the knee's saturated fold, the arms'
      // push, the hips' park). The flail is TONE, not silence: each joint
      // holds the rel it had when the flail armed (re-armed on a slow
      // clock), so winding the trunk against its own limbs costs torque and
      // the heap rolls as the one mass its contacts price - a silent chain
      // let the trunk wind freely about whatever member carried it
      // (measured, a body balanced on its head rolled forever: the head's
      // own w never spun, the trunk did, and no brake saw it).
      // THE FLAIL IS STICKY UNTIL THE SEAT CATCHES. A flail that released
      // at the seat band's edge handed the body back to the full machinery
      // while its soles carried nothing - the band's springs pumped, the
      // spin re-armed the flail, and every cycle ratcheted another turn
      // (measured, a heap winding 1-2 rad a second through whole bouts).
      // The flail holds until the body is genuinely caught - the pitch
      // inside the standing gate, or a sole carrying the vault's column.
      const feetDown = [0, 1].some((k) => f.feet[k].planted
        && Math.min(this.soles[k][0].point().y, this.soles[k][1].point().y) < 0.03);
      this.feetDown = feetDown;
      const caught = Math.abs(pitch) < 0.9
        || ((this.soles[0][0].loadLP || 0) + (this.soles[0][1].loadLP || 0)
          + (this.soles[1][0].loadLP || 0) + (this.soles[1][1].loadLP || 0)) > 150
        || (Math.abs(pitch) < 1.95 && Math.abs(this.root.w) < 0.4)
        || (feetDown && this.root.y > 0.5);
      // the caught gate arms the flail too, and the arm wants the fall to
      // be REAL: a standing body's lean through the fallen gate still
      // carries its sole load (measured, the hinge hold's heel at 2620 N),
      // and even its lunge's momentary unload is one or two frames - the
      // flail arms only when the soles have been quiet for a fall's own
      // airtime (0.12 s) or the down timer says the body is down
      const flailNow = !caught && (downed || soleQuiet) && (Math.abs(pitch) > 1.95 || pitch * this.root.w > 0.5
        || Math.abs(this.root.w) > 2.5
        || this.riseFlail);
      // the tone re-arms on a slow clock: a fast re-arm kept re-zeroing the
      // springs at the sagged pose and the sag's damper pumped the pelvis
      // forever (measured, the lumbar's share +10 rad/s a half-second, one
      // sign, whole windows)
      if (flailNow && (this.flailAt == null || this.f.clock - this.flailAt > 1.2)) {
        this.flailAt = this.f.clock;
        this.flailHold = {
          hip: [this.hip[0].phi(), this.hip[1].phi()],
          knee: [this.knee[0].phi(), this.knee[1].phi()],
          ankle: [this.ankle[0].phi(), this.ankle[1].phi()],
          shoulder: [this.shoulder[0].phi(), this.shoulder[1].phi()],
          elbow: [this.elbow[0].phi(), this.elbow[1].phi()],
          lumbar: this.lumbar.phi(), cervical: this.cervical.phi(),
        };
      }
      this.riseFlail = flailNow;
      // THE WINDOW CLOSES ON ITS OWN SPIN. A freed crest under a saturated
      // servo ask is a motor: measured, the window armed on a stuck heap and
      // the trunk wound through forty radians a second - the rock must free
      // the pivot only while the righting stays a rock. Past 3 rad/s the
      // tripod's own contacts eat the spin better than the sled does.
      this.rollSled = rollWin && Math.abs(this.root.w) < 3;
      // THE CRUNCH AIMS THE SHORT WAY TO UPRIGHT. The ask's sign is read on
      // the pelvis it rocks: measured, the -sign(pitch) bias drifted every
      // heap AWAY from upright (A's pitch +2.4 -> +16.8, B's mirrored -) -
      // the reaction pair lands the other way, so the aim takes the pitch's
      // own sign and dies as the trunk nears the gate so the catch owns the
      // last radian.
      this.riseCrunch = 0.2 * Math.sign(pitch) * Math.min(1, Math.abs(pitch) / 1.1);
      this.riseT += dt;
      // the rise's COM chase: the stand's own COM share (kc on the error,
      // kvh on its rate, the same measured pair) rides the hip's offset with
      // a force task's ceiling, so the soles plant where the weight is and
      // the knee's extensor (the sole's load times its lever) has its N.
      const eXr = (this.eXLP ?? eX) * facing, vRelr = (this.vRelLP ?? vRel) * facing;
      this.riseCor = clamp((PHYS_GAINS.stance.kc * eXr + PHYS_GAINS.stance.kvh * vRelr) / KP.hip, -0.35, 0.35);
      // THE MARCH. A planted target closes its own error and the push dies
      // (measured: the bridge reached its pose and the body sat in the crab
      // at pitch -2.23 for the whole window). The rise is a clocked plan
      // like the descent: the thigh's WORLD target holds the plant pose
      // (0.6 rad past straight-down on the body's own backward side) for
      // the settle, then marches FORWARD under the body - the flexion
      // sweep whose reaction on the pelvis rotates the trunk up - at
      // 0.9 rad/s up to 1.3 rad more, until the trunk is back under the
      // gait's own gate. (The first march build ran the sweep backward -
      // measured, it rolled the crabbed body flat again; the flexion is
      // the engine, the extension only sets the plant.)
      // THE MARCH'S SWEEP STOPS WHEN THE STAND CATCHES, not when the
      // trunk nears upright. The old gate held the march's own 1.1 pitch:
      // measured, the vault's lift died exactly there - the trunk leaning
      // 1.2-1.5 from upright, the thigh's sweep stopped, and no leg's
      // column could finish the rise (the trunk fell back into the heap a
      // dozen times). The gate is the stand's own criterion - the COM
      // over the soles, at rest: the sweep runs until the COM is caught,
      // then the seat holds.
      // THE SIT-UP IS A FLICK, NOT A MARCH. The march's 0.9 rad/s sweep
      // was the stride's own pace - a trunk heaped past 1.3 measured the
      // reaction too slow to cross upright (the pitch stalled at the 1.3
      // handoff a dozen bouts). A real body snaps its thighs to its chest
      // in half a second: the flick's rate 5.0 rad/s rides the hips'
      // servo reaction hard enough to rotate the trunk, and the seat
      // line's catch below 1.3 rides the landing instead of fighting the
      // roll's momentum.
      this.riseTWorld = -Math.PI / 2 - facing * 0.6
        + facing * (!stood
          ? Math.min(2.2, 5.0 * Math.max(0, this.riseT - 0.4)) : 0);
      // a rise that cannot close in five seconds is a rise the floor wins:
      // stand the fall detector back up (the honest retry) instead of
      // holding a body that has stopped making progress
      // THE STAND LANDS THE RISE. The old close held the whole 5 s
      // window: after the trunk crossed the gate and balanced (pitch
      // 0.2-0.9 held over a second, measured), the rise's parked asks
      // - the flick's parked fold, the press's sweep - kept firing into
      // a standing body and bombed the new stance at 24 rad/s. The
      // pitch's hold inside the gate for 0.4 s is the landing's own
      // fact: close the attempt there and let the standing law own.
      const upGate = Math.abs(this.root.a - Math.PI / 2) < 1.1;
      if (upGate && this.riseUpAt == null) this.riseUpAt = this.f.clock;
      if (!upGate) this.riseUpAt = null;
      if (upGate && this.riseUpAt != null && this.f.clock - this.riseUpAt > 0.4) {
        this.riseT = 5;
        // THE CAPTURE WINDOW. A rise that lands with the COM outside the
        // sole line (measured: eX 0.65 - the heap's geometry left the
        // soles ~0.6 m behind the hip) topples within ~1.5 s - the
        // standing law's own chase saturates at a 0.2-m hip shift. The
        // honest capture is the stride: the soles march under the COM
        // before the fall starts. The window lives 2.5 s or until the
        // COM is caught, and it pre-arms the recovery step below.
        this.postStandAt = this.f.clock;
      }
      this.rising = this.riseT < 5;
      // THE PUSH-UP. The hip's own range cannot fold the legs under a
      // horizontal trunk (the rel limit is measured from the trunk's frame,
      // and a horizontal trunk puts "under the body" outside the 0.9-rad
      // window - measured, the flexion sweep pegged 900 N*m into the bone
      // limit's own clamp and the crab never moved). The engine a real
      // body uses is the arms: the hands press (their own floor contacts,
      // new with the landings), the elbows straighten, and the triceps'
      // extension lifts the chest while the legs' march brings the soles
      // under the rising pelvis. THE GET-UP REFLEX: the brain's arm
      // channels read 0.2-0.3 activation on a fallen body - the push has
      // no muscle behind it (measured, the shoulders at 142 of 300 N*m
      // with the chest carrying the whole weight on the floor). The rise
      // pulses the push's own muscles to full - the reflex arc a real
      // fallen body fires. THE AIM MARCHES like the legs' plan: a planted
      // aim closes its own error and the push dies at the reach (measured,
      // the hands at 8 N with the chest carrying 1165); the shoulder's
      // world aim marches from the reach pose backward-down, the extension
      // drive whose planted-hand couple lifts the chest.
      this.riseAimW = -Math.PI / 2 + facing * (0.4 - Math.min(1.2, 0.9 * Math.max(0, this.riseT - 0.4)));
      this.aimW = [this.riseAimW, this.riseAimW];
      this.bendW = [0.05, 0.05];
      if (!this.riseFlail) {
        for (let i = 0; i < 2; i++) {
          const dl = f.tissue.muscles.deltoid[i], tr = f.tissue.muscles.triceps[i];
          if (dl) for (let s2 = 0; s2 < dl.strands.length; s2++) dl.recruit(s2, 1, dt, 20);
          if (tr) for (let s2 = 0; s2 < tr.strands.length; s2++) tr.recruit(s2, 1, dt, 20);
        }
      }
    } else {
      if (!fallen) this.riseT = 0;
      this.rising = false;
      this.riseFlail = false;
      this.flailAt = null;
    }

    for (let i = 0; i < 2; i++) {
      const lifted = !f.feet[i].planted;
      if (!gaitable) {
        // THE CRAWL'S OWN POSE. A downed body holds the hands-and-knees
        // crouch - the get-up's own launching pose - with the body's own
        // crawl drive amplified (the alternating step that walks the soles
        // forward under the COM, whose gravity moment pins every planted
        // pose a horizontal trunk can hold); the rise that follows the
        // down window launches from here, the knee folding for the step
        // and vaulting when its own sole's dig read carries.
        const crawling = (f.down > f.clock && !f.ko) || this.rising;
        if (crawling) {
          this.hipT[i] = clamp(this.hipT[i] * 2.5, -0.9, 0.9);
          this.hipCor = this.hipCor || [0, 0];
          this.hipCor[i] = this.riseCor ?? 0;
          // THE VAULT READS THE WEIGHT, NOT THE SINK. The gate asked the
          // sole's raw dig-churn to pass 150 N before the crawl's fold may
          // vault into a stand - and the digs structurally cannot see a
          // static press (the rigid chain holds the body kinematically, the
          // floor sees only the corner's own gravity sink; measured, a
          // kneeling body's soles read 43 N where the body's weight through
          // one sole is the honest 182) - so the vault never fired, the
          // knee's own target held the fold at 1.0 rad, and the body knelt
          // forever (measured, the hinge test's shoved body still folded at
          // relLi 0.87 after three hundred frames). The sole's load read
          // the law itself trusts (soleLoad, the analytic share's own
          // floor) prices the vault, gated on the sole actually touching.
          // (old->new: the vault's gate raw dig-churn -> the physique's own
          // floored sole-load read, and a touch test at the plane.)
          const vaultOn = this.soleLoad(i) > 150
            && Math.min(this.soles[i][0].point().y, this.soles[i][1].point().y) <= 0.02;
          this.kneeT[i] = vaultOn ? 0.05 : 1.0;
          this.ankleT[i] = 0;
          continue;
        }
        // the standing law: the planted leg extends into its hold, the lifted
        // leg tucks (knee 0.9, ankle 0.55, the old numbers)
        this.leanGain[i] = lean - (f.lean_cmd || 0);  // the hip's strategy rides this, plus the channel's own trunk pitch
        this.kneeT[i] = lifted ? 0.9 : 0.05 + (f.crouch_cmd || 0) * 3.2;  // a crouch is a knee fold: the channel's own verb, the physics' own answer
        // THE STAND'S COP CHASE IS THE STRIDE'S, not the gentle pair the
        // standing law kept: the stride's chase was re-measured up in the
        // gait (0.5*eX + 0.1*vRel -> 1.2*eX + 0.3*vRel clamped +/-0.20,
        // see the passage trim above) because the gentle pair read its
        // brake too late and no ankle can catch a COM already past the
        // sole â€” and standing is that same fall with both feet down.
        // Measured without this: a quiet apollo/jupiter ring ran the COM
        // to 0.89 m ahead of the support inside 1.2 s on the 0.5/0.1 pair
        // alone and both titans folded onto the floor (the "grapple" that
        // two lying bodies still manage). (old->new: the stand's chase
        // 0.5*eX + 0.1*vRel unclamped -> 1.2*eX + 0.3*vRel clamped
        // +/-0.20, the gait's own measured pair.)
        // THE STAND'S BALANCE READS THE BODY'S OWN FORE-AFT. eX and vRel are
        // WORLD-x differences; the trim and the strategy act in the body's
        // frame (ankleT tilts the sole about its facing-local toe/heel, the
        // hip offset mirrors through facing). On an -x body the world sign
        // is inverted: jupiter's COM sat BEHIND its soles (eX +0.09 world),
        // the chase read it as "ahead", trimmed the TOE up â€” measured, both
        // sole corners climbed off the plane (0 -> 0.19 m in 0.3 s) while
        // the foot's angle ran -3.11 -> -2.78, and the column rotated free
        // into the fall. (old->new: the stand's balance terms read eX/vRel
        // raw -> folded by facing.)
        // THE RIG'S LOCKS OWN THE BODY. The pad's hinge and heel locks hold a
        // distance the soft-pull converges by finite steps; the stand's balance
        // channels read the same lock's offset as a COM error and trim against
        // it â€” measured, a hinge-locked body shoved half a metre slid its sole
        // 1.4 m and pitched onto its back while the pad pulled. A lock is the
        // rig speaking: the balance stands down while one is live.
        const locked = !!(f.pad_lock_foot && (f.pad_lock_foot[0] != null || f.pad_lock_foot[1] != null));
        const eXb = locked ? 0 : (this.eXLP ?? eX) * facing, vRelb = locked ? 0 : (this.vRelLP ?? vRel) * facing;
        // under a rig lock the stand keeps its OLD gentle chase (the pair the
        // pad's own convergence was calibrated against); the fight's stronger
        // measured pair runs only where nothing else owns the body.
        // THE CHASE STAYS GENTLE ON PURPOSE. The measured stronger pair
        // (1.2/0.3) belongs to the stride, where the phase clock paces the
        // trim; read live by a standing servo it outruns the ankle's own
        // bandwidth and the muscle saturates cap to cap every frame
        // (measured, both ankles pinned at +/-520 N*m from t=0.2, the sole
        // kicked off the plane, the column toppled) â€” the stand's recovery
        // belongs to the hip strategy and the trunk lean below, and the
        // gentle pair keeps the sole's contact coherent under them.
        this.ankleT[i] = lifted ? 0.55 : 0.5 * eXb + 0.1 * vRelb;   // the sole lies flat; the stand's gentle CoP chase rides it
        // THE RECOVERY STEP. A deep lean is past the ankle's own authority:
        // the chase saturates at its 0.20 clamp while the COM keeps running
        // past the sole, and the one honest answer left is a step - the
        // stride's own capture, fired by the BALANCE and not by the
        // channel's go (measured, an armed jupiter's draw toppled it to a
        // -0.92 lean with the AI mid-draw and its go silent; the gait's
        // own gate would have taken the recovery, the go check refused it,
        // and the body fell flat to stay there). The reflex grants the
        // stride two cycles; the capture plants the footfall where the
        // COM's own travel asks, the catch takes the lean back, and when
        // the cycles are spent the gait yields to the gaitless law again.
        // (new; the fall detector's down state and the get-up's rise stay
        // the deep-fall's answer - this is the lean's.)
        // THE CAPTURE'S PRE-ARM. The window's own measure: a landed rise
        // whose COM sits outside the sole line is already falling - the
        // recovery arms BEFORE the lean, not after (the old gate wanted
        // the lean 0.5-1.05 AND w > 0.9: it fired mid-fall, too late for
        // the two cycles' reach). The post-stand toppling measured: the
        // pitch ran 0.2 -> 2.2 in half a second, the soles never moving.
        // The toppling's own rate is the honest trigger: the pitch GROWING
        // (the rate's sign riding the lean's sign) past a lean the ankles'
        // own chase cannot hold. A walking body's pitch oscillates past
        // 0.25 with the rate riding BACK toward zero - it never arms.
        const pitchNow = ((this.root.a - Math.PI / 2 + Math.PI) % (2 * Math.PI) + 2 * Math.PI)
          % (2 * Math.PI) - Math.PI;
        const running = pitchNow * this.root.w > 0.05;
        const capArm = this.postStandAt != null && this.f.clock - this.postStandAt < 2.5
          && Math.abs(this.eXLP ?? eX) > 0.28;
        // THE CAPTURE'S PRE-ARM RIDES THE WALK TOO. The gaitOn gate kept
        // it dead: measured, rec stayed 0 through whole bouts and the
        // fresh stand's eX 0.65 went uncaught because a post-rise body
        // walks. The capture arms whether the gait is on or off; the
        // lean's own detector keeps its stand-only gate.
        if (!(f.down > f.clock) && !f.ko && !f.roll
          && !(f.grapple && f.grapple.phase === 'grip')
          && (capArm || (!this.gaitOn
            && Math.abs(pitchNow) > 0.3 && Math.abs(pitchNow) < 1.05
            && Math.abs(this.root.w) > 0.9 && running))) {
          this.recovery = 2;
        }
        if (Math.abs(this.eXLP ?? eX) < 0.18) this.postStandAt = null;
        // THE STAND'S HIP STRATEGY. The gait's stance controller owns the
        // pelvis's pitch and a share of the COM's passage through the stance
        // hip's commanded offset, friction-capped â€” but only inside the
        // stride: standing computed hipCor never, so the ankles alone
        // carried a COM that runs past the sole, and a body whose COM is
        // outside its own support has exactly one balance channel left â€”
        // the hips. Same owner, same cap, zero plan: the pelvis is held
        // upright (the gait's pitchErr with the passage's plan term at 0)
        // and the COM's error and rate ride the same kc/kvh share the
        // stride uses, each hip capped by its own sole's measured load.
        // (new with this fix; the cap formula is the gait's, mu*N*0.9*hipH
        // through the hip's kp.)
        if (!lifted) {
          const Nsole = this.soleLoad(i);
          const hipH = Math.max(0.3, this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y).y);
          // (the stand's cap shares the gait's ceiling: the muscle's own
          // 900 N*m = 0.18 rad; old->new: the ceiling 0.16 -> 0.18.)
          const pitchCap = clamp(WORLD.floor_friction * Nsole * 0.9 * hipH / KP.hip, 0.02, 0.18);
          const pitchErr = (this.root.a - Math.PI / 2) * facing;   // the gait's pitchErr with the passage plan at zero
          const pitchRate = -this.wLP * facing;
          this.hipCor = this.hipCor || [0, 0];
          if (this.hipCorTest) {}
          // THE STAND'S COM SHARE LEANS THE TRUNK BACK AGAINST A COM THAT
          // RUNS AHEAD â€” the opposite sign to the stride's passage share
          // (there a COM ahead of the CAPTURE PLAN is already being caught
          // by the planned footfall, and the hip's job is to damp the
          // passage; here the support is fixed and the only way to bring a
          // COM back inside it is to rotate the trunk back over the heels).
          // Measured with the stride's sign: jupiter's hipCor read -0.03 at
          // eX +0.14 â€” the controller folding the body INTO the fall it was
          // trying to catch â€” and the fold ran to the floor.
          this.hipCor[i] = clamp((+PHYS_GAINS.stance.kp * pitchErr - PHYS_GAINS.stance.kw * pitchRate
            + PHYS_GAINS.stance.kc * eXb + PHYS_GAINS.stance.kvh * vRelb) / KP.hip, -pitchCap, pitchCap);
        } else {
          this.hipCor = this.hipCor || [0, 0];
          this.hipCor[i] = 0;
        }
        // THE STAND'S TRUNK STRATEGY, the balance channel the leg servos
        // cannot be: the ankle's CoP ends at the sole's own edge and the
        // hips' friction cap ends at the sole's load â€” past either, the one
        // honest way to bring a COM back inside the support is to rotate
        // the trunk's own mass back over it (the hip strategy a body
        // actually uses). The erectors carry it: a COM lead reads as a
        // backward lumbar bend, its rate damped, clamped to a lean a spine
        // can hold. Measured without it: jupiter's COM sat 0.14 m ahead of
        // its soles at the bell, the ankle pinned at its clamp by 0.2 s,
        // and the column pivoted over the toe and folded flat by 1.2 s â€”
        // the quiet ring was two heaps, which is what the renders show.
        // (new with this fix; the stride owns the trunk again the moment
        // the gait is live, so balLean is a standing-only channel.)
        this.balLean = locked ? 0 : clamp(0.5 * eXb + 0.15 * vRelb, -0.45, 0.45);
      } else {
        this.balLean = 0;
        // the stride's law: the swing knee tucks the foot over the floor, the
        // stance knee holds its standing flex, and the CoP rides the soles
        // that are actually down. The planted ankle's COP value is the gait
        // loop's own (its eXst tracks the UPCOMING stance sole through the
        // dwell â€” the double-support eX here would overwrite the very term
        // that shifts the weight before the lift).
        this.leanGain[i] = lean - (f.lean_cmd || 0);
        // THE SWING'S TUCK BUYS THE CLEARANCE BY HEIGHT. The swing foot's
        // pose rides its shank (the ankle's servo is weak by design), and a
        // tucked foot's toe sits ~0.17 m below its ankle: at the old tuck
        // (0.9) the toe's corner measured y=0.000 through the whole swing ï¿½
        // the toe scraped the plane, its mu=0 normal guard firing 300-500 N
        // into an airborne foot. The tuck is the code's own 0.9 (the
        // comment below it once claimed a 1.35 deepening the code never
        // carried - the code is the truth, the comment now says so).
        this.kneeT[i] = lifted ? 0.9 : 0.05 + (f.crouch_cmd || 0) * 3.2;
        // the swing's toe-point: the controller's own blend releases it
        // over the descent (a constant here would fight the floor the sole
        // is already touching)
        if (lifted && !(this.swS && this.swS[i] > 0.5)) this.ankleT[i] = 0.55;
        // THE PUSH-OFF. Late in the stride's stance the calf fires: the
        // plantarflexion pivots the body over the toe, and its ground
        // reaction runs up ahead of the COM â€” the one push whose moment
        // pitches the trunk FORWARD, the exact counter to the stance hip's
        // backward reaction.
        if (!lifted && this.gaitAmp != null && this.gaitStance != null && this.gaitStance[i] > 0.6) {
          this.ankleT[i] += clamp(PHYS_GAINS.push * (this.gaitStance[i] - 0.6) / 0.4 * goSign, -0.25, 0.25);
        }
      }
    }

    // THE ARMS' AIM â€” the same aim the arm servo chased: the guard when
    // idle, the hand's own line when a cut or a reach is live. THE RISE IS
    // RECRUITMENT, NOT A STEP: a guard snapped up in two frames threw the
    // arm's whole reaction into the trunk (the shoulders fired 300 Nm of
    // raise into a body balancing on two soles) and the body toppled on its
    // own guard. The aim eases up from where the arm hangs, on nerve time.
    this.armRise = this.armRise || [0, 0];
    for (let i = 0; i < 2; i++) {
      // THE RISE OWNS THE ARMS. The push-up is the get-up's engine (the
      // hands' own contacts press, the elbows straighten, the triceps
      // lifts the chest) - the guard's aim would fold the arms back under
      // a body that needs them on the floor.
      if (this.rising || (f.down > f.clock && !f.ko)) {
        // THE RISE OWNS THE ARMS: the push-up's own cycle (see the crawl's
        // pose block). The downed body's hands prepare under the shoulders
        // on the same cycle, so the rise that follows the down window
        // launches with the palms already planted. During the down the
        // cycle's clock is the down's own age - the old read (riseT % 1.4)
        // froze at the spent attempt's remainder, the prepare held forever,
        // and the palms never cycled to the plant.
        const cyc = (this.rising ? (this.riseT ?? 0) : ((f.down - f.clock) % 1.4)) % 1.4;
        if (cyc < 0.5) {
          this.aimW[i] = -Math.PI / 2 + facing * 0.5;
          this.bendW[i] = 1.2;
        } else {
          // THE MARCH STARTS AT THE REACH POSE, not at the arm's own live
          // angle. The old start read thorax.a + shoulder.phi(): the raw
          // joint angle, unwrapped - after a tumble the arm's phi carried
          // the spin (measured, aimW read 62 rad on a body whose trunk had
          // rolled 10 turns) and the press pointed nowhere, the hands
          // carried 0-3 N for the whole rise, the chest never lifted. The
          // reach pose is what the prepare half held: the arm down-forward
          // under the shoulder, and the extension drive marches from it.
          // (old->new: the march's start thorax.a + shoulder.phi() ->
          // -pi/2 + facing*0.5, the prepare's own pose.)
          const armW = -Math.PI / 2 + facing * 0.5;
          this.aimW[i] = armW - facing * Math.min(1.0, 1.2 * (cyc - 0.5));
          this.bendW[i] = 0.05;
        }
        continue;
      }
      const gg = f.grapple;
      if (gg && gg.hand === i && gg.point && gg.point.name) {
        const S = this.thorax.point(this.shoulder[i].pLocal.x, this.shoulder[i].pLocal.y);
        const dx = gg.point.x - S.x, dy = gg.point.y - S.y;
        const d = Math.hypot(dx, dy);
        const Lu = this.arms[i].up.len, Lf = this.arms[i].fore.len + this.arms[i].hand.len;
        const dMin = Math.abs(Lu - Lf) + 0.02, dMax = Lu + Lf - 0.01;
        const dd = clamp(d, dMin, dMax);
        const fold = Math.acos(clamp((dd * dd - Lu * Lu - Lf * Lf) / (2 * Lu * Lf), -1, 1));
        const alpha = Math.acos(clamp((dd * dd + Lu * Lu - Lf * Lf) / (2 * dd * Lu), -1, 1));
        const A = Math.atan2(dy, dx) - alpha;
        this.gripAim = this.gripAim || [null, null];
        this.gripAim[i] = A;
        this.armRise[i] = 1;
        this.aimW[i] = A;
        this.bendW[i] = fold;
        this.gripWrist = this.gripWrist || [null, null];
        this.gripWrist[i] = 0;
        continue;
      }
      if (this.gripAim) this.gripAim[i] = null;
      if (this.gripWrist) this.gripWrist[i] = null;
      const h = f.hands[i];
      const idle = h.phase === 'idle';
      // THE AIM ALWAYS EASES ON NERVE TIME - but the phase machinery owns
      // the busy arm: the old reset (busy -> the aim pinned to the arm's
      // live pose) was that handoff, and easing it away entirely made the
      // servo fight every cut (measured, the Realign hands' commitment
      // died). The handover keeps the ease's job - no servo answers a
      // jumped target at full authority, the draw-snap toppler stays dead -
      // and hands the arm to the phase machinery on the busy hand's own
      // fast nerve (0.12 s) instead of the guard's slow one.
      this.armRise[i] = Math.min(1, this.armRise[i] + dt / (idle ? 0.45 : 0.12));
      const guard = { x: f.facing * 0.7, y: 0.34 };
      const aim = idle ? guard : (h.dir || guard);
      const aimW = Math.atan2(aim.y, aim.x);
      const hangW = this.arms[i].up.a;   // wherever the arm actually hangs
      this.aimW[i] = hangW + (aimW - hangW) * this.armRise[i];
      this.bendW[i] = (f.elbows[i] > 0.5 || h.phase !== 'idle') ? 0.8 : 0.9;
    }
  }

  // THE FEET'S HONEST SHARE. The read every committed two-body move gates
  // on, and the grab's is exact: its pull spends the SAME Coulomb cone
  // the stance's own drive is spending, so the footing a grab can
  // honestly anchor in is the cone's unspent share, weighted by each
  // asked foot's share of the cone that was offered (the capacity is the
  // load - an unloaded planted foot offers nothing and weighs nothing
  // here). The closing foot's slide is by design and is not asked; a
  // foot inside its landing transient has not yet been asked. No asked
  // foot (both in the air, both closing, both just landing) is a share
  // of zero: a body with no honest anchor commits nothing on it.
  footHold() {
    const f = this.f;
    let cap = 0, hold = 0;
    for (let j = 0; j < 2; j++) {
      const foot = f.feet[j];
      if (!foot || !foot.planted) continue;
      if ((this.gaitMode || ['stance', 'stance'])[j] === 'closing') continue;
      if (f.clock - (foot.plantedAt ?? -1) <= 0.1) continue;
      const cone = (this.soles[j][0].coneSum || 0) + (this.soles[j][1].coneSum || 0);
      const spent = (this.soles[j][0].spentSum || 0) + (this.soles[j][1].spentSum || 0);
      cap += cone;
      hold += cone * Math.max(0, Math.min(1, 1 - Math.abs(spent) / Math.max(cone, 1e-12)));
    }
    return cap > 1e-12 ? hold / cap : 0;
  }

  // A LAUNCH INTO THE TRUNK'S OWN MASS. The roll, the drag and the Pythian
  // glide all arrive here as real motion: the trunk's momentum is what the
  // world reads, the floor's friction owns the rest.
  launch(vx, w) {
    this.root.vx += vx;
    if (w) this.root.w += w;
  }

  step(dt) {
    this.program(dt);
    // the stance bookkeeping toggles the soles: a planted foot's contacts
    // take the floor; a lifted foot's do not
    for (let i = 0; i < 2; i++) {
      const on = this.f.feet[i].planted;
      // THE SOLE'S GRIP IS ITS OWN COLUMN. A planted foot gripped the floor
      // on the flag alone - and a fallen body's feet stayed planted mid-
      // stance, so the topple pivoted about two mu-0.86 anchors and the
      // trunk wrapped around its own stuck feet (measured, a heap spinning
      // 4-44 rad/s for whole bouts while its trunk landings never once
      // touched - the body hung from its soles). The honest grip is the
      // column's: a sole holds the floor exactly while the leg under it
      // points near-down - the line a body can ride. A flung foot is a
      // floor guard, and the fall settles onto the landings built for it.
      const hp = this.root.point(this.hip[i].pLocal.x, this.hip[i].pLocal.y);
      const s0 = this.soles[i][0].point(), s1 = this.soles[i][1].point();
      const la = Math.atan2((s0.y + s1.y) / 2 - hp.y, (s0.x + s1.x) / 2 - hp.x);
      let dl = la + Math.PI / 2;
      dl = ((dl + Math.PI) % (2 * Math.PI) + 2 * Math.PI) % (2 * Math.PI) - Math.PI;
      const column = Math.abs(dl) < 1.25;
      for (const c of this.soles[i]) {
        c.enabled = true;
        // a planted sole grips; a swinging sole is only a floor guard â€” it
        // may not tunnel through the plane mid-swing, but it pulls nothing:
        // its friction is zero until the foot plants again
        c.mu = (on && column) ? WORLD.floor_friction : 0;
      }
    }
    // the landing points wake when the body is down or has tipped past
    // standing: the body that lies, lies on something
    const f = this.f;
    const downed = f.down > f.clock || f.ko;
    const tipped = Math.abs(this.root.a - Math.PI / 2) > 0.9;
    // THE TRUNK'S LANDINGS SLIDE WHILE THE RISE RUNS. A prone body's chest
    // is a sled, not a brake: the wedge a gripping chest makes (the heap's
    // chest carrying 114 N of grip against a dig whose whole seat was 49 N)
    // cannot be unwedged from inside - measured, every rise servo held its
    // window edge against a frozen heap. The trunk's landings run mu 0.12
    // during the rise and the floor's own mu once the body stands; the
    // soles and the palms keep the floor's own mu throughout.
    // THE ROLL RIDES ONE CREST. Three floor contacts along a prone
    // trunk (pelvis, chest, head) pin it like a tripod: measured, the
    // roll's launch spin read ~0 one step later with mu released - the
    // normal impulses, not the friction, were eating the rotation. A
    // real heap rocks on ONE crest; during the roll's own window the
    // chest's and head's sleds stand down and the pelvis's crest
    // carries the pivot.
    for (const c of this.landing) {
      // THE MATTER'S OWN READ OUTRANKS THE STATE'S WORD. A body can kneel,
      // sink or fold its way to the plane without ever reading downed or
      // tipped (measured, the hinge test's shoved body knelt at root −0.23
      // with every landing disabled and nothing left to hold it - the pad's
      // pull was dead because the cone was dead because the soles' corners
      // hung in the air). A landing point at the plane IS a landing: the
      // contact wakes when its own point touches, whoever's state machine
      // thinks the body is standing.
      c.enabled = (downed || tipped || c.point().y < 0.01);
      // the trunk's sled landings (see their construction): the chest and
      // the pelvis slide while the rise runs, the soles and the palms never
      c.mu = (this.rising && c.sled) ? (this.rollSled ? 0.02 : 0.12) : 0.7;
    }
    // THE FLOOR'S ROLLING RESISTANCE RIDES THE DOWN STATE. A body that lies
    // or tips bites the floor with everything it lies on (see the brake in
    // the dyn's own step); a standing or walking body's soles keep their
    // rock. The flag is the brake's only gate on this body's contacts.
    const brakeOn = downed || tipped;
    for (const c of this.landing) c.rollBrake = brakeOn;
    // the soles keep their rock only while the vault's own column carries
    // (the load gate the knee's fold already prices): a rising body's
    // unloaded soles are just feet on the floor, and a heap coasting on
    // frictionless corners wound at a steady 2.7 rad/s (measured) - they
    // brake like every other landing
    for (let i = 0; i < 2; i++) {
      const carries = ((this.soles[i][0].loadLP || 0) + (this.soles[i][1].loadLP || 0)) > 150;
      for (const c of this.soles[i]) c.rollBrake = brakeOn && !(this.rising && carries);
    }
    // THE HEAP'S TONE. A tumble's spin is damped by its own tissue - the
    // honest co-contraction of a body that is not driving its limbs: every
    // segment's angular rate decays on the quarter-second while the body
    // lies or tips and its flail holds the pose. Purely dissipative, never
    // a pump; the flail's release hands the moving body back untouched.
    // the tone also arms on the raw spin: a wound body's wrapped pose can
    // read standing while it spins at thirty radians a second (the ledger's
    // own state never wraps) - a tipped body spinning past three radians a
    // second is a tumble whoever's machinery thinks it owns
    const toneOn = brakeOn && (this.riseFlail || Math.abs(this.root.w) > 3);
    for (const s of this.allSegs) s.tone = toneOn;
    // a shared world is stepped once by the match, after both bodies' programs
    // have spoken; the read-back happens there too. A private world is stepped
    // and read here.
    if (this.shared) return;
    this.dyn.step(dt);
    // the read-back: the sim's own state is the matter's answer, every frame
    this.read();
  }

  // ---- the readback: the sim and the pose read the same matter -----------
  read() {
    const f = this.f;
    // the root IS the body: the ring position and the stance's height
    f.x = this.root.x;
    f.vx = this.root.vx;
    // the hip line's height, read off the trunk's own frame
    const hipPt = this.root.point(TRUNK.hip - (TRUNK.abdLo + TRUNK.abdHi) / 2, 0);
    f.crouch = Math.max(0, f.hip_h - hipPt.y);   // derived, not commanded
    // the trunk's pitch in the old convention (positive leans forward): the
    // rod's local +x runs UP the trunk, so a rod angle past Ï€/2 leans back
    f.lean = Math.PI / 2 - this.root.a;

    // the joint angles are the states the whole sim reads â€” the tissue
    // chain's pendulum states are now the dynamics' own angles
    const T = f.tissue;
    for (let i = 0; i < 2; i++) {
      const st = T.arm[i];
      st.shoulder = this.arms[i].up.a;
      st.elbow = this.arms[i].fore.a;
      st.wrist = this.arms[i].hand.a;
      st.w_shoulder = this.arms[i].up.w;
      st.w_elbow = this.arms[i].fore.w;
      st.w_wrist = this.arms[i].hand.w;
      // the steel's line rides the physics chain: the hand's direction is the
      // hand rod's own world angle, and the arm's reach is the chain's real
      // extension as a share of the arm's full length
      const sh = this.armAnchor(i);
      const handEnd = this.arms[i].hand.point(this.arms[i].hand.len / 2, 0);
      const L = Math.hypot(handEnd.x - sh.x, handEnd.y - sh.y) || 1e-6;
      st.dir = { x: Math.cos(this.arms[i].hand.a), y: Math.sin(this.arms[i].hand.a) };
      st.aligned = +clamp(1 - Math.abs(this.arms[i].hand.a - (this.aimW[i] ?? Math.atan2(st.dir.y, st.dir.x))) / 1.2, 0, 1).toFixed(3);
      st.reach = clamp(L / this.armLen(), 0.35, 1);
      const ls = T.leg[i];
      ls.hip = this.legs[i].thigh.a;
      ls.knee = this.legs[i].shank.a;
      ls.ankle = this.legs[i].foot.a;
      ls.w_hip = this.legs[i].thigh.w;
      ls.w_knee = this.legs[i].shank.w;
      ls.w_ankle = this.legs[i].foot.w;
    }

    // the feet's own bookkeeping reads the sole's world placement
    for (let i = 0; i < 2; i++) {
      const heel = this.soles[i][0].point();
      const toe = this.soles[i][1].point();
      f.feet[i].x = (heel.x + toe.x) / 2;
      f.feet[i].y = Math.min(heel.y, toe.y);
    }
  }

  armAnchor(i) {
    return this.thorax.point(TRUNK.shoulder - (TRUNK.thxLo + TRUNK.thxHi) / 2, (i ? 1 : -1) * 0.03 * this.facing);
  }
  armLen() { return 0.34 + 0.30 + 0.14; }

  // WHAT A HAND CAN HOLD, IN MATTER. The anchor table names points in the
  // body's own frame (f forward, r across, u up from the pelvis); the hold is
  // a constraint on a segment, so every anchor binds to the physique's own
  // segment and a point along it: the trunk's u rides the root rod (its hip
  // line sits at local âˆ’0.19), a leg point walks the leg chain by its depth
  // below the pelvis, an arm point walks the arm chain by its depth below the
  // shoulder. This is the whole grapple's bridge between the policy's words
  // and the physics' bodies.
  bindAnchor(name) {
    const A = ANCHORS[name];
    if (!A) return null;
    const b = this.f.body;
    const u = A.u, r = A.r;
    // THE ARMS ARE THE LATERAL POINTS. The trunk's own width runs to |r| 0.22
    // (the shoulders); an anchor further out than that is a hold on an arm.
    if (u >= -0.02 && Math.abs(r) < 0.23) {
      // the trunk rides its three rods: the abdomen to the lumbar hinge, the
      // thorax to the neck, the head above it
      const t = clamp(u - 0.19, TRUNK.hip, TRUNK.headTop);
      if (t < TRUNK.abdHi) return { seg: this.root, local: { x: t - (TRUNK.abdLo + TRUNK.abdHi) / 2, y: 0 } };
      if (t < TRUNK.thxHi) return { seg: this.thorax, local: { x: t - (TRUNK.thxLo + TRUNK.thxHi) / 2, y: 0 } };
      return { seg: this.head, local: { x: t - (TRUNK.thxHi + TRUNK.headTop) / 2, y: 0 } };
    }
    if (u >= -0.02) {
      // an arm point: depth below the shoulder line, walking upâ†’foreâ†’hand
      const arm = this.arms[r >= 0 ? 1 : 0];
      const dep = 0.44 - u;
      if (dep <= 0.34) return { seg: arm.up, local: { x: dep - 0.17, y: 0 } };
      if (dep <= 0.64) return { seg: arm.fore, local: { x: dep - 0.34 - 0.15, y: 0 } };
      return { seg: arm.hand, local: { x: 0, y: 0 } };
    }
    const d = -u;   // depth below the pelvis
    // the legs: the hip line is at the root's âˆ’0.19, the thigh hangs from it
    const leg = this.legs[r >= 0 ? 1 : 0];
    const L1 = b.thigh, L2 = b.shin;
    if (d <= L1) return { seg: leg.thigh, local: { x: d - L1 / 2, y: 0 } };
    if (d <= L1 + L2) return { seg: leg.shank, local: { x: d - L1 - L2 / 2, y: 0 } };
    return { seg: leg.foot, local: { x: 0, y: 0 } };
  }

  // ---- the pose: the renderer hangs everything off these points ----------
  measure() {
    const f = this.f, b = f.body;
    const hipPt = this.root.point(TRUNK.hip - (TRUNK.abdLo + TRUNK.abdHi) / 2, 0);
    const chest = this.thorax.point(TRUNK.shoulder - (TRUNK.thxLo + TRUNK.thxHi) / 2, 0);
    // the head rides its own rod at the skull's crown, minus its own radius
    const head = this.head.point((TRUNK.headTop - (TRUNK.thxHi + TRUNK.headTop) / 2) - b.head_r, 0);
    const shoulder = V(chest.x, chest.y - 0.04);
    const curl = f.spine;
    // THE FLOOR IS A CONSTRAINT, NOT A SUGGESTION. The physics holds the body
    // out of the plane; the pose's derived points (a knee, a folded elbow) can
    // still dip, and the clamp at the source is what the render inherits.
    const FLOOR_Y = 0;
    const ground = (q) => V(q.x, Math.max(q.y, FLOOR_Y));
    const legs = [0, 1].map((i) => {
      const l = this.legs[i];
      const knee = l.thigh.point(l.thigh.len / 2, 0);
      const heel = this.soles[i][0].point(), toe = this.soles[i][1].point();
      const foot = V((heel.x + toe.x) / 2, Math.min(heel.y, toe.y));
      return { f: f.feet[i], knee: ground(knee), foot: ground(foot) };
    });
    const arms = [0, 1].map((i) => {
      const a = this.arms[i];
      const sh = ground(this.armAnchor(i));
      const elbow = ground(a.up.point(a.up.len / 2, 0));
      // THE WRIST AND THE HAND ARE THE BODY'S OWN CHAIN, not a solve: the
      // forearm's far end is the wrist's joint, the hand rod's far end the
      // fist. Every render hangs on these honest points; the tip is only
      // ever the steel's far end, never a joint's position.
      const wrist = ground(a.fore.point(a.fore.len / 2, 0));
      const handEnd = ground(a.hand.point(a.hand.len / 2, 0));
      // the weapon's tip rides the hand's line: the shoulder's anchor plus the
      // line's own reach along the hand's direction
      const dir = { x: Math.cos(a.hand.a), y: Math.sin(a.hand.a) };
      const h = f.hands[i];
      const w = WEAPONS[h.weapon] || UNARMED;
      const cut = CUTS[h.cut] || CUTS.mid;
      const reach = (h.nova && w.nova ? w.nova.reach : w.reach) * cut.reach * (h.reach_scale ?? 1);
      const tip = ground(V(sh.x + dir.x * reach, sh.y + dir.y * reach));
      // the elbow's hinge decomposition, as measure() always returned it
      const st = f.tissue.arm[i];
      const bend = Math.abs(st.elbow - st.shoulder) + (h.elbow || 0) * 0.30;
      const dx = tip.x - sh.x, dy = tip.y - sh.y;
      const L = Math.hypot(dx, dy) || 1e-6;
      const perp = Math.sin(Math.min(1.25, bend)) * 0.42 * (i ? 1 : -1);
      const along = Math.min(Math.max(L, 0.38), 0.62) * 0.55;
      const fold = { along, perp };
      return { h, side: i ? 1 : -1, sh, elbow, wrist, handEnd, tip, fold };
    });
    return { hips: ground(hipPt), chest: ground(chest), head: ground(head), shoulder: ground(shoulder),
      curl, legs, arms };
  }

  // the centre of mass of the whole body, planar â€” the honest COM, for the
  // balance test and the ankle strategy both. THE BODY'S OWN SEGMENTS ONLY:
  // a shared world holds the other fighter's matter too, and a COM read over
  // the whole ring would have this body balancing against the pair of them.
  com() {
    let mx = 0, my = 0, m = 0;
    for (const s of this.ownSegments()) { mx += s.m * s.x; my += s.m * s.y; m += s.m; }
    return { x: mx / m, y: my / m, m };
  }

  // THE WHOLE BODY, MOVED AS ONE. A fighter's position is a matter question:
  // every own segment translates by the same delta, so the joints wake with
  // zero error and no velocity â€” teleporting one segment would leave the rest
  // of the body behind for the solver to yank together.
  place(x) {
    const dx = x - this.root.x;
    if (!dx) return;
    for (const s of this.ownSegments()) { s.x += dx; s.prevx += dx; }
  }

  // this physique's own segments â€” the trunk, both arms, both legs
  ownSegments() {
    if (this._own) return this._own;
    this._own = [
      this.root, this.thorax, this.head,
      ...this.arms.flatMap((a) => [a.up, a.fore, a.hand]),
      ...this.legs.flatMap((l) => [l.thigh, l.shank, l.foot]),
    ];
    return this._own;
  }
}
