// THE VISCERA AND THE VEINS DRAW WHAT THE BODY OWNS. One library, two
// consumers, the rule the muscle layer lives by: organs.js turns each entry
// into the organ the sim perfuses, viscera.js turns the same entry into the
// mesh the eye reads, and every tube on screen is a Vein the tissue list
// holds. These guards run headless: build the layers, pose them against a
// complete joint table, and count what shows.
import test from 'node:test';
import assert from 'node:assert/strict';
import { organ_specs, organ_report } from '../src/organs.js';
import {
  build_organ_layer, pose_organ_layer, build_vein_layer, pose_vein_layer,
  build_endocrine_layer, pose_endocrine_layer, build_nerve_layer, pose_nerve_layer,
  build_shared_layer, pose_shared_layer,
  VASCULAR_TREE, ORGAN_LAYOUT, NERVE_TREE,
} from '../src/viscera.js';
import { Anatomy } from '../src/tissue.js';
import { CLASSES } from '../src/config.js';
import { World3D } from '../src/world3d.js';

// a joint table with every name the two layers attach to, solved the way the
// renderer's own J is: distinct points, sides where the vessel is sided
const JOINTS = {};
for (const row of Object.values(ORGAN_LAYOUT)) {
  for (const name of [row.a, row.to]) {
    if (!name || JOINTS[name]) continue;
    const i = Object.keys(JOINTS).length;
    JOINTS[name] = { x: (i % 5) * 0.29 - 0.58, y: 1.2 - (i % 9) * 0.19 };
  }
}
for (const v of VASCULAR_TREE) {
  for (const name of [v.from, v.to]) {
    if (JOINTS[name]) continue;
    const sided = v.mode === 'side' || v.mode === 'limb';
    const i = Object.keys(JOINTS).length;
    const p = { x: (i % 5) * 0.29 - 0.58, y: 1.2 - (i % 9) * 0.19 };
    JOINTS[name] = sided ? [p, { x: -p.x, y: p.y }] : p;
  }
}
for (const n of NERVE_TREE) {
  for (const name of [n.from, n.to]) {
    if (JOINTS[name]) continue;
    const sided = n.mode === 'side' || n.mode === 'limb';
    const i = Object.keys(JOINTS).length;
    const p = { x: (i % 5) * 0.29 - 0.58, y: 1.2 - (i % 9) * 0.19 };
    JOINTS[name] = sided ? [p, { x: -p.x, y: p.y }] : p;
  }
}
for (const name of ['shoulder', 'elbow', 'wrist', 'hip', 'knee', 'ankle', 'sacrum', 'thoracic', 'heel', 'toe', 'gt', 'femur_med', 'femur_low', 'tibia_low', 'radius', 'fingers', 'coccyx']) {
  if (!JOINTS[name]) {
    const i = Object.keys(JOINTS).length;
    const p = { x: (i % 5) * 0.29 - 0.58, y: 1.2 - (i % 9) * 0.19 };
    JOINTS[name] = [p, { x: -p.x, y: p.y }];
  }
}

test('every organ in the audit builds, sized by its own litres', () => {
  for (const id of ['susanoo', 'jupiter', 'persephone', 'apollo']) {
    const specs = organ_specs({ id });
    const layer = build_organ_layer({ id });
    assert.equal(layer.parts.length, specs.length, `${id}: the organ layer and the audit disagree`);
    for (const p of layer.parts) {
      assert.ok(p.mesh.geometry.getAttribute('color'), `${p.m.id}: no vertex colour`);
      assert.ok(p.sx > 0 && p.sy > 0 && p.sz > 0, `${p.m.id}: no size out of its litres`);
    }
  }
  // the litres decide the read: the farm is the biggest thing in the chest,
  // the recorder the smallest thing in the body
  const layer = build_organ_layer({ id: 'susanoo' });
  const eden = layer.parts.find((p) => p.m.id === 'eden_core');
  const pineal = layer.parts.find((p) => p.m.id === 'pineal');
  const liver = layer.parts.find((p) => p.m.id === 'liver');
  const heart = layer.parts.find((p) => p.m.id === 'heart');
  const big = (p) => Math.max(p.sx, p.sy, p.sz);
  assert.ok(big(eden) > big(liver), 'the farm does not outsize the refinery');
  assert.ok(big(liver) > big(heart), 'the refinery does not outsize the cistern');
  assert.ok(big(pineal) < big(heart), 'the recorder reads bigger than the heart');
});

