// Are the two spawns physically the same body? Walk both in, mirrored, and compare.
import { Fighter } from '../ironbloom/src/body.js';
import { CLASSES, WORLD } from '../ironbloom/src/config.js';

const blank = () => ({
  x: 0, y: 0, lh: false, rh: false, lf: false, rf: false, lk: false, rk: false,
  le: false, re: false, next: false, sheathe: false, reset: false, lh_down: false,
  rh_down: false, sx: 0, roll: false, dodge: false, crown: false, grab: false,
});

for (const cls of CLASSES) {
  const a = new Fighter({ cls, x: -1.55, facing: 1, driven: true });
  const b = new Fighter({ cls, x: 1.55, facing: -1, driven: true });
  let balA = 0, balB = 0, n = 0, ca = 0, cb = 0, la = 0, lb = 0;
  for (let k = 0; k < 240; k++) {
    const aa = blank(); aa.x = 1;       // both walk toward each other
    const ab = blank(); ab.x = -1;
    a.update(aa, b); b.update(ab, a);
    n++;
    if (a.balanced()) balA++;
    if (b.balanced()) balB++;
    ca += a.crouch; cb += b.crouch;
    la += Math.abs(a.lean); lb += Math.abs(b.lean);
  }
  const mir = Math.abs((a.x + b.x)) < 1e-6 && Math.abs((a.x - (-b.x))) < 1e-6;
  console.log(cls.id, JSON.stringify({
    frames: n, balA, balB, crouchA: +(ca / n).toFixed(4), crouchB: +(cb / n).toFixed(4),
    leanA: +(la / n).toFixed(4), leanB: +(lb / n).toFixed(4),
    posA: +a.x.toFixed(4), posB: +b.x.toFixed(4), mirrored: mir,
  }));
}
