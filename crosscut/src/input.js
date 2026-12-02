// Keyboard → the eight channels, the sheath, and edge detection for press-once limbs.

import { KEYS } from './config.js';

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

  // A draw is chosen with a yaw, so the input has a yaw channel. A pad's right
  // stick is a real one; on a keyboard the lane keys are the same axis, which is
  // the axis the hand is already travelling along.
  pad() {
    const list = (typeof navigator !== 'undefined' && navigator.getGamepads) ? navigator.getGamepads() : [];
    for (const p of list) if (p && p.connected && p.axes && p.axes.length >= 4) return p;
    return null;
  }

  axes() {
    const x = (this.has(KEYS.right) ? 1 : 0) - (this.has(KEYS.left) ? 1 : 0);
    const y = (this.has(KEYS.up) ? 1 : 0) - (this.has(KEYS.down) ? 1 : 0);
    const lh_down = this.has(KEYS.lh);
    const rh_down = this.has(KEYS.rh);
    const edge = (c) => this.hit(c) || this.queued.has(c);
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
      next: edge(KEYS.next),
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
    };
    // THE DIRECTION CONTROL AIMS THE HAND. The draw wheel reads the same stick that
    // walks the body: push right and the hand arrives at the sheath on that side.
    // A pad's right stick is the fine axis, `,` / `.` the fine keyboard axis, and the
    // walk direction is the coarse one — a hand reaching out follows the body's lean.
    const pad = this.pad();
    const stick = pad ? pad.axes[2] : 0;
    const turn = (this.has(KEYS.yaw_r) ? 1 : 0) - (this.has(KEYS.yaw_l) ? 1 : 0);
    out.yaw = pad && Math.abs(stick) > 0.18 ? stick
      : turn !== 0 ? turn
      : Math.abs(x) > 0.2 ? x : 0;
    out.pad = !!pad;
    // a queued press is consumed by the body that read it, not by the frame clock
    this.queued.clear();
    return out;
  }

  end_frame() { this.pressed.clear(); this.released.clear(); }
}
