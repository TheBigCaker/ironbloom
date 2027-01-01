// Boot, scenes, and the loop. The fight lives in three.js; the interface is a
// 2D overlay on top of it, drawn in the bundled font.

import { CLASSES, WORLD, KEYS, WEAPONS } from './config.js';
import { arm_joints, weapon_solve } from './armor.js';
const VIS = 2.35;
import { Match } from './match.js';
import { Tournament } from './tournament.js';
import { Input } from './input.js';
import { World3D } from './world3d.js';
import { bench_matmul } from './spectral.js';
import { LoopBrain } from './loop.js';
import * as UI from './ui.js';

const world_canvas = document.getElementById('world');
const ui_canvas = document.getElementById('ui');
const boot = document.getElementById('boot');
const ctx = ui_canvas.getContext('2d');
const input = new Input();
// the chemistry readout is a dev view: it is off unless the page is opened with ?chem
const CHEM_ON = new URLSearchParams(location.search).has('chem');
// ?weapons is the one way back to the steel: the working frame is the bare
// grapple until David calls the weapons in (2026-12-27).
const WEAPONS_ON = new URLSearchParams(location.search).has('weapons');

let world = null;
let view = { w: 960, h: 540, dpr: 1 };
let scene = 'select';
let pick = 0;
let tour = null;
let match = null;
let speed = 1;
let sim_paused = false;
let idle_enemy = false;
let real_brain = null;
let font_ok = false;
let acc = 0;
let last = 0;
let pointer = { x: -1, y: -1 };
let hits = { cards: [], launch: null };

await load_fonts();

// The bundle ships its own typeface because a bare headless renderer has no
// system fonts at all: every canvas label would be invisible. Registered with
// the FontFace API rather than a stylesheet @font-face, which the headless
// fetcher refuses.
async function load_fonts() {
  const faces = [
    ['400', 'ibm-plex-mono-latin-400-normal.woff2'],
    ['600', 'ibm-plex-mono-latin-600-normal.woff2'],
    ['700', 'ibm-plex-mono-latin-700-normal.woff2'],
  ];
  for (const [weight, file] of faces) {
    try {
      const face = new FontFace('IBM Plex Mono', `url(assets/fonts/${file})`, { weight, style: 'normal' });
      await face.load();
      document.fonts.add(face);
    } catch (e) {
      // a missing weight is not fatal; the rest still render
    }
  }
  font_ok = document.fonts.check('700 34px "IBM Plex Mono"') && glyph_width() > 0;
  if (boot) boot.remove();
}

function glyph_width() {
  const probe = document.createElement('canvas').getContext('2d');
  probe.font = '700 40px "IBM Plex Mono"';
  return probe.measureText('SUSANOO').width;
}

function resize() {
  const w = innerWidth, h = innerHeight;
  const dpr = Math.min(devicePixelRatio || 1, 2);
  view = { w, h, dpr };
  if (world) world.resize(w, h);
  else {
    world_canvas.width = Math.floor(w * dpr);
    world_canvas.height = Math.floor(h * dpr);
  }
  ui_canvas.width = Math.floor(w * dpr);
  ui_canvas.height = Math.floor(h * dpr);
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
}

function begin_fight() {
  const foe = tour.opponent;
  // THE WORKING FRAME IS BARE: no steel on the body, no weapons in the fight —
  // bodies, holds and throws until the weapons are called back. ?weapons in the
  // URL is the one way a probe or a still asks the steel onto the frame.
  match = new Match(CLASSES[tour.player], CLASSES[foe], tour.stage, {
    level: tour.level_for_round(), player_side: 0,
    bare: !WEAPONS_ON,
  });
  loop_brains();
  world.set_stage(tour.stage);
  scene = 'fight';
  acc = 0;
  input.drain();
}

// Every bot runs the dual loop over its own brain: the brain still chooses the
// cut, the loop decides which half of which pair the body is in and bends the feet.
function loop_brains() {
  if (!match || !match.brains) return;
  match.brains = match.brains.map((b) => (b && !(b instanceof LoopBrain) ? new LoopBrain(b) : b));
}

function zero_axes() {
  return { x: 0, y: 0, sx: 0, yaw: 0, pad: false, roll: false, dodge: false, lh: false, rh: false, lh_down: false, rh_down: false, lf: false, rf: false, lk: false, rk: false, le: false, re: false, next: false, sheathe: false, off_draw: false, strafe: false, mirror: false, beads: false, crown: false, grab: false };
}

function scene_keys() {
  const hit = (c) => input.hit(c);
  if (scene === 'select') {
    for (let i = 0; i < CLASSES.length; i++) if (hit(`Digit${i + 1}`)) pick = i;
    if (hit('ArrowLeft') || hit(KEYS.left)) pick = (pick + CLASSES.length - 1) % CLASSES.length;
    if (hit('ArrowRight') || hit(KEYS.right)) pick = (pick + 1) % CLASSES.length;
    if (hit(KEYS.confirm) || hit('Space')) {
      tour = new Tournament(pick);
      scene = 'bracket';
    }
  } else if (scene === 'bracket') {
    if (hit(KEYS.confirm) || hit('Space')) begin_fight();
  } else if (scene === 'result') {
    if (hit(KEYS.confirm) || hit('Space')) advance_result();
  } else if (scene === 'champion' || scene === 'defeat') {
    if (hit(KEYS.confirm) || hit('Space')) leave_end();
  }
}

