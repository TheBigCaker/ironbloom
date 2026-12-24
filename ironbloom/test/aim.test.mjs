// THE HAND'S OWN LINE. A pad's channels carry a per-hand aim — each hand's line
// comes off its own column (docs/CONTROLS.md §4, §10) — and the body reads it:
// a pad-driven hand cuts on its own column's line, while a keyboard or a brain,
// which produce no per-hand aim, still cut on the body's one plane.
import test from 'node:test';
import assert from 'node:assert/strict';
import { CLASSES } from '../src/config.js';
import { Fighter } from '../src/body.js';

const cls = CLASSES.find((c) => c.id === 'persephone');

// begin_cut with the elbows held: the same call the sim's cutPower helper makes
function cut(f, a, i) {
  f.elbows[i] = 1;
  f.begin_cut(f.hands[i], a, i);
  return f.hands[i].aim;
}

test('a pad-driven hand cuts on its own column, not the body plane', () => {
  const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
  const aim = cut(f, { x: 0.40, y: 0.20, aim: [{ x: 1, y: -1 }, { x: 0.50, y: 0.50 }] }, 1);
  assert.deepEqual(aim, { x: 0.50, y: 0.50 }, 'the back hand did not take its own column');
});

test('a keyboard or a brain still cuts on the body plane', () => {
  const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
  const aim = cut(f, { x: 0.40, y: 0.20 }, 0);
  assert.deepEqual(aim, { x: 0.40, y: 0.20 }, 'the fallback lost the body plane');
});

test('a malformed per-hand aim falls back instead of poisoning the cut', () => {
  const f = new Fighter({ cls, x: 0, facing: 1, driven: true });
  const aim = cut(f, { x: 0.40, y: 0.20, aim: [] }, 0);
  assert.deepEqual(aim, { x: 0.40, y: 0.20 }, 'an empty aim array was read as a line');
});