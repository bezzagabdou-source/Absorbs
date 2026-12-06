/**
 * ALGER HOMTI — the city itself.
 *
 * Everything in Bab El Oued, the Casbah, the market and the café plaza is
 * assembled through CityBuilder, which batches geometry by material:
 *   • 6 shared façade atlases → all street faces in 6 draw calls
 *   • plaster cores merged per colour, roofs/parapets/balconies merged
 *   • AC units, dishes, water tanks, laundry and lamps instanced
 *
 * The result looks hand-built but costs a few dozen draw calls, which is what
 * keeps a 4 GB phone at 60 fps with ULTRA shadows.
 */

import * as THREE from 'three';
import { rng, pick, clamp } from '../core/math.js';
import { heightAt, insideRoad, BLOCKS, ROADS } from './terrain.js';
import { box, cyl, plane, M, add, mat, mergedMesh } from './kit.js';
import { textures, facade as facadeTex, mural as muralTex, shopSign, SIGN_COUNT } from './textures.js';
import {
  buildAC,
  buildDish,
  buildWaterTank,
  buildPalm,
  buildTree,
  buildBush,
  buildBench,
  buildCafeTable,
  buildCafeChair,
  buildParasol,
  buildMarketStall,
  buildTrafficLight,
  streetPlate,
} from '../entities/models.js';

const FACADE_VARIANTS = 6;

/** A deck mesh whose mosaic/cobble tiles keep a real-world scale. */
function deckMesh(w, d, baseMat, tile) {
  const m = baseMat.clone();
  if (m.map) {
    m.map = m.map.clone();
    m.map.needsUpdate = true;
    m.map.repeat.set(Math.max(2, Math.round(w / tile)), Math.max(2, Math.round(d / tile)));
  }
  const mesh = new THREE.Mesh(plane(w, d), m);
  mesh.rotation.x = -Math.PI / 2;
  mesh.receiveShadow = true;
  return mesh;
}
const MURAL_VARIANTS = 6;

/* ============================================================ CityBuilder */
class CityBuilder {
  constructor(parent) {
    this.parent = parent;
    this.batches = new Map(); // key -> { material, parts: [] }
    this.instances = new Map(); // key -> { geometry, material, items: [] }
  }

  /** Merge one geometry transformed by `matrix` into the batch for `material`. */
  part(key, material, geometry, matrix) {
    if (!this.batches.has(key)) this.batches.set(key, { material, parts: [] });
    this.batches.get(key).parts.push({ geometry, matrix: matrix ? matrix.clone() : null });
  }

  /** Queue an instanced copy (cheap for repeated props). */
  instance(key, geometry, material, matrix, opts = {}) {
    if (!this.instances.has(key)) {
      this.instances.set(key, { geometry, material, items: [], cast: opts.cast !== false, receive: opts.receive !== false });
    }
    this.instances.get(key).items.push(matrix.clone());
  }

  commit() {
    for (const [, b] of this.batches) {
      if (!b.parts.length) continue;
      const mesh = mergedMesh(b.parts, b.material, this.parent);
      mesh.castShadow = true;
      mesh.receiveShadow = true;
      mesh.matrixAutoUpdate = false;
      mesh.updateMatrix();
    }
    const dummy = new THREE.Object3D();
    for (const [, inst] of this.instances) {
      if (!inst.items.length) continue;
      const im = new THREE.InstancedMesh(inst.geometry, inst.material, inst.items.length);
      inst.items.forEach((m, i) => im.setMatrixAt(i, m));
      im.castShadow = inst.cast;
      im.receiveShadow = inst.receive;
      im.instanceMatrix.needsUpdate = true;
      im.computeBoundingSphere();
      this.parent.add(im);
    }
    this.batches.clear();
    this.instances.clear();
  }
}

const _m = new THREE.Matrix4();
const _q = new THREE.Quaternion();
const _v = new THREE.Vector3();
const _s = new THREE.Vector3(1, 1, 1);
function trs(x, y, z, ry = 0, sx = 1, sy = 1, sz = 1) {
  _q.setFromAxisAngle(new THREE.Vector3(0, 1, 0), ry);
  return _m.compose(_v.set(x, y, z), _q, _s.set(sx, sy, sz)).clone();
}

