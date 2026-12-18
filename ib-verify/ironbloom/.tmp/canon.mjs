// One-off: turn the Wikipedia skeletal-muscle table into a candidate canonical
// list, aligned to the library. Not committed.
import fs from 'node:fs';
import { MUSCLE_LIBRARY } from '../src/muscle.js';

const txt = fs.readFileSync('.tmp/wiki.txt', 'utf8').split('\n');
const raw = [];
for (const line of txt) {
  const m = line.match(/^! scope="row" \| (.*)$/);
  if (!m) continue;
  let s = m[1];
  s = s.replace(/<ref[^>]*>[\s\S]*?<\/ref>/g, '').replace(/<ref[^>]*\/>/g, '');
  s = s.replace(/\[\[([^\]|]+)\|([^\]]+)\]\]/g, '$2').replace(/\[\[([^\]]+)\]\]/g, '$1');
  s = s.replace(/''+/g, '').replace(/\{\{[^}]*\}\}/g, '').trim();
  if (s) raw.push(s);
}
fs.writeFileSync('.tmp/wiki-names.txt', raw.join('\n') + '\n');

const norm = (s) => s.toLowerCase()
  .replace(/\([^)]*\)/g, ' ')
  .replace(/\bmuscles?\b/g, ' ')
  .replace(/[^a-z0-9]+/g, ' ')
  .trim().replace(/\s+/g, ' ');

const lib = MUSCLE_LIBRARY.filter((m) => !m.summary);
const byNorm = new Map();
for (const m of lib) {
  for (const k of [norm(m.name), norm(m.id)]) {
    if (!byNorm.has(k)) byNorm.set(k, []);
    byNorm.get(k).push(m);
  }
}
const toks = (s) => new Set(norm(s).split(' ').filter(Boolean));
const isSub = (a, b) => [...a].every((t) => b.has(t));

const rows = raw.map((name) => {
  const n = norm(name);
  let hit = byNorm.get(n);
  if (!hit) {
    const T = toks(name);
    hit = lib.filter((m) => {
      const L = toks(m.name);
      return isSub(T, L) || isSub(L, T);
    });
  }
  return { name, norm: n, ids: hit ? [...new Set(hit.map((m) => m.id))] : [] };
});

const matched = rows.filter((r) => r.ids.length);
const unmatched = rows.filter((r) => !r.ids.length);
const claimed = new Set(matched.flatMap((r) => r.ids));
const unclaimed = lib.filter((m) => !claimed.has(m.id));

console.log(`wiki rows ${rows.length}: matched ${matched.length}, unmatched ${unmatched.length}`);
console.log(`library ${lib.length}: claimed ${claimed.size}, unclaimed ${unclaimed.length}`);
console.log('\n--- unmatched wiki rows ---');
for (const r of unmatched) console.log(r.name);
console.log('\n--- unclaimed library rows ---');
for (const m of unclaimed) console.log(`${m.id} | ${m.name} | ${m.region}`);
fs.writeFileSync('.tmp/canon-candidates.json', JSON.stringify({ rows, unclaimed: unclaimed.map((m) => m.id) }, null, 1));
