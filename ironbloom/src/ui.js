// The interface: everything drawn on the 2D overlay, in the bundled font.
// No world drawing happens here — that is three.js now.

import { PALETTE, WEAPONS, CLASSES, ANODOS } from './config.js';

const FONT = '"IBM Plex Mono", ui-monospace, monospace';

export function draw_hud(ctx, view, match, ui = {}) {
  const { w, h } = view;
  const [a, b] = match.fighters;
  const pad = 26;

  ctx.textAlign = 'center';
  ctx.fillStyle = match.timer < 8 ? PALETTE.warn : PALETTE.ink;
  ctx.font = `700 34px ${FONT}`;
  ctx.fillText(Math.ceil(match.timer).toString(), w / 2, 46);
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `600 11px ${FONT}`;
  ctx.fillText(`ROUND ${match.round}`, w / 2, 64);
  if (a.grapple || b.grapple || a.grappled_by || b.grappled_by) draw_grapple(ctx, w, a, b);

  ctx.textAlign = 'left';
  ctx.fillStyle = a.cls.accent;
  ctx.font = `700 17px ${FONT}`;
  ctx.fillText(a.cls.name, pad, 32);
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 11px ${FONT}`;
  ctx.fillText(a.cls.epithet, pad, 50);
  pips(ctx, pad + 6, 68, match.wins[0], match.rounds_to_win, a.cls.accent);

  ctx.textAlign = 'right';
  ctx.fillStyle = b.cls.accent;
  ctx.font = `700 17px ${FONT}`;
  ctx.fillText(b.cls.name, w - pad, 32);
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 11px ${FONT}`;
  ctx.fillText(b.cls.epithet, w - pad, 50);
  pips(ctx, w - pad - 6, 68, match.wins[1], match.rounds_to_win, b.cls.accent, -1);
  ctx.textAlign = 'left';

  bar(ctx, pad, h - 150, 300, 4, a.hp / 100, '#d8452f', 'rgba(255,255,255,0.07)');
  bar(ctx, w - pad - 300, h - 150, 300, 4, b.hp / 100, '#d8452f', 'rgba(255,255,255,0.07)');
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 10px ${FONT}`;
  ctx.fillText('INTEGRITY', pad, h - 158);
  ctx.textAlign = 'right';
  ctx.fillText('INTEGRITY', w - pad, h - 158);
  ctx.textAlign = 'left';

  draw_belt(ctx, a, pad, h - 126, false, false);
  draw_belt(ctx, b, w - pad, h - 126, true, true);

  const wd = a.weapon;
  ctx.fillStyle = PALETTE.ink;
  ctx.font = `700 16px ${FONT}`;
  ctx.fillText(a.drawing ? 'DRAWING…' : wd.label, pad, h - 34);
  ctx.font = `500 11px ${FONT}`;
  ctx.fillStyle = PALETTE.ink_dim;
  if (a.slot) ctx.fillText(`${Math.round(a.slot.joules)} / ${wd.joules} J`, pad + 152, h - 34);

  let hint = '';
  if (wd.nova) hint = a.nova_ready ? 'NOVA — LOCK BOTH ELBOWS' : `NOVA ${Math.round((a.slot ? a.slot.joules : 0) / wd.nova.cost * 100)}%`;
  else if (wd.type === 'bow') hint = 'HOLD A HAND TO BEND · RELEASE TO LOOSE';
  else if (wd.type === 'throw') hint = 'ONE THROW';
  // what the hands are actually doing with it: this is the physics, on screen
  if (a.slot && wd.two_hand) {
    const g = a.grip_of(a.hand_slot);
    const tax = a.off_tax(a.hand_slot);
    const bits = [g.hands === 2 ? (g.strap ? 'TWO HANDS · BOARD ON ARM' : 'TWO HANDS') : `ONE HAND ${Math.round(g.power * 100)}%`];
    if (tax > 0) bits.push(`OFF HAND −${Math.round(tax * 100)}%`);
    hint = hint ? `${bits.join(' · ')} · ${hint}` : bits.join(' · ');
  }
  // THE WHEEL IS ON EVERY BODY. It is not a menu that appears after the press: it is
  // the hand's own aim, drawn while that hand is empty or travelling, for both
  // fighters. The direction control turns it; the marked sheath is the one a press
  // would take.
  if (a.drawing || a.hand_slot < 0) draw_wheel(ctx, a, pad + 268, h - 82, false);
  if (b.drawing || b.hand_slot < 0) draw_wheel(ctx, b, w - pad, h - 82, true);
  if (hint) {
    ctx.fillStyle = wd.nova && a.nova_ready ? PALETTE.good : PALETTE.ink_dim;
    ctx.fillText(hint, pad + 268, h - 34);
  }

  // the aura is a stance, so it is always readable; the regalia are one use each
  const aura = AURA[a.aura];
  if (aura) {
    ctx.fillStyle = aura[1];
    ctx.font = `700 11px ${FONT}`;
    // her aura is the year, so the label names the seed that is open
    const seed = a.aura === 'anodos' ? ANODOS.seeds[a.seed_tier - 1] : null;
    ctx.fillText(seed ? `${aura[0]} · ${seed.toUpperCase()}` : aura[0], pad, h - 206);
  }
  regalia(ctx, a, pad + (aura ? 92 : 0), h - 216);

  if (a.reversal > 0) {
    ctx.fillStyle = PALETTE.good;
    ctx.font = `700 12px ${FONT}`;
    ctx.fillText('REVERSAL', pad, h - 172);
  }
  if (a.cammed > 0.15) {
    ctx.fillStyle = PALETTE.warn;
    ctx.font = `700 12px ${FONT}`;
    ctx.fillText('CAMS', pad, h - 172);
  }

  if (ui.help) draw_help(ctx, w, h);
}

// THE DRAW WHEEL. The belt a hand can reach is laid out along the direction
// control: the hand is already travelling, and the marked sheath is where it will
// arrive. It is drawn while the hand is empty (this is the aim a press would take)
// and while it is in the air (this is the aim it is taking), for every body.
function draw_wheel(ctx, f, x, y, right = false) {
  const hand = f.drawing ? f.drawing.hand : 0;
  const cand = f.draw_candidates(hand);
  if (!cand.length) return;
  const cw = 54, gap = 4;
  const total = cand.length * (cw + gap) - gap;
  const x0 = right ? x - total : x;
  const aimed = f.drawing ? f.drawing.slot
    : (f.want_slot >= 0 && cand.includes(f.want_slot) ? f.want_slot
      : f.wheel_pick(hand, f.wheel_yaw || 0));
  // a plate under it: the wheel is an overlay, and it sits over the floor
  ctx.fillStyle = 'rgba(6,8,11,0.78)';
  ctx.fillRect(x0 - 8, y - 6, total + 16, 30);
  ctx.font = `600 8px ${FONT}`;
  ctx.textAlign = 'left';
  cand.forEach((k, i) => {
    const bx = x0 + i * (cw + gap);
    const on = k === aimed;
    ctx.fillStyle = on ? 'rgba(255,255,255,0.18)' : 'rgba(255,255,255,0.04)';
    ctx.fillRect(bx, y, cw, 15);
    ctx.strokeStyle = on ? f.cls.accent : 'rgba(255,255,255,0.14)';
    ctx.lineWidth = on ? 2 : 1;
    ctx.strokeRect(bx + 0.5, y + 0.5, cw - 1, 14);
    ctx.fillStyle = on ? PALETTE.ink : 'rgba(255,255,255,0.4)';
    ctx.fillText(WEAPONS[f.slots[k].id].label, bx + 4, y + 10.5);
    if (on) {
      // the aim marker: the sheath this hand is pointed at right now
      ctx.beginPath();
      ctx.moveTo(bx + cw / 2 - 4, y - 5);
      ctx.lineTo(bx + cw / 2 + 4, y - 5);
      ctx.lineTo(bx + cw / 2, y - 1);
      ctx.closePath();
      ctx.fillStyle = f.cls.accent;
      ctx.fill();
    }
  });
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `600 8px ${FONT}`;
  const label = f.drawing ? (f.drawing.hand === 1 ? 'BACK HAND' : 'FRONT HAND') : 'AIM';
  if (right) {
    ctx.textAlign = 'right';
    ctx.fillText(label, x0 - 12, y + 11);
    ctx.textAlign = 'left';
  } else ctx.fillText(label, x0 + total + 8, y + 11);
  if (f.drawing) {
    bar(ctx, x0, y + 17, total, 2, f.drawing.t / f.drawing.total, PALETTE.warn);
  }
}

// THE GRAPPLE. Two bodies with their hands on each other are one line being
// pushed from both ends: the bar is the share of the hold each body owns, and the
// side that fills it throws the other.
function draw_grapple(ctx, w, a, b) {
  const score = (f) => (f.grapple || f.grappled_by) ? f.grapple_score() : 0;
  const sa = score(a), sb = score(b);
  const share = sa + sb > 0 ? sa / (sa + sb) : 0.5;
  const bw = 240, x = w / 2 - bw / 2, y = 90;
  ctx.fillStyle = 'rgba(6,8,11,0.78)';
  ctx.fillRect(x - 8, y - 6, bw + 16, 32);
  ctx.fillStyle = 'rgba(255,255,255,0.10)';
  ctx.fillRect(x, y, bw, 6);
  ctx.fillStyle = a.cls.accent;
  ctx.fillRect(x, y, bw * share, 6);
  ctx.fillStyle = b.cls.accent;
  ctx.fillRect(x + bw * share, y, bw * (1 - share), 6);
  ctx.fillStyle = PALETTE.ink;
  ctx.font = `700 9px ${FONT}`;
  ctx.textAlign = 'center';
  ctx.fillText('GRAPPLE — PUSH IN, OR BREAK THE HOLD', w / 2, y + 20);
  ctx.textAlign = 'left';
}

// the regalia: two small boxes that go dark when they are spent
const REGALIA = { yata: 'MIRROR', magatama: 'BEADS', eagle: 'EAGLE', silex: 'FLINT', laurel: 'LAUREL', delphi: 'DELPHI', pomegranate: 'SEED', crown: 'CROWN' };
// the aura names its state, and every one of them has its own colour
const AURA = {
  storm: ['STORM', '#9fd8ff'], mist: ['SAKE-MIST', '#b9a6c8'],
  spark: ['SPARK', '#ffe08a'], pythian: ['PYTHIAN', '#ffb35c'],
  anodos: ['ANODOS', '#b98bff'],
};
function regalia(ctx, f, x, y) {
  const list = Object.values(f.trinkets || {});
  list.forEach((t, i) => {
    const on = !t.spent;
    const bx = x + i * 42;
    ctx.fillStyle = on ? 'rgba(255,255,255,0.10)' : 'rgba(255,255,255,0.03)';
    ctx.fillRect(bx, y, 38, 15);
    ctx.strokeStyle = on ? f.cls.accent : 'rgba(255,255,255,0.14)';
    ctx.lineWidth = 1;
    ctx.strokeRect(bx + 0.5, y + 0.5, 37, 14);
    ctx.fillStyle = on ? PALETTE.ink : 'rgba(255,255,255,0.28)';
    ctx.font = `600 8px ${FONT}`;
    ctx.fillText(REGALIA[t.id] || String(t.id).toUpperCase(), bx + 5, y + 10);
  });
}

function pips(ctx, x, y, won, total, color, dir = 1) {
  for (let i = 0; i < total; i++) {
    ctx.beginPath();
    ctx.arc(x + dir * i * 16, y, 5, 0, Math.PI * 2);
    ctx.fillStyle = i < won ? color : 'rgba(255,255,255,0.16)';
    ctx.fill();
  }
}

function bar(ctx, x, y, w, h, fill, color, back = 'rgba(255,255,255,0.08)') {
  ctx.fillStyle = back;
  ctx.fillRect(x, y, w, h);
  ctx.fillStyle = color;
  ctx.fillRect(x, y, w * Math.max(0, Math.min(1, fill)), h);
}

export function draw_belt(ctx, f, x, y, right, compact) {
  const slot_w = compact ? 78 : 96;
  const slot_h = compact ? 24 : 40;
  const gap = 7;
  f.slots.forEach((slot, i) => {
    const wd = WEAPONS[slot.id];
    const bx = right ? x - (i + 1) * (slot_w + gap) : x + i * (slot_w + gap);
    // a slot is "out" if either hand is on it: a grip counts, because the hand
    // that is on the haft is on that weapon
    const held = !!f.hold && f.hold.some((h) => h.slot === i && (h.state === 'held' || h.state === 'grip'));
    const out = held;
    const dragging = f.drawing && f.drawing.slot === i;

    ctx.fillStyle = out ? 'rgba(255,255,255,0.10)' : 'rgba(255,255,255,0.04)';
    ctx.fillRect(bx, y, slot_w, slot_h);
    ctx.strokeStyle = slot.spent ? 'rgba(255,90,77,0.5)' : out ? f.cls.accent : dragging ? PALETTE.warn : 'rgba(255,255,255,0.12)';
    ctx.lineWidth = out || dragging ? 2 : 1;
    ctx.strokeRect(bx + 0.5, y + 0.5, slot_w - 1, slot_h - 1);

    ctx.fillStyle = slot.spent ? PALETTE.warn : out ? PALETTE.ink : PALETTE.ink_dim;
    ctx.font = `600 ${compact ? 9 : 11}px ${FONT}`;
    ctx.fillText(slot.spent ? 'SPENT' : wd.label, bx + 6, y + 15);
    if (!compact && f.hold) {
      // M is the front hand and O the back one: the game's own words for them.
      // A '+' means that hand is on the haft, not on a weapon of its own.
      const tag = f.hold[0].slot === i ? 'M' : f.hold[1].slot === i ? (f.hold[1].state === 'grip' ? '+' : 'O') : '';
      if (tag) {
        ctx.fillStyle = f.cls.accent;
        ctx.font = `700 9px ${FONT}`;
        ctx.fillText(tag, bx + slot_w - 11, y + 15);
      }
    }

    if (!compact) {
      bar(ctx, bx + 6, y + 22, slot_w - 12, 5, slot.joules / wd.joules,
        slot.joules >= wd.cut ? (out ? f.cls.accent : '#7f8a99') : PALETTE.warn);
      if (slot.edge !== Infinity) {
        ctx.fillStyle = slot.edge > 0 ? '#9fd8ff' : PALETTE.warn;
        for (let e = 0; e < slot.edge; e++) ctx.fillRect(bx + 6 + e * 6, y + 32, 4, 3);
      }
      if (dragging) bar(ctx, bx, y + slot_h, slot_w, 3, f.drawing.t / f.drawing.total, PALETTE.warn, 'rgba(255,255,255,0.06)');
    } else {
      bar(ctx, bx + 6, y + 18, slot_w - 12, 3, slot.joules / wd.joules, out ? f.cls.accent : '#5c6675');
    }
  });
}

// ---- a front-view mech sigil, drawn in line art -------------------------
// The art's own bounds, in its size units (it is drawn 100 wide): the horns and
// the antlers reach up to -64, the sabatons down to +76. A caller that has a band
// to fill hands over a size that is exactly that band, instead of assuming the
// figure is symmetric about its centre and watching the legs run into the belt.
const SIGIL_TOP = -64;
const SIGIL_BOT = 76;
function mech_sigil(ctx, cx, cy, size, accent, decor) {
  const u = size / 100;
  ctx.save();
  ctx.translate(cx, cy);
  ctx.lineWidth = Math.max(1.2, u * 1.6);
  ctx.strokeStyle = accent;
  ctx.fillStyle = 'rgba(255,255,255,0.05)';
  ctx.lineJoin = 'round';

  const poly = (pts) => {
    ctx.beginPath();
    pts.forEach(([x, y], i) => (i ? ctx.lineTo(x * u, y * u) : ctx.moveTo(x * u, y * u)));
    ctx.closePath();
    ctx.fill();
    ctx.stroke();
  };
  const line = (pts) => {
    ctx.beginPath();
    pts.forEach(([x, y], i) => (i ? ctx.lineTo(x * u, y * u) : ctx.moveTo(x * u, y * u)));
    ctx.stroke();
  };

  // head + fin
  poly([[-7, -50], [7, -50], [8, -40], [-8, -40]]);
  line([[-16, -54], [-7, -47]]);
  line([[16, -54], [7, -47]]);
  if (decor === 'halo') line([[-14, -58], [14, -58]]);
  if (decor === 'horns') { line([[-6, -50], [-9, -62]]); line([[6, -50], [9, -62]]); }
  if (decor === 'antlers') { line([[-6, -50], [-13, -60], [-15, -52]]); line([[6, -50], [13, -60], [15, -52]]); }

  // shoulders + torso
  poly([[-27, -38], [-13, -38], [-11, -22], [-15, -6], [-9, -2], [9, -2], [15, -6], [11, -22], [13, -38], [27, -38], [24, -26], [18, -20], [16, 8], [-16, 8], [-18, -20], [-24, -26]]);
  // chest vents
  line([[-10, -30], [-10, -18]]);
  line([[10, -30], [10, -18]]);

  // skirt
  poly([[-17, 8], [17, 8], [14, 22], [-14, 22]]);

  // arms
  line([[-24, -34], [-31, -18], [-30, -4]]);
  line([[24, -34], [31, -18], [30, -4]]);
  poly([[-34, -6], [-26, -6], [-25, 3], [-35, 3]]);
  poly([[26, -6], [34, -6], [35, 3], [25, 3]]);

  // legs
  poly([[-14, 22], [-2, 22], [-3, 44], [-4, 66], [-14, 66], [-13, 44]]);
  poly([[2, 22], [14, 22], [13, 44], [14, 66], [4, 66], [3, 44]]);
  poly([[-16, 66], [-2, 66], [-1, 74], [-18, 74]]);
  poly([[2, 66], [16, 66], [18, 74], [1, 74]]);

  ctx.restore();
}

export function draw_select(ctx, view, pick, pointer = null) {
  const { w, h } = view;
  ctx.fillStyle = '#07090c';
  ctx.fillRect(0, 0, w, h);

  ctx.textAlign = 'center';
  ctx.fillStyle = PALETTE.ink;
  ctx.font = `700 38px ${FONT}`;
  ctx.fillText('IRONBLOOM', w / 2, 62);
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 12px ${FONT}`;
  ctx.fillText('FOUR TITAN CHASSIS · ONE ARENA · NO BLOCK', w / 2, 86);

  const n = CLASSES.length;
  const gap = 18;
  const margin = 64;
  const cardW = Math.min(286, (w - margin * 2 - (n - 1) * gap) / n);
  const totalW = n * cardW + (n - 1) * gap;
  const x0 = (w - totalW) / 2;
  const top = 116;
  const bottom = h - 92;
  const cardH = bottom - top;

  const cards = [];

  CLASSES.forEach((cls, i) => {
    const x = x0 + i * (cardW + gap);
    const on = i === pick;
    const r = { x, y: top, w: cardW, h: cardH, i };
    cards.push(r);

    ctx.fillStyle = on ? 'rgba(255,255,255,0.075)' : 'rgba(255,255,255,0.022)';
    ctx.fillRect(x, top, cardW, cardH);
    ctx.strokeStyle = on ? cls.accent : 'rgba(255,255,255,0.12)';
    ctx.lineWidth = on ? 2 : 1;
    ctx.strokeRect(x + 0.5, top + 0.5, cardW - 1, cardH - 1);
    if (on) {
      ctx.fillStyle = cls.accent;
      ctx.fillRect(x, top, 3, cardH);
    }

    ctx.textAlign = 'left';
    ctx.fillStyle = on ? cls.accent : PALETTE.ink_dim;
    ctx.font = `700 12px ${FONT}`;
    ctx.fillText(`0${i + 1}`, x + 16, top + 26);

    ctx.fillStyle = PALETTE.ink;
    ctx.font = `700 22px ${FONT}`;
    ctx.fillText(cls.name, x + 16, top + 54);
    ctx.fillStyle = cls.accent;
    ctx.font = `500 11px ${FONT}`;
    ctx.fillText(cls.epithet, x + 16, top + 72);
    ctx.fillStyle = PALETTE.ink_dim;
    ctx.font = `500 10px ${FONT}`;
    ctx.fillText(cls.origin, x + 16, top + 87);

    rule(ctx, x + 16, top + 98, cardW - 32);

    // the sigil scales with the card so a short window never pushes the weapon
    // list into the ability block. A four-weapon belt needs the room back.
    const many = cls.loadout.length > 3;
    const sig_h = Math.max(56, Math.min(many ? 96 : 118, cardH * (many ? 0.19 : 0.26)));
    const sig_top = top + 104;
    // the art fills the band it is given: its top edge is put on the band's top
    // edge, so the bottom of the band is the bottom of the figure.
    const sig_size = (sig_h * 100) / (SIGIL_BOT - SIGIL_TOP);
    mech_sigil(ctx, x + cardW / 2, sig_top - (SIGIL_TOP * sig_size) / 100, sig_size,
      cls.accent, cls.decor);

    const wy = sig_top + sig_h + (many ? 12 : 20);
    const row_h = many ? 14 : 18;
    const room = cardW - 32;
    cls.loadout.forEach((id, k) => {
      const wd = WEAPONS[id];
      const tag = wd.type === 'bow' ? 'bow' : wd.type === 'throw' ? '1 throw' : wd.kind;
      const ly = wy + k * row_h;
      ctx.font = `500 10px ${FONT}`;
      const tag_w = ctx.measureText(tag).width;
      ctx.font = `600 11px ${FONT}`;
      ctx.fillStyle = PALETTE.ink;
      // the name is the information; the tag is the gloss. A narrow card drops the
      // gloss and keeps the name whole, and only a name that is too wide by itself
      // is cut — a card this narrow is a real case, four of them in one row.
      if (ctx.measureText(wd.label).width + tag_w + 14 <= room) {
        ctx.fillText(wd.label, x + 16, ly);
        ctx.fillStyle = PALETTE.ink_dim;
        ctx.font = `500 10px ${FONT}`;
        ctx.fillText(tag, x + cardW - 16 - tag_w, ly);
      } else {
        ctx.fillText(cut(ctx, wd.label, room), x + 16, ly);
      }
    });

    // The ability hangs off the bottom of the card and grows upward. It used to
    // be drawn downward from a fixed line, so the long rules (Reap runs to nine
    // lines on a narrow card) walked out of the card and over the footer. The
    // lines are measured first, and if even the space above the belt is not
    // enough the block is cut where it has to be, with a mark that says so.
    const ax = x + 16;
    const lines = wrap_lines(ctx, cls.ability.text, room, `500 10px ${FONT}`);
    const list_bottom = wy + (cls.loadout.length - 1) * row_h;
    const last = top + cardH - 16;
    const fit = Math.max(1, Math.floor((last - list_bottom - 42) / 13) + 1);
    if (lines.length > fit) {
      lines.length = fit;
      lines[fit - 1] = cut(ctx, `${lines[fit - 1]} …`, room);
    }
    const ab = last - (lines.length - 1) * 13 - 8;
    rule(ctx, ax, ab - 28, cardW - 32);
    ctx.fillStyle = cls.accent;
    ctx.font = `700 11px ${FONT}`;
    ctx.fillText(cls.ability.label, ax, ab - 10);
    ctx.fillStyle = PALETTE.ink_dim;
    ctx.font = `500 10px ${FONT}`;
    lines.forEach((line, k) => ctx.fillText(line, ax, ab + 8 + k * 13));

    // what is left between the belt and the ability: the hover label goes here
    cards[i].gap_top = list_bottom + 24;
    cards[i].gap_bottom = ab - 32;
  });

  // hover affordance
  const hovered = pointer && pointer.x >= 0 ? cards.find((r) => hit(r, pointer)) : null;
  if (hovered) {
    const cls = CLASSES[hovered.i];
    const label = 'CLICK TO LAUNCH';
    ctx.textAlign = 'center';
    ctx.font = `700 10px ${FONT}`;
    const lw = ctx.measureText(label).width + 20;
    // the label goes in the empty middle of the card: clear of the belt above it
    // and clear of the ability block below, both of which are measured now
    const ly = Math.max(hovered.gap_top + 12,
      Math.min(hovered.gap_bottom - 4, (hovered.gap_top + hovered.gap_bottom) / 2));
    ctx.fillStyle = 'rgba(7,9,12,0.9)';
    ctx.fillRect(hovered.x + hovered.w / 2 - lw / 2, ly - 12, lw, 20);
    ctx.strokeStyle = cls.accent;
    ctx.lineWidth = 1;
    ctx.strokeRect(hovered.x + hovered.w / 2 - lw / 2 + 0.5, ly - 11.5, lw - 1, 19);
    ctx.fillStyle = cls.accent;
    ctx.fillText(label, hovered.x + hovered.w / 2, ly + 2);
  }

  ctx.textAlign = 'center';
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 12px ${FONT}`;
  ctx.fillText('click a chassis · or 1 – 4 then ENTER', w / 2, h - 40);
  ctx.textAlign = 'left';

  return { cards, launch: null };
}

function hit(r, p) {
  return p.x >= r.x && p.x <= r.x + r.w && p.y >= r.y && p.y <= r.y + r.h;
}

function rule(ctx, x, y, w) {
  ctx.strokeStyle = 'rgba(255,255,255,0.09)';
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(x, y + 0.5);
  ctx.lineTo(x + w, y + 0.5);
  ctx.stroke();
}

export function draw_bracket(ctx, view, tour) {
  const { w, h } = view;
  const st = tour.stage;
  ctx.fillStyle = '#07090c';
  ctx.fillRect(0, 0, w, h);

  ctx.textAlign = 'center';
  ctx.fillStyle = st.accent;
  ctx.font = `600 12px ${FONT}`;
  ctx.fillText(st.name, w / 2, 42);
  ctx.fillStyle = PALETTE.ink;
  ctx.font = `700 36px ${FONT}`;
  ctx.fillText(tour.round_name, w / 2, 84);
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 12px ${FONT}`;
  ctx.fillText('best of three · no block · the line that survives owns the air', w / 2, 106);

  const colW = Math.min(400, (w - 160) / 2 - 30);
  const x0 = w / 2 - colW - 26;
  const rowH = 74;
  const gap = 14;
  const top = Math.max(140, (h - (rowH * 2 + gap + 210)) / 2 + 40);

  const cards = [];
  tour.alive.forEach((ci, i) => {
    const cls = CLASSES[ci];
    const side = i % 2;
    const pair = Math.floor(i / 2);
    const x = side === 0 ? x0 : x0 + colW + 52;
    const y = top + pair * (rowH + gap);
    const is_player = ci === tour.player;
    const is_foe = i === 1;
    cards.push({ x, y, w: colW, h: rowH, i });

    ctx.fillStyle = is_player ? 'rgba(255,255,255,0.08)' : 'rgba(255,255,255,0.025)';
    ctx.fillRect(x, y, colW, rowH);
    ctx.strokeStyle = is_foe ? cls.accent : is_player ? PALETTE.ink : 'rgba(255,255,255,0.12)';
    ctx.lineWidth = is_foe || is_player ? 2 : 1;
    ctx.strokeRect(x + 0.5, y + 0.5, colW - 1, rowH - 1);

    ctx.textAlign = 'left';
    ctx.fillStyle = is_player ? PALETTE.ink : PALETTE.ink_dim;
    ctx.font = `700 16px ${FONT}`;
    ctx.fillText(cls.name, x + 16, y + 30);
    ctx.fillStyle = cls.accent;
    ctx.font = `500 10px ${FONT}`;
    ctx.fillText(cls.epithet, x + 16, y + 48);

    ctx.fillStyle = PALETTE.ink_dim;
    ctx.font = `500 10px ${FONT}`;
    ctx.fillText(cls.loadout.map((id) => WEAPONS[id].label).join(' · '), x + 16, y + 64);

    if (is_player) {
      ctx.textAlign = 'right';
      ctx.fillStyle = PALETTE.good;
      ctx.font = `700 11px ${FONT}`;
      ctx.fillText('YOU', x + colW - 16, y + 30);
    }
  });

  // VS in the gutter
  ctx.textAlign = 'center';
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `700 12px ${FONT}`;
  ctx.fillText('VS', w / 2, top + rowH / 2 + 4);

  // next opponent panel
  const foe = tour.opponent !== null ? CLASSES[tour.opponent] : null;
  const panelY = top + rowH * 2 + gap + 34;
  const pw = Math.min(660, w - 160);
  const px = (w - pw) / 2;
  const ph = 132;
  if (foe) {
    ctx.fillStyle = 'rgba(255,255,255,0.03)';
    ctx.fillRect(px, panelY, pw, ph);
    ctx.strokeStyle = foe.accent;
    ctx.lineWidth = 1;
    ctx.strokeRect(px + 0.5, panelY + 0.5, pw - 1, ph - 1);

    ctx.textAlign = 'left';
    ctx.fillStyle = PALETTE.ink_dim;
    ctx.font = `600 10px ${FONT}`;
    ctx.fillText('NEXT CHASSIS', px + 18, panelY + 24);
    ctx.fillStyle = PALETTE.ink;
    ctx.font = `700 22px ${FONT}`;
    ctx.fillText(foe.name, px + 18, panelY + 50);
    ctx.fillStyle = foe.accent;
    ctx.font = `500 11px ${FONT}`;
    ctx.fillText(foe.ability.label, px + 18, panelY + 70);
    ctx.fillStyle = PALETTE.ink_dim;
    ctx.font = `500 10px ${FONT}`;
    wrap(ctx, foe.ability.text, px + 18, panelY + 88, pw - 36, 13);

    ctx.textAlign = 'right';
    ctx.fillStyle = PALETTE.ink_dim;
    ctx.font = `500 10px ${FONT}`;
    ctx.fillText('LOADOUT', px + pw - 18, panelY + 24);
    ctx.fillStyle = PALETTE.ink;
    ctx.font = `600 11px ${FONT}`;
    foe.loadout.forEach((id, k) => {
      ctx.fillText(WEAPONS[id].label, px + pw - 18, panelY + 44 + k * 18);
    });
  }

  const launch = { x: w / 2 - 220, y: h - 74, w: 440, h: 44 };
  ctx.textAlign = 'center';
  ctx.fillStyle = PALETTE.ink;
  ctx.font = `700 13px ${FONT}`;
  ctx.fillText('ENTER — STEP INTO THE RING', w / 2, h - 46);
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 11px ${FONT}`;
  ctx.fillText('or click here', w / 2, h - 26);
  ctx.textAlign = 'left';

  return { cards, launch };
}

export function draw_result(ctx, view, match) {
  const { w, h } = view;
  const won = match.wins[0] > match.wins[1];
  const pw = Math.min(600, w * 0.72);
  const ph = 250;
  const x = (w - pw) / 2, y = (h - ph) / 2;
  ctx.fillStyle = 'rgba(6,8,11,0.94)';
  ctx.fillRect(x, y, pw, ph);
  ctx.strokeStyle = 'rgba(255,255,255,0.16)';
  ctx.strokeRect(x + 0.5, y + 0.5, pw - 1, ph - 1);

  ctx.textAlign = 'center';
  ctx.fillStyle = won ? PALETTE.good : PALETTE.warn;
  ctx.font = `700 32px ${FONT}`;
  ctx.fillText(won ? 'CHASSIS HOLDS' : 'CHASSIS DOWN', w / 2, y + 58);
  ctx.fillStyle = PALETTE.ink;
  ctx.font = `600 16px ${FONT}`;
  ctx.fillText(`${match.a.cls.name}  ${match.wins[0]} — ${match.wins[1]}  ${match.b.cls.name}`, w / 2, y + 92);

  const s = match.stats;
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 11px ${FONT}`;
  ctx.fillText(`strikes ${s.strikes[0]} / ${s.strikes[1]}   cams ${s.cams}   reversals ${s.reversals}   arrows ${s.shots}   thrown ${s.throws}   novas ${s.novas}`, w / 2, y + 124);
  ctx.fillText(`longest exchange: ${Math.max(...s.strikes)} strikes landed`, w / 2, y + 144);

  ctx.fillStyle = PALETTE.ink;
  ctx.font = `600 13px ${FONT}`;
  ctx.fillText(won ? 'ENTER — CONTINUE THE DRAW' : 'ENTER — TAKE THE SAME FIGHT AGAIN', w / 2, y + 200);
  ctx.textAlign = 'left';

  return { cards: [], launch: { x: x + 40, y: y + 170, w: pw - 80, h: 50 } };
}