/* ---------------------------------------------------------- façade atlases */
function sharedFacadeMaterials() {
  const list = [];
  const specs = [
    { floors: 5, bays: 3 },
    { floors: 6, bays: 4 },
    { floors: 4, bays: 3 },
    { floors: 7, bays: 5 },
    { floors: 3, bays: 2 },
    { floors: 8, bays: 4 },
  ];
  specs.forEach((sp, i) => {
    const tex = facadeTex(17 + i * 13, sp);
    list.push(new THREE.MeshStandardMaterial({ map: tex, roughness: 0.9, metalness: 0.02 }));
  });
  return list;
}

/* ------------------------------------------------------------- one building */
function addBuilding(builder, facades, opts) {
  const { x, z, w, d, floors, seed, streetSide = 'z-', variant } = opts;
  const r = rng(seed);
  const floorH = 3.1;
  const h = floors * floorH + 1.0;
  const baseY = Math.min(heightAt(x - w / 2, z - d / 2), heightAt(x + w / 2, z + d / 2), heightAt(x, z));

  // core shell (only visible from above/sides after the façade quads go on)
  const coreColor = pick(r, ['#e6dcc6', '#ded2ba', '#e9e2d0', '#d8c8ae', '#e5d6bb']);
  builder.part(`core:${coreColor}`, M.plaster(coreColor), box(w, h, d), trs(x, baseY + h / 2, z));

  // façade quads on all four sides (shared atlas → few materials)
  const mat = facades[variant % facades.length];
  const sides = [
    { w: w, rot: 0, dx: 0, dz: d / 2 + 0.03 },
    { w: w, rot: Math.PI, dx: 0, dz: -d / 2 - 0.03 },
    { w: d, rot: Math.PI / 2, dx: w / 2 + 0.03, dz: 0 },
    { w: d, rot: -Math.PI / 2, dx: -w / 2 - 0.03, dz: 0 },
  ];
  for (const s of sides) {
    const g = new THREE.PlaneGeometry(s.w, h);
    // keep the texture aspect sane on very wide/tall faces
    builder.part(
      `facade:${variant % facades.length}`,
      mat,
      g,
      trs(x + s.dx, baseY + h / 2, z + s.dz, s.rot)
    );
  }

  // roof slab + parapet
  builder.part('roof', M.concrete(), box(w + 0.4, 0.3, d + 0.4), trs(x, baseY + h + 0.15, z));
  const parMat = M.plaster('#d9cfb8');
  builder.part('parapet', parMat, box(w, 0.9, 0.22), trs(x, baseY + h + 0.75, z + d / 2));
  builder.part('parapet', parMat, box(w, 0.9, 0.22), trs(x, baseY + h + 0.75, z - d / 2));
  builder.part('parapet', parMat, box(0.22, 0.9, d), trs(x + w / 2, baseY + h + 0.75, z));
  builder.part('parapet', parMat, box(0.22, 0.9, d), trs(x - w / 2, baseY + h + 0.75, z));

  // balconies + iron railings on the street side
  const axis = streetSide[0];
  const sign = streetSide[1] === '-' ? -1 : 1;
  const len = axis === 'x' ? d : w;
  const nBal = Math.max(1, Math.floor((axis === 'x' ? d : w) / 4));
  for (let f = 1; f < floors; f++) {
    for (let b = 0; b < nBal; b++) {
      if (r() > 0.55) continue;
      const t = (b + 0.5) / nBal - 0.5;
      const off = (axis === 'x' ? w / 2 : d / 2) + 0.5;
      const bx = axis === 'x' ? x + sign * off : x + t * len;
      const bz = axis === 'x' ? z + t * len : z + sign * off;
      const y = baseY + f * floorH - 0.25;
      builder.part('balcony', M.concrete(), box(axis === 'x' ? 1.3 : 2.0, 0.13, axis === 'x' ? 2.0 : 1.3), trs(bx, y, bz));
      const rail = plane(2.0, 0.85);
      builder.part(
        'rail',
        M.railing(),
        rail,
        trs(
          bx + (axis === 'x' ? sign * 0.62 : 0),
          y + 0.45,
          bz + (axis === 'z' ? sign * 0.62 : 0),
          axis === 'x' ? (sign > 0 ? Math.PI / 2 : -Math.PI / 2) : sign > 0 ? 0 : Math.PI
        )
      );
    }
  }

  // rooftop clutter → instanced props (AC, dish, tank, laundry)
  const acGeo = new THREE.BoxGeometry(0.85, 0.55, 0.32);
  const acCount = Math.floor(r() * 3);
  for (let i = 0; i < acCount; i++) {
    const f = 1 + Math.floor(r() * Math.max(1, floors - 1));
    const off = (axis === 'x' ? w / 2 : d / 2) + 0.2;
    const t = (r() - 0.5) * len * 0.75;
    const px = axis === 'x' ? x + sign * off : x + t;
    const pz = axis === 'x' ? z + t : z + sign * off;
    builder.instance(
      'ac',
      acGeo,
      M.plaster('#e4e2da'),
      trs(px, baseY + f * floorH + 0.9, pz, axis === 'x' ? (sign > 0 ? Math.PI / 2 : -Math.PI / 2) : sign > 0 ? 0 : Math.PI),
      { receive: false }
    );
  }
  if (r() > 0.3) {
    builder.instance('tank', cyl(0.6, 0.6, 1.1, 10), M.plaster('#2b3a40'),
      trs(x + (r() - 0.5) * w * 0.5, baseY + h + 1.2, z + (r() - 0.5) * d * 0.5, r() * 3));
  }
  for (let i = 0; i < Math.floor(r() * 3); i++) {
    builder.instance('dish', new THREE.SphereGeometry(0.42, 10, 8, 0, 6.28, 0, 1.1), M.plaster('#dcdad2'),
      trs(x + (r() - 0.5) * w * 0.8, baseY + h + 0.9, z + (r() - 0.5) * d * 0.8, r() * 6.28));
  }

  return {
    type: 'AABB',
    minX: x - w / 2,
    maxX: x + w / 2,
    minZ: z - d / 2,
    maxZ: z + d / 2,
    height: baseY + h,
  };
}

