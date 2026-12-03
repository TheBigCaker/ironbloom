// THE BOARD HAS TO GET IN FRONT OF SOMETHING. The aegis is the biggest guard in the
// game (0.45) and it spent its life on the belt: the back hand refused it because it
// is a shield, and the front hand only reaches the board when no steel is left, so in
// twelve bot fights not one of 372 blows met it. The front hand nearly always ends up
// on the gladius, which leaves the board as the back hand's only reach — the exact
// case the off-hand filter killed.
import test from 'node:test';
import assert from 'node:assert/strict';
import { Match } from '../src/match.js';
import { CLASSES, WORLD, RULES } from '../src/config.js';
import { Brain } from '../src/brain.js';
import { LoopBrain } from '../src/loop.js';

const cls = (id) => CLASSES.find((c) => c.id === id);

// One bout is enough in every run measured, but the bots are not seeded: a bout that
// never closes, or one where Jupiter dies to the first exchange, is a bout that
// tested nothing. Three is still a couple of seconds.
function bout() {
  const match = new Match(cls('jupiter'), cls('susanoo'), null, { level: 3, player_side: -1 });
  match.brains = match.brains.map((b) => new LoopBrain(b));
  for (const b of match.brains) b.reset();
  const j = match.fighters[0];
  const aegis = j.shield_slot;
  assert.equal(j.slots[aegis].id, 'aegis', 'Jupiter carries the board in the belt');

  const out = { board_frames: 0, board_hits: 0, taken: 0, frames: 0 };
  const hit = j.take_hit.bind(j);
  j.take_hit = (args) => {
    const r = hit(args);
    if (r !== false) {
      out.taken++;
      if (j.guard_from === 'board') out.board_hits++;
    }
    return r;
  };

  let t = 0;
  const cap = RULES.round_time * 3 + 30;
  while (match.state !== 'done' && t < cap) {
    match.step(WORLD.dt);
    t += WORLD.dt;
    out.frames++;
    if (j.hold[1].state === 'held' && j.hold[1].slot === aegis) out.board_frames++;
  }
  out.rounds = match.round;
  return out;
}

test('the back hand arms the board, and a blow is met by it', () => {
  const runs = [bout(), bout(), bout()];
  const frames = runs.reduce((n, r) => n + r.board_frames, 0);
  const hits = runs.reduce((n, r) => n + r.board_hits, 0);
  const taken = runs.reduce((n, r) => n + r.taken, 0);
  const summary = JSON.stringify(runs.map((r) => ({ r: r.rounds, f: r.frames, board: r.board_frames, taken: r.taken, met: r.board_hits })));
  assert.ok(frames > 0, `the back hand never armed the board: ${summary}`);
  assert.ok(taken > 0, `no blow landed on Jupiter, so nothing was tested: ${summary}`);
  assert.ok(hits > 0, `no blow was met by the board: ${summary}`);
});
