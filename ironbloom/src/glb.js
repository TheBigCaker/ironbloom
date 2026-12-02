// Minimal GLB reader: enough of glTF 2.0 to turn the forged armour into meshes.
import * as THREE from '../vendor/three.module.js';

const MAGIC = 0x46546c67;

export function parse_glb(buf) {
  const dv = new DataView(buf);
  if (dv.getUint32(0, true) !== MAGIC) throw new Error('not a glb');
  const total = dv.getUint32(8, true);
  let off = 12, gltf = null, bin = null;
  while (off < total) {
    const len = dv.getUint32(off, true);
    const type = dv.getUint32(off + 4, true);
    const body = buf.slice(off + 8, off + 8 + len);
    if (type === 0x4e4f534a) gltf = JSON.parse(new TextDecoder().decode(body));
    else if (type === 0x004e4942) bin = body;
    off += 8 + len + ((4 - (len % 4)) % 4);
  }
  if (!gltf || !bin) throw new Error('glb missing chunks');
  // fetch gives us an ArrayBuffer; slice() keeps it one. The old view code used
  // bin.buffer, which is undefined for an ArrayBuffer, so every accessor came
  // back zero-length and the whole kit rendered as nothing.
  const bytes = bin instanceof Uint8Array ? bin : new Uint8Array(bin);

  const view = (i) => {
    const v = gltf.bufferViews[i];
    return new Float32Array(bytes.buffer, bytes.byteOffset + (v.byteOffset || 0), v.byteLength / 4);
  };
  // any float accessor, by index: UVs and the baked AO ride in as attributes
  const attr = (acc_i, size) => {
    const a = gltf.accessors[acc_i];
    return new THREE.BufferAttribute(new Float32Array(view(a.bufferView)), size);
  };
  const material = (i, vertex_colors) => {
    const md = gltf.materials[i] || {};
    const pbr = md.pbrMetallicRoughness || {};
    const c = pbr.baseColorFactor || [1, 1, 1, 1];
    const m = new THREE.MeshStandardMaterial({
      color: new THREE.Color(c[0], c[1], c[2]),
      metalness: pbr.metallicFactor ?? 0.5,
      roughness: pbr.roughnessFactor ?? 0.5,
      side: THREE.DoubleSide,
      vertexColors: !!vertex_colors,
    });
    if (md.emissiveFactor) {
      m.emissive = new THREE.Color(md.emissiveFactor[0], md.emissiveFactor[1], md.emissiveFactor[2]);
      m.emissiveIntensity = md.extensions?.KHR_materials_emissive_strength?.emissiveStrength ?? 1;
    }
    return m;
  };

  const root = new THREE.Group();
  root.name = gltf.nodes?.[0]?.name || 'piece';
  for (const p of gltf.meshes[0].primitives) {
    const pos = view(gltf.accessors[p.attributes.POSITION].bufferView);
    const nor = view(gltf.accessors[p.attributes.NORMAL].bufferView);
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.BufferAttribute(new Float32Array(pos), 3));
    g.setAttribute('normal', new THREE.BufferAttribute(new Float32Array(nor), 3));
    if (p.attributes.TEXCOORD_0 != null) g.setAttribute('uv', attr(p.attributes.TEXCOORD_0, 2));
    if (p.attributes.COLOR_0 != null) {
      const ca = gltf.accessors[p.attributes.COLOR_0];
      g.setAttribute('color', attr(p.attributes.COLOR_0, ca.type === 'VEC4' ? 4 : 3));
    }
    const m = new THREE.Mesh(g, material(p.material, p.attributes.COLOR_0 != null));
    m.castShadow = true;
    m.frustumCulled = false;
    root.add(m);
  }
  root.userData.piece = root.name;
  return root;
}

const cache = new Map();

export async function load_glb(url) {
  if (cache.has(url)) return cache.get(url).clone(true);
  const res = await fetch(url);
  if (!res.ok) throw new Error(`${url}: ${res.status}`);
  const piece = parse_glb(await res.arrayBuffer());
  cache.set(url, piece);
  return piece.clone(true);
}
