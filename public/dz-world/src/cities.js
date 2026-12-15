/* DZ World — cities.js
 * The neighbourhoods. One InstancedMesh per facade style (algerian plaster, modern glass,
 * casbah whitewash, Yema brick, M'zab, Andalusian) + tiled roofs, awnings, doors and shops.
 * Every building registers an AABB collider so the player & cars can't walk through walls.
 */
import * as THREE from "three";
import { WORLD, DISTRICTS, ROADS, roadAt, isReserved, RESERVED, conformQuad } from "./layout.js";
import { clamp, hash2, hashPick, mulberry32, smoothstep } from "./utils.js";
import * as TEX from "./textures.js";

/* district → which facade style + palette */
const STYLE_OF = {
  capital: "plaster", maqam: "plaster", casbah: "casbah", medina: "casbah", modern: "modern",
  oran: "plaster", andalus: "andalus", bridge: "plaster", mzab: "mzab", touareg: "brick",
  seaside: "plaster", kabyle: "brick",
};

/* wall colour palettes (tint the grayscale-ish plaster texture) */
const PALETTES = {
  plaster: [0xffffff, 0xf3ead8, 0xf5e2c8, 0xe9d3b6, 0xf7d9b0, 0xe8dcc8, 0xdcc7a8, 0xf6efe0, 0xeedbc9, 0xf2d6a8],
  modern:  [0xffffff, 0xe7ecf2, 0xf0eee8, 0xdfe6ee],
  casbah:  [0xffffff, 0xf7f4ec, 0xf3efe4, 0xeaf0f6, 0xf8f1e4],
  brick:   [0xffffff, 0xf6f1e8, 0xf3e8d8],
  mzab:    [0xffffff, 0xf4ebe0, 0xf6e3d2, 0xefd9c4],
  andalus: [0xffffff, 0xf6f0e2, 0xf3ead6],
};