function advance_result() {
  if (!tour || !match) return;
  const res = tour.report(match.wins[0] > match.wins[1]);
  scene = res === 'champion' ? 'champion' : res === 'defeat' ? 'defeat' : 'bracket';
}

function leave_end() {
  if (scene === 'defeat') {
    tour.retry();
    scene = 'bracket';
  } else {
    scene = 'select';
    tour = null;
  }
}

function in_rect(r, p = pointer) {
  return !!r && p.x >= r.x && p.x <= r.x + r.w && p.y >= r.y && p.y <= r.y + r.h;
}

function card_under(p) {
  return hits.cards.find((c) => in_rect(c, p)) || null;
}

function on_click() {
  const card = card_under(pointer);
  if (scene === 'select') {
    if (card) {
      pick = card.i;
      tour = new Tournament(pick);
      scene = 'bracket';
    }
  } else if (scene === 'bracket') {
    if (in_rect(hits.launch)) begin_fight();
  } else if (scene === 'result') {
    if (in_rect(hits.launch)) advance_result();
  } else if (scene === 'champion' || scene === 'defeat') {
    if (in_rect(hits.launch)) leave_end();
  }
}

function step() {
  if (sim_paused) { last = performance.now(); return; }
  if (scene === 'fight' && match) {
    const held = input.axes();
    acc += Math.min(0.1, (performance.now() - last) / 1000) * speed;
    last = performance.now();
    let steps = 0;
    while (acc >= WORLD.dt && steps < 14 && !match.match_over) {
      const first = steps === 0;
      const a = { ...held };
      if (!first) { a.lh = false; a.rh = false; a.sheathe = false; a.off_draw = false; a.mirror = false; a.beads = false; a.crown = false; }
      match.step(WORLD.dt, a);
      acc -= WORLD.dt;
      steps++;
    }
    if (match.state === 'done' && match.match_over) scene = 'result';
  }
}

function draw() {
  const { w, h } = view;
  // the overlay is transparent over the 3D world: without this the last menu
  // background stays painted on top of the fight
  ctx.clearRect(0, 0, w, h);
  if (scene === 'fight' || scene === 'result') {
    const mid = match ? (match.a.x + match.b.x) / 2 : 0;
    world.update(match, 1 / 60, mid);
    if (scene === 'fight') {
      UI.draw_hud(ctx, view, match, { help: input.help });
      if (CHEM_ON) draw_chem(ctx, view);
    }
    else hits = UI.draw_result(ctx, view, match);
  } else if (scene === 'select') {
    world.renderer.setClearColor(0x07090c);
    world.renderer.clear();
    hits = UI.draw_select(ctx, view, pick, pointer);
  } else if (scene === 'bracket') {
    world.renderer.setClearColor(0x07090c);
    world.renderer.clear();
    hits = UI.draw_bracket(ctx, view, tour);
  } else {
    world.renderer.setClearColor(0x07090c);
    world.renderer.clear();
    hits = UI.draw_end(ctx, view, tour, scene);
  }

  if (input.help && scene !== 'fight' && scene !== 'select') UI.draw_help(ctx, w, h);
}

// WHICH HALF OF WHICH PAIR. The loop's own decision first, then the six numbers it
// decided from — the deficit side of the affect vector, which is the only part of
// it that moves before a body is broken.
function loop_line(tag) {
  const i = tag === 'A' ? 0 : 1;
  const b = match.brains[i];
  const L = b && b.loop;
  const body = i === 0 ? match.a : match.b;
  const f = (x) => (Number.isFinite(x) ? x.toFixed(2) : '--');
  // THE GUARD, AS THE BODY CARRIES IT. `want` is the command the loop last wrote
  // and the body decays at 6 a second; `stance` is what that command is worth on a
  // blow with the hands free (body.stance_guard, the same number take_hit applies);
  // `last` is the cover the last landed blow actually met and which guard won it —
  // the stance decays, so it can read below the cover it just carried, and 0.26 from
  // a board, a wing and the stance are not the same guard. In a Mend round the
  // stance should read 0.24 with `want` at 0.80, and both must fall to 0 the frame a
  // hand leaves for the weapon.
  const hands = body.hands_idle ? (body.drawing ? 'idle/drawing' : 'idle') : 'busy';
  const guard = `  guard: want ${f(body.want_guard || 0)}  stance ${f(body.stance_guard)}  last ${f(body.guarding)}${body.guard_from === 'none' ? '' : ` (${body.guard_from})`}  hands ${hands}`;
  // a body with no policy layer still has a guard, and a player holding a board is
  // exactly the case the panel is for: this line is printed for both sides
  if (!L) return ['  loop: (no policy layer)', guard];
  const R = L.read || {};
  // two short lines rather than one long one: the panel is 700 px and the mono
  // face is 7.2 px a character, so a single affect line had its last three
  // numbers cut off at the edge
  return [
    `  loop: ${L.step} of ${L.pair} (not ${L.complement})   adv ${f(L.shape.advance)}  pressure ${f(L.pressure)}`,
    `  affect: arousal ${f(R.arousal)}  stress ${f(R.stress)}  uninhibited ${f(R.uninhibited)}`,
    `          detached ${f(R.detached)}  sluggish ${f(R.sluggish)}  unsteady ${f(R.unsteady)}`,
    guard,
  ];
}