/* ------------------------------------------------------------------ murals */
function addMural(builder, { x, z, w = 12, h = 7, rotY = 0, seed = 1 }) {
  const variant = seed % MURAL_VARIANTS;
  const m = new THREE.MeshStandardMaterial({ map: muralTex(variant + 1), roughness: 0.92 });
  builder.part(`mural:${variant}`, m, box(w, h, 0.45), trs(x, heightAt(x, z) + h / 2, z, rotY));
  builder.part('muralCap', M.concrete(), box(w + 0.3, 0.22, 0.7), trs(x, heightAt(x, z) + h + 0.1, z, rotY));
  return { x, z, w, h };
}

/* --------------------------------------------------------------- shopfronts */
function addShop(builder, { x, z, rotY = 0, index = 0, width = 4.4 }) {
  const y = heightAt(x, z);
  const sin = Math.sin(rotY);
  const cos = Math.cos(rotY);
  const at = (lx, lz) => [x + lx * cos + lz * sin, z - lx * sin + lz * cos];
  const [fx, fz] = at(0, 0);

  builder.part('shopFrame', M.wood(0x2a2118), box(width, 3.0, 0.22), trs(fx, y + 1.5, fz, rotY));

  // lit interior card
  builder.part('shopGlow', M.interior(), plane(width - 0.5, 2.1), trs(fx + sin * 0.13, y + 1.25, fz + cos * 0.13, rotY));

  // fascia sign
  const signMat = new THREE.MeshStandardMaterial({
    map: shopSign(index),
    roughness: 0.55,
    emissive: 0xffffff,
    emissiveMap: shopSign(index),
    emissiveIntensity: 0.6,
  });
  builder.part(`sign:${index % SIGN_COUNT}`, signMat, plane(width + 0.4, (width + 0.4) / 4),
    trs(fx + sin * 0.15, y + 3.15, fz + cos * 0.15, rotY));

  // awning
  const awnMat = new THREE.MeshStandardMaterial({
    color: pick(rng(index + 3), [0xb03a2e, 0x14503c, 0x1c3f6e, 0xc96a1b]),
    roughness: 0.9,
    side: THREE.DoubleSide,
  });
  const [ax, az] = at(0, 0.7);
  builder.part('awning', awnMat, box(width, 0.07, 1.4), trs(ax, y + 3.6, az, rotY));
}

