# Ironbloom — the controls

Two sticks, ten buttons, no menu.

The hand does not pick a weapon from a list. It travels to a place on the body,
takes hold of what is there, and the steel comes with it. Everything below is the
grammar for that: what the sticks are, what a button is, what a segment is doing
when nobody is pressing it, and which of these rules are still undecided.

This is a spec, not a description of the code. Where the build disagrees with it,
the build is wrong (or this section is still open — see §12).

---

## 1. What this replaces

- **The belt, the sockets and the wheel.** They existed, and every version of them
  was a menu: a ring of sockets to steer, a drum to cycle, a row of boxes on the HUD.
  All of it is deleted, and so is `src/wheel.js`. What replaces it is one table of
  points on the body (`src/anchor.js`): each weapon hangs at a point — the hip, the
  back, the far shoulder — and a hand takes it by travelling there and closing on it.
  The direction control says *which way* the hand reaches (point right and it takes
  the right hip, left the left, back behind you, centred the nearest point); nothing
  on screen is selected, because there is nothing on screen to select. One weapon to
  a point: reaching a place gives you the weapon that hangs there, never a choice of
  two. The HUD shows the hands, the point a hand is reaching, and what they took.
- `body.start_draw`'s slot choice is gone too: the hand's point *is* its choice, and
  `this.drawing.total` is now the weapon's own draw plus the distance the hand
  travels to reach it. A hip draw is quick; the board on the far shoulder is a
  commitment. The same points are what a grapple takes hold of (`grab_point`): a hip
  is the strongest grip on a body, a shoulder is a handle on its posture, and a hand
  behind it can be turned out.
- `windup / extend / recover` as authored phases. Those three words name the shape
  of a cut, and the shape is now what the body does when the segments are driven in
  a particular order. The phases are emergent, not scheduled.
- Any notion of a camera stick. Both sticks are limbs. The camera follows the body
  it is attached to; it was never the player's job.

The keyboard stays, as a fallback, mapped onto the same eight channels and two
sticks it always had. The pad is the primary input, not a second-class one.

---

## 2. The ten buttons

Ten buttons, eight of them limbs. A button is an **event**; a stick is a
**posture**. That distinction is the whole input model: sticks are held and the
body reads them every frame, buttons are pressed and the body reads them once.

| input | owns | character |
| --- | --- | --- |
| L stick | the left column: left hip → left shoulder, its ground point | posture, held |
| R stick | the right column: right hip → right shoulder, its ground point | posture, held |
| L2 | left hand | press to send the hand out, hold to drive the line, release to let go |
| R2 | right hand | as above |
| L1 | left foot | TAP = the ball of the foot comes up and the foot travels; HOLD = the foot presses down, the heel and the toes lift, and the body turns on the ball | one button, two verbs; the press length picks |
| R1 | right foot | as above | |
| Y / d-pad up, B / d-pad right | left / right elbow | press = the **cam** turns the elbow over; hold = the arm is driven out along its column; release = gravity takes it back | the cam is state, the extension is the stick |
| X / d-pad left, A / d-pad down | left / right knee | tap = the knee springs; hold = the knee bends and loads; release = it opens and arms the launch | the spring is short, the load is long |
| trinket 1 — L3 | the first regalia | one use, spent |
| trinket 2 — R3 | the second regalia | one use, spent |

The two sticks are not in the table's ten: they are the posture the ten act on.

**Settled — layout A, with the d-pad beside it.** Elbows and knees take the four
face buttons, and the four d-pad directions carry the same four joints, so a thumb
that is already on the face or already on the d-pad never has to travel. The cost
of four face buttons — the thumb leaves the stick — is paid by the duplicate
rather than by a two-stage trigger, because a trigger that means two things
depending on how far it is pulled cannot be held at half by accident, and holding
at half is exactly what the grip needs (§5.1).

Which pair is which: **Y / B are the elbows, X / A are the knees**, and the d-pad
follows the same shape, up and right for the elbows, left and down for the knees.

The knees stay on buttons and not on a trigger for the same reason they are not
feet: a held knee is a bend and a load, and a trigger held at half for a load is a
press nobody can repeat.

