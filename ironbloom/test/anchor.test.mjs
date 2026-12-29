// THE BODY IS THE RACK. A weapon hangs at a point on the body and a hand takes it by
// travelling to that point and closing on it; the same point is what a hand can take
// hold of a body by. These guards are about the points, not about any one weapon.
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync, existsSync } from 'node:fs';
import { Match } from '../src/match.js';
import { CLASSES, WORLD, WEAPONS, GRAPPLE } from '../src/config.js';
import { ANCHORS, HAND, REACH, reach_time, reach_distance, world_point } from '../src/anchor.js';

const cls = (id) => CLASSES.find((c) => c.id === id);

function body(id, foe = 'susanoo') {
  const match = new Match(cls(id), cls(foe), null, { level: 3, player_side: -1, rounds: 1 });
  return { match, f: match.a };
}

test('every weapon has its own point on its body', () => {
  for (const c of CLASSES) {
    assert.equal(c.worn.length, c.loadout.length, `${c.id}: every slot needs a point`);
    for (const name of c.worn) assert.ok(ANCHORS[name], `${c.id}: ${name} is not a point on a body`);
    // one weapon to a point: reaching a place gives you the weapon that hangs there,
    // never a choice between two
    const drawn = c.worn.filter((_, i) => !WEAPONS[c.loadout[i]].wing);
    assert.equal(new Set(drawn).size, drawn.length, `${c.id}: two weapons share a point`);
  }
});

test('the board is worn on the shoulder, the hammer at the right hip', () => {
  const { f } = body('jupiter');
  assert.equal(f.anchor_of(0), 'hip_r');
  assert.equal(f.slots[f.shield_slot].id, 'aegis');
  assert.equal(f.anchor_of(f.shield_slot), 'shoulder');
  // the off hand reaches the board by pointing at the left of the body, where it
  // hangs: no rule, no filter, just the place
  f.reach_dir = { f: 0, r: -1 };
  assert.equal(f.reach_anchor(1), 'shoulder', 'pointing left did not find the board');
});

test('a reach costs what the distance costs, and the far shoulder costs most', () => {
  const hip = reach_time(0, 'hip_r');
  const back = reach_time(0, 'back');
  const shoulder = reach_time(0, 'shoulder');
  assert.equal(hip, REACH.min, 'the hand hangs at the hip, so the hip is the floor');
  assert.ok(back > hip, 'the back is not behind the hip');
  assert.ok(shoulder > back, 'the far shoulder is not further than the back');
  const want = reach_distance(0, 'shoulder') / REACH.speed;
  assert.ok(Math.abs(reach_time(0, 'shoulder') - Math.min(REACH.max, Math.max(REACH.min, want))) < 1e-9);
});

test('the direction control points the hand at a point, and a centred hand takes the nearest', () => {
  const { f } = body('susanoo');   // hip_r, hip_l, back, back_l
  f.reach_dir = { f: 0, r: 0 };
  assert.equal(f.reach_anchor(0), 'hip_r');
  f.reach_dir = { f: 0, r: 1 };
  assert.equal(f.reach_anchor(0), 'hip_r', 'pointing right did not reach the right hip');
  assert.equal(f.default_slot(0), 0);
  f.reach_dir = { f: 0, r: -1 };
  assert.equal(f.reach_anchor(0), 'hip_l', 'pointing left did not reach the left hip');
  assert.equal(f.default_slot(0), 1);
  f.reach_dir = { f: -1, r: 0 };
  assert.equal(f.reach_anchor(0), 'back', 'pulling back did not reach behind');
  assert.equal(f.default_slot(0), 2);
});

test('the hand takes what is at the point, after the travel, and the board is no exception', () => {
  const { match, f } = body('jupiter');
  const aegis = f.shield_slot;
  assert.ok(f.start_draw(0, aegis));
  assert.equal(f.drawing.travel, reach_time(0, 'shoulder'));
  assert.ok(f.drawing.total > WEAPONS.aegis.draw, 'the draw did not pay for the travel');
  let n = 0;
  while (f.hand_slot !== aegis && n++ < 240 && match.state !== 'done') match.step(WORLD.dt);
  assert.equal(f.hand_slot, aegis, 'the hand never reached the shoulder');
  assert.equal(f.weapon.shield, true);
  // and a hip draw still works the same way
  assert.ok(f.start_draw(0, 0));
  n = 0;
  while (f.hand_slot !== 0 && n++ < 240 && match.state !== 'done') match.step(WORLD.dt);
  assert.equal(f.hand_slot, 0);
});

// where the reaching hand is, in the world, derived here and not from grab_point
function hand_at(f, hand = 0) {
  const facing = f.facing < 0 ? -1 : 1;
  const hip = f.hip_h ?? f.body.hip_h;
  return { x: f.x + HAND[hand].f * facing, y: hip + HAND[hand].u };
}

