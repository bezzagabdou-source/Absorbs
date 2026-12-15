/* DZ World — environment.js
 * Roads, sidewalks, street furniture and vegetation (all instanced):
 * street lamps with night light pools, palms, olive trees, bushes, rocks, benches,
 * café sets, flags, road signs with real Algerian street names, and the tramway bed.
 */
import * as THREE from "three";
import { mergeGeometries } from "three/addons/BufferGeometryUtils.js";
import { WORLD, ROADS, DISTRICTS, segDist, roadAt, conformQuad } from "./layout.js";
import { clamp, hash2, mulberry32, fbm, makeNoise2D, pick, randRange } from "./utils.js";
import * as TEX from "./textures.js";

const _m = new THREE.Matrix4(), _q = new THREE.Quaternion(), _p = new THREE.Vector3(), _s = new THREE.Vector3();
const _e = new THREE.Euler(), _c = new THREE.Color();

/* ── ribbon mesh that hugs the terrain (optionally skipping zones) ── */
function buildStrip(terrain, x0, z0, x1, z1, width, material, opts = {}) {
  const { lift = 0.05, segLen = 5, vRepeat = 1, uRepeat = 1, offset = 0, skipZones = null } = opts;
  const dx = x1 - x0, dz = z1 - z0;
  const len = Math.hypot(dx, dz);
  const n = Math.max(1, Math.round(len / segLen));
  const nx = -dz / len, nz = dx / len;
  const inSkip = (px, pz) => skipZones && skipZones.some((z) => Math.hypot(px - z.x, pz - z.z) < z.r);
  const positions = [], uvs = [], indices = [];
  let prevRow = -1;
  for (let i = 0; i <= n; i++) {
    const t = i / n;
    const cx = x0 + dx * t + nx * offset, cz = z0 + dz * t + nz * offset;
    if (inSkip(cx, cz)) { prevRow = -1; continue; }
    const rowStart = positions.length / 3;
    for (let s = -1; s <= 1; s += 2) {
      const px = cx + nx * (width / 2) * s, pz = cz + nz * (width / 2) * s;
      const y = terrain.heightAt(px, pz) + lift;
      positions.push(px, y, pz);
      uvs.push(((s + 1) / 2) * uRepeat, t * len * 0.25 * vRepeat);
    }
    if (prevRow >= 0) {
      const a = prevRow, b = prevRow + 1, c = rowStart, d = rowStart + 1;
      indices.push(a, b, c, b, d, c);
    }
    prevRow = rowStart;
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.Float32BufferAttribute(positions, 3));
  g.setAttribute("uv", new THREE.Float32BufferAttribute(uvs, 2));
  g.setIndex(indices);
  g.computeVertexNormals();
  const m = new THREE.Mesh(g, material);
  m.receiveShadow = true;
  return m;
}

