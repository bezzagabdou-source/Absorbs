/**
 * ALGER HOMTI — the city itself.
 *
 * Generates Bab El Oued's colonial grid street by street (facades baked into
 * canvas textures, real 3D balconies, AC units, rooftop water tanks and dishes),
 * the Casbah as a stepped hillside of blind alleys, the El Jedid mosque, the
 * popular café plaza, the El Fellah market, street murals and all of the
 * street furniture that makes Algiers read as Algiers.
 *
 * Everything is seeded and deterministic: the city is identical on every run.
 */

import * as THREE from 'three';
import { rng, pick, clamp, smoothstep } from '../core/math.js';
import { heightAt, normalAt, insideRoad, BLOCKS, ZONES, ROADS } from './terrain.js';
import { box, cyl, sphere, plane, M, add, mat, Instancer, mergedMesh } from './kit.js';
import { textures, facade as facadeTex, mural as muralTex, shopSign, SIGN_COUNT } from './textures.js';
import {
  buildAC,
  buildDish,
  buildWaterTank,
  buildPalm,
  buildTree,
  buildBush,
  buildStreetLamp,
  buildBench,
  buildCafeTable,
  buildCafeChair,
  buildParasol,
  buildMarketStall,
  buildTrashBin,
  buildTrafficLight,
  streetPlate,
} from '../entities/models.js';

/* ------------------------------------------------------------------ helpers */
function facadeMat(seed, floors, bays, opts = {}) {
  const tex = facadeTex(seed, { floors, bays, mural: opts.mural });
  return new THREE.MeshStandardMaterial({
    map: tex,
    roughness: 0.9,
    metalness: 0.02,
    side: THREE.FrontSide,
  });
}

function placeOnTerrain(mesh, x, z, yOffset = 0) {
  const y = heightAt(x, z);
  mesh.position.set(x, y + yOffset, z);
  return mesh;
}