function draw_chem(c, v) {
  if (!match) return;
  const lines = (f, tag) => {
    const t = f.tissue, h = t.hyd, e = t.endocrine;
    const n = (x) => (Number.isFinite(x) ? x.toFixed(3) : '--');
    return [
      `${tag} ${String(f.cls.id).toUpperCase()}   hp ${t.hp().toFixed(1)}   chem steps ${t.chem_steps}`,
      `  adrenaline ${n(e.hormones.adrenaline)}   cortisol ${n(e.hormones.cortisol)}   endorphin ${n(e.hormones.endorphin)}`,
      `  tone ${n(e.tone)}   pain_gate ${n(e.pain_gate)}`,
      `  hydro: pressure ${n(h.pressure)}  compliance ${n(h.compliance)}  tension ${n(h.tension)}  supply ${n(h.supply)}`,
      `  fascia gain ${n(t.fascia.thoracolumbar.gain)}  compliance ${n(t.fascia.thoracolumbar.compliance)}  vein bias ${n(t.veins.femoral[0].supply_bias)}`,
      ...loop_line(tag),
    ];
  };
  const rows = [...lines(match.a, 'A'), ...lines(match.b, 'B')];
  c.save();
  c.font = '12px "IBM Plex Mono", monospace';
  c.textBaseline = 'top';
  const y0 = 112;
  c.fillStyle = 'rgba(0,0,0,0.72)';
  c.fillRect(10, y0 - 8, 700, rows.length * 15 + 16);
  c.fillStyle = '#9ef0c0';
  rows.forEach((line, i) => c.fillText(line, 18, y0 + i * 15));
  c.restore();
}

function loop(now) {
  scene_keys();
  step();              // the body reads the press before the edge is cleared
  draw();
  input.end_frame();
  requestAnimationFrame(loop);
}

ui_canvas.addEventListener('mousemove', (e) => {
  pointer.x = e.clientX;
  pointer.y = e.clientY;
  if (scene === 'select') {
    const card = card_under(pointer);
    if (card) pick = card.i;
  }
  ui_canvas.style.cursor = (card_under(pointer) || in_rect(hits.launch)) ? 'pointer' : 'default';
});
ui_canvas.addEventListener('mouseleave', () => { pointer.x = -1; pointer.y = -1; });
ui_canvas.addEventListener('click', on_click);

world = new World3D(world_canvas);
// ?armor is the one way back to the full kit on the body: the working view is
// the bare frame, because the tissue layers are what get built next.
if (new URLSearchParams(location.search).has('armor')) world.skel_only = false;
resize();
addEventListener('resize', resize);
last = performance.now();
requestAnimationFrame(loop);

