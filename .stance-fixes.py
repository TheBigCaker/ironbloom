import pathlib
import sys

EDITS = {
    'tools/mend-guard-trial.mjs': [
        (
            r'''const N = nums[0] || (TOGGLE ? 24 : 8);   // matches per arm, or rounds of the one fight
const SEED = nums[1] || 1000;              // the toggle's fight; a different seed is another fight''',
            r'''const N = Math.max(1, Math.floor(nums[0] || (TOGGLE ? 24 : 8)));  // matches per arm, or rounds of one fight
const SEED = Math.floor(nums[1] || 1000);   // the toggle's fight; another seed is another fight''',
        ),
        (
            r'''  const ids = PAIRS[seed % PAIRS.length];''',
            r'''  const ids = PAIRS[((seed % PAIRS.length) + PAIRS.length) % PAIRS.length];''',
        ),
        (
            r'''  return { ...rec, fightTime, rounds };''',
            r'''  return { ...rec, time: fightTime, rounds };   // agg() reads `time`, so name it that''',
        ),
        (
            r'''    for (const r of recs) {
      console.log(
        `  ${String(r.round).padStart(5)}   ${r.arm.padEnd(6)} ${String(r.hits.length).padStart(6)} ${f(r.damage, 11, 0)} `
        + `${f(r.perHit = r.hits.length ? r.damage / r.hits.length : 0, 10)} ${f(r.time ? r.damage / r.time : 0, 7)} `
        + `${share(r).padStart(13)}   ${r.ended}`,
      );
    }''',
            r'''    for (const r of recs) {
      const perHit = r.hits.length ? r.damage / r.hits.length : 0;
      const perSec = r.time ? r.damage / r.time : 0;
      console.log(
        `  ${String(r.round).padStart(5)}   ${r.arm.padEnd(6)} ${String(r.hits.length).padStart(6)} ${f(r.damage, 11, 0)} `
        + `${f(perHit, 10)} ${f(perSec, 7)} ${share(r).padStart(13)}   ${r.ended}`,
      );
    }''',
        ),
        (
            r'''    if (was === 'fight' && match.state !== 'fight') {
      rec.hp_end = watched.hp;
      rec.ended = match.timer <= 0 ? 'time' : watched.hp <= 0 || watched.ko ? 'ko' : 'foe down';
    }
  }
  return recs;''',
            r'''    if (was === 'fight' && match.state !== 'fight') {
      rec.hp_end = watched.hp;
      rec.ended = match.timer <= 0 ? 'time' : watched.hp <= 0 || watched.ko ? 'ko' : 'foe down';
    }
  }
  // a round the cap stopped before the bell never ended: count what it took and
  // say so, rather than leaving it looking like a round that lost nothing
  if (rec && match.state === 'fight' && rec.round === match.round) {
    rec.hp_end = watched.hp;
    rec.ended = 'cut';
  }
  return recs;''',
        ),
        (
            r'''const less = (on, off, key) => (off[key] ? `${(100 * (1 - on[key] / off[key])).toFixed(1)}%` : 'n/a');''',
            r'''// a guarded round also lasts longer, so per second can go either way: say which
const less = (on, off, key) => {
  if (!off[key]) return 'n/a';
  const d = 100 * (1 - on[key] / off[key]);
  return d >= 0 ? `${d.toFixed(1)}% less` : `${(-d).toFixed(1)}% more`;
};''',
        ),
        (
            r'''      + `(${less(on, off, 'perHit')} less per blow)   dmg/s ${on.perSec.toFixed(2)} vs ${off.perSec.toFixed(2)}  `
      + `(${less(on, off, 'perSec')} less per second)   hits ${on.hits} vs ${off.hits}`,''',
            r'''      + `(${less(on, off, 'perHit')} per blow)   dmg/s ${on.perSec.toFixed(2)} vs ${off.perSec.toFixed(2)}  `
      + `(${less(on, off, 'perSec')} per second)   hits ${on.hits} vs ${off.hits}`,''',
        ),
        (
            r'''    console.log(`  worth: ${less(on, off, 'perHit')} less per blow, ${less(on, off, 'perSec')} less per second\n`);''',
            r'''    console.log(`  worth: ${less(on, off, 'perHit')} per blow, ${less(on, off, 'perSec')} per second\n`);''',
        ),
    ],
}

for path, pairs in EDITS.items():
    p = pathlib.Path(path)
    text = p.read_text(encoding='utf-8')
    for old, new in pairs:
        found = text.count(old)
        if found != 1:
            sys.exit('%s: expected 1 match, found %d: %r' % (path, found, old[:70]))
        text = text.replace(old, new)
    p.write_text(text, encoding='utf-8')
    print('patched', path)