**Settled — the regalia are the stick clicks.** The clicks had been the brace, and
the brace existed only to be half of the sheathe chord. The sheathe is a gesture
now (§6), so the chord went with it and the clicks were free. A once-a-match
trinket is the right price for a click: it is a deliberate press, and nothing else
is riding on it.

---

## 3. The eight-segment grammar

Eight segments, four a side: **hand, elbow, knee, foot**. Each one has a plane it
lives in, a rest it falls to when nobody is driving it, and one verb.

| segment | plane it acts in | rest | press does | release does |
| --- | --- | --- | --- | --- |
| hip (from the stick) | the ground plane | under the shoulder | moves the column's ground point | the column returns to under the body |
| shoulder (from the stick) | the ground plane | over the hip | follows the hip's plumb line | — |
| elbow | the arm's own plane | **bent**, hand near the ribs | opens — and the hand's line goes with it | the elbow closes; the hand keeps whatever it was given |
| hand | its own reach | **dangling** at the end of the arm | sends the hand out along its line | gravity has the hand; it does not "return to rest" |
| knee | the leg's own plane | **open**, straight | folds — lifts the foot | the leg takes weight again |
| foot | the ground | **planted** | unplants | plants, wherever it now is |

Two rules fall out of that table and they are the whole body model:

- **Only two joints position.** Hips and shoulders place the column; elbows open,
  knees fold, hands and feet finish. Every other joint takes the plumb field the
  sticks laid down and projects it onto its own plane. Nothing aims anything.
- **A released segment is released, not resting.** Let go of a hand at the top of
  a cut and it falls. It does not glide back to guard, because a body does not do
  that and because the fall is the feint.

### The chain states

A segment is in one of three states at any moment:

| state | means | reads as |
| --- | --- | --- |
| **driven** | the button is held and the segment is being commanded | the player's intent, this frame |
| **carried** | a child segment is active and the parent is following it so the child can be released | the rest of the limb keeping up |
| **released** | nothing is driving it and nothing below it needs it | gravity, weight, momentum |

**Input is a request, not a command.** The stick asks the column to go somewhere;
the body can refuse. A locked heel refuses a pivot, a planted foot refuses a
stride, a hand with a haft in it refuses to be somewhere the haft is not, and
gravity refuses everything eventually. The refusal has to be *visible* — the body
straining and not moving is the read, and it is why the sticks can be trusted with
as much authority as they have.

**Free the constrained end first.** A chain runs from the free end to the
constrained one, and you cannot drive through a constraint; you release it. So:

- cut: **elbow → hand → release the elbow → elbow and hand together** (the last
  beat is the stabilization; longer holds buy range and power)
- kick: **foot → knee → release the foot → foot and knee together** (a foot that is
  planted must unplant *before* the knee can do anything with it)

That ordering is also the answer to "where are the combos": there is no combo
list. Timing changes the physics, the physics makes the sequence, and a sequence
that reads well is a combo. Author nothing.

---

## 4. The sticks are plumb lines

The left stick is the left side of the body. The right stick is the right side.
Each one places the **ground point of that side's column** — the hip-to-shoulder
line, dropped to the floor. Forward/back is weight; lateral is sway. That is all
the stick is: where does this side of the body stand.

- **No yaw axis.** Facing is emergent. Push the right hip forward and the body
  turns, because the columns are crossed (§4.1), not because a stick said "turn".
- **The columns cross in an X.** The right hip forward puts the *left shoulder*
  forward. Hips give as much as they take: a column is a lever over the pelvis,
  and the top of it moves opposite the bottom.
- **The roots come off the two hip points.** Body position is their mean. Pelvis
  yaw is their difference. The chest counter-rotates against the pelvis at a gain,
  so a hip turn is not a whole-body turn.

### 4.1 What that gives for free

A step, a turn, a shoulder feint, and a weight shift are all one verb — move a
column's ground point — at different speeds and with different heel states. The
player never presses "step". They press the floor with a stick and the body walks
because the mass has to get over the foot.

**OPEN — radius gain.** A stick near its centre should be fine: this is a body
under a body, not a dolly. But the same physical deflection at the rim is a much
larger movement than near the centre, and the mapping between stick distance and
column travel is undecided (linear, or a curve that keeps the middle quiet). Until
it is decided, expect twitch at the centre and a lack of reach at the rim.