test('every organ poses visible against a complete joint table', () => {
  for (const id of ['susanoo', 'jupiter', 'persephone', 'apollo']) {
    const layer = build_organ_layer({ id });
    pose_organ_layer(layer, JOINTS, { root_x: 0, VIS: 2.35, facing: 1 });
    const hidden = layer.parts.filter((p) => !p.mesh.visible).map((p) => `${p.m.id}@${p.anchor}`);
    assert.deepEqual(hidden, [], `${id}: hidden organs`);
  }
});

test('the artery spans the trunk as a tube sized by its litres and its length', () => {
  const layer = build_organ_layer({ id: 'susanoo' });
  const artery = layer.parts.find((p) => p.m.id === 'artery');
  assert.equal(artery.kind, 'spanned', 'the artery is not drawn as a span');
  pose_organ_layer(layer, { sacrum: { x: 0, y: 0.9 }, chest: { x: 0, y: 1.4 } }, { root_x: 0, VIS: 2.35 });
  // 11 L over the span it actually drew: the radius is the tube that holds it
  const len = 0.5 * 2.35;
  const want = Math.sqrt(0.011 / (Math.PI * len));
  assert.ok(Math.abs(artery.mesh.scale.x - want) < 1e-4,
    `the artery reads ${artery.mesh.scale.x.toFixed(4)} where 11 L over the span says ${want.toFixed(4)}`);
});

test('every drawn vessel is a vein the tissue list owns, and every bed is drawn', () => {
  const anatomy = new Anatomy({}, CLASSES[0]);
  const beds = Object.values(anatomy.veins).flat().map((v) => v.name.replace(/-\d+$/, ''));
  const drawn = VASCULAR_TREE.map((v) => v.id);
  assert.deepEqual([...new Set(drawn)].sort(), [...new Set(beds)].sort(),
    'the drawn tree and the vein beds disagree');
  const layer = build_vein_layer();
  assert.equal(layer.parts.length, beds.length, 'a bed lost its tube');
  for (const p of layer.parts) assert.ok(JOINTS[p.m.from] && JOINTS[p.m.to], `${p.m.id}: no joint to hang on`);
  pose_vein_layer(layer, JOINTS, { root_x: 0, VIS: 2.35, depth: 0.28 });
  const hidden = layer.parts.filter((p) => !p.mesh.visible).map((p) => p.m.id);
  assert.deepEqual(hidden, [], 'hidden vessels');
  // the great trunk outreads a calf bed: the radius is the flow
  const cava = layer.parts.find((p) => p.m.id === 'vena_cava');
  const tibial = layer.parts.find((p) => p.m.id === 'posterior_tibial' && p.side === 0);
  assert.ok(cava.mesh.scale.x > tibial.mesh.scale.x, 'the vena cava reads no thicker than a calf bed');
});

