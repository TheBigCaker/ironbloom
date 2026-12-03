// Assign each of the eight states to a region a fight actually occupies.
//
//   node tools/fit-live.mjs /tmp/raw.json [k]
//
// k-means over the live deficit vectors, then a greedy one-to-one assignment of
// states to clusters by cosine against the current signatures. Prints the mapping
// and the rows it implies, so a PULL block can be written with its eyes open
// rather than fitted blind.
//
// What it showed: the live clusters are seven-odd distinct regions, every one of
// them has the drive deficit up, and none has heat without it.
import { readFileSync } from 'node:fs';
import { STEPS, PULL, deficits } from '../ironbloom/src/loop.js';

const file = process.argv[2] || '/tmp/raw.json';
const K = Number(process.argv[3] || 8);
const { channels: CH, vectors: rawVectors } = JSON.parse(readFileSync(file, 'utf8'));
const vectors = rawVectors.map((r) => {
  const d = deficits({ a_arous: r[0], c_str: r[1], g_inh: 1 - r[2], o_bond: 1 - r[3], d_drv: 1 - r[4], s_stab: 1 - r[5], b_body: 0 });
  return CH.map((k) => d[k]);
});

const norm = (v) => Math.sqrt(v.reduce((s, x) => s + x * x, 0));
const cos = (a, b) => {
  const na = norm(a), nb = norm(b);
  return na > 1e-9 && nb > 1e-9 ? a.reduce((s, x, i) => s + x * b[i], 0) / (na * nb) : 0;
};

const live = vectors.filter((v) => norm(v) > 0.05);
let seed = 424242;
const rnd = () => ((seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff);

const cents = [live[Math.floor(rnd() * live.length)].slice()];
while (cents.length < K) {
  const d = live.map((v) => Math.min(...cents.map((c) => 1 - cos(v, c))));
  const sum = d.reduce((a, b) => a + b, 0);
  let r = rnd() * sum, i = 0;
  while (r > d[i] && i < d.length - 1) { r -= d[i]; i++; }
  cents.push(live[i].slice());
}

const assign = () => {
  const buckets = Array.from({ length: K }, () => []);
  for (const v of live) {
    let best = 0, bv = -2;
    for (let c = 0; c < K; c++) { const s = cos(v, cents[c]); if (s > bv) { bv = s; best = c; } }
    buckets[best].push(v);
  }
  return buckets;
};

for (let it = 0; it < 30; it++) {
  const buckets = assign();
  for (let c = 0; c < K; c++) {
    if (!buckets[c].length) continue;
    cents[c] = CH.map((_, i) => buckets[c].reduce((s, v) => s + v[i], 0) / buckets[c].length);
  }
}
const buckets = assign();

const pairs = [];
for (const s of STEPS) for (let c = 0; c < K; c++) {
  pairs.push([cos(cents[c], CH.map((k) => PULL[s][k])), s, c]);
}
pairs.sort((a, b) => b[0] - a[0]);
const takenState = new Set(), takenC = new Set(), map = {};
for (const [score, s, c] of pairs) {
  if (takenState.has(s) || takenC.has(c)) continue;
  takenState.add(s); takenC.add(c); map[s] = { c, score };
}

console.log(`${live.length} live direction samples (of ${vectors.length}), k=${K}, channels: ${CH.join(' ')}\n`);
for (const s of STEPS) {
  const { c, score } = map[s] || {};
  if (c === undefined) { console.log(`${s.padEnd(8)} no cluster left`); continue; }
  const centroid = cents[c].map((x) => +x.toFixed(2));
  const share = ((100 * buckets[c].length) / live.length).toFixed(1);
  console.log(`${s.padEnd(8)} <- cluster ${c} (${share}% of play, fit ${score.toFixed(2)})  [${centroid.join(' ')}]`);
}
