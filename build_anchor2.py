import pathlib, sys

ROOT = pathlib.Path('ib-verify/ironbloom')

def edit(path, pairs):
    p = ROOT / path
    t = p.read_text()
    for old, new in pairs:
        n = t.count(old)
        if n != 1:
            sys.exit('%s: %d matches for %r' % (path, n, old[:70]))
        t = t.replace(old, new)
    p.write_text(t)
    print('ok', path)

# --- anchor.js: drop the dead line in grab_point
edit('src/anchor.js', [(
"  const h = world_point(me, names[0]);           // replaced below with the hand itself\n",
"")])

# --- config: one weapon per point, no belt constant, no cycle key
edit('src/config.js', [
("    worn: ['hip', 'hip', 'back', 'back'],\n    start_armed: false,  // everybody opens sheathed; the draw is the first beat",
 "    worn: ['hip_r', 'hip_l', 'back', 'back_l'],\n    start_armed: false,  // everybody opens sheathed; the draw is the first beat"),
("    worn: ['hip', 'hip', 'hip', 'shoulder'],",
 "    worn: ['hip_r', 'hip_l', 'back_l', 'shoulder'],"),
("    worn: ['hip', 'hip', 'back', 'hip'],",
 "    worn: ['hip_r', 'hip_l', 'back', 'back_l'],"),
("    worn: ['hip', 'hip', 'back', 'back'],\n    start_armed: false,",
 "    worn: ['hip_r', 'hip_l', 'back', 'back_l'],\n    start_armed: false,"),
("""// The most hooks a belt will take. Jupiter steals: spolia go on the belt, one to
// a fight, and never past this.
export const MAX_BELT = 5;""",
"""// The most points a body will take a stolen weapon at. Jupiter steals: a spolium
// goes on the body, one to a fight, and never past this.
export const MAX_WORN = 5;"""),
("  next: 'Tab', sheathe: 'KeyG', off_draw: 'KeyF', strafe: 'KeyV',",
 "  sheathe: 'KeyG', off_draw: 'KeyF', strafe: 'KeyV',"),
])

# --- body.js
edit('src/body.js', [
("import { ANCHORS, anchor_of, reach_time } from './anchor.js';",
 "import { ANCHORS, anchor_of, reach_time, point_in_direction } from './anchor.js';"),
("    this.reach_yaw = 0;       // where the direction control is pointing the hand",
 "    this.reach_dir = { f: 0, r: 0 };   // where the direction control is pointing the hand"),
("    this.reach_yaw = clamp(a.yaw || 0, -1, 1);",
 "    this.reach_dir = { f: clamp(a.x || 0, -1, 1), r: clamp(a.yaw || 0, -1, 1) };"),
("""  // THE POINT THE HAND GOES TO. Not a list: the direction control says whether the
  // hand goes in front of the body or behind it, and with the stick centred it goes
  // to the nearest point it can actually take something from.
  reach_anchor(hand, dir = 0) {
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k));
    const names = [];
    for (const k of cand) {
      const name = this.anchor_of(k);
      if (!names.includes(name)) names.push(name);
    }
    if (!names.length) return null;
    if (dir > 0.25) return names.sort((x, y) => ANCHORS[y].f - ANCHORS[x].f)[0];
    if (dir < -0.25) return names.sort((x, y) => ANCHORS[x].f - ANCHORS[y].f)[0];
    return names.sort((x, y) => reach_time(hand, x) - reach_time(hand, y))[0];
  }
""",
"""  // THE POINT THE HAND GOES TO. Not a list: the direction control points the hand,
  // and the point nearest that direction is the one it reaches. Centred, it goes to
  // the nearest point it can take something from.
  reach_anchor(hand) {
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k));
    const names = [];
    for (const k of cand) {
      const name = this.anchor_of(k);
      if (!names.includes(name)) names.push(name);
    }
    return point_in_direction(hand, names, this.reach_dir || { f: 0, r: 0 });
  }
"""),
("""  default_slot(hand) {
    const name = this.reach_anchor(hand, this.reach_yaw || 0);
    if (!name) return -1;
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k) && this.anchor_of(k) === name);
    if (!cand.length) return -1;
    const last = this.last_pick[hand];
    return cand.includes(last) ? last : cand[0];
  }
""",
"""  default_slot(hand) {
    const name = this.reach_anchor(hand);
    if (!name) return -1;
    // one weapon to a point: the place IS the choice
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k) && this.anchor_of(k) === name);
    return cand.length ? cand[0] : -1;
  }
"""),
("""  // A WANTED SLOT IS NOT A CYCLE. `next` used to walk the belt even when the brain
  // had already named the slot it wanted, so the hand drew whatever came after the
  // want, found it unmet on arrival and cycled again: a body that never arrives,
  // standing at her own wall with an empty hand for a whole round. The want wins;
  // `next` is only for a hand that has no slot in mind.
  if (a.next) {
    if (this.want_slot >= 0 && this.want_slot !== this.hold[0].slot) this.start_draw(0, this.want_slot);
    else if (!this.draw_want(0)) this.draw_next(0);
  }
""",
"""  // NO CYCLE. There was a key that walked the weapons in order; it was a menu with
  // one button, and it is gone. A hand takes what is at the point it reaches.
"""),
("""  draw_next(hand = 0) {
    if (this.drawing) return false;
    const cand = this.draw_candidates(hand).filter((k) => !this.holstered(k));
    if (!cand.length) return false;
    const from = this.hold[hand].slot;
    const at = cand.indexOf(from);
    const idx = from < 0 || at < 0 ? cand[0] : cand[(at + 1) % cand.length];
    return this.start_draw(hand, idx);
  }

""", ""),
("    if (mine) { mine.spent = false; mine.joules = WEAPONS[id].joules; mine.on = 'belt'; return 'returned'; }\n    if (this.slots.length >= MAX_BELT) return null;",
 "    if (mine) { mine.spent = false; mine.joules = WEAPONS[id].joules; mine.on = 'worn'; return 'returned'; }\n    if (this.slots.length >= MAX_WORN) return null;"),
("    this.slots.push({ id, joules: w.joules, heat: 0, edge: w.edge ?? Infinity, spent: false, on: 'belt', stolen: true });",
 "    this.slots.push({ id, joules: w.joules, heat: 0, edge: w.edge ?? Infinity, spent: false, on: 'worn', stolen: true });"),
("import { BODY, WEAPONS, CUTS, WORLD, UNARMED, CAM, TRAITS, STORM, HANDS, THROW, MAX_BELT, CC, PYTHIAN, WING, RAM, BRAMBLE, ANODOS, GRAPPLE, ROLL, roll_line, seed_tier_of } from './config.js';",
 "import { BODY, WEAPONS, CUTS, WORLD, UNARMED, CAM, TRAITS, STORM, HANDS, THROW, MAX_WORN, CC, PYTHIAN, WING, RAM, BRAMBLE, ANODOS, GRAPPLE, ROLL, roll_line, seed_tier_of } from './config.js';"),
("  // THE DRAW THE HAND ASKED FOR. `next` cycles the belt, so a hand that wants\n  // the sickle reaches the torch when it wraps — which is how a scepter's answer\n  // became her torch, and how she fought the clinch with a light besides.\n",
 "  // THE DRAW THE POLICY ASKED FOR. A brain names the weapon it wants (a slot), and\n  // the hand reaches that point; a player has no such list, only the direction.\n"),
("    // Where the board sits in the belt. It is not a hand: it is drawn like\n    // anything else, it can be carried in either hand, and it can be put on the\n    // arm — which is how the hand comes off it and back onto a haft.\n",
 "    // Where the board sits in the loadout. It is not a hand: it is drawn like\n    // anything else, it can be carried in either hand, and it can be put on the\n    // arm — which is how the hand comes off it and back onto a haft.\n"),
])

