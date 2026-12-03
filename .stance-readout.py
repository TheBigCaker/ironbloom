import pathlib
import sys

EDITS = {
    'ironbloom/src/body.js': [
        (
            "  get hands_idle() { return this.hands.every((h) => h.phase === 'idle'); }",
            "  get hands_idle() { return this.hands.every((h) => h.phase === 'idle'); }\n\n  // WHAT THE STANCE IS WORTH ON A BLOW RIGHT NOW: the command the loop last wrote,\n  // with the hands free to carry it. take_hit reads this, the ?chem overlay prints\n  // it, and the pinned trial measures against it - one number, one place.\n  get stance_guard() { return this.hands_idle && !this.drawing ? (this.want_guard || 0) * 0.30 : 0; }",
        ),
        (
            "    const stance_guard = hands_idle && !this.drawing ? (this.want_guard || 0) * 0.30 : 0;",
            "    const stance_guard = this.stance_guard;",
        ),
    ],
    'ironbloom/src/main.js': [
        (
            "function loop_line(tag) {\n  const b = match.brains[tag === 'A' ? 0 : 1];",
            "function loop_line(tag) {\n  const i = tag === 'A' ? 0 : 1;\n  const b = match.brains[i];",
        ),
        (
            "  const R = L.read || {};\n  // two short lines rather than one long one",
            "  const R = L.read || {};\n  const body = i === 0 ? match.a : match.b;\n  // THE GUARD, AS THE BODY CARRIES IT. `want` is the command the loop last wrote\n  // and the body decays at 6 a second; `stance` is what that command is worth on a\n  // blow with the hands free (body.stance_guard, the same number take_hit applies);\n  // `up` is the cover the LAST landed blow actually met, which a board or a wing\n  // can win instead. In a Mend round the stance should read 0.24 with `want` at\n  // 0.80, and both should fall to 0 the frame a hand leaves for the weapon.\n  const hands = body.hands_idle ? (body.drawing ? 'idle/drawing' : 'idle') : 'busy';\n  // two short lines rather than one long one",
        ),
        (
            "    `          detached ${f(R.detached)}  sluggish ${f(R.sluggish)}  unsteady ${f(R.unsteady)}`,\n  ];",
            "    `          detached ${f(R.detached)}  sluggish ${f(R.sluggish)}  unsteady ${f(R.unsteady)}`,\n    `  guard: want ${f(body.want_guard || 0)}  stance ${f(body.stance_guard)}  up ${f(body.guarding)}  hands ${hands}`,\n  ];",
        ),
        (
            "        vein_supply_bias: +t.veins.femoral[0].supply_bias.toFixed(4),\n        x: +f.x.toFixed(3),",
            "        vein_supply_bias: +t.veins.femoral[0].supply_bias.toFixed(4),\n        // the same three numbers the guard line draws: the command, what it is\n        // worth with the hands free, and the cover the last blow met\n        guard: {\n          want: +(f.want_guard || 0).toFixed(3),\n          stance: +f.stance_guard.toFixed(3),\n          up: +(f.guarding || 0).toFixed(3),\n        },\n        x: +f.x.toFixed(3),",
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