/** A colonial block: one box per street-facing side, walls textured. */
function colonialBuilding(parent, opts) {
  const {
    x,
    z,
    w, // along x
    d, // along z
    floors = 5,
    seed = 1,
    streetSide = 'z-',
    style = 'colonial',
  } = opts;
  const r = rng(seed);
  const floorH = 3.1;
  const h = floors * floorH + 1.0;
  const baseY = Math.min(heightAt(x - w / 2, z - d / 2), heightAt(x + w / 2, z + d / 2), heightAt(x, z));
  const group = new THREE.Group();

  // structural shell (inner core hidden by facades)
  const core = new THREE.Mesh(box(w, h, d), M.plaster(pick(r, ['#e6dcc6', '#ded2ba', '#e9e2d0', '#d8c8ae'])));
  core.position.set(0, h / 2, 0);
  core.receiveShadow = true;
  core.castShadow = true;
  group.add(core);

  // street-facing facade quads
  const bays = Math.max(3, Math.round((streetSide.endsWith('-x') || streetSide.endsWith('+x') ? d : w) / 4.2));
  const faceMat = facadeMat(seed * 3 + 1, floors, bays);
  const faceMat2 = facadeMat(seed * 5 + 7, floors, Math.max(3, bays - 1));

  const quads = [
    { dir: 'z+', w, rot: 0, off: [0, 0, d / 2 + 0.02], m: faceMat },
    { dir: 'z-', w, rot: Math.PI, off: [0, 0, -d / 2 - 0.02], m: faceMat2 },
    { dir: 'x+', w: d, rot: Math.PI / 2, off: [w / 2 + 0.02, 0, 0], m: faceMat2 },
    { dir: 'x-', w: d, rot: -Math.PI / 2, off: [-w / 2 - 0.02, 0, 0], m: faceMat },
  ];
  for (const q of quads) {
    const face = new THREE.Mesh(plane(q.w, h), q.m);
    face.position.set(...q.off);
    face.rotation.y = q.rot;
    face.position.y = h / 2;
    face.receiveShadow = true;
    group.add(face);
  }

  // roof slab + parapet
  const roof = new THREE.Mesh(box(w, 0.3, d), M.concrete());
  roof.position.y = h + 0.15;
  roof.receiveShadow = true;
  roof.castShadow = true;
  group.add(roof);
  const parMat = M.plaster('#d9cfb8');
  [[0, 0, d / 2], [0, 0, -d / 2], [w / 2, 0, 0], [-w / 2, 0, 0]].forEach(([px, , pz], i) => {
    const pw = i < 2 ? w : d;
    const p = new THREE.Mesh(box(i < 2 ? w : 0.25, 0.9, i < 2 ? 0.25 : d), parMat);
    p.position.set(px, h + 0.75, pz);
    p.castShadow = true;
    p.receiveShadow = true;
    group.add(p);
  });

  // balconies on the street side
  const streetAxis = streetSide[0];
  const streetSign = streetSide[1] === '-' ? -1 : 1;
  const len = streetAxis === 'x' ? d : w;
  const nBal = Math.max(1, Math.floor(bays / 2));
  for (let f = 1; f < floors; f++) {
    for (let b = 0; b < nBal; b++) {
      if (r() > 0.62) continue;
      const t = (b + 0.5) / nBal - 0.5;
      const off = (streetAxis === 'x' ? w / 2 : d / 2) + 0.55;
      const bx = streetAxis === 'x' ? streetSign * off : t * len;
      const bz = streetAxis === 'x' ? t * len : streetSign * off;
      const slab = new THREE.Mesh(box(streetAxis === 'x' ? 1.5 : 2.2, 0.12, streetAxis === 'x' ? 2.2 : 1.5), M.concrete());
      slab.position.set(bx, f * floorH - 0.3, bz);
      slab.castShadow = true;
      slab.receiveShadow = true;
      group.add(slab);
      const rail = new THREE.Mesh(plane(streetAxis === 'x' ? 2.2 : 2.2, 0.85), M.railing());
      rail.position.set(bx + (streetAxis === 'x' ? streetSign * 0.7 : 0), f * floorH + 0.15, bz + (streetAxis === 'z' ? streetSign * 0.7 : 0));
      rail.rotation.y = streetAxis === 'x' ? (streetSign > 0 ? Math.PI / 2 : -Math.PI / 2) : streetSign > 0 ? 0 : Math.PI;
      group.add(rail);
    }
  }

  // AC units climbing the wall
  const acCount = Math.floor(r() * 4);
  for (let i = 0; i < acCount; i++) {
    const ac = buildAC();
    const f = 1 + Math.floor(r() * (floors - 1));
    const off = (streetAxis === 'x' ? w / 2 : d / 2) + 0.18;
    const t = (r() - 0.5) * len * 0.8;
    if (streetAxis === 'x') {
      ac.position.set(streetSign * off, f * floorH + 0.9, t);
      ac.rotation.y = streetSign > 0 ? Math.PI / 2 : -Math.PI / 2;
    } else {
      ac.position.set(t, f * floorH + 0.9, streetSign * off);
      ac.rotation.y = streetSign > 0 ? 0 : Math.PI;
    }
    ac.scale.setScalar(0.9);
    group.add(ac);
  }

  // rooftop clutter
  if (r() > 0.25) {
    const tank = buildWaterTank();
    tank.position.set((r() - 0.5) * w * 0.5, h + 0.3, (r() - 0.5) * d * 0.5);
    tank.scale.setScalar(0.8 + r() * 0.3);
    group.add(tank);
  }
  for (let i = 0; i < Math.floor(r() * 3); i++) {
    const dish = buildDish();
    dish.position.set((r() - 0.5) * w * 0.8, h + 0.3, (r() - 0.5) * d * 0.8);
    dish.rotation.y = r() * 6.28;
    group.add(dish);
  }
  // rooftop laundry lines
  if (r() > 0.5) {
    const lineMat = new THREE.MeshStandardMaterial({ color: 0xcccccc, roughness: 0.9 });
    for (let i = 0; i < 5; i++) {
      const cloth = new THREE.Mesh(plane(0.5, 0.7), new THREE.MeshStandardMaterial({ color: pick(r, [0xe0574c, 0xf2f0e8, 0x4c74e0, 0xf3d34c]), roughness: 0.95, side: THREE.DoubleSide }));
      cloth.position.set((r() - 0.5) * w * 0.7, h + 1.6 + r() * 0.2, (r() - 0.5) * d * 0.2);
      cloth.rotation.y = r() * 3;
      group.add(cloth);
    }
  }

  group.position.set(x, baseY, z);
  parent.add(group);

  // collision box in world space
  return {
    type: 'AABB',
    minX: x - w / 2,
    maxX: x + w / 2,
    minZ: z - d / 2,
    maxZ: z + d / 2,
    height: baseY + h,
    group,
  };
}

/** A mural-painted wall as its own slab, standing in front of a façade. */
function muralWall(parent, { x, z, w = 12, h = 7, rotY = 0, seed = 1 }) {
  const m = new THREE.Group();
  const wall = new THREE.Mesh(box(w, h, 0.5), new THREE.MeshStandardMaterial({ map: muralTex(seed), roughness: 0.92 }));
  wall.position.y = h / 2;
  wall.castShadow = true;
  wall.receiveShadow = true;
  m.add(wall);
  // coping
  const cap = new THREE.Mesh(box(w + 0.3, 0.22, 0.8), M.concrete());
  cap.position.y = h + 0.1;
  cap.castShadow = true;
  m.add(cap);
  m.position.set(x, heightAt(x, z), z);
  m.rotation.y = rotY;
  parent.add(m);
  return m;
}

