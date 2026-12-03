import pathlib
import sys

EDITS = {
    'ironbloom/src/body.js': [
        (
            r'''    this.guarding = 0;           // how much of a blow the board is taking, 0..1''',
            r'''    this.guarding = 0;           // how much of a blow the board is taking, 0..1
    this.guard_from = 'none';     // which of board, wing, stance took the last blow''',
        ),
        (
            r'''    this.guarding = Math.max(board_guard, this.wing_guard, stance_guard);
    if (this.guarding) p *= 1 - this.guarding;''',
            r'''    const g = Math.max(board_guard, this.wing_guard, stance_guard);
    this.guarding = g;
    // WHICH ONE TOOK IT. The number says how much of the blow was covered, not
    // what covered it, and a board, a wing and the stance are not the same guard:
    // the ?chem readout names the winner next to the cover it reports.
    this.guard_from = g <= 0 ? 'none' : g === board_guard ? 'board' : g === this.wing_guard ? 'wing' : 'stance';
    if (g) p *= 1 - g;''',
        ),
    ],
    'ironbloom/src/main.js': [
        (
            r'''    `  guard: want ${f(body.want_guard || 0)}  stance ${f(body.stance_guard)}  up ${f(body.guarding)}  hands ${hands}`,''',
            r'''    // `last` is the cover the last landed blow met and which guard won it - the
    // stance decays, so it can be smaller than the cover it just carried, and 0.26
    // from a wing and 0.26 from the stance are not the same guard
    `  guard: want ${f(body.want_guard || 0)}  stance ${f(body.stance_guard)}  last ${f(body.guarding)}${body.guard_from === 'none' ? '' : ` (${body.guard_from})`}  hands ${hands}`,''',
        ),
        (
            r'''        guard: {
          want: +(f.want_guard || 0).toFixed(3),
          stance: +f.stance_guard.toFixed(3),
          up: +(f.guarding || 0).toFixed(3),
        },''',
            r'''        guard: {
          want: +(f.want_guard || 0).toFixed(3),
          stance: +f.stance_guard.toFixed(3),
          last: +(f.guarding || 0).toFixed(3),
          from: f.guard_from,
        },''',
        ),
    ],
}

TEST = r'''// Guards on the stance getter: the number the ?chem overlay prints, the trial
// measures, and take_hit applies is one number, 0.30 of the command.
//
//   node --test test/stance-guard.test.mjs
//
// The defect this file exists to catch: take_hit computed the stance inline, so the
// readout had nothing to read and the trial kept its own copy of 0.30 - two numbers
// that could drift apart with nothing to say so. This pins the getter's branches and
// the damage path that reads it.
import test from 'node:test';
import assert from 'node:assert/strict';

import { Fighter } from '../src/body.js';
import { CLASSES, WEAPONS } from '../src/config.js';
import { SHAPE } from '../src/loop.js';

const cls = (id) => CLASSES.find((c) => c.id === id);

const fresh = () => new Fighter({ cls: CLASSES[0], x: 0, facing: 1 });
const blow = (f, power = 8) =>
  f.take_hit({ power, dir: 1, stun: 0, cut: 'mid', cc: 'blade', from: null, chain: false });
const cost = (f, n = 1) => {
  const before = f.tissue.hp();
  for (let i = 0; i < n; i++) blow(f);
  return before - f.tissue.hp();
};

test('the stance is 0.30 of the command with the hands free', () => {
  const f = fresh();
  f.want_guard = SHAPE.Mend.guard;
  assert.ok(f.hands_idle, 'the fresh body does not start with its hands free');
  assert.equal(f.stance_guard, 0.30 * SHAPE.Mend.guard);
});

test('the stance is nothing with a hand busy', () => {
  const f = fresh();
  f.want_guard = SHAPE.Mend.guard;
  f.hands[0].phase = 'cut';
  assert.ok(!f.hands_idle, 'a hand in a cut still reads as idle');
  assert.equal(f.stance_guard, 0);
});

test('the stance is nothing while drawing', () => {
  const f = fresh();
  f.want_guard = SHAPE.Mend.guard;
  f.drawing = { t: 0, total: 0.2, dir: 0, dist: 0 };
  assert.ok(f.hands_idle, 'drawing made the hands busy instead of the frame');
  assert.equal(f.stance_guard, 0);
});

test('the damage taken is the damage the printed guard leaves', () => {
  const open = fresh();
  const guarded = fresh();
  guarded.want_guard = SHAPE.Mend.guard;

  const open_hit = cost(open);
  const guarded_hit = cost(guarded);
  assert.ok(open_hit > 0, 'the blow did no damage at all, so nothing was measured');

  // the same blow, and only the guard is different
  assert.equal(guarded.stance_guard, 0.30 * SHAPE.Mend.guard);
  // the guard it prints is the guard the blow met, and the blow met what it says
  assert.equal(guarded.guarding, guarded.stance_guard);
  assert.equal(guarded.guard_from, 'stance');
  const left = open_hit * (1 - guarded.stance_guard);
  assert.ok(Math.abs(guarded_hit - left) < 1e-3,
    `took ${guarded_hit.toFixed(3)} where the printed guard leaves ${left.toFixed(3)}`);
});

test('the readout names the guard that held the blow: board, wing, stance', () => {
  // the board in a hand is the biggest of the three, and it is not the stance
  const jupiter = new Fighter({ cls: cls('jupiter'), x: 0, facing: 1 });
  const k = jupiter.shield_slot;
  assert.ok(k >= 0, 'jupiter has no board slot to hold');
  jupiter.hold[0] = { slot: k, state: 'held' };
  jupiter.slots[k].on = 'hand';
  blow(jupiter);
  assert.equal(jupiter.guard_from, 'board');
  assert.equal(jupiter.guarding, WEAPONS[jupiter.slots[k].id].guard);

  // a spread wing covers the opening a busy hand leaves, and is never the stance
  const apollo = new Fighter({ cls: cls('apollo'), x: 0, facing: 1 });
  apollo.hands[0].phase = 'cut';
  blow(apollo);
  assert.equal(apollo.guard_from, 'wing');
  assert.ok(apollo.guarding > 0, 'the wing covered nothing, so the label is untested');

  // and the forearm, with no steel and no wing in front of it
  const susanoo = fresh();
  susanoo.want_guard = SHAPE.Mend.guard;
  blow(susanoo);
  assert.equal(susanoo.guard_from, 'stance');
});

test('a busy hand takes the unguarded damage, and the readout says no guard', () => {
  const open = fresh();
  const busy = fresh();
  busy.want_guard = SHAPE.Mend.guard;
  busy.hands[0].phase = 'cut';

  const open_hit = cost(open);
  const busy_hit = cost(busy);
  assert.equal(busy.guarding, 0);
  assert.equal(busy.guard_from, 'none');
  assert.ok(Math.abs(busy_hit - open_hit) < 1e-3,
    `took ${busy_hit.toFixed(3)} where an open body took ${open_hit.toFixed(3)}`);
});
'''

for path, pairs in EDITS.items():
    p = pathlib.Path(path)
    text = p.read_text(encoding='utf-8')
    for old, new in pairs:
        found = text.count(old)
        if found != 1:
            sys.exit('%s: expected 1 match, found %d: %r' % (path, found, old[:70]))
        text = text.replace(old, new)
    p.write_text(text, encoding='utf-8')
    print('patched', path)

pathlib.Path('ironbloom/test/stance-guard.test.mjs').write_text(TEST, encoding='utf-8')
print('wrote the stance guard test')
