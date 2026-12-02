// Balance probe: a scripted, human-shaped opponent against the AI.
//
// The scripted fighter walks with held feet, cuts on a fixed cadence, thrusts
// half the time and answers an incoming cut — a competent human, not an optimal
// solver. If the reflex AI beats this nearly every time, it is unbeatable in
// practice; if it wins about half, it is a fight.
import { CLASSES } from '../ironbloom/src/config.js';
import { Match } from '../ironbloom/src/match.js';

const blank = () => ({
  x: 0, y: 0, lh: false, rh: false, lf: false, rf: false,
  lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, reset: false,
  lh_down: false, rh_down: false,
});

function make_human() {
  const st = { cd: 0.2, hold: 1, hold_t: 0, elbow: 0, knee: 0, bow_t: 0 };
  return function human(self, foe, dt) {
    const a = blank();
    st.cd -= dt;
    st.hold_t += dt;
    const d = foe.x - self.x;
    const dist = Math.abs(d);
    const toward = Math.sign(d) || self.facing;
    const reach = self.weapon.reach;
    const idle = self.hands_idle && !self.drawing && self.sheathe_t <= 0;

    // footwork: hold one foot up, then the other; the body follows the leg
    if (dist > reach * 0.95) a.x = toward;
    else if (dist < reach * 0.5) a.x = -toward;
    if (a.x !== 0 && st.hold_t > 0.24) { st.hold = 1 - st.hold; st.hold_t = 0; }
    if (a.x !== 0) a[st.hold ? 'rf' : 'lf'] = true;

    if (self.hand_slot < 0 && idle) a.next = true;

    // the pilum is one throw and then it is gone; the bow is a held, then released
    if (idle && self.weapon.type === 'throw' && dist < 5) a.rh = true;
    if (idle && self.weapon.type === 'bow') {
      st.bow_t += dt;
      if (st.bow_t < 0.72) a.lh_down = true;
      else st.bow_t = 0;
      if (self.charge >= 0.6 && self.feet.every((f) => f.planted)) a.lh_down = false;
    }

    const threat = foe.hands.some((h) => h.phase === 'windup' || h.phase === 'extend');
    const inRange = dist < reach * 1.0;
    if (idle && self.weapon.type === 'blade' && inRange && (st.cd <= 0 || threat)) {
      // a human answers a cut, and presses its own on a rhythm
      const elbow = Math.random() < 0.5;
      if (elbow) a.le = true;
      if (!elbow && Math.random() < 0.15) a.rk = true;
      if (Math.random() < 0.55) a.lh = true; else a.rh = true;
      st.cd = threat ? 0.12 : 0.45 + Math.random() * 0.3;
    }
    return a;
  };
}

function run(clsA, clsB, reflex, level) {
  const m = new Match(clsA, clsB, null, { level, player_side: 0 });
  m.brains[1].reflex = reflex;
  const human = make_human();
  let t = 0;
  while (m.state !== 'done' && t < 120) {
    const ax = human(m.a, m.b, 1 / 120);
    m.step(1 / 120, ax);
    t += 1 / 120;
  }
  const side = m.winner === null ? (m.a.hp >= m.b.hp ? 0 : 1) : m.winner;
  return { human: side === 0, hp: [m.a.hp, m.b.hp], cams: m.stats.cams, seconds: t };
}

const ids = CLASSES.map((c) => c.id);
const report = {};
for (const reflex of [true, false]) {
  let wins = 0, games = 0, cams = 0, hpLeft = 0, secs = 0;
  const per = {};
  for (const me of CLASSES) {
    per[me.id] = { w: 0, n: 0 };
    for (const foe of CLASSES) {
      if (foe === me) continue;
      for (let k = 0; k < 4; k++) {
        const r = run(me, foe, reflex, 1);
        games++;
        if (r.human) { wins++; per[me.id].w++; }
        per[me.id].n++;
        cams += r.cams;
        hpLeft += r.hp[0];
        secs += r.seconds;
      }
    }
  }
  report[reflex ? 'with_reflex' : 'without_reflex'] = {
    humanWinRate: +(wins / games).toFixed(2),
    humanHpLeft: +(hpLeft / games).toFixed(1),
    camsPerMatch: +(cams / games).toFixed(1),
    avgSeconds: +(secs / games).toFixed(1),
    byTitan: Object.fromEntries(Object.entries(per).map(([k, v]) => [k, `${v.w}/${v.n}`])),
  };
}
console.log(JSON.stringify(report, null, 2));