**OPEN — counter-rotation gain.** How much the chest turns against the pelvis.
Too little and the shoulders are welded to the hips; too much and the torso is a
turret the arms cannot read.

---

## 5. Grip: the hand reaches a place, and the press stays on

A grip is not a button that says "two-handed". It is a hand that has travelled to
an anchor and closed on it, and it survives on its own until it is told to let go.

The anchors are places, and every one of them is the same act:

| anchor | on | what closing on it does |
| --- | --- | --- |
| a weapon's point | the hip, the back, the far shoulder | draws that weapon |
| the haft / grip / pommel | a weapon already out | puts this hand on that weapon |
| the far socket | the same haft, further up | **changes the grip's orientation** (see below) |
| the strapped arm | a board on a forearm | takes the board's hand, frees it for a haft |
| the other hand | a body | hand-to-hand |
| the body across the ring | an opponent | a grapple |

### 5.1 Taking a grip

1. **Press** the hand button. The hand is sent out along its line — the same reach
   a draw already is.
2. **Carry** it to the anchor with the stick. The hand's line follows the column it
   hangs from, so moving the body aims the hand; this is why a draw has never
   needed a cursor.
3. **Keep the press on through arrival.** Holding the press as the hand reaches the
   anchor is what closes it. Let go early and the hand was only reaching, and it
   falls. Arrive with the press still held and the grip **latches**: from that
   frame the hand needs no hold at all.

That is the rule in one line: *a press that is still on when the hand arrives is a
grip.* The button is not a mode; the timing of the release is the whole decision.

### 5.2 Releasing a grip — a double tap, and it does not take the cut back

The latch is settled: a grip stays closed until it is told to let go. It is told by
**two presses of that hand inside a short window**. A single press against a gripped
hand only drives the line; the pair lets go.

The first press of the pair is already a cut, and the release must not depend on
what that cut did: **a landed line stays landed**. Only a cut still inside its
windup, with nothing landed, is taken back — that is a hand opening before the blow
has committed, which is the one case where there is nothing to keep. This was
wrong in the first implementation (the release only fired if the cut was caught
during its windup) and it is the correction that matters: a grip that can only be
released on a mistimed press is a grip that sticks during the exchange.

The window runs between two presses made **while gripped**. The press that opened
the reach is not half a pair — the hand had nothing to let go of yet — so a grip
cannot be released by the very press that made it.

**OPEN — the window itself.** 0.16 s in the code, marked OPEN: long enough that a
deliberate pair lands, short enough that a rhythm of cuts never reads as one. It
should be measured against the cut's own cancel rather than picked by feel, and
that measurement is not made yet.

### 5.3 Changing the grip's orientation (high level)

Turning the weapon in the hand is not a basic verb, and it should not be one: the
blade's edge is the thing the whole cut model reads, so flipping it mid-exchange
is a decision with a wind-up's worth of commitment in it. Two candidate grammars,
**both open**:

- **A — discrete re-grip.** The haft has more than one socket (§5). Let go of the
  one you are on, travel the short way, close on the other. The orientation change
  *is* the re-grip; no twist axis exists, and the cost is two actions and the beat
  between them. Most body-honest, and it needs no new input at all.
- **B — twist on the held press.** Roll the stick (or its own twist axis) while the
  press is held and the hand's orientation follows it, at some ratio. Cheaper to
  perform, but it invents an axis, and an axis that only sometimes exists is how
  you end up with a wheel again.

**OPEN — twist ratio**, if B is taken: how many degrees of hand rotation per degree
of stick roll, and whether it is absolute (the hand matches the stick) or ratcheted
(the hand moves while the stick moves, and stops when it stops). Ratcheted is the
only version that can be performed without a visible dead zone, and it is also the
version that can silently drift.

**OPEN — reversed grip.** Whether an icepick / reverse grip is its own set of
sockets (so it is a re-grip like any other) or a twist past a threshold on the same
one. A sockets-only answer keeps the model clean; it also means a reverse grip can
only be entered on a weapon with a socket that makes sense reversed.

