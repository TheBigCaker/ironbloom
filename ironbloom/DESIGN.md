# Ironbloom — design decisions

Deferred decisions and lore direction. Nothing here is implemented yet; this file
exists so the intent survives until the phase it belongs to.

## Armour (deferred — after the tissue layers)

The armour is stripped from the working view while the tissue is built: the game
boots on the bare endoframe (skeleton view), the kit still mounts underneath it,
and `?armor` in the URL is the one way back to the full kit on the body. The
capture tool's hand-in stills pass `&armor`, so the shipped look keeps its
plates while the work happens on the frame.

Direction given for the per-titan armour sets:

- **Jupiter — Roman legionnaire in full plate.** Not a gladiator, and not a
  fantasy knight either: the silhouette is Imperial Guard from Elder Scrolls.
  Layered plate over mail, heavy segmented bands, broad shoulders, crested helm,
  his aegis board reading as a scutum. He is the Roman god, so the source is
  Roman, not Greek-glabiator: *lorica segmentata* banding rendered as solid
  plate, *galea* with a transverse crest, *manica* on the sword arm, *balteus*
  across the waist. His stout frame is the one that can carry that much metal.
- **Mythology as the reference set, not generic fantasy.** Pull from traditional
  Roman/Greek depictions for Jupiter, Persephone and Apollo rather than inventing
  a house style — attributes carried as armour motifs (Jupiter's eagle and
  thunderbolt, Persephone's pomegranate and wheat, Apollo's laurel and sun disc).

Still open from earlier: the four sets stay distinct (samurai / gladiator /
gardener / messenger-archer were the working identities), and the hips armour
must keep following each titan's own pelvis width and depth.

Wiring, as the code actually resolves it: the board is a *slot*, not a hand.
`shield_slot: 3` only says where the aegis sits in the belt; it is drawn like
anything else, it can be carried in either hand, and `strap: true` lets it go onto
the arm so the hand can take a haft. `take_hit` reads the hand the board is
easily in (or the arm it is strapped to), so a board in the belt guards nothing.
Neither titan has a fixed off-hand any more: `off_slot` is whatever the back hand
actually drew.

## Weapon model (implemented)

- **Jupiter** — four weapons, no ranged: hammer, longsword, gladius, aegis.
  Either hand can draw any of them, and the draw policy is built, not a slot
  constant: the front hand draws first (an off hand armed before the main hand
  fought one-handed behind a board), the back hand takes a haft only when the
  front steel is one, and the board is the back hand's last choice, not its
  first — an edge while any edge is unspent, the board only when the body has
  nothing else on it (`off_pick`/`off_first` are retired dead config; the
  policy lives in the brain's draw mode). The board is a *mobile* guard: 45% in
  a hand that is not committed, 25% strapped to the arm while both hands are on
  a haft, nothing at all from the belt. The sim's board-share bound keeps the
  board from becoming the whole fight.
- **Two-handed weapons** (`two_hand`) want the back hand and take it when it is
  free. Used one-handed they cut at their own `one_hand` factor (hammer 0.62,
  longsword 0.72, kusanagi 0.86 — a two-sword blade is not a two-hand form
  missing an arm) or, with only the steering hand on them, 0.82 of that.
- **Persephone** — her wall is the opposite trade: planting roots her for the
  grow, so her protection costs movement, where Jupiter's costs a hand.
- **Susanoo** — real dual wield (Totsuka in the back hand), no shield. The
  second line of steel is paid for twice: the kusanagi drops to one hand, and
  `cam_mult: 0.88` for the second line. He can also two-hand either blade by
  leaving the back hand on the haft.
- **Apollo** — bow and one melee; range is his defence.

## The organ layer (from the Sol-Mech manifestos)

Source: `Sol-Mech-R-D/Somynence` — `Sol_Mech_Manifesto.txt`, Volume II Doc 2
(Anatomy & Engineering Audit), and the same document per titan in Volumes III–V.
Every organ is a real subsystem carrying a biological name, and the four titans
run *different* metabolisms — this is the body plan the tissue layer is missing,
and it is per-titan, not generic.

**Susanoo (00-E, the storm) — biomass.** Cranium: Upper Room (habitation),
Pineal Gland (diamond-optical black box), Sensorium (Oni mask). Neck: Maw
(omni-intake shredder), Esophagus (kiln/torrefaction), Throat (gasifier, called
*Stomach 1*), Cecum (termite mound, silent H₂). Thorax: Eden Core (three-tier
farm), Thymus (Krypton compute blades — the AI governor), Cistern (*the Heart* —
pilot cockpit). Abdomen: Gizzard (*Stomach 2*, sorter), Liver (BSFL refinery),
Spleen (wire-arc foundry), Omentum (chiller), Pancreas (Hourglass sand battery).
Kidneys (aluminium hydrolysis). Pentarchy drive: sacrum flywheel + two shoulder
and two hip gyros. Vascular: the 9-Ply Immortal Artery. Sode condensers.

**Jupiter (00-W, the stone) — geology.** Upper Room, The Spike (geothermal
harvester), Crucible (*stomach* — plasma arc furnace), Separator (*liver* —
centrifugal density sorter), Foundry (*spleen* — continuous caster), Fixer
(*kidney* — nitrogen arc reactor), The Slab (*skin*), Templar Suite.

**Persephone (00-S, the flesh) — microbial.** Upper Room, The Womb (cryo-genetic
bank), Mulcher (*gut* — anaerobic digester), Vats (*blood* — microbial synthesis
array), Loom Arm (manufacturing), plus Sequoia / Gaia Tiller / Wain trailers.

**Apollo (00-N, the light) — air.** Envelope (hull), Wings (solar array),
**Lungs (cloud harvester)**, Oracle (*brain* — stratospheric server), Omentum
(chiller), The Beam (power transmitter), landing gear, Academy Suite, Hermes
skiff.

Mapping onto the tissue stack: these become the viscera layer under the existing
`LAYER_ORDER`, each organ an object with volume, perfusion and a nerve/vessel
supply, attached to the bone group it sits in. The gut and cardiac nerve clusters
finally have something to wrap. Do not invent organs outside this list — the
manifesto is the canon, and it makes the four titans structurally different
rather than reskins.

**Weapon belts (settled).** Four slots each, at least one ranged, at least one
thing that needs both hands. Susanoo = Kusanagi + Totsuka in the two hands, the
Sakahoko naginata on his back, the Mizuchi bow over it. Persephone = The Harvest
+ The Bloom. Jupiter = hammer / longsword / gladius / aegis, no ranged weapon.
Apollo = solar bow, saber, mace. **Every titan opens sheathed**: the draw is the
first beat of the round and iai is a real opening rather than a gimmick.
Susanoo's second blade costs him the 0.88 cam multiplier. The older longsword /
staff / scythe / dory / katar / tanto / nagamaki forgings stay in the armoury
table and out of the belts. The Bloom is still the better source for her planted
wall than a generic vine.

## Weapon provenance

Three labels. Every entry in `config.js` carries one as a `// PROVENANCE:` line
above the weapon, so the table and the code cannot drift.

- **attested** — the named object is in the primary text or the archaeological
  record.
- **later tradition** — the name is real; the form or role we use is a later
  overlay.
- **house** — ours, at most built on an attested category. Not canon.

| weapon | label | note |
| --- | --- | --- |
| `kusanagi` | attested | Kusanagi-no-Tsurugi, from the Orochi's fourth tail (Kojiki, Nihon Shoki); the odachi form is ours |
| `totsuka` | attested | the ten-fist sword that took the Orochi's heads before the tail gave up the Kusanagi (Kojiki) |
| `sakahoko` | attested object, house form | Ame-no-Sakahoko, the spear Izanagi and Izanami stirred the sea with; the naginata form and the loan to the son are ours |
| `mizuchi` | house, on an attested basis | no mythic bow named Mizuchi is sourced; built on the hama-yumi / hamaya below |
| `nagamaki` | house (attested class) | a real Japanese polearm; this one is ours |
| `wakizashi` | house (attested class) | the short half of the daishō |
| `tanto` | house (attested class) | Heian-era dagger |
| `aegis` | attested object, later-tradition form | the aegis is Zeus's in Homer and is not a carried shield |
| `hammer` | house, no basis | Roman Jupiter has no hammer; "Earth-Shaker" is Poseidon's epithet |
| `staff` | house | armoury only |
| `pilum` | attested | the Roman legionary javelin |
| `gladius` | attested | the Roman short sword, Numantia type |
| `longsword` | house (mediaeval class) | nothing Roman about it |
| `harvest` | house | the naginata form is attested; the mono-filament edge is not |
| `bloom` | house | the war fan (*tessen*) is an attested class |
| `scythe` | house, no basis as a weapon | a farm tool |
| `spear` (DORY) | house (attested class) | the Greek hoplite spear; its leftover Persephone tag is ours |
| `katar` | house (attested class) | Indian punching dagger |
| `solar_bow` | attested attribute, house object | Homer's Apollo is the far-shooter; the named bow is ours |
| `saber` | house (attested class) | |
| `mace` | house (attested class) | |

**The Mizuchi bow.** No mythic bow called Mizuchi could be sourced, and the "from
Rai" attribution has no source in the project or in the texts we can check, so it
is not labelled attested — that was the mistake the earlier "canon" paragraph
made. It stands on the **hama-yumi / hamaya**: the demon-breaking bow and arrow
given at a boy's first New Year and stood at the *kimon* to turn misfortune
away (Encyclopedia of Shinto, Kokugakuin; the *hama* word is older than the 破魔
reading, per the Nihon Kokugo Daijiten). A bow that faces a direction rather than
hunting is the right basis for a bow whose real payload is a root. Mizuchi as a
water-dragon is attested; the name on the bow is his.

## The storm (implemented)

One cloud, two states, read off the hand (`Fighter.aura`) so it can never be set
by a key or left stale by a swap:

- **sake-mist** — a sheath, the naginata or the bow. Anything standing inside
  `STORM.mist_reach` takes a stagger, refreshed while it stands there. The reach
  is set to the Sakahoko's own reach (2.15), so the mist covers exactly what his
  polearm covers and no more: inside melee distance a body is slower to the cut
  than he is. That stagger *is* his timing edge — there is no separate stat for
  it. It also means open-hand boxing favours him: fists happen inside the mist.
- **storm** — a sword out. The same cloud, electric: the line that loses a cam
  takes `STORM.shock` through the steel and into the tissue. It is his own cloud,
  so a bind he loses costs him nothing extra; the storm is paid for by
  `cam_mult: 0.88` instead. Blade-to-blade and blade-to-arrow binds both discharge.

**stagger, snare and stun are three different things**, and the code keeps them
apart: a `stun` takes the command loop; a `snare` takes the feet, the lane and
the roll and leaves the hands free; a `stagger` is weight that has not caught up
and only costs speed. Nothing roots a body the way `stun` does.

## The regalia (implemented)

Both are one use per fight, on their own keys, and neither is a block.

- **Yata mirror** (`X`) — a 0.6 s window of pure reflect. Whatever finds him
  arrives on the body that threw it, whole; the mirror is spent on the first
  thing it catches, and the bounce carries no attacker so it cannot be reflected
  again.
- **Yasakani magatama** (`B`) — the cloud leaves the body and crosses the ring
  once: everyone else is snared, not stunned. A mirror already held catches the
  field like any other line and puts the root back on the caster.

## The hands (implemented)

A fighter does not own "a weapon in hand": each hand has its own state.
`hold[0]` and `hold[1]` are `{ slot, state }` with `free` / `held` / `grip`.
`hand_slot` is still the front hand's draw; `off_slot` is what the back hand
actually drew, and is −1 unless it holds something. `grip` means the hand is on
the *other* hand's weapon — the back hand on the haft. A free hand goes to the
haft on its own (`settle_grip`), and lets go when the steel leaves the other hand.

**The hands are not equal.** The front hand guides a cut; the back hand is the
power hand. `grip_of()` reads the number of hands on the weapon at the moment of
the cut: both = 1.00, driving hand only = the weapon's `one_hand`, steering hand
only = 0.82 × that. A board strapped to the back arm while both hands are on the
haft is 0.88/1.10 — the driving hand is doing its job with 3.4 kg on its forearm.

**The off-hand tax.** Any weapon in the back hand is weight the front hand's swing
is carrying: `load = mass × clamp(reach/1.2, 0.5, 1.6)`, `tax = min(0.22, 0.06 +
0.05√load)`, applied as `power × (1 − tax)` and `slow × (1 + 0.6·tax)`. One
formula, not a rule per pair: the gladius costs 9.9%, the board 13.4%, a hammer in
the back hand 17.2%. No tax when both hands are on the weapon being cut with.

`locks_off` now only belongs to hafts and bows — a shaft needs the second hand, so
it is not also a weapon. Swords and hammers keep the hand free and pay for it.

**The empty grip is a weapon.** With nothing left to draw, the hand press is a cut
with `UNARMED`, a real line on the same cam rules as steel.

**The draw wheel, on every body.** A draw belongs to a hand (`start_draw(hand,
index)`). Press an empty hand and it reaches for its natural pick — the last thing
that hand drew, else the first thing its side of the belt allows. The hand is
*aimed* by the direction control: `a.yaw` reads the pad's right stick, else
`,` / `.`, else the walk stick itself (`A` / `D`), because a hand reaching out
follows the body's hands. The aim is live for the whole reach (clamped to the
draw), not the first fifth of a second. No aim means it goes where it went last.
The wheel is drawn for *both* fighters — while a hand is in the air, and while the
front hand is empty, so the wheel is the belt read out, not a menu that appears
after a press. The back hand's own reach is `F`; a cut press while it is on the
haft is a cut, delivered by the driving hand.

