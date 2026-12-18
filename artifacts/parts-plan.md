# The body as parts: HNSW-GE and Ironbloom

## 1. Where the two codebases actually stand

**HNSW-GE** (private, `master`, last push 2026-07-29):

- `src/core/character_skeleton.ccp` — 20 bone nodes, joints as `local` edges, each bone owning a 3-node tissue `sub_graph`; `apply_pose_resonance` injects 12-vectors.
- `src/core/tri_hnsw.ccp` — `add_node`, `link`, `unlink`, `spawn_actor`, `get_neighbors`. **There is no search, no distance function, no level assignment.** The "HNSW" is a named graph container; any nearest-neighbour index has to be written.
- `src/rendering/holographic_renderer.ccp` — a point cloud from `ResonanceField`; 7 floats per node; `generate_nerve_chains` walks `local` edges to the brightest neighbour. `dispatch_compute_shader` is a `pass` — the Vulkan path is not real.
- `src/rendering/native_viewport.ccp` — GLFW + PyOpenGL, `GL_POINTS`, size from intensity.

The renderer draws points, not meshes. There is no triangle pipeline and no ray tracer to remove; there is also no surface shading, no depth ordering and no material model. That is what has to be built.

**Ironbloom** (public, `main`, `b067b2f`):

- `src/skeleton.js` — 206 bones per titan by construction (Persephone trades a rib pair for a fused coccyx and stays at 206), built from profile rings. Render only.
- `src/muscle.js` — 86 library entries, 83 bilateral → 169 bellies. Their masses sum to **13.91 kg raw**, before `muscle_spec` scales sex and build per frame. That is about half of the skeletal muscle a 76 kg body should have, so the library is not mass-complete.
- `src/tissue.js` — `Anatomy`: 21 bone instances, 169 muscles, 12 nerves, 4 vein beds, 7 fascia trains, 24 shared connective parts, and `organ_specs` returning **16 organs for Susanoo, 18 for each other chassis**. `Bone` has length, limit, load limit and `moment()`; `Muscle` has `max_force`, activation and perfusion. None of it has a position.
- `src/spectral.js` — a pauldron already built as Fourier coefficients: no vertices, no normals, no intersection test.

The gap: **206 drawn bones, 21 simulated bones, no mass or position on either, no lymph at all, and no shared format between the repos.** And the organ "volumes" are system capacities, not tissue: they sum to **106.6 L / 119.6 L / 116.1 L / 113.6 L** against chassis masses of 76 / 108 / 72 / 66 kg. A 22-litre Eden Core is a farm, not 22 kg of meat. Mass cannot be read off `volume`.

## 2. The invariant

One part record. One shape. Two consumers.

The shape stored for a part is both what is drawn and what is collided against — no separate collision hull, no decimated render mesh, no invisible proxy. That is what makes "the parts you cannot see still carry their physics" true rather than aspirational: the lung is hit by the same capsule that is drawn inside the ribs.

## 3. The record

JSON, schema `body.parts.v1`, metres/kilograms/seconds, right-handed, Y up, character faces +Z.

```json
{
  "schema": "body.parts.v1",
  "id": "jupiter",
  "parts": [{
    "id": "femur_r",
    "kind": "bone",
    "parent": "pelvis",
    "frame": { "origin": [0.09, 0.86, 0], "axes": [[1,0,0],[0,1,0],[0,0,1]] },
    "shape": { "type": "spectral", "axis": [0,-1,0], "length": 0.40,
               "section": [0.0, 1.0, 0.18, -0.04],
               "profile": [0.052, 0.044, 0.036, 0.030] },
    "mass": 8.9,
    "material": "bone_calcium",
    "attachments": [{ "to": "pelvis", "kind": "joint",
                      "limits": { "swing": 1.2, "twist": 0.6 } }],
    "visible": true
  }]
}
```

Shapes, all analytic: `capsule` (a, b, r), `ellipsoid` (centre, radii), `spectral` (axis, length, Fourier section, radius profile), `sheet` (control grid, thickness), `chain` (polyline, radius). Bones and bellies use `spectral` or `capsule`; fascia and skin are `sheet` parts; nerves, veins and lymph are `chain` parts.

