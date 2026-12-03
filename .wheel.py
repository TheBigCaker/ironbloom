import pathlib
import sys

PAIRS = {
    'ironbloom/src/config.js': [(
        "  next: 'Tab', sheathe: 'KeyG', off_draw: 'KeyF', strafe: 'KeyV',",
        "  next: 'Tab', sheathe: 'KeyG', off_draw: 'KeyF', strafe: 'KeyV',\n"
        "  // the belt wheel: hold it and the belt stands up as a ring of sockets, let it go\n"
        "  // and the hand reaches the lit one. `next` stays for the pad, which has no wheel.\n"
        "  wheel: 'Tab',",
    )],
    'ironbloom/src/input.js': [(
        "      next: edge(KEYS.next),",
        "      // THE BELT WHEEL. Tab is not a drum any more: held, it stands the belt up as a\n"
        "      // ring of sockets, and the hand reaches the lit one when it is let go. The pad\n"
        "      // keeps `next`, because a stick has no ring to hold.\n"
        "      next: false,\n"
        "      wheel: this.has(KEYS.wheel),\n"
        "      wheel_step: (this.hit(KEYS.yaw_r) ? 1 : 0) - (this.hit(KEYS.yaw_l) ? 1 : 0),",
    )],
    'ironbloom/src/main.js': [
        (
            "import * as UI from './ui.js';",
            "import * as UI from './ui.js';\nimport { wheel_default, wheel_turn } from './wheel.js';",
        ),
        (
            "function step() {\n  if (sim_paused) { last = performance.now(); return; }\n  if (scene === 'fight' && match) {\n    const held = input.axes();",
            "// THE BELT WHEEL. Hold the key and the belt comes up as a ring of sockets; steer to\n"
            "// light one, let go, and the hand goes to it. The pick is a socket number, so the\n"
            "// aegis is lit and drawn exactly like the hammer: `want_slot` is the body's own \"reach\n"
            "// for this sheath\" state, and the body draws it as soon as the hands are idle.\n"
            "const wheel = { open: false, pick: -1 };\n"
            "function wheel_input(a) {\n"
            "  const f = match && match.a;\n"
            "  if (!f) return;\n"
            "  if (!a.wheel) {\n"
            "    if (wheel.open) {\n"
            "      if (wheel.pick >= 0 && wheel.pick !== f.hand_slot) f.want_slot = wheel.pick;\n"
            "      wheel.open = false;\n"
            "      wheel.pick = -1;\n"
            "    }\n"
            "    return;\n"
            "  }\n"
            "  if (!wheel.open) {\n"
            "    wheel.open = true;\n"
            "    wheel.pick = wheel_default(f);\n"
            "  }\n"
            "  if (a.wheel_step) wheel.pick = wheel_turn(f, wheel.pick, a.wheel_step);\n"
            "}\n"
            "\n"
            "function step() {\n  if (sim_paused) { last = performance.now(); return; }\n  if (scene === 'fight' && match) {\n    const held = input.axes();\n    wheel_input(held);",
        ),
        (
            "      UI.draw_hud(ctx, view, match, { help: input.help });",
            "      UI.draw_hud(ctx, view, match, { help: input.help, wheel: wheel.open ? { pick: wheel.pick } : null });",
        ),
    ],
    'ironbloom/src/ui.js': [
        (
            "import { PALETTE, WEAPONS, CLASSES, ANODOS } from './config.js';",
            "import { PALETTE, WEAPONS, CLASSES, ANODOS } from './config.js';\nimport { WHEEL, wheel_angle, wheel_sockets } from './wheel.js';",
        ),
        (
            "  draw_belt(ctx, a, pad, h - 126, false, false);\n  draw_belt(ctx, b, w - pad, h - 126, true, true);",
            "  draw_belt(ctx, a, pad, h - 126, false, false);\n  draw_belt(ctx, b, w - pad, h - 126, true, true);\n  if (ui.wheel) draw_wheel(ctx, a, pad, h - 126, ui.wheel.pick);",
        ),
        (
            "export function draw_belt(ctx, f, x, y, right, compact) {",
            "// THE BELT AS A RING. Hold the wheel key and the sockets come up on an arc above the\n"
            "// belt, the one the hand would have taken lit first. Every socket the belt still has\n"
            "// is on the ring — the board is a socket like the hammer, and it is drawn like one.\n"
            "function draw_wheel(ctx, f, x, y, pick) {\n"
            "  const sockets = wheel_sockets(f);\n"
            "  if (!sockets.length) return;\n"
            "  // the ring sits ABOVE the belt it belongs to: the belt row stays readable under it,\n"
            "  // and the sockets have room for a label, a charge bar and the light\n"
            "  const cx = x + 172;\n"
            "  const cy = y - 176;\n"
            "  const disc = WHEEL.radius + 30;\n"
            "  ctx.save();\n"
            "  ctx.fillStyle = 'rgba(4,6,9,0.78)';\n"
            "  ctx.beginPath();\n"
            "  ctx.arc(cx, cy, disc, 0, Math.PI * 2);\n"
            "  ctx.fill();\n"
            "  ctx.strokeStyle = 'rgba(255,255,255,0.10)';\n"
            "  ctx.lineWidth = 1;\n"
            "  ctx.beginPath();\n"
            "  ctx.arc(cx, cy, disc, 0, Math.PI * 2);\n"
            "  ctx.stroke();\n"
            "  sockets.forEach((slot, k) => {\n"
            "    const ang = wheel_angle(k, sockets.length);\n"
            "    const sx = cx + Math.sin(ang) * WHEEL.radius;\n"
            "    const sy = cy - Math.cos(ang) * WHEEL.radius;\n"
            "    const lit = slot === pick;\n"
            "    const wd = WEAPONS[f.slots[slot].id];\n"
            "    const bw = 74;\n"
            "    const bh = 30;\n"
            "    ctx.fillStyle = lit ? 'rgba(255,255,255,0.16)' : 'rgba(255,255,255,0.05)';\n"
            "    ctx.fillRect(sx - bw / 2, sy - bh / 2, bw, bh);\n"
            "    ctx.strokeStyle = lit ? f.cls.accent : 'rgba(255,255,255,0.14)';\n"
            "    ctx.lineWidth = lit ? 2 : 1;\n"
            "    ctx.strokeRect(sx - bw / 2 + 0.5, sy - bh / 2 + 0.5, bw - 1, bh - 1);\n"
            "    ctx.fillStyle = lit ? PALETTE.ink : PALETTE.ink_dim;\n"
            "    ctx.font = `700 10px ${FONT}`;\n"
            "    ctx.textAlign = 'center';\n"
            "    ctx.fillText(wd.label, sx, sy + 3);\n"
            "    bar(ctx, sx - bw / 2 + 6, sy + bh / 2 - 6, bw - 12, 3, f.slots[slot].joules / wd.joules,\n"
            "      lit ? f.cls.accent : '#5c6675', 'rgba(255,255,255,0.06)');\n"
            "  });\n"
            "  ctx.textAlign = 'center';\n"
            "  ctx.fillStyle = PALETTE.ink_dim;\n"
            "  ctx.font = `500 10px ${FONT}`;\n"
            "  ctx.fillText('LET GO TO DRAW', cx, cy + disc - 16);\n"
            "  ctx.textAlign = 'left';\n"
            "  ctx.restore();\n"
            "}\n"
            "\n"
            "export function draw_belt(ctx, f, x, y, right, compact) {",
        ),
    ],
    'ironbloom/docs/CONTROLS.md': [
        (
            "- `ui.js draw_wheel` — the overlay that lists a hand's sheaths on an arc. It is a\n  menu wearing a stick's clothes, and it is deleted, not resized.",
            "- `ui.js draw_wheel` — *the first deletion was wrong.* The belt is a ring of sockets\n"
            "  and a hand has to be able to name one; without the ring the belt becomes a drum that\n"
            "  only cycles, and a socket at the end of the drum (Jupiter's board) is a socket no\n"
            "  hand ever reaches. The ring is back (`src/wheel.js`, `ui.js draw_wheel`): hold the\n"
            "  wheel key, steer, let go. What is still deleted is the idea that the ring is a\n"
            "  *list* — it shows the sockets this body can reach right now, nothing else.",
        ),
        (
            "- **`src/ui.js`** — the draw wheel overlay is **gone**: the two draws, the function\n  that drew them and the help line that named them are deleted, so the HUD has no\n  menu on it at all. The overlay was the only thing the scheme needed deleted from\n  the screen, and nothing replaced it.",
            "- **`src/wheel.js`** — the belt as a ring: `wheel_sockets` (what this body can still\n"
            "  reach), `wheel_default` (the socket the hand would take anyway, so opening and\n"
            "  closing the ring changes nothing), `wheel_turn` (one socket round, wrapping) and\n"
            "  `wheel_angle` (where a socket sits on the arc). Nothing here knows what a shield is:\n"
            "  the aegis is a socket like the hammer.\n"
            "- **`src/ui.js`** — `draw_wheel`: hold the wheel key and the belt stands up as a ring\n"
            "  of sockets above it, the default one lit, the label under each, and the charge bar\n"
            "  in it. Let go and the hand reaches the lit socket (`want_slot`, the body's own\n"
            "  \"reach for this sheath\"), so the draw itself is unchanged.",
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