// ---- test and demo hooks -------------------------------------------------
window.__ironbloom = {
  get font_ok() { return font_ok; },
  font_check() { return { check: document.fonts.check('700 34px "IBM Plex Mono"'), width: glyph_width() }; },
  state() {
    return {
      scene,
      pick,
      font_ok,
      w: view.w, h: view.h,
      draws: world.renderer.info.render.calls,
      match: match ? {
        hp: [+match.a.hp.toFixed(1), +match.b.hp.toFixed(1)],
        wins: [...match.wins],
        timer: +match.timer.toFixed(2),
        state: match.state,
        cams: match.stats.cams,
        reversals: match.stats.reversals,
        strikes: [...match.stats.strikes],
        shots: match.stats.shots,
        rounds: match.round,
        meshes: world.rigs.size,
        bare: match.bare,
        spine: {
          a: match.a.spine && { c: +match.a.spine.c.toFixed(3), t: +match.a.spine.t.toFixed(3), l: +match.a.spine.l.toFixed(3) },
          b: match.b.spine && { c: +match.b.spine.c.toFixed(3), t: +match.b.spine.t.toFixed(3), l: +match.b.spine.l.toFixed(3) },
        },
        player: {
          weapon: match.a.weapon_id,
          slots: match.a.slots.map((s) => s.id),
          spent: match.a.slots.map((s) => !!s.spent),
          hand_slot: match.a.hand_slot,
          drawing: match.a.drawing ? { ...match.a.drawing } : null,
          phases: match.a.hands.map((h) => h.phase),
          hold: match.a.hold.map((h) => ({ slot: h.slot, state: h.state })),
          joules: match.a.slots.map((s) => Math.round(s.joules)),
          reversal: +match.a.reversal.toFixed(2),
          lane: +match.a.lane.toFixed(2),
          rolling: !!match.a.roll,
          strafing: !!match.a.strafe_move,
          no_grip: !!match.a.no_grip,
        },
      } : null,
      tour: tour ? { round: tour.round, alive: [...tour.alive], opponent: tour.opponent } : null,
    };
  },
  select(i) { pick = i; tour = new Tournament(i); scene = 'bracket'; },
  menu() { scene = 'select'; tour = null; },
  // headless renderers are slow enough to starve the loop; tests drop the shadow
  // pass and the pixel ratio, which changes nothing about the simulation
  lowfx() {
    world.renderer.shadowMap.enabled = false;
    world.renderer.setPixelRatio(0.5);
    world.resize(view.w, view.h);
  },
  hits() { return hits; },
  // the same numbers the ?chem overlay draws, as JSON
  chem() {
    if (!match) return null;
    const loop_of = (f) => {
      const i = f === match.a ? 0 : 1;
      const b = match.brains && match.brains[i];
      const L = b && b.loop;
      const A = (b && b.affect) || {};
      return {
        loop: L ? { step: L.step, pair: L.pair, complement: L.complement, pressure: L.pressure, read: L.read } : null,
        affect: {
          a_arous: +(A.a_arous || 0).toFixed(3), c_str: +(A.c_str || 0).toFixed(3),
          g_inh: +(A.g_inh || 0).toFixed(3), o_bond: +(A.o_bond || 0).toFixed(3),
          d_drv: +(A.d_drv || 0).toFixed(3), s_stab: +(A.s_stab || 0).toFixed(3),
        },
      };
    };
    const one = (f) => {
      const t = f.tissue, h = t.hyd, e = t.endocrine;
      const lp = loop_of(f);
      return {
        fighter: f.cls.id,
        hp: t.hp(),
        chem_steps: t.chem_steps,
        adrenaline: +e.hormones.adrenaline.toFixed(4),
        cortisol: +e.hormones.cortisol.toFixed(4),
        endorphin: +e.hormones.endorphin.toFixed(4),
        tone: +e.tone.toFixed(4),
        pain_gate: +e.pain_gate.toFixed(4),
        pressure: +h.pressure.toFixed(4),
        compliance: +h.compliance.toFixed(4),
        tension: +h.tension.toFixed(4),
        supply: +h.supply.toFixed(4),
        fascia_gain: +t.fascia.thoracolumbar.gain.toFixed(4),
        fascia_compliance: +t.fascia.thoracolumbar.compliance.toFixed(4),
        vein_supply_bias: +t.veins.femoral[0].supply_bias.toFixed(4),
        // the same three numbers the guard line draws: the command, what it is
        // worth with the hands free, and the cover the last blow met
        guard: {
          want: +(f.want_guard || 0).toFixed(3),
          stance: +f.stance_guard.toFixed(3),
          last: +(f.guarding || 0).toFixed(3),
          from: f.guard_from,
        },
        x: +f.x.toFixed(3),
        affect: lp.affect,
        loop: lp.loop,
      };
    };
    return { a: one(match.a), b: one(match.b), scene, timer: +match.timer.toFixed(2) };
  },
  chem_on() { return CHEM_ON; },
  fight() { begin_fight(); },
  // the holds, for overlays and probes: who has a hand on whom, and where
  grapple_state() {
    if (!match) return null;
    const one = (f) => f.grapple && f.grapple.phase === 'grip'
      ? { on: f.grapple.held?.cls?.id || f.grapple.held?.name || '?', at: f.grapple.anchor, gain: +(f.grapple.gain || 0).toFixed(2) }
      : (f.grappled_by ? { held_by: f.grappled_by.cls?.id || '?' } : null);
    return { a: one(match.a), b: one(match.b) };
  },
  // direct pairing for visual checks: duel('persephone', 'apollo')
  duel(a, b, bare = !WEAPONS_ON) {
    const ix = (x) => (typeof x === 'string' ? CLASSES.findIndex((c) => c.id === x) : x);
    const ia = ix(a), ib = ix(b);
    if (ia < 0 || ib < 0) return false;
    match = new Match(CLASSES[ia], CLASSES[ib], tour?.stage, { level: 3, player_side: 0, bare });
    loop_brains();
    if (tour?.stage) world.set_stage(tour.stage);
    scene = 'fight'; acc = 0; input.drain();
    return true;
  },
  bracket() { if (!tour) tour = new Tournament(pick); scene = 'bracket'; },
  idle_enemy(v = true) {
    idle_enemy = v;
    if (!match) return;
    if (v && !real_brain) {
      real_brain = match.brains[1];
      match.brains[1] = { axes: () => zero_axes(), reset() {} };
    } else if (!v && real_brain) {
      match.brains[1] = real_brain;
      match.brains[1].reset();
      real_brain = null;
    }
  },
  fast(v = 4) {
    speed = v;
    // a test fast-forward: play the rest of the match now, on the real rules
    if (v > 20 && match) {
      let guard = 0;
      while (match.state !== 'done' && guard++ < 60000) match.step(WORLD.dt, zero_axes());
      if (match.match_over) scene = 'result';
    }
    return window.__ironbloom.state();
  },
  // watch a match instead of playing it, and ask where the blades are on screen
  autoplay(level = 1) { if (match) { match.autoplay(level); loop_brains(); } },
  blade_screen() { return match ? world.weapon_screen(match) : null; },
  // the limbs' ledger: each fighter's measured arm chain (shoulder, elbow,
  // wrist, fist, in metres) next to the lengths the skeleton actually drew —
  // the honest-length check David asked for, readable any frame
  limb_debug() {
    if (!world) return null;
    const d = (u, v) => +(Math.hypot(u.x - v.x, u.y - v.y) * VIS).toFixed(3);
    return [...world.rigs].map(([f]) => ({
      id: f.cls.id,
      arms: (f.parts?.arms || []).map((a) => ({
        upper_m: d(a.sh, a.elbow), fore_m: d(a.elbow, a.wrist), hand_m: d(a.wrist, a.handEnd),
      })),
    }));
  },
  pose_debug() {
    if (!match) return null;
    const one = (f) => ({
      x: +f.x.toFixed(2),
      chest: [+f.chest.x.toFixed(2), +f.chest.y.toFixed(2)],
      hands: f.hands.map((h) => {
        const t = f.tip_now(h);
        return { phase: h.phase, cut: h.cut, w: h.weapon, tip: [+t.x.toFixed(2), +t.y.toFixed(2)] };
      }),
    });
    return { scene, a: one(match.a), b: one(match.b), cams: match.stats.cams };
  },
  // How much steel each hand is actually holding, in metres. hand_m is the
  // body's own shoulder→wrist length (the chain's honest bones), span_m the
  // fist-to-tip gap the blade's butt bridges, drawn_m the blade.
  weapon_debug() {
    if (!match) return null;
    const row = (f, h, i) => {
      const p = f.parts;
      const arm = p.arms[i];
      const side = i === 0 ? -1 : 1;
      const J = arm_joints(p.chest, arm, side);
      const w = WEAPONS[h.phase === 'idle' ? f.weapon_id : h.weapon] || WEAPONS.kusanagi;
      const tip = f.tip_now(h);
      const fist = J.hand || J.wrist;
      const span = Math.hypot(tip.x - fist.x, tip.y - fist.y);
      const W = weapon_solve(w, fist, tip, J.sh);
      return {
        id: f.cls.id, hand: i, phase: h.phase, weapon: w.id || h.weapon,
        reach: +w.reach.toFixed(2),
        hand_m: +(Math.hypot(J.wrist.x - J.sh.x, J.wrist.y - J.sh.y) * VIS).toFixed(2),
        span_m: +(span * VIS).toFixed(2),
        drawn_m: +(W.len * VIS).toFixed(2),
      };
    };
    return match.fighters.flatMap((f) => (f.parts ? f.hands.map((h, i) => row(f, h, i)) : []));
  },
  // Verification hooks: frame one piece so a close-up can actually be judged.
  piece_world(id, name) {
    for (const [f, r] of world.rigs) {
      if (f.cls.id !== id) continue;
      const p = r.pieces && r.pieces[name];
      const o = Array.isArray(p) ? p[1] : p;
      if (!o) return null;
      const v = o.position.clone();
      o.getWorldPosition(v);
      return [+v.x.toFixed(3), +v.y.toFixed(3), +v.z.toFixed(3)];
    }
    return null;
  },
  // World-space bounds of one piece, so a close-up can frame itself.
  piece_view(id, name, side) {
    for (const [f, r] of world.rigs) {
      if (f.cls.id !== id) continue;
      const p = r.pieces && r.pieces[name];
      let list = Array.isArray(p) ? p : p ? [p] : [];
      if (side !== undefined && list[side]) list = [list[side]];
      if (!list.length) return null;
      const V = list[0].position.clone().constructor;
      const v = new V();
      const min = [1e9, 1e9, 1e9], max = [-1e9, -1e9, -1e9];
      for (const o of list) {
        o.updateWorldMatrix(true, true);
        o.traverse((c) => {
          const g = c.geometry;
          if (!g || !g.attributes.position) return;
          const a = g.attributes.position;
          for (let i = 0; i < a.count; i++) {
            v.fromBufferAttribute(a, i).applyMatrix4(c.matrixWorld);
            for (let k = 0; k < 3; k++) {
              const x = [v.x, v.y, v.z][k];
              if (x < min[k]) min[k] = x;
              if (x > max[k]) max[k] = x;
            }
          }
        });
      }
      const c = min.map((m, k) => (m + max[k]) / 2);
      const rad = Math.hypot(max[0] - min[0], max[1] - min[1], max[2] - min[2]) / 2;
      return { c: c.map((n) => +n.toFixed(3)), r: +rad.toFixed(3), size: max.map((m, k) => +(m - min[k]).toFixed(3)) };
    }
    return null;
  },
  // Hide every other armour piece so one can be judged on its own.
  // solo() with no name puts every piece back.
  solo(id, name) {
    for (const [f, r] of world.rigs) {
      for (const [k, v] of Object.entries(r.pieces || {})) {
        for (const o of Array.isArray(v) ? v : [v]) o.visible = !name || (f.cls.id === id && k === name);
      }
    }
  },
  // ---- spectral pauldron: A/B on one frozen frame -------------------------
  pauldron(mode) {
    const spectral = mode === 'spectral';
    for (const [, r] of world.rigs) {
      const sp = r.spectral_pauldron;
      if (!sp) continue;
      sp.mode = spectral ? 'spectral' : 'mesh';
      for (const o of sp.mesh) o.visible = !spectral;
      for (const lod of sp.lods) for (const g of lod) g.visible = false;
    }
    world.pick_pauldron_lod();
    world.renderer.render(world.scene, world.camera);
    return mode;
  },
  spectral_stats() {
    const out = [];
    for (const [f, r] of world.rigs) {
      if (r.spectral_pauldron) out.push({ fighter: f.cls.id, lod: r.spectral_pauldron.active, ...r.spectral_pauldron.stats, lod_stats: r.spectral_pauldron.lod_stats.map((s) => ({ sides: s.sides, rings: s.rings, segments: s.segments })) });
    }
    return out;
  },
  pauldron_vis() {
    return [...world.rigs].map(([f, r]) => r.spectral_pauldron ? {
      fighter: f.cls.id,
      mode: r.spectral_pauldron.mode,
      lod: r.spectral_pauldron.active,
      mesh: r.spectral_pauldron.mesh.map((o) => o.visible),
      lods: r.spectral_pauldron.lods.map((lod) => lod.map((o) => o.visible)),
    } : { fighter: f.cls.id, pauldron: null });
  },
  // Strip the rest of the scene so the pauldron's own cost is not buried in the
  // 150k triangles everything else submits. Run this last: it does not restore.
  only_pauldron(on) {
    for (const [, r] of world.rigs) {
      for (const m of r.body || []) m.visible = !on;
      for (const [k, v] of Object.entries(r.pieces || {})) {
        if (k === 'shoulder') continue;
        for (const o of (Array.isArray(v) ? v : [v])) o.visible = !on;
      }
    }
    world.renderer.render(world.scene, world.camera);
    return on;
  },
  matmul_bench(n) { return bench_matmul(n || 20000); },

  // skeleton: the bare frame the tissue work runs on. It is the boot default
  // now — the armour mounts but draws over nothing — and `?armor` in the URL
  // is what asks the kit back onto the body (the hand-in stills' look).
  skeleton(on) {
    world.skel_only = on === undefined ? true : !!on;
    world.renderer.render(world.scene, world.camera);
    return world.skel_only;
  },
  skel_stats() {
    return [...world.rigs].map(([f, r]) => (r.skel ? {
      fighter: f.cls.id, tris: r.skel.tris, bones: r.skel.bones, frame: r.skel.frame,
    } : { fighter: f.cls.id, skel: null }));
  },
  // the tissue dial: the layer number is the stack's own order — 1 bone, 2 bone
  // + muscle, 2.5 the organs under the muscle, then vessel, gland, nerve,
  // fascia, shared — and a drawn layer appears at its own rung. The clamp is
  // the stack's top, not the two layers drawn so far.
  layer(n) {
    world.layer = n === undefined ? 1 : Math.max(1, Math.min(7, n));
    for (const [, r] of world.rigs) world.set_layer(r, world.layer);
    world.renderer.render(world.scene, world.camera);
    return world.layer;
  },
  // work-view only: orbit the camera around the mid by an angle in radians —
  // 0 is the game's own 3/4 seat, PI puts you behind the bench. The game never
  // sets it; a capture or a probe does, and the player camera stays untouched.
  orbit(angle) {
    this.world.orbit = angle === undefined ? null : angle;
    return this.world.orbit;
  },
  muscle_stats(id) { return world.muscle_stats(id); },
  // the frame's own bounds in world space, for framing a shot on it
  skel_view(id) { return world.skel_bounds(id); },
  // measured stature straight from the sim frame, in metres
  stature() {
    if (!match) return null;
    return match.fighters.map((f) => ({
      id: f.cls.id,
      hip: +f.hip_h.toFixed(3),
      chest: +f.chest.y.toFixed(3),
      head: +f.head.y.toFixed(3),
      top: +(f.head.y + f.body.head_r).toFixed(3),
      reach: +(f.body.thigh + f.body.shin).toFixed(3),
    }));
  },
  skel_dump(id) { return world.skel_dump(id); },
  scene_dump() { return world.scene_dump(); },
  pick_at(nx, ny) { return world.pick_at(nx, ny); },
  rig_dump(id) { return world.rig_dump(id); },
  kit_fit(id) { return world.kit_fit(id); },

  hide_skel(on) {
    for (const [, r] of world.rigs) if (r.skel) r.skel.group.visible = !on;
    world.renderer.render(world.scene, world.camera);
    return !!on;
  },
  render_info() {
    const r = world.renderer;
    r.render(world.scene, world.camera);
    const i = r.info.render;
    return { calls: i.calls, triangles: i.triangles, points: i.points, lines: i.lines };
  },
  render_time(n) {
    const r = world.renderer;
    r.render(world.scene, world.camera);
    const t = performance.now();
    for (let k = 0; k < (n || 20); k++) r.render(world.scene, world.camera);
    return +((performance.now() - t) / (n || 20)).toFixed(2);
  },
  // hand the camera back to the fight framing
  cam_release() {
    world.cam_lock = false;
    world.renderer.render(world.scene, world.camera);
    return true;
  },
  cam(x, y, z, tx, ty, tz) {
    world.cam_lock = true;
    world.camera.position.set(x, y, z);
    world.camera.lookAt(tx, ty, tz);
    return [world.camera.position.toArray(), [tx, ty, tz]];
  },
  // What is actually in each rig: used to catch pieces that mount but never draw.
  rig_debug() {
    const out = [];
    for (const [f, r] of world.rigs) {
      const kids = [];
      const walk = (o, depth) => {
        if (o.isMesh) {
          const m = o.material || {};
          kids.push({ name: o.name || o.type, depth, vis: o.visible, wire: !!m.wireframe,
            type: m.type, op: +(m.opacity ?? 1).toFixed(2),
            p: [+o.position.x.toFixed(2), +o.position.y.toFixed(2), +o.position.z.toFixed(2)] });
        }
        for (const c of o.children) walk(c, depth + 1);
      };
      walk(r.group, 0);
      const types = {};
      for (const k of kids) types[k.type] = (types[k.type] || 0) + 1;
      out.push({ id: f.cls.id, kit: !!r.kit, pieces: r.pieces ? Object.keys(r.pieces).length : 0,
        types, meshes: kids.length, wires: kids.filter((k) => k.wire).length,
        hidden: kids.filter((k) => !k.vis).length,
        probe: (() => {
          const h = r.pieces && r.pieces.helmet;
          const m = h && h.children && h.children[0];
          if (!m || !m.material) return null;
          const mt = m.material;
          return { type: mt.type, vis: m.visible, wire: !!mt.wireframe, op: mt.opacity,
            transparent: !!mt.transparent, depthTest: mt.depthTest, colorWrite: mt.colorWrite,
            verts: m.geometry.attributes.position ? m.geometry.attributes.position.count : -1,
            vertexColors: !!mt.vertexColors,
            uvs: m.geometry.attributes.uv ? m.geometry.attributes.uv.count : 0,
            colors: m.geometry.attributes.color ? m.geometry.attributes.color.count : 0,
            parentVis: h.visible, pscale: +h.scale.x.toFixed(2) };
        })(),
        kit_pieces: r.pieces ? Object.entries(r.pieces).map(([n, o]) => {
          const root = Array.isArray(o) ? o[0] : o;
          return { n, vis: root.visible, x: +root.position.x.toFixed(2), y: +root.position.y.toFixed(2),
            sx: +root.scale.x.toFixed(2), sy: +root.scale.y.toFixed(2), kids: root.children.length };
        }).slice(0, 4) : [],
        sample: kids.slice(0, 3) });
    }
    return out;
  },
  scene_debug() {
    if (!match) return null;
    return {
      walls: match.walls.map((w) => ({ owner: w.owner.cls.id, x: +w.x.toFixed(2), hp: +w.hp.toFixed(0) })),
      wall_meshes: world.walls_seen ? world.walls_seen.size : 0,
      lifted: match.fighters.map((f) => ({ id: f.cls.id, lift: +f.lift.toFixed(2) })),
      armour: [...world.rigs].map(([f, r]) => ({
        id: f.cls.id, kit: !!r.kit, pieces: r.pieces ? Object.keys(r.pieces).length : 0,
      })),
    };
  },
  press(code) { input.queue(code); input.down.add(code); setTimeout(() => input.down.delete(code), 60); },
  hold(code, v = true) { if (v) input.down.add(code); else input.down.delete(code); },
  // fire a signature for visual checks: the wall planted, the air held
  trigger(id) {
    if (!match) return false;
    const f = match.fighters.find((x) => x.cls.id === id);
    if (!f) return false;
    if (id === 'persephone') { f.want_wall = true; return true; }
    if (id === 'apollo') { f.lift = 0.6; f.lift_hold = 1.6; return true; }
    return false;
  },
  // Hold one weapon from a titan's belt in the main hand and settle the pose: the
  // state a real draw leaves behind, so a still is the game's steel and not a prop.
  wield(id, weapon) {
    if (!match) return null;
    const f = match.fighters.find((x) => x.cls.id === id);
    if (!f) return null;
    const slot = typeof weapon === 'number' ? weapon : f.slots.findIndex((s) => s.id === weapon);
    if (slot < 0 || !f.slots[slot] || f.slots[slot].spent) return null;
    f.hand_slot = slot;
    f.drawing = null;
    f.sheathe_t = 0;
    f.charge = 0;
    for (const h of f.hands) { h.phase = 'idle'; h.cut = null; h.nova = false; h.throw = false; }
    for (let k = 0; k < 6; k++) f.update(zero_axes());
    return { weapon: f.weapon_id, slot, off: f.off_slot };
  },
  // what each hand is on, for a HUD layout check
  hands(id) {
    if (!match) return null;
    const f = match.fighters.find((x) => x.cls.id === id);
    if (!f) return null;
    return {
      hold: f.hold.map((h) => ({ slot: h.slot, state: h.state })),
      main: f.hand_slot, off: f.off_slot, aura: f.aura,
      guarding: +f.guarding.toFixed(2), grip: f.grip_of(f.hand_slot),
      tax: +f.off_tax(f.hand_slot).toFixed(3), no_grip: !!f.no_grip,
    };
  },
  // put a weapon in the back hand without the draw, for a still
  wield_off(id, weapon) {
    if (!match) return null;
    const f = match.fighters.find((x) => x.cls.id === id);
    if (!f) return null;
    const slot = typeof weapon === 'number' ? weapon : f.slots.findIndex((s) => s.id === weapon);
    if (slot < 0 || !f.slots[slot] || f.slots[slot].spent) return null;
    f.off_slot = slot;
    for (let k = 0; k < 6; k++) f.update(zero_axes());
    return { off: f.off_slot, hold: f.hold.map((h) => ({ ...h })) };
  },
  // world-space bounds of the blade/shaft/bow in one hand, for framing a still
  weapon_view(id, hand = 1) { return world.weapon_view(id, hand); },
  // Freeze a cut at full extension. A polearm held at rest lies along the forearm
  // and hides its blade in the chest; the still has to catch it in the air.
  swing(id, hand = 1, aim = { x: 0.6, y: 0.3 }) {
    if (!match) return null;
    const f = match.fighters.find((x) => x.cls.id === id);
    if (!f || !f.parts || f.hand_slot < 0) return null;
    const h = f.hands[hand];
    if (h.phase !== 'idle') return null;
    f.begin_cut(h, aim, hand);
    let guard = 0;
    // recover begins on the frame the extend finished: the tip is at full reach
    while (h.phase !== 'recover' && guard++ < 180) f.update(zero_axes());
    return { phase: h.phase, weapon: h.weapon, guard };
  },
  // axes is a test-only override: the keyboard path is unchanged, but a check can
  // drive the same channels the player does
  step(dt = 1 / 60, axes) { if (match) match.step(dt, axes ? { ...zero_axes(), ...axes } : zero_axes()); },
  // freeze the real-time clock so a capture sees exactly the stepped frame
  pause(v = true) { sim_paused = v; return sim_paused; },
  world,
};

