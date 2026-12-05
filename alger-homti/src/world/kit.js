/**
 * ALGER HOMTI — world construction kit.
 * Primitive builders, a shared material library and an instancing helper so a
 * whole district of props costs a handful of draw calls on a 4 GB phone.
 */

import * as THREE from 'three';
import { textures } from './textures.js';

const geoCache = new Map();
const matCache = new Map();

export function geo(key, make) {
  if (geoCache.has(key)) return geoCache.get(key);
  const g = make();
  geoCache.set(key, g);
  return g;
}

export function box(w = 1, h = 1, d = 1) {
  return geo(`box:${w}:${h}:${d}`, () => new THREE.BoxGeometry(w, h, d));
}

export function cyl(rt = 1, rb = 1, h = 1, seg = 12, open = false) {
  return geo(`cyl:${rt}:${rb}:${h}:${seg}:${open}`, () => new THREE.CylinderGeometry(rt, rb, h, seg, 1, open));
}

export function sphere(r = 1, w = 14, h = 10) {
  return geo(`sph:${r}:${w}:${h}`, () => new THREE.SphereGeometry(r, w, h));
}

export function plane(w = 1, h = 1, sx = 1, sy = 1) {
  return geo(`pl:${w}:${h}:${sx}:${sy}`, () => new THREE.PlaneGeometry(w, h, sx, sy));
}

export function mat(key, make) {
  if (matCache.has(key)) return matCache.get(key);
  const m = make();
  matCache.set(key, m);
  return m;
}

const std = (opts) => new THREE.MeshStandardMaterial(opts);

/* --------------------------------------------------------------- materials */
export const M = {
  /** Standard painted surface — the workhorse. */
  asphalt: () =>
    mat('asphalt', () =>
      std({ map: textures.asphalt(), roughness: 0.94, metalness: 0.02, color: 0xffffff })
    ),
  sidewalk: () => mat('sidewalk', () => std({ map: textures.sidewalk(), roughness: 0.9 })),
  cobble: () => mat('cobble', () => std({ map: textures.cobble(), roughness: 0.88 })),
  limestone: () => mat('limestone', () => std({ map: textures.limestone(1, [2, 2]), roughness: 0.86 })),
  sand: () => mat('sand', () => std({ map: textures.sand(), roughness: 0.96 })),
  rubble: () => mat('rubble', () => std({ map: textures.rubble(), roughness: 0.92 })),
  zellige: () => mat('zellige', () => std({ map: textures.zellige(17, [2, 2]), roughness: 0.35, metalness: 0.12 })),
  plaza: () => mat('plaza', () => std({ map: textures.plazaMosaic(), roughness: 0.72 })),
  white: () => mat('white', () => std({ color: 0xf2efe6, roughness: 0.82 })),
  plaster: (hex) => mat(`plaster:${hex}`, () => std({ color: new THREE.Color(hex), roughness: 0.88 })),
  concrete: () => mat('concrete', () => std({ color: 0x9a958a, roughness: 0.92 })),
  darkMetal: () => mat('darkMetal', () => std({ color: 0x24262a, roughness: 0.42, metalness: 0.82 })),
  steel: () => mat('steel', () => std({ color: 0x9aa2a8, roughness: 0.34, metalness: 0.9 })),
  copper: () => mat('copper', () => std({ color: 0x2f8f6d, roughness: 0.5, metalness: 0.6 })),
  gold: () => mat('gold', () => std({ color: 0xd8a94a, roughness: 0.28, metalness: 0.95, emissive: 0x3a2400, emissiveIntensity: 0.4 })),
  glass: () =>
    mat('glass', () =>
      std({ color: 0x8fc4dd, roughness: 0.08, metalness: 0.5, transparent: true, opacity: 0.42 })
    ),
  rubber: () => mat('rubber', () => std({ color: 0x14151a, roughness: 0.95 })),
  wood: (hex = 0x6b4a2a) => mat(`wood:${hex}`, () => std({ color: hex, roughness: 0.78 })),
  fabric: (hex) => mat(`fabric:${hex}`, () => std({ color: hex, roughness: 0.95 })),
  emissive: (hex, intensity = 2.2) =>
    mat(`emis:${hex}:${intensity}`, () =>
      std({ color: hex, emissive: new THREE.Color(hex), emissiveIntensity: intensity, roughness: 0.4 })
    ),
  sign: (i) => {
    const t = textures.shopSign ? null : null;
    return mat(`sign:${i}`, () => {
      const tex = requireSign(i);
      return std({ map: tex, roughness: 0.6, emissive: 0xffffff, emissiveMap: tex, emissiveIntensity: 0.28 });
    });
  },
  leaf: () =>
    mat('leaf', () =>
      std({
        map: textures.leafCard(),
        transparent: true,
        alphaTest: 0.35,
        side: THREE.DoubleSide,
        roughness: 0.9,
        depthWrite: true,
      })
    ),
  frond: () =>
    mat('frond', () =>
      std({
        map: textures.palmFrond(),
        transparent: true,
        alphaTest: 0.3,
        side: THREE.DoubleSide,
        roughness: 0.85,
      })
    ),
  railing: () =>
    mat('railing', () =>
      std({
        map: textures.railing(),
        transparent: true,
        alphaTest: 0.4,
        side: THREE.DoubleSide,
        roughness: 0.5,
        metalness: 0.6,
      })
    ),
  hedge: () => mat('hedge', () => std({ map: textures.hedge(), roughness: 0.95 })),
  interior: () =>
    mat('interior', () =>
      std({ map: textures.cafeInterior(), emissive: 0xffffff, emissiveMap: textures.cafeInterior(), emissiveIntensity: 0.55, roughness: 0.9 })
    ),
};

