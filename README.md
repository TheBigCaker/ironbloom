# IRONBLOOM

A physics-driven four-titan fighter for one keyboard, played in a desktop browser from
static files. There is no block: a defence is an attack that owns the same air, so two
blades that meet resolve as a **cam** and the fighter whose line survives keeps the
initiative.

Four chassis, four belt-loadouts, four auras, each built around one idea:

- **SUSANOO** — the storm that draws. Sake-mist while the sword is away (arrows into the
  cloud lose half their head, half their root and all of the plague); the storm once steel
  is out (the shaft lands whole, the plague burns off, and the charge earths back down it
  into the archer). Walks in with the hand empty and draws at the body.
- **JUPITER** — the anvil of the sky. The aegis is a board, not a block; he throws whatever
  he is holding, and the clinch is a contest of mass, footing and lean.
- **PERSEPHONE** — the harvest below. Her bramble is a wall she walks through, a blood bank
  she cuts with her own hook, and a hedge that fights on its own clock. Her aura is the year.
- **APOLLO** — the archer at noon. The bow's payload is the plague; the wings lift, guard and
  beat, and the Pythian light carries him along his own sight while the air holds him.

## Run it

```sh
cd ironbloom
npm run serve      # binds 0.0.0.0:3000
```

Or serve the directory with any static file server (`python3 -m http.server`) and open
`index.html`. The vendored three.js in `vendor/` and the armour meshes in `assets/` are
what the page expects.

## Controls (one keyboard, two players)

The full help is in-game on **H**. The short version, per side:

| | left side | right side |
|---|---|---|
| walk | A / D | Left / Right |
| front / back foot | Z / C | 1 / 3 |
| front / back hand | Q / E | 2 / 4 |
| elbow (thrust) | hold 3 | hold 4 |
| knee (overhead) | hold 1 | hold 3 |
| roll | Space | — |
| sheathe | G | — |
| off-hand / grip | F | — |
| grapple | R | — |

`Tab` cycles the belt, `X` the mirror, `B` the beads, `O` the crown, `T` the flint,
`Y` the eagle, `U` the laurel, `I` the oracle, `J` both wings.

## Layout

- `ironbloom/src/` — the simulation: bodies, tissue, the cam, the brains, the match.
- `ironbloom/DESIGN.md` — the model, the provenance of every weapon, and the measured
  balance passes.
- `ironbloom/assets/`, `ironbloom/vendor/` — armour meshes and three.js.
- `tools/ironbloom-*.mjs` — the sim and the probes (`ironbloom-sim.mjs` pins the rules;
  `ironbloom-roundrobin.mjs` plays 72 matches, both seats, six seeds).