**OPEN — what a grip is worth once it is orientation, not just "two hands".** Today
the model prices a grip only as *how many hands, and which is the power hand*
(`grip_of`). Orientation is a second axis of value: a reversed two-hand grip is not
the same lever as an upright one. That has to be priced before orientation ships,
or an icepick becomes free damage.

---

## 6. Two hands, two different jobs

**The front hand guides. The back hand is the power.** That is the truth the rest
of the model is built on, and it is not a stylistic preference:

- The front hand owns the line: it is the hand the aim follows, and the one that
  decides where the edge is going.
- The back hand puts weight into the cut: it is where the speed and the mass come
  from, and it pays for that in time.
- Neither is whole. A front arm alone has no strength behind it. A back arm alone
  has no guidance, which is why a two-hander used from the back hand alone is not a
  stance but a mistake the code already refuses (`locks_off` in `draw_candidates`).
- The trade-off is the reason a two-hander is worth drawing at all: two hands buy
  the line *and* the weight, and cost the second hand's weapon.

### 6.1 Finding: `HANDS.lead` and `HANDS.off` were backwards

Checked in the code, and the numbers did contradict the prose around them:

- `config.js` says, above the block, "The front hand guides a cut; the back hand is
  the one that puts weight into it" — correct.
- `body.js grip_of()` calls the back hand **`in_power`** and gives it the full
  one-hand power, with the front hand at `× HANDS.guide_scale` (0.82) — correct.
- Then the same `config.js` block gives `lead` (the front hand) `power: 1.05` and
  `off` (the back hand) `power: 0.95`, and `begin_cut()` applies `HANDS.lead` to
  hand 0 and `HANDS.off` to hand 1. The power hand was the *front* hand on one
  weapon and the *back* hand on the grip model. Two models, opposite answers.

Fixed: the split now reads `lead: { power: 0.95, slow: 0.93 }` (front: guides,
quicker, under-powered) and `off: { power: 1.05, slow: 1.06 }` (back: drives,
heavier, slower). The product of the pair is unchanged, so a two-handed exchange is
not a straight buff — but each hand's individual cut moved by 10%, which means
**any number measured before this swap measured the two hands with their roles
exchanged.**

What the re-measurement found, which is not what this section predicted: a
**two-handed** grip is untouched by the swap, because `begin_cut` applies
`HANDS.lead` / `HANDS.off` only when both hands are `held`, and a two-hand grip is
`held` + `grip`, priced by `grip_of()` instead. The numbers that moved are
**dual-wield**: kusanagi in the front hand 0.7622 → 0.6896 power (−9.5%), totsuka
in the back hand 0.9880 → 1.0920 (+10.5%), with the slow factors going
1.2900 → 1.1318 and 0.9300 → 1.0600. Seeded matches came out identical in outcome
(left 3 / right 9, the same per-chassis wins) with the mean round 62.2 s → 63.2 s
and KOs 10 → 11 at n = 12 per split, which is too few to call a difference. The
trial is `tools/two-hand-trial.mjs`.

One thing the fix does **not** touch: the split is keyed to hand **index** (0 is
always "front"), not to which hand is actually nearer the opponent. On a facing
flip the roles do not swap with it. That is a real modelling question and it is
left where it is — see §12.

---

### 6.2 Putting the steel away is the same double tap

A sheathe is the weapon going to its own anchor on the body, and the hand taking it
there. The gesture is the double tap that releases a grip, with one difference in
what the hand was holding:

- **A hand on the other hand's haft** lets go of it and puts nothing away, because
  it was holding nothing of its own.
- **A hand holding its own steel** takes it to the anchor and puts it there.

What makes it a sheathe rather than a release is the **column**: the stick has to
be taken in to the body first, so the hand is already at the place the anchor is.
A double tap with the column driven out is two lines and nothing else. There is no
sheathe button, and there is no chord left over from one: the brace is gone (§2).

---

## 7. Feet: heel-lock is the walk/kick selector

Each side has its own **stability**: what share of the load its foot is carrying.
That share decides what the foot may do, and the rule is enforced **before the body
gets the input**, because the body reads any raised foot key as "that foot is
wanted" and would otherwise lift a foot that cannot leave the floor.