/* ================================================================== CASBAH */
function addCasbahAlley(builder, facades, { x, z, rotY = 0, length = 40, width = 3.2, seed = 3 }) {
  const r = rng(seed);
  const cos = Math.cos(rotY);
  const sin = Math.sin(rotY);
  const baseY = heightAt(x, z);
  // cobbled floor
  builder.part('casbahFloor', M.cobble(), plane(width + 1.4, length), trs(x, baseY + 0.03, z, rotY));

  let cursor = 0;
  let side = -1;
  let i = 0;
  while (cursor < length) {
    const bw = 6 + r() * 6;
    const bd = 5 + r() * 4;
    const lz = cursor + bw / 2 - length / 2;
    const lx = side * (width / 2 + bd / 2 + 0.2);
    const wx = x + lx * cos + lz * sin;
    const wz = z - lx * sin + lz * cos;
    addBuilding(builder, facades, {
      x: wx,
      z: wz,
      w: bd,
      d: bw,
      floors: 2 + Math.floor(r() * 3),
      seed: seed + i * 17,
      streetSide: side < 0 ? 'x+' : 'x-',
      variant: (seed + i) % FACADE_VARIANTS,
    });
    // cantilevered ghorfa over the alley
    if (r() > 0.5) {
      builder.part('ghorfa', M.plaster('#e2d5b8'), box(width + 0.4, 2.2, 3),
        trs(x + 0 * cos + lz * sin, baseY + 3.6, z - 0 * sin + lz * cos, rotY));
    }
    cursor += bw + 0.8 + r() * 2;
    side *= -1;
    i++;
  }

  // arch at the head of the alley
  const [ax, az] = [x + (length / 2) * sin, z + (length / 2) * cos];
  builder.part('casbahArch', M.limestone(), box(width + 3, 4.2, 1.1), trs(ax, heightAt(ax, az) + 2.1, az, rotY));
}

/** Stepped Casbah stairway (walkable ramp; the player's ground probe handles it). */
function addStairs(builder, { x, z, rotY = 0, steps = 18, width = 4 }) {
  const rise = 0.26;
  const run = 0.95;
  const baseY = heightAt(x, z);
  const cos = Math.cos(rotY);
  const sin = Math.sin(rotY);
  for (let i = 0; i < steps; i++) {
    const lz = (i + 0.5) * run;
    builder.part('stairSteps', M.rubble(), box(width, rise * (i + 1), run + 0.02), trs(
      x + lz * sin, baseY + (rise * (i + 1)) / 2, z + lz * cos, rotY));
  }
  return { x, z, rotY, steps, rise, run, width, baseY };
}

