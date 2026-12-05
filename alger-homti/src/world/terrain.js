/**
 * ALGER HOMTI — terrain, districts and road graph.
 *
 * The world is a hand-authored 640 × 640 m slice of Algiers:
 *   north  — the Bay of Algiers, the Corniche and the port breakwater
 *   centre — Bab El Oued's colonial grid (avenues, cafés, souk)
 *   east   — the Casbah hillside: stairs, blind alleys, the mosque
 *   south  — the Maqam Echahid hill and its esplanade
 *
 * `heightAt()` is analytic and shared by the renderer, the player controller,
 * the vehicles and the crowd, so nothing floats and nothing sinks.
 */

import { smoothstep, clamp, rng } from '../core/math.js';
import * as THREE from 'three';
import { plane, M, add, mergedMesh } from './kit.js';
import { textures } from './textures.js';

export const WORLD = {
  half: 320,
  seaLevel: -1.4,
  districts: [
    { id: 'corniche', name: 'الكورنيش', fr: 'Corniche', center: [0, -160], radius: 130, ambience: 'city' },
    { id: 'beo', name: 'باب الوادي', fr: 'Bab El Oued', center: [-40, 0], radius: 155, ambience: 'city' },
    { id: 'casbah', name: 'القصبة', fr: 'Casbah', center: [155, -10], radius: 130, ambience: 'casbah' },
    { id: 'maqam', name: 'مقام الشهيد', fr: 'Maqam Echahid', center: [-175, 180], radius: 130, ambience: 'city' },
    { id: 'souk', name: 'سوق الفلاح', fr: 'Marché El Fellah', center: [-28, 56], radius: 62, ambience: 'casbah' },
  ],
};

/* ------------------------------------------------------------------ hills */
function hill(x, z, cx, cz, radius, height) {
  const d = Math.hypot(x - cx, z - cz);
  return height * (1 - smoothstep(0, radius, d));
}

function ridge(x, z, cx, cz, w, height) {
  const d = Math.abs(z - cz) / w;
  return height * Math.exp(-d * d * 1.7) * (1 - smoothstep(0, 300, Math.abs(x - cx)) * 0.25);
}

/** Terrain height in metres at world (x,z). */
export function heightAt(x, z) {
  let h = 0;
  // Maqam Echahid hill (south-west) — steep, terraced
  h += hill(x, z, -175, 180, 165, 34);
  // Casbah shelf climbing east
  h += ridge(x, z, 190, -20, 150, 20);
  h += hill(x, z, 250, 30, 150, 16);
  // rise to the heights of Algiers in the south
  h += clamp((z - 70) / 240, 0, 1) * 11;
  // the ground drops to the port in the north
  h -= smoothstep(-70, -150, z) * 7;
  // organic undulation
  h += Math.sin(x * 0.041) * Math.cos(z * 0.048) * 0.6;
  h += Math.sin(x * 0.121 + 1.7) * Math.cos(z * 0.104 - 0.4) * 0.24;
  h += Math.sin((x + z) * 0.021) * 0.8;
  return h;
}

export function normalAt(x, z, eps = 0.7) {
  const hL = heightAt(x - eps, z);
  const hR = heightAt(x + eps, z);
  const hD = heightAt(x, z - eps);
  const hU = heightAt(x, z + eps);
  const nx = hL - hR;
  const nz = hD - hU;
  const ny = 2 * eps;
  const len = Math.hypot(nx, ny, nz) || 1;
  return { x: nx / len, y: ny / len, z: nz / len };
}