export function draw_end(ctx, view, tour, scene) {
  const { w, h } = view;
  ctx.fillStyle = '#07090c';
  ctx.fillRect(0, 0, w, h);
  const won = scene === 'champion';
  const cls = CLASSES[tour.player];

  ctx.textAlign = 'center';
  ctx.fillStyle = won ? PALETTE.good : PALETTE.warn;
  ctx.font = `700 52px ${FONT}`;
  ctx.fillText(won ? 'CHAMPION' : 'ELIMINATED', w / 2, h * 0.3);

  ctx.fillStyle = cls.accent;
  ctx.font = `700 30px ${FONT}`;
  ctx.fillText(cls.name, w / 2, h * 0.3 + 48);
  ctx.fillStyle = PALETTE.ink_dim;
  ctx.font = `500 12px ${FONT}`;
  ctx.fillText(`${cls.epithet} · ${cls.origin}`, w / 2, h * 0.3 + 70);

  ctx.fillStyle = PALETTE.ink;
  ctx.font = `600 13px ${FONT}`;
  if (won) ctx.fillText('two chassis beaten, and the arena is yours', w / 2, h * 0.3 + 106);
  else {
    const foe = tour.opponent !== null ? CLASSES[tour.opponent] : null;
    ctx.fillText(foe ? `${foe.name} took the round. The same fight is waiting.` : 'the draw moved on without you', w / 2, h * 0.3 + 106);
  }

  tour.history.forEach((hh, i) => {
    const foe = hh.foe !== null ? CLASSES[hh.foe] : null;
    ctx.fillStyle = hh.won ? PALETTE.good : PALETTE.warn;
    ctx.font = `500 12px ${FONT}`;
    ctx.fillText(`R${i + 1}  ${hh.won ? 'won' : 'lost'} vs ${foe ? foe.name : '—'}`, w / 2, h * 0.3 + 146 + i * 18);
  });

  ctx.fillStyle = PALETTE.ink;
  ctx.font = `600 13px ${FONT}`;
  ctx.fillText(won ? 'ENTER — A NEW DRAW' : 'ENTER — TAKE THE SAME FIGHT AGAIN', w / 2, h - 56);
  ctx.textAlign = 'left';

  return { cards: [], launch: { x: w / 2 - 240, y: h - 96, w: 480, h: 60 } };
}

