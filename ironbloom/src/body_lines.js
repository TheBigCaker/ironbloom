// The body's line maths, out of body.js: where a cut actually is, and what a
// landed line is worth. Split out because a 95 KB file cannot be written through
// the integration in one piece — each write is cut at about 14 KB — so the body is
// being taken apart along its own seams and the pieces are written one at a time.
// Nothing imports this file until body.js says so.

import { BODY, WEAPONS, CUTS, UNARMED, TRAITS, THROW, RAM } from './config.js';

const V = (x, y) => ({ x, y });
const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);
const len = (v) => Math.hypot(v.x, v.y) || 1e-6;

// the distance from a point to a segment: the only test a cut has to pass
export function seg_dist(p, a, b) {
  const abx = b.x - a.x, aby = b.y - a.y;
  const l2 = abx * abx + aby * aby;
  if (l2 < 1e-9) return Math.hypot(p.x - a.x, p.y - a.y);
  let t = ((p.x - a.x) * abx + (p.y - a.y) * aby) / l2;
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  return Math.hypot(p.x - (a.x + abx * t), p.y - (a.y + aby * t));
}

// The heavy thing goes slower and hurts more; the light thing is a blur and a
// sting. Both come off the mass, so no weapon needs a second stat line for it.
export function throw_line(w) {
  if (w.speed) return { kind: 'pilum', speed: w.speed, power: w.power };
  const speed = THROW.speed * Math.sqrt(THROW.mass_ref / (w.mass || 1.6));
  return { kind: 'blade', speed, power: clamp(4 + (w.mass || 1) * 6, 8, 26) };
}

export const windup_time = (h, w) => {
  const cut = CUTS[h.cut] || CUTS.mid;
  const base = h.nova ? w.nova.windup : w.windup;
  return base * (0.8 + 0.25 * (1 / (cut.reach || 1)));
};

// A hand that has been struck open. The steel goes to the ground where the body
// was standing; it is not destroyed, it is lying there.
export function knock_loose(target, hand = 0) {
  const k = target.slot_for_hand(hand);
  if (k < 0) return null;
  const slot = target.slots[k];
  if (!slot || slot.spent) return null;
  const id = slot.id;
  slot.spent = true; slot.joules = 0; slot.on = 'loose';
  for (const hd of target.hold) if (hd.slot === k) { hd.slot = -1; hd.state = 'free'; }
  target.dropped.push({ id, x: target.x + target.facing * 0.4, y: 1.0, owner: target });
  return id;
}

// one fighter's blade against another body
const LANE_REACH = 0.5;

export function resolve(a, b) {
  // a body that rolled under the line, or stepped into the next lane, is not
  // standing in the air the blade owns
  if (b.rolling) return null;
  if (a.lane_gap(b) > LANE_REACH) return null;
  for (let i = 0; i < a.limbs.length; i++) {
    const h = a.limbs[i];
    if (h.phase !== 'extend' || h.hasHit || h.throw) continue;
    const tip = a.tip_now(h);
    const prev = h.prev_tip || tip;
    const w = WEAPONS[h.weapon] || UNARMED;
    // IN THE AIR, THE LEGS ARE THE TARGET. Testing chest and head only made a hover
    // an immunity: at the top of a beat the chest is two metres up and no blade in the
    // armoury reaches it, so an archer could stand in the air over a body and shoot it
    // for free. A lifted body is aimed at the hips instead — high enough that a low cut
    // still passes under, low enough that the body underneath can cut the legs.
    const body = b.lift > 0.2 ? b.hip : b.chest;
    const d = Math.min(
      seg_dist(body, prev, tip) - 0.19,
      seg_dist(b.head, prev, tip) - 0.13,
    );
    // a hovering body is over the low line: a cut through the shins hits air
    if (b.lift > 0.2 && h.cut === 'low') continue;
    const in_arc = w.flex ? true : (a.facing > 0 ? tip.x > a.x : tip.x < a.x);
    if (d < 0.16 && in_arc) {
      h.hasHit = true;
      const nova = w.nova ? h.nova : false;
      // THE FLINT: the line he struck is a point. A point is a point whether it
      // came off a spear or a stone, so this is also what finds a plate's seam.
      let cut_id = h.cut;
      let flint = false;
      if (a.silex_armed) {
        a.silex_armed = false;
        if (a.trinkets.silex) a.trinkets.silex.spent = true;
        cut_id = 'thrust';
        flint = true;
      }
      const cut = CUTS[cut_id] || CUTS.mid;
      // WHAT A LINE IS WORTH, BEFORE IT IS A CUT. A shield does not cut: a board
      // owns air and rocks a body, and the edge that opens tissue is steel. Its
      // power is still the whole of the bind and the whole of the stagger; only
      // RAM.into of it reaches the tissue. A board that cut as well as it bound
      // was two thirds of the anvil's damage from a 9 power shield.
      const line = (nova ? w.nova.power : w.power) * cut.power * (h.power || 1);
      const ram = !!w.shield;
      let power = line * (ram ? RAM.into : 1);
      if (flint) power *= 1.25;
      const slot = a.slots[h.slot];
      const harvest = w.harvest * (a.cls.ability.id === 'reap' ? 2 : 1) * (TRAITS[h.weapon]?.harvest || 1);
      if (slot && !nova) {
        slot.joules = Math.min(WEAPONS[slot.id].joules, slot.joules + harvest);
        slot.heat = Math.min(1, slot.heat + 0.22);
      } else if (slot) slot.heat = Math.min(1, slot.heat + 0.5);
      // a ram rocks what it finds. The stagger is read off the line, not the
      // tissue, so a shield still buys its beat of the other body's time.
      const stun = 0.10 + line * 0.012 + (cut.contact - 0.8);
      // where the steel landed decides which tissues take the damage
      const side = Math.min(i, 1);
      const region = tip.y > 1.45 ? { part: 'head', side }
        : tip.y > 1.0 ? { part: 'chest', side }
        : { part: 'legs', side };
      b.take_hit({ power, dir: a.facing, stun, cut: cut_id, region, from: a });
      // A hand struck open: the steel goes to the ground, and whoever has a free
      // hand and a free hook can pick it up. THE BASH is the fast version — a ram
      // that was not turned aside takes the weapon off the body it hit.
      let loose = null;
      if ((flint || h.move === 'aegis_ram') && !b.ko) loose = knock_loose(b);
      if (loose && h.move === 'aegis_ram' && a.hold.some((hd) => hd.state === 'free')) {
        if (a.take_loose(loose)) b.dropped.pop();
      }
      // The Sakahoko's blade is a hook, not a point: a thrust that lands does not
      // let go, it takes the body with it. A heavier chassis is harder to drag.
      let pulled = false;
      if (w.pull && h.cut === 'thrust' && !b.ko) {
        b.drag = {
          t: 0, total: w.pull.time, dir: Math.sign(a.x - b.x) || a.facing, travel: 0,
          dist: w.pull.dist * Math.min(1.4, BODY.mass / b.body.mass),
        };
        pulled = true;
      }
      return {
        attacker: a, defender: b, power, cut: cut_id, tip, hand: i,
        weapon: h.weapon, nova, pulled, flint, move: h.move || null,
      };
    }
  }
  return null;
}