/* =================================================================== MOSQUE */
function addMosque(builder, { x, z, scale = 1 }) {
  const base = heightAt(x, z);
  const R = (dx, dy, dz, ry, geo, m) => builder.part(m === 'zellige' ? m : `mosque:${m}`, mat(`mosqueMat:${m}`, () => new THREE.MeshStandardMaterial({
    color: m === 'white' ? 0xf6f1e2 : m === 'dome' ? 0x1f8f7a : 0xf2efe6,
    roughness: m === 'dome' ? 0.35 : 0.78,
    metalness: m === 'dome' ? 0.45 : 0.02,
    emissive: m === 'dome' ? 0x0a2e26 : 0x000000,
    emissiveIntensity: m === 'dome' ? 0.5 : 0,
  })), geo, trs(x + dx * scale, base + dy * scale, z + dz * scale, ry || 0, scale, scale, scale));
  const Z = (dx, dy, dz, geo) => builder.part('mosque:zellige', M.zellige(), geo, trs(x + dx * scale, base + dy * scale, z + dz * scale, 0, scale, scale, scale));
  const G = (dx, dy, dz, geo) => builder.part('mosque:gold', M.gold(), geo, trs(x + dx * scale, base + dy * scale, z + dz * scale, 0, scale, scale, scale));

  // hall + roof
  R(0, 4.5, 0, 0, box(24, 9, 18), 'white');
  R(0, 9.2, 0, 0, box(25, 0.5, 19), 'white');
  // entrance façade texture
  const faceMat = new THREE.MeshStandardMaterial({ map: textures.mosqueFacade(), roughness: 0.75 });
  builder.part('mosqueFace', faceMat, plane(24, 9), trs(x, base + 4.5 * scale, z + 9.05 * scale, 0, scale, scale, scale));

  // arcade
  for (let i = -2; i <= 2; i++) {
    R(i * 5, 2.1, 14, 0, cyl(0.42, 0.46, 4.2, 10), 'white');
    builder.part('mosque:arch', mat('mosqueArch', () => new THREE.MeshStandardMaterial({ color: 0xf6f1e2, roughness: 0.8 })),
      new THREE.TorusGeometry(2.1, 0.26, 5, 12, Math.PI), trs(x + i * 5 * scale, base + 4.2 * scale, z + 14 * scale, 0, scale, scale, scale));
  }
  Z(0, 6.1, 14, box(26, 0.4, 4.4));

  // dome + ribs + drum
  builder.part('mosque:dome', mat('mosqueMat:dome', () => new THREE.MeshStandardMaterial({ color: 0x1f8f7a, roughness: 0.35, metalness: 0.45, emissive: 0x0a2e26, emissiveIntensity: 0.5 })),
    new THREE.SphereGeometry(6.2, 24, 14, 0, 6.28, 0, Math.PI / 2), trs(x, base + 9.4 * scale, z, 0, scale, scale, scale));
  Z(0, 9.4, 0, cyl(6.3, 6.5, 1.2, 20));
  for (let i = 0; i < 8; i++) {
    const a = (i / 8) * Math.PI;
    G(0, 9.45, 0, new THREE.TorusGeometry(6.2, 0.1, 4, 12, Math.PI));
  }
  G(0, 16.4, 0, new THREE.ConeGeometry(0.42, 2.4, 8));

  // minaret (square, tapering)
  let y = 9;
  const secs = [[5.2, 16], [4.3, 6], [3.4, 5], [2.6, 4]];
  secs.forEach(([half, hgt], i) => {
    const g = box(half * 2, hgt, half * 2);
    if (i % 2) Z(-16, y + hgt / 2, 0, g);
    else R(-16, y + hgt / 2, 0, 0, g, 'white');
    if (i < secs.length - 1) {
      R(-16, y + hgt, 0, 0, box(half * 2 + 1.2, 0.35, half * 2 + 1.2), 'white');
      builder.part('mosqueRail', M.railing(), box(half * 2 + 1.0, 0.8, half * 2 + 1.0), trs(x - 16 * scale, base + (y + hgt + 0.5) * scale, z, 0, scale, scale, scale));
    }
    y += hgt;
  });
  builder.part('mosque:dome', mat('mosqueMat:dome', () => new THREE.MeshStandardMaterial({ color: 0x1f8f7a, roughness: 0.35, metalness: 0.45, emissive: 0x0a2e26, emissiveIntensity: 0.5 })),
    new THREE.SphereGeometry(2.9, 16, 10, 0, 6.28, 0, Math.PI / 2), trs(x - 16 * scale, base + y * scale, z, 0, scale, scale, scale));
  G(-16, y + 3.6, 0, new THREE.ConeGeometry(0.3, 2.0, 8));

  // floodlights
  [-1, 1].forEach((s) => {
    const light = new THREE.Mesh(new THREE.SphereGeometry(0.3, 8, 6), M.emissive(0xffe6a8, 3.4));
    light.position.set(x + s * 13 * scale, base + 2.2, z + 12 * scale);
    light.castShadow = false;
    builder.parent.add(light);
    const pl = new THREE.PointLight(0xffdca0, 26, 34, 2);
    pl.position.copy(light.position);
    builder.parent.add(pl);
  });

  return [{ type: 'AABB', minX: x - 13 * scale, maxX: x + 13 * scale, minZ: z - 10 * scale, maxZ: z + 17 * scale, height: base + 12 }];
}

/* ==================================================================== CITY */
let SECTION = 'init';
const sec = (name) => {
  SECTION = name;
};
try {
  // (section marker is read by the caller's catch below)
} catch {}

export function buildCity(parent, preset) {
  try {
    return buildCityInner(parent, preset);
  } catch (e) {
    e.message = `[section:${SECTION}] ${e.message}`;
    throw e;
  }
}