/** Street-level shop front: fascia sign + glowing interior + awning. */
function shopFront(parent, { x, z, rotY = 0, index = 0, width = 4.2 }) {
  const g = new THREE.Group();
  const y = heightAt(x, z);
  const frame = new THREE.Mesh(box(width, 3.0, 0.22), M.wood(0x2a2118));
  frame.position.y = 1.5;
  frame.castShadow = true;
  frame.receiveShadow = true;
  g.add(frame);
  const glow = new THREE.Mesh(plane(width - 0.5, 2.1), M.interior());
  glow.position.set(0, 1.25, 0.13);
  g.add(glow);
  const signMat = new THREE.MeshStandardMaterial({
    map: shopSign(index),
    roughness: 0.55,
    emissive: 0xffffff,
    emissiveMap: shopSign(index),
    emissiveIntensity: 0.55,
  });
  const sign = new THREE.Mesh(plane(width + 0.4, (width + 0.4) / 4), signMat);
  sign.position.set(0, 3.1, 0.14);
  g.add(sign);
  // awning
  const awn = new THREE.Mesh(box(width, 0.08, 1.4), new THREE.MeshStandardMaterial({ color: pick(rng(index + 3), [0xb03a2e, 0x14503c, 0x1c3f6e, 0xc96a1b]), roughness: 0.9, side: THREE.DoubleSide }));
  awn.position.set(0, 3.6, 0.7);
  awn.rotation.x = -0.12;
  awn.castShadow = true;
  g.add(awn);
  g.position.set(x, y, z);
  g.rotation.y = rotY;
  parent.add(g);
  return g;
}

/* ================================================================== CASBAH */

/** Stepped Casbah stairway: real geometry, walkable by the player. */
function casbahStairs(parent, { x, z, rotY = 0, steps = 14, width = 4 }) {
  const g = new THREE.Group();
  const stone = M.rubble();
  const parts = [];
  const rise = 0.28;
  const run = 0.9;
  for (let i = 0; i < steps; i++) {
    const geo = box(width, rise * (i + 1), run);
    const m = new THREE.Matrix4().makeTranslation(0, (rise * (i + 1)) / 2, i * run);
    parts.push({ geometry: box(width, rise * (i + 1), run + 0.02), matrix: m });
  }
  const merged = mergedMesh(parts, stone, g);
  merged.castShadow = true;
  merged.receiveShadow = true;

  // flanking Casbah houses
  const r = rng(Math.floor(x * 7 + z));
  [[-1, 0], [1, 0]].forEach(([side], idx) => {
    const hw = 9;
    const hd = steps * run + 2;
    const b = colonialBuilding(g, {
      x: side * (width / 2 + hw / 2 + 0.4),
      z: hd / 2 - 1,
      w: hw,
      d: hd,
      floors: 2 + Math.floor(r() * 2),
      seed: Math.floor(x * 13 + z * 3 + idx * 17),
      streetSide: side < 0 ? 'x+' : 'x-',
    });
    b.isLocal = true;
  });
  // steps themselves should not block movement — register as walkable ramp
  g.position.set(x, heightAt(x, z), z);
  g.rotation.y = rotY;
  parent.add(g);
  return { group: g, walk: { x, z, rotY, steps, width, rise, run } };
}

/** Narrow Casbah alley with overhanging upper storeys (the "ghorfas"). */
function casbahAlley(parent, { x, z, rotY = 0, length = 40, width = 3.2, seed = 3 }) {
  const g = new THREE.Group();
  const r = rng(seed);
  const floor = new THREE.Mesh(plane(width + 1.6, length, 1, Math.max(2, Math.floor(length / 5))), M.cobble());
  floor.rotation.x = -Math.PI / 2;
  const fp = floor.geometry.attributes.position;
  for (let i = 0; i < fp.count; i++) {
    const lz = fp.getZ(i);
    const wz = z + (rotY === 0 ? lz : -lz);
    fp.setY(i, Math.max(0, heightAt(x, wz) - heightAt(x, z)) + 0.02);
  }
  fp.needsUpdate = true;
  floor.geometry.computeVertexNormals();
  floor.position.y = 0.02;
  floor.receiveShadow = true;
  g.add(floor);

  let cursor = 0;
  let side = -1;
  while (cursor < length) {
    const bw = 6 + r() * 6;
    const bd = 5 + r() * 4;
    const floors = 2 + Math.floor(r() * 3);
    const b = colonialBuilding(g, {
      x: side * (width / 2 + bd / 2 + 0.2),
      z: cursor + bw / 2 - length / 2,
      w: bd,
      d: bw,
      floors,
      seed: seed + Math.floor(cursor * 3 + side * 11),
      streetSide: side < 0 ? 'x+' : 'x-',
    });
    // overhanging room (typical Casbah cantilever)
    if (r() > 0.45) {
      const oh = new THREE.Mesh(box(width + 0.4, 2.4, 3), M.plaster('#e2d5b8'));
      oh.position.set(0, 3.6, cursor + bw / 2 - length / 2);
      oh.castShadow = true;
      oh.receiveShadow = true;
      g.add(oh);
    }
    cursor += bw + 0.6 + r() * 2;
    side *= -1;
  }

  // archway at the head of the alley
  const archBase = new THREE.Mesh(box(width + 3, 4.2, 1.2), M.limestone());
  archBase.position.set(0, 2.1, length / 2);
  archBase.castShadow = true;
  archBase.receiveShadow = true;
  g.add(archBase);
  const hole = new THREE.Mesh(new THREE.TorusGeometry(width / 2, 0.5, 6, 14, Math.PI), M.plaster('#efe4c8'));
  hole.position.set(0, 3.1, length / 2 + 0.62);
  g.add(hole);

  g.position.set(x, heightAt(x, z - length / 2), z);
  g.rotation.y = rotY;
  parent.add(g);
  return g;
}

