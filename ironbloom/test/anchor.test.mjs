// THE BODY IS THE RACK. A weapon hangs at a point on the body and a hand takes it by
// travelling to that point and closing on it; the same point is what a hand can take
// hold of a body by. These guards are about the points, not about any one weapon.
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync, existsSync } from 'node:fs';
import { Match } from '../src/match.js';
import { CLASSES, WORLD, WEAPONS } from '../src/config.js';
import { ANCHORS, REACH, reach_time, reach_distance, world_point, grab_point } from '../src/anchor.js';

const cls = (id) => CLASSES.find((c) => c.id === id);

function body(id) {
  const match = new Match(cls(id), cls('susanoo'), null, { level: 3, player_side: -1, rounds: 1 });
  return { match, f: match.a };
}

test('every weapon hangs at a real point on its body', () => {
  for (const c of CLASSES) {
    assert.equal(c.worn.length, c.loadout.length, `${c.id}: every slot needs a point`);
    for (const name of c.worn) assert.ok(ANCHORS[name], `${c.id}: ${name} is not a point on a body`);
  }
  // and the drawer can add nothing: a stolen weapon still hangs at a point
  const { f } = body('jupiter');
  f.slots.push({ id: 'gladius', joules: WEAPONS.gladius.joules, heat: 0, edge: 99, spent: false, on: 'belt' });
  assert.equal(f.anchor_of(f.slots.length - 1), 'hip');
  assert.ok(ANCHORS[f.anchor_of(f.slots.length - 1)]);
});

test('the board is worn on the far shoulder, the hammer at the hip', () => {
  const { f } = body('jupiter');
  assert.equal(f.anchor_of(0), 'hip');
  assert.equal(f.anchor_of(f.shield_slot), 'shoulder');
  assert.equal(f.slots[f.shield_slot].id, 'aegis');
});

test('a reach costs what the distance costs, and a cross-body point costs more', () => {
  const hip = reach_time(0, 'hip');
  const back = reach_time(0, 'back');
  const shoulder = reach_time(0, 'shoulder');
  // the hand hangs at the hip: the hip is the floor, the far shoulder is the longest
  assert.equal(hip, REACH.min);
  assert.ok(back > hip, 'the back is not behind the hip');
  assert.ok(shoulder > back, 'the far shoulder is not further than the back');
  // and it is the distance over the speed, not a number per weapon
  for (const name of ['back', 'shoulder']) {
    const want = reach_distance(0, name) / REACH.speed;
    if (want < REACH.max && want > REACH.min) assert.ok(Math.abs(reach_time(0, name) - want) < 1e-9);
  }
});

test('the hand reaches the nearest point, and the direction control moves it', () => {
  const { f } = body('susanoo');   // hip, hip, back, back
  f.reach_yaw = 0;
  assert.equal(f.reach_anchor(0, 0), 'hip', 'a centred hand did not go to the nearest point');
  assert.equal(f.default_slot(0), 0);
  f.reach_yaw = -1;
  assert.equal(f.reach_anchor(0, -1), 'back', 'pulling back did not send the hand behind');
  assert.equal(f.default_slot(0), 2);
  f.reach_yaw = 1;
  assert.equal(f.reach_anchor(0, 1), 'hip', 'pushing forward did not send the hand to the hip');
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

test('a grapple closes on the same point a weapon hangs from', () => {
  const match = new Match(cls('jupiter'), cls('susanoo'), null, { level: 3, player_side: -1, rounds: 1, time: 99 });
  const [a, b] = match.fighters;
  a.x = 0; b.x = 0.70; b.facing = -1;
  const point = grab_point(a, b);
  assert.ok(ANCHORS[point.name], 'the hand closed on no point at all');
  a.grapple = { hand: 0, phase: 'reach', t: 0, total: 0.01, armed: false, push: 0, gain: 0, held: null, anchor: null };
  match.step(WORLD.dt * 2);
  assert.ok(a.grapple, 'the reach did not land');
  assert.equal(a.grapple.anchor, point.name, 'the hold is not at the point the hand found');
  const at = (name) => {
    a.grapple.anchor = name;
    return a.grapple_score();
  };
  const hip = at('hip'), shoulder = at('shoulder'), back = at('back');
  assert.ok(Math.abs(shoulder / hip - ANCHORS.shoulder.lever) < 1e-9);
  assert.ok(Math.abs(back / hip - ANCHORS.back.lever) < 1e-9);
});

test('there is no menu to select a draw', () => {
  assert.equal(existsSync(new URL('../src/wheel.js', import.meta.url)), false, 'the wheel still exists');
  const ui = readFileSync(new URL('../src/ui.js', import.meta.url), 'utf8');
  assert.equal(/draw_wheel|draw_belt|wheel_sockets/.test(ui), false, 'the HUD still draws a belt or a wheel');
  const main = readFileSync(new URL('../src/main.js', import.meta.url), 'utf8');
  assert.equal(/wheel/.test(main), false, 'the loop still runs a wheel');
});
