// export-parts.mjs — write body.parts.v1 for every chassis.
//
//   node tools/export-parts.mjs            summary, no files
//   node tools/export-parts.mjs --write    also write parts/<id>.json
//   node tools/export-parts.mjs --write --strict   exit 1 if a budget fails
//
// The part table is the contract between Ironbloom and HNSW-GE. The body lives in
// HNSW-GE; the physiology that generates it lives here. This tool is the only
// place the two agree, so it prints the whole mass budget rather than a summary
// that could hide a gap.

import { mkdirSync, writeFileSync } from 'node:fs';
import { build_parts, LYMPH_GROUPS, PART_SCHEMA, PART_REVISION, SPINDLE_FACTOR } from '../src/parts.js';
import { CLASSES } from '../src/config.js';

const argv = new Set(process.argv.slice(2));
const write = argv.has('--write');
const strict = argv.has('--strict');

const kg = (v) => (v >= 0 ? ' ' : '') + v.toFixed(2).padStart(7);
const pad = (s, n) => String(s).padEnd(n);
let failed = 0;

console.log(`${PART_SCHEMA} rev ${PART_REVISION}   spindle volume factor ${SPINDLE_FACTOR.toFixed(4)}`);
console.log('');

for (const cls of CLASSES) {
  const body = build_parts(cls);
  const b = body.budget;
  const m = body.counts;
  console.log(`${cls.id.toUpperCase()}  ${cls.frame}  ${b.mass} kg  ${b.height} m`);
  console.log(`  parts ${body.parts.length}   bone ${m.bone}  muscle ${m.muscle}  organ ${m.organ}  ` +
    `fascia ${m.fascia}  nerve ${m.nerve}  vein ${m.vein}  lymph ${m.lymph_node}+${m.lymph_vessel}  skin ${m.skin}`);
  for (const [kind, mass] of Object.entries(b.modelled)) {
    const share = ((mass / b.mass) * 100).toFixed(1);
    console.log(`  ${pad(kind, 12)} ${kg(mass)} kg  ${share.padStart(5)}% of body`);
  }
  const r = b.residual;
  console.log(`  ${pad('fat', 12)} ${kg(r.fat)} kg  ${(r.fat_fraction * 100).toFixed(0)}% of body (stout 24 / base 18 / tall 12)`);
  console.log(`  ${pad('blood', 12)} ${kg(r.blood)} kg  70 mL/kg at 1060`);
  console.log(`  ${pad('connective', 12)} ${kg(r.connective)} kg  2% of body`);
  console.log(`  ${pad('viscera', 12)} ${kg(r.viscera)} kg  3% of body`);
  console.log(`  modelled ${kg(b.modelled_total)}   residual ${kg(r.total)}   total ${kg(b.total)}   chassis ${kg(b.mass)}`);
  console.log(`  gap ${kg(b.gap)} kg   ${b.gap > 0 ? 'MODELLED SHORT' : b.gap < 0 ? 'OVER' : 'closed'}   ` +
    `bone ${((b.modelled.bone / b.mass) * 100).toFixed(1)}% (band 7.5-14; ICRP tissue-only ~10-12)   ` +
    `muscle ${b.muscle.kg.toFixed(2)} kg = ${(b.muscle.share_of_body * 100).toFixed(1)}% body / ${(b.muscle.share_of_ffm * 100).toFixed(1)}% FFM`);
  console.log(`  library ${b.muscle.library_at_frame.toFixed(2)} kg at this frame   scaled x${b.muscle.scale}   ` +
    `body-mass reference ${b.muscle.reference_body.toFixed(2)} kg (${(b.muscle.reference_share * 100).toFixed(1)}%)   delta ${b.muscle.delta_vs_reference >= 0 ? '+' : ''}${b.muscle.delta_vs_reference.toFixed(2)} kg`);
  const checks = Object.entries(b.checks).map(([k, v]) => `${v ? 'ok' : 'FAIL'} ${k === 'closes_0_5kg' ? 'closes_0_5kg (formality: muscle is the remainder)' : k}`).join('   ');
  console.log(`  ${checks}`);
  const under = body.parts.reduce((acc, p) => acc + (p.frame?.under_floor || 0), 0);
  if (under) console.log(`  bone stations below the 1.2 mm reporting line: ${under}`);
  console.log('');
  if (!Object.values(b.checks).every(Boolean)) failed++;

  if (write) {
    mkdirSync('parts', { recursive: true });
    const path = `parts/${cls.id}.json`;
    writeFileSync(path, JSON.stringify(body));
    console.log(`  wrote ${path}`);
  }
}

const nodes = LYMPH_GROUPS.reduce((n, g) => n + g.nodes, 0);
console.log(`lymph: ${LYMPH_GROUPS.length} groups, ${nodes} nodes (a body holds 500-600)`);
for (const g of LYMPH_GROUPS) {
  console.log(`  ${pad(g.id, 12)} ${String(g.nodes).padStart(3)} nodes  published ${g.range[0]}-${g.range[1]}  ` +
    `${g.sides ? 'both sides' : 'midline'}  -> ${g.efferent}`);
}

if (strict && failed) {
  console.log(`\n${failed} chassis did not close their mass budget.`);
  process.exit(1);
}