/* ------------------------------------------------------------------ roads */
export const ROADS = [
  { id: 'corniche', dir: 'x', at: -112, from: -240, to: 240, width: 20, name: 'طريق الكورنيش', fr: 'Corniche' },
  { id: 'av1', dir: 'z', at: -146, from: -108, to: 120, width: 16, name: 'شارع الحرية', fr: 'Rue de la Liberté' },
  { id: 'av2', dir: 'z', at: -64, from: -108, to: 120, width: 22, name: 'شارع باب الوادي', fr: 'Bd Bab El Oued' },
  { id: 'av3', dir: 'z', at: 12, from: -108, to: 120, width: 18, name: 'شارع العربي بن مهيدي', fr: "Rue Larbi Ben M'hidi" },
  { id: 'av4', dir: 'z', at: 76, from: -108, to: 62, width: 13, name: 'زقاق المشرب', fr: 'Rue du Ruisseau' },
  { id: 'st1', dir: 'x', at: -68, from: -164, to: 124, width: 18, name: 'شارع حسيبة بن بوعلي', fr: 'Rue Hassiba Ben Bouali' },
  { id: 'st2', dir: 'x', at: -8, from: -164, to: 124, width: 20, name: 'شارع ديدوش مراد', fr: 'Rue Didouche Mourad' },
  { id: 'st3', dir: 'x', at: 54, from: -164, to: 134, width: 15, name: 'شارع عبان رمضان', fr: 'Rue Abane Ramdane' },
  { id: 'st4', dir: 'x', at: 104, from: -204, to: 134, width: 16, name: 'شارع العقيد عميروش', fr: 'Rue Colonel Amirouche' },
  { id: 'cas1', dir: 'z', at: 120, from: -96, to: 72, width: 11, name: 'سوق القصبة', fr: 'Marché Casbah' },
  { id: 'cas2', dir: 'z', at: 178, from: -96, to: 72, width: 9, name: 'زقاق القصبة', fr: 'Impasse Casbah' },
  { id: 'maq1', dir: 'x', at: 156, from: -240, to: -70, width: 14, name: 'طريق المقام', fr: 'Route du Mémorial' },
  { id: 'maq2', dir: 'z', at: -236, from: -108, to: 226, width: 13, name: 'طريق المقام', fr: 'Route du Mémorial' },
];

export function insideRoad(x, z, pad = 0) {
  for (const r of ROADS) {
    if (r.dir === 'x') {
      if (x > r.from - pad && x < r.to + pad && Math.abs(z - r.at) < r.width / 2 + pad) return r;
    } else if (z > r.from - pad && z < r.to + pad && Math.abs(x - r.at) < r.width / 2 + pad) return r;
  }
  return null;
}

export const ROAD_SEGMENTS = ROADS.map((r) =>
  r.dir === 'x'
    ? { id: r.id, a: { x: r.from, z: r.at }, b: { x: r.to, z: r.at }, width: r.width }
    : { id: r.id, a: { x: r.at, z: r.from }, b: { x: r.at, z: r.to }, width: r.width }
);

export const BLOCKS = [
  [-140, -60, -74, -16],
  [-56, -60, 4, -16],
  [20, -60, 68, -16],
  [-140, 0, -74, 46],
  [-56, 0, 4, 46],
  [20, 0, 68, 46],
  [-140, 62, -74, 96],
  [-56, 62, 4, 96],
  [20, 62, 68, 96],
  [-58, -104, 4, -78],
  [20, -104, 68, -78],
  [-140, -104, -74, -78],
  [-232, -104, -154, -78],
  [-232, 0, -154, 46],
  [-232, 62, -154, 96],
];

export const ZONES = [
  { id: 'souk', x0: -54, z0: 4, x1: 2, z1: 44, kind: 'market' },
  { id: 'plaza', x0: -136, z0: 4, x1: -78, z1: 44, kind: 'cafe-plaza' },
  { id: 'maqam', x0: -238, z0: 132, x1: -112, z1: 250, kind: 'memorial' },
  { id: 'casbah', x0: 96, z0: -86, x1: 226, z1: 64, kind: 'casbah' },
];