/* ================================================================== MOSQUE */

/** El Jedid-style mosque: square minaret, ribbed dome, arcaded courtyard. */
function buildMosque(parent, { x, z, scale = 1 }) {
  const g = new THREE.Group();
  const base = heightAt(x, z);
  const stone = M.limestone();
  const whitePlaster = mat('mosquePlaster', () => new THREE.MeshStandardMaterial({ color: 0xf6f1e2, roughness: 0.8 }));

  // main hall
  const hall = new THREE.Mesh(box(24, 9, 18), whitePlaster);
  hall.position.y = 4.5;
  add(g, hall);
  const hallRoof = new THREE.Mesh(box(25, 0.5, 19), M.concrete());
  hallRoof.position.y = 9.2;
  add(g, hallRoof);

  // façade with entrance arch (from the texture atelier)
  const faceMat = new THREE.MeshStandardMaterial({ map: textures.mosqueFacade(), roughness: 0.75 });
  const front = new THREE.Mesh(plane(24, 9), faceMat);
  front.position.set(0, 4.5, 9.02);
  g.add(front);

  // courtyard arcade
  for (let i = -2; i <= 2; i++) {
    const col = new THREE.Mesh(cyl(0.42, 0.46, 4.2, 10), stone);
    col.position.set(i * 5, 2.1, 14);
    add(g, col);
    const arch = new THREE.Mesh(new THREE.TorusGeometry(2.1, 0.28, 6, 12, Math.PI), whitePlaster);
    arch.position.set(i * 5, 4.2, 14);
    g.add(arch);
  }
  const arcadeRoof = new THREE.Mesh(box(26, 0.4, 4.4), M.zellige());
  arcadeRoof.position.set(0, 6.1, 14);
  add(g, arcadeRoof);

  // ribbed dome
  const domeMat = new THREE.MeshStandardMaterial({ color: 0x1f8f7a, roughness: 0.35, metalness: 0.45, emissive: 0x0a2e26, emissiveIntensity: 0.5 });
  const dome = new THREE.Mesh(new THREE.SphereGeometry(6.2, 26, 16, 0, 6.28, 0, Math.PI / 2), domeMat);
  dome.position.y = 9.4;
  add(g, dome);
  for (let i = 0; i < 10; i++) {
    const a = (i / 10) * Math.PI * 2;
    const rib = new THREE.Mesh(new THREE.TorusGeometry(6.2, 0.11, 4, 14, Math.PI), M.gold());
    rib.rotation.set(Math.PI / 2, 0, a);
    rib.position.y = 9.42;
    g.add(rib);
  }
  const drum = new THREE.Mesh(cyl(6.3, 6.5, 1.2, 24), M.zellige());
  drum.position.y = 9.4;
  add(g, drum);
  const finial = new THREE.Mesh(new THREE.ConeGeometry(0.42, 2.4, 8), M.gold());
  finial.position.y = 16.4;
  add(g, finial);
  const crescent = new THREE.Mesh(new THREE.TorusGeometry(0.5, 0.1, 5, 12, 4.2), M.gold());
  crescent.position.y = 17.9;
  crescent.rotation.z = -0.7;
  g.add(crescent);

  // minaret
  const minSec = [
    [5.2, 5.4, 16],
    [4.3, 4.5, 6],
    [3.4, 3.6, 5],
    [2.6, 2.8, 4],
  ];
  let y = 9;
  minSec.forEach(([rt, rb, hgt], i) => {
    const seg = new THREE.Mesh(box(rt * 2, hgt, rb * 2), i % 2 ? M.zellige() : whitePlaster);
    seg.position.set(-16, y + hgt / 2, 0);
    add(g, seg);
    // balcony
    if (i < minSec.length - 1) {
      const bal = new THREE.Mesh(box(rt * 2 + 1.2, 0.35, rb * 2 + 1.2), M.concrete());
      bal.position.set(-16, y + hgt, 0);
      add(g, bal);
      const rail = new THREE.Mesh(box(rt * 2 + 1.0, 0.8, rb * 2 + 1.0), M.railing());
      rail.position.set(-16, y + hgt + 0.5, 0);
      rail.material = M.railing();
      g.add(rail);
    }
    y += hgt;
  });
  const mDome = new THREE.Mesh(new THREE.SphereGeometry(2.9, 18, 12, 0, 6.28, 0, Math.PI / 2), domeMat);
  mDome.position.set(-16, y, 0);
  add(g, mDome);
  const mFinial = new THREE.Mesh(new THREE.ConeGeometry(0.3, 2.0, 8), M.gold());
  mFinial.position.set(-16, y + 3.6, 0);
  add(g, mFinial);
  const mCrescent = new THREE.Mesh(new THREE.TorusGeometry(0.55, 0.1, 5, 12, 4.2), M.gold());
  mCrescent.position.set(-16, y + 5.2, 0);
  mCrescent.rotation.z = -0.6;
  g.add(mCrescent);

  // floodlights
  [-1, 1].forEach((s) => {
    const light = new THREE.Mesh(sphere(0.3, 8, 6), M.emissive(0xffe6a8, 3.2));
    light.position.set(s * 13, 1.4, 12);
    g.add(light);
    const pl = new THREE.PointLight(0xffdca0, 22, 30, 2);
    pl.position.set(s * 13, 2.0, 12);
    g.add(pl);
  });

  g.position.set(x, base, z);
  g.scale.setScalar(scale);
  parent.add(g);
  return {
    group: g,
    colliders: [{ type: 'AABB', minX: x - 13 * scale, maxX: x + 13 * scale, minZ: z - 10 * scale, maxZ: z + 17 * scale, height: base + 12 }],
  };
}