export function createEnvironment(terrain, colliders, scene) {
  const group = new THREE.Group();
  group.name = "environment";
  scene.add(group);
  const rnd = mulberry32(WORLD.seed + 31);

  /* ═════════ ROADS ═════════ */
  const asphaltTex = TEX.asphalt();
  asphaltTex.map.repeat.set(2, 6); asphaltTex.bump.repeat.set(2, 6);
  const roadMat = new THREE.MeshStandardMaterial({ map: asphaltTex.map, normalMap: asphaltTex.bump, roughness: 0.93, metalness: 0.02, color: 0xcfd2d8 });
  const walkTex = TEX.sidewalk();
  walkTex.map.repeat.set(2, 20); walkTex.bump.repeat.set(2, 20);
  const walkMat = new THREE.MeshStandardMaterial({ map: walkTex.map, normalMap: walkTex.bump, roughness: 0.9, color: 0xd8d2c4 });
  const dashTex = TEX.roadDash();
  const dashMat = new THREE.MeshBasicMaterial({ map: dashTex.map, transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2 });
  const railMat = new THREE.MeshStandardMaterial({ color: 0x6b7078, roughness: 0.35, metalness: 0.85 });
  const kerbMat = new THREE.MeshStandardMaterial({ color: 0xbfb9ab, roughness: 0.9 });

  const roadMeshes = [];
  // do not paint road ribbons inside district cores that are covered by a conforming square
  const CORE_SQUARES = [
    { x: 150, z: -45, r: 42 }, { x: -95, z: 55, r: 30 }, { x: -160, z: -100, r: 16 }, { x: 63, z: -164, r: 18 },
    { x: 216, z: 129, r: 24 }, { x: -271, z: 174, r: 20 }, { x: -116, z: -263, r: 22 }, { x: 95, z: 320, r: 18 },
    { x: -345, z: -20, r: 24 }, { x: 165, z: -235, r: 22 },
  ];
  for (const r of ROADS) {
    const isTram = r.kind === "tram";
    const strip = buildStrip(terrain, r.x0, r.z0, r.x1, r.z1, r.w, isTram ? walkMat : roadMat, { lift: isTram ? 0.07 : 0.06, skipZones: CORE_SQUARES });
    group.add(strip); roadMeshes.push(strip);

    if (isTram) {
      // tram bed: two steel rails + sleepers hint
      const bed = buildStrip(terrain, r.x0, r.z0, r.x1, r.z1, r.w - 0.6, new THREE.MeshStandardMaterial({ color: 0x9a978f, roughness: 0.95 }), { lift: 0.085 });
      group.add(bed);
      for (const side of [-0.72, 0.72]) {
        const rail = buildStrip(terrain, r.x0, r.z0, r.x1, r.z1, 0.16, railMat, { lift: 0.13, offset: side });
        group.add(rail);
      }
    } else {
      // sidewalks (both sides), 0.6 m wide tiles, conforming to the slope
      for (const side of [-1, 1]) {
        const sw = buildStrip(terrain, r.x0, r.z0, r.x1, r.z1, 2.6, walkMat, { lift: 0.15, offset: side * (r.w / 2 + 1.3), segLen: 4 });
        group.add(sw);
      }
      // lamp-post strip / kerb line: thin concrete band between road and sidewalk
      for (const side of [-1, 1]) {
        const kerb = buildStrip(terrain, r.x0, r.z0, r.x1, r.z1, 0.35, kerbMat, { lift: 0.17, offset: side * (r.w / 2 + 0.05), segLen: 4 });
        group.add(kerb);
      }
      // dashed centre line
      const dash = buildStrip(terrain, r.x0, r.z0, r.x1, r.z1, 0.28, dashMat, { lift: 0.09, segLen: 8 });
      group.add(dash);
    }
  }

  /* ═════════ STREET LAMPS (instanced) ═════════ */
  /* ═════════ STREET LAMPS (instanced) ═════════ */
  const lampSpots = [];
  for (const r of ROADS) {
    if (r.kind !== "road") continue;
    const len = Math.hypot(r.x1 - r.x0, r.z1 - r.z0);
    const spacing = r.w >= 12 ? 26 : 34;
    const n = Math.floor(len / spacing);
    const nx = -(r.z1 - r.z0) / len, nz = (r.x1 - r.x0) / len;
    for (let i = 0; i <= n; i++) {
      const t = i / Max1(n);
      const cx = r.x0 + (r.x1 - r.x0) * t, cz = r.z0 + (r.z1 - r.z0) * t;
      const side = i % 2 ? 1 : -1;
      const px = cx + nx * (r.w / 2 + 1.7) * side, pz = cz + nz * (r.w / 2 + 1.7) * side;
      if (Math.abs(px) > WORLD.half - 12 || Math.abs(pz) > WORLD.half - 12) continue;
      if (terrain.seaAt(px, pz) > 0.4) continue;
      if (lampSpots.some((l) => Math.hypot(l.x - px, l.z - pz) < 9)) continue;
      const y = terrain.heightAt(px, pz);
      lampSpots.push({ x: px, y, z: pz, angle: Math.atan2(nz * side, nx * side) });
    }
  }
  // lamp posts around the fountain plaza (SW quadrant) and a ring at the Maqam plaza
  for (const [cx0, cz0, rad, count] of [[-22, 22, 9.6, 10], [150, -45, 33, 14]]) {
    for (let i = 0; i < count; i++) {
      const a = (i / count) * Math.PI * 2 + 0.3;
      const px = cx0 + Math.cos(a) * rad, pz = cz0 + Math.sin(a) * rad;
      if (roadAt(px, pz, 1.0)) continue;
      if (!colliders.isFree(px, pz, 0.5)) continue;
      const y = terrain.heightAt(px, pz);
      lampSpots.push({ x: px, y, z: pz, angle: a + Math.PI });
    }
  }

  const lampGroup = new THREE.Group(); group.add(lampGroup);
  // pole: base + tapered shaft + arm
  const poleGeo = mergeGeometries([
    new THREE.CylinderGeometry(0.28, 0.36, 1.1, 8).translate(0, 0.55, 0),
    new THREE.CylinderGeometry(0.08, 0.14, 6.6, 8).translate(0, 4.4, 0),
    new THREE.CylinderGeometry(0.055, 0.06, 1.5, 6).rotateZ(Math.PI / 2 - 0.22).translate(0.62, 7.72, 0),
    new THREE.BoxGeometry(0.5, 0.14, 0.26).translate(1.32, 7.55, 0),
  ], false);
  const poleMat = new THREE.MeshStandardMaterial({ color: 0x2c3238, roughness: 0.55, metalness: 0.65 });
  const poles = new THREE.InstancedMesh(poleGeo, poleMat, lampSpots.length);
  const bulbGeo = new THREE.SphereGeometry(0.17, 10, 8);
  const bulbMat = new THREE.MeshBasicMaterial({ color: 0xfff3c2 });
  const bulbs = new THREE.InstancedMesh(bulbGeo, bulbMat, lampSpots.length);
  // fake light pool on the ground (additive radial texture)
  const poolTex = makeLampPoolTexture();
  const poolMat = new THREE.MeshBasicMaterial({ map: poolTex, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, opacity: 0 });
  const pools = new THREE.InstancedMesh(new THREE.PlaneGeometry(1, 1).rotateX(-Math.PI / 2), poolMat, lampSpots.length);
  lampSpots.forEach((l, i) => {
    _e.set(0, -l.angle, 0); _q.setFromEuler(_e);
    _m.compose(_p.set(l.x, l.y, l.z), _q, _s.set(1, 1, 1));
    poles.setMatrixAt(i, _m);
    const hx = l.x + Math.cos(l.angle) * 1.5, hz = l.z + Math.sin(l.angle) * 1.5;
    _m.compose(_p.set(hx, l.y + 7.42, hz), _q, _s.set(1, 1, 1));
    bulbs.setMatrixAt(i, _m);
    _m.compose(_p.set(hx, l.y + 0.12, hz), _q, _s.set(9.5, 1, 9.5));
    pools.setMatrixAt(i, _m);
    colliders.add(l.x, l.z, 0.7, 0.7, l.y, l.y + 8, "lamp");
  });
  poles.castShadow = true; poles.receiveShadow = true;
  poles.instanceMatrix.needsUpdate = true; bulbs.instanceMatrix.needsUpdate = true; pools.instanceMatrix.needsUpdate = true;
  lampGroup.add(poles, bulbs, pools);

  /* ═════════ TREES: palms + olives + bushes + rocks (instanced) ═════════ */
  const palmSpots = [], treeSpots = [], bushSpots = [], rockSpots = [];
  const noise = makeNoise2D(WORLD.seed + 9);
  const density = (x, z) => {
    // oases in the south, greener coast in the north
    const n = fbm(noise, x * 0.008 + 5, z * 0.008 - 3, 3);
    const south = clamp((z - 120) / 320, 0, 1);
    const north = clamp((-z + 300) / 400, 0, 1);
    return clamp(0.5 + n * 0.8 + north * 0.35 - south * 0.25, 0, 1);
  };

  // scatter grid over the map
  for (let gx = -WORLD.half + 14; gx < WORLD.half - 14; gx += 11) {
    for (let gz = -WORLD.half + 14; gz < WORLD.half - 14; gz += 11) {
      const x = gx + (hash2(gx, gz, 1) - 0.5) * 9;
      const z = gz + (hash2(gx, gz, 2) - 0.5) * 9;
      if (Math.abs(x) > WORLD.half - 10 || Math.abs(z) > WORLD.half - 10) continue;
      if (terrain.seaAt(x, z) > 0.2) continue;
      if (roadAt(x, z, 4.5)) continue;
      // keep district cores mostly clear (gardens get picked separately)
      let inDistrict = null;
      for (const d of DISTRICTS) if (Math.hypot(x - d.x, z - d.z) < d.r * 0.86) { inDistrict = d; break; }
      const r = hash2(gx, gz, 3);
      const dens = density(x, z);
      const y = terrain.heightAt(x, z);
      const south = z > 130;
      if (inDistrict && inDistrict.style !== "public") continue;
      if (r < dens * 0.35) {
        if (south && hash2(gx, gz, 4) < 0.72) palmSpots.push({ x, y, z, s: 0.85 + hash2(gx, gz, 5) * 0.5, rot: hash2(gx, gz, 6) * 6.28 });
        else if (hash2(gx, gz, 7) < 0.5) palmSpots.push({ x, y, z, s: 0.8 + hash2(gx, gz, 5) * 0.4, rot: hash2(gx, gz, 6) * 6.28 });
        else treeSpots.push({ x, y, z, s: 0.8 + hash2(gx, gz, 5) * 0.6, rot: hash2(gx, gz, 6) * 6.28 });
      } else if (r < dens * 0.55) {
        bushSpots.push({ x, y, z, s: 0.6 + hash2(gx, gz, 5) * 0.9, rot: hash2(gx, gz, 6) * 6.28 });
      } else if (r > 0.94) {
        rockSpots.push({ x, y, z, s: 0.6 + hash2(gx, gz, 5) * 1.6, rot: hash2(gx, gz, 6) * 6.28 });
      }
    }
  }
  // public gardens: rings of palms + trees around the Maqam and parks
  for (const d of DISTRICTS) {
    if (d.style === "public" || d.style === "oran" || d.style === "seaside" || d.style === "touareg" || d.style === "bridge") {
      const count = d.style === "public" ? 26 : 14;
      for (let i = 0; i < count; i++) {
        const a = (i / count) * Math.PI * 2 + hash2(d.x, d.z, i) * 0.4;
        const rr = d.r * (0.62 + hash2(i, d.x, d.z) * 0.3);
        const x = d.x + Math.cos(a) * rr, z = d.z + Math.sin(a) * rr;
        if (roadAt(x, z, 3)) continue;
        if (!colliders.isFree(x, z, 1.4)) continue;
        const y = terrain.heightAt(x, z);
        const pickPalm = hash2(i, 7, d.z) < 0.55 || d.style === "touareg";
        (pickPalm ? palmSpots : treeSpots).push({ x, y, z, s: 0.9 + hash2(i, 3, d.x) * 0.45, rot: hash2(i, 4, d.z) * 6.28 });
      }
    }
  }

  // ── palm: curved trunk + crown of 11 fronds ──
  const palmTrunkGeo = (() => {
    const seg = 7; const gs = [];
    let y = 0, bend = 0;
    for (let i = 0; i < seg; i++) {
      const g = new THREE.CylinderGeometry(0.16 + (seg - i) * 0.012, 0.19 + (seg - i) * 0.014, 1.05, 7, 1, true);
      bend += 0.055 * i * 0.25;
      g.translate(bend, y + 0.5, 0);
      const p = g.attributes.position;
      for (let k = 0; k < p.count; k++) { // gentle S-curve + ring ridges
        const yy = p.getY(k);
        p.setX(k, p.getX(k) + Math.sin(yy * 3.1) * 0.03);
      }
      gs.push(g); y += 0.98;
    }
    const merged = mergeGeometries(gs, false);
    merged.computeVertexNormals();
    return { geo: merged, top: { x: bend, y } };
  })();
  const trunkTex = makePalmTrunkTexture();
  const palmTrunkMat = new THREE.MeshStandardMaterial({ map: trunkTex, roughness: 0.95, side: THREE.DoubleSide });
  const palmCrownGeo = makePalmCrown();
  const palmCrownMat = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.8, side: THREE.DoubleSide });

  const trunks = new THREE.InstancedMesh(palmTrunkGeo.geo, palmTrunkMat, palmSpots.length);
  const crowns = new THREE.InstancedMesh(palmCrownGeo, palmCrownMat, palmSpots.length);
  palmSpots.forEach((t, i) => {
    const s = t.s;
    _e.set(0, t.rot, 0); _q.setFromEuler(_e);
    _m.compose(_p.set(t.x, t.y - 0.1, t.z), _q, _s.set(s, s * 1.12, s));
    trunks.setMatrixAt(i, _m);
    _e.set(0.06, t.rot + 1.1, 0.05); _q.setFromEuler(_e);
    _m.compose(_p.set(t.x + Math.cos(-t.rot) * palmTrunkGeo.top.x * s, t.y - 0.1 + palmTrunkGeo.top.y * s * 1.12, t.z + Math.sin(t.rot) * palmTrunkGeo.top.x * s), _q, _s.set(s * 1.05, s * 1.05, s * 1.05));
    crowns.setMatrixAt(i, _m);
    colliders.add(t.x, t.z, 0.5, 0.5, t.y, t.y + 8, "tree");
  });
  trunks.castShadow = true; crowns.castShadow = true;
  group.add(trunks, crowns);

  // ── olive / ficus trees ──
  const treeTrunkGeo = mergeGeometries([
    new THREE.CylinderGeometry(0.14, 0.24, 2.6, 7).translate(0, 1.3, 0),
    new THREE.CylinderGeometry(0.08, 0.12, 1.4, 6).rotateZ(0.55).translate(0.4, 2.6, 0.1),
    new THREE.CylinderGeometry(0.08, 0.12, 1.3, 6).rotateZ(-0.5).translate(-0.38, 2.7, -0.15),
  ], false);
  const treeTrunkMat = new THREE.MeshStandardMaterial({ color: 0x5a4632, roughness: 0.95 });
  const foliageGeo = new THREE.IcosahedronGeometry(1, 1);
  { // lumpy foliage
    const p = foliageGeo.attributes.position;
    for (let i = 0; i < p.count; i++) {
      const x = p.getX(i), y = p.getY(i), z = p.getZ(i);
      const k = 0.82 + 0.3 * Math.abs(Math.sin(x * 3.1 + y * 2.3 + z * 4.1));
      p.setXYZ(i, x * k, y * k * 0.85, z * k);
    }
    foliageGeo.computeVertexNormals();
  }
  const foliageMat = new THREE.MeshStandardMaterial({ color: 0x5e7a3e, roughness: 0.9, flatShading: true });
  const tTrunks = new THREE.InstancedMesh(treeTrunkGeo, treeTrunkMat, treeSpots.length);
  const tBalls = new THREE.InstancedMesh(foliageGeo, foliageMat, treeSpots.length * 2);
  treeSpots.forEach((t, i) => {
    _e.set(0, t.rot, 0); _q.setFromEuler(_e);
    _m.compose(_p.set(t.x, t.y - 0.1, t.z), _q, _s.set(t.s, t.s, t.s));
    tTrunks.setMatrixAt(i, _m);
    _c.setHSL(0.24 + hash2(i, 1, 3) * 0.05, 0.38 + hash2(i, 2, 3) * 0.14, 0.3 + hash2(i, 3, 3) * 0.1);
    _m.compose(_p.set(t.x, t.y + 3.6 * t.s, t.z), _q, _s.set(2.0 * t.s, 1.8 * t.s, 2.0 * t.s));
    tBalls.setMatrixAt(i * 2, _m); tBalls.setColorAt(i * 2, _c);
    _m.compose(_p.set(t.x + 0.9 * t.s, t.y + 3.0 * t.s, t.z + 0.4 * t.s), _q, _s.set(1.35 * t.s, 1.2 * t.s, 1.35 * t.s));
    tBalls.setMatrixAt(i * 2 + 1, _m); tBalls.setColorAt(i * 2 + 1, _c);
    colliders.add(t.x, t.z, 0.6, 0.6, t.y, t.y + 5, "tree");
  });
  tTrunks.castShadow = true; tBalls.castShadow = true; tBalls.receiveShadow = true;
  group.add(tTrunks, tBalls);

  // ── bushes + rocks ──
  const bushGeo = foliageGeo.clone();
  const bushMat = new THREE.MeshStandardMaterial({ color: 0x56703a, roughness: 0.95, flatShading: true });
  const bushes = new THREE.InstancedMesh(bushGeo, bushMat, bushSpots.length);
  bushSpots.forEach((b, i) => {
    _e.set(0, b.rot, 0); _q.setFromEuler(_e);
    _m.compose(_p.set(b.x, b.y + 0.35 * b.s, b.z), _q, _s.set(0.9 * b.s, 0.6 * b.s, 0.9 * b.s));
    bushes.setMatrixAt(i, _m);
    _c.setHSL(0.22 + hash2(i, 5, 2) * 0.08, 0.35 + hash2(i, 6, 2) * 0.15, 0.26 + hash2(i, 7, 2) * 0.1);
    bushes.setColorAt(i, _c);
  });
  bushes.castShadow = true; bushes.receiveShadow = true;
  group.add(bushes);

  const rockGeo = new THREE.DodecahedronGeometry(1, 0);
  { const p = rockGeo.attributes.position; for (let i = 0; i < p.count; i++) { const k = 0.78 + 0.35 * hash2(Math.round(p.getX(i) * 9), Math.round(p.getZ(i) * 9) + i, 4); p.setXYZ(i, p.getX(i) * k, p.getY(i) * k * 0.7, p.getZ(i) * k); } rockGeo.computeVertexNormals(); }
  const rockMat = new THREE.MeshStandardMaterial({ color: 0x9a8e7c, roughness: 0.95, flatShading: true });
  const rocks = new THREE.InstancedMesh(rockGeo, rockMat, rockSpots.length);
  rockSpots.forEach((rk, i) => {
    _e.set(0, rk.rot, 0); _q.setFromEuler(_e);
    _m.compose(_p.set(rk.x, rk.y + 0.25 * rk.s, rk.z), _q, _s.set(rk.s * 1.1, rk.s, rk.s * 1.15));
    rocks.setMatrixAt(i, _m);
    _c.setHSL(0.1, 0.12 + hash2(i, 2, 9) * 0.1, 0.5 + hash2(i, 3, 9) * 0.12);
    rocks.setColorAt(i, _c);
    if (rk.s > 1.2) colliders.add(rk.x, rk.z, rk.s * 1.2, rk.s * 1.2, rk.y, rk.y + rk.s, "rock");
  });
  rocks.castShadow = true; rocks.receiveShadow = true;
  group.add(rocks);

  /* ═════════ STREET FURNITURE ═════════ */
  const furn = new THREE.Group(); group.add(furn);

  // Benches (wood + iron) along the main boulevard and public squares
  const benchGeo = mergeGeometries([
    new THREE.BoxGeometry(1.8, 0.08, 0.5).translate(0, 0.46, 0),
    new THREE.BoxGeometry(1.8, 0.5, 0.07).translate(0, 0.78, -0.23),
    new THREE.BoxGeometry(0.09, 0.46, 0.44).translate(-0.75, 0.23, 0),
    new THREE.BoxGeometry(0.09, 0.46, 0.44).translate(0.75, 0.23, 0),
  ], false);
  const woodTex = TEX.wood();
  const benchMat = new THREE.MeshStandardMaterial({ map: woodTex.map, normalMap: woodTex.bump, roughness: 0.8 });
  const benchSpots = [];
  for (const d of [DISTRICTS[0], DISTRICTS[1]]) {
    const count = d.id === "maqam" ? 22 : 12;
    for (let i = 0; i < count; i++) {
      const a = (i / count) * Math.PI * 2 + 0.2;
      const rr = d.r * (d.id === "maqam" ? 0.55 : 0.36);
      const x = d.x + Math.cos(a) * rr, z = d.z + Math.sin(a) * rr;
      if (!colliders.isFree(x, z, 1.3)) continue;
      benchSpots.push({ x, y: terrain.heightAt(x, z), z, rot: -a + Math.PI });
    }
  }
  const benches = new THREE.InstancedMesh(benchGeo, benchMat, benchSpots.length);
  benchSpots.forEach((b, i) => {
    _e.set(0, b.rot, 0); _q.setFromEuler(_e);
    _m.compose(_p.set(b.x, b.y, b.z), _q, _s.set(1, 1, 1));
    benches.setMatrixAt(i, _m);
    colliders.add(b.x, b.z, 1.6, 0.6, b.y, b.y + 0.9, "bench");
  });
  benches.castShadow = true; benches.receiveShadow = true;
  furn.add(benches);

  // Algerian flag poles (animated waving flags near landmarks + districts)
  const flagTex = TEX.flagDZ();
  const flagMat = new THREE.MeshStandardMaterial({ map: flagTex.map, side: THREE.DoubleSide, roughness: 0.7 });
  const flags = [];
  const flagSpots = [
    { x: 150 + 26, z: -45 + 10, y: 0 }, { x: 150 - 26, z: -45 - 10, y: 0 },
    { x: 0 + 14, z: 0 - 14, y: 0 }, { x: 205 + 20, z: 135 + 14, y: 0 },
    { x: -265 + 16, z: 170 + 12, y: 0 },
  ];
  for (const f of flagSpots) {
    const gy = terrain.heightAt(f.x, f.z);
    const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.07, 0.11, 12, 8), poleMat);
    pole.position.set(f.x, gy + 6, f.z); pole.castShadow = true; furn.add(pole);
    const fg = new THREE.PlaneGeometry(3.6, 2.4, 14, 8);
    fg.translate(1.8, 0, 0);
    const flag = new THREE.Mesh(fg, flagMat);
    flag.position.set(f.x, gy + 10.6, f.z); flag.rotation.y = 0.4; flag.castShadow = true;
    flag.userData.base = fg.attributes.position.array.slice();
    furn.add(flag); flags.push(flag);
  }

  // Road signs with real Algerian place names
  const signDefs = [
    { x: 12, z: -16, rot: 0.5, ar: "شارع ديدوش مراد", fr: "RUE DIDOUCHE MOURAD", col: "#1d4e89" },
    { x: -14, z: 12, rot: -0.6, ar: "ساحة الشهداء", fr: "PLACE DES MARTYRS", col: "#0a6b3d" },
    { x: 128, z: -28, rot: 0.9, ar: "مقام الشهيد", fr: "MAQAM ECHAHID", col: "#b8862b" },
    { x: -84, z: 46, rot: 0.4, ar: "القصبة", fr: "LA CASBAH", col: "#8a4a2c" },
    { x: 0, z: 296, rot: 0, ar: "طريق الصحراء", fr: "ROUTE DU SAHARA · RN1", col: "#b23a2a" },
    { x: 196, z: 122, rot: -0.5, ar: "وهران — الباهية", fr: "ORAN — EL BAHIA", col: "#1d4e89" },
  ];
  for (const sd of signDefs) {
    const gy = terrain.heightAt(sd.x, sd.z);
    const g = buildSign(sd);
    g.position.set(sd.x, gy, sd.z); g.rotation.y = sd.rot;
    furn.add(g);
    colliders.add(sd.x, sd.z, 0.4, 0.4, gy, gy + 3, "sign");
  }

  /* ═════════ café terraces in the centre ═════════ */
  const cafeGroup = new THREE.Group(); furn.add(cafeGroup);
  const tableGeo = mergeGeometries([
    new THREE.CylinderGeometry(0.52, 0.52, 0.05, 16).translate(0, 0.74, 0),
    new THREE.CylinderGeometry(0.05, 0.05, 0.72, 8).translate(0, 0.37, 0),
    new THREE.CylinderGeometry(0.3, 0.34, 0.04, 12).translate(0, 0.02, 0),
  ], false);
  const tableMat = new THREE.MeshStandardMaterial({ color: 0xe9e6df, roughness: 0.5, metalness: 0.1 });
  const chairGeo = mergeGeometries([
    new THREE.BoxGeometry(0.42, 0.05, 0.42).translate(0, 0.45, 0),
    new THREE.BoxGeometry(0.42, 0.45, 0.05).translate(0, 0.68, -0.19),
    new THREE.BoxGeometry(0.05, 0.45, 0.05).translate(-0.18, 0.22, -0.18),
    new THREE.BoxGeometry(0.05, 0.45, 0.05).translate(0.18, 0.22, -0.18),
    new THREE.BoxGeometry(0.05, 0.45, 0.05).translate(-0.18, 0.22, 0.18),
    new THREE.BoxGeometry(0.05, 0.45, 0.05).translate(0.18, 0.22, 0.18),
  ], false);
  const chairMat = new THREE.MeshStandardMaterial({ color: 0x2e6f8f, roughness: 0.55, metalness: 0.35 });
  const cafeSpots = [];
  // café terraces at the four corners of the fountain plaza (SW quadrant)
  for (const [ox, oz] of [[-31, 12.5], [-12.5, 12.5], [-31, 31.5], [-12.5, 31.5]]) {
    for (let i = 0; i < 3; i++) {
      const x = ox + (i - 1) * 2.9 + (hash2(ox, oz, i) - 0.5) * 0.8;
      const z = oz + (i % 2) * 2.2 + (hash2(oz, ox, i) - 0.5) * 0.8;
      if (roadAt(x, z, 1.5) || !colliders.isFree(x, z, 1.3)) continue;
      cafeSpots.push({ x, z, y: terrain.heightAt(x, z) });
    }
  }
  const tables = new THREE.InstancedMesh(tableGeo, tableMat, cafeSpots.length);
  const chairs = new THREE.InstancedMesh(chairGeo, chairMat, cafeSpots.length * 3);
  const umbrellaTex = makeUmbrellaTexture();
  const umbrellaGeo = new THREE.ConeGeometry(1.5, 0.55, 10, 1, true);
  const umbrellaMat = new THREE.MeshStandardMaterial({ map: umbrellaTex, side: THREE.DoubleSide, roughness: 0.7 });
  const umbrellas = new THREE.InstancedMesh(umbrellaGeo, umbrellaMat, cafeSpots.length);
  const umbPole = new THREE.InstancedMesh(new THREE.CylinderGeometry(0.03, 0.03, 2.3, 6), poleMat, cafeSpots.length);
  cafeSpots.forEach((c, i) => {
    _e.set(0, hash2(i, 2, 4) * 6.28, 0); _q.setFromEuler(_e);
    _m.compose(_p.set(c.x, c.y, c.z), _q, _s.set(1, 1, 1));
    tables.setMatrixAt(i, _m);
    for (let k = 0; k < 3; k++) {
      const a = (k / 3) * Math.PI * 2 + hash2(i, k, 1) * 0.8;
      _e.set(0, -a + Math.PI / 2 + Math.PI, 0); _q.setFromEuler(_e);
      _m.compose(_p.set(c.x + Math.cos(a) * 0.85, c.y, c.z + Math.sin(a) * 0.85), _q, _s.set(1, 1, 1));
      chairs.setMatrixAt(i * 3 + k, _m);
    }
    _m.compose(_p.set(c.x, c.y + 2.38, c.z), _q, _s.set(1, 1, 1));
    umbrellas.setMatrixAt(i, _m);
    _m.compose(_p.set(c.x, c.y + 1.15, c.z), _q, _s.set(1, 1, 1));
    umbPole.setMatrixAt(i, _m);
    colliders.add(c.x, c.z, 1.0, 1.0, c.y, c.y + 1, "cafe");
  });
  tables.castShadow = true; chairs.castShadow = true; umbrellas.castShadow = true;
  cafeGroup.add(tables, chairs, umbrellas, umbPole);

  /* ═════════ update ═════════ */
  const tmpColor = new THREE.Color();
  function update(dt, t, nightF, sunIntensity, lampBulbMat) {
    // light pools fade in at dusk
    poolMat.opacity = clamp(nightF * 0.95, 0, 0.95);
    // bulbs: warm emissive at night, dim off-white by day
    bulbMat.color.setRGB(1, 0.95, 0.76).multiplyScalar(clamp(0.35 + nightF * 1.3, 0, 1.6));
    // flags wave (CPU, few flags → cheap)
    for (const f of flags) {
      const pos = f.geometry.attributes.position;
      const base = f.userData.base;
      for (let i = 0; i < pos.count; i++) {
        const bx = base[i * 3], by = base[i * 3 + 1];
        const k = bx / 3.6;
        pos.setZ(i, Math.sin(bx * 2.4 - t * 5.2) * 0.26 * k + Math.sin(by * 2.1 + t * 3.7) * 0.08 * k);
        pos.setY(i, by - k * k * 0.22);
      }
      pos.needsUpdate = true;
      f.geometry.computeVertexNormals();
    }
  }

  return { group, update, lampSpots, roadMeshes };
}

