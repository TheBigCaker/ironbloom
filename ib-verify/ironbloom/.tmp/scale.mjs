import fs from 'fs';
const p = 'src/muscle/set/head.js';
const lines = fs.readFileSync(p, 'utf8').split('\n');
const isEntry = (l) => l.includes("region: 'head'") && l.includes("side: true");
let cur = 0;
for (const l of lines) if (isEntry(l)) cur += +l.match(/mass: ([\d.]+)/)[1];
const target = 0.0865;
const k = target / cur;
console.log('current side sum', cur.toFixed(5), 'k', k.toFixed(5));
let sum = 0;
for (let i = 0; i < lines.length; i++) {
  const l = lines[i];
  if (!isEntry(l)) continue;
  const m = +l.match(/mass: ([\d.]+)/)[1];
  const nv = +(m * k).toFixed(4);
  sum += nv;
  lines[i] = l.replace(/mass: [\d.]+/, 'mass: ' + nv.toFixed(4));
}
fs.writeFileSync(p, lines.join('\n'));
console.log('new side sum', sum.toFixed(5));