export function createCities(terrain, colliders, scene) {
  const group = new THREE.Group();
  group.name = "cities";
  scene.add(group);
  let shopLight = null;

  // shared materials (6 facade families + roof/parapet + green doors)
  const facTex = {
    plaster: [TEX.facadePlaster(0), TEX.facadePlaster(1), TEX.facadePlaster(2)],
    modern: [TEX.facadeModern()],
    casbah: [TEX.facadeCasbah()],
    brick: [TEX.facadeBrick(false), TEX.facadeBrick(true)],
    mzab: [TEX.facadeMzab()],
    andalus: [TEX.facadeAndalus()],
  };
  const facMat = {};
  const mkFac = (t) => {
    const m = new THREE.MeshStandardMaterial({ map: t.map, normalMap: t.bump, normalScale: new THREE.Vector2(1.1, 1.1), roughness: 0.88, metalness: 0.02 });
    // per-building UV repeat: one texture tile ≈ 3 floors × 4 windows regardless of the box size
    m.onBeforeCompile = (shader) => {
      shader.vertexShader = shader.vertexShader
        .replace("#include <common>", "#include <common>\nattribute vec4 aUvScale;\n")
        .replace("#include <uv_vertex>", `#include <uv_vertex>
#ifdef USE_MAP
  float uvX_ = step(0.5, abs(normal.x));
  float uvR_ = mix(aUvScale.x, aUvScale.y, uvX_);
  vMapUv = vec2(vMapUv.x * uvR_, vMapUv.y * aUvScale.z);
  #ifdef USE_NORMALMAP
  vNormalMapUv = vec2(vNormalMapUv.x * uvR_, vNormalMapUv.y * aUvScale.z);
  #endif
#endif`);
    };
    m.customProgramCacheKey = () => "dzfacade";
    return m;
  };
  facMat.plaster = facTex.plaster.map(mkFac);
  facMat.modern = facTex.modern.map(mkFac);
  facMat.casbah = facTex.casbah.map(mkFac);
  facMat.brick = facTex.brick.map(mkFac);
  facMat.mzab = facTex.mzab.map(mkFac);
  facMat.andalus = facTex.andalus.map(mkFac);

  const roofTex = TEX.roofTile(); roofTex.map.repeat.set(3, 3); roofTex.bump.repeat.set(3, 3);
  const roofMat = new THREE.MeshStandardMaterial({ map: roofTex.map, normalMap: roofTex.bump, roughness: 0.9, color: 0xd9cbc0 });
  const parapetMat = new THREE.MeshStandardMaterial({ color: 0xe6dfd0, roughness: 0.9 });
  const zelligeTex = TEX.zellige();
  zelligeTex.map.repeat.set(2, 2); if (zelligeTex.bump) zelligeTex.bump.repeat.set(2, 2);
  const awningMat = new THREE.MeshStandardMaterial({ map: zelligeTex.map, normalMap: zelligeTex.bump, roughness: 0.85, side: THREE.DoubleSide });
  const woodTex = TEX.wood();
  const doorMat = new THREE.MeshStandardMaterial({ map: woodTex.map, normalMap: woodTex.bump, roughness: 0.7, color: 0x7fa9c9 });
  const greenDoorMat = new THREE.MeshStandardMaterial({ map: woodTex.map, normalMap: woodTex.bump, roughness: 0.7, color: 0x7cbf8e });

  /* ── build the plan: pick buildings via jittered grid inside each district ── */
  const plans = { plaster: [], modern: [], casbah: [], brick: [], mzab: [], andalus: [] };
  const roofs = []; // {x,z,y, w,d, rot}
  const awnings = []; // {x,z,y,rot,w}
  const doors = []; // {x,z,y,rot, mat: 0|1}

  const CELL = 13.5;
  for (const d of DISTRICTS) {
    const styleId = STYLE_OF[d.style] || "plaster";
    const pal = PALETTES[styleId];
    const r2 = mulberry32(Math.floor(d.x * 131 + d.z * 977 + 17));
    const minR = d.id === "maqam" ? 30 : d.id === "central" ? 18 : d.r * 0.22;
    for (let gx = d.x - d.r; gx <= d.x + d.r; gx += CELL) {
      for (let gz = d.z - d.r; gz <= d.z + d.r; gz += CELL) {
        const jx = gx + (hash2(Math.round(gx * 10), Math.round(gz * 10), 11) - 0.5) * 4.5;
        const jz = gz + (hash2(Math.round(gx * 10), Math.round(gz * 10), 12) - 0.5) * 4.5;
        const dist = Math.hypot(jx - d.x, jz - d.z);
        if (dist > d.r * 0.94 || dist < minR) continue;
        if (Math.abs(jx) > WORLD.half - 14 || Math.abs(jz) > WORLD.half - 14) continue;
        if (terrain.seaAt(jx, jz) > 0.16) continue;
        if (roadAt(jx, jz, 4.6)) continue;
        if (isReserved(jx, jz, 1.5)) continue;
        if (!colliders.isFree(jx, jz, 4.4)) continue;
        // density with falloff near district edge + random gaps
        const edge = 1 - smoothstep(d.r * 0.62, d.r * 0.94, dist);
        const keep = d.dense * (0.45 + 0.55 * edge);
        if (hash2(Math.round(gx * 7), Math.round(gz * 7), 13 + d.x) > keep) continue;

        // footprint
        let w = 7.2 + hash2(gx, gz, 21) * 4.8;
        let dp = 7.2 + hash2(gx, gz, 22) * 4.8;
        // heights by style
        let h;
        let rot = Math.round(hash2(gx, gz, 23) * 4) * (Math.PI / 2) + (hash2(gx, gz, 24) - 0.5) * 0.12;
        if (styleId === "modern") {
          h = 22 + hash2(gx, gz, 25) * 30;
          w = 9.5 + hash2(gx, gz, 26) * 4.5; dp = 9.5 + hash2(gx, gz, 27) * 4.5;
        } else if (styleId === "casbah") {
          h = 4.6 + hash2(gx, gz, 25) * 5.2; w = 5 + hash2(gx, gz, 26) * 2.4; dp = 5 + hash2(gx, gz, 27) * 2.4;
        } else if (styleId === "mzab") {
          h = 5.5 + hash2(gx, gz, 25) * 6.5; w = 5.6 + hash2(gx, gz, 26) * 2.2; dp = 5.6 + hash2(gx, gz, 27) * 2.2;
        } else if (styleId === "brick") {
          h = 7 + hash2(gx, gz, 25) * 8; w = 7 + hash2(gx, gz, 26) * 3; dp = 7 + hash2(gx, gz, 27) * 3;
        } else if (styleId === "andalus") {
          h = 6 + hash2(gx, gz, 25) * 5.5;
        } else {
          h = 9 + hash2(gx, gz, 25) * 13;
          // a few taller towers in the capital / Oran centre
          if ((d.id === "central" || d.id === "oran") && hash2(gx, gz, 28) < 0.16) h += 14 + hash2(gx, gz, 29) * 16;
        }
        // keep buildings on their pad (not on cliffs/water)
        const y = terrain.heightAt(jx, jz) - 0.35;
        // check corners are ok
        let ok = true;
        for (const [ox, oz] of [[-w / 2, -dp / 2], [w / 2, -dp / 2], [-w / 2, dp / 2], [w / 2, dp / 2]]) {
          const s = terrain.seaAt(jx + ox, jz + oz);
          if (s > 0.2) { ok = false; break; }
          const hh = terrain.heightAt(jx + ox, jz + oz);
          if (hh < -0.5) { ok = false; break; }
        }
        if (!ok) continue;

        const color = pal[Math.floor(hash2(gx, gz, 30) * pal.length) % pal.length];
        const variantIdx = Math.floor(hash2(gx, gz, 31) * facMat[styleId].length);
        // Choose the mesh bucket material by index
        plans[styleId].push({ idx: variantIdx, x: jx, y, z: jz, w, d: dp, h, rot, color, district: d });

        // collider (axis aligned around rotated box — use rotated half extents)
        const hw = Math.abs(Math.cos(rot)) * w / 2 + Math.abs(Math.sin(rot)) * dp / 2;
        const hd = Math.abs(Math.sin(rot)) * w / 2 + Math.abs(Math.cos(rot)) * dp / 2;
        colliders.add(jx, jz, hw * 2, hd * 2, y - 2, y + h + 1.5, styleId === "modern" ? "tower" : "building");

        // flat roof slab with parapet (visible from hills) — for non-modern
        if (styleId !== "modern") {
          roofs.push({ x: jx, y: y + h + 0.15, z: jz, w: w + 0.5, d: dp + 0.5, rot, pitched: styleId === "brick" && hash2(gx, gz, 33) < 0.7, h: 1.7 });
          if (styleId === "brick" && hash2(gx, gz, 33) < 0.7) roofs[roofs.length - 1].y = y + h - 0.1;
        }
        // shop awning + door on the road-facing side for street-level buildings
        const d2 = dist < d.r * 0.9 && h < 16 && styleId !== "modern" && styleId !== "casbah";
        if (d2 && hash2(gx, gz, 35) < 0.55) {
          // face the nearest road if any
          const near = nearestRoadDir(jx, jz);
          const faceRot = near !== null ? Math.atan2(near.dz, near.dx) : rot;
          const off = w / 2 + 0.3;
          awnings.push({ x: jx + Math.cos(faceRot) * off, y: y + 2.5, z: jz + Math.sin(faceRot) * off, rot: faceRot, w: Math.min(w * 0.8, 4.5) });
          doors.push({ x: jx + Math.cos(faceRot) * (w / 2 + 0.02), y: y, z: jz + Math.sin(faceRot) * (w / 2 + 0.02), rot: faceRot, mat: hash2(gx, gz, 36) < 0.5 ? 0 : 1 });
        }
      }
    }
  }

  /* ── build instanced meshes ── */
  const counts = {};
  const _m = new THREE.Matrix4(), _q = new THREE.Quaternion(), _p = new THREE.Vector3(), _s = new THREE.Vector3(), _e = new THREE.Euler(), _c = new THREE.Color();

  // For a BoxGeometry with 6 faces, UVs map 0..1 per face. We scale the UVs per instance height
  // by using a per-instance transformed geometry clone?  Cheaper: we scale the *texture repeat* per
  // material to match the most common dimensions, and accept small stretch differences.
  for (const styleId of Object.keys(plans)) {
    const list = plans[styleId];
    counts[styleId] = list.length;
    if (!list.length) continue;
    for (let mi = 0; mi < facMat[styleId].length; mi++) {
      const bucket = list.filter((b) => b.idx === mi);
      if (!bucket.length) continue;
      const geo = buildFacadeBoxGeo(styleId).clone();
      const uvScale = new Float32Array(bucket.length * 4);
      bucket.forEach((b, i) => {
        const k = UV_SCALE[styleId] || UV_SCALE.plaster;
        uvScale[i * 4 + 0] = b.w / k.w;           // u repeat on ±z faces
        uvScale[i * 4 + 1] = b.d / k.w;           // u repeat on ±x faces
        uvScale[i * 4 + 2] = Math.max(0.5, b.h / k.h); // v repeat from the height
        uvScale[i * 4 + 3] = 0;
      });
      geo.setAttribute("aUvScale", new THREE.InstancedBufferAttribute(uvScale, 4));
      const mesh = new THREE.InstancedMesh(geo, facMat[styleId][mi], bucket.length);
      bucket.forEach((b, i) => {
        _e.set(0, b.rot, 0); _q.setFromEuler(_e);
        _m.compose(_p.set(b.x, b.y + b.h / 2, b.z), _q, _s.set(b.w, b.h, b.d));
        mesh.setMatrixAt(i, _m);
        _c.setHex(b.color); mesh.setColorAt(i, _c);
      });
      mesh.castShadow = true; mesh.receiveShadow = true;
      mesh.instanceMatrix.needsUpdate = true;
      if (mesh.instanceColor) mesh.instanceColor.needsUpdate = true;
      mesh.frustumCulled = false;
      group.add(mesh);
    }
  }

  // roofs: flat parapet slabs + pitched tile roofs for brick houses
  if (roofs.length) {
    const flat = roofs.filter((r) => !r.pitched);
    const pitched = roofs.filter((r) => r.pitched);
    const slabGeo = new THREE.BoxGeometry(1, 1, 1);
    const slabMesh = new THREE.InstancedMesh(slabGeo, parapetMat, flat.length);
    flat.forEach((r, i) => {
      _e.set(0, r.rot, 0); _q.setFromEuler(_e);
      _m.compose(_p.set(r.x, r.y + 0.28, r.z), _q, _s.set(r.w, 0.56, r.d));
      slabMesh.setMatrixAt(i, _m);
    });
    slabMesh.receiveShadow = true; slabMesh.frustumCulled = false; slabMesh.instanceMatrix.needsUpdate = true;
    group.add(slabMesh);

    // pitched: prism geometry (ridge along x)
    const prism = buildPitchedRoofGeo();
    const pMesh = new THREE.InstancedMesh(prism, roofMat, pitched.length);
    pitched.forEach((r, i) => {
      _e.set(0, r.rot, 0); _q.setFromEuler(_e);
      _m.compose(_p.set(r.x, r.y, r.z), _q, _s.set(r.w, r.h, r.d));
      pMesh.setMatrixAt(i, _m);
    });
    pMesh.castShadow = true; pMesh.receiveShadow = true; pMesh.frustumCulled = false; pMesh.instanceMatrix.needsUpdate = true;
    group.add(pMesh);
  }

  // awnings + doors
  if (awnings.length) {
    const ag = new THREE.BoxGeometry(1, 0.08, 1.7);
    const am = new THREE.InstancedMesh(ag, awningMat, awnings.length);
    const sw = [];
    awnings.forEach((a, i) => {
      // local +z of the box must point away from the wall (along the face direction)
      _e.set(0.3, Math.PI / 2 - a.rot, 0, "YXZ"); _q.setFromEuler(_e);
      _m.compose(_p.set(a.x + Math.cos(a.rot) * 0.75, a.y, a.z + Math.sin(a.rot) * 0.75), _q, _s.set(a.w, 1, 1));
      am.setMatrixAt(i, _m);
      sw.push(a);
    });
    am.castShadow = true; am.frustumCulled = false; am.instanceMatrix.needsUpdate = true;
    group.add(am);
    // shop windows under every awning (dark glass with warm light at night)
    const shopMat = new THREE.MeshStandardMaterial({ color: 0x1b2b3a, roughness: 0.15, metalness: 0.6, emissive: 0xffc46a, emissiveIntensity: 0 });
    const sg = new THREE.BoxGeometry(1, 2.1, 0.08);
    const sm = new THREE.InstancedMesh(sg, shopMat, sw.length);
    sw.forEach((a, i) => {
      _e.set(0, Math.PI / 2 - a.rot, 0, "YXZ"); _q.setFromEuler(_e);
      _m.compose(_p.set(a.x, a.y - 1.15, a.z), _q, _s.set(Math.max(2.2, a.w - 0.8), 1, 1));
      sm.setMatrixAt(i, _m);
    });
    sm.frustumCulled = false; sm.instanceMatrix.needsUpdate = true;
    group.add(sm);
    shopLight = shopMat;
  }
  if (doors.length) {
    const dg = new THREE.BoxGeometry(1.5, 2.6, 0.14);
    const dm0 = new THREE.InstancedMesh(dg, doorMat, doors.filter((d) => d.mat === 0).length || 1);
    const dm1 = new THREE.InstancedMesh(dg, greenDoorMat, doors.filter((d) => d.mat === 1).length || 1);
    let i0 = 0, i1 = 0;
    for (const d of doors) {
      _e.set(0, -d.rot + Math.PI / 2, 0); _q.setFromEuler(_e);
      _m.compose(_p.set(d.x, d.y + 4.3, d.z), _q, _s.set(1, 1, 1));
      if (d.mat === 0) { dm0.setMatrixAt(i0++, _m); } else { dm1.setMatrixAt(i1++, _m); }
    }
    dm0.count = i0; dm1.count = i1;
    dm0.frustumCulled = dm1.frustumCulled = false;
    dm0.instanceMatrix.needsUpdate = dm1.instanceMatrix.needsUpdate = true;
    group.add(dm0, dm1);
  }

  // windows glow at night: swap building material emissive
  function update(nightF) {
    if (shopLight) shopLight.emissiveIntensity = 0.15 + nightF * 1.35;
    for (const styleId of Object.keys(facMat)) {
      for (const mat of facMat[styleId]) {
        if (!mat.emissive) continue;
        mat.emissive.setRGB(1.0, 0.72, 0.36);
        mat.emissiveIntensity = nightF * 0.05;
      }
    }
  }

  /* ── district squares: zellige / mosaic / paving quads conforming to the terrain ── */
  const zTex = TEX.zellige(); zTex.map.repeat.set(1, 1); if (zTex.bump) zTex.bump.repeat.set(1, 1);
  const paveTex = TEX.sidewalk(); paveTex.map.repeat.set(1, 1); paveTex.bump.repeat.set(1, 1);
  const mosaTex = TEX.mosaicFloor(); mosaTex.map.repeat.set(1, 1); mosaTex.bump.repeat.set(1, 1);
  const sqMats = {
    zellige: new THREE.MeshStandardMaterial({ map: zTex.map, normalMap: zTex.bump, roughness: 0.55 }),
    mosaic: new THREE.MeshStandardMaterial({ map: mosaTex.map, normalMap: mosaTex.bump, roughness: 0.7 }),
    paving: new THREE.MeshStandardMaterial({ map: paveTex.map, normalMap: paveTex.bump, roughness: 0.9 }),
  };
  const squares = [
    { d: "casbah", mat: "mosaic", w: 26, dd: 20, off: [14, 20] },
    { d: "bab", mat: "zellige", w: 30, dd: 30, off: [0, 2] },
    { d: "hydra", mat: "paving", w: 34, dd: 30, off: [0, 0] },
    { d: "oran", mat: "zellige", w: 30, dd: 24, off: [4, 18] },
    { d: "tlemcen", mat: "zellige", w: 26, dd: 22, off: [0, 20] },
    { d: "ghardaia", mat: "paving", w: 24, dd: 22, off: [0, 15] },
    { d: "annaba", mat: "mosaic", w: 22, dd: 22, off: [0, 0] },
    { d: "tizi", mat: "paving", w: 18, dd: 18, off: [0, 0] },
    { d: "constantine", mat: "paving", w: 24, dd: 16, off: [0, -18] },
  ];
  for (const sq of squares) {
    const d = DISTRICTS.find((x) => x.id === sq.d);
    if (!d) continue;
    const cx = d.x + sq.off[0], cz = d.z + sq.off[1];
    // keep the square inside the map & above water
    if (terrain.seaAt(cx, cz) > 0.2) continue;
    const geo = conformQuad(terrain, cx, cz, sq.w, sq.dd, sq.d === "maqam" ? 0.0 : 0.13, 8, 8);
    const m = new THREE.Mesh(geo, sqMats[sq.mat]);
    m.receiveShadow = true;
    group.add(m);
  }

  return { group, update, counts };
}