export function districtAt(x, z) {
  let best = null;
  let bestD = Infinity;
  for (const d of WORLD.districts) {
    const dd = Math.hypot(x - d.center[0], z - d.center[1]);
    if (dd < d.radius && dd < bestD) {
      bestD = dd;
      best = d;
    }
  }
  return best || WORLD.districts[1];
}

// spawn on the middle of Rue Didouche Mourad, looking east down the avenue
// (must stay on a road: blocks are full of buildings and colliders)
export const SPAWN = { x: -96, z: -8, heading: Math.PI * 0.5 };

export const isWater = (x, z) => z < -126 || x > 252;

/* ============================================================== ground mesh */

/** Build the terrain shell: paving, beach, sea. */
export function buildGround(parent, preset) {
  const group = new THREE.Group();
  group.name = 'ground';
  parent.add(group);

  const SEG = preset.tier === 'ultra' ? 150 : preset.tier === 'high' ? 110 : preset.tier === 'medium' ? 90 : 60;
  const SIZE = 700;
  const geo = new THREE.PlaneGeometry(SIZE, SIZE, SEG, SEG);
  geo.rotateX(-Math.PI / 2);
  const pos = geo.attributes.position;
  const colors = new Float32Array(pos.count * 3);
  for (let i = 0; i < pos.count; i++) {
    const x = pos.getX(i);
    const z = pos.getZ(i);
    pos.setY(i, heightAt(x, z));
    // vertex colour is used as a *modulation* of the paving texture, not as the
    // base colour: warm stone in the city, dry grass on the memorial hill,
    // pale sand at the beach.
    const inMaqam = Math.hypot(x + 175, z - 180) < 130;
    const beach = z < -104 && z > -142;
    let r = 1.0;
    let g = 0.98;
    let b = 0.94;
    if (inMaqam) {
      r = 0.74; g = 0.78; b = 0.58; // dry grass / earth
    } else if (beach) {
      r = 1.06; g = 1.0; b = 0.86;
    }
    const n = Math.sin(x * 0.9) * Math.cos(z * 0.8) * 0.035 + Math.sin(x * 3.1 + z * 1.7) * 0.012;
    colors[i * 3] = r + n;
    colors[i * 3 + 1] = g + n;
    colors[i * 3 + 2] = b + n * 1.4;
  }
  geo.setAttribute('color', new THREE.BufferAttribute(colors, 3));
  geo.computeVertexNormals();

  // keep the city floor warm and bright: the vertex colour modulates this, so
  // a grey base colour here turns the whole map into wet asphalt.
  const groundMat = new THREE.MeshStandardMaterial({
    vertexColors: true,
    roughness: 0.9,
    metalness: 0.0,
    map: textures.paving(),
    color: 0xd9d2c4,
  });
  groundMat.map.repeat.set(56, 56);
  const ground = new THREE.Mesh(geo, groundMat);
  ground.receiveShadow = true;
  ground.castShadow = false;
  group.add(ground);

  // paved city plates so the blocks never sit on bare ground — one merged mesh
  // (15 separate plates used to cost 15 draw calls for a bit of asphalt)
  const plateMat = new THREE.MeshStandardMaterial({ map: textures.sidewalk(), color: 0xd6cebc, roughness: 0.9 });
  plateMat.map.repeat.set(1, 1);
  const plateParts = [];
  for (const [x0, z0, x1, z1] of BLOCKS) {
    const w = x1 - x0 + 6;
    const d = z1 - z0 + 6;
    const cx = (x0 + x1) / 2;
    const cz = (z0 + z1) / 2;
    const g = new THREE.PlaneGeometry(w, d, 4, 4);
    g.rotateX(-Math.PI / 2);
    const pp = g.attributes.position;
    for (let i = 0; i < pp.count; i++) {
      pp.setY(i, heightAt(cx + pp.getX(i), cz + pp.getZ(i)) + 0.11);
    }
    // real-world slab scale (≈3.5 m per texture tile) instead of one huge tile
    const uv = g.attributes.uv;
    for (let i = 0; i < uv.count; i++) uv.setXY(i, uv.getX(i) * (w / 3.5), uv.getY(i) * (d / 3.5));
    pp.needsUpdate = true;
    g.computeVertexNormals();
    g.translate(cx, 0, cz);
    plateParts.push(g);
  }
  const plates = mergedMesh(plateParts, plateMat);
  plates.receiveShadow = true;
  group.add(plates);

  /* ---- the bay */
  const sea = new THREE.Mesh(
    new THREE.PlaneGeometry(1600, 1100, 1, 1),
    new THREE.MeshStandardMaterial({
      map: textures.sea(),
      roughness: 0.12,
      metalness: 0.7,
      color: 0x62b4d6,
    })
  );
  sea.rotation.x = -Math.PI / 2;
  sea.position.set(60, WORLD.seaLevel, -620);
  sea.receiveShadow = false;
  group.add(sea);

  // beach strip between the Corniche and the water
  const beachGeo = new THREE.PlaneGeometry(560, 30, 56, 4);
  beachGeo.rotateX(-Math.PI / 2);
  const bp = beachGeo.attributes.position;
  for (let i = 0; i < bp.count; i++) {
    const x = bp.getX(i);
    const z = bp.getZ(i) - 126;
    bp.setY(i, Math.max(WORLD.seaLevel - 0.15, heightAt(x, z) - 0.05));
    bp.setZ(i, z);
  }
  beachGeo.computeVertexNormals();
  const beach = new THREE.Mesh(
    beachGeo,
    new THREE.MeshStandardMaterial({ map: textures.sand(), color: 0xd9c8a4, roughness: 0.98 })
  );
  beach.receiveShadow = true;
  group.add(beach);

  return { group, ground, sea, beach };
}