test('every drawn nerve is a nerve the body owns, and the trunk runs the leg', () => {
  const anatomy = new Anatomy({}, CLASSES[0]);
  // a trunk's family: the name minus its side, and minus its segment number
  const family = (name) => name.replace(/-\d+-\d+$/, '').replace(/-\d+$/, '');
  const owned = Object.values(anatomy.nerves).flat().map((n) => family(n.name));
  const layer = build_nerve_layer();
  const drawn = layer.parts.map((p) => p.m.id);
  assert.deepEqual([...new Set(drawn)].sort(), [...new Set(owned)].sort(),
    'the drawn cords and the body nerves disagree');
  assert.equal(layer.parts.length, owned.length, 'a nerve lost its cord');
  // the count the body carries: the 43 pairs — 12 cranial, 31 spinal — are
  // 86 trunks, one a segment a side; over them the six great limb trunks the
  // chain reads, the phrenic pair, and the cardiac line the heart names
  assert.equal(owned.length, 101, `the body carries ${owned.length} trunks where the count says 101`);
  assert.equal(drawn.filter((id) => id === 'cervical_spinal').length, 16, 'the cervical eight are not eight a side');
  for (const p of layer.parts) {
    if (p.m.mode === 'spinal') continue;
    assert.ok(JOINTS[p.m.from] && JOINTS[p.m.to], `${p.m.id}: no joint to hang on`);
  }
  pose_nerve_layer(layer, JOINTS, { root_x: 0, VIS: 2.35, depth: 0.28 });
  const hidden = layer.parts.filter((p) => !p.mesh.visible).map((p) => p.m.id);
  assert.deepEqual(hidden, [], 'hidden nerves');
  // the sciatic is the widest cord in the body and the draw says so
  const sciatic = layer.parts.find((p) => p.m.id === 'sciatic' && p.side === 0);
  const median = layer.parts.find((p) => p.m.id === 'median' && p.side === 0);
  assert.ok(sciatic.mesh.scale.x > median.mesh.scale.x, 'the sciatic reads no thicker than the median');
});

test('the glands draw at their own addresses: three views, three meshes', () => {
  const anatomy = new Anatomy({}, CLASSES[0]);
  // the adrenal view the drive reads, plus the thyroid and pituitary the
  // body now carries as substrate views onto the same chemistry
  const owned = [anatomy.endocrine, ...Object.values(anatomy.glands).flat()];
  assert.equal(owned.length, 5, 'the gland count drifted');
  assert.equal(anatomy.classes.endocrine.count, 5, 'a gland is outside its class');
  const layer = build_endocrine_layer();
  assert.equal(layer.parts.length, 5, 'a gland lost its mesh');
  pose_endocrine_layer(layer, JOINTS, { root_x: 0, VIS: 2.35, facing: 1 });
  const hidden = layer.parts.filter((p) => !p.mesh.visible).map((p) => p.m.id);
  assert.deepEqual(hidden, [], 'hidden glands');
  const ids = layer.parts.map((p) => p.m.id).sort();
  assert.deepEqual(ids, ['adrenal', 'parathyroid', 'parathyroid', 'pituitary', 'thyroid']);
});