# --- input.js: no cycle key at all
edit('src/input.js', [
("      // No cycle and no menu: the hand reaches a point on the body, and `yaw` is\n      // which way it reaches. `next` stays for a pad, which has its own stick.\n      next: false,\n",
 "      // No cycle and no menu: the hand reaches a point on the body, and the sticks\n      // point it at one.\n      next: false,\n"),
("    out.next = edge(KEYS.next);\n", ""),
])

# --- main.js: nothing to clear
edit('src/main.js', [
("      if (!first) { a.lh = false; a.rh = false; a.next = false; a.sheathe = false; a.off_draw = false; a.mirror = false; a.beads = false; a.crown = false; }",
 "      if (!first) { a.lh = false; a.rh = false; a.sheathe = false; a.off_draw = false; a.mirror = false; a.beads = false; a.crown = false; }"),
])

# --- match.js: the hand's point, and the width of the point it closes on
edit('src/match.js', [
("      const point = grab_point(f, other);\n      if (!other.ko && point.name && point.dist <= GRAPPLE.reach + 0.25) {",
 "      const point = grab_point(f, other, g.hand, f.reach_dir);\n      // the arm's reach plus the WIDTH of the point: a hip is a broad place to take\n      // hold of, a shoulder is a narrow one, and that width is what the hand has to\n      // find. This is the only place `grab` means anything, and it means this.\n      const width = point.name ? ANCHORS[point.name].grab : 0;\n      if (!other.ko && point.name && point.dist <= GRAPPLE.reach + 0.25 + width) {"),
("import { grab_point } from './anchor.js';",
 "import { ANCHORS, grab_point } from './anchor.js';"),
])

# --- ui.js: say which point the hand is reaching, and what the back hand took
edit('src/ui.js', [
("  ctx.fillText(a.drawing ? 'DRAWING…' : wd.label, pad, h - 34);",
 "  ctx.fillText(a.drawing ? `REACHING… ${ANCHORS[a.anchor_of(a.drawing.slot)].label}` : wd.label, pad, h - 34);"),
("import { PALETTE, WEAPONS, CLASSES, ANODOS } from './config.js';",
 "import { PALETTE, WEAPONS, CLASSES, ANODOS } from './config.js';\nimport { ANCHORS } from './anchor.js';"),
])