// small indirection so M.sign can lazily pull from the texture module
let _signFn = null;
export function registerSignProvider(fn) {
  _signFn = fn;
}
function requireSign(i) {
  return _signFn ? _signFn(i) : null;
}

/* ---------------------------------------------------------------- helpers */
/** Add a mesh with shadow flags in one call. */
export function add(parent, mesh, { cast = true, receive = true } = {}) {
  mesh.castShadow = cast;
  mesh.receiveShadow = receive;
  parent.add(mesh);
  return mesh;
}

export function boxMesh(w, h, d, material, x = 0, y = 0, z = 0, parent = null) {
  const m = new THREE.Mesh(box(w, h, d), material);
  m.position.set(x, y, z);
  if (parent) add(parent, m);
  return m;
}

export function cylMesh(rt, rb, h, seg, material, x = 0, y = 0, z = 0, parent = null) {
  const m = new THREE.Mesh(cyl(rt, rb, h, seg), material);
  m.position.set(x, y, z);
  if (parent) add(parent, m);
  return m;
}

/** Long thin box between two 3D points (pipes, cables, poles, scaffolding). */
const _up = new THREE.Vector3(0, 1, 0);
export function beam(a, b, radius, material, parent, seg = 6) {
  const dir = new THREE.Vector3().subVectors(b, a);
  const len = dir.length();
  const m = new THREE.Mesh(cyl(radius, radius, len, seg), material);
  m.position.copy(a).addScaledVector(dir, 0.5);
  m.quaternion.setFromUnitVectors(_up, dir.normalize());
  if (parent) add(parent, m);
  return m;
}

/** Instanced prop batcher: call add() a lot, then commit() once. */
export class Instancer {
  constructor(geometry, material, { cast = true, receive = true, dynamic = false } = {}) {
    this.geometry = geometry;
    this.material = material;
    this.items = [];
    this.cast = cast;
    this.receive = receive;
    this.dynamic = dynamic;
  }

  add(position, rotationY = 0, scale = 1, quaternion = null) {
    this.items.push({ position, rotationY, scale, quaternion });
    return this;
  }

  addMatrix(matrix) {
    this.items.push({ matrix: matrix.clone() });
    return this;
  }

  commit(parent) {
    if (!this.items.length) return null;
    const inst = new THREE.InstancedMesh(this.geometry, this.material, this.items.length);
    const dummy = new THREE.Object3D();
    const col = new THREE.Color();
    this.items.forEach((it, i) => {
      if (it.matrix) {
        inst.setMatrixAt(i, it.matrix);
      } else {
        dummy.position.copy(it.position);
        dummy.rotation.set(0, it.rotationY, 0);
        if (it.quaternion) dummy.quaternion.copy(it.quaternion);
        const s = it.scale;
        if (s && s.isVector3) dummy.scale.copy(s);
        else dummy.scale.setScalar(s || 1);
        dummy.updateMatrix();
        inst.setMatrixAt(i, dummy.matrix);
      }
    });
    if (this.colors) {
      this.colors.forEach((c, i) => {
        col.set(c);
        inst.setColorAt(i, col);
      });
      inst.instanceColor.needsUpdate = true;
    }
    inst.castShadow = this.cast;
    inst.receiveShadow = this.receive;
    inst.instanceMatrix.needsUpdate = true;
    inst.frustumCulled = !this.dynamic;
    inst.computeBoundingSphere();
    parent.add(inst);
    return inst;
  }
}

/** Merge a list of {geometry, matrix} into one BufferGeometry (manual, no deps). */
export function mergeParts(parts) {
  let totalVerts = 0;
  const prepared = parts.map(({ geometry, matrix }) => {
    const g = geometry.index ? geometry.toNonIndexed() : geometry.clone();
    if (matrix) g.applyMatrix4(matrix);
    totalVerts += g.attributes.position.count;
    return g;
  });
  const pos = new Float32Array(totalVerts * 3);
  const nor = new Float32Array(totalVerts * 3);
  const uv = new Float32Array(totalVerts * 2);
  let o = 0;
  for (const g of prepared) {
    const p = g.attributes.position.array;
    const n = g.attributes.normal ? g.attributes.normal.array : null;
    const u = g.attributes.uv ? g.attributes.uv.array : null;
    const count = g.attributes.position.count;
    pos.set(p, o * 3);
    if (n) nor.set(n, o * 3);
    if (u) uv.set(u, o * 2);
    o += count;
    g.dispose();
  }
  const merged = new THREE.BufferGeometry();
  merged.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  merged.setAttribute('normal', new THREE.BufferAttribute(nor, 3));
  merged.setAttribute('uv', new THREE.BufferAttribute(uv, 2));
  merged.computeBoundingSphere();
  return merged;
}

/** Convenience: one mesh from many parts. */
export function mergedMesh(parts, material, parent, opts = {}) {
  const g = mergeParts(parts);
  const m = new THREE.Mesh(g, material);
  if (parent) add(parent, m, opts);
  return m;
}

/** Shadow-casting alpha-tested foliage should not block the sun fully. */
export function tint(mat, hex) {
  const m = mat.clone();
  m.color = new THREE.Color(hex);
  return m;
}

export function disposeKit() {
  for (const g of geoCache.values()) g.dispose();
  geoCache.clear();
  for (const m of matCache.values()) {
    m.map?.dispose?.();
    m.dispose?.();
  }
  matCache.clear();
}