function Max1(n) { return Math.max(1, n); }

/* ── textures only env needs ── */
function makeLightPoolTexture() {
  const S = 128; const c = document.createElement("canvas"); c.width = c.height = S;
  const ctx = c.getContext("2d");
  const g = ctx.createRadialGradient(S / 2, S / 2, 2, S / 2, S / 2, S / 2);
  g.addColorStop(0, "rgba(255,214,140,.55)"); g.addColorStop(0.4, "rgba(255,196,110,.24)"); g.addColorStop(1, "rgba(255,180,90,0)");
  ctx.fillStyle = g; ctx.fillRect(0, 0, S, S);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; return t;
}

function makeLampPoolTexture() {
  const S = 128; const c = document.createElement("canvas"); c.width = c.height = S;
  const ctx = c.getContext("2d");
  const g = ctx.createRadialGradient(S / 2, S / 2, 2, S / 2, S / 2, S / 2);
  g.addColorStop(0, "rgba(255,214,140,.38)"); g.addColorStop(0.45, "rgba(255,196,110,.16)"); g.addColorStop(1, "rgba(255,180,90,0)");
  ctx.clearRect(0, 0, S, S);
  ctx.fillStyle = g; ctx.fillRect(0, 0, S, S);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; return t;
}

function makePalmTrunkTexture() {
  const W = 64, H = 128; const c = document.createElement("canvas"); c.width = W; c.height = H;
  const ctx = c.getContext("2d");
  ctx.fillStyle = "#8a6a44"; ctx.fillRect(0, 0, W, H);
  const r = mulberry32(88);
  for (let y = 0; y < H; y += 9) {
    ctx.fillStyle = "rgba(60,40,22,.55)"; ctx.fillRect(0, y, W, 2.5);
    ctx.fillStyle = "rgba(210,170,120,.3)"; ctx.fillRect(0, y + 2.5, W, 2);
    for (let x = 0; x < W; x += 12) {
      ctx.fillStyle = `rgba(70,48,26,${0.15 + r() * 0.25})`;
      ctx.fillRect(x + (y % 18 ? 6 : 0), y + 3, 5, 6);
    }
  }
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace;
  t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(2, 5); return t;
}