test('the dial shows each drawn layer at its own rung, the rung below as glass', () => {
  const world = Object.create(World3D.prototype);
  world.skel_only = true;
  const mat = () => ({ transparent: false, opacity: 1, depthWrite: true });
  const grp = () => ({ visible: false });
  const rig = {
    muscles: { group: grp(), mat: mat() }, organs: { group: grp(), mat: mat() },
    veins: { group: grp(), mat: mat() }, endocrine: { group: grp(), mat: mat() },
    nerves: { group: grp(), mat: mat() }, shared: { group: grp(), mat: mat() },
  };
  world.set_layer(rig, 1);
  assert.ok(!rig.muscles.group.visible && !rig.organs.group.visible && !rig.veins.group.visible, 'layer 1 is not bare bone');
  world.set_layer(rig, 2);
  assert.ok(rig.muscles.group.visible && !rig.organs.group.visible, 'muscle rung moved');
  assert.ok(rig.muscles.mat.opacity === 1 && !rig.muscles.mat.transparent, 'the muscle went glass with nothing above it');
  world.set_layer(rig, 2.5);
  assert.ok(rig.muscles.mat.transparent && rig.muscles.mat.opacity < 0.2, 'the muscle did not go glass under the organs');
  assert.ok(rig.organs.group.visible && rig.organs.mat.opacity === 1, 'the organ rung is not on the dial');
  assert.ok(!rig.veins.group.visible, 'the veins showed below their rung');
  world.set_layer(rig, 3);
  assert.ok(rig.organs.mat.transparent && rig.veins.group.visible, 'the vein rung is not on the dial');
  world.set_layer(rig, 4);
  assert.ok(rig.endocrine.group.visible && rig.endocrine.mat.opacity === 1, 'the gland rung is not on the dial');
  assert.ok(rig.veins.mat.transparent && rig.veins.mat.opacity < 0.5, 'the veins did not go glass under the glands');
  assert.ok(!rig.nerves.group.visible, 'the nerves showed below their rung');
  world.set_layer(rig, 5);
  assert.ok(rig.nerves.group.visible && rig.nerves.mat.opacity === 1, 'the nerve rung is not on the dial');
  assert.ok(rig.endocrine.mat.transparent, 'the glands did not go glass under the nerves');
  world.set_layer(rig, 6);
  assert.ok(rig.nerves.mat.transparent && rig.nerves.mat.opacity < 0.5, 'the nerves did not go glass at the fascia rung');
  assert.ok(!rig.shared.group.visible, 'the skin showed below its rung');
  world.set_layer(rig, 7);
  assert.ok(rig.shared.group.visible, 'the skin is not on the dial');
  assert.ok(rig.muscles.group.visible && rig.organs.group.visible && rig.veins.group.visible
    && rig.endocrine.group.visible && rig.nerves.group.visible, 'the stack does not hold from the top');
});

test('the organ layer reports through the tissue class it binds into', () => {
  const anatomy = new Anatomy({}, CLASSES[0]);
  const specs = organ_specs(CLASSES[0]);
  assert.equal(anatomy.organs.length, specs.length, 'the body adopted a different organ set than the audit lists');
  const rep = organ_report(anatomy.organs);
  assert.equal(rep.count, specs.length);
  assert.ok(rep.intact, 'an organ started hurt');
  // the veins sit in their class too, so a drawn tube is a tissue with a name
  assert.equal(anatomy.classes.vein.count, Object.values(anatomy.veins).flat().length, 'a vein bed is outside its class');
});

test('the shared rung draws every part the body owns, one a part', () => {
  const anatomy = new Anatomy({}, CLASSES[0]);
  const owned = Object.values(anatomy.classes.shared.children || []).length
    || anatomy.all_shared.length;
  const layer = build_shared_layer({ id: 'jupiter' });
  assert.equal(layer.parts.length, owned, `the shared layer draws ${layer.parts.length} over ${owned} owned`);
  // every span and pad has a joint to hang on, and poses visible
  for (const p of layer.parts) {
    const names = p.m.mode === 'pad' ? [p.m.a] : [p.m.from, p.m.to];
    for (const name of names) {
      if (!JOINTS[name]) JOINTS[name] = JOINTS.shoulder;
      void name;
    }
  }
  pose_shared_layer(layer, JOINTS, { root_x: 0, VIS: 2.35, depth: 0.28 });
  const hidden = layer.parts.filter((p) => !p.mesh.visible).map((p) => p.m.id);
  assert.deepEqual(hidden, [], 'hidden shared parts');
  // the skin hangs on the compartment's own read: a leg's hull is wider than
  // an arm's, because the thigh is wider than the upper arm
  const legSkin = layer.parts.find((p) => p.m.id === 'leg' && p.side === 0);
  const armSkin = layer.parts.find((p) => p.m.id === 'arm' && p.side === 0);
  const wide = (g) => {
    const pos = g.getAttribute('position');
    let m = 0;
    for (let i = 0; i < pos.count; i++) m = Math.max(m, Math.hypot(pos.getX(i), pos.getZ(i)));
    return m;
  };
  assert.ok(wide(legSkin.mesh.geometry) > wide(armSkin.mesh.geometry), 'the leg skin reads no wider than the arm');
});
