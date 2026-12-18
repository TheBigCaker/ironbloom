// THE CANONICAL LIST, DIFFED AGAINST THE LIBRARY.
//
// "All the muscles" is a claim until it is a list someone else wrote. This test
// reads the canonical named-muscle table (Wikipedia's list of skeletal muscles,
// 288 rows of the TA musculature), and makes the two directions mechanical:
//
//   forward  every canonical row resolves — to a library id, to a row that carries
//            it as a part or a head, or to a written exclusion with a reason;
//   backward every library row is claimed by the canonical list, exactly once, so
//            a row invented locally fails and a row lost in a merge fails.
//
// The fixture is data, not a matcher: each row names its target, so a synonym has
// to be written down (and can be reviewed) instead of being guessed by a fuzzy
// string metric at test time.

import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';

import { MUSCLE_LIBRARY } from '../src/muscle.js';

const canonical = JSON.parse(fs.readFileSync(new URL('./fixtures/muscles.canonical.json', import.meta.url), 'utf8'));
const lib = MUSCLE_LIBRARY.filter((m) => !m.summary);
const byId = new Map(lib.map((m) => [m.id, m]));
const rows = canonical.rows;

test('the canonical list is the whole published table, not a sample', () => {
  // the Wikipedia table of TA muscles has 288 rows; pinning the count means the
  // fixture cannot be shortened to make the library pass
  assert.equal(rows.length, 288, `${rows.length} canonical rows`);
  assert.ok(rows.every((r) => r.name && r.name.trim()), 'a canonical row has no name');
  assert.equal(new Set(rows.map((r) => r.name)).size, rows.length, 'canonical names repeat');
});

test('every canonical row resolves, or says why it does not', () => {
  for (const r of rows) {
    if (r.ids) {
      assert.ok(r.ids.length, `${r.name}: empty ids`);
      for (const id of r.ids) assert.ok(byId.has(id), `${r.name}: no library row '${id}'`);
    } else if (r.part_of) {
      assert.ok(byId.has(r.part_of), `${r.name}: part of missing row '${r.part_of}'`);
      assert.ok(!r.ids && !r.excluded, `${r.name}: two answers`);
    } else {
      assert.ok(r.excluded && r.excluded.length > 5, `${r.name}: no row, part or reason`);
      if (r.carried_by) assert.ok(byId.has(r.carried_by), `${r.name}: carried by missing row '${r.carried_by}'`);
    }
  }
});

test('every library row is covered by the canonical list, and named exactly once', () => {
  // a row is covered by its own canonical row or by one that says this row carries
  // it as a part or a head (masseter is named only through its two parts)
  const claimed = new Map();
  const covered = new Set();
  for (const r of rows) {
    for (const id of r.ids || []) { claimed.set(id, (claimed.get(id) || 0) + 1); covered.add(id); }
    if (r.part_of) covered.add(r.part_of);
  }
  const missing = lib.filter((m) => !covered.has(m.id)).map((m) => m.id);
  assert.deepEqual(missing, [], `library rows the canonical list does not name: ${missing.join(', ')}`);
  const twice = [...claimed].filter(([, n]) => n > 1).map(([id]) => id);
  assert.deepEqual(twice, [], `rows claimed by two canonical rows: ${twice.join(', ')}`);
  const extra = [...claimed.keys()].filter((id) => !byId.has(id));
  assert.deepEqual(extra, [], `claimed ids that are not in the library: ${extra.join(', ')}`);
  assert.equal(covered.size, lib.length, `${covered.size} covered against ${lib.length} library rows`);
});

test('the exclusions are the documented kind, not silent gaps', () => {
  // every exclusion must be one of the four reasons the completeness rule allows
  const allowed = [/smooth muscle/i, /inconstant/i, /fused/i, /regional grouping/i];
  for (const r of rows.filter((x) => x.excluded)) {
    assert.ok(allowed.some((re) => re.test(r.excluded)), `${r.name}: '${r.excluded}' is not a documented exclusion`);
  }
  // the parenthesised TA variants the rule names are all present in the fixture
  const names = new Set(rows.map((r) => r.name.toLowerCase()));
  for (const n of ['transversus nuchae', 'sternalis', 'scalenus minimus', 'muscle of terminal notch', 'levator glandulae thyroideae']) {
    assert.ok(names.has(n), `the canonical list lost '${n}'`);
  }
});