function makePalmCrown() {
  const geos = [];
  const fronds = 11;
  for (let i = 0; i < fronds; i++) {
    const a = (i / fronds) * Math.PI * 2;
    const droop = 0.5 + (i % 3) * 0.2;
    const len = 3.4;
    const seg = 8;
    const pos = [], uv = [], idx = [], col = [];
    for (let s = 0; s <= seg; s++) {
      const t = s / seg;
      const w = Math.sin(Math.PI * Math.pow(t, 0.75)) * 0.62 + 0.05;
      const yy = Math.sin(t * Math.PI * 0.55) * 0.9 - t * t * (0.7 + droop);
      const rr = t * len;
      const cx = Math.cos(a) * rr, cz = Math.sin(a) * rr;
      const px = -Math.sin(a) * w, pz = Math.cos(a) * w;
      pos.push(cx - px, yy, cz - pz, cx + px, yy, cz + pz);
      uv.push(0, t, 1, t);
      const g1 = 0.32 + t * 0.22, g2 = 0.5 + t * 0.22;
      col.push(0.16, g1, 0.1, 0.2, g2, 0.12);
      if (s < seg) { const k = s * 2; idx.push(k, k + 1, k + 2, k + 1, k + 3, k + 2); }
    }
    const g = new THREE.BufferGeometry();
    g.setAttribute("position", new THREE.Float32BufferAttribute(pos, 3));
    g.setAttribute("uv", new THREE.Float32BufferAttribute(uv, 2));
    g.setAttribute("color", new THREE.Float32BufferAttribute(col, 3));
    g.setIndex(idx);
    geos.push(g);
  }
  const merged = mergeGeometries(geos, false);
  merged.computeVertexNormals();
  return merged;
}