// ---- capture mode ----------------------------------------------------------
// ?shot=duel|super|ko|title stages the named still deterministically and signals
// window.__shotReady, so a headless capture can wait for the frame instead of
// sleeping. Nothing here runs without the query parameter: a plain load plays
// the game exactly as before. The staging uses the same hooks a probe uses —
// the stills are the game's own state, not props.
const shot_name = new URLSearchParams(location.search).get('shot');
if (shot_name) {
  window.__state = () => window.__ironbloom.state();
  const next_frame = () => new Promise((r) => requestAnimationFrame(r));
  const settle = async () => { sim_paused = true; await next_frame(); await next_frame(); };
  (async () => {
    if (shot_name === 'title') { scene = 'select'; await settle(); return; }
    window.__ironbloom.duel('susanoo', shot_name === 'ko' ? 'persephone' : 'jupiter');
    await next_frame(); await next_frame();          // the armour kits mount async
    window.__ironbloom.wield('susanoo', 'kusanagi'); // the storm blade, out and settled
    if (shot_name === 'duel') {
      window.__ironbloom.wield('jupiter', 'longsword');
      window.__ironbloom.swing('jupiter', 0);        // Jupiter's cut frozen at full reach
      await settle();
    } else if (shot_name === 'super') {
      const f = match.fighters.find((x) => x.cls.id === 'susanoo');
      if (f.try_nova()) {
        let guard = 0;
        // the nova lives in the back hand: stop the frame it reaches full reach
        while (f.hands[1].phase !== 'extend' && guard++ < 240) f.update(zero_axes());
      }
      await settle();
    } else if (shot_name === 'ko') {
      let guard = 0;
      while (!match.a.ko && !match.b.ko && match.state !== 'done' && guard++ < 60000) {
        match.step(WORLD.dt, zero_axes());
      }
      await settle();
    }
  })().then(() => { window.__shotReady = true; });
}