function buildCityInner(parent, preset) {
  const group = new THREE.Group();
  group.name = 'city';
  parent.add(group);
  const builder = new CityBuilder(group);
  const facades = sharedFacadeMaterials();
  const colliders = [];
  const interactables = [];
  const crowdSpots = [];

  sec('blocks');
  // open plazas kept clear of buildings (café terrace + souk)
  const CAFE_PLAZA = { x0: -132, z0: 2, x1: -78, z1: 44 };
  const SOUK_PLAZA = { x0: -54, z0: 2, x1: -2, z1: 44 };
  const inPlaza = (x, z, p) => x > p.x0 && x < p.x1 && z > p.z0 && z < p.z1;
  /* ---------------- Bab El Oued grid ---------------- */
  let seedCounter = 1;
  for (const [x0, z0, x1, z1] of BLOCKS) {
    let sx = x0;
    while (sx < x1 - 4) {
      const r0 = rng(seedCounter * 977 + Math.floor(sx));
      const bw = Math.min(10 + r0() * 9, x1 - sx - 1);
      let sz = z0;
      while (sz < z1 - 4) {
        const r1 = rng(seedCounter * 733 + Math.floor(sz));
        const bd = Math.min(9 + r1() * 10, z1 - sz - 1);
        if (bw < 5 || bd < 5) break;
        const bx = sx + bw / 2;
        const bz = sz + bd / 2;
        if (!insideRoad(bx, bz, 3.5) && !inPlaza(bx, bz, CAFE_PLAZA) && !inPlaza(bx, bz, SOUK_PLAZA)) {
          const floors = 3 + Math.floor(r1() * 4) + (Math.abs(bz) < 20 ? 1 : 0);
          colliders.push(
            addBuilding(builder, facades, {
              x: bx,
              z: bz,
              w: bw,
              d: bd,
              floors,
              seed: seedCounter++,
              streetSide: r1() > 0.5 ? 'z-' : 'x+',
              variant: seedCounter % FACADE_VARIANTS,
            })
          );
        }
        sz += bd + 1.4 + r1() * 2.4;
      }
      sx += bw + 1.4 + r0() * 2.4;
    }
  }

  /* ---------------- shops, murals ---------------- */
  sec('shops');
  const shopSpots = [
    [-64, -20, Math.PI / 2], [-64, 30, Math.PI / 2], [12, -30, -Math.PI / 2], [12, 20, -Math.PI / 2],
    [-110, -8, 0], [-30, -8, Math.PI], [40, 54, 0], [-120, 54, 0], [-64, 78, Math.PI / 2], [30, -68, 0],
  ];
  shopSpots.forEach(([x, z, rot], i) => addShop(builder, { x, z, rotY: rot, index: i % SIGN_COUNT, width: 4.4 }));

  sec('murals');
  const murals = [];
  for (const [x, z, rot, w, h] of [
    [-40, -6, Math.PI, 14, 7.5],
    [64, 12, -Math.PI / 2, 12, 6.5],
    [-150, 30, Math.PI / 2, 10, 6],
    [96, -40, Math.PI, 11, 7],
    [178, 20, -Math.PI / 2, 9, 5.5],
    [-198, 118, 0, 12, 6.5],
  ]) {
    murals.push(addMural(builder, { x, z, w, h, rotY: rot, seed: murals.length + 1 }));
  }

  /* ---------------- Casbah ---------------- */
  sec('casbah');
  addStairs(builder, { x: 136, z: 30, rotY: -Math.PI / 2, steps: 22, width: 4.2 });
  addStairs(builder, { x: 162, z: 30, rotY: -Math.PI / 2, steps: 18, width: 3.6 });
  addStairs(builder, { x: 196, z: 10, rotY: -Math.PI / 2, steps: 16, width: 3.2 });
  addCasbahAlley(builder, facades, { x: 148, z: -40, rotY: 0, length: 46, width: 3.4, seed: 61 });
  addCasbahAlley(builder, facades, { x: 190, z: -70, rotY: 0, length: 38, width: 3.0, seed: 67 });

  const cr = rng(4242);
  for (let i = 0; i < 16; i++) {
    const x = 104 + cr() * 116;
    const z = -88 + cr() * 146;
    if (insideRoad(x, z, 4)) continue;
    if (Math.hypot(x - 148, z + 40) < 10 || Math.hypot(x - 190, z + 70) < 10) continue;
    colliders.push(
      addBuilding(builder, facades, {
        x, z,
        w: 7 + cr() * 7,
        d: 7 + cr() * 7,
        floors: 2 + Math.floor(cr() * 3),
        seed: 500 + i,
        streetSide: cr() > 0.5 ? 'z+' : 'x-',
        variant: i % FACADE_VARIANTS,
      })
    );
  }

  /* ---------------- mosque ---------------- */
  sec('mosque');
  colliders.push(...addMosque(builder, { x: 140, z: -12 }));
  interactables.push({ kind: 'mosque', x: 140, z: 6, radius: 12, label: 'جامع المرابطين', prompt: 'ادخل الجامع' });

  /* ---------------- café plaza (real props: only 3 shared materials) ---------------- */
  sec('cafe');
  const cafeBase = { x: -104, z: 24 };
  const plazaY = heightAt(cafeBase.x, cafeBase.z);
  // sits clearly above the sidewalk plate (0.11) so it never z-fights
  const deck = deckMesh(50, 40, M.plaza(), 2.0);
  deck.position.set(cafeBase.x, plazaY + 0.22, cafeBase.z);
  group.add(deck);

  const cr2 = rng(777);
  for (let i = 0; i < 9; i++) {
    const tx = cafeBase.x + (cr2() - 0.5) * 32;
    const tz = cafeBase.z + (cr2() - 0.5) * 22;
    const table = buildCafeTable(i);
    table.position.set(tx, heightAt(tx, tz) + 0.22, tz);
    group.add(table);
    crowdSpots.push({ x: tx, z: tz, sit: true });
    const nChairs = 2 + Math.floor(cr2() * 2);
    for (let k = 0; k < nChairs; k++) {
      const a = (k / nChairs) * 6.28 + cr2();
      const chair = buildCafeChair(a + Math.PI);
      chair.position.set(tx + Math.cos(a) * 0.78, heightAt(tx, tz) + 0.22, tz + Math.sin(a) * 0.78);
      group.add(chair);
    }
    if (i % 3 === 0) {
      const p = buildParasol(i % 2 ? 0xf0e6cf : 0x14503c);
      p.position.set(tx + 1.2, heightAt(tx, tz) + 0.22, tz + 0.9);
      group.add(p);
    }
  }
  colliders.push(
    addBuilding(builder, facades, { x: cafeBase.x - 20, z: cafeBase.z + 12, w: 22, d: 16, floors: 3, seed: 991, streetSide: 'z-', variant: 2 })
  );
  interactables.push({ kind: 'cafe', x: cafeBase.x, z: cafeBase.z, radius: 14, label: 'مقهى الفلاح', prompt: 'اجلس واشرب قهوة' });

  /* ---------------- market ---------------- */
  sec('market');
  const marketSpot = { x: -26, z: 24 };
  const mDeck = deckMesh(50, 40, M.cobble(), 2.2);
  mDeck.position.set(marketSpot.x, heightAt(marketSpot.x, marketSpot.z) + 0.22, marketSpot.z);
  group.add(mDeck);
  for (let i = 0; i < 8; i++) {
    const sx = marketSpot.x - 14 + (i % 4) * 9 + (cr2() - 0.5) * 1.5;
    const sz = marketSpot.z - 7 + Math.floor(i / 4) * 15 + (cr2() - 0.5) * 2;
    const stall = buildMarketStall(pick(cr2, [0xc0392b, 0x1c6b3f, 0x1c3f6e, 0xb8860b]), 0xf5ead4);
    stall.position.set(sx, heightAt(sx, sz) + 0.22, sz);
    stall.rotation.y = Math.PI;
    group.add(stall);
    crowdSpots.push({ x: sx, z: sz + 1.6, stand: true });
  }
  interactables.push({ kind: 'market', x: marketSpot.x, z: marketSpot.z, radius: 16, label: 'سوق الفلاح', prompt: 'تسوّق في السوق' });

  /* ---------------- lamps (instanced) ---------------- */
  sec('lamps');
  const lampPositions = [];
  for (const r of ROADS) {
    const len = Math.abs(r.to - r.from);
    const n = Math.max(2, Math.floor(len / 28));
    for (let i = 0; i <= n; i++) {
      const t = r.from + (i / n) * (r.to - r.from);
      const side = i % 2 ? 1 : -1;
      const off = r.width / 2 + 2.2;
      const x = r.dir === 'x' ? t : r.at + side * off;
      const z = r.dir === 'x' ? r.at + side * off : t;
      lampPositions.push({ x, z, rot: r.dir === 'x' ? Math.PI / 2 : 0 });
    }
  }
  const poleGeo = cyl(0.055, 0.1, 5.4, 7);
  const poleMat = new THREE.MeshStandardMaterial({ color: 0x2b3238, metalness: 0.7, roughness: 0.45 });
  const headGeo = new THREE.SphereGeometry(0.24, 8, 6, 0, 6.28, 0, Math.PI / 1.7);
  const headMat = new THREE.MeshStandardMaterial({ color: 0xfff0c8, emissive: 0xffe0a0, emissiveIntensity: 2.6 });
  for (const lp of lampPositions) {
    const gy = heightAt(lp.x, lp.z);
    builder.instance('lampPole', poleGeo, poleMat, trs(lp.x, gy + 2.7, lp.z), { receive: false });
    builder.instance('lampHead', headGeo, headMat, trs(lp.x, gy + 5.35, lp.z, lp.rot), { cast: false, receive: false });
  }

  /* ---------------- trees & bushes ---------------- */
  sec('trees');
  const tr = rng(1234);
  const treeGroup = new THREE.Group();
  group.add(treeGroup);
  let treeCount = 0;
  for (let i = 0; i < 40 && treeCount < 26; i++) {
    const x = -190 + tr() * 360;
    const z = -100 + tr() * 220;
    if (insideRoad(x, z, 5)) continue;
    if (Math.hypot(x - cafeBase.x, z - cafeBase.z) < 18) continue;
    if (Math.hypot(x - marketSpot.x, z - marketSpot.z) < 16) continue;
    const y = heightAt(x, z);
    if (tr() > 0.5) {
      const p = buildPalm(6 + tr() * 5, x * 0.1);
      p.position.set(x, y, z);
      p.rotation.y = x;
      treeGroup.add(p);
    } else {
      const t2 = buildTree(5 + tr() * 3, Math.floor(Math.abs(x)));
      t2.position.set(x, y, z);
      treeGroup.add(t2);
    }
    treeCount++;
  }
  for (let i = 0; i < 8; i++) {
    const x = -232 + i * 14;
    const palm = buildPalm(9 + (i % 3), i);
    palm.position.set(x, heightAt(x, 148), 148);
    treeGroup.add(palm);
    const palm2 = buildPalm(10 + (i % 2), i + 3);
    palm2.position.set(x, heightAt(x, 212), 212);
    treeGroup.add(palm2);
  }

  /* ---------------- benches, bins, traffic lights, plates ---------------- */
  sec('props');
  const BENCHES = [[-92, -2, 0], [-70, 44, Math.PI / 2], [-20, 44, 0], [-92, 58, Math.PI], [118, -30, 0]];
  for (const [bx, bz, rot] of BENCHES) {
    const bench = buildBench();
    bench.position.set(bx, heightAt(bx, bz), bz);
    bench.rotation.y = rot;
    group.add(bench);
    crowdSpots.push({ x: bx, z: bz, sit: true });
  }
  const binGeo = box(0.5, 0.78, 0.5);
  for (const [bx, bz] of [[-100, -60], [-30, -60], [40, -60], [-100, 20], [-30, 70], [40, 20], [-160, 50]]) {
    builder.instance('bin', binGeo, M.plaster('#24603f'), trs(bx, heightAt(bx, bz) + 0.4, bz), { receive: false });
  }
  for (const [tx, tz] of [[-64, -68], [12, -8], [-64, -8], [-146, 54]]) {
    const tl = buildTrafficLight();
    tl.position.set(tx + 9, heightAt(tx + 9, tz + 9), tz + 9);
    group.add(tl);
  }
  for (const [x, z, ar, fr] of [
    [-62, 18, 'شارع باب الوادي', 'Bd Bab El Oued'],
    [-6, 0, 'شارع ديدوش مراد', 'Didouche Mourad'],
    [122, -30, 'زقاق القصبة', 'Impasse de la Casbah'],
  ]) {
    const p = streetPlate(ar, fr);
    p.position.set(x + 2.4, heightAt(x, z) + 2.6, z);
    group.add(p);
  }

  builder.commit();

  /* ---------------- distant skyline (unlit-cheap, no shadows) ---------------- */
  sec('skyline');
  const skyline = new THREE.Group();
  group.add(skyline);
  const sr = rng(8080);
  const skyGeo = box(1, 1, 1);
  const skyMat = new THREE.MeshLambertMaterial({ color: 0xd6ccb8 });
  const skyInst = new THREE.InstancedMesh(skyGeo, skyMat, 110);
  const dmy = new THREE.Object3D();
  let k = 0;
  for (let i = 0; i < 220 && k < 110; i++) {
    const a = sr() * Math.PI * 2;
    const rad = 250 + sr() * 210;
    const x = Math.cos(a) * rad;
    const z = Math.sin(a) * rad + 20;
    if (z < -135) continue;
    // never drop skyline blocks onto the memorial esplanade / Casbah hill
    if (Math.hypot(x + 176, z - 182) < 120) continue;
    if (Math.hypot(x - 155, z + 10) < 110) continue;
    const h = 7 + sr() * 26;
    dmy.position.set(x, heightAt(x, z) + h / 2 - 1, z);
    dmy.scale.set(8 + sr() * 14, h, 8 + sr() * 14);
    dmy.rotation.y = sr();
    dmy.updateMatrix();
    skyInst.setMatrixAt(k++, dmy.matrix);
  }
  skyInst.count = k;
  skyInst.instanceMatrix.needsUpdate = true;
  skyInst.castShadow = false;
  skyInst.receiveShadow = false;
  skyline.add(skyInst);

  return {
    group,
    colliders,
    interactables,
    crowdSpots,
    murals,
    cafeSpot: cafeBase,
    marketSpot,
    mosqueSpot: { x: 140, z: -12 },
  };
}