**Iaijutsu angles.** A hand with the `iai` ability banks the stick angle all the
way through the draw, so the cut is thrown on the angle the hand turned to while
the steel was still travelling, not the one it pressed with. Nothing on the body
moves while the angle is being chosen.

## The hook (implemented)

The Sakahoko's thrust does not let go: a landed thrust sets a `drag` on the body
it found and pulls it toward him over 0.28 s, resisted by mass
(`BODY.mass / target.mass`, capped at 1.4), with a stagger on the way. It fires
only on a `thrust`; a cut from the same blade is just a cut.

Still open from this pass: the regalia have no meshes and no aura visuals, and the
samurai armour is a silhouette job.

## Jupiter's aura and trinkets (implemented)

- **Spark** — built. An empty hand throws the charge: the fist's line is the
  arc (WEAPONS.spark — the charge in an empty hand, 0.96 m and 9 power against
  the fist's 0.55 and 3, on the punch's own timetable), it lands as any cut
  does where its line reaches, and `Fighter.aura` returns `spark` for the
  bare hand with the HUD printing it. Steel grounds the charge: any weapon in
  the front hand turns the aura off, and a hand holding steel throws no arc.
  Throwing a weapon — and any weapon can be thrown by him — is his other range.
  Measured in bare: the arc is one of the few things that reaches Apollo at her
  kite, and it lands two or three times a match.
- **Eagle** — built. A trinket, one use: the eagle takes one weapon that is on
  the ground or spent and returns it — his own steel back to its hook, anything
  else hanging on the body as spolia, which is why throwing first is what pays
  for a theft.
- **Second trinket** — open.

## Weight, the pair, and the two hands (implemented)

Every weapon carries `mass` in real kilograms and `pob` — the point of balance, as
a fraction of `reach` out from the hand. Heft is the moment of inertia about the
hand, `mass × (pob × reach)²`, normalised so the Kusanagi is 1.00 and compressed
by a fourth root. The raw range is roughly 40:1 (a knife against a hammer head),
which is true and unusable as a coefficient; the fourth root keeps the ordering
and makes the hammer playable.

| weapon | kg | pob | heft |
|---|---|---|---|
| tanto | 0.35 | 0.10 | 0.36 |
| wakizashi | 0.65 | 0.12 | 0.55 |
| gladius | 1.25 | 0.14 | 0.66 |
| longsword | 1.45 | 0.14 | 0.80 |
| kusanagi | 1.60 | 0.16 | 1.00 |
| mizuchi (bow) | 0.75 | 0.45 | 1.10 |
| aegis (board) | 3.40 | 0.30 | 1.15 |
| mace | 1.40 | 0.70 | 1.44 |
| spear / dory | 1.40 | 0.38 | 1.59 |
| sakahoko | 1.90 | 0.36 | 1.80 |
| hammer | 2.60 | 0.78 | 2.23 |

Masses and balance points are the historical ranges: katana 0.95–1.25 kg
(swordis.com), longsword 1.3–1.5 kg with its point of balance about 136 mm up a
956 mm blade (A&A Milanese, Ensis Sub Caelo), gladius 1.2–1.6 kg (Wikipedia),
zweihänder 2.5–4 kg. A haft balances near its middle, a hammer at the head.

Three things read the heft:

- **One hand on a two-hander.** The `one_hand` factor is scaled by
  `1 − 0.18 (heft − 1)`: the longsword drops to 0.75, the hammer to 0.48.
- **The pair.** The off-hand tax load is `mass × clamp(reach/1.2) × (0.70 +
  0.60·pob)`, so the back-hand ladder is gladius 10.3% → board 13.0% → hammer
  15.1% on a front gladius.
- **The cam.** `1 + 0.05 (1 − heft)`, clamped: a handy weapon arrives on the
  inside sooner and wins the bind more often.

**The hands are not equal.** With steel in both hands the front hand is braced —
`power × 1.05, slow × 1.06` — and the back hand is loose and quick — `× 0.95` and
`× 0.93`. This is the lead/rear split of every two-handed discipline (and of
boxing: the lead hand is the fast one, the rear the power one), and it only
applies when each hand has its own weapon: on one weapon, both hands are on one
lever. Measured on the same Totsuka: 0.95× the solo cut from the rear hand, and
1.05 × (1 − tax) from the braced front hand.

**Holding a two-hander in one hand on purpose.** `F` takes the back hand off the
haft and keeps it there (`no_grip`), and `F` again puts it back. E with a free back
hand draws that hand's own steel. With the haft held one-handed the cut is at the
weapon's `one_hand` factor times the heft penalty — the hammer is 40%.

## The side-step (implemented)

The lane is the third axis, and leaning is not going. `V` commits a side-step:
0.90 of the lane over 0.28 s, eased, with a 0.50 s cooldown, direction from the
lean (`←` / `→`) and the lead foot when there is no lean. A committed step owns
the body — forward input is ignored until the foot lands — and it is what takes a
body out of the lane a cut is in, because `resolve` already misses anything more
than `LANE_REACH` out of line.