Per kind: bone carries joint limits and failure load; muscle carries `max_force`, origin, insertion and via points; tendon/ligament/capsule carry compliance and the two parts they bind; fascia carries compliance and a weighted tie list (Ironbloom's `Fascia.tie` is already this); nerve carries velocity and length; vein carries flow and radius; lymph carries **nodes as parts** and **vessels as chain parts** binding node to node; organ carries tissue mass and region.

### What a part's mass is

The current data cannot answer this by itself, and the first honest test is the one that proves it.

- **Tissue mass = shape volume × density.** That is the only mass a part may carry.
- **Organ "volume" is capacity, not tissue.** An organ gets a tissue mass (heart ~0.3 kg, liver ~1.5 kg) and keeps its capacity as a separate field the chemistry reads.
- **The residual is derived, not back-solved.** Fat from the frame's body composition (stout 24%, tall/lean 12%, base 18%, female 20% of chassis mass); blood at 70 mL/kg; marrow, connective and unmodelled viscera at 5% of mass. Each has a range; the exporter prints all four and their sum.

M0 passes when modelled tissue plus the derived residual equals the chassis mass within 0.5 kg **and** each residual term sits inside its range: fat ±5 percentage points, blood ±15%, marrow/connective/viscera ±2 percentage points. The residual cannot absorb an error, because it is computed before the sum is checked.

Run on today's data it **fails**, and the failure is informative. On Susanoo the library supplies 13.91 kg of muscle where a 76 kg body needs ~30; with bone, skin, organs and the residual counted, the gap is about 16 kg. That is a first estimate from the plan's own fractions, not a measurement — the exporter prints the real figure per chassis, and Jupiter's gap is larger (~24 kg) because his frame carries more muscle. M0b exists to close it.

### Bone identity, articulation and density

The 206 meshes carry `userData.bone = 1..206` and nothing else: no name, no frame, no retained profile. Four rules turn them into parts.

- **Name table.** Published once from `skeleton.js`'s construction order (cranium, 24 vertebrae, 24 ribs, girdles, limbs), id 137 → `rib_7_l`. Checked at M0b by count and by every name resolving to exactly one id.
- **Frame.** The mesh's rest world transform gives origin and axes; the ring resampling (§7) gives the shape. A bone's part frame is that rest frame, parented to its anatomical parent.
- **Density.** Cortical 1.9, trabecular 1.1; marrow is a separate part and is excluded from the bone's volume, so mass is never counted twice.
- **Articulation.** The 21 `Anatomy` joints articulate. The other 185 are welded to their parent — rigid, no degrees of freedom — with limits from `Bone.limit` where one exists and from ligament compliance where it does not. A welded bone that later needs to move is promoted to a joint explicitly, not by default.

That rule is what lets M3 build a joint per bone without inventing 185 limit sets.

## 4. Two structures, and neither is a search engine

**Inside a body**, the graph answers "what is attached to this, what does an impact propagate into": k-hop walks over `local` edges. That is what `tri_hnsw` already does — `get_neighbors`, `link`, `spawn_actor`. It is the propagation structure, and it stays.

**Between bodies**, the graph cannot help: A's hand and B's hip live in different graphs and share no edges. Cross-body contact needs a spatial index, and since `tri_hnsw` has no search routine, the honest choice is the exact one:

- **A uniform grid over part AABBs**, cell size ~2× the median part radius (about 0.1 m for a human body: 20 × 20 × 10 cells), each cell holding the parts whose AABB overlaps it.
- **Conservative padding**: a part's AABB is its shape AABB plus its radius, so a femur whose centre is 0.2 m away but whose surface is 5 cm from the hand is still a candidate.
- **Queries are exact**: overlap the query sphere's AABB with the grid, test the pairs. No recall loss, which matters because a missed contact is a hand through a rib.

900 parts across two bodies is nothing for a grid: build once per frame at 120 Hz, or refit only the moving islands. A BVH is the alternative if part counts grow; an ANN is the wrong tool when false negatives are unacceptable. If HNSW is wanted later for resonance queries, it has to be written — levels, metric, `ef` — as its own piece of work, not assumed.

The same grid answers "what can this hand reach": query the hand's swept sphere, then test aperture against each candidate's radius.

## 5. The renderer

A new module, `src/rendering/part_renderer.ccp`, replacing the point cloud as the body renderer. `HolographicRenderer` keeps the resonance overlay; its compute path becomes the instance-buffer upload when Vulkan is real.

Pass order:

1. **Depth prepass** — opaque impostors, depth only. One instanced quad per part; the fragment shader intersects the shape in view space and writes depth.
2. **Colour pass** — same geometry, equal depth test; lighting from the SDF gradient at the hit (∇SDF is the normal), material albedo, resonance colour.
3. **Transparent pass** — fascia and skin, weighted-blended OIT, order-independent, no sorting.
4. **Composite** — resonance bloom, damage tint, debug layers.

Prepass, honestly: writing `gl_FragDepth` disables early-Z in both passes, so the prepass does not cut fragment work — it cuts colour bandwidth (hidden layers never shade) and keeps the colour pass at equality. It is worth having; it is not the optimisation it looks like.

Transparency, honestly: a skin sheet spans the whole body, so per-part back-to-front sorting is undefined for it. Weighted-blended OIT (accumulate colour × weight, divide at composite) avoids the sort entirely and is the right fit for a handful of large translucent sheets.

Batching: parts are grouped by shape family (capsule, ellipsoid, spectral, sheet, chain) — five draws per body, not one. A single draw would force the shader to branch per fragment. If five is too many, collapse capsule/ellipsoid/spectral into one round-cone SDF and keep sheet and chain separate: three.

Cost: 900 impostors with 8–20 layers of overdraw is **4–10 M fragment evaluations** at 1080p. At ~40 flops each that is 160–400 MFLOP per frame — small for a GPU, but not free. LOD truncates Fourier coefficients by projected size; triangles are never generated at any distance.

## 6. The physics

Per part: mass, inertia from shape × density, position, orientation, linear and angular velocity. This is the piece that does not exist today.

- **Joints** — the 21 articulated bones get ball/hinge limits from `Bone.limit`; the other 185 are welded per §3; sequential impulses, 8–12 iterations at a 120 Hz fixed step (240 Hz if stiff joints jitter).
- **Muscles** — force along a *path*: origin → via points → insertion, wrapping around bone capsules where the belly crosses one. `MUSCLE_LIBRARY` has no via points (0 matches), so the exporter must add them or a biceps passes through the humerus. Magnitude from activation × `max_force` × length–tension, applied equal-and-opposite at the two attachments.
- **Fascia and skin** — `sheet` parts with their own shapes, their own collision (thin, high compliance) and their own draw. Skin's visual union with the parts beneath it is a shading blend (smoothed normals at the boundary), **not** a second surface: the drawn sheet and the collided sheet are the same control grid. The invariant holds.
- **Contacts** — shape vs shape, candidates from the grid, exact test on the pair.
- **Grip** — aperture against circumference, flexor moment against required moment, a slip rate rather than a boolean.
- **Sleep** — island-based; a still body costs nothing.

Determinism: fixed step, no randomness in the solver, stable contact ordering.

## 7. Assets

"Live assets" means the coefficients are the asset.

- **Authoring** — `body.parts.v1` JSON, generated by an Ironbloom exporter first; `editor.html` (130 KB) gets a part inspector later: shape coefficients, frame, mass, attachments.
- **From `skeleton.js` to `spectral`** — each long bone already has `r` and a section profile of radius rings. The exporter resamples those rings into the `profile` array (4–6 control radii) and fits `section` as the first three cosine terms. Short bones become capsules from their two endpoints and mid-radius. That mapping is M0's real work and must be published as a table, bone by bone.
- **Compile** — `body_parts_compile` flattens the table into per-family Float32 arrays (structure of arrays), uploaded once as instance buffers.
- **Versioning** — `schema` plus a monotonic revision; the loader refuses a mismatch. Unit check: a 1.92 m body's head sits near 1.9, not 190.
- **LOD** — coefficients truncated by projected size. Never a second mesh.

## 8. The grip, illustrative until M4

Jupiter: 108 kg, 1.66 m, hip at 0.86. Apollo: 66 kg, 1.92 m, hip at 1.04.

Hand span ≈ 0.12 × height → Jupiter 0.199 m, Apollo 0.230 m. A hip is ~0.15–0.18 m radius, ~0.95–1.15 m circumference, so **neither hand can encircle a hip**. The grip is a hook over the iliac crest. Hand size therefore does not decide whether the hip can be held; it decides the contact patch and how hard the hook is to peel.

A hook fails by the fingers being peeled open, a moment about the knuckles carried by the flexor tendons; capacity is the smaller of the flexor moment over the peel lever and the friction limit. The one-line proxy below (μ · F · contact, with **μ 0.8, contact fraction 0.5–1.0, grip 450 N at 76 kg scaled by mass, pull 3 m/s² — all chosen, not measured**) says only: Apollo's reach buys him smaller parts, Jupiter's mass buys him the big ones. The demand column is mass × 3 m/s²; the pull is chosen too.

| grip | force needed | proxy capacity |
|---|---|---|
| Apollo on Jupiter's hip | 324 N | ≈ 140 N, slips |
| Jupiter on Apollo's hip | 198 N | ≈ 256 N, holds |
| Apollo on Jupiter's wrist | 324 N | ≈ 280 N, marginal |
| Jupiter on Apollo's wrist | 198 N | ≈ 358 N, holds |

M4 deletes the proxy and prints the solver's own numbers.

## 9. Who owns what

**HNSW-GE owns the body and the clock**: parts, solver, renderer, fixed 120 Hz step. **Ironbloom keeps the fight**: input, policy, weapons, the planar match, the HUD.

The bridge:

- Ironbloom sends **intents** at 60 Hz — move, aim, press.
- HNSW-GE publishes at 60 Hz: body pose (x, y, yaw), per-part position/orientation, and **contact events** `{a, b, point, normal, impulse}`.
- Ironbloom maps each contact event's impulse and part pair onto its own damage and grip rules. It never re-derives a contact from positions — there is one contact solver, and it is in the body.
- Transform: Ironbloom's planar (x, height) maps to (x, height, 0); yaw is the facing; the body's own depth offsets stay in the part frames.

Reason: Ironbloom is a browser game with a planar simulation; HNSW-GE is Python/Cython with a native viewport. Running the solver in the browser would cap the body at what JS can do and duplicate the assets. But the part table is generated from Ironbloom's `Anatomy`, because the physiology is there and it is good.

## 10. Milestones

| # | what | check that fails before and passes after |
|---|---|---|
| M0a | exporter for **one arm**: `Anatomy` muscle specs + `skeleton.js` profiles → parts for humerus, radius, ulna, hand, biceps, triceps, deltoid, skin sheet | a JSON file whose 8 parts appear at their frames as coloured points through the existing `GL_POINTS` shader; every part has shape, tissue mass and frame |
| M0b | full body, all four chassis | 206 bones, each with a published name, frame, mass and a joint or weld; tissue + derived residual = chassis within 0.5 kg; every residual term inside its range; the current muscle shortfall printed |
| M1 | grid over part AABBs + rebuilt `CharacterSkeleton` | nearest-part query returns the hand's neighbours **across two bodies**; census print; `apply_pose_resonance` still runs |
| M2 | `part_renderer.ccp`: prepass, colour, OIT | body at rest reads correctly; depth correct; skin off reveals organs; five draws per body |
| M3 | rigid bodies + joints | drop test settles in < 3 s; no joint separation > 5 mm; identical across runs |
| M4 | contacts + grip | the four rows above reproduced by the solver; the proxy table deleted |
| M5 | muscles, fascia, skin | arm raises from activation; cutting a tendon drops the limb; skin hides and tears |
| M6 | Ironbloom link | intents in, `BodyState` + contact events out; the planar fight still runs |

## 11. What breaks first, ranked

1. **The muscle library is half a body.** 13.91 kg raw against ~30 kg needed. M0b fails until the library grows; that is the milestone's purpose, not a surprise.
2. **No spatial search exists.** `tri_hnsw` has `get_neighbors` and nothing else; the grid must be built before any contact claim. M1.
3. **Muscle paths through bone.** Zero via points today; visible the moment M5 runs.
4. **Joint jitter** at 450 bodies and 12 iterations. Budget 240 Hz or a better solver.
5. **CPP/Cython** — the solver must be written in `@cy` from the start or it will be rewritten.
6. **Skin** — the largest single piece of work; the `sheet` part and its tearing are M5, and the renderer's OIT pass is what makes it drawable.
7. **Vulkan stub** — low risk; OpenGL impostors work today.
8. **Lymph** — no data anywhere. Nine groups (cervical ×2, axillary ×2, thoracic duct, inguinal ×2, popliteal ×2) until a source exists.

## 12. Decisions

1. Does HNSW-GE run the solver (recommended) or only draw?
2. Is the 206-bone skeleton the part list, with `Anatomy` supplying physiology — agreed?
3. Mass: accept "tissue mass = shape × density, organ capacity separate, residual derived from body composition and checked"? That is the rule that makes M0 falsifiable.
4. Lymph: nine groups to start, or is there a source for the chains?
5. Target: 60 fps at 1080p for two bodies, solver at 120 Hz — accept?
