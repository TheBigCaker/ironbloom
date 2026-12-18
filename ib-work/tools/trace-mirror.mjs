// scratch: what do two identical bots actually do to each other?
import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD } from '../ironbloom/src/config.js';

const id = process.argv[2] || 'persephone';
const id2 = process.argv[3] || id;
const idx = CLASSES.findIndex((c) => c.id === id);
const idx2 = CLASSES.findIndex((c) => c.id === id2);
const m = new Match(CLASSES[idx], CLASSES[idx2], null, { level: 1, player_side: -1 });
const dt = WORLD.dt;
let t = 0;
const log = [];
let next = 0;
const ev = { wall: 0, wall_hit: 0, wall_vine: 0, hit: 0, cam: 0, wall_harvest: 0, wall_burn: 0, wall_down: 0, grapple: 0 };

while (m.state !== 'done' && t < 45) {
  m.step(dt);
  t += dt;
  for (const e of m.events) if (e.type in ev) ev[e.type]++;
  m.events.length = 0;
  if (t >= next) {
    next += 2;
    const f = (h) => ({
      mode: h.brain_mode, x: +h.x.toFixed(2), lane: +h.lane.toFixed(2), wpn: h.weapon_id, hp: +h.hp.toFixed(0),
      wall: h.wall_x == null ? null : +h.wall_x.toFixed(2),
      whp: h.wall_hp == null ? null : +h.wall_hp.toFixed(0),
      drawn: h.hand_slot >= 0, bal: h.balanced(), stun: +h.stun.toFixed(2),
      snare: +h.snare.toFixed(2), vine_wind: 0,
    });
    log.push({
      t: +t.toFixed(1),
      d: +(m.b.x - m.a.x).toFixed(2),
      a: { ...f(m.a), ...{ mode: m.brains[0] && m.brains[0].mode } },
      b: { ...f(m.b), ...{ mode: m.brains[1] && m.brains[1].mode } },
    });
  }
}
console.log('rounds', m.round, 'wins', m.wins, 'hp', m.a.hp.toFixed(1), m.b.hp.toFixed(1), 't', t.toFixed(1));
console.log('events', JSON.stringify(ev));
for (const l of log) console.log(JSON.stringify(l));
