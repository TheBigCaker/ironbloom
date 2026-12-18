// Which press makes Jupiter swing the aegis, and what the belt looked like then?
import { Match } from '../ironbloom/src/match.js';
import { CLASSES, WORLD, WEAPONS } from '../ironbloom/src/config.js';
import { Fighter } from '../ironbloom/src/body.js';
import { Brain } from '../ironbloom/src/brain.js';
const ok = Brain.prototype.key;
Brain.prototype.key = function (n, d) { this.last_key = n; this.last_key_mode = this.mode; return ok.call(this, n, d); };

function seed(s) {
  let x = s >>> 0;
  Math.random = () => { x = (Math.imul(x, 1664525) + 1013904223) >>> 0; return x / 4294967296; };
}
seed(7);
const m = new Match(CLASSES[1], CLASSES[3], null, { level: 1, player_side: -1 });
const orig = Fighter.prototype.begin_cut;
let n = 0;
Fighter.prototype.begin_cut = function (h, a, i) {
  const was = h.phase;
  orig.call(this, h, a, i);
  if (this.cls.id === 'jupiter' && h.phase === 'windup' && h.t === 0 && was !== 'windup') {
    n++;
    const slot = this.slots.map((s) => `${s.id}:${s.spent ? 'spent' : s.joules.toFixed(0)}`).join(',');
    const br = m.brains[0];
    console.log(`cut#${n} weapon=${h.weapon} hand=${i} mode=${br && br.mode} dist=${Math.abs(m.a.x - m.b.x).toFixed(2)} lane=${this.lane.toFixed(2)} hand_slot=${this.hand_slot} off=${this.off_slot}`);
    console.log(`   belt ${slot} lastKey=${br && br.last_key} inMode=${br && br.last_key_mode}`);
  }
};
let t = 0;
while (m.state !== 'done' && t < 60) { m.step(WORLD.dt); t += WORLD.dt; }
console.log('end', t.toFixed(1), 'wins', m.wins, 'jupiter hp', m.a.hp.toFixed(1));