function makeUmbrellaTexture() {
  const S = 128; const c = document.createElement("canvas"); c.width = c.height = S;
  const ctx = c.getContext("2d");
  const cols = ["#f4efe4", "#c0392b", "#0a6b3d", "#f4efe4", "#1d5fa0", "#f4efe4", "#d9a441", "#f4efe4"];
  for (let i = 0; i < 8; i++) { ctx.fillStyle = cols[i]; ctx.fillRect((i * S) / 8, 0, S / 8 + 1, S); }
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; return t;
}

function buildSign(sd) {
  const g = new THREE.Group();
  const W = 512, H = 170; const c = document.createElement("canvas"); c.width = W; c.height = H;
  const ctx = c.getContext("2d");
  ctx.fillStyle = sd.col; ctx.fillRect(0, 0, W, H);
  ctx.strokeStyle = "#fff"; ctx.lineWidth = 8; ctx.strokeRect(8, 8, W - 16, H - 16);
  ctx.fillStyle = "#fff"; ctx.textAlign = "center"; ctx.textBaseline = "middle";
  ctx.font = "700 56px PlexAr, Tahoma, sans-serif";
  ctx.direction = "rtl";
  ctx.fillText(sd.ar, W / 2, 66);
  ctx.font = "700 30px PlexLatin, Arial, sans-serif";
  ctx.fillText(sd.fr, W / 2, 128);
  const tex = new THREE.CanvasTexture(c); tex.colorSpace = THREE.SRGBColorSpace;
  const board = new THREE.Mesh(new THREE.BoxGeometry(2.6, 0.86, 0.06), [
    new THREE.MeshStandardMaterial({ color: 0x2c3238 }), new THREE.MeshStandardMaterial({ color: 0x2c3238 }),
    new THREE.MeshStandardMaterial({ color: 0x2c3238 }), new THREE.MeshStandardMaterial({ color: 0x2c3238 }),
    new THREE.MeshStandardMaterial({ map: tex, roughness: 0.6 }), new THREE.MeshStandardMaterial({ color: 0x2c3238 }),
  ]);
  board.position.y = 2.75; board.castShadow = true; g.add(board);
  const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.06, 2.7, 6), new THREE.MeshStandardMaterial({ color: 0x3a4048, roughness: 0.5, metalness: 0.6 }));
  pole.position.y = 1.35; pole.castShadow = true; g.add(pole);
  return g;
}
