// THE BELT IS A RING OF SOCKETS, AND THE BOARD IS ONE OF THEM. These guards are about
// the wheel, not about the aegis being special: every socket the belt still has is on
// the ring, a steer visits all of them, and the one that is lit is the one the hand
// draws. The aegis is used as the case because it is the socket the belt used to be
// unable to reach.
import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/match.js';
import { CLASSES, WORLD } from '../src/config.js';
import { wheel_sockets, wheel_default, wheel_turn, wheel_angle } from '../src/wheel.js';

const cls = (id) => CLASSES.find((c) => c.id === id);

function jupiter() {
  const match = new Match(cls('jupiter'), cls('susanoo'), null, { level: 3, player_side: -1, rounds: 1 });
  return { match, f: match.a };
}

test('every socket the belt still has is on the ring, the board included', () => {
  const { f } = jupiter();
  const ring = wheel_sockets(f);
  assert.deepEqual(ring, [0, 1, 2, 3]);
  assert.equal(f.slots[ring[3]].id, 'aegis');
  // a spent socket leaves the ring: there is nothing there to take
  f.slots[1].spent = true;
  assert.deepEqual(wheel_sockets(f), [0, 2, 3]);
});

test('a steer visits every socket and wraps like a ring', () => {
  const { f } = jupiter();
  const seen = [];
  let at = wheel_default(f);
  for (let k = 0; k < wheel_sockets(f).length; k++) {
    seen.push(at);
    at = wheel_turn(f, at, 1);
  }
  assert.deepEqual(seen, [0, 1, 2, 3]);
  assert.equal(at, 0, 'the ring did not wrap back to the first socket');
  at = wheel_turn(f, 0, -1);
  assert.equal(at, 3, 'steering back from the first socket did not wrap');
});

test('the light starts on the socket the hand would have taken anyway', () => {
  const { f } = jupiter();
  // the body's own default: steel while any is unspent
  assert.equal(wheel_default(f), f.default_slot(0));
  // and when the belt has nothing but the board, the light starts on the board
  for (const i of [0, 1, 2]) f.slots[i].spent = true;
  assert.equal(wheel_default(f), 3);
});

test('the sockets sit on an arc, one at the top when there is only one', () => {
  assert.equal(wheel_angle(0, 1), 0);
  const n = 4;
  const angles = [0, 1, 2, 3].map((i) => wheel_angle(i, n));
  assert.equal(angles[0], -angles[3]);
  assert.ok(angles[0] < angles[1] && angles[1] < angles[2]);
});

test('the belt hands over the socket it was told to, even when it is the board', () => {
  const { f } = jupiter();
  // the hand was last on the board; the belt reaches the same socket it reached last
  f.last_pick[0] = 3;
  assert.equal(f.default_slot(0), 3, 'the board was skipped for steel');
  // and a wheel pick of the board is a pick like any other
  f.last_pick[0] = 0;
  const aegis = f.shield_slot;
  f.want_slot = aegis;
  assert.ok(f.start_draw(0, aegis), 'the board was refused by the draw');
});

test('the lit socket is the socket the hand draws, board or blade', () => {
  const { match, f } = jupiter();
  const aegis = f.shield_slot;
  f.want_slot = aegis;
  let n = 0;
  while (f.hand_slot !== aegis && n++ < 240 && match.state !== 'done') match.step(WORLD.dt);
  assert.equal(f.hand_slot, aegis, 'the hand never reached the lit socket');
  assert.equal(f.weapon_id, 'aegis');
  assert.equal(f.weapon.shield, true, 'the drawn socket is the board');
  // and the other sockets are just as reachable
  f.want_slot = 0;
  n = 0;
  while (f.hand_slot !== 0 && n++ < 240 && match.state !== 'done') match.step(WORLD.dt);
  assert.equal(f.hand_slot, 0);
});
