// The motion regression: the seeded joint-angle hashes must match the golden.
// A visual regression — anything that moves a body differently than the
// blessed tree did — fails here before it reaches David's eye.
import { test } from 'node:test';
import assert from 'node:assert';
import path from 'path';
import { fileURLToPath } from 'url';
import { run_harness } from '../../tools/motion-regression.mjs';

const here = path.dirname(fileURLToPath(import.meta.url));

test('the bodies move exactly as the golden blessed them', async () => {
  const out = await run_harness(false);
  assert.deepEqual(out.diffs, [], 'motion regression:\n' + out.diffs.join('\n'));
});