/* ── facade geometry: plain box; UV repeats come from the per-instance aUvScale attribute ── */
const UV_SCALE = {
  plaster: { w: 8.8, h: 9.3 }, modern: { w: 10.5, h: 10.2 }, casbah: { w: 6.2, h: 6.6 },
  brick: { w: 8.4, h: 9.0 }, mzab: { w: 7.0, h: 8.6 }, andalus: { w: 9.0, h: 8.4 },
};
const geoCache = new Map();
function buildFacadeBoxGeo(styleId) {
  if (geoCache.has(styleId)) return geoCache.get(styleId);
  const g = new THREE.BoxGeometry(1, 1, 1);
  geoCache.set(styleId, g);
  return g;
}

// pitched roof: triangular prism, ridge along local X, base 1×1, height 1
function buildPitchedRoofGeo() {
  const pos = [], uv = [], idx = [];
  // 4 faces: two slopes + two gable triangles
  const v = [
    // slope +z
    -0.5, 0, 0.5, 0.5, 0, 0.5, 0.5, 1, 0, -0.5, 1, 0,
    // slope -z
    0.5, 0, -0.5, -0.5, 0, -0.5, -0.5, 1, 0, 0.5, 1, 0,
    // gable -x
    -0.5, 0, -0.5, -0.5, 0, 0.5, -0.5, 1, 0,
    // gable +x
    0.5, 0, 0.5, 0.5, 0, -0.5, 0.5, 1, 0,
  ];
  const uvs = [
    0, 0, 2, 0, 2, 1, 0, 1,
    0, 0, 2, 0, 2, 1, 0, 1,
    0, 0, 1, 0, 0.5, 1,
    0, 0, 1, 0, 0.5, 1,
  ];
  pos.push(...v); uv.push(...uvs);
  idx.push(0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7, 8, 9, 10, 11, 12, 13);
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.Float32BufferAttribute(pos, 3));
  g.setAttribute("uv", new THREE.Float32BufferAttribute(uv, 2));
  g.setIndex(idx);
  g.computeVertexNormals();
  return g;
}

/** direction vector from a point toward the nearest road (for shop fronts) */
function nearestRoadDir(x, z) {
  let best = null, bd = 26;
  for (const r of ROADS) {
    if (r.kind !== "road") continue;
    const dx = r.x1 - r.x0, dz = r.z1 - r.z0;
    const len2 = dx * dx + dz * dz || 1e-6;
    let t = clamp(((x - r.x0) * dx + (z - r.z0) * dz) / len2, 0, 1);
    const cx = r.x0 + dx * t, cz = r.z0 + dz * t;
    const d = Math.hypot(x - cx, z - cz);
    if (d < bd) { bd = d; best = { dx: cx - x, dz: cz - z }; }
  }
  if (!best) return null;
  const l = Math.hypot(best.dx, best.dz) || 1;
  return { dx: best.dx / l, dz: best.dz / l };
}
