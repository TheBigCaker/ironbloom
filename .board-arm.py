import pathlib
import sys

OLD = r'''      // THE BACK HAND ARMS STEEL, NEVER A BOARD. A hand press draws *and* queues the
      // cut that lands as the steel clears, so an off-draw of the aegis was a shield
      // swung as a draw-cut — one cut in five of Jupiter's, and the board rule counted
      // every one of them. A board is a line the front hand raises or the arm wears;
      // the back hand reaches for an edge.
      const off_steel = self.draw_candidates(1)
        .filter((k) => !(WEAPONS[self.slots[k].id] || {}).shield);'''

NEW = r'''      // THE BACK HAND ARMS STEEL, AND THE BOARD WHEN THERE IS NO STEEL LEFT. A hand
      // press draws *and* queues the cut that lands as the steel clears, so an
      // off-draw of the aegis was a shield swung as a draw-cut — one cut in five of
      // Jupiter's, and the board rule counted every one of them. So the back hand
      // reaches for an edge while any edge is unspent, and reaches for the board only
      // when the belt has nothing else in it. Refusing the board outright left
      // `off_first: 'aegis'` dead config and the biggest guard in the game (0.45) out
      // of the fight: twelve bot fights, 0 of 372 blows met by it, because only an
      // empty belt ever put the board in a hand.
      const off_reach = self.draw_candidates(1).filter((k) => !self.holstered(k));
      const off_steel = off_reach.filter((k) => !(WEAPONS[self.slots[k].id] || {}).shield);
      const off_try = off_steel.length ? off_steel : off_reach;'''

OLD_TAIL = "else if (self.hand_slot >= 0 && arm_free && off_steel.length) this.key('off_draw', 0.05);"
NEW_TAIL = "else if (self.hand_slot >= 0 && arm_free && off_try.length) this.key('off_draw', 0.05);"

p = pathlib.Path('ironbloom/src/brain.js')
text = p.read_text(encoding='utf-8')
for old, new in ((OLD, NEW), (OLD_TAIL, NEW_TAIL)):
    n = text.count(old)
    if n != 1:
        sys.exit('expected 1 match, found %d: %r' % (n, old[:60]))
    text = text.replace(old, new)
p.write_text(text, encoding='utf-8')
print('patched brain.js')