/* ================================================================== CITY */

export function buildCity(parent, preset) {
  const group = new THREE.Group();
  group.name = 'city';
  parent.add(group);
  const colliders = [];
  const interactables = [];
  const murals = [];
  const lamps = [];
  const crowdSpots = [];

  /* ---------------- Bab El Oued colonial grid ---------------- */
  let seedCounter = 1;
  for (const [x0, z0, x1, z1] of BLOCKS) {
    const w = x1 - x0;
    const d = z1 - z0;
    const cx = (x0 + x1) / 2;
    const cz = (z0 + z1) / 2;
    let sx = x0;
    while (sx < x1 - 3) {
      let sz = z0;
      const bw = Math.min(9 + rng(seedCounter)() * 8, x1 - sx - 1);
      while (sz < z1 - 3) {
        const r = rng(seedCounter * 977 + Math.floor(sz));
        const bd = Math.min(9 + r() * 9, z1 - sz - 1);
        if (bw < 4 || bd < 4) break;
        const bx = sx + bw / 2;
        const bz = sz + bd / 2;
        if (!insideRoad(bx, bz, 3)) {
          const floors = 3 + Math.floor(r() * 4);
          // the tallest blocks sit on the avenue corners
          const c = colonialBuilding(group, {
            x: bx,
            z: bz,
            w: bw,
            d: bd,
            floors: Math.abs(bz - -8) < 20 ? floors + 1 : floors,
            seed: seedCounter++,
            streetSide: r() > 0.5 ? 'z-' : 'x+',
          });
          colliders.push(c);
        }
        sz += bd + 1.2 + r() * 2.2;
      }
      sx += bw + 1.2 + rng(seedCounter)() * 2.2;
    }
  }

  /* ---------------- street-side shop fronts + cafés ---------------- */
  const shopSpots = [
    [-64, -20, Math.PI / 2],
    [-64, 30, Math.PI / 2],
    [12, -30, -Math.PI / 2],
    [12, 20, -Math.PI / 2],
    [-110, -8, 0],
    [-30, -8, Math.PI],
    [40, 54, 0],
    [-120, 54, 0],
    [-64, 78, Math.PI / 2],
    [30, -68, 0],
  ];
  shopSpots.forEach(([x, z, rot], i) => {
    shopFront(group, { x, z, rotY: rot, index: i % SIGN_COUNT, width: 4.4 });
  });

  /* ---------------- murals ---------------- */
  const muralSpots = [
    [-40, -8, Math.PI, 14, 7.5, 3],
    [64, 12, -Math.PI / 2, 12, 6.5, 5],
    [-150, 30, Math.PI / 2, 10, 6, 7],
    [96, -40, Math.PI, 11, 7, 11],
    [178, 20, -Math.PI / 2, 9, 5.5, 13],
    [-200, 120, 0, 12, 6.5, 17],
  ];
  for (const [x, z, rot, w, h, seed] of muralSpots) {
    const m = muralWall(group, { x, z, w, h, rotY: rot, seed });
    murals.push(m);
  }

  /* ---------------- Casbah ---------------- */
  const casbahGroup = new THREE.Group();
  group.add(casbahGroup);
  // stairs climbing the ridge — three flights
  const stairRuns = [
    { x: 136, z: 30, rotY: -Math.PI / 2, steps: 22, width: 4.2 },
    { x: 160, z: 30, rotY: -Math.PI / 2, steps: 18, width: 3.6 },
    { x: 196, z: 10, rotY: -Math.PI / 2, steps: 16, width: 3.2 },
  ];
  for (const s of stairRuns) {
    const st = casbahStairs(casbahGroup, s);
    // stair colliders: a smooth ramp is handled by the player's ground probe
  }
  // alleys
  casbahAlley(casbahGroup, { x: 148, z: -40, rotY: 0, length: 46, width: 3.4, seed: 61 });
  casbahAlley(casbahGroup, { x: 190, z: -70, rotY: 0, length: 38, width: 3.0, seed: 67 });

  // Casbah houses on the upper terraces
  const cr = rng(4242);
  for (let i = 0; i < 22; i++) {
    const x = 100 + cr() * 120;
    const z = -90 + cr() * 150;
    if (insideRoad(x, z, 4)) continue;
    if (Math.hypot(x - 148, z + 40) < 8) continue;
    if (Math.hypot(x - 190, z + 70) < 8) continue;
    const w = 7 + cr() * 7;
    const d = 7 + cr() * 7;
    const c = colonialBuilding(casbahGroup, {
      x,
      z,
      w,
      d,
      floors: 2 + Math.floor(cr() * 3),
      seed: 500 + i,
      streetSide: cr() > 0.5 ? 'z+' : 'x-',
    });
    colliders.push(c);
  }

  /* ---------------- mosque ---------------- */
  const mosque = buildMosque(group, { x: 140, z: -12 });
  colliders.push(...mosque.colliders);
  interactables.push({ kind: 'mosque', x: 140, z: 6, radius: 12, label: 'جامع المرابطين', prompt: 'ادخل الجامع' });

  /* ---------------- popular café plaza ---------------- */
  const cafeBase = { x: -104, z: 24 };
  const plazaY = heightAt(cafeBase.x, cafeBase.z);
  const plazaDeck = new THREE.Mesh(plane(46, 34), M.plaza());
  plazaDeck.rotation.x = -Math.PI / 2;
  plazaDeck.position.set(cafeBase.x, plazaY + 0.12, cafeBase.z);
  plazaDeck.receiveShadow = true;
  group.add(plazaDeck);

  const cafeGroup = new THREE.Group();
  group.add(cafeGroup);
  const cr2 = rng(777);
  for (let i = 0; i < 9; i++) {
    const tx = cafeBase.x + (cr2() - 0.5) * 34;
    const tz = cafeBase.z + (cr2() - 0.5) * 24;
    const table = buildCafeTable(i);
    table.position.set(tx, heightAt(tx, tz) + 0.12, tz);
    cafeGroup.add(table);
    const nChairs = 2 + Math.floor(cr2() * 2);
    for (let k = 0; k < nChairs; k++) {
      const a = (k / nChairs) * 6.28 + cr2();
      const chair = buildCafeChair(a + Math.PI);
      chair.position.set(tx + Math.cos(a) * 0.78, heightAt(tx, tz) + 0.12, tz + Math.sin(a) * 0.78);
      cafeGroup.add(chair);
    }
    crowdSpots.push({ x: tx, z: tz, sit: true });
  }
  for (let i = 0; i < 4; i++) {
    const px = cafeBase.x + (cr2() - 0.5) * 30;
    const pz = cafeBase.z + (cr2() - 0.5) * 22;
    const p = buildParasol(i % 2 ? 0xf0e6cf : 0x14503c);
    p.position.set(px, heightAt(px, pz) + 0.12, pz);
    cafeGroup.add(p);
  }
  // café building itself
  colliders.push(
    colonialBuilding(group, { x: cafeBase.x - 20, z: cafeBase.z + 12, w: 22, d: 16, floors: 3, seed: 991, streetSide: 'z-' })
  );
  interactables.push({ kind: 'cafe', x: cafeBase.x, z: cafeBase.z, radius: 14, label: 'مقهى الفلاح', prompt: 'اجلس واشرب قهوة' });

  /* ---------------- El Fellah market ---------------- */
  const marketBase = { x: -26, z: 24 };
  const mDeck = new THREE.Mesh(plane(48, 36), M.cobble());
  mDeck.rotation.x = -Math.PI / 2;
  mDeck.position.set(marketBase.x, heightAt(marketBase.x, marketBase.z) + 0.1, marketBase.z);
  mDeck.receiveShadow = true;
  group.add(mDeck);
  const mGroup = new THREE.Group();
  group.add(mGroup);
  const mr = rng(313);
  for (let i = 0; i < 10; i++) {
    const sx = marketBase.x - 16 + (i % 5) * 8 + (mr() - 0.5) * 1.5;
    const sz = marketBase.z - 8 + Math.floor(i / 5) * 16 + (mr() - 0.5) * 2;
    const stall = buildMarketStall(pick(mr, [0xc0392b, 0x1c6b3f, 0x1c3f6e, 0xb8860b]), 0xf5ead4);
    stall.position.set(sx, heightAt(sx, sz) + 0.1, sz);
    stall.rotation.y = mr() > 0.5 ? Math.PI : Math.PI;
    mGroup.add(stall);
    crowdSpots.push({ x: sx, z: sz + 1.6, stand: true });
  }
  interactables.push({ kind: 'market', x: marketBase.x, z: marketBase.z, radius: 16, label: 'سوق الفلاح', prompt: 'تسوّق في السوق' });

  /* ---------------- street furniture, lamps, trees ---------------- */
  const lampPositions = [];
  for (const r of ROADS) {
    const len = Math.abs(r.to - r.from);
    const n = Math.floor(len / 26);
    for (let i = 0; i <= n; i++) {
      const t = r.from + (i / Math.max(1, n)) * (r.to - r.from);
      const side = i % 2 ? 1 : -1;
      const off = r.width / 2 + 2.2;
      const x = r.dir === 'x' ? t : r.at + side * off;
      const z = r.dir === 'x' ? r.at + side * off : t;
      lampPositions.push({ x, z, dir: r.dir, side });
    }
  }
  const lampTemplate = buildStreetLamp();
  const lampInst = new Instancer(lampTemplate.children[0].geometry, lampTemplate.children[0].material, { receive: false });
  // (lamp pole instancing)
  const poleGeo = cyl(0.055, 0.085, 5.4, 8);
  const poleMatL = new THREE.MeshStandardMaterial({ color: 0x2b3238, metalness: 0.7, roughness: 0.45 });
  const lampInstancer = new Instancer(poleGeo, poleMatL);
  const headGeo = new THREE.SphereGeometry(0.22, 8, 6, 0, 6.28, 0, Math.PI / 1.6);
  const headMat = new THREE.MeshStandardMaterial({ color: 0xfff0c8, emissive: 0xffe0a0, emissiveIntensity: 2.4 });
  const headInstancer = new Instancer(headGeo, headMat, { cast: false });
  const armGeo = cyl(0.04, 0.04, 1.5, 6);
  const armInstancer = new Instancer(armGeo, poleMatL);
  const dmy = new THREE.Object3D();
  for (const lp of lampPositions) {
    const gy = heightAt(lp.x, lp.z);
    dmy.position.set(lp.x, gy + 2.7, lp.z);
    dmy.rotation.set(0, 0, 0);
    dmy.updateMatrix();
    lampInstancer.addMatrix(dmy.matrix);
    dmy.position.set(lp.x + (lp.dir === 'z' ? lp.side * 0.55 : 0), gy + 5.3, lp.z + (lp.dir === 'x' ? lp.side * 0.55 : 0));
    dmy.rotation.set(0, 0, lp.dir === 'z' ? (lp.side > 0 ? -Math.PI / 2.2 : Math.PI / 2.2) : 0);
    dmy.rotation.z = lp.dir === 'x' ? (lp.side > 0 ? Math.PI / 2.2 : -Math.PI / 2.2) : dmy.rotation.z;
    dmy.updateMatrix();
    armInstancer.addMatrix(dmy.matrix);
    dmy.position.set(lp.x + (lp.dir === 'z' ? lp.side * 1.15 : 0), gy + 5.2, lp.z + (lp.dir === 'x' ? lp.side * 1.15 : 0));
    dmy.rotation.set(Math.PI, 0, 0);
    dmy.updateMatrix();
    headInstancer.addMatrix(dmy.matrix);
    lampPositions.lamps = true;
  }
  lampInstancer.commit(group);
  armInstancer.commit(group);
  headInstancer.commit(group);

  /* ---------------- trees ---------------- */
  const tr = rng(1234);
  const treeSpots = [];
  for (let i = 0; i < 46; i++) {
    const x = -190 + tr() * 360;
    const z = -100 + tr() * 220;
    if (insideRoad(x, z, 5)) continue;
    treeSpots.push({ x, z, palm: tr() > 0.55, h: 5 + tr() * 5 });
  }
  // the Maqam esplanade is lined with palms
  for (let i = 0; i < 14; i++) {
    const t = i / 13;
    treeSpots.push({ x: -235 + t * 90, z: 148, palm: true, h: 9 + (i % 3) });
    treeSpots.push({ x: -235 + t * 90, z: 214, palm: true, h: 10 + (i % 2) });
  }
  const treeGroup = new THREE.Group();
  group.add(treeGroup);
  for (const t of treeSpots) {
    const y = heightAt(t.x, t.z);
    if (t.palm) {
      const p = buildPalm(t.h, t.x * 0.1);
      p.position.set(t.x, y, t.z);
      p.rotation.y = t.x;
      treeGroup.add(p);
    } else {
      const tr2 = buildTree(t.h * 0.8, Math.floor(t.x));
      tr2.position.set(t.x, y, t.z);
      treeGroup.add(tr2);
    }
  }
  // bushes along the memorial hill
  for (let i = 0; i < 40; i++) {
    const x = -240 + tr() * 120;
    const z = 140 + tr() * 110;
    const b = buildBush(i, new THREE.Color().setHSL(0.28, 0.4, 0.28 + tr() * 0.1).getHex());
    b.position.set(x, heightAt(x, z), z);
    b.scale.setScalar(0.8 + tr() * 0.8);
    group.add(b);
  }

  /* ---------------- benches, bins, traffic lights ---------------- */
  const binst = new Instancer(box(0.5, 0.75, 0.5), new THREE.MeshStandardMaterial({ color: 0x24603f, metalness: 0.3, roughness: 0.7 }));
  for (const bp of [[-100, -60], [-30, -60], [40, -60], [-100, 20], [-30, 70], [40, 20], [-160, 50], [-200, 60]]) {
    binst.add(new THREE.Vector3(bp[0], heightAt(bp[0], bp[1]) + 0.38, bp[1]), Math.random() * 3);
  }
  binst.commit(group);

  for (const [bx, bz, rot] of [[-92, 10, 0], [-70, 40, Math.PI / 2], [-20, 40, 0], [-92, 60, Math.PI], [120, -30, 0]]) {
    const bench = buildBench();
    bench.position.set(bx, heightAt(bx, bz), bz);
    bench.rotation.y = rot;
    group.add(bench);
    crowdSpots.push({ x: bx, z: bz + Math.cos(rot) * 0.4, sit: true });
  }

  for (const [tx, tz] of [[-64, -68], [12, -8], [-64, -8], [-146, 54]]) {
    const tl = buildTrafficLight();
    tl.position.set(tx + 9, heightAt(tx + 9, tz + 9), tz + 9);
    group.add(tl);
  }

  /* ---------------- street plates ---------------- */
  const plates = [
    ['-64', '18', 0, 'شارع باب الوادي', 'Bd Bab El Oued'],
    ['-8', '0', 0, 'شارع ديدوش مراد', 'Didouche Mourad'],
    ['120', '-30', 0, 'زقاق القصبة', 'Impasse de la Casbah'],
  ];
  for (const [x, z, rot, ar, fr] of plates) {
    const p = streetPlate(ar, fr);
    p.position.set(Number(x) + 2.4, heightAt(Number(x), Number(z)) + 2.6, Number(z));
    p.rotation.y = rot;
    group.add(p);
  }

  /* ---------------- distant skyline (cheap, non-colliding) ---------------- */
  const skyline = new THREE.Group();
  group.add(skyline);
  const sr = rng(8080);
  for (let i = 0; i < 90; i++) {
    const a = sr() * Math.PI * 2;
    const rad = 260 + sr() * 220;
    const x = Math.cos(a) * rad;
    const z = Math.sin(a) * rad + 20;
    if (z < -140) continue;
    const h = 8 + sr() * 26;
    const w = 8 + sr() * 14;
    const b = new THREE.Mesh(box(w, h, w), M.plaster(pick(sr, ['#d9d0bc', '#e6dcc6', '#cdd4cc', '#dcd0b4'])));
    b.position.set(x, heightAt(x, z) + h / 2 - 1, z);
    b.castShadow = false;
    b.receiveShadow = false;
    skyline.add(b);
  }

  return {
    group,
    colliders,
    interactables,
    crowdSpots,
    murals,
    cafeSpot: cafeBase,
    marketSpot: marketBase,
    mosqueSpot: { x: 140, z: -12 },
  };
}