test('a grapple closes on the point nearest the hand, and only inside the point width', () => {
  const match = new Match(cls('jupiter'), cls('susanoo'), null, { level: 3, player_side: -1, rounds: 1, time: 99 });
  const [a, b] = match.fighters;
  b.facing = -1;
  a.reach_dir = { f: 0, r: 0 };
  // the brain aims the reach every frame now (it picks its point), so pin
  // this scenario to the neutral no-direction path the test is about
  match.brains.forEach((br) => { br.decide = () => {}; });
  // AND THE FEET: the stride belongs to the physique now (the brain names the
  // direction and the gait schedules the steps), so a body in 'close' starts
  // walking from its first frame and the hand's nearest point moves inside
  // this test's two-frame window — the pre-step snapshot below went stale.
  // The guard here is the grapple's own point choice, not the footwork, so
  // the walk is pinned to stillness the way the decision clock is. (The pin
  // rode the old step schedule's shift-phase dead time before the gait took
  // the feet over.)
  match.brains.forEach((br) => { br.walk = () => 0; });
  a.x = 0;
  if (a.physique) a.physique.place(0);
  // the nearest point of b to the hand, derived from the table
  const nearest = (gap) => {
    b.x = gap;
    if (b.physique) b.physique.place(gap);
    const h = hand_at(a);
    let best = null, bestD = Infinity;
    for (const name of b.anchors()) {
      const p = world_point(b, name);
      const d = Math.hypot(p.x - h.x, p.y - h.y);
      if (d < bestD) { bestD = d; best = name; }
    }
    return { name: best, dist: bestD };
  };
  const inside = nearest(0.60);
  a.grapple = { hand: 0, phase: 'reach', t: 0, total: 0.01, armed: false, push: 0, gain: 0, held: null, anchor: null };
  match.step(WORLD.dt * 2);
  assert.ok(a.grapple && a.grapple.phase === 'grip', 'the reach did not land inside the arm');
  assert.equal(a.grapple.anchor, inside.name, 'the hold is not at the point the hand found');

  // outside arm + width there is nothing to close on
  const m2 = new Match(cls('jupiter'), cls('susanoo'), null, { level: 3, player_side: -1, rounds: 1, time: 99 });
  const [c, d] = m2.fighters;
  d.facing = -1;
  m2.brains.forEach((br) => { br.decide = () => {}; br.walk = () => 0; });
  c.x = 0;
  if (c.physique) c.physique.place(0);
  // THE GUARD IS MATTER NOW: a defending body's raised forearm juts toward
  // the foe, so the far body stands a little further out than the old
  // kinematic table put it — the arm's own reach is the matter's reach.
  d.x = 2.15;
  if (d.physique) d.physique.place(2.15);
  const h2 = hand_at(c);
  let bestD = Infinity;
  for (const name of d.anchors()) {
    const p = world_point(d, name);
    bestD = Math.min(bestD, Math.hypot(p.x - h2.x, p.y - h2.y));
  }
  assert.ok(bestD > GRAPPLE.reach + ANCHORS[d.anchor_of(0)].grab + 0.25, 'the far body was still inside a reach');
  c.grapple = { hand: 0, phase: 'reach', t: 0, total: 0.01, armed: false, push: 0, gain: 0, held: null, anchor: null };
  m2.step(WORLD.dt * 2);
  assert.equal(c.grapple, null, 'a hand closed on a body it could not reach');
});

test('the point a hold is at is what the hold is worth', () => {
  const { f } = body('jupiter');
  f.grapple = { hand: 0, phase: 'grip', t: 0, total: 0, armed: false, push: 0, gain: 0, held: null, anchor: null };
  const at = (name) => { f.grapple.anchor = name; return f.grapple_score(); };
  const hip = at('hip_r'), shoulder = at('shoulder'), back = at('back');
  assert.ok(Math.abs(shoulder / hip - ANCHORS.shoulder.lever) < 1e-9);
  assert.ok(Math.abs(back / hip - ANCHORS.back.lever) < 1e-9);
});

test('a stolen weapon hangs at a real point, and the HUD can name it', () => {
  const { f } = body('jupiter');
  f.slots.push({ id: 'gladius', joules: WEAPONS.gladius.joules, heat: 0, edge: 99, spent: false, on: 'worn', stolen: true });
  const k = f.slots.length - 1;
  const name = f.anchor_of(k);
  assert.ok(ANCHORS[name], `a stolen slot hangs at ${name}, which is not a point`);
  // this is the lookup ui.js does while a draw is in flight
  assert.equal(typeof ANCHORS[f.anchor_of(k)].label, 'string');
});

test('the off hand can be sent to a point, and putting steel away pays the same travel', () => {
  const { f } = body('jupiter');
  f.off_want = 'shoulder';
  assert.ok(f.start_draw(1), 'the off hand refused the point it was sent to');
  assert.equal(f.drawing.slot, f.shield_slot, 'the off hand did not take what hangs at the shoulder');
  assert.equal(f.drawing.travel, reach_time(1, 'shoulder'));
  // a sheathe is a hand travelling back to the point, not a free put-down
  f.drawing = null;
  f.hand_slot = f.shield_slot;             // the board is in the hand
  const w = WEAPONS.aegis;
  assert.ok(f.start_sheathe(0));
  assert.ok(f.sheathe_t > w.sheathe, 'the sheathe did not pay for the hand travel');
  assert.equal(f.sheathe_t, w.sheathe + reach_time(0, 'shoulder'));
});

test('there is no menu to select a draw', () => {
  assert.equal(existsSync(new URL('../src/wheel.js', import.meta.url)), false, 'the wheel still exists');
  const ui = readFileSync(new URL('../src/ui.js', import.meta.url), 'utf8');
  assert.equal(/draw_wheel|draw_belt|wheel_sockets/.test(ui), false, 'the HUD still draws a belt or a wheel');
  const main = readFileSync(new URL('../src/main.js', import.meta.url), 'utf8');
  assert.equal(/wheel/.test(main), false, 'the loop still runs a wheel');
  const bodyjs = readFileSync(new URL('../src/body.js', import.meta.url), 'utf8');
  assert.equal(/draw_next|a\.next|\bnext cycles\b/.test(bodyjs), false, 'the body still walks the weapons in order');
});
