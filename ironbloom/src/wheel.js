// THE BELT WHEEL — the belt as a ring of sockets a hand reaches into.
//
// The belt is four sockets and nothing else: the hammer, the longsword, the gladius
// and the board are the same kind of thing, and which one a hand takes is which one
// is lit. A shield is not a special socket here — the aegis sits on the ring like
// the hammer and is drawn like it, because the difference between a board and a
// blade is what it does in the hand, not whether the hand can reach it.
//
// Hold the wheel, the ring shows the sockets this body can still reach (spent ones
// and one already strapped to an arm are not reachable), steer, let go, and the hand
// goes to the lit socket. `want_slot` is that reach (body.js: "the sheath the body
// was told to reach for"), so nothing about the draw itself changes.

// geometry, in HUD pixels: how far the sockets sit from the centre, and how wide a
// fan they open across. Four sockets over 0.78π put one at the top and the rest far
// enough apart to read a label under each.
export const WHEEL = { radius: 104, arc: Math.PI * 0.78 };

// WHAT THE HAND CAN STILL REACH, in belt order. A spent socket is gone, and a board
// on the arm is worn rather than sheathed — there is nothing at that socket to take.
export function wheel_sockets(f) {
  const out = [];
  f.slots.forEach((s, i) => {
    if (s.spent) return;
    if (f.holstered(i)) return;
    out.push(i);
  });
  return out;
}

// WHERE THE LIGHT STARTS: the socket the hand would have taken by itself, so opening
// the ring and letting it go changes nothing. That is the body's own default (steel
// before a board), which is a preference and not a ban — the light can be steered
// onto any socket on the ring.
export function wheel_default(f) {
  const cand = wheel_sockets(f);
  if (!cand.length) return -1;
  const d = f.default_slot(0);
  if (cand.includes(d)) return d;
  if (f.hand_slot >= 0 && cand.includes(f.hand_slot)) return f.hand_slot;
  return cand[0];
}

// A steer of the ring: one socket clockwise, or one back. It wraps, because a ring
// does, and a socket that is no longer reachable is not a stop on the way round.
export function wheel_turn(f, from, dir) {
  const cand = wheel_sockets(f);
  if (!cand.length) return -1;
  const at = cand.indexOf(from);
  if (at < 0) return cand[0];
  const step = dir > 0 ? 1 : cand.length - 1;
  return cand[(at + step) % cand.length];
}

// The angle of socket `i` on a ring of `n`, in radians, zero straight up and
// positive to the right.
export function wheel_angle(i, n) {
  if (n <= 1) return 0;
  return -WHEEL.arc / 2 + (i * WHEEL.arc) / (n - 1);
}
