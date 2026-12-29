# Ironbloom — the walk's own physics

How a body walks: the whole-gait flat-sole mesh, as built. This is a description
of the code (`src/physique.js`), not a spec of something else — where the two
disagree, the code is the truth and this file gets fixed.

---

## 1. The body is tall to its own geometry

The class's standing numbers close exactly: `hip_h = ankleH + thigh + shank`
(the 108-frame: 0.86 = 0.08 + 0.40 + 0.38). A straight, sole-on-plane leg
therefore holds the hip **at the leg's full anchor reach**, with no slack. Three
consequences the rest of the walk is built around:

- both knee solves (the stance knee's IK and the swing's descent) sit at the
  reach's edge every frame — a forward footfall is out of reach, the solve
  clamps, and the leg lands a rigid ballistic pendulum straight past its plan;
- the crouch (§4) is not an ornament, it is the vault the geometry demands;
- the friction cone (`mu · N`, ~912 N for the 108 frame) prices every stance
  torque the walk wants to spend: a demand the cone cannot carry reads as a
  slide, and the stride throttles its own amplitude back.

## 2. The gait cycle

One cycle = the roles-swapped four windows, off one phase clock
(`SWING_SHARE 0.25`, `CLOSING_SHARE 0.15`): pass-over `[0, 0.50)`, closing
`[0.50, 0.65)`, swing `[0.65, 0.90)`, landing `[0.90, 1.00)`. The closing foot
becomes the support, the other (now rear) foot lifts and swings past it. Every
hip target is continuous across every boundary. The cycle's rate is earned: the
young gait's stride stretches (`T_eff = T / max(1, gaitTime / 1.2)`) until the
controller's clamped authority covers the sweep it asks for.

