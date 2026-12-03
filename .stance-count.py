import pathlib
import sys

EDITS = {
    'tools/mend-guard-trial.mjs': [
        (
            r'''    rec.hits.push({ dmg, guard: body.guarding, stance });
    rec.damage += dmg;
    if (stance > 0 && Math.abs(body.guarding - stance) < 1e-9) rec.covered++;''',
            r'''    rec.hits.push({ dmg, guard: body.guarding, stance, from: body.guard_from });
    rec.damage += dmg;
    // the body decides which guard held the blow; the trial only reads the label,
    // so 0.24 from the stance and 0.24 from a board are never counted as the same hit
    if (body.guard_from === 'stance') rec.covered++;''',
        ),
    ],
    'ironbloom/src/main.js': [
        (
            r'''  if (!L) return ['  loop: (no policy layer)'];
  const f = (x) => (Number.isFinite(x) ? x.toFixed(2) : '--');
  const R = L.read || {};
  const body = i === 0 ? match.a : match.b;''',
            r'''  const body = i === 0 ? match.a : match.b;
  const f = (x) => (Number.isFinite(x) ? x.toFixed(2) : '--');''',
        ),
        (
            r'''  // `up` is the cover the LAST landed blow actually met, which a board or a wing
  // can win instead. In a Mend round the stance should read 0.24 with `want` at
  // 0.80, and both should fall to 0 the frame a hand leaves for the weapon.
  const hands = body.hands_idle ? (body.drawing ? 'idle/drawing' : 'idle') : 'busy';''',
            r'''  // `last` is the cover the last landed blow actually met and which guard won it —
  // the stance decays, so it can read below the cover it just carried, and 0.26 from
  // a board, a wing and the stance are not the same guard. In a Mend round the
  // stance should read 0.24 with `want` at 0.80, and both must fall to 0 the frame a
  // hand leaves for the weapon.
  const hands = body.hands_idle ? (body.drawing ? 'idle/drawing' : 'idle') : 'busy';
  const guard = `  guard: want ${f(body.want_guard || 0)}  stance ${f(body.stance_guard)}  last ${f(body.guarding)}${body.guard_from === 'none' ? '' : ` (${body.guard_from})`}  hands ${hands}`;
  // a body with no policy layer still has a guard, and a player holding a board is
  // exactly the case the panel is for: this line is printed for both sides
  if (!L) return ['  loop: (no policy layer)', guard];
  const R = L.read || {};''',
        ),
        (
            r'''    `          detached ${f(R.detached)}  sluggish ${f(R.sluggish)}  unsteady ${f(R.unsteady)}`,
    // `last` is the cover the last landed blow met and which guard won it - the
    // stance decays, so it can be smaller than the cover it just carried, and 0.26
    // from a wing and 0.26 from the stance are not the same guard
    `  guard: want ${f(body.want_guard || 0)}  stance ${f(body.stance_guard)}  last ${f(body.guarding)}${body.guard_from === 'none' ? '' : ` (${body.guard_from})`}  hands ${hands}`,
  ];''',
            r'''    `          detached ${f(R.detached)}  sluggish ${f(R.sluggish)}  unsteady ${f(R.unsteady)}`,
    guard,
  ];''',
        ),
    ],
}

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
