import pathlib
import sys

PAIRS = {
    'ironbloom/src/body.js': [
        (
            "    // THE FRONT HAND REACHES FOR A WEAPON, NOT FOR THE BOARD. A shield is the other\n"
            "    // arm's business, and swinging one at a body is what a fighter does when the\n"
            "    // belt has nothing left on it. This used to hand Jupiter his own aegis as a\n"
            "    // main-hand weapon, so the anvil fought the whole clinch with 9 power of board.\n"
            "    if (hand === 0 && WEAPONS[this.slots[pick].id].shield) {\n"
            "      const steel = cand.find((k) => !WEAPONS[this.slots[k].id].shield);\n"
            "      if (steel != null) return steel;\n"
            "    }\n"
            "    return pick;",
            "    // A SOCKET IS A SOCKET. The front hand used to refuse the board here whenever any\n"
            "    // steel was unspent, which made the aegis the one weapon in the game a hand could\n"
            "    // not take by name: the wheel could light it and this default still reached past\n"
            "    // it for the hammer. What a board does in the hand is the weapon's own business\n"
            "    // (0.45 of a blow, 9 power of swing); whether the hand can reach it is the belt's,\n"
            "    // and the answer is the same as for every other socket.\n"
            "    return pick;",
        ),
    ],
    'ironbloom/src/brain.js': [
        (
            "    // A board in the front hand is a last resort, not a plan. The moment a blade\n"
            "    // is back on its charge the hand goes back to it: a shield that is spent is\n"
            "    // still a shield, and a fighter who keeps swinging it is not fighting.\n"
            "    if (cur.shield) {\n"
            "      const steel = usable.filter((x) => !x.w.shield && x.i !== self.hand_slot)\n"
            "        .sort((x, y) => y.w.power - x.w.power)[0];\n"
            "      return steel ? steel.i : null;\n"
            "    }",
            "    // A BOARD IN THE HAND IS A WEAPON. This used to swap off a shield the moment any\n"
            "    // steel was back on its charge: a board was a last resort, not a plan. Between\n"
            "    // that rule and the draw's own refusal, the aegis was a socket the belt could not\n"
            "    // hand over — the wheel could light it and the policy put it back. There is no\n"
            "    // shield branch left here; the bands below are about reach, and the board's reach\n"
            "    // is 0.78 like anything else's.",
        ),
    ],
    'ironbloom/test/wheel.test.mjs': [
        (
            "test('the lit socket is the socket the hand draws, board or blade', () => {",
            "test('the belt hands over the socket it was told to, even when it is the board', () => {\n"
            "  const { f } = jupiter();\n"
            "  // the hand was last on the board; the belt reaches the same socket it reached last\n"
            "  f.last_pick[0] = 3;\n"
            "  assert.equal(f.default_slot(0), 3, 'the board was skipped for steel');\n"
            "  // and a wheel pick of the board is a pick like any other\n"
            "  f.last_pick[0] = 0;\n"
            "  const aegis = f.shield_slot;\n"
            "  f.want_slot = aegis;\n"
            "  assert.ok(f.start_draw(0, aegis), 'the board was refused by the draw');\n"
            "});\n"
            "\n"
            "test('the lit socket is the socket the hand draws, board or blade', () => {",
        ),
    ],
}

for path, pairs in PAIRS.items():
    p = pathlib.Path(path)
    text = p.read_text(encoding='utf-8')
    for old, new in pairs:
        n = text.count(old)
        if n != 1:
            sys.exit('%s: expected 1 match, found %d: %r' % (path, n, old[:70]))
        text = text.replace(old, new)
    p.write_text(text, encoding='utf-8')
    print('patched', path)
