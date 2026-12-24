// THE FRAME IS THE WORKING VIEW. The game boots on the bare endoframe: the
// armour mounts but draws over nothing, and `?armor` is what asks the kit back
// onto the body — because the tissue layers are what get built next (DESIGN.md,
// "Armour (deferred — after the tissue layers)"). These guards read the wiring
// the way anchor.test reads the rack: the sources, not a browser.
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const world = readFileSync(new URL('../src/world3d.js', import.meta.url), 'utf8');
const main = readFileSync(new URL('../src/main.js', import.meta.url), 'utf8');
const tissue = readFileSync(new URL('../src/tissue.js', import.meta.url), 'utf8');
const capture = readFileSync(new URL('../../tools/capture.mjs', import.meta.url), 'utf8');

test('the game boots with the armour stripped: the frame is the default view', () => {
  assert.match(world, /this\.skel_only = true/, 'the renderer does not boot on the bare frame');
  assert.match(main, /skel_only = false/, '?armor has no way back to the kit');
  assert.match(main, /has\('armor'\)/, '?armor is not read at boot');
  // the kit still mounts underneath: ?armor restores what is already there
  assert.match(world, /load_kit\(f\.cls\.id\)/, 'the kit stopped mounting entirely');
  assert.match(world, /if \(this\.skel_only === true\) this\.hide_to_skeleton\(rig\)/,
    'the hide is not read every frame');
});

test('the tissue dial spans the whole stack, not just what is drawn so far', () => {
  assert.match(tissue, /LAYER_ORDER/, 'the tissue stack has no layer order');
  for (const id of ['bone', 'muscle', 'organ', 'vein', 'endocrine', 'nerve', 'fascia', 'shared']) {
    assert.match(tissue, new RegExp(`TissueClass\\('${id}'`), `${id} is not a class of the stack`);
  }
  assert.match(main, /Math\.min\(7, n\)/, 'the dial still clamps at the two drawn layers');
  assert.match(main, /2\.5 the organs under the muscle/, 'the organ rung is not on the dial');
});

test('the hand-in stills keep the plated look the entry shipped', () => {
  assert.match(capture, /\?shot=\$\{shot\}&armor/, 'the capture tool lost the armour');
});

test('the foot bones hang from the ankle and face the way the body faces', () => {
  // the bones were always drawn (7 tarsals, 5 metatarsals, 14 phalanges); the
  // pose left the group at ground level with its long axis down the camera's
  // depth, so the eye saw a flat pad sunk in the floor instead
  assert.match(world, /L\.foot\.position\.copy\(L\.ankle\.position\)/,
    'the foot is not hung from the ankle');
  assert.match(world, /L\.foot\.rotation\.y = f\.facing \* Math\.PI \/ 2/,
    'the toes do not follow the facing');
});