export function draw_help(ctx, w, h) {
  const lines = [
    'IRONBLOOM — titan chassis, no block',
    '',
    'A / D  shift weight.  W / S  rise / crouch.',
    '← / →  lean the lane.  V  commit a side-step out of the line a cut owns.',
    'A / D (or the pad) aim the draw wheel;  , / . are the fine aim. The wheel is on',
    'every body, empty hand or travelling: the marked sheath is what a press takes.',
    'Z / C  left / right foot.  1 / 3  knee — the knee lifts first, the foot follows.',
    'Q / E  front / back hand: one press, one cut, aimed by the stick.',
    '2 / 4  elbow (held) — turns a cut into a thrust, and the elbow leads it.',
    '',
    'Nothing drawn? A hand press IS the draw — and the cut lands as the steel clears.',
    'The direction control keeps aiming the hand for the whole reach. No aim means it',
    'goes where that hand last went.  G sheathes.',
    'R  reaches for the BODY instead of the belt: a grapple. Empty hands always can;',
    'Susanoo and Jupiter can with steel in hand, at a worse grip. Push into the hold',
    'with the direction control, lean away to resist. A hold that fills throws them.',
    'A two-hander takes the other hand with it.  F  takes the back hand off the haft',
    'and keeps it off (press again to take it back); E with a free hand draws that hand.',
    'A second weapon costs the front one damage and time.',
    'An iaijutsu hand can turn the cut while it travels, and nothing shows on the body.',
    'His sake-mist eats the shaft: an arrow into the cloud lands at 55%, roots half',
    'as long and carries no plague. Sword out, the cloud is storm: the shaft lands',
    'whole and the plague burns off, but the charge goes back down it into the archer.',
    'He does not answer a bow with his own — walk in under the mist and draw.',
    'X mirror, once: a pure reflect.  B beads, once: a root on the ring.  O crown, once:',
    'a break — stun, stagger and root all let go, and nothing new takes hold for 1.2 s.',
    'A snare pins the feet and leaves the hands; a stagger only costs you speed.',
    'Jupiter throws whatever he holds.  T flint: the next point takes their weapon.',
    'Y eagle, once: it fetches loose steel — his own to its hook, theirs onto his belt.',
    'U laurel & lyre, once: two seconds of perfect balance — a moving shot is braced.',
    'I Delphi, once: the bind he has already seen is the bind he wins.',
    'Apollo: 1+3 together flaps — a downstroke lifts him, the aura holds the top of',
    'the stroke for a draw. J beats both wings: a line he owns with no hand in it.',
    'A wing takes 20% off a cut while the hands are committed (a board takes 45%).',
    'Every arrow carries the plague: a struck body keeps paying for three seconds.',
    'Persephone: 1+2 plants the pomegranate — the wall IS the seed, one per match.',
    'She walks through it. Only her SICKLE harvests it; the torch burns it back to a',
    'seed and pays her what the wall had left — a low wall returns more of her bar.',
    'Its vines are whole at full life, shorter and slower as it is cut, and whoever',
    'stands at it gets lashed — she kites him around it and keeps a weapon in hand.',
    'SPACE rolls — a throw of yourself; a thrown body rolls out of the stun.',
    'THERE IS NO BLOCK. When two cuts meet, the better line — thrust over rising,',
    'rising over mid, anything over an overhead — owns the air. The other is turned,',
    'and the winner has a reversal: their next cut is heavier and faster.',
    'P pause · H close',
  ];
  ctx.fillStyle = 'rgba(6,8,11,0.94)';
  ctx.fillRect(w * 0.08, h * 0.08, w * 0.84, h * 0.72);
  ctx.strokeStyle = 'rgba(255,255,255,0.14)';
  ctx.strokeRect(w * 0.08, h * 0.08, w * 0.84, h * 0.72);
  ctx.font = `500 13px ${FONT}`;
  let y = h * 0.08 + 36;
  for (const l of lines) {
    ctx.fillStyle = l.startsWith('IRONBLOOM') ? PALETTE.accent : PALETTE.ink;
    ctx.fillText(l, w * 0.08 + 26, y);
    y += 20;
  }
}

// ---- text that has to fit ------------------------------------------------
// The wrapped lines, without drawing them: a block that hangs off the bottom of
// something has to know how tall it is before it is placed.
function wrap_lines(ctx, text, max, font) {
  if (font) ctx.font = font;
  const out = [];
  let line = '';
  for (const wd of text.split(' ')) {
    const test = line ? `${line} ${wd}` : wd;
    if (ctx.measureText(test).width > max && line) {
      out.push(line);
      line = wd;
    } else line = test;
  }
  if (line) out.push(line);
  return out;
}

// Cut a line to the width it is given. A line that already fits comes back
// untouched; the ellipsis only appears when something was actually dropped.
function cut(ctx, text, max) {
  if (ctx.measureText(text).width <= max) return text;
  let out = text;
  while (out.length > 1 && ctx.measureText(`${out}…`).width > max) out = out.slice(0, -1);
  return `${out.trimEnd()}…`;
}

function wrap(ctx, text, x, y, max, lh) {
  wrap_lines(ctx, text, max).forEach((line, i) => ctx.fillText(line, x, y + i * lh));
}