The amplitude is the tissue's own drive: `amp = hip_swing · act.drive · ramp ·
coneThrottle`. The cone throttle is the stride yielding amplitude to its own
friction, priced by the cone's own deficit: the contact's peak translational
demand past its budget (the sole's own rotation carry is the COP's business and
is not counted) pulls the amp down at −2/s per unit of unmet demand, a clean
stride buys it back (+0.5/s), floored at 0.4. Measured, a healthy walk holds the
throttle at 1.0 end to end — the cone, sized by the load that actually presses
through the sole (`massRatio` live: see §1's cone pricing), carries the stride
it is asked to carry.

## 3. The capture and the descent

At each swing's own restart (the measured `sS` running backward — the old
`sS < 0.02` window was narrower than one frame's phase advance and never fired)
the passage **re-captures**: the planned footfall is frozen per leg
(`this.landXs[i] = xi`, the projection `com.x + clamp(comV/omega +
vDes·dtLand/2, ±0.5)`), then clamped into the disc the leg can actually
deliver — the landing hip projected at the passage's measured pace
(`paceLP`, the same low-passed travel the earned cadence and the lift's pace
gate key on) sunk by the crouch's own 0.03 fold allowance. The plan the descent
serves is a plan the leg can keep.

The swing's descent (its second half, `sSw ≥ 0.5`) is servo'd to the floor: the
knee's fold solve reads the **capture's plan**, not the foot's drift — the fold
that brings the sole down at the planned `x` — and the thigh carries the
footfall IK's other half. The fold's blend is a smoothstep, so the target's own
rate is zero the frame the foot meets the plane.

## 4. The crouch is the vault

While the other leg swings at its planned footfall, the stance knee folds the
leg's span a hair short: the reach deficit the plan demands beyond the leg's
own horizontal span at the live hip height, floored at 0.02 m so the sole always
presses, capped at 0.03 m, eased in across the swing's first 0.6, released
post-plant on a smoothstep over 0.18 s (the exponential's own rate was highest
the frame it started — the release discharged as a leg press and the body left
the floor). Measured, the hip sinks 0.859 → 0.834 — into the
swing leg's reach — and the descent's fold solve comes alive, so the swing leg
lands **folded at its plan** instead of straight past it. The fold records
`crouchKneeOff[i]` live and `sCrouchMag[i]` frozen at the plant.

The vault's split is owned in the stance controller, not the knee: a knee-only
fold folded the leg *around the knee* (the shank swept back, the ankle anchor
rose 2–3 cm, the heel lifted, the body toppled on a toe). The hip descends over
the sole because the stance ankle carries its full muscle cap in a stride
(`MUSCLE_TORQUE.ankle · ((planted && gaitOn) ? 1 : bothDown())`) — the fold's
reaction routes into the thigh and sinks the hip instead of crushing the sole.

## 5. The plant is a state, not a window

The lift's own principle, landed for the plant: a descent foot (`sSw > 0.5`)
whose sole is on the plane, flat against the ankle's held pose, and not slamming
(`|vy| < 0.3`), **plants now**. Measured without it: the foot arrived at the
capture's plan (within ~0.01 m) at `sSw` 0.58–0.65 and then *skidded* forward
across the floor at 1–2.3 m/s until the phase's landing window finally planted
it 0.2–0.37 m past its own plan. The capture re-anchors at the true footfall
and the swing's remaining sweep loads the planted sole instead of dragging it.

The lift unplants **once**, at the swing's own start (`sS ≤ 0.3`): the window's
unplant otherwise re-lifts a foot that planted on its own state, and the early
plant flaps (measured, ten flaps in one descent, the perfect first capture —
`passOff −0.010` — decaying to −0.26 by the flap's end).

## 6. The stance controller

One measured state — the COM's position and velocity over the sole, the
pelvis's pitch and pitch rate — three outputs of one feedback:

- the **COP trim** on the stance ankle (`kx`/`kv` on the passage's error, the
  trim clamped ±0.06 rad), plus the **bias** integral (`copKI 800 N·m/rad/s` on
  the trunk's lean, held within ±150 of the `copBias` 175 center) that carries
  the walk's own static ankle torque as the soles and the load change;
- the **hip strategy** (`kc`/`kvh` on the passage's error, divided by the hip's
  own kp) riding the trunk's lean into the stance hip's target;
- the **pitch loop** (`kp`/`kw` on the pelvis's pitch error and rate, against
  the stride's own scheduled sway of ±0.12 rad), delivered as an offset on the
  stance hip's target, clamped to what the sole's measured load can anchor.

The roll release (`rollRel = clamp((eX − 0.10)/0.04, 0, 1)`) hands the sole from
the flat hold to the shank-tracked hold as the COM passes the sole's front —
the heel-toe rock of late stance, not a separate mechanism.

## 7. What the walk measured at (the honest state)

Deterministic probe (drive 1, the 108 frame): the gait holds **~13 s** and the
COM travels **~7 m** (~0.5–0.55 m/s sustained, peak strides 0.6–0.7 m/s), the
cone throttle rides at 1.0 end to end, the plants land on the capture's plan
(miss ±0.06–0.16 m), the lean stays bounded (±0.25 rad) through ten strides;
death is still a forward topple after a placement overshoot at the travel's
edge. The pace's ceiling is now the capture's own reach: the plan is clamped to
the disc the leg can deliver from the landing hip (§3), and the disc's radius
is the crouch's own 0.03 m fold allowance against the frame's zero reach
margin (§4) — strides beyond ~0.35 m ask for a deeper vault than the cap
allows. The known open costs, in the order they bite:

1. the vault's release can still launch a short hop when the catch plants
   heavy — the eased release (§4) bounded it, the flight it leaves refuses the
   lift window from the floating side;
2. the closing slide over-extends the leg past its reach and floats the closer
   sole up to 0.1–0.18 m, refusing the same lift from the other side;
3. the band sprint (2.7 m in 1 s) needs strides near T 0.12–0.2 s at amplitude
   0.35–0.42 — the cadence earns its share (the paceLP key), the reach disc
   owns the stride length, and the deeper vault it needs is the cap in §4.

`node tools/motion-regression.mjs` guards all of it mechanically: the three
seeded matches' joint-angle hashes, with a floor probe behind every sampled
pose (no pose point below the ring floor — floor_bad 0 on the re-bless this
document was written with).