- **A side carrying more than its half of the load is locked.** Its tap is dropped
  in the pad layer: the foot stays planted, the stride never starts, and the stick
  can keep asking.
- **Bending that knee frees it.** This is why the knee is load-bearing rather than
  decorative: it is the key that turns a locked heel into a foot that can leave.
- **A body standing evenly is free on both sides.** It is weight that locks a heel,
  not pose — a rule that locked a body at rest would deadlock the walk, which is
  exactly what an earlier version of this rule did before it was wired.
- **A pivot needs the foot it pivots over.** Holding the ball of a foot you are not
  standing on presses nothing, so the hold is ignored on an unloaded side: the ball
  takes the weight or there is nothing to turn over.

What the two verbs do once the foot is free:

- **A tap takes the ball of the foot up.** The foot travels, the stride is the
  leg's own geometry, and the body follows the limb.
- **A hold presses the foot down.** The heel and the toes come off the ground and
  the body turns on the ball: the hip opens in place and the knee may engage or
  not. This is a pivot, not a step — the foot does not move, the body turns over it.
- **A kick is a freed foot, then a knee, then the foot again.** A short soft kick is
  foot and knee together with nothing after.
- **The jump is the leg's whole cycle.** Both knees held is the drop, and its depth
  is what the legs have to give back; the knees coming out of the bend arms the
  launch; a foot tap spends it. Height comes from how far the body went down and how
  far the knees were let out again, so it is earned by the body rather than pressed
  into it.

### 7.1 Hinge: knee and foot held together

The hips keep their distance from that foot and the leg is still free to rotate
about it — the same operator as the shoulder hinge in §3, applied at the other end.

**As built, it is a constraint and not a plant.** A plant is a hard write: the hips
go where the foot is. A hinge holds a *distance*, so it cannot be solved by writing
the body's position from the foot — that teleports a body that was driven off its
own leg, in one frame, with no strain and nothing to read. Instead the distance is
taken when the pair is closed, and every frame the hips are **pulled** toward where
that distance puts them at a finite rate: 2.4 units/s, which closes half a unit of
error in about a fifth of a second. Shove the body off its foot and the first frame
moves it 0.02 of the 0.5 it owes; the rest is paid back over the next few beats.

**OPEN — the pull rate.** 2.4 units/s is one number on one measure: how much gap
closes per second. Whether the hinge should be stiff enough to feel like a joint and
soft enough to strain, and whether the rate should depend on the load on that leg,
are both undecided.

**OPEN — what a held hinge is worth.** The distance and the free rotation are the
whole of it today; whether the hinge should also *resist* being pushed (a brace, a
strut) or only carry is open (§12).

**OPEN — the stability ratio's basis.** The rule as built reads the share of the
load between the two feet and puts the lock at "more than half". The half is the
obvious place and it is not a measurement: whether the ratio should be over
pressure under each foot, time since the last step, or both, is still open, and so
is the threshold that turns a share into a lock.

**OPEN — pivot limit.** How far a locked heel will let the pelvis turn before the
knee has to bend. The number is what decides whether turning on a planted foot is a
technique or an exploit.

---

## 8. Line over blade

**Aim at the body. Never cut at their sword.** Their blade is an obstacle, and it
is resolved by structure — the inside of the line, the angle that owns the air, the
CAM the match already runs — not by aiming at it. A player who points at the sword
is pointing at the one thing in the exchange that cannot be damaged.

This is also why the sticks position and do not aim: an aim axis invites the player
to chase the blade, and the model is built to punish that.

---

## 9. What the body still does on its own

The player drives eight segments and two columns. Everything else is the body
being a body, and it must not need a button:

- balance, and falling when there is none
- the pelvis and chest roots (§4)
- heel-lock, and refusing a stick that asks for something the feet cannot do
- the tissue under the movement (bones, muscle, fascia) — the same layers the
  damage model already reads
- the face, the breath, the idle. A titan standing still is still standing.

---

## 10. What is built

The scheme is in the code as of this pass. What exists:

- **`src/controls.js`** — the scheme as a mapping with no world in it: `PAD` (the
  ten buttons, the three times a button can have, the cam, the jump), `stick_gain`,
  `columns`, `roots` (crossed columns, two hip-point roots, counter-rotating
  chest), `chain` (driven / carried / released), `GripLatch` (a press that is still
  on at arrival, and the double tap), `Rig` (pad → the eight segments, the two
  columns, the taps, the holds, the cam, the hinges and the loaded jump), and
  `channels` (the flat object the rest of the game already reads).
- **`src/pad.js`** — the body side, attached from **outside**: `Fighter.prototype`
  is patched rather than `body.js` edited, and every change is behind `a.pad`, so a
  brain-driven fighter takes the original code path and pays nothing. It owns the
  grip (`grip_anchor` / `close_grip` / `release_grip`), the sheathe, the regalia,
  the elbow's cam and extension (an instance-level override of the tissue arm solver
  whose only changed law is the bend), the two hinges, the held foot, the jump, and
  the **heel-lock gate**, which drops a foot tap on a side that is not free before
  the body reads it.
- **`src/input.js`** — the pad is the primary path: a connected pad goes through the
  rig and produces the same channels the keyboard does, and it imports `pad.js`, so
  loading the input layer is what attaches the pad's verbs to a body. The keyboard
  keeps its own named keys beside it and still works with a pad plugged in.
- **`src/anchor.js`** — the body as a rack: `ANCHORS` (right hip, left hip, back,
  lower back, shoulder; each a point in the body's frame with a grab radius and what
  a hold there is worth), `point_in_direction` (which point the sticks point at),
  `HAND` (where each hand hangs), `reach_distance` / `reach_time` (the hand's travel
  is a speed, not a timer), `world_point` (where a point is in the world) and
  `grab_point` (the point on the other body a reaching hand lands on). Nothing here
  knows what a shield is: the aegis hangs on the shoulder like the hammer hangs on
  the hip.
- **`src/ui.js`** — no belt row and no ring: the HUD shows the front hand's weapon,
  its charge and the hands' grip, and a single line for the weapon the back hand drew
  for itself. A body's state is its hands, not a list of what it owns.
- **`src/config.js`** — the corrected `HANDS.lead` / `HANDS.off` (§6.1) lives in the
  file that owns the numbers, and the split is no longer patched at import time in
  the control layer.
- **`test/controls.test.mjs`** — twenty-six guards: the gain, the crossed columns,
  the three states, the latch, the miss, the double tap and its window, the d-pad
  duplicates of the four limbs, the foot tap against the foot hold, the knee that
  bends without lifting a foot, the cam, both hinges, the earned jump, the thrust off
  the column, the sheathe gesture, the heel ratio, and the regalia order.
- **`test/hinge.test.mjs`** — three guards on the constraints themselves: the hinge
  pulls the body onto the distance instead of teleporting it (one frame of a half-
  unit shove moves it 0.02, and the gap closes over the next few seconds), the
  heel-lock gate refuses a tap on a loaded foot and a bent knee frees it, and a
  pivot needs the weight on the foot it pivots over.

Built and not yet believed: a crouch is both columns back, a sheathe is the anchored
double tap, and a jump is a drop and a launch — but none of the three has been
pressed on a pad, because there is no pad on this machine. The channels and the body
say the right things in the tests; whether the timings *feel* like verbs is unmeasured.

The channels carry a per-hand `aim` (each hand's line off its own column), and
`begin_cut` reads it: a pad-driven hand cuts on its own column's line, while the
keyboard and a brain — which produce no per-hand aim — still cut on the single
`a.x`/`a.y` plane, as they always did.

Still not built, deliberately: grip orientation (§5.3), the high step, blade
release, and reversed grip. The body also still runs `windup / extend / recover`: the
cut is scheduled, not emergent. That is the next real piece of work, and it is
larger than the input layer — it changes what a cut *is*.

`brain.js` is not touched by any of this. The AI keeps the body it has; the loop
stays a policy layer over it.

---

## 10.1 The bare working mode

The working frame since 403ad40 is **bare**: the fight and the kit both carry no
steel unless the URL asks for it. It is how the grapple and the body's own
answers are being developed while the weapons wait for David's call to return.

- **The frame.** `begin_fight` builds duels with `bare = true` by default; the
  `?weapons` URL flag opts back into steel (belt, draws, the armed grapple and
  its calibrated holds, the ranged answers). Everything the steel gates still
  runs underneath: the armed sim checks and the armed roundrobin keep gating
  the code while the working view stays bare.
- **The strikes.** Bare hands do not cut on their own. The bare gate in
  `begin_cut` admits exactly one strike: the reflex counter (`a.answer`) —
  the body that reads an incoming line may answer it. The answer machinery is
  bare-aware: it scans the foe's LIMBS (the wing included — a buffet is an
  incoming line like any hand), answers inside the threat's own reach in the
  bare frame, times the counter so the two lines cross, and plants the feet
  before it fires (a walking body is never balanced against a kiting wing).
