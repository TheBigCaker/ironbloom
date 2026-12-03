// Keyboard → the eight channels, the sheath, and edge detection for press-once limbs.
// A pad is the primary input: controls.js turns two sticks and ten buttons into the
// same channels, so the simulation, the keyboard and a brain all speak one shape.
// docs/CONTROLS.md is the spec for what the pad means.

import { KEYS } from './config.js';
import { Rig, channels } from './controls.js';
// the pad layer attaches the grip, the sheathe and the regalia to a body; importing
// it here is what makes a connected pad mean anything
import './pad.js';

export class Input {
  constructor() {
    this.down = new Set();
    this.pressed = new Set();
    this.released = new Set();
    // presses that must survive until a body reads them: the sim runs a frame
    // behind the menu, so a one-frame edge can be cleared before it is consumed
    this.queued = new Set();
    this.help = false;
    this.paused = false;
    // the rig keeps the pad's edge and double-tap memory, and its own clock
    this.rig = new Rig();
    this.t = 0;

    addEventListener('keydown', (e) => {
      if (e.code === 'Tab' || e.code === 'Space') e.preventDefault();
      if (!this.down.has(e.code)) this.pressed.add(e.code);
      this.down.add(e.code);
      if (e.code === KEYS.help) this.help = !this.help;
      if (e.code === KEYS.pause) this.paused = !this.paused;
    });
    addEventListener('keyup', (e) => {
      this.down.delete(e.code);
      this.released.add(e.code);
    });
    addEventListener('blur', () => { this.down.clear(); this.pressed.clear(); });
  }

  has(code) { return this.down.has(code); }
  hit(code) { return this.pressed.has(code); }
  queue(code) { this.queued.add(code); this.pressed.add(code); }
  drain() { this.queued.clear(); }

  // A draw is chosen with a yaw, so the input has a yaw channel. A pad's sticks are
  // the body's columns and derive it; on a keyboard the lane keys are the same axis.
  pad() {
    const list = (typeof navigator !== 'undefined' && navigator.getGamepads) ? navigator.getGamepads() : [];
    for (const p of list) if (p && p.connected && p.axes && p.axes.length >= 4) return p;
    return null;
  }

  // The keyboard, unchanged: one stick's worth of weight, the lane, and the eight
  // limbs as keys. It produces exactly the channels a pad does.
  keyboard() {
    const x = (this.has(KEYS.right) ? 1 : 0) - (this.has(KEYS.left) ? 1 : 0);
    const y = (this.has(KEYS.up) ? 1 : 0) - (this.has(KEYS.down) ? 1 : 0);
    const lh_down = this.has(KEYS.lh);
    const rh_down = this.has(KEYS.rh);
    const edge = (c) => this.hit(c) || this.queued.has(c);
    const turn = (this.has(KEYS.yaw_r) ? 1 : 0) - (this.has(KEYS.yaw_l) ? 1 : 0);
    const out = {
      x, y,
      // the third axis, and the dodge that leaves the plane of a cut
      sx: (this.has(KEYS.strafe_r) ? 1 : 0) - (this.has(KEYS.strafe_l) ? 1 : 0),
      roll: edge(KEYS.roll),
      lh: edge(KEYS.lh), rh: edge(KEYS.rh),
      lh_down, rh_down,
      lf: this.has(KEYS.lf), rf: this.has(KEYS.rf),
      lk: this.has(KEYS.lk), rk: this.has(KEYS.rk),
      le: this.has(KEYS.le), re: this.has(KEYS.re),
      // THE BELT WHEEL. Tab is not a drum any more: held, it stands the belt up as a
      // ring of sockets, and the hand reaches the lit one when it is let go. The pad
      // keeps `next`, because a stick has no ring to hold.
      next: false,
      wheel: this.has(KEYS.wheel),
      wheel_step: (this.hit(KEYS.yaw_r) ? 1 : 0) - (this.hit(KEYS.yaw_l) ? 1 : 0),
      sheathe: edge(KEYS.sheathe),
      off_draw: edge(KEYS.off_draw),
      strafe: edge(KEYS.strafe),
      mirror: edge(KEYS.mirror),
      beads: edge(KEYS.beads),
      silex: edge(KEYS.silex),
      eagle: edge(KEYS.eagle),
      laurel: edge(KEYS.laurel),
      delphi: edge(KEYS.delphi),
      wing: edge(KEYS.wing),
      crown: edge(KEYS.crown),
      grab: edge(KEYS.grab),
      reset: edge('Backspace'),
      // THE DIRECTION CONTROL AIMS THE HAND: the same stick that walks the body, and
      // `,` / `.` are its fine axis.
      yaw: turn !== 0 ? turn : Math.abs(x) > 0.2 ? x : 0,
      pad: false,
    };
    return out;
  }

  axes() {
    const pad = this.pad();
    const now = (typeof performance !== 'undefined' ? performance.now() : Date.now()) / 1000;
    const dt = this.t ? Math.min(0.1, now - this.t) : 1 / 60;
    this.t = now;
    if (!pad) {
      const k = this.keyboard();
      this.queued.clear();
      return k;
    }
    // THE PAD IS THE PRIMARY INPUT. Two sticks are the two columns; the triggers are
    // the hands, the bumpers the feet (tap lifts, hold presses), the face buttons and
    // the d-pad the elbows and knees, and the stick clicks the regalia. No menu, no
    // wheel.
    const out = channels(this.rig.read(pad, dt));
    // the keys that have no button on the pad keep working: a pad is an addition to
    // the controls, not a wall around them
    const edge = (c) => this.hit(c) || this.queued.has(c);
    out.next = edge(KEYS.next);
    out.sheathe = edge(KEYS.sheathe);
    out.off_draw = edge(KEYS.off_draw);
    out.strafe = edge(KEYS.strafe);
    out.roll = edge(KEYS.roll);
    out.mirror = edge(KEYS.mirror);
    out.beads = edge(KEYS.beads);
    out.silex = edge(KEYS.silex);
    out.eagle = edge(KEYS.eagle);
    out.laurel = edge(KEYS.laurel);
    out.delphi = edge(KEYS.delphi);
    out.wing = edge(KEYS.wing);
    out.crown = edge(KEYS.crown);
    out.grab = edge(KEYS.grab);
    out.reset = edge('Backspace');
    this.queued.clear();
    return out;
  }

  end_frame() { this.pressed.clear(); this.released.clear(); }
}