**The wheel reads the direction control.** `A` / `D` (and the pad's left stick, and
`, ` / `. as a fine axis) aim the hand; `←` / `→` only lean. These were one axis
until now, which meant that leaning to set up a side-step silently changed which
sheath the hand reached for. The body's lean and the hand's choice are two
decisions and they get two axes — but the hand follows the same stick the body
walks with, since both are one direction control.

## The grapple (implemented)

A hand can reach for the *body* instead of the belt, and after that it is the same
machinery a cut runs on — a reach that commits a hand, a score, a bind, a winner.
What changes is what the line lands on: leverage instead of tissue. "Of two
swordsmen of equal stature and equal sword ability, the better grapple will win" —
the hold is not a coin, it is a score.

- **Reach.** `GRAPPLE.reach` is 0.80 m from the chest — the arm, not the steel —
  and closing takes `GRAPPLE.reach_time` (0.16 s). It is universal with an empty
  hand; Susanoo and Jupiter can also take hold with steel in the fist, at
  `GRAPPLE.armed` (0.72) of the grip, because a hand full of a weapon cannot
  close as hard. Persephone and Apollo only ever grab with an empty hand.
- **The table.** Every grappleable point on a body is grappleable: the anchor
  table is the whole body — head (skull, jaw, neck), torso (chest, belly, waist,
  hips), arms (shoulder, upper arm, elbow, forearm, wrist, hand, both sides),
  legs (thigh, knee, calf, ankle, foot, both sides), back (spine, shoulder
  blades, waist back) — forty points plus the wing pair for the chassis that
  wears them. Each point carries its own grab width (a hip is a broad take, a
  wrist is a handle) and its own lever, and the lever is the class of the hold:
  a waist, a hip or a thigh (0.90-1.00) is a throw loading — drive it and the
  pressure fills; a wrist, a forearm, a collar (0.60-0.85) steers and rides — a
  ride that builds nothing is dropped and the hand reaches again; a head is
  control-not-leverage (skull 0.70, jaw 0.65). The wing root (0.85) is a limb
  stop: see the pin below. The throw and the roll-out read the lever of what is
  actually held: power ×(0.35+0.65·lever), stun ×(0.60+0.40·lever).
- **The reach aims.** The direction control is the aim, in body-local mapping
  on the bare and armed frame alike: forward-down for the belt and the hip
  where the throw lives, up for the collar, the traps and the jaw where the
  steering is. The point a hand takes is scored against the table, takeable
  only inside the arm's reach plus the point's own width — a direction that
  scores an unreachable point does not whiff the hold, the hand lands on the
  nearest thing that is there. The low game closes deeper before pressing; a
  thigh taken at the arm's far edge was a miss.
- **The brain names its point.** The table is offered as choices, not only as
  a direction: a command can NAME the point its reach takes (the wing, the
  waist, whatever the situation wants), and the hold honors the name when the
  point is takeable from where the hand hangs, falling to the direction pick
  when it is not. The wing-hunt is the case that makes the channel earn its
  keep, below.
- **The wing is taken, not weathered.** Apollo's buffet is an incoming limb a
  metre and a half out, and the answer to it is the hand: a grip whose anchor
  is a wing point pins the limb (no flap, no buffet while pinned — a wing in
  someone's hand beats nothing), and the brain names the wing when the buffet
  is live, between her swings, reaching up to the root at chest height on the
  back. A hold that is not the wing lets go for it while the threat lives; a
  wing hold is not dropped while the threat it answers stands. A stun the hand
  carried INTO the grip does not release it; only a blow that arrives while
  the hold stands does — the any-line-breaks-the-hold law above is untouched.
- **The wings have tissue.** The wing's bones, joint capsules and quills are
  their own tissue objects in the bone and shared classes, on the body's
  perfusion clock, fed off the arm's vascular bed with the beat's own demand.
  The share of a blow the wing keeps off the body is paid in feather and bone:
  WING.guard is the full-health guard, and the wing's own integrity scales
  what is left of it, so a wing that has taken its beats covers less.
- **The spark grounds into an arc.** (Jupiter, not the grapple — recorded here
  because it is the empty hand's other answer.) See the aura section above.
- **Score.** `mass^(1/2)`, footing (`balanced()`), the direction control read as
  weight (`push`: leaning into the hold loads it, leaning away gives it up), and the
  stagger the body is carrying. A heavy chassis is leverage; a body off its feet
  cannot push `GRAPPLE.brace`.
- **The hold.** Pressure is the *difference* between two scores
  (`|sa − sb| / GRAPPLE.power`), so two equal bodies load nothing — that is the
  deadlock, and after `GRAPPLE.break_after` (2.4 s) both let go with a stagger and
  no damage. A body that has been grabbed but never grabbed back still braces at
  `GRAPPLE.held`, and a hold it out-pushes breaks after `GRAPPLE.defend_break`.
- **The stance goes where the weight goes.** The losing body is walked toward the
  winner at `GRAPPLE.slip` (its feet go with it — it is a slide, not a step), and
  when the pressure fills (`gain >= 1`) the winner throws it: `GRAPPLE.throw` into
  the tissue, a stagger, and the thrower keeps the initiative. Any landed line
  breaks the hold: a grapple is not a lock to sit in.

Section 28 pins the reach, the score, the throw and the deadlock.

## The kits: four weapons to a titan

Every chassis carries four weapons, two trinkets and one aura. What is canon and
what is house fill:

| Titan | Belt | Canon | House fill |
|---|---|---|---|
| **Jupiter** | hammer, longsword, gladius, aegis | all four | — |
| **Susanoo** | kusanagi, totsuka, sakahoko, mizuchi | all four | — |
| **Persephone** | torch, sickle, whip, key scepter | the torch (Eleusinian), the scepter (in her hand) | the sickle, the whip, the keys |
| **Apollo** | solar bow, saber, mace, hunting spear | the bow, the saber, the mace | the spear |

The spear was tagged Persephone, which was ours and was never canon: the dory is
attested Greek, and it is the far-shooter who wants something to hold between the
bow and the clinch. The Harvest, The Bloom, the scythe and the katar are no longer
hers (see the pomegranate, below); they stay in the armoury as the old house fill.

**Trinkets.** Susanoo has both (the mirror, the beads). Jupiter has both now: the
eagle and the flint, with spolia opima folded into the eagle — it fetches loose
steel, and loose steel that is not his hangs on his belt.

## Why the archer lost, and what it cost

Apollo went 0/18 after the weight pass. It was not the heft model. Three
mechanical faults, found by accounting for damage per side rather than per match:

1. **A bow inside its own range read as "draw".** `decide` sent the archer to
   `draw` when the foe was under 1.15 m; with the bow already in hand, `draw`
   pressed nothing. He stood in the clinch. He lands 0 melee strikes, not a few.
2. **A 1.6 s sticky.** Having drawn the bow he refused to put it away for 1.6 s,
   which is the whole clinch. Now 0.8 s.
3. **A planted shot was halved for balance.** The support triangle is a *walking*
   rule, and halving a shot because a tall titan's centre of mass sits high taxed
   him for his own silhouette. A planted archer is braced by the ground.

He now goes 3/18. The cost is real and it is Jupiter's: Apollo's three wins are
all against Jupiter, whose reach (1.25 longsword, 1.30 hammer) loses to 1.85–2.05
poles, and whose aegis plate turns cuts to 72% but a *point* to 135% — which is
what an arrow is. Jupiter fell 4/18 → 0/18.

That is the shape of the current table: the pairings are deterministic (the same
winner on every seed), so a change does not soften a matchup, it flips it whole,
and the bottom slot simply moves to whoever the change did not help. Persephone is
now the outlier at 9/9, mostly in 23–40 s with two 2 m poles and the reap economy.
Real balance has to come from the two open questions — does the carried aegis stop
an arrow, and does the plate blunt a point — not from tuning one body's numbers.

## Jupiter's range (implemented)

He had no ranged weapon, no throw, and no way to answer a polearm. The armoury had
a pilum tagged for him and he could not lift it off the belt, because `begin_throw`
was gated on the weapon's `type: 'throw'` and every blade on his belt was `blade`.

**Any weapon in his hand is a throw.** `can_throw` is a class flag, not a weapon
stat: the hammer, the longsword, the gladius leave the hand. The board does not —
a shield in the air is not a shield. What leaves is `throw_line(w)`: a pilum keeps
its own speed and power; anything else is a mass an arm let go of, so
`speed = 26·√(1.6/m)` and `power = 4 + 6m`. The hammer goes 20.4 m/s at 19.6;
the gladius 29.4 m/s at 11.5. Heavy is slower and hurts more, and no weapon needs
a second stat line. The hook it came off is spent and the thing lands on the
ground, where it is a real object: `match.loose`.

**The flint** (`T`, once) — Jupiter Lapis, the stone the oath was sworn on and the
oldest thing he was ever pictured holding. Struck, it stays lit until a line
lands: that line is a **point** (thrust, ×1.25) and the hand it finds lets go of
its steel. `knock_loose` spends the target's slot and drops the weapon on the
ground — it is not destroyed, it is lying there.

**The eagle** (`Y`, once) — one flight, and it fetches loose steel. His own goes
back to the spent hook it came off; anybody else's hangs on his belt as spolia,
which is the spolia opima fused into the bird rather than kept as a third trinket.
A belt takes five hooks, no more.

**The bash** — a landed `AEGIS RAM` that was not turned aside knocks the weapon
out of the hand it hit, and if his other hand is open he takes it at once. A cam
turns the ram before it lands, so "not cammed" needs no extra rule.

**The spark** — an empty hand is a `spark` line, reach 0.96 m against the fist's
0.55, at power 9 against 3. Steel grounds the charge, so this only exists while
the hand is empty, and it is not a weapon on the belt.

**The plate was applied twice.** `resolve` multiplied the hit for `plate` and then
`take_hit` multiplied it again, so cuts landed at 0.72² = 52% and points at
1.35² = 182% — not the 72/135 the ability text promises. Removed from `resolve`;
the plate is now applied once, in `take_hit`, where arrows and steel both arrive.
This makes him *softer* than the 0/18 baseline, which was hiding behind the bug.

Measured after the range pass, before the tactics pass below: Jupiter 0/18 →
1/18 (one seed against Susanoo), Susanoo 6, Persephone 8, Apollo 3, cams 83 over
three seeds, suite green. The gain is
small because range was not the whole fault. Against Persephone he lands 7–12
strikes to her 54–83: he is not out-ranged, he is out-exchanged. His 1.30 m hammer
has to cross her 2.05 m Harvest, and arriving costs him the cut. The levers that
are left are all rules questions, not stat lines: what the board does about an
arrow, and whether a point is blunted by plate — or whether his plate should make
him *win* the bind rather than soak the damage.

## Why the bot could not play (implemented)

The tactics were the complaint and the tactics were guilty — but three of the four
faults were in the body, not the plan. All of them were measured before they were
believed:

1. **It answered a polearm from outside its own reach.** The camming reflex fired
   while `dist < max(my reach, theirs) * 1.02`, so a 1.30 m hammer swung at 2.09 m
   — a line that cannot reach cannot bind, so every one of those cuts was a free
   hit on its own recovery. Now `self.weapon.reach * 1.10`: you answer a line with
   a line you can actually put in the air.
2. **It fought at its own maximum range.** `want = 1.02 × reach` parks a short
   weapon exactly where the long one was built to work. `press` now reads the
   reach difference: a body whose weapon is shorter than the other's fights from
   *inside* — it swings on the way in and keeps walking until it is closer than
   its own steel.
3. **It walked through its own swings.** Every cut needs `balanced()`, and walking
   is what unbalances a body, so the press was unbalanced 69% of the time and
   swung **7 times in 70 seconds**. Footwork is now step-plant-cut-step: it stands
   while it cuts, walks while it does not.
4. **Stun was a lock.** Stun scaled with power and stacked with itself: a fast
   weapon landing twice a second held a heavy body in `recover` for **79% of a
   fight**. Crowd control now has **diminishing returns** (`CC`): the same kind of
   line repeated inside a 3 s window lands 0.62× each time, down to a floor of
   0.30, and no single line stuns past 0.65 s. Repeats of the *same* line pay;
   a different line, or the same one after the window, lands whole. Volume is
   damage, not a turn-denial engine.
5. **A flinch restarted the draw.** `command()` returned early while stunned, so
   the draw timer froze; combined with (4), the hand never arrived. A draw already
travelling now keeps travelling — a stun stops new commands, not committed
movement.

After (1)–(3) the spread was Susanoo 5, Persephone 7, Apollo 5, Jupiter 1 — the
brain changes helped everybody, and Jupiter least, because he was still stunned
64% of the fight. After (4) and (5), with the same bodies and the same weapons:

| | before this pass | after |
|---|---|---|
| Susanoo | 6 | 6 |
| Persephone | 8 | 5 |
| Apollo | 3 | 3 |
| **Jupiter** | **0** | **4** |

The two stun rules were measured against each other with everything else held
fixed. Under the hard 0.32 s cap: Susanoo 6, Persephone 5, Jupiter 4, Apollo 3,
cams 132. Under diminishing returns: Susanoo 7, Persephone 4, Jupiter 3, Apollo 4,
cams 114. The cap flatters whoever swings fastest (a fixed ceiling is a subsidy
for volume); the returns flatter whoever varies their line. Neither is "right" —
the returns version is the one that says volume is damage rather than turn denial.

Suite green either way, and Jupiter's cuts went from 7 per fight to 22. He
now beats Persephone on two of three seeds in about 40 s. Apollo is the bottom of
the table again (3/18, all three wins against Jupiter), which is the treadmill this
bracket has: pairings are deterministic, so nothing gets softened, the bottom slot
just moves.

What this says about the AI as a balance instrument: for three passes the bot was
read as "bad tactics" when it was actually prevented from acting — first by a
reflex at the wrong range, then by its own footwork, then by a stunlock, then by a
draw that could not finish. Tuning a body against a brain that cannot express the
intent measures the lock, not the body.

## Apollo's 3/18: a weakness, not a lock (measured)

Same instrument, and a different answer. Against Susanoo he is **not** prevented
from acting: stun coverage 13% (the earlier 57% was a measurement artifact — the
match builds new bodies per round, so a stale reference was counting dead rounds),
balance 69–80%, and he lands **24–25 arrows a round**. He is not locked out; he is
out-damaged, narrowly.

Per round against Susanoo: Apollo deals **~77** (24 arrows, ~3.2 damage each, on a
66 kg frame that dies to **3** kusanagi connects at ~33). The round ends 100–23 in
Susanoo's favour, twice. The margin is one weapon's worth of output, not a
rules fault.

Where that margin goes: `loose()` halves an arrow loosed from a moving body, and
while the archer's *planted* shots are full arrows, his balance percentage in that
matchup is 17–28%. The brain looses as soon as the charge passes 0.62 and the feet
are not planted, instead of **holding the draw until he has planted**. Against
Persephone he is balanced 75–80% and wins 3/3 with the same bow and the same
arrows — which is the control experiment that says the bow is fine.

So: Apollo needed a footwork/charge fix (one line in the shoot branch), not more
damage — applied below.

## The archer's brace (implemented)

Two changes, one principle: **steadiness is a fact about the body, not about the
key press.**

1. **Hold the draw until planted, loose on the plant.** The brain used to let go
the instant the charge passed 0.62, mid-step, which is a half arrow. It now holds
the string through the step and releases when the feet are under him. Off the
ground the brace is the hover (`lift > 0.2`), not the feet.
2. **The hover is a better brace than the ground.** `loose()` reads one
`braced` state: planted-and-balanced, or holding the air. A braced shot takes the
volley's 1.35; a hovering shot takes 1.35 × 1.10, because the air is a rest and
not a stagger. A shot loosed mid-step is still half an arrow — walking keeps its
penalty, exactly as asked. Measured through the same shot path: **stepping 7.0,
planted 18.9, hovering 20.79**. The brain also spends the hover (both knees) while
the string is coming back, so the bonus exists in simulation and not just on paper.

Spread after it: Susanoo 7, **Apollo 5**, Persephone 3, Jupiter 3, cams 122 (from
Susanoo 7, Apollo 4, Persephone 4, Jupiter 3).

## Apollo's seven slots (agreed and built)

A titan chassis is four weapons, two trinkets, one aura. Apollo is now **seven of
seven**:

| Slot | Apollo | State |
|---|---|---|
| weapons | solar bow (plague arrows), golden sword, wing L, wing R | rebuilt: the wings are worn, not drawn |
| trinkets | laurel (the wreath strung on the lyre), Delphi | built |
| aura | pythian — the raystride | built |

Susanoo is complete (cloud aura, mirror, beads). Jupiter is complete (spark aura,
eagle, flint). Persephone is four of seven: no trinkets, no aura, and `wall` is
her trait. Remaining armoury work: Persephone's two trinkets and one aura.

## The Pythian light, the laurel, and Delphi

Apollo's aura is not a stance he takes, like the storm or the spark: it is what he
is. **Pythian** — flying like a ray — means the air does not stop him. Off the
ground he keeps travelling along his own sight (`PYTHIAN.drift`, 2.6 m/s) and the
feet come with him, because the raystride is a glide and not a step; the hover
itself is a flight, not a hop (1.4 s aloft, 2.2 s before he can take the air
again, against the old 1.0/3.0). Being planted is still the better shot than
being on one foot, exactly as before. Measured: **0.70 m of ground covered in a
quarter second of lift**, and the hover reads 1.4 s aloft.

- **Laurel, strung on the lyre** — one regalia, because they were never two
  separate things: the wreath that steadied him and the instrument that steadied
  everyone else. `U`, once: two seconds in which the body is over its feet
  whatever the feet are doing, and a shot loosed inside it is a braced shot.
  Measured through the same shot path: a moving shot is 7.0, the laurel makes the
  same moving shot 18.9 — the planted number.
- **Delphi** — `I`, once: the oracle does not say what will happen, it says what
  the next line is. The bind he has called is the bind he wins, whatever the steel
  says. Measured: his saber overhead (0.918) loses to the grass-cutter's thrust
  (0.992) — and with Delphi armed the same bind goes to him, and the oracle is
  spent on it.

Spread after all three: **Susanoo 5, Jupiter 6, Apollo 4, Persephone 3** of 18
(from 7/5/3/3). Suite green, sections 19–22.

## The wings, the golden sword, and the plague arrow

Apollo's belt was rebuilt as four slots with no house ash in it:

- **Solar bow, with the plague in the arrow.** Homer's arrows of Smintheus are a
  pestilence, not a projectile: a landed arrow leaves venom in the body (2.2 hp/s
  for 3 s, one stack, refreshed by the next arrow). The arrow does not have to
  out-hit a blade, it has to keep working while the blade swings. Measured: a
  single arrow's plague takes 1.16 hp in the first second, about 3.5 over its
  three, and the arrow's own hit lands on top of that.
- **Golden sword.** Apollo is *chrysaoros*, "of the golden sword" (Iliad 5.509,
  15.256) — the one blade the myth gives him. Two-handed and `locks_off`: a 1.42 m
  greatsword that commits the body, which is exactly why the wing has to hold the
  other side of him.
- **The wings — two belt slots, one line.** Wings are worn, never drawn, so they
  are metal or feather on the body in every state; the belt reads WING L / WING R
  and never spends them. They are a third and fourth limb: `Fighter.limbs` is the
  hands plus the wings, and the cam and hit resolution iterate it. A wingbeat is
  symmetric, so the pair beats as one line (the near wing leads).

**Flight.** A downstroke (`1+3`, or both knees) climbs him at 2.2 units/s to a
peak of 0.6 — half a chassis, over the low line, not in orbit. At the top of the
stroke the Pythian aura hangs him for **1.55 s**, which is one 0.95 s draw plus a
loose; then the air lets go of him at 0.35 units/s and he either rides it down or
beats again (0.5 s between strokes). A buffet folds the wings and drops him at
1.8 units/s, so a wing strike and a climb are never the same movement. Measured
ladder: 0.18 → 0.37 → 0.55 → 0.60, hang 1.55 s, then a 0.18-unit descent in half
a second.

**Guard.** A wing takes 20% off an incoming cut while the hands are committed
(11% in the air, where the wings are working); a board in the hand takes 45%.
Measured through `take_hit`: wing 4.21 damage on a 10-power cut, no wing 5.26,
aegis 2.08. The guard costs nothing because the wing is not a hand — that is the
dual-wield: bow with both wings, or greatsword with one wing covering the opening
the swing leaves.

**Buffet.** `J` beats both wings: a 1.35 m, 12-power `flex` line that needs no
hand, 0.34 s of windup and 0.55 s of recovery. It is what lets him answer a body
that walks inside the bow while both hands are on the string. Pinned in section
23, `wing_beat.weapon === 'wing_l'`.

### The bug this pass found: contact moved the body, not the stance

Two bodies inside 0.55 m were pushed apart by moving `x` and leaving the feet
behind. The centre of mass left its own support triangle, so `balanced()` stayed
false — and because every strike requires a balanced body, two fighters leaning on
each other simply stopped fighting. It only showed up once Apollo had a greatsword
and stopped shooting from range: a whole matchup settled on hit points after 70
seconds of two bodies standing still. The shove now moves the stance with the
body, which is what contact physically is.

### Spread after the whole kit

**Susanoo 4, Apollo 6, Jupiter 4, Persephone 4** of 18 (from 5/6/4/3, Apollo at 4).
Apollo is up the ranks and nothing dominates. The deadlock fix also un-hid close
range: Persephone's volume game and Apollo's greatsword both got real, Jupiter's
slow board game lost the free stalemates it used to win on hit points. Jupiter is
the one that now wants a pass. Suite green, sections 19–23.

## The wings, drawn

The lift jets are gone. Apollo used to hover on two additive plumes and a pool of
light under his boots — a rocket with a bow — while the rules above flew him on a
wingbeat. The wings are now real geometry: two wings worn on the back, each a
two-bone arm and a fan of feathers, and every angle of them is read off the body's
own clocks.

`src/wings.js` is the whole solve, and it is pure: no three.js, so the renderer
and the simulation use the same function and the mesh cannot drift out of step
with the fight. `wing_pose(body, lead)` returns five numbers — how far out the
wings are, where the stroke is in its drive, how far a buffet has swept them, and
whether a committed body has brought one across the flank — plus the shoulder.
`wing_chain(body, pose, side)` turns that into the elbow, the wrist, six primaries
off the hand and three secondaries off the arm.

- **Fold.** On the ground, idle: span 0.54, high on the back, wrist 0.37 above the
  shoulder. A worn wing is a compact thing, not a span.
- **Beat.** The stroke is 0.22 s of drive and the rest of the beat bringing the
  wings back up; the far wing follows the near one by 35 ms. At the bottom of the
  stroke the wrist is 0.37 below the shoulder and he has climbed 0.55 of the
  0.60 peak.
- **Buffet.** The same fold the rules use: the wings are drawn back, then thrown
  forward and across the body — the wrist ends 0.30 in front of the shoulder,
  which is a wing beat at a body, not a shield.
- **Guard.** Both hands on a haft and the near wing curls in front of the flank,
  which is where the 20% comes from. The span shortens by 28% when it does.

Section 24 pins all four. The first still of this pass was a lattice of gold
lines: the wings had been built with the chassis, and `armor.js` repaints every
mesh in `rig.body` as the additive wireframe once the kit mounts. Feathers are
group-only meshes now — a wing drawn as wire is a diagram of a wing.

## Jupiter: the shove carries mass, and the throw walks in

He was not losing the clinch to the shove. He was losing it to his own belt and to
a bot that stood at the wall. What the numbers said, over three seeds against each
titan:

- **`hurl` never moved.** The movement switch had no case for it, so a body in
  throw mode fell through to `default` and stood still. Against Susanoo that put
  him at 4.5 m for seventy seconds, lobbing a hammer at a bowman: 0–11 cuts landed
  in a whole match. He now walks the throw in, and it becomes a cut as soon as
  there is something within the arm's reach to cut.
- **The front hand was taking the board.** His main-hand swings were 30 aegis,
  13 hammer against Persephone — 9 power of shield in place of the anvil. The
  front hand now prefers steel over the board in `default_slot` (the board is the
  other arm's business, or the last thing left), and `retool` swaps off it the
  moment a blade is back on its charge.
- **The shove was mass-blind.** Two bodies inside 0.55 m were separated by a fixed
  half-and-half push, so 66 kg and 108 kg leaned on each other like equals. The
  separation is now shared the way momentum is: `give = 1 / mass`. On a 0.15 m
  overlap the 66 kg frame gives 0.115 m and the 108 kg frame 0.035 m; equal
  masses still split it 0.071/0.079. Section 24 pins that too.

What is still true, and is the next pass rather than this one: against a bowman
who walks faster than a 108 kg frame he cannot close at all, and the throw needs a
way back to his hand that is not one eagle a match. (The board he was fighting
with when the belt ran dry is the next section.)

### Spread after the wings and the Jupiter pass

**Jupiter 5, Apollo 7, Susanoo 3, Persephone 3** of 18. Jupiter is up from 4 and
from 0 in the first attempt at this pass; Apollo's 7 is the strongest of the four
and nothing dominates. Suite green, sections 19–24.

## The board stops being an offense

The shield was not only in the front hand: it was the whole of his late clinch.
Counted over three matches against each titan, 69% of Jupiter's cuts were the
aegis — 100 board lines against 46 of steel — and the board was in his front hand
for 56% of a match against Apollo. The last pass fixed which hand reached for it;
two rules underneath were still leaking.

- **He threw the belt empty.** `press_hand` throws whenever the front hand holds a
  non-shield blade, so the mode gate in `can_hurl` never saw the press it was
  supposed to be guarding. Hammer, longsword and gladius went down the lane inside
  the first ten seconds and the board was the only thing left to hold.
  `spare_steel` is the rule now: one steel edge always stays on the belt, so the
  last blade cuts instead of leaving his hand. He throws two and fights with the
  third.
- **A shield's line cut like a blade.** A landed board line put 9 power into the
  tissue, a hundred times a match. `RAM.into` is 0.25: the board owns air and
  rocks a body — the stagger is still read off the whole line, 0.39 s against the
  hammer's 0.47 — and only a quarter of it opens tissue. The same swing, measured:
  1.82 power and 0.64 hp from the board, 14.1 and 4.96 from the hammer.
- **The attacking press belongs to steel.** `strike_hand` sends every attack to
  the hand with an edge in it. The board is still the line the reflex raises to
  answer an incoming cut, which is what a shield is for.

Against Apollo the board went from 56% of his front-hand time to 0–5%, and from
69% of his cuts to 3% — one reflex bind in a whole match. Section 25 pins the
rules: the reserve, the last press being a cut and not a throw, the ram's
fraction of the line, the board's share of a real match, and that putting the
steel away has a duration. That last one is a crash: `start_sheathe` read `.id`
off a belt *index*, so the first body to press G — or to reload with nothing to
reload — took the whole simulation down.

### Spread after the board

**Susanoo 4, Jupiter 4, Persephone 4, Apollo 6** of 18. The pack is the tightest
it has been (it was 3/5/3/7), and Apollo is down from 7, but his two matchups are
still a sweep: he beats Susanoo and Persephone 3–0 each in 26–29 s and loses the
set to Jupiter. Five levers were tried and reverted on the same 18 matches: the
wing guard 0.20 → 0.15 (no change), the golden sword's windup to 0.28 (no change
to Apollo, one win off Persephone), its reach 1.42 → 1.30 (no change), the Pythian
drift 2.6 → 1.9 (Apollo to 5, but Persephone to 2), and the strike zone as a band
of the target's own body instead of a fixed 1.45 m (Apollo stayed at 6, Susanoo
and Persephone fell to 3). `ironbloom-pairs` seeds once per three-seed block and
plays all six pairings off that stream, so every match after the first is coupled
to the ones before it: 18 matches cannot separate those changes from noise.
Apollo gets a rule change when there is a sample that can see one.

## The pomegranate (built)

Her belt is **torch, sickle, whip, key scepter**; her regalia are the **pomegranate**
and the **crown**. The Harvest, The Bloom, the scythe and the katar stay in the
armoury. The pomegranate is not an aura and not a stance: it is a trinket, and the
wall it grows *is* the pomegranate. One seed, and it wears four hats because they
are one object:

- **a barrier** she walks through and nobody else does (`plant_wall`, the push-out);
- **a blood bank** — her own harvest line into her own bramble takes its health and
  puts it in her body (`bramble_cut`, `Anatomy.heal`: 12.6 wall hp per sickle cut,
  80 hp in the wall, which is 80 hp of her bar if she drains the whole thing);
- **a hedge that fights** — while a wall of hers stands it grows vines, and they
  lash whoever stands at it on the wall's own clock (`BRAMBLE.vine`). No hand of
  hers is on it: that is her dual wield, the wall keeping the near body busy while
  she works with a weapon in her own hands. Her own steel passes through the
  bramble; the rod passes through it; only the sickle harvests it; the torch burns
  it back to a seed;
- **a seed she can take back** — burning her own wall with her torch takes it down
  whole and unspends the pomegranate. The torch is the **only** way back.

Anything else that takes a wall to nothing kills it for good: an **enemy's** steel, or
her own sickle spending it cut by cut. Both set `wall_lost`, both leave the seed spent,
and `plant_wall` refuses her for the rest of the round — a bramble cut to nothing is a
dead seed, not a reclaim. That is the whole risk of the bank, and the reason the bot
has a floor (`BRAMBLE.keep`) it will not cut past. **A wall does not time out.** It first
had a seven-second life, which was wrong twice over: a wall is a decision, not a
resource to wait out, and "goes back to the ground when it expires" was the seed
refreshing itself for free — the reclaim was meant to be deliberate. Now a wall
stands until her torch or somebody else's steel takes it down, and those are the only
two ways it ends. **It buys her the fight, not the round.** Measured over 44 AI rounds at 80 hp
(`node tools/ironbloom-wall.mjs --bare`): the wall catches about 76 hp of his steel a
round, keeps him out of the wall for 3.3 s, heals her 6.4 hp, and costs her 8% of the
round in planting, banking and burning. That exchange is a wash on rounds won — 43% with
it, 44% without, six seeds — but it changes what a round *is*: rounds run 22.9 s instead
of 12.5, her damage a second halves while his falls 42%, her swings a second drop 39%,
and she spends 80% of the round at a whole bar instead of 61% — the bottom of the
calendar, where ANODOS pays her speed and regen and nothing at all in damage. The wall
is not too strong and not too weak; it is a pace-changer that her own seasons fight.

**Three things a wall must not do**, all of them found by watching it: it must not eat her
own cuts (her steel passes through her own bramble now; only the bank and the torch are
*
aimed* at it, `wall_cut_intent`), it must not leave the enemy standing against it (a wall
standing in the lane is a siege target for every brain, whether or not one string can
finish it — the old "finishable" rule wanted 80 hp inside a 0.6 s window, which nothing in
the ring can do, so no brain ever attacked a wall at all), and it must not get a body
stuck drawing and sheathing forever (a named slot outranks `next`). The first two were
worth 22.6 s of one round: a hammer pinned at 0.34 m from the bramble, idle and
unbalanced, while the wall healed from 25 to 32 hp under him and she stood 2.3 m away
with an empty hand.

**The bell is the third:** a bramble standing when the round ends goes
back to the seed, because the pomegranate is a per-round trinket — losing it to his
steel costs her the rest of *that* round, not the match, and the next round plants again
from a full seed and a full bar.

**And its health was still priced for the old lifetime.** 55 hp is two and a bit
hammer blows (26.4 each), which only made sense when the wall was going to expire in
seven seconds anyway and had to be cheap. It does not expire now: it is a piece of the
moveset, so it is **80** — the first number the heaviest steel in the game cannot open
in three blows (3 × 26.4 = 79.2). The other three jobs are scaled with it rather than
left behind: the sickle takes 12.6 a cut (`drain` 0.042 at 300 harvest) so the bank is
still five cuts from full to the floor, `keep` is 13 so the floor is still one cut's
worth, and spring refills 1.45 hp/s so it refills the same *share* of the pool in the
same time.

The **key scepter** carries `wall_pierce`: its line crosses a wall the way she walks
through it.

**Only the hook harvests the wall.** `bramble_cut` takes health only for a weapon
with `wall_bank` — the sickle. The key scepter carries `wall_pierce` and swings
through the wall, the torch has `burn`, and the whip is her own arm from her own
hand; if any of them could take the bramble's health the bank would not be the
sickle's alone. Section 26 pins all four hands.

The **crown** is a break in both senses: `O` clears stun, stagger and root and holds
the body clear of new stun and new roots for 1.2 s. It is read *before* the stun
early-return in `command`, because a break you cannot press while held is not a break.
`take_hit` and both snare sites honour the window.

**The walk is not a slot.** "Walk" was in the proposal as a trinket; it is not one.
Walking through her own wall is a property of the wall — the same reason the wall is
the barrier and the hand, not a separate regalia.

**The AI had to be taught the kit, or it was one weapon with three passengers.** The
first build of the belt had her swinging the torch 316 times against 13 lashes and 0
scepters, because the front hand's default draw is the first sheath on the belt and
nothing ever moved her off it. `main_first: 'key_scepter'` makes the rod her opening
draw, and `Brain.retool` now has her doctrine: hook inside 1.40, scepter in the
middle, the lash only while a wall stands and only past 2.15, and the torch is never
a fighting weapon. Over 9 AI matches: 21 bramble plantings, 25 harvest cuts, 15 walls
cut down by the enemy, and cuts by weapon — sickle 202, whip 258, scepter 125, torch
4. The dry-blade retool rule is **scoped to her**: removing the `joules >= cut`
condition for every class moved Susanoo v Jupiter by 15 hp in one match, so the other
three keep the old filter until their own belts are measured. With the scope, the
three non-Persephone pairings are byte-identical over three seeds.

**The spread after the pomegranate: Susanoo 3, Persephone 3, Apollo 6, Jupiter 6** of
18. The same 18 matches gave her 3, 5 and 5 under three earlier retool rules, so the
harness cannot separate any of them and this is not a claim that the kit made her
better or worse; it is the number the kit produced. What is pinned is the economy, in
section 26: one
seed one wall, the whip starting at the wall, the harvest paying her body, the torch
returning the seed, an enemy taking it for good, the scepter crossing the bramble
while the sickle does not, and the crown being pressed while held.

**Where the torch cuts came from.** The first pass still had her swinging the torch
at 6 power, and the count said 42 of 589 cuts. It was not a retool failure: three
were, and the rest came from the **reflex**, which picked a hand by coin — half its
answers came from the back hand, which was holding the torch she had drawn into it.
The reflex now presses the hand with the line (`strike_hand`). The torch is at 4 cuts
of 589, all of them her opening draw while the scepter is spent. It is not a fighting
weapon any more, and that is the point of it: the torch is what takes her wall back.

### The bramble's share of a round

**`node tools/ironbloom-wall.mjs`** measures it: nine AI matches of Persephone against
the other three, three seeds. It prints wall life, the share of the round with a wall
standing, the hp of incoming cuts and shots the wall spends in her place, how long a
body is held out of it, how much of the round she spends at the bank, and what the
bank pays back. The numbers below are its last runs — if they drift, the tool is the
truth, not this page.

**These runs predate the hedge scaling, the seed payout and the kite; the numbers
current to this pass are in the last section of this file.**

#### With no policy (24 rounds): the wall is a shield that sometimes pays by accident

- **It stands 62% of the round.** 1.25 walls per round (one seed, no replanting after
  a loss), mean life 9.0 s, longest 31 s. 14 of 24 were cut down by the enemy, 6 were
  still standing at the bell, none was burned — the reclaim is nobody's decision here.
- **It eats 36.6 hp of attacks per round** — the cuts and arrows that spent themselves
  on the bramble instead of on her. That is the bulk of what a wall is worth: a sponge
  in front of her, not a fence.
- **It holds a body out for 0.5 s a round** — 2.9% of the round, 1.1 pushes, 0.44 s
  each, longest 1.51 s. A body standing at the wall is a body inside her sickle, so the
  barrier rarely has to hold anyone: the wall's work is the 36.6 hp.
- **The bank is 1:1 and almost unspent.** Seven sickle cuts drain the wall's 80 hp and
  give back 80 hp of bar, capped by her ceiling (section 26 pins it). In AI rounds there were
  0.83 harvest cuts a round and **4 of 20 of them paid anything** — the rest were spent
  at a full bar — for **0.13 hp a round** against 71.5 hp of damage taken. Those were
  her line passing through her own bramble on its way to him, not a battery.

#### With the policy (19 rounds): she asks for it

`Brain.bank_want` makes the bank a tactic. Eating is exact — one wall point is one
hundredth of her bar — so it never *makes* hp; it moves hp out of a body the enemy can
hit into the body she fights with. That is only a good trade at two moments, and the
bot takes exactly those: **she is hurt** (below `BRAMBLE.hurt`, 72% of her bar) and he
is not close enough to punish her for standing still (outside his reach +
`BRAMBLE.quiet`), or **the wall is thin** (`BRAMBLE.thin`, now 34 hp — one good cut from
anybody; it was 26, which was 0.4 hp under a hammer blow, so the window opened after the
cut that killed it) and she is not already whole (`BRAMBLE.whole`), in which case whatever is
left in it is about to be his and the seed with it. At a full bar it never spends the
wall. It walks to the far side of its own bramble (`BRAMBLE.stand`, 0.85 m, wall
between her and him) so the cut she throws at him has to pass through her wall, and
cuts with the best harvest in the belt — the sickle, 300 → 12.6 wall hp a cut. It never
takes a cut that would leave less than `BRAMBLE.keep` standing, because that cut would
kill the seed with the wall. All six numbers are in `BRAMBLE` next to the wall's own
health, because they are balance and that is where the wall's price is kept.

- **The bank goes from 0.13 to 6.77 hp a round** — 6.8% of her bar, 26 paid cuts,
  **5.72 hp each**, against 87.5 hp taken: 7.7% of her damage, up from 0.2%. From 8.5%
  of the round spent at the wall.
- **Most of the wall still goes to his steel, not to her.** 16 of 24 walls were cut
  down by the enemy. The race the pomegranate is about — eat it in time, or lose it
  and the seed — is the one the bot usually loses.
- **Eating costs the sponge.** Wall up falls 62% → 44% and mean life 9.0 → 6.9 s: the
  bank is not free, it is paid for in time standing still and in a wall that is no
  longer 80 hp thick.
- **She gets the seed back, with the torch.** `Brain.reclaim_want` draws the torch when
  the wall has nothing left she can eat without killing it, when it is thin and he is
  close, or when it is thin and she is whole with room to replant. 7 walls burned for
  the seed, and outlined against that **1 wall killed by her own hand** — the dot is a
  guard, not a guarantee: a harvest is decided a beat before it lands, so a cut in
  flight can still meet a wall he has just cut down under it. That is exactly the race.
  Burning the husk and growing a whole wall again is a repair, not a reclaim of value:
  13 hp of bramble becomes 80 for the price of a torch draw and the 2.5 s planting beat.

#### Is plant → eat → burn → replant an unbounded heal loop?

**Yes, while nobody contests it — and the rule now makes the failure permanent.** The
ring is: plant, eat five sickle cuts (80 → 17, 63 hp of bar), burn the husk for the
seed, replant at 80. Nothing in it costs her a resource; it costs **time and the
window**, which is exactly the trade the design is built on. What changed from the
last pass is that the drain no longer *forgives*: a cut that empties the bramble kills
the seed with it, so an overshoot or an enemy cut through the last 10 hp is not a
reclaim, it is the match. Section 26 pins both halves — a drain to zero is `wall_down`
with `by: 'own'`, seed spent, no replant; a burn is `wall_gone`, seed home, replant
allowed.

The uncontested arithmetic: a sickle cut is 0.34 s (0.09 windup, 0.09 extend, 0.16
recover) and takes 12.6 wall hp, so 63 hp of bar is five cuts, ~1.7 s, plus the walk in,
the torch draw and the burn — **63 hp of bar per 3 s of work, and a fresh 80 hp wall
for the trouble.** Over time that is a full heal from any deficit, and a wall that
never runs out either. The brakes are her 100 hp ceiling (a harvest at a full bar heals
nothing) and the enemy: in AI play 17 of 21 walls go to his steel and the measured
yield is 4.8 hp a round, not 45.

So a wall is a battery the moment she can disengage and a shield while she cannot, and
the skill is entirely in the exit: read the string that is going to finish it, draw the
torch, and take the seed back before it lands. That is the design as chosen — risk and
window rather than a cost. **The window has a price now** (see the chain, below): the
string that finishes the wall lands on her, and a wall he is already stringing is a
wall to burn rather than one to eat.

#### The chain comes home

A wall's death has a price: the **chain that killed it** is transferred to her. Enemy
hits on one wall are a *string* — every hit landing within `BRAMBLE.chain_window` of
the one before it is the same run (`Match.wall_struck`) — and when a run takes the wall
down, the run arrives on her body as one blow through the broken bramble. The wall was
holding it; now it is not.

There is nothing about the size of the attacks, only about which ones killed it: an
enemy who loads his best three into the wall right before it breaks is loading them
into her. That is a combo chain with a payoff, which is the point — the attacker has a
skill decision as well as she does, and it can be denied outright by burning the wall
mid-string. So the moment the bank creates — a thin wall, one more cut worth eating —
now costs more than the wall: it puts her chest behind it.

The guardrail is that the wall must stay a wall. If every hit passed through, the
barrier half of the trinket would be gone and the other three jobs with it, so only the
killing string, and only a share of it:

```js
// BRAMBLE
chain_window: 0.6,      // s between consecutive enemy hits for them to be one string
chain_share: 0.5,       // what share of the string's damage comes through the broken wall
chain_len: 3,           // a string is three blows: the fourth is a cut on a wall already gone
chain_power: 0.01,      // each blow in the string lands 1% heavier than the one before it
chain_stability: 0.01,  // and costs her 1% of her steadiness per count
```

**The length is capped at three. The weight of those three is not capped at all.** A
four-blow run carries the first three and the fourth is a cut on a bramble that is
already gone — loading six cuts for the break buys three blows' worth and no more. What
those three *do* carry is what lands: three 8-power cuts hand her 12.12 hp, three
20-power cuts hand her 30.3, and neither is clamped. That is the difference between "a
string is three blows long" and "a string is worth 24 hp", and the first one is the
rule.

**And each blow in the string is heavier than the one before it.** For every count in
the run the line lands 1% harder (`chain_power`) and costs the body behind the wall 1%
of its steadiness (`chain_stability`, read as `stagger`) — so the third blow of a run
is 2% over its printed power and she is 3% less steady while it is live. It is a small
number on purpose: the string is not meant to be a burst, it is meant to be a thing you
interrupt. Stand behind a wall and let him load it and the wall is not a defence, it is
a place to be hit through — and a body that interrupts it does not pay any of this.

**The brain can see the string now.** `Match` publishes `wall_chain` — how many blows of
a live string the standing wall has taken — and `Brain.reclaim_want` treats it as a
clock: if his next blow would take the bramble through the harvest floor, the torch
comes out, whether or not she still has room to eat, and whether or not the wall is
still above `BRAMBLE.thin`. Burning mid-string is how a combo is denied; the wall that
dies to the fourth blow is a seed she never sees again.

**Her own cuts never transfer.** A drain that kills the wall is already paid for with
the seed, and the transfer is only for steel that is not hers.

**A string does not need a wall.** The 1% a count is not a property of the bramble, it
is a property of a *run*. `Fighter.take_hit` reads the same rule on a body: each landed
blow inside `BRAMBLE.chain_window` of the one before it is one count, each count lands
1% heavier and costs the body 1% of its steadiness, and the run is three blows long
whether or not a wall was ever involved. A body that strings three cuts on a chest gets
exactly what a body that strings three cuts on a bramble gets, which is what a combo is
supposed to be. Two blows are held out of it on purpose: the transfer a broken wall
conducts is the wall's string arriving on her (`chain: false`), not a new run opening,
so the same three blows are never counted twice.

Section 26 pins all of it: three of his cuts 0.3 s apart read as one string of 3 hits
and hand her 12.12 hp with 0.03 of stagger on her; three pokes a second apart read as
one live hit and hand her 4; a six-blow run carries three and no more — 12.12, identical
to the three-blow case — while three 20-power blows hand her 30.3, past the 24 that used
to be the ceiling; and a wall killed by her own seven cuts transfers nothing.

Measured over 20 rounds in 9 AI matches (`node tools/ironbloom-wall.mjs`): **5 strings
landed, 2.88 hp of chain a round**, 11.52 hp each on **1.6 hits a string**, and she
healed **4.8 hp a round** (5.8 before the string had a price — the sample changed with
the rule, so read that as a direction, not a delta).

The combo-aware rule converts far less often than it reads: **1 of her 4 burns was taken
while a string was still live on the wall.** That is not the brain being slow, it is the
arithmetic of the window — a torch draw is 0.30 s and his blows are 0.3 s apart, so a
two-blow string takes an 80 hp bramble down in less time than it takes to put the flame
in her hand. The string is therefore a threat she mostly cannot answer *once it has
started*, which is precisely why it is a threat: it has to be read before the first blow,
or the wall is lost. What the brain can do is decline to spend a wall he is already into
— and it does, which is why the wall's own economics got worse, not better, when the
string got its price.

A 12 hp blow takes about 6 hp off her bar, because her hp is tissue, not a counter. And
arrows do not join a string — only steel does; a wall is still a shield against the sky.

This is the same shape as Jupiter's "range": it is not a weapon, it is a thing she owns
standing in the way, and everything interesting about it — the bank, the lash thrown
from it, the burn that takes the seed back, the chain it conducts when it breaks — is
that the same object is doing it.

The heal had to be rebuilt twice to get there. Healing "the chest" put the graft into
whatever the wall had just kept whole, and a uniform spread over every tissue landed
on that same full tissue: 0.3 hp a cut. It is now the honest inverse of a blow — a
point of the wall is a hundredth of her bar, spent on the tissues that are short, in
proportion to how short they are.

**Provenance.** The torch is attested iconography, the form is ours. The scepter is
attested in her hand in art; the **keys are Hekate's** (kleidophoros), so the key
scepter is house on an attested basis. The **sickle is house and not hers** — the
harvest tool is Kronos's weapon, nothing gives one to Persephone. The **whip has no
basis at all**; it is the house answer to one problem, that a body can stand outside
her steel and never come in.

### ANODOS, THE ASCENT — her aura

She is the season, so her aura is the year. **`ANODOS` is six seeds** — the six she ate
— and **the tier is which seed is open.** It is a stance read off the body
(`Fighter.seed_tier`) and never pressed, the way the storm is read off Susanoo's hand: an
aura you have to press is a button, and this one is weather.

**And the six seeds are six bands of her health bar.** The tier is not a counter and
nothing has to remember a turn: `seed_tier_of(bar)` cuts the bar into six, top-inclusive,
so a full bar is the full moon and the last drop before the KO is the longest night.
Losing the bar descends the year; every point of healing climbs back up it. That is the
point of the shape — the bank, the harvest and the aura are one loop, and the bramble is
now a *time machine* as well as a battery: eating it does not only move hp, it moves the
season, so a hurt body that harvests can walk back out of winter and into spring, and a
body that heals with spring's wall growing can climb further still.

| seed | band of her bar | the year | what it does | where |
|---|---|---|---|---|
| 1 | 83–100% | full moon (pre-season, pre-life) | her stride, weight shift and side-step are 12% faster | `ANODOS.speed` |
| 2 | 67–83% | spring | the standing bramble grows back 1.0 hp/s, up to what it was planted with | `ANODOS.regen` |
| 3 | 50–67% | summer | her lines land 12% heavier | `ANODOS.power` |
| 4 | 33–50% | fall | every blow that lands on a body shakes 0.07 of steadiness loose | `ANODOS.stagger` |
| 5 | 17–33% | winter | the body across the ring walks 12% slower | `ANODOS.slow` |
| 6 | 0–17% | no moon (post-season, post-life) | its hand lands 10% lighter | `ANODOS.weaken` |

The shape is deliberate: **the first half of the year is hers and the second half is
theirs.** Full moon, spring and summer add to her; fall, winter and no moon take
something away from whoever is across the ring. One seed at a time, so the year is a
*position on her own body* and not a stat sheet — and being hurt is not only being closer
to dead, it is the season turning into the one that fights for her.

Each seed is also felt somewhere different, because a season should not be a number. The
full moon is on her feet (`Fighter.move_mul`), spring is on the wall and only exists
while a wall stands, summer is on her hand (`Fighter.hit_mul`), fall is the stagger a
landed blow leaves behind, and winter and no moon are read *across* the ring: `Match`
publishes each body's open seed as `anodos_foe`, so a slowed body knows it is standing in
somebody else's winter.

The one tension worth naming: at 67–83% the year is asking her to hold the wall (spring
grows it back) at exactly the band where `Brain.bank_want` is asking her to spend it. The
bank is the way back up the year, and spring is the way to hold what the bank has not
eaten yet — which is the most interesting decision the aura creates.

#### Strings and walls are not her rules

Every brain runs the same two things the bramble taught (`Brain.decide`):

- **A live string keeps the plan.** `Fighter.chain_on` reads the attacker's own count off
  the body carrying it, and while that count is under three the brain stays on the cut —
  no retool, no retreat, no hesitation, even at a range where it would otherwise swap the
  blade for a bow. That is what makes a combo a combo for Susanoo and Jupiter and Apollo
  too, and not only for the one with the wall.
- **A wall he can finish is her seed.** `Brain.siege_want` turns a bramble into the target
  when a blade in the hand can end it inside three blows and the wall is the nearer thing.
  It has a mode of its own (`wall`): walk to where the steel crosses it, cut, and the seed
  is gone for the round. The counterplay is unchanged and now has a name — burn it before
  he arrives.

Section 27 pins all of it: the six bands read `1,1,1,2,3,4,5,6,6,6`; a body at half bar
is summer and at a tenth is the longest night, and healing it is the full moon again; a
full-moon body out-walks a hurt one and a winter body under-walks it; spring grows the
wall back 0.72 hp in half a second and summer grows it none; summer lands 12% heavier than
a full-moon hand, the night 10% lighter, and fall leaves `ANODOS.stagger` of steadiness;
a brain with a live string at 2.6 m stays on the cut instead of swapping to the bow; and
a 12 hp bramble is targeted and finished inside five seconds.

## The hedge scales, the seed pays, and the roll (built, this pass)

Four additions, one idea each. The wall's numbers are read off its own bar; the seed
returns what the wall did not spend; she plays the hedge as a place to walk a body
around; and a roll is the throw's maths pointed at its own body.

### A wall is whole when it is whole (scale)

Every lash is now computed from `w.hp / w.max` at the instant it grows, and nothing is
stored: a wall at full life reaches **2.10 m** and lashes every **1.10 s** for **10**;
a wall at nothing reaches **1.61 m**, every **1.90 s**, for **4**. The growth beat is
`0.22 s` (was 0.32 — "faster whips"), the reach is up from 1.75 ("a little more
reach"), and the cadence is up from 1.70.

This is the same rule for the same reason as `ANODOS`: a defence whose strength is a
number on a bar is a defence you can read, and one that keeps its full strength at 2 hp
is a gate, not a hedge. It also puts her two pools on one curve — as the wall is cut
the bank is worth less to eat *and* the hedge is worth less to hide behind, so the
question "spend it or stand behind it" gets sharper with every hit it takes.

`Section 29` pins it: in six seconds a whole bramble lashed 5 times for 26.8 hp at
2.10 m, a wall at a quarter of its life 4 times for 17.7 hp at 1.61 m.

### The seed pays what the wall did not spend

Burning her wall with the torch returns the seed **and her bar**, and the payout is
`BRAMBLE.seed_heal × (1 − hp/max)` at the instant the flame lands: **22 hp** from an
empty bramble, **17.6** from one at a fifth, **0** from one burned whole.

That is the point of collecting rather than just replanting: the wall is a second pool
she spends into, and the seed collects whatever the wall never got to spend. A whole
wall returns nothing because nothing was spent — burning it there is a *repair*, not a
withdrawal. The measured line is in `Section 29`: 0 hp for the whole wall, 17.6 for the
thin one, and the pomegranate unspent in both cases.

The brain uses it the same way it uses the bank: `reclaim_want` now has a window it can
actually reach (`BRAMBLE.thin` 34, above one hammer blow at 26.4), and burning mid-string
is how a combo is denied. The tool now sees **13 burns in 43 rounds** and **5.68 hp a
round** of seed payout, against 2 burns and 0.36 before this pass.

### The kite: she plays around her own hedge

`Brain.kite_want` is a mode of its own (`kite`), checked after the bank and before every
other plan. It is a **hold, not a distance**: with her hedge between them and steel in
her hand, she walks to `BRAMBLE.stand` (0.85 m) behind it and trades across it — his cuts
spend themselves on the wall while hers pass through it. It ends when his hands are
committed (windup, extend, draw, sheath, stun, snare), when he leaves her hedge, or
when she is on his side of it with his hands idle and walks back behind. An empty hand
is not a kite, it is a retreat — she has to be armed first.

**The hold only runs while her own steel cannot reach him from there**
(`dist <= reach × 1.05` → the mode is the cut, not the kite): a body that can cut
from behind its hedge should be cutting, not holding. Split over two rounds of passivity,
and both were structural: the first version stood at `foe.reach + 0.35`, outside every
weapon she owns, so "kiting" meant "not swinging" — 0.61 swings a second, 46% of
rounds, no bank; the second held behind the hedge but still swapped weapons whenever
the doctrine's distance bands crossed, because she works the hedge exactly at those
ranges. The fixes are the two rules under this section and the footwork note below.

**The bug that hid the whole idea:** `kite_want` first asked `wall_between(self, foe)`,
which reads `foe.wall_x` — it is the *siege* test. Against any titan with no wall of his
own it returned false, which the kite read as "she is on his side", so she kited for the
entire round and never swung: 0.61 swings a second, no bank, 46% of rounds. It is now
read once, in `Brain.her_hedge(self, foe)`, and used by the kite, the trade rule and the
strike footwork — a geometry shared by four plans is a geometry with one name, because
that is exactly how the siege test ended up standing in for it.

### Trading from the hedge (built)

Two rules keep her swinging while the hedge is between them:

- **The hedge holds the hand it has.** `decide` skips `retool` while her own bramble is
  between them, the steel in her hand already reaches across it, and his body is at the
  hedge. A swap is two sheaths of no steel for a line she can throw now. This was the
  last of the passivity: with the wall she spent 18% of the round drawing and 11% in the
  belt, against 10% and 3% with none, because she worked the hedge exactly at the range
  where the doctrine wants to change weapons. With the rule the wall round went from
  0.72 to 0.81 swings a second.
- **The wall is not a place to walk into.** In `strike` footwork, if her own hedge is
  less than 0.45 m ahead, an unbalanced body stands instead of walking into a step the
  push-out cancels. It is not a fix for balance: standing does not finish a step, and
  balance is still 46% of the round with a wall against 80% with none. Stepping away
  from the hedge instead was tried and was worse — 61% of rounds and 0.78 swings against
  69% and 0.81, so the step-away was reverted. What the footwork does buy is the push:
  he is held out for 2.68 s a round in 5.2 pushes. The balance is an open problem, not
a closed one.

### After tightening: the balance, measured

`node tools/ironbloom-wall.mjs --bare`, 42 rounds in 18 AI matches of Persephone against
the other three, six seeds: **with the wall 69% (29/42), without it 61% (27/44)**. The
wall's round is 22.8 s against 11.7; her swings 0.81 a second against 1.63, her output
10.9 hp a second against 23.9, his 6.8 against 16.7. It stands 58% of the round at a
mean life of 12.11 s (longest 26.66), eats 79.4 hp of his steel, and 27 walls are cut
down to 11 burned for the seed and 8 standing at the bell.

The kite is 6% of her round and the bank 3%: neither is what makes the round long. The
remaining long, slower fight is the wall itself — he spends his round on it (his output
falls from 16.7 to 6.8 hp a second) and she fights from behind it, which is the trade
the design asks for. The win share is now above the no-wall arm by 8 points and the
swings are still below it by half; the lever that moved them is named above, and the
numbers are the tool's, not a claim that this is the final balance.

`Section 29` pins it: idle → `kite`, her own steel in reach behind the hedge → not
`kite` (it trades instead), his hands in a cut → not `kite`, and 90 frames of the mode
walk her from 2.71 m behind the hedge to 1.87 m, still on her own side of it.

### The roll: a throw of yourself

`ROLL` is the throw with the body as the projectile. A body that can throw a 1.6 kg
pilum at 26 m/s can move itself, and the honest version of that is the *speed* a throw
would give that mass, not a flat dash:

```js
export function roll_line(f) {
  const mass = (f && f.body && f.body.mass) || BODY.mass;
  const speed = THROW.speed * Math.sqrt(THROW.mass_ref / mass) * ROLL.share;
  return { speed, dist: speed * ROLL.time };
}
```

0.42 s on the floor, 0.30 s cooldown, 0.55 of the throw's speed, `mass_ref` 78 kg:
**Apollo 0.94 m, Susanoo 0.87 m, Jupiter 0.73 m** — the light body rolls further, on
the same curve the throw already uses. The travel is eased across the whole window and
cannot be steered; the chassis turns over its own feet in `world3d`.

**And a body that is thrown rolls out of it.** `throw_grapple` sends the loser *away*
from the throw (it used to push them into the thrower) and then calls `roll_out(dir)`:
the slam lands, the stun the throw used to leave is cleared, and the body keeps its feet
on the same line it would have rolled itself. A throw is not a lock to lie in, it is a
floor to travel on — which is also why `Section 28`'s old "the throw shakes the body
loose" check is now "the throw lands the body in a roll".

`Section 29` pins it: the three masses roll 0.94/0.87/0.73 m at 2.23/2.07/1.74 m/s and
the roll the body takes is the line to within 2 cm; a thrown body takes 13.1 hp, leaves
no stun, and rolls 0.90 m in the direction away from the throw.

### The balance before this pass (superseded)

`node tools/ironbloom-wall.mjs --bare`, 43 rounds: **with the wall 53%, without it 61%**
(it was 46% before the kite bug was found), 24.0 s against 11.7, swings 0.65 against
1.63, the wall standing 49% of the round at a mean life of 10.2 s, eating 91.6 hp of his
attacks, with 36 cut down and 13 burned. It was a pace-changer that cost her rounds;
the rules above are what changed that.

### Arrows into the cloud, and what actually locks the archer out

The Susanoo–Apollo cell was 0/24 across both seats. Three arrow-side fixes were
proposed and measured before one was kept.

**The mist eats the shaft (kept).** `STORM.mist_arrow = { power: 0.55, snare: 0.5,
venom: false }`, read in `update_shots`: an arrow landing on a body whose aura is
`mist` arrives at 55% power, roots for half the bow's 1.6 s, and carries no plague.
The mist is a stance, not a keypress — he is in it whenever the Kusanagi is away, and
that is 25.6 s of his 26.8 s round (the sword is out 1.2 s), so the rule is on for
almost every arrow. It costs nothing to the other matchups: Jupiter and Persephone
never stand in a mist.

**The half-arrow inside 2.2 m (not kept).** Apollo looses 8.5 arrows a round and 4.5
of them inside 2.2 m, so halving those would be worth ~13 hp and the root on half the
volleys. It reads well — an arrow at bad-breath range is the wrong tool — but it is a
global nerf to the weakest titan (36% overall, already 0/12 against the shield), and
it measured 0/12 on the cell that wanted it while the mist already handles the
in-close volley.

**Weapon-camming arrows (not kept).** Camming a shot already exists in
`cam_resolve` (a committed line takes the arrow and wins the bind), but he is only in
`storm` 1.2 s a round, and making it automatic would be a passive parry, which is the
one thing the fight is built not to have.

Measured, six seeds, both seats (`node tools/xc-mist-tune.tmp.mjs`, since removed):

| arrows into the mist | Susanoo–Apollo | round length | his strikes |
|---|---|---|---|
| full arrow (before) | 0/12 | 26.5 s | 8.9 |
| 0.55 power, half root, no plague | 0/12 | 32.6 s | 11.6 |
| 0.35 power, no root, no plague | 0/12 | 32.7 s | — |
| 0.15 power | 3/12 | 39.8 s | — |
| arrow deleted entirely | 6/12 | 42.9 s | — |

The mist softens the bow — his matches run 6 s longer, he lands nearly three more cuts a
match (8.9 → 11.6), and Apollo finishes with 6.1 hp left instead of 16.9 — but it cannot break the
lockout, because **the bow is not what beats him**. Instrumented damage into Susanoo
in one round: 156.7 from the golden sword, 29 from arrows, 19 from the plague. With
every arrow deleted he still only wins half his matches, and by 3 hp. The lockout is
a melee problem: he is walked to the arena edge (x −3.2) in the opening exchange and
fights the rest of the round at 0.55–1.16 m, where a 1.62 m sword and a 2.15 m
naginata are the same length and Apollo's golden sword — 1.42 m, 17 power, backed by
a 1.35 m buffet that needs no hand — out-trades him 17 cuts to 9.

So the standings after this pass are unchanged: Persephone 72% (26/36), Jupiter 47%
(17/36), Susanoo 44% (16/36), Apollo 36% (13/36), with the cycle intact and
Susanoo–Apollo still 0/12 each way. The next lever is not the arrow, it is the
opening exchange and the ground he gives: his belt policy, his closing distance, or
what happens when a body is cornered at ±3.2 m.

`Section 30` pins the cloud: 10 power into the mist lands at 5.5 with a 0.8 s root and
no plague; the same arrow into a body in `storm` lands whole at 10 with its 1.6 s root,
loses the plague, reports `stormed: true` and earths `STORM.storm_arrow.shock` back into
the archer; into an archer's own body it lands whole with its root and plague.

*(The storm half of that pin is new — see "The clinch pass" at the end of this file.
Everything above it was written when a storm body simply ate nothing.)*

### The polearm is the approach; an arrow is answered by a line

Two strategy rules, not tuning, after the archer cell was measured.

**The Sakahoko is how he arrives, not what he holds once he is there.** In `retool`,
a storm chassis holding the polearm inside 1.75 m now draws the storm blade instead.
The belt had been keeping the 2.15 m naginata out at every distance because it is the
longest blade he owns — 25.4 s of a 33.3 s round — and at 0.55–1.16 m its length buys
nothing while it costs the faster cut and the iai draw. After the rule, in the same
12-match cell: **Sakahoko 1.8 s, Kusanagi 26.5 s, Mizuchi 2.7 s, sheathed 6.3 s**. His
strikes go 18.3 → 18.6 in that cell and 11.6 → 14.5 across the round robin.

**A weapon takes the arrow, not the other way around.** `cam_resolve`'s shot branch
used to hand the bind to the shooter: a cut that met a shaft was turned, and the bowman
kept the initiative, so swinging at an arrow was strictly worse than letting it land.
The bind now belongs to the line that meets the shot — the arrow is spent and the body
that cut it gets the reversal. This is the same cam test every weapon already used
against steel; nothing is class-specific. `Match.step` also publishes the nearest
hostile shot as `f.incoming`, and every brain now cuts at one that will arrive inside
its steel's air (the intent was the missing half of "any weapon can cam").

The rule bites, but only at range: **2.5 shot cams a match** across the round robin.
In the Susanoo–Apollo cell it is **0**, because Apollo looses at 2.4 m — an arrow at
46 m/s covers that in 50 ms, and no cut is forward in 50 ms. A bowman inside his own
volley distance cannot be parried, which is the geometry doing the work, not a rule.

Round robin after both (72 matches, both seats, 6 seeds): **Persephone 69% (25/36),
Susanoo 56% (20/36), Jupiter 42% (15/36), Apollo 33% (12/36)**. Susanoo–Apollo is
**1/12** — no longer a shutout, still a lean. The cost is elsewhere: Susanoo is now
12–0 against Jupiter, and Jupiter gives up 5 points because his pilum is a shot too,
so a defender's line can now take his throw.

The honest shape of the cell: the archer wins it at the clinch. With the belt fixed he
still fights it at 0.55–1.16 m against a 1.42 m golden sword and a 1.35 m wing buffet
that needs no hand, and the arrow only has to steal one round of three.

### Scope review: what the four kits actually do (and what never fires)

72 AI matches, both seats, six seeds. Time per brain mode, time per weapon in hand, hits
by weapon, and gear use, per titan.

| | mode time | weapon time | hits a match |
|---|---|---|---|
| Susanoo | strike 30, **shoot 23**, draw 15, retool 9, recover 8, wall 6, close 4, grapple 3 | Kusanagi 39, **Mizuchi 25**, sheathed 19, Sakahoko 13, Totsuka 3 | Kusanagi 12.2, Totsuka 1.6, Sakahoko 0.8 |
| Jupiter | hurl 25, strike 20, **grapple 20**, recover 12, draw 11 | Gladius 39, Hammer 23, Longsword 16, sheathed 16, Aegis 2 | Gladius 15.8, Longsword 1.8, **Hammer 0.3** |
| Persephone | strike 52, draw 12, close 12, retool 8, recover 6, kite 5, reclaim 3 | **Whip 44**, Sickle 25, sheathed 15, Scepter 12, Torch 4 | Whip 15, Sickle 13.7, Scepter 4.1, Torch 0.1 |
| Apollo | strike 30, recover 22, **wall 20**, shoot 13, draw 10 | **Golden sword 65**, Bow 20, sheathed 14 | Golden sword 14.7, bow-in-hand 0.3, **wing 0.1** |

Gear that did fire, per match: Jupiter's eagle 1.0 and flint 1.0, Apollo's Delphi 1.0,
Persephone's crown 0.5 and ~3.3 wall plants. Gear that never fired: **Susanoo's Yata mirror
and Magatama beads (0.0)** — the brain's command object has no `mirror`/`beads` press at
all, so those two are player-only — and **Apollo's laurel (0.0)**, whose condition needs a
charge, unplanted feet and no lift at once. **No grapple ever starts**: Jupiter spends 20%
of his round in `grapple` mode and 72 matches produce zero holds.

**The wings.** A wing is a limb (`limbs` includes `wing_line`), so it can cam a blade or
a shot and can be turned by one — but it has **no hp and no tissue**: `resolve()` maps the
landing to head/chest/legs by tip height and `side = min(hand, 1)`, so every blow, wing
included, is paid by the body. `knock_loose` only disarms hands. The only wing-specific
cost is `wing_cd`, the fold after a buffet. And the buffet itself was unreachable: the
brain's condition was `idle && self.wing_line ... && !self.hands_idle`, and `idle` already
requires `hands_idle`, so **the wing strike could never fire** — 0.1 hits a match, not the
free pressure it was described as. (Fixed in the clinch pass at the end of this file.) That also corrects the earlier note that the
archer's 1.35 m buffet out-trades a body in the clinch: the golden sword is the whole of it.

Two larger mismatches the table shows: Susanoo spends a quarter of his round on a bow
that looses about one arrow, and Jupiter spends nearly a quarter of his on a 33-power
hammer that lands 0.3 times a match while his 13-power gladius lands 15.8.

And the interaction worth carrying into the clinch work: drawing the Kusanagi (storm)
takes him out of the mist, so the arrow rule that was eating shafts stops applying for the
26.5 s a match he spends in storm. The two fixes fight each other; the storm needed its own
answer to the arrow — which is what the clinch pass at the end of this file gave it.

### The clinch pass: the storm's arrow, the close bind, the iai walk-in

Three mechanics, one rule fix, and a measurement that went the wrong way. Everything here
is reproducible: `node tools/ironbloom-roundrobin.mjs` (72 matches, both seats, six seeds).

**1. The storm earths the shaft.** `STORM.storm_arrow = { shock: 3.4, venom: false }`, read
in `update_shots`. A sword out does not take the air away, it turns it electric, so the
cloud answers an arrow in a different currency from the mist: the shaft lands **whole**
and keeps its root, the plague is burnt off the head, and the charge runs down the shaft
into the archer for the same 3.4 a lost bind pays. Mist is denial; storm is a bill. Drawing
the Kusanagi no longer unarms him against a bow — it makes the bowman pay for every arrow
he lands. `stats.storm_returns` counts it.

**2. The shaft is a segment, and the steel is the steel.** Two geometry errors kept a close
shot uncatchable, and both are now the same physics a blade bind uses:

- `shot_gap` samples the path the arrow covered **this frame** against the blade. At 46 m/s
  that is 0.38 m — more than the old 0.34 m tolerance — so a point test stepped clean over
  the blade, and the close shot was the one it always missed.
- The line it is tested against is the **drawn** steel (`drawn()`), not chest-to-tip. Testing
  from the chest made every committed swing a shield: the line ran back through the arm, so
  an arrow aimed at the body was always within it.
- `SHOT_LINE` falls from 0.34 to `BIND_GAP` (0.16), because a sampled path no longer needs
  slack standing in for missed frames.
- A cut started *after* the loose cannot meet it: `shot_line` compares the time left in the
  windup with the time the arrow still needs. At 2.4 m an arrow is 50 ms away and no cut in
  the armoury is forward that fast, so a bowman inside his own volley distance is still
  unparryable; a shaft from further out, or one loosed into a swing already travelling, is
  met. That is the doctrine — you own the air with a line you already committed — not a
  reflex that reacts to a projectile.

**3. The sheathed walk-in.** `brain.js` now waits for the draw instead of clearing steel on
spawn: while the hand is empty and the foe's reach is not longer than the sword's, he walks
in under the mist (`iai_hold`), the direction control is held at the body (`a.y = 0.30`, a
horizontal nukitsuke, not a rising cut — a rising draw is the strongest bind in the game and
scored 12–0 on its own), and the hand goes to the sheath at 0.72 × the blade's reach. The
queued draw-cut lands as the steel clears.

**Two rules the pass had to fix, both found by the probe:**

- **A belt swap was an iai cut.** `draw_done_at` opened the 35% window for *any* draw,
  including the hand putting one weapon away and taking another: eight rewarded draws a
  match, and the whole belt became a damage engine. The window now opens only for a draw
  that began with an **empty hand** (`drawing.rested` in `body.js`). A swap is re-arming.
- **The draw-cut was paid twice.** `begin_cut` already pays 1.35 for a cut begun inside
  0.20 s of the steel clearing, and the iai branch multiplied another 1.2 on top: 1.62× on a
  26-power sword, not the 35% the ability advertises. Removed. One draw, one bonus.

**What it measured (72 matches, both seats, six seeds):**

| | Persephone | Susanoo | Jupiter | Apollo |
|---|---|---|---|---|
| before this pass | 25/36 (69%) | 20/36 (56%) | 15/36 (42%) | 12/36 (33%) |
| after | **30/36 (83%)** | **24/36 (67%)** | **17/36 (47%)** | **1/36 (3%)** |

| cell | before | after | mean round |
|---|---|---|---|
| Susanoo–Apollo | Susanoo 1/12 | **Susanoo 12/12** | 23.0 s (was 37.4) |
| Susanoo–Jupiter | 12/12 | 11/12 | 33.0 s |
| Susanoo–Persephone | 7/12 | **1/12** | — |

Cams across the round robin fell 427 → 257, of which 36 are shot cams; storm returns: **0**.

**The lockout did not go away, it changed hands.** Susanoo now arrives at the clinch, and
the clinch was never Apollo's. The measured cause is the approach, not the arrow: in the
cell Apollo holds the bow 4.3 s a match and looses **0.6 arrows**, because his 0.95 s charge
is longer than the time Susanoo needs to cross 3.1 m. The bow only comes out past 1.70 m, so
he draws it against a charging body and has to put it away. Meanwhile the storm rule never
fires in AI play — the archer only shoots when the sword is away, so no arrow ever meets
`storm` (0 returns in 72 matches). The rule is correct and pinned; the bot never gives it a
customer.

And the walk-in is a real decision, not a free opener: against Persephone — a 2.6 m whip —
sheathing the sword is a way to lose, which is why his cell against her fell 7/12 → 1/12. He
is now strong exactly where his kit was designed to be strong, and the archer has no
answer to being walked at.

### Apollo's answer, out of his own three pieces

The archer had no answer to being walked at, so the pass gave him three, all from kit he
already owned:

**The wing buffet works.** The condition was `idle && ... && !self.hands_idle`, a
contradiction: the one no-hand line in his belt had never once fired. A wing is a limb, not
a hand — it now beats whenever the wing is free and a body is inside 1.35 m, whatever the
hands are doing.

**He takes the air out of the clinch.** A downstroke when a body is inside 2.0 m carries him
over the low line and out of a chest-height cut, and the Pythian light holds him there long
enough to bend the bow; the bow is now drawn in the air (`lift > 0.2` counts as distance for
the retool), because up there the hover is the brace and nothing on the ground can reach the
string. The Pythian raystride was already implemented (`body.js`, `lift > 0.2 && pythian`)
and is an approach, not a retreat — it carries him along his own sight, at the body — so it
was not usable as a disengage and the beat is what he got instead.

**Bow timing against a charge.** A 0.95 s charge is longer than 3 m of a walk-in, so an
archer who insists on a full draw and a plant never looses at all. Inside 2.6 m he looses at
0.35 charge: half an arrow, at the right moment. On the ground he also stops drawing the bow
inside 2.4 m — reaching for it at 1.8 m against a closing body was 0.45 s with his string
hand out of the fight.

**And the air is not immunity.** Fixing the hover exposed why it had been: `resolve()` tested
only chest and head, so at the top of a beat (chest two metres up) no blade in the armoury
could reach him and a hovering archer was untouchable. A lifted body is now aimed at the
**hips** — high enough that a low cut still passes under, low enough that the body
underneath can cut the legs. Letting Jupiter throw at a lifted body as well was tried and
reverted: it emptied his belt into the air and `Section 25` caught him swinging the board for
a quarter of his cuts, and it won him nothing.

Standings after all of it (72 matches, both seats, six seeds):

| | Persephone | Susanoo | Jupiter | Apollo |
|---|---|---|---|---|
| before this pass | 25/36 (69%) | 20/36 (56%) | 15/36 (42%) | 12/36 (33%) |
| after the clinch work | 30/36 (83%) | 24/36 (67%) | 17/36 (47%) | 1/36 (3%) |
| after the archer's answer | **25/36 (69%)** | **24/36 (67%)** | **5/36 (14%)** | **18/36 (50%)** |

**And the cell still does not move: Susanoo–Apollo is 12/0, now in 19.6 s.** That is the
honest result and it is not a tuning miss. With the hips as the hurtbox, a 1.62 m greatsword
reaches a hovering archer's legs — Susanoo cuts him out of the air in twenty seconds — and
with the hips *not* as the hurtbox the air is a lie the eye catches. Inside 1.2 m the golden
sword (17 power, 0.24 s windup) has no answer to the Kusanagi (26 power, 0.15 s windup, and
an iai draw that lands 35% heavier). The three pieces Apollo owns are a bow, a greatsword and
two wings; none of them answers a heavier, longer blade at contact. That is a kit question,
not a number: the armoury already tags a `spear` as Apollo's and it is not one of his four,
and the laurel and the Delphi bind are one-shot trinkets. It needs his owner's call.

The cost is visible: **Jupiter is now the floor at 14%**, because the air beats the shortest
reach in the game and his throw at it is one line against a bow. That is the next pass, and
it is the same shape of problem — a titan whose kit has no answer to a body he cannot touch
— not something to fix by moving Susanoo's numbers.