/* =============================================================== road paint */

/**
 * Roads are batched: one merged asphalt mesh, one merged sidewalk mesh, one
 * merged curb mesh and a single InstancedMesh for every painted dash and
 * zebra stripe. 13 roads previously cost ~1000 draw calls; now they cost 5.
 */
export function paintRoads(parent) {
  const group = new THREE.Group();
  group.name = 'roads';
  parent.add(group);

  const asphaltMat = M.asphalt();
  asphaltMat.map.repeat.set(3, 20);
  const walkMat = M.sidewalk();
  const curbMat = M.concrete();
  const paintMat = new THREE.MeshStandardMaterial({
    color: 0xf6f3e8,
    roughness: 0.72,
    emissive: 0x2a2a26,
    emissiveIntensity: 0.22,
  });

  const asphaltParts = [];
  const walkParts = [];
  const curbParts = [];
  const paintMats = [];

  const deckGeo = (w, len, steps) => {
    const g = new THREE.PlaneGeometry(w, len, 1, steps);
    g.rotateX(-Math.PI / 2);
    return g;
  };

  for (const r of ROADS) {
    const len = Math.abs(r.to - r.from);
    const steps = Math.max(4, Math.floor(len / 14));
    const mid = (r.from + r.to) / 2;
    const vertical = r.dir === 'z';

    // --- asphalt deck, draped to the terrain
    const deck = deckGeo(r.width, len, steps);
    const dp = deck.attributes.position;
    for (let i = 0; i < dp.count; i++) {
      const lx = dp.getX(i);
      const lz = dp.getZ(i);
      const wx = vertical ? r.at + lx : mid + lx;
      const wz = vertical ? mid + lz : r.at + lz;
      dp.setY(i, heightAt(wx, wz) + 0.07);
    }
    deck.computeVertexNormals();
    const m = new THREE.Matrix4().makeRotationY(vertical ? Math.PI / 2 : 0);
    m.setPosition(vertical ? r.at : mid, 0, vertical ? mid : r.at);
    asphaltParts.push({ geometry: deck, matrix: m });

    // --- pavements + curbs on both sides
    [-1, 1].forEach((side) => {
      const w = 3.2;
      const off = r.width / 2 + w / 2;
      const pg = deckGeo(w, len, Math.max(2, steps));
      const pp = pg.attributes.position;
      for (let i = 0; i < pp.count; i++) {
        const lx = pp.getX(i);
        const lz = pp.getZ(i);
        const wx = vertical ? r.at + side * off + lx : mid + lx;
        const wz = vertical ? mid + lz : r.at + side * off + lz;
        pp.setY(i, heightAt(wx, wz) + 0.19);
      }
      pg.computeVertexNormals();
      const pm = new THREE.Matrix4().makeRotationY(vertical ? Math.PI / 2 : 0);
      pm.setPosition(vertical ? r.at + side * off : mid, 0, vertical ? mid : r.at + side * off);
      walkParts.push({ geometry: pg, matrix: pm });

      const cg = new THREE.BoxGeometry(0.24, 0.24, len);
      const cm = new THREE.Matrix4().makeRotationY(vertical ? Math.PI / 2 : 0);
      cm.setPosition(vertical ? r.at + side * (r.width / 2 + 0.1) : mid, 0.13, vertical ? mid : r.at + side * (r.width / 2 + 0.1));
      curbParts.push({ geometry: cg, matrix: cm });
    });

    // --- dashes (instanced)
    const dashLen = 2.6;
    const gap = 3.4;
    const count = Math.floor(len / (dashLen + gap));
    for (let i = 0; i < count; i++) {
      const t = (i + 0.5) / count;
      const wx = vertical ? r.at : r.from + t * (r.to - r.from);
      const wz = vertical ? r.from + t * (r.to - r.from) : r.at;
      const mm = new THREE.Matrix4().makeRotationY(vertical ? Math.PI / 2 : 0);
      mm.setPosition(wx, heightAt(wx, wz) + 0.1, wz);
      paintMats.push(mm);
    }
  }

  // zebra crossings at the main junctions
  const stripes = [];
  for (const [x, z] of [[-64, -68], [-64, -8], [12, -8], [-146, -8], [12, 54], [-64, 54], [120, -8]]) {
    for (let i = -4; i <= 4; i++) {
      const wx = x + i * 2.1;
      stripes.push({ pos: [wx, heightAt(wx, z) + 0.095, z], rot: 0, size: [1.0, 3.4] });
    }
  }

  const asphalt = mergedMesh(asphaltParts, asphaltMat, group);
  asphalt.receiveShadow = true;
  asphalt.castShadow = false;
  const walks = mergedMesh(walkParts, walkMat, group);
  walks.receiveShadow = true;
  const curbs = mergedMesh(curbParts, curbMat, group);
  curbs.receiveShadow = true;

  const dashGeo = new THREE.PlaneGeometry(0.16, 2.6);
  dashGeo.rotateX(-Math.PI / 2);
  const dashes = new THREE.InstancedMesh(dashGeo, paintMat, paintMats.length);
  paintMats.forEach((m, i) => dashes.setMatrixAt(i, m));
  dashes.instanceMatrix.needsUpdate = true;
  dashes.receiveShadow = false;
  dashes.castShadow = false;
  group.add(dashes);

  const zebraGeo = new THREE.PlaneGeometry(1.0, 3.4);
  zebraGeo.rotateX(-Math.PI / 2);
  const zebra = new THREE.InstancedMesh(zebraGeo, paintMat, stripes.length);
  const dmy = new THREE.Object3D();
  stripes.forEach((st, i) => {
    dmy.position.set(...st.pos);
    dmy.rotation.set(0, st.rot, 0);
    dmy.scale.set(1, 1, 1);
    dmy.updateMatrix();
    zebra.setMatrixAt(i, dmy.matrix);
  });
  zebra.instanceMatrix.needsUpdate = true;
  zebra.receiveShadow = true;
  group.add(zebra);

  return group;
}
