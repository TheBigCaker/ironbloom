import fs from 'fs';
const raw = fs.readFileSync('.tmp/wiki.txt','utf8');
const names = new Set();
for (const line of raw.split('\n')) {
  const m = line.match(/^! scope="row" \| (.+)$/);
  if (!m) continue;
  let s = m[1];
  s = s.replace(/\[\[([^\]|]+)\|([^\]]+)\]\]/g,'$2').replace(/\[\[([^\]]+)\]\]/g,'$1');
  s = s.replace(/<ref[^>]*>.*?<\/ref>/g,'').replace(/<[^>]+>/g,'');
  s = s.replace(/''+/g,'').trim();
  s = s.replace(/\s*\([^)]*\)\s*/g,' ').trim();
  if (s) names.add(s.toLowerCase());
}
const lib = JSON.parse(fs.readFileSync('.tmp/lib.json','utf8'));
const corpus = lib.map(e => (e.id+' '+e.name).toLowerCase().replace(/[^a-z0-9 ]/g,' '));
const norm = s => s.toLowerCase().replace(/[^a-z0-9 ]/g,' ').replace(/\b(muscle|muscles|group|of|the|left|right|pair)\b/g,' ').replace(/\s+/g,' ').trim();
const libnorm = lib.map(e => norm(e.id+' '+e.name));
const missing = [];
for (const n of [...names].sort()) {
  const key = norm(n);
  const words = key.split(' ').filter(Boolean);
  const hit = libnorm.some(l => { const lw = l.split(' '); return words.every(w => lw.some(x => x===w || (w.length>4 && x.startsWith(w)) || (x.length>4 && w.startsWith(x)))); });
  if (!hit) missing.push(n);
}
console.log('wiki rows', names.size, 'missing', missing.length);
console.log(missing.join('\n'));