- **The wings live in bare.** The buffet is a feature of the design ("the
  wings are limbs of their own"), so `setup_round` keeps the wing line on
  the bare frame. The answer to it is the hand: the grapple table's wing
  points are takeable on a body that wears wings, and the wing-hunt names the
  wing between her swings.
- **The grapple is the main event.** Bare, every empty hand wants the hold
  inside the arm's reach, and the anchor table (see DESIGN, the grapple
  section) is what the hands take.

---

## 11. Not in this document

- **No authored combos, no combo cancels, no input buffer.** Timing modifies
  physics; physics makes sequences. A combo list is the same mistake as a menu.
- **No aim assist, no lock-on, no camera control.** The body points; the camera
  follows.
- **No tutorial of the grammar.** A hand that reaches for its weapon teaches the
  reach by doing it.

---

## 12. Open rules

Everything still undecided, in one place, so nothing gets quietly settled by an
implementation:

1. **Stick radius gain** — the mapping from stick deflection to column travel, and
   whether the centre is quieted.
2. **Twist ratio** — degrees of hand rotation per degree of stick roll, absolute or
   ratcheted (§5.3).
3. **Grip orientation** — discrete re-grip at a second socket, or twist on a held
   press; and what orientation is *worth* once it exists (§5.3).
4. **Reversed grip** — its own sockets, or a twist past a threshold.
5. **Blade release** — whether letting go of a held weapon is a hand release, a
   throw, or a separate disarm, and what the steel does on the way down. (The
   grapple and the throw already have their own paths; a dropped cut does not.)
6. **High step** — what the grammar does when the knee is folded past a stride:
   a step over an obstacle, a knee strike, or both, and which button owns the
   difference.
7. ~~Elbow as a second trigger stage~~ — settled: layout A with the d-pad
   duplicate (§2). Live again only if a two-stage trigger is re-priced against a
   grip that has to be held at half.
8. **Rest pose** — armed rests in a guard, empty hands rest at the hips; whether the
   rest is a pose the body holds or a state it falls into.
9. **The double-tap window** — the grammar is settled (a pair lets go, a landed cut
   stays landed); 0.16 s is not, and should be measured against the cut's cancel
   rather than chosen by feel (§5.2).
10. **The stability ratio's basis and threshold** — the gate is built and reads
    "more than half the load", which is the obvious place and not a measurement;
    pressure, step timing or both, and where a share becomes a lock (§7).
11. **Pivot limit** on a locked heel (§7).
12. **Release weight** — what a released limb is worth as it falls: does a falling
    hand cut? A falling knee land? Gravity as damage or gravity as theatre.
13. **Counter-rotation gain** — chest against pelvis (§4.1).
14. **Front/back vs hand index** — the `lead`/`off` split is keyed to hand 0/1, not
    to which hand is nearer the opponent; whether facing should swap the roles
    (§6.1).
15. ~~Trinket buttons~~ — settled: the stick clicks (§2).
16. **What a hinge is worth** — the distance and the free rotation are built, and
    the pull is one rate (2.4 units/s); whether a held hinge should resist being
    pushed, and whether the rate should follow the load on that leg (§3, §7.1).
17. **The jump's charge curve** — how much of the drop survives into the launch,
    and whether a knee let all the way out gives back more than a knee held short
    (§7). Today it is the load time at the drop's depth, which is one guess.
18. **The arm's cam** — a cam flips which side of the line the elbow breaks to;
    whether a cammed arm can be *seen* as a different line (an edge presented) or is
    only a posture the cut leaves through (§2, §3).
