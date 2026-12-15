/* DZ World — landmarks.js
 * The monuments of Algeria, modelled in code:
 *  · مقام الشهيد (Maqam Echahid) — 3 concrete palm fronds, gold calligraphy bands,
 *    marble plaza, zellige ring, the eternal flame that burns day & night.
 *  · برج الجزائر (central tower) + نافورة ساحة الشهداء (fountain).
 *  · جامع كتشاوة (Ketchaoua-style mosque) + قصر الداي (Casbah) + ساحة باب الوادي.
 *  · أبراج حيدرة (Hydra towers) · مسرح وهران · مسجد سيدي بومدين (Tlemcen).
 *  · جسور قسنطينة المعلّقة · سوق غرداية · خيم الطوارق · كورنيش عنابة · ميناء بجاية.
 *  · قرية القبائل بتيزي وزو.
 */
import * as THREE from "three";
import { mergeGeometries } from "three/addons/BufferGeometryUtils.js";
import { DISTRICTS, districtById, conformQuad } from "./layout.js";
import { clamp, lerp, hash2, mulberry32, canvas2d, makeTexture, TAU } from "./utils.js";
import * as TEX from "./textures.js";

const _v = new THREE.Vector3(), _q = new THREE.Quaternion(), _e = new THREE.Euler(), _m = new THREE.Matrix4();

export function createLandmarks(terrain, colliders, scene) {
  const group = new THREE.Group();
  group.name = "landmarks";
  scene.add(group);
  const flags = [];        // waving cloth
  const flames = [];       // flame sprite rigs
  const fountains = [];    // particle fountains
  const blinkers = [];     // red aviation lights

  const gy = (x, z) => terrain.heightAt(x, z);

  /* ── shared materials ── */
  const concreteTex = TEX.monumentPanel();
  concreteTex.map.repeat.set(1, 1);
  const concreteMat = new THREE.MeshStandardMaterial({
    color: 0xece6d8, roughness: 0.72, metalness: 0.04,
    normalMap: concreteTex.bump, normalScale: new THREE.Vector2(0.9, 0.9),
  });
  const concretePlain = new THREE.MeshStandardMaterial({ color: 0xdcd5c4, roughness: 0.8, metalness: 0.03, normalMap: concreteTex.bump, normalScale: new THREE.Vector2(0.6, 0.6) });
  const goldMat = new THREE.MeshStandardMaterial({ color: 0xd9a93c, roughness: 0.28, metalness: 0.92, emissive: 0x3a2600, emissiveIntensity: 0.35 });
  const bronzeMat = new THREE.MeshStandardMaterial({ color: 0x6e5632, roughness: 0.45, metalness: 0.8 });
  const glassMat = new THREE.MeshStandardMaterial({ color: 0x274a68, roughness: 0.1, metalness: 0.92, envMapIntensity: 1.4 });
  const glassLightMat = new THREE.MeshStandardMaterial({ color: 0x4f7ea3, roughness: 0.08, metalness: 0.9, envMapIntensity: 1.5 });
  const darkMetal = new THREE.MeshStandardMaterial({ color: 0x2b3037, roughness: 0.4, metalness: 0.8 });
  const whitePlaster = new THREE.MeshStandardMaterial({ color: 0xf4efe4, roughness: 0.85 });
  const marbleTex = TEX.marble();
  const marbleMat = new THREE.MeshStandardMaterial({ map: marbleTex.map, normalMap: marbleTex.bump, roughness: 0.32, metalness: 0.05, color: 0xffffff });
  const zelligeTex = TEX.zellige();
  const zelligeMat = new THREE.MeshStandardMaterial({ map: zelligeTex.map, normalMap: zelligeTex.bump, roughness: 0.32, metalness: 0.08 });
  const mosaicTex = TEX.mosaicFloor();
  mosaicTex.map.repeat.set(10, 10); mosaicTex.bump.repeat.set(10, 10);
  const plazaMat = new THREE.MeshStandardMaterial({ map: mosaicTex.map, normalMap: mosaicTex.bump, roughness: 0.78 });
  const greenTileTex = makeGreenTileTexture();
  greenTileTex.repeat.set(4, 4);
  const greenTileMat = new THREE.MeshStandardMaterial({ map: greenTileTex, roughness: 0.35, metalness: 0.1 });

  const addBox = (cx, cz, w, d, y0, y1, tag = "lm") => colliders.add(cx, cz, w, d, y0, y1, tag);
  const addCyl = (cx, cz, r, y0, y1, tag = "lm") => colliders.add(cx, cz, r * 2, r * 2, y0, y1, tag);

  function mesh(geo, mat, x = 0, y = 0, z = 0, parent = group) {
    const m = new THREE.Mesh(geo, mat);
    m.position.set(x, y, z);
    m.castShadow = true; m.receiveShadow = true;
    parent.add(m);
    return m;
  }

  /* ══════════════════════════════════════════════════════════
   *  1 · مقام الشهيد — MAQAM ECHAHID
   * ══════════════════════════════════════════════════════════ */
  (function buildMaqam() {
    const d = districtById("maqam");
    const bx = d.x, bz = d.z;
    const by = gy(bx, bz);
    const G = new THREE.Group();
    G.position.set(bx, by, bz);
    group.add(G);

    // — plaza: big mosaic disc + zellige ring + step ring
    const disc = mesh(new THREE.CircleGeometry(44, 72).rotateX(-Math.PI / 2), plazaMat, 0, 0.16, 0, G);
    disc.castShadow = false;
    const ring = mesh(new THREE.RingGeometry(23.5, 25.5, 72).rotateX(-Math.PI / 2), zelligeMat, 0, 0.19, 0, G);
    ring.castShadow = false;
    const ring2 = mesh(new THREE.RingGeometry(40, 42, 72).rotateX(-Math.PI / 2), zelligeMat, 0, 0.19, 0, G);
    ring2.castShadow = false;
    // radial walkways (8) in marble
    for (let i = 0; i < 8; i++) {
      const a = (i / 8) * TAU + 0.2;
      const w = mesh(new THREE.BoxGeometry(3.4, 0.12, 17), marbleMat, Math.cos(a) * 33, 0.2, Math.sin(a) * 33, G);
      w.rotation.y = -a + Math.PI / 2;
    }

    // — stepped base (3 tiers)
    const tierGeo = [new THREE.CylinderGeometry(11.5, 12.5, 1.1, 48), new THREE.CylinderGeometry(9.5, 10.5, 1.0, 48), new THREE.CylinderGeometry(7.5, 8.5, 1.0, 48)];
    tierGeo.forEach((g, i) => mesh(g, i === 1 ? marbleMat : concreteMat, 0, 0.55 + i * 1.05, 0, G));
    addCyl(bx, bz, 11, by, by + 3, "maqam");

    // — central drum + bronze doors (crypt entrance)
    mesh(new THREE.CylinderGeometry(4.6, 5.0, 3.4, 32), concreteMat, 0, 4.7, 0, G);
    const doorG = new THREE.Group(); doorG.position.set(0, 3.0, 4.9); G.add(doorG);
    mesh(new THREE.BoxGeometry(3.0, 3.6, 0.5), zelligeMat, 0, 1.8, 0, doorG);
    mesh(new THREE.BoxGeometry(2.0, 3.0, 0.2), bronzeMat, 0, 1.5, 0.3, doorG);
    mesh(new THREE.BoxGeometry(0.08, 3.0, 0.24), goldMat, 0, 1.5, 0.32, doorG);
    // inscription band (gold)
    mesh(new THREE.CylinderGeometry(4.72, 4.72, 0.5, 32, 1, true), goldMat, 0, 3.85, 0, G);

    // — the three fronds: wide at the base (tripod), curving inward to meet at the apex (like the real Maqam)
    const H = 38, R0 = 6.6, W0 = 6.4, T0 = 1.8;
    const frondGeo = buildFrondGeometry(H, R0, W0, T0);
    const bandGeo = buildBandGeometry(H, R0, W0, T0, 0.44, 0.72, 1.16);
    const medallionGeo = new THREE.CircleGeometry(1.35, 28);
    const angles = [-Math.PI / 2, Math.PI / 6, (5 * Math.PI) / 6];
    // three angled buttress legs (the monument's pylons) and their zellige collars
    angles.forEach((a) => {
      const L = new THREE.Group(); L.rotation.y = -a; G.add(L);
      const leg = mesh(new THREE.BoxGeometry(2.6, 8.5, 4.4), concretePlain, 5.0, 4.4, 0, L);
      leg.rotation.z = -0.52;
      mesh(new THREE.BoxGeometry(3.0, 0.7, 4.8), zelligeMat, 3.0, 6.2, 0, L).rotation.z = -0.52;
      mesh(new THREE.BoxGeometry(3.4, 0.8, 5.2), concreteMat, 6.9, 0.75, 0, L);
    });
    angles.forEach((a, i) => {
      const F = new THREE.Group();
      F.rotation.y = -a;
      F.position.y = 3.2;
      G.add(F);
      mesh(frondGeo, concreteMat, 0, 0, 0, F);
      // gold relief band hugging the outer face (44 % → 72 % of the height)
      mesh(bandGeo, makeCalligraphyBandMaterial(), 0, 0, 0, F);
      // golden medallion with a ten-point star
      const fr = frondFrame(0.6, H, R0);
      const med = mesh(medallionGeo, goldMat, 0, 0, 0, F);
      med.position.copy(fr.center).addScaledVector(fr.normal, fr.thick * 0.5 + 0.06);
      med.quaternion.setFromUnitVectors(new THREE.Vector3(0, 0, 1), fr.normal);
      const star = mesh(new THREE.CircleGeometry(0.95, 10), new THREE.MeshStandardMaterial({ color: 0xb08a2e, metalness: 0.85, roughness: 0.35 }), 0, 0, 0.03, med);
      star.rotation.z = 0.3;
    });
    // — eternal flame crowning the apex where the three fronds meet
    const apexY = 3.2 + H;
    mesh(new THREE.CylinderGeometry(1.05, 0.72, 1.15, 16), goldMat, 0, apexY + 0.35, 0, G);
    const bowl = mesh(new THREE.SphereGeometry(1.05, 18, 10, 0, TAU, 0, Math.PI / 2), goldMat, 0, apexY + 0.85, 0, G);
    bowl.scale.set(1, 0.6, 1);
    const flameP = new THREE.Vector3(0, apexY + 1.5, 0);
    const flame = makeFlameRig(flameP, 3.6);
    G.add(flame.group);
    flames.push(flame);
    const fl = new THREE.PointLight(0xffa040, 46, 60, 1.7);
    fl.position.set(0, apexY + 3.0, 0);
    G.add(fl);
    flame.light = fl;

    // — plaza lamp posts with zellige caps (decorative, short)
    for (let i = 0; i < 12; i++) {
      const a = (i / 12) * TAU;
      const x = Math.cos(a) * 27.5, z = Math.sin(a) * 27.5;
      mesh(new THREE.CylinderGeometry(0.14, 0.2, 2.2, 8), darkMetal, x, 1.2, z, G);
      mesh(new THREE.SphereGeometry(0.34, 12, 10), new THREE.MeshBasicMaterial({ color: 0xfff0c0 }), x, 2.55, z, G);
    }
    // — flag poles ×4 (Algerian flags, animated)
    for (let i = 0; i < 4; i++) {
      const a = Math.PI / 4 + (i / 4) * TAU;
      const x = Math.cos(a) * 30, z = Math.sin(a) * 30;
      mesh(new THREE.CylinderGeometry(0.06, 0.1, 13, 8), new THREE.MeshStandardMaterial({ color: 0xd8d8d8, metalness: 0.7, roughness: 0.35 }), x, 6.5, z, G);
      const flag = makeFlagMesh(3.8, 2.5);
      flag.position.set(x, 12.1, z); flag.rotation.y = -a + 0.6;
      G.add(flag); flags.push(flag);
    }
  })();

  /* ══════════════════════════════════════════════════════════
   *  2 · ساحة الشهداء — central plaza, fountain & tower
   * ══════════════════════════════════════════════════════════ */
  (function buildCentral() {
    // — fountain plaza in the SW quadrant of the great crossing
    const FX = -22, FZ = 22;
    const fy = gy(FX, FZ);
    const F = new THREE.Group(); F.position.set(FX, fy, FZ); group.add(F);
    // mosaic floor r=13 conforming to the terrain
    const floor = mesh(conformQuad(terrain, FX, FZ, 25, 25, 0.1, 8, 8), plazaMat, 0, -fy, 0, F);
    floor.position.set(-FX, 0.1 - fy, -FZ); floor.castShadow = false; floor.receiveShadow = true;
    mesh(new THREE.CylinderGeometry(8.2, 8.6, 0.9, 40), concreteMat, 0, 0.45, 0, F);
    const basinRim = mesh(new THREE.TorusGeometry(7.6, 0.34, 12, 48).rotateX(Math.PI / 2), marbleMat, 0, 1.0, 0, F);
    basinRim.castShadow = true;
    mesh(new THREE.CircleGeometry(7.3, 40).rotateX(-Math.PI / 2), new THREE.MeshStandardMaterial({ color: 0x2a7d9c, roughness: 0.12, metalness: 0.35, transparent: true, opacity: 0.82 }), 0, 0.86, 0, F).castShadow = false;
    mesh(new THREE.CylinderGeometry(0.55, 0.85, 3.4, 16), marbleMat, 0, 2.4, 0, F);
    mesh(new THREE.CylinderGeometry(1.9, 0.7, 0.4, 24), marbleMat, 0, 4.1, 0, F);
    mesh(new THREE.CylinderGeometry(0.35, 0.5, 2.0, 14), marbleMat, 0, 5.2, 0, F);
    mesh(new THREE.CylinderGeometry(1.15, 0.45, 0.32, 20), marbleMat, 0, 6.25, 0, F);
    mesh(new THREE.SphereGeometry(0.34, 14, 12), goldMat, 0, 6.85, 0, F);
    addCyl(FX, FZ, 8.4, fy, fy + 1.3, "fountain");
    const jets = makeFountain(7.0, 4.6, 160);
    jets.points.position.set(FX, fy + 0.92, FZ); group.add(jets.points);
    fountains.push(jets);
    // low zellige benches around
    for (let i = 0; i < 8; i++) {
      const a = (i / 8) * TAU + 0.39;
      const bx = FX + Math.cos(a) * 10.6, bz = FZ + Math.sin(a) * 10.6;
      if (Math.abs(bx) < 9.8 || Math.abs(bz) < 9.8) continue; // keep clear of the roads
      const b = mesh(new THREE.BoxGeometry(2.6, 0.55, 0.7), zelligeMat, Math.cos(a) * 10.6, 0.32, Math.sin(a) * 10.6, F);
      b.rotation.y = -a + Math.PI / 2;
      addBox(bx, bz, 2.4, 1.2, fy, fy + 0.7, "bench");
    }

    // — برج الجزائر: modern tower at (-22,-22) (reserved "towerA")
    const tx = -22, tz = -22, ty = gy(tx, tz);
    const T = new THREE.Group(); T.position.set(tx, ty, tz); group.add(T);
    mesh(new THREE.BoxGeometry(11, 5, 11), concretePlain, 0, 2.5, 0, T);
    let y0 = 5;
    const segs = [[8.2, 20], [7.2, 15], [6.1, 12], [5.0, 9]];
    segs.forEach(([w, h], i) => {
      mesh(new THREE.BoxGeometry(w, h, w), i % 2 ? glassLightMat : glassMat, 0, y0 + h / 2, 0, T);
      for (const [sx, sz] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) {
        mesh(new THREE.BoxGeometry(0.36, h, 0.36), concreteMat, (sx * w) / 2, y0 + h / 2, (sz * w) / 2, T);
      }
      mesh(new THREE.BoxGeometry(w + 0.5, 0.55, w + 0.5), goldMat, 0, y0 + h, 0, T);
      y0 += h;
    });
    mesh(new THREE.SphereGeometry(4.1, 24, 16, 0, TAU, 0, Math.PI / 2), glassLightMat, 0, y0, 0, T);
    mesh(new THREE.CylinderGeometry(0.16, 0.3, 10, 10), goldMat, 0, y0 + 4.1 + 5, 0, T);
    const cres = mesh(new THREE.TorusGeometry(1.1, 0.2, 8, 24, Math.PI * 1.45), goldMat, 0.4, y0 + 4.1 + 9.3, 0, T);
    cres.rotation.z = -0.5;
    addBox(tx, tz, 11.5, 11.5, ty, ty + y0 + 12, "tower");
    const beacon = new THREE.Mesh(new THREE.SphereGeometry(0.24, 8, 8), new THREE.MeshBasicMaterial({ color: 0xff3b30 }));
    beacon.position.set(0, y0 + 14.4, 0); T.add(beacon);
    blinkers.push({ mesh: beacon, phase: 0 });

    // — towers B (NE) and C (SE): apartment towers with rooftop details
    const towers = [
      { x: 22, z: -22, w: 12, d: 11, h: 36, mat: glassMat, balconies: true },
      { x: 24, z: 24, w: 11, d: 12, h: 26, mat: glassLightMat, balconies: true },
    ];
    for (const t of towers) {
      const ty2 = gy(t.x, t.z);
      const G = new THREE.Group(); G.position.set(t.x, ty2, t.z); group.add(G);
      mesh(new THREE.BoxGeometry(t.w, t.h, t.d), t.mat, 0, t.h / 2, 0, G);
      mesh(new THREE.BoxGeometry(t.w + 0.6, 0.5, t.d + 0.6), concreteMat, 0, t.h + 0.2, 0, G);
      mesh(new THREE.BoxGeometry(t.w * 0.4, 2.2, t.d * 0.4), concretePlain, 0, t.h + 1.5, 0, G);
      if (t.balconies) {
        for (let b = 0; b < Math.floor(t.h / 3.4); b++) {
          mesh(new THREE.BoxGeometry(t.w * 0.86, 0.16, 0.9), concreteMat, 0, 3.2 + b * 3.4, t.d / 2 + 0.45, G);
        }
      }
      addBox(t.x, t.z, t.w + 0.6, t.d + 0.6, ty2, ty2 + t.h + 2.5, "tower");
    }

    // — double arcade building (Djemaa el-Djazair style facade) at the south edge, facing the plaza
    const ax = -22, az = 44, ay = gy(ax, az);
    const A = new THREE.Group(); A.position.set(ax, ay, az); A.rotation.y = Math.PI; group.add(A);
    mesh(new THREE.BoxGeometry(26, 11, 9), whitePlaster, 0, 5.5, 0, A);
    for (let i = 0; i < 7; i++) {
      const x = -10.5 + i * 3.5;
      mesh(new THREE.CylinderGeometry(0.28, 0.34, 4.2, 10), zelligeMat, x - 1.55, 2.1, 4.95, A);
      mesh(new THREE.BoxGeometry(3.1, 1.4, 0.5), concreteMat, x, 4.9, 4.95, A);
      mesh(new THREE.CircleGeometry(1.1, 20, 0, Math.PI), zelligeMat, x, 4.2, 5.02, A).scale.set(1.15, 1, 1);
    }
    mesh(new THREE.BoxGeometry(26.6, 0.6, 9.6), concreteMat, 0, 11.3, 0, A);
    for (let i = 0; i < 3; i++) mesh(new THREE.SphereGeometry(1.5, 16, 12), greenTileMat, -8 + i * 8, 12.3, 0, A).scale.set(1, 0.7, 1);
    addBox(ax, az, 27, 10, ay, ay + 12.5, "building");
  })();

  /* ══════════════════════════════════════════════════════════
   *  3 · جامع كتشاوة (Ketchaoua-style mosque) — at the Casbah foot
   * ══════════════════════════════════════════════════════════ */
  (function buildMosque() {
    const mx = -61, mz = 20;
    const y = gy(mx, mz);
    const M = new THREE.Group(); M.position.set(mx, y, mz); M.rotation.y = 0.42; group.add(M);

    // prayer hall
    mesh(new THREE.BoxGeometry(23, 9, 15), whitePlaster, 0, 4.5, 0, M);
    // arcade in front (south side +z)
    for (let i = 0; i < 6; i++) {
      const x = -9.4 + i * 3.76;
      mesh(new THREE.CylinderGeometry(0.3, 0.36, 4.6, 10), marbleMat, x, 2.3, 8.2, M);
      mesh(new THREE.BoxGeometry(3.4, 1.5, 0.55), concreteMat, x + 1.88, 5.2, 8.2, M);
      mesh(new THREE.CircleGeometry(1.3, 18, 0, Math.PI), zelligeMat, x + 1.88, 4.45, 8.28, M);
    }
    mesh(new THREE.BoxGeometry(24.5, 0.7, 3.6), concreteMat, 0, 6.4, 8.6, M);
    // main dome on drum + green tiles + crescent
    mesh(new THREE.CylinderGeometry(5.2, 5.6, 2.2, 32), whitePlaster, 0, 10.1, 0, M);
    mesh(new THREE.SphereGeometry(5.2, 32, 18, 0, TAU, 0, Math.PI / 2), greenTileMat, 0, 11.2, 0, M).scale.set(1, 0.9, 1);
    mesh(new THREE.CylinderGeometry(0.1, 0.16, 3.4, 8), goldMat, 0, 16.9, 0, M);
    mesh(new THREE.CircleGeometry(0.75, 20, Math.PI * 0.15, Math.PI * 1.4), goldMat, 0.3, 19, 0, M).rotation.z = -0.6;
    // side domes
    for (const s of [-1, 1]) {
      mesh(new THREE.SphereGeometry(2.6, 20, 12, 0, TAU, 0, Math.PI / 2), greenTileMat, s * 7.8, 9.3, 0, M);
      mesh(new THREE.CylinderGeometry(2.6, 2.8, 0.9, 20), whitePlaster, s * 7.8, 8.9, 0, M);
    }
    // two minarets (square, arched openings, green-tiled lantern, crescent)
    for (const s of [-1, 1]) {
      const MN = new THREE.Group(); MN.position.set(s * 12.8, 0, 6.2); M.add(MN);
      mesh(new THREE.BoxGeometry(3.8, 15, 3.8), whitePlaster, 0, 7.5, 0, MN);
      mesh(new THREE.BoxGeometry(4.3, 0.5, 4.3), concreteMat, 0, 15.2, 0, MN);
      // balcony + lantern
      mesh(new THREE.BoxGeometry(3.2, 3.2, 3.2), whitePlaster, 0, 17, 0, MN);
      mesh(new THREE.BoxGeometry(3.5, 0.35, 3.5), zelligeMat, 0, 15.8, 0, MN);
      for (const f of [0, 1, 2, 3]) {
        const a = (f * Math.PI) / 2;
        const w = mesh(new THREE.CircleGeometry(1.0, 16, 0, Math.PI), darkMetal, Math.sin(a) * 1.62, 17.4, Math.cos(a) * 1.62, MN);
        w.rotation.y = a;
      }
      mesh(new THREE.SphereGeometry(1.7, 18, 12, 0, TAU, 0, Math.PI / 2), greenTileMat, 0, 18.6, 0, MN).scale.set(1, 1.1, 1);
      mesh(new THREE.CylinderGeometry(0.07, 0.12, 3.2, 8), goldMat, 0, 21.6, 0, MN);
      mesh(new THREE.CircleGeometry(0.55, 18, Math.PI * 0.15, Math.PI * 1.4), goldMat, 0.22, 23.4, 0, MN).rotation.z = -0.6;
      addBox(mx + s * 12.8 * Math.cos(-0.42) , mz + s * 12.8 * Math.sin(-0.42) + 6.2, 4.2, 4.2, y, y + 23, "minaret");
    }
    // courtyard floor (zellige) + ablution fountain
    mesh(new THREE.BoxGeometry(24, 0.2, 13), zelligeMat, 0, 0.2, 15.5, M).receiveShadow = true;
    mesh(new THREE.CylinderGeometry(2.4, 2.6, 0.7, 16), marbleMat, 0, 0.55, 15.5, M);
    const fj = makeFountain(1.7, 1.8, 64);
    fj.points.position.set(0, 1.0, 15.5); M.add(fj.points); fountains.push(fj);
    addBox(mx, mz, 25, 17, y, y + 12, "mosque");
  })();

  /* ══════════════════════════════════════════════════════════
   *  4 · قصر الداي (Casbah palace) + casbah stairs
   * ══════════════════════════════════════════════════════════ */
  (function buildCasbahPalace() {
    const px = -77, pz = 43;
    const y = gy(px, pz);
    const P = new THREE.Group(); P.position.set(px, y, pz); P.rotation.y = 0.3; group.add(P);
    // main palace block
    mesh(new THREE.BoxGeometry(16, 8.5, 13), whitePlaster, 0, 4.25, 0, P);
    // central courtyard-facing arcade (front +z)
    for (let i = 0; i < 4; i++) {
      const x = -5.6 + i * 3.75;
      mesh(new THREE.CylinderGeometry(0.26, 0.32, 3.8, 10), marbleMat, x, 1.9, 6.8, P);
      mesh(new THREE.BoxGeometry(3.2, 1.2, 0.5), concreteMat, x + 1.88, 4.4, 6.8, P);
      mesh(new THREE.CircleGeometry(1.15, 16, 0, Math.PI), zelligeMat, x + 1.88, 3.8, 6.86, P);
    }
    mesh(new THREE.BoxGeometry(16.8, 0.6, 1.8), concreteMat, 0, 5.3, 7.0, P);
    // upper floor with green shutters: small windows in zellige frames
    for (let i = 0; i < 5; i++) {
      mesh(new THREE.BoxGeometry(1.4, 2.0, 0.2), zelligeMat, -6 + i * 3, 6.7, 6.55, P);
      mesh(new THREE.BoxGeometry(0.95, 1.5, 0.22), new THREE.MeshStandardMaterial({ color: 0x2e7d5b, roughness: 0.6 }), -6 + i * 3, 6.7, 6.62, P);
    }
    mesh(new THREE.BoxGeometry(17, 0.5, 13.6), concreteMat, 0, 8.6, 0, P);
    // corner towers with green pyramid roofs (like the Casbah's Ottoman palaces)
    for (const [sx, sz] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) {
      mesh(new THREE.BoxGeometry(2.6, 10.5, 2.6), whitePlaster, sx * 7.2, 5.25, sz * 5.8, P);
      mesh(new THREE.ConeGeometry(2.1, 2.2, 4), greenTileMat, sx * 7.2, 11.6, sz * 5.8, P).rotation.y = Math.PI / 4;
    }
    // big zellige door
    mesh(new THREE.BoxGeometry(2.6, 3.4, 0.25), zelligeMat, 0, 1.9, 6.95, P);
    mesh(new THREE.BoxGeometry(1.8, 2.9, 0.3), new THREE.MeshStandardMaterial({ map: TEX.wood().map, color: 0x5d8fb5, roughness: 0.6 }), 0, 1.65, 7.0, P);
    addBox(px, pz, 17, 14, y, y + 12, "palace");
  })();

  /* ══════════════════════════════════════════════════════════
   *  5 · ساحة باب الوادي — arch monument, awning market
   * ══════════════════════════════════════════════════════════ */
  (function buildBabElOued() {
    const sx = -160, sz = -100; const y = gy(sx, sz);
    const S = new THREE.Group(); S.position.set(sx, y, sz); group.add(S);
    // triumphal arch (three arches)
    const arch = new THREE.Group(); arch.position.set(0, 0, 0); S.add(arch);
    mesh(new THREE.BoxGeometry(13, 2.2, 2.6), concreteMat, 0, 8.6, 0, arch);
    mesh(new THREE.BoxGeometry(13.6, 0.7, 3.1), concreteMat, 0, 9.9, 0, arch);
    for (const s of [-1, 1]) {
      mesh(new THREE.BoxGeometry(3.2, 7.6, 2.4), concreteMat, s * 4.9, 3.8, 0, arch);
      mesh(new THREE.BoxGeometry(3.8, 0.6, 2.9), concreteMat, s * 4.9, 0.3, 0, arch);
    }
    mesh(new THREE.CylinderGeometry(0.09, 0.09, 3.2, 8), goldMat, 0, 11.8, 0, arch);
    const flagA = makeFlagMesh(3.4, 2.2); flagA.position.set(1.8, 10.9, 0); arch.add(flagA); flags.push(flagA);
    // inscription plate
    mesh(new THREE.BoxGeometry(1.0, 4.6, 2.47), zelligeMat, 0, 3.6, 0, arch);
    addBox(sx - 4.9, sz, 3.4, 2.7, y, y + 10, "arch");
    addBox(sx + 4.9, sz, 3.4, 2.7, y, y + 10, "arch");

    // market stalls around the square
    const stallCols = [0xd21034, 0x006233, 0xf0b429, 0x1d5fa0, 0xd97b2a, 0x7a3fa0];
    const r = mulberry32(555);
    for (let i = 0; i < 9; i++) {
      const a = (i / 9) * TAU + 0.35;
      const rr = 14 + (i % 2) * 3;
      const px = Math.cos(a) * rr, pz = Math.sin(a) * rr;
      if (!colliders.isFree(sx + px, sz + pz, 2.2)) continue;
      const stall = new THREE.Group(); stall.position.set(px, 0, pz); stall.rotation.y = -a + Math.PI / 2; S.add(stall);
      mesh(new THREE.BoxGeometry(4.2, 0.9, 2.6), new THREE.MeshStandardMaterial({ map: TEX.wood().map, roughness: 0.8, color: 0xc9a273 }), 0, 0.45, 0, stall);
      mesh(new THREE.BoxGeometry(3.0, 0.5, 0.3), darkMetal, -0.5, 0.4, -1.2, stall); // goods
      // striped awning
      const c = stallCols[i % stallCols.length];
      const aw = mesh(new THREE.BoxGeometry(4.6, 0.08, 3.4), new THREE.MeshStandardMaterial({ color: c, roughness: 0.8, side: THREE.DoubleSide }), 0, 2.65, 0.35, stall);
      aw.rotation.x = 0.18;
      for (const [ox, oz] of [[-2.1, -1.6], [2.1, -1.6], [-2.1, 1.6], [2.1, 1.6]]) mesh(new THREE.CylinderGeometry(0.05, 0.05, 2.6, 6), darkMetal, ox, 1.3, oz, stall);
      addBox(sx + px, sz + pz, 4.2, 2.8, y, y + 2.6, "stall");
    }
    // produce crates (colored boxes) between stalls
    for (let i = 0; i < 16; i++) {
      const a = r() * TAU, rr = 8 + r() * 16;
      const px = sx + Math.cos(a) * rr, pz = sz + Math.sin(a) * rr;
      if (!colliders.isFree(px, pz, 0.7)) continue;
      const cc = [0xd94f2a, 0xe8c33a, 0x4f8a3a, 0x8a4f2a, 0xcf3a3a][i % 5];
      mesh(new THREE.BoxGeometry(0.9, 0.55, 0.65), new THREE.MeshStandardMaterial({ color: cc, roughness: 0.85 }), px, gy(px, pz) + 0.3, pz);
    }
  })();

  /* ══════════════════════════════════════════════════════════
   *  6 · أبراج حيدرة — Hydra business towers
   * ══════════════════════════════════════════════════════════ */
  (function buildHydra() {
    const cx = 63, cz = -164;
    const specs = [
      { x: -7, z: -5, w: 11, d: 11, h: 58, mat: glassMat },
      { x: 8, z: -3, w: 10, d: 12, h: 44, mat: glassLightMat },
      { x: 0, z: 8, w: 13, d: 9, h: 34, mat: glassMat },
    ];
    for (const s of specs) {
      const px = cx + s.x, pz = cz + s.z, y = gy(px, pz);
      const T = new THREE.Group(); T.position.set(px, y, pz); group.add(T);
      mesh(new THREE.BoxGeometry(s.w + 2, 4, s.d + 2), concretePlain, 0, 2, 0, T);
      mesh(new THREE.BoxGeometry(s.w, s.h, s.d), s.mat, 0, 4 + s.h / 2, 0, T);
      // vertical fins
      for (let i = -1; i <= 1; i++) mesh(new THREE.BoxGeometry(0.5, s.h, 0.5), concreteMat, i * (s.w / 2 - 0.3) * 0.92, 4 + s.h / 2, s.d / 2 + 0.1, T);
      mesh(new THREE.BoxGeometry(s.w + 1, 0.6, s.d + 1), concreteMat, 0, 4 + s.h + 0.3, 0, T);
      mesh(new THREE.BoxGeometry(s.w * 0.5, 3, s.d * 0.5), concretePlain, 0, 4 + s.h + 2, 0, T);
      mesh(new THREE.CylinderGeometry(0.1, 0.16, 9, 8), darkMetal, s.w * 0.2, 4 + s.h + 7, 0, T);
      const b = new THREE.Mesh(new THREE.SphereGeometry(0.3, 8, 8), new THREE.MeshBasicMaterial({ color: 0xff3b30 })); b.position.set(s.w * 0.2, 4 + s.h + 11.4, 0); T.add(b);
      blinkers.push({ mesh: b, phase: s.x });
      addBox(px, pz, s.w + 2, s.d + 2, y, y + s.h + 8, "tower");
    }
    // plaza floor
    mesh(new THREE.CylinderGeometry(17, 17, 0.3, 32), zelligeMat, cx, gy(cx, cz) + 0.16, cz).receiveShadow = true;
  })();

  /* ══════════════════════════════════════════════════════════
   *  7 · مسرح وهران — Oran theatre + corniche palm row
   * ══════════════════════════════════════════════════════════ */
  (function buildOran() {
    const ox = 216, oz = 129, y = gy(ox, oz);
    const O = new THREE.Group(); O.position.set(ox, y, oz); O.rotation.y = -0.5; group.add(O);
    // steps
    for (let i = 0; i < 3; i++) mesh(new THREE.BoxGeometry(22 - i * 1.6, 0.4, 6 - i * 0.7), marbleMat, 0, 0.2 + i * 0.4, 8 - i * 0.3, O);
    // main hall
    mesh(new THREE.BoxGeometry(20, 11, 13), new THREE.MeshStandardMaterial({ color: 0xf0e2c8, roughness: 0.8 }), 0, 5.8, 0, O);
    mesh(new THREE.BoxGeometry(21, 1.0, 14), concreteMat, 0, 11.6, 0, O);
    // pediment + big arched entrance + columns
    mesh(new THREE.BoxGeometry(9, 2.6, 1.4), concreteMat, 0, 12.6, 6, O);
    mesh(new THREE.CircleGeometry(2.0, 24, 0, Math.PI), zelligeMat, 0, 6.2, 6.56, O).scale.set(1.3, 1.25, 1);
    for (const s of [-1, 1]) {
      mesh(new THREE.CylinderGeometry(0.42, 0.5, 6.3, 12), marbleMat, s * 3.5, 3.3, 7.0, O);
      mesh(new THREE.CylinderGeometry(0.42, 0.5, 6.3, 12), marbleMat, s * 10, 3.3, 0.5, O);
      // arched windows
      for (let k = 0; k < 3; k++) mesh(new THREE.CircleGeometry(1.0, 18, 0, Math.PI), new THREE.MeshStandardMaterial({ color: 0x1f3448, roughness: 0.2, metalness: 0.6 }), s * (6 + k * 2.6), 8.6, 6.12, O);
    }
    // marquee sign «مسرح وهران»
    const sign = makeTextPanel("مسرح وهران", "THÉÂTRE D'ORAN", 0xb8262c, 420, 110);
    const sm = new THREE.Mesh(new THREE.BoxGeometry(12, 2.4, 0.25), [darkMetal, darkMetal, darkMetal, darkMetal, sign, darkMetal]);
    sm.position.set(0, 5.4, 7.6); sm.castShadow = true; O.add(sm);
    addBox(ox, oz, 22, 15, y, y + 13, "theatre");
  })();

  /* ══════════════════════════════════════════════════════════
   *  8 · مسجد سيدي بومدين — Tlemcen andalusian minaret & mosque
   * ══════════════════════════════════════════════════════════ */
  (function buildTlemcen() {
    const tx = -271, tz = 174, y = gy(tx, tz);
    const T = new THREE.Group(); T.position.set(tx, y, tz); T.rotation.y = 0.25; group.add(T);
    // prayer hall with pitched tile roof
    mesh(new THREE.BoxGeometry(18, 6.5, 14), whitePlaster, 0, 3.25, 0, T);
    mesh(new THREE.BoxGeometry(19, 0.5, 15), concreteMat, 0, 6.6, 0, T);
    // tiled roof prism
    const roof = mesh(buildRoofPrism(19, 3.2, 15), new THREE.MeshStandardMaterial({ map: TEX.roofTile().map, roughness: 0.85, color: 0xbfb6a8 }), 0, 6.8, 0, T);
    // dome
    mesh(new THREE.CylinderGeometry(3.6, 3.9, 1.6, 24), whitePlaster, 0, 8.0, 0, T);
    mesh(new THREE.SphereGeometry(3.6, 24, 14, 0, TAU, 0, Math.PI / 2), greenTileMat, 0, 8.8, 0, T).scale.set(1, 0.85, 1);
    mesh(new THREE.CylinderGeometry(0.08, 0.14, 2.8, 8), goldMat, 0, 12.1, 0, T);
    // andalusian square minaret: shaft + zellige bands + lantern + small dome
    const MN = new THREE.Group(); MN.position.set(11.5, 0, 2); T.add(MN);
    mesh(new THREE.BoxGeometry(4.2, 17, 4.2), whitePlaster, 0, 8.5, 0, MN);
    for (const yy of [5.2, 10.2, 15.2]) mesh(new THREE.BoxGeometry(4.5, 0.65, 4.5), zelligeMat, 0, yy, 0, MN);
    // twin arched openings on each face
    for (let f = 0; f < 4; f++) {
      const a = (f * Math.PI) / 2;
      for (const off of [-0.85, 0.85]) {
        const w = mesh(new THREE.CircleGeometry(0.62, 14, 0, Math.PI), darkMetal, Math.sin(a) * 2.13 + Math.cos(a) * off, 13.0, Math.cos(a) * 2.13 - Math.sin(a) * off, MN);
        w.rotation.y = a;
      }
    }
    mesh(new THREE.BoxGeometry(4.7, 0.45, 4.7), concreteMat, 0, 17.2, 0, MN);
    mesh(new THREE.BoxGeometry(2.9, 2.8, 2.9), whitePlaster, 0, 18.8, 0, MN);
    mesh(new THREE.SphereGeometry(1.5, 16, 10, 0, TAU, 0, Math.PI / 2), greenTileMat, 0, 20.1, 0, MN);
    mesh(new THREE.CylinderGeometry(0.06, 0.1, 2.4, 8), goldMat, 0, 22.2, 0, MN);
    addBox(tx, tz, 20, 16, y, y + 12, "mosque");
    // arcade courtyard wall
    for (let i = 0; i < 6; i++) {
      mesh(new THREE.CylinderGeometry(0.22, 0.28, 3.4, 8), marbleMat, -8 + i * 3.2, 1.7, 9.6, T);
      mesh(new THREE.BoxGeometry(3.0, 1.0, 0.45), concreteMat, -6.4 + i * 3.2, 3.7, 9.6, T);
    }
  })();

  /* ══════════════════════════════════════════════════════════
   *  9 · جسور قسنطينة — the hanging bridges (arch viaduct + cable-stayed)
   * ══════════════════════════════════════════════════════════ */
  (function buildConstantine() {
    // arch viaduct — spans over the N-S road at z=-235 (centre x=0? road at x=0; district at x=165 → bridge centred x=165 doesn't cross the road).
    // Instead: bridges span the road x=0..330 ring? Keep them near the district, crossing the E-W local approach:
    // Bridge 1 (stone arches) at (165, -235) spanning 56 m along x.
    const bx = 165, bz = -235;
    const ry = gy(bx, bz);
    const deckY = ry + 10;
    const B = new THREE.Group(); B.position.set(bx, 0, bz); group.add(B);
    for (const [w, mat] of [[0.6, concreteMat]]) {
      mesh(new THREE.BoxGeometry(58, 1.1, 7.2), marbleMat, 0, deckY, 0, B);
      mesh(new THREE.BoxGeometry(58, 0.9, 0.35), concreteMat, 0, deckY + 0.9, 3.4, B);
      mesh(new THREE.BoxGeometry(58, 0.9, 0.35), concreteMat, 0, deckY + 0.9, -3.4, B);
    }
    // 3 stone arches under the deck (TorusGeometry half)
    for (const ox of [-18, 0, 18]) {
      const arch = mesh(new THREE.TorusGeometry(8.4, 1.15, 10, 28, Math.PI), concreteMat, ox, deckY - 0.6, 0, B);
      arch.rotation.y = 0;
      // spandrel fillers
      mesh(new THREE.BoxGeometry(17, 1.0, 6.6), concreteMat, ox, deckY - 8.6, 0, B);
    }
    // piers
    for (const ox of [-27, -9, 9, 27]) {
      const py = gy(bx + ox, bz);
      const h = deckY - py;
      mesh(new THREE.BoxGeometry(2.4, h, 6.2), concreteMat, ox, py + h / 2, 0, B);
    }

    // Bridge 2: cable-stayed (Sidi Rached vibe) at (165, -196) spanning along x
    const b2z = -196;
    const B2 = new THREE.Group(); B2.position.set(bx, 0, b2z); group.add(B2);
    const ry2 = gy(bx, b2z);
    const dy2 = ry2 + 11;
    mesh(new THREE.BoxGeometry(52, 0.95, 8.2), darkMetal, 0, dy2, 0, B2);
    mesh(new THREE.BoxGeometry(52, 0.6, 0.3), goldMat, 0, dy2 + 0.75, 4.05, B2);
    mesh(new THREE.BoxGeometry(52, 0.6, 0.3), goldMat, 0, dy2 + 0.75, -4.05, B2);
    // A-frame pylons at ±20
    for (const ox of [-20, 20]) {
      const py = gy(bx + ox, b2z);
      const H = dy2 - py + 17;
      for (const sz of [-1, 1]) {
        const leg = mesh(new THREE.CylinderGeometry(0.5, 0.8, H, 10), concreteMat, ox, py + H / 2, 0, B2);
        leg.position.z = sz * 2.2; leg.position.x = ox + sz * 0.0;
      }
      // crossbeams
      for (const hy of [0.45, 0.8, 0.98]) mesh(new THREE.BoxGeometry(0.7, 0.7, 4.8), concreteMat, ox, py + H * hy, 0, B2);
      // cables (thin cylinders, fan)
      for (let k = 0; k < 7; k++) {
        for (const dir of [-1, 1]) {
          const deckX = ox + dir * (2 + k * 2.4);
          const topY = py + H * (0.98 - k * 0.05);
          const len = Math.hypot(deckX - ox, topY - dy2, 3);
          const cable = new THREE.Mesh(new THREE.CylinderGeometry(0.045, 0.045, len, 5), darkMetal);
          cable.position.set((ox + deckX) / 2, (topY + dy2) / 2, 0);
          cable.rotation.z = Math.atan2(deckX - ox, topY - dy2);
          B2.add(cable);
        }
      }
      mesh(new THREE.BoxGeometry(1.5, 1.4, 5.4), concreteMat, ox, py + H + 0.3, 0, B2);
    }
    // approach piers
    for (const ox of [-14, 14]) {
      const py = gy(bx + ox, b2z);
      mesh(new THREE.BoxGeometry(1.6, dy2 - py, 7.4), concreteMat, ox, py + (dy2 - py) / 2, 0, B2);
    }
    // the famous red/white banded school (Yema) at (183,-219)
    const sx = 183, sz = -219, sy = gy(sx, sz);
    const S = new THREE.Group(); S.position.set(sx, sy, sz); S.rotation.y = 0.3; group.add(S);
    mesh(new THREE.BoxGeometry(15, 10, 11), new THREE.MeshStandardMaterial({ map: TEX.facadeBrick(true).map, normalMap: TEX.facadeBrick(true).bump, roughness: 0.85 }), 0, 5, 0, S);
    mesh(new THREE.BoxGeometry(15.8, 0.6, 11.8), concreteMat, 0, 10.3, 0, S);
    mesh(new THREE.BoxGeometry(6, 2.2, 1.0), concreteMat, 0, 11.6, 5.2, S);
    addBox(sx, sz, 16, 12, sy, sy + 12, "school");
  })();

  /* ══════════════════════════════════════════════════════════
   *  10 · سوق غرداية — M'zab marketplace, domes, date palms
   * ══════════════════════════════════════════════════════════ */
  (function buildGhardaia() {
    const gx = -116, gz = -263, y = gy(gx, gz);
    const G = new THREE.Group(); G.position.set(gx, y, gz); G.rotation.y = 0.25; group.add(G);
    // market hall: arcade with 5 pointed arches + central pyramid-roofed tower
    mesh(new THREE.BoxGeometry(20, 6, 10), new THREE.MeshStandardMaterial({ color: 0xf1e7dc, roughness: 0.9 }), 0, 3, 0, G);
    for (let i = 0; i < 5; i++) {
      const x = -8 + i * 4;
      mesh(new THREE.BoxGeometry(2.8, 4.4, 0.5), new THREE.MeshStandardMaterial({ color: 0x8a3a20, roughness: 0.8 }), x, 2.2, 5.05, G);
      mesh(new THREE.ConeGeometry(1.7, 2.2, 4), zelligeMat, x, 5.7, 5.05, G).rotation.y = Math.PI / 4;
    }
    mesh(new THREE.BoxGeometry(20.8, 0.5, 10.8), concreteMat, 0, 6.2, 0, G);
    // three white domes + minaret tower
    for (const [dx, dz] of [[-5, 0], [0, 0], [5, 0]]) {
      mesh(new THREE.CylinderGeometry(2.2, 2.4, 2.0, 20), new THREE.MeshStandardMaterial({ color: 0xf1e7dc, roughness: 0.9 }), dx, 7.5, dz, G);
      mesh(new THREE.SphereGeometry(2.2, 20, 12, 0, TAU, 0, Math.PI / 2), new THREE.MeshStandardMaterial({ color: 0xf5efe6, roughness: 0.85 }), dx, 8.5, dz, G).scale.set(1, 1.05, 1);
      mesh(new THREE.ConeGeometry(0.28, 0.9, 8), concreteMat, dx, 10.95, dz, G);
    }
    const tower = new THREE.Group(); tower.position.set(11.5, 0, -1); G.add(tower);
    mesh(new THREE.BoxGeometry(3.6, 17, 3.6), new THREE.MeshStandardMaterial({ color: 0xf1e7dc, roughness: 0.9 }), 0, 8.5, 0, tower);
    mesh(new THREE.BoxGeometry(4.3, 0.4, 4.3), concreteMat, 0, 12.2, 0, tower);
    mesh(new THREE.BoxGeometry(4.1, 0.4, 4.1), concreteMat, 0, 16.6, 0, tower);
    for (let f = 0; f < 4; f++) {
      const a = (f * Math.PI) / 2;
      const w = mesh(new THREE.CircleGeometry(0.5, 12, 0, Math.PI), darkMetal, Math.sin(a) * 1.83, 14.2, Math.cos(a) * 1.83, tower);
      w.rotation.y = a;
    }
    mesh(new THREE.ConeGeometry(2.4, 2.6, 4), new THREE.MeshStandardMaterial({ color: 0xf5efe6, roughness: 0.85 }), 0, 18.1, 0, tower).rotation.y = Math.PI / 4;
    addBox(gx, gz, 21, 11, y, y + 12, "market");
    // date-palm oasis ring (dense) — palms are placed by env, add a small zellige sit area
    mesh(new THREE.CylinderGeometry(9, 9, 0.25, 24), zelligeMat, 0, 0.14, 15, G).receiveShadow = true;
    addCyl(gx, gz + 15 * Math.cos(0.25), 4, y, y + 2, "plaza");
  })();

  /* ══════════════════════════════════════════════════════════
   *  11 · خيم الطوارق — Tuareg camp in Tamanrasset
   * ══════════════════════════════════════════════════════════ */
  (function buildTam() {
    const cx = 305, cz = 45;
    const carpetTex = TEX.carpet();
    const tentGeo = makeTentGeometry();
    const tentCols = [0x2c3f8f, 0x6a2f7a, 0xd9c9a8, 0x1f2e6e, 0xb04a2a];
    const positions = [[0, 0], [13, 6], [-12, 8], [7, -12], [-9, -10], [19, -5]];
    const light = new THREE.PointLight(0xff8a3a, 18, 26, 1.8); light.position.set(cx, gy(cx, cz) + 2.2, cz); group.add(light);
    flames.push({ light, isFire: true });
    positions.forEach(([ox, oz], i) => {
      const px = cx + ox, pz = cz + oz, y = gy(px, pz);
      const mat = new THREE.MeshStandardMaterial({ color: tentCols[i % tentCols.length], roughness: 0.9, side: THREE.DoubleSide });
      const t = mesh(tentGeo, mat, px, y, pz);
      t.rotation.y = hash2(i, 3, 7) * TAU;
      t.scale.setScalar(0.9 + hash2(i, 4, 7) * 0.4);
      // rug at entrance
      const rug = mesh(new THREE.PlaneGeometry(3.2, 2.2).rotateX(-Math.PI / 2), new THREE.MeshStandardMaterial({ map: carpetTex.map, roughness: 0.95 }), px + 2.2, y + 0.1, pz + 1.8);
      rug.castShadow = false;
      colliders.add(px, pz, 4.4, 4.4, y, y + 4, "tent");
    });
    // campfire: stone ring + wood + flames
    const fy = gy(cx + 1, cz + 1);
    for (let i = 0; i < 9; i++) {
      const a = (i / 9) * TAU;
      mesh(new THREE.DodecahedronGeometry(0.32, 0), new THREE.MeshStandardMaterial({ color: 0x8f8676, roughness: 0.95, flatShading: true }), cx + 1 + Math.cos(a) * 1.15, fy + 0.2, cz + 1 + Math.sin(a) * 1.15);
    }
    mesh(new THREE.CylinderGeometry(0.12, 0.14, 1.5, 6).rotateZ(1.2), new THREE.MeshStandardMaterial({ color: 0x4a3320, roughness: 0.95 }), cx + 1, fy + 0.28, cz + 1);
    mesh(new THREE.CylinderGeometry(0.12, 0.14, 1.5, 6).rotateZ(-1.1), new THREE.MeshStandardMaterial({ color: 0x3f2b1a, roughness: 0.95 }), cx + 1, fy + 0.28, cz + 0.9);
    const fire = makeFlameRig(new THREE.Vector3(cx + 1, fy + 0.85, cz + 1), 1.7);
    group.add(fire.group); flames.push(fire);
    // tea pots / crates
    for (let i = 0; i < 5; i++) {
      const px = cx + 1 + Math.cos(i * 1.9) * 2.4, pz = cz + 1 + Math.sin(i * 1.9) * 2.4;
      mesh(new THREE.CylinderGeometry(0.22, 0.26, 0.42, 10), bronzeMat, px, gy(px, pz) + 0.3, pz);
    }
  })();

  /* ══════════════════════════════════════════════════════════
   *  12 · كورنيش عنابة — Annaba corniche pavilion + lighthouse
   * ══════════════════════════════════════════════════════════ */
  (function buildAnnaba() {
    const cx = 95, cz = 322, y = gy(cx, cz);
    const A = new THREE.Group(); A.position.set(cx, y, cz); group.add(A);
    // bandstand pavilion (white + green dome)
    const P = new THREE.Group(); P.position.set(0, 0, 0); A.add(P);
    mesh(new THREE.CylinderGeometry(5.2, 5.6, 0.7, 24), marbleMat, 0, 0.35, 0, P);
    for (let i = 0; i < 8; i++) {
      const a = (i / 8) * TAU;
      mesh(new THREE.CylinderGeometry(0.16, 0.2, 3.6, 8), whitePlaster, Math.cos(a) * 4.4, 2.5, Math.sin(a) * 4.4, P);
    }
    mesh(new THREE.CylinderGeometry(5.0, 5.3, 0.5, 24), whitePlaster, 0, 4.5, 0, P);
    mesh(new THREE.SphereGeometry(4.6, 24, 12, 0, TAU, 0, Math.PI / 2), greenTileMat, 0, 4.6, 0, P).scale.set(1, 0.7, 1);
    mesh(new THREE.CylinderGeometry(0.08, 0.12, 2.4, 8), goldMat, 0, 8.2, 0, P);
    addCyl(cx, cz, 5.4, y, y + 8, "pavilion");
    // white-and-blue lighthouse toward the bay (east)
    const lx = 60, lz = 16;
    const py = gy(cx + lx, cz + lz);
    const L = new THREE.Group(); L.position.set(lx, 0, lz); A.add(L);
    const lhMat = new THREE.MeshStandardMaterial({ color: 0xf7f4ee, roughness: 0.8 });
    const bandMat = new THREE.MeshStandardMaterial({ color: 0x2f6db0, roughness: 0.7 });
    for (let i = 0; i < 6; i++) {
      const r0 = 2.4 - i * 0.28, r1 = 2.4 - (i + 1) * 0.28;
      mesh(new THREE.CylinderGeometry(r1, r0, 2.6, 18), i % 2 ? bandMat : lhMat, 0, 1.3 + i * 2.6, 0, L);
    }
    mesh(new THREE.CylinderGeometry(1.9, 2.0, 0.35, 18), darkMetal, 0, 15.8, 0, L);
    mesh(new THREE.CylinderGeometry(0.9, 0.9, 1.7, 12), new THREE.MeshStandardMaterial({ color: 0xdff3ff, emissive: 0xfff0b0, emissiveIntensity: 0.8, roughness: 0.2 }), 0, 16.9, 0, L);
    mesh(new THREE.ConeGeometry(1.3, 1.5, 14), bandMat, 0, 18.5, 0, L);
    addCyl(cx + lx, cz + lz, 2.6, py, py + 19, "lighthouse");
    const beam = new THREE.SpotLight(0xfff1c4, 0, 90, 0.32, 0.5, 1.2);
    beam.position.set(cx + lx, py + 16.9, cz + lz);
    beam.target.position.set(cx + lx + 40, py + 8, cz + lz + 30);
    A.add(beam, beam.target);
    blinkers.push({ lighthouseBeam: beam, lighthousePivot: new THREE.Vector3(cx + lx, py + 16.9, cz + lz), angle: 0 });
  })();

  /* ══════════════════════════════════════════════════════════
   *  13 · ميناء بجاية — Bejaia port (at the bay shore): cranes, containers, boat
   * ══════════════════════════════════════════════════════════ */
  (function buildBejaia() {
    const cx = 205, cz = 300;
    const y = gy(cx, cz);
    const B = new THREE.Group(); B.position.set(cx, y, cz); B.rotation.y = -0.5; group.add(B);
    // quay slab
    const quay = mesh(new THREE.BoxGeometry(30, 1.2, 20), concretePlain, 0, 0.4, 0, B);
    quay.receiveShadow = true;
    // container stacks
    const cols = [0xb23a2a, 0x1d5fa0, 0x0a6b3d, 0xd9a441, 0xcf5a1e, 0x6a4f9a, 0xe8e2d4];
    for (let i = 0; i < 18; i++) {
      const gx2 = -10 + (i % 6) * 3.7, gz2 = -6 + Math.floor(i / 6) * 3.1;
      const stack = 1 + (i % 3);
      for (let s = 0; s < stack; s++) {
        mesh(new THREE.BoxGeometry(3.4, 2.5, 2.6), new THREE.MeshStandardMaterial({ color: cols[(i + s * 2) % cols.length], roughness: 0.7, metalness: 0.25 }), gx2, 1.6 + s * 2.55, gz2, B);
      }
      addBox(cx + gx2 * Math.cos(-0.5) - gz2 * Math.sin(-0.5), cz + gx2 * Math.sin(-0.5) + gz2 * Math.cos(-0.5), 3.6, 2.8, y, y + 8, "container");
    }
    // two gantry cranes
    for (const ox of [-7, 7]) {
      const C = new THREE.Group(); C.position.set(ox, 0, 7.4); B.add(C);
      const cm = new THREE.MeshStandardMaterial({ color: 0xe0b021, roughness: 0.5, metalness: 0.5 });
      for (const [lx, lz] of [[-2.4, -2.2], [2.4, -2.2], [-2.4, 2.2], [2.4, 2.2]]) mesh(new THREE.BoxGeometry(0.5, 15, 0.5), cm, lx, 7.5, lz, C);
      mesh(new THREE.BoxGeometry(6.2, 0.8, 5.6), cm, 0, 15.2, 0, C);
      // boom (jib) angled up over the water
      const jib = mesh(new THREE.BoxGeometry(17, 0.6, 1.0), cm, 2, 17.4, 0, C); jib.rotation.z = 0.32;
      mesh(new THREE.BoxGeometry(0.15, 7, 0.15), darkMetal, 5.5, 12.6, 0, C);
      mesh(new THREE.BoxGeometry(1.6, 0.5, 1.6), new THREE.MeshStandardMaterial({ color: 0xb23a2a, roughness: 0.6 }), 5.5, 9.1, 0, C);
      mesh(new THREE.BoxGeometry(0.7, 2.2, 0.9), new THREE.MeshStandardMaterial({ color: 0x27364a, roughness: 0.3, metalness: 0.6 }), -1.6, 16.4, 1.4, C);
      addBox(cx + ox * Math.cos(-0.5) + 7.4 * Math.sin(-0.5) * -1, cz + ox * Math.sin(-0.5) + 7.4 * Math.cos(-0.5), 5.6, 5.2, y, y + 16, "crane");
    }
    // warehouse
    mesh(new THREE.BoxGeometry(12, 6, 8), new THREE.MeshStandardMaterial({ color: 0xd9d3c4, roughness: 0.85 }), -1, 3, -10, B);
    mesh(new THREE.BoxGeometry(12.6, 0.5, 8.6), new THREE.MeshStandardMaterial({ color: 0x1d5fa0, roughness: 0.6 }), -1, 6.2, -10, B);
    addBox(cx - 10 * Math.cos(-0.5), cz - 10 * Math.sin(-0.5), 13, 9, y, y + 7, "warehouse");

    // a small fishing boat floating on the bay
    const boat = new THREE.Group();
    const bx = cx + 40, bz = cz + 32;
    const hullMat = new THREE.MeshStandardMaterial({ color: 0x1d5fa0, roughness: 0.5 });
    const hull = mesh(new THREE.CapsuleGeometry(1.15, 4.6, 6, 12), hullMat, 0, 0.15, 0, boat);
    hull.rotation.x = Math.PI / 2; hull.scale.set(1.1, 1, 0.62);
    mesh(new THREE.BoxGeometry(1.6, 1.15, 2.1), new THREE.MeshStandardMaterial({ color: 0xf4efe4, roughness: 0.6 }), 0, 1.05, 0.4, boat);
    mesh(new THREE.BoxGeometry(1.7, 0.14, 3.4), new THREE.MeshStandardMaterial({ color: 0xc9a273, roughness: 0.8 }), 0, 0.78, -1.2, boat);
    mesh(new THREE.CylinderGeometry(0.05, 0.07, 4.2, 6), darkMetal, 0, 2.5, -0.6, boat);
    const bflag = makeFlagMesh(1.5, 1.0); bflag.position.set(0.0, 4.4, -0.6); boat.add(bflag); flags.push(bflag);
    boat.position.set(bx, Math.max(terrain.waterY + 0.25, gy(bx, bz) + 0.3), bz);
    boat.rotation.y = 0.8;
    group.add(boat);
    blinkers.push({ boat, baseY: boat.position.y, phase: 1.2 });

    // harbor office with flag
    mesh(new THREE.BoxGeometry(5, 7, 5), whitePlaster, cx - 12, y + 3.5, cz - 26);
    const hf = makeFlagMesh(2.6, 1.7); hf.position.set(cx - 12 + 1.3, y + 9.6, cz - 26); group.add(hf); flags.push(hf);
    mesh(new THREE.CylinderGeometry(0.05, 0.08, 6.4, 6), darkMetal, cx - 12, y + 6.6, cz - 26);
  })();

  /* ══════════════════════════════════════════════════════════
   *  14 · قرية القبائل — Kabyle village in Tizi Ouzou
   * ══════════════════════════════════════════════════════════ */
  (function buildKabyle() {
    const cx = -345, cz = -20;
    const stoneMat = new THREE.MeshStandardMaterial({ color: 0xcfc6b4, roughness: 0.95, normalMap: TEX.rock().bump, normalScale: new THREE.Vector2(0.7, 0.7) });
    const roofMat = new THREE.MeshStandardMaterial({ map: TEX.roofTile().map, roughness: 0.88, color: 0xd9c7b8 });
    const r = mulberry32(909);
    for (let i = 0; i < 11; i++) {
      const a = (i / 11) * TAU + 0.2;
      const rr = 10 + (i % 3) * 3.6;
      const px = cx + Math.cos(a) * rr, pz = cz + Math.sin(a) * rr;
      const py = gy(px, pz);
      if (!colliders.isFree(px, pz, 2.8)) continue;
      const H = new THREE.Group(); H.position.set(px, py, pz); H.rotation.y = -a + Math.PI / 2; group.add(H);
      const w = 5 + r() * 2.4, d = 4.6 + r() * 1.8, h = 3.2 + r() * 1.2;
      mesh(new THREE.BoxGeometry(w, h, d), stoneMat, 0, h / 2, 0, H);
      const rf = mesh(buildRoofPrism(w + 0.6, 1.9, d + 0.6), roofMat, 0, h, 0, H);
      // blue door + small window
      mesh(new THREE.BoxGeometry(1.0, 1.9, 0.12), new THREE.MeshStandardMaterial({ color: 0x2f6db0, roughness: 0.6 }), -0.6, 0.95, d / 2 + 0.04, H);
      mesh(new THREE.BoxGeometry(0.8, 0.8, 0.1), darkMetal, 1.1, 2.0, d / 2 + 0.04, H);
      colliders.add(px, pz, w + 0.4, d + 0.4, py, py + h + 2, "house");
    }
    // marabout (kouba): white cube + dome
    const kx = cx, kz = cz;
    const K = new THREE.Group(); K.position.set(kx, gy(kx, kz), kz); group.add(K);
    mesh(new THREE.BoxGeometry(5, 4, 5), whitePlaster, 0, 2, 0, K);
    mesh(new THREE.SphereGeometry(2.45, 20, 12, 0, TAU, 0, Math.PI / 2), whitePlaster, 0, 4.2, 0, K);
    mesh(new THREE.CylinderGeometry(0.05, 0.09, 1.6, 6), goldMat, 0, 7.2, 0, K);
    addBox(kx, kz, 5.4, 5.4, gy(kx, kz), gy(kx, kz) + 6.5, "kouba");
  })();

  /* ══════════════════════════════════════════════════════════
   *  update
   * ══════════════════════════════════════════════════════════ */
  let tAcc = 0;
  function update(dt, t, nightF, camera) {
    tAcc = t;
    // flags
    for (const f of flags) {
      const pos = f.geometry.attributes.position, base = f.userData.base;
      const w = f.userData.w || 3.8;
      for (let i = 0; i < pos.count; i++) {
        const bx = base[i * 3], by = base[i * 3 + 1];
        const k = bx / w;
        pos.setZ(i, Math.sin(bx * 2.3 - t * 5.0) * 0.3 * k + Math.sin(by * 2.2 + t * 3.4) * 0.09 * k);
        pos.setY(i, by - k * k * 0.2);
      }
      pos.needsUpdate = true;
      f.geometry.computeVertexNormals();
    }
    // flames
    for (const fl of flames) {
      if (fl.isFire) { if (fl.light) fl.light.intensity = (14 + Math.sin(t * 9.1) * 3 + Math.sin(t * 23.7) * 1.6) * (0.55 + nightF * 0.9); continue; }
      fl.group.visible = true;
      const s = fl.baseScale * (0.92 + 0.12 * Math.sin(t * 12.3) + 0.07 * Math.sin(t * 29.1 + 1.3));
      fl.sprites.forEach((sp, i) => {
        const ph = (t * (0.75 + i * 0.18) + i * 0.37) % 1;
        sp.position.y = fl.basePos.y + ph * 2.6 * fl.baseScale * 0.55;
        sp.scale.setScalar(s * (1.45 - ph * 0.9) * (i === 0 ? 1.15 : 0.8));
        sp.material.opacity = clamp((1 - ph) * 1.15, 0, 1) * (0.85 + 0.15 * nightF);
      });
      if (fl.light) fl.light.intensity = (40 + Math.sin(t * 11.3) * 9 + Math.sin(t * 27.7) * 5) * (0.6 + nightF * 0.8);
    }
    // fountains
    for (const f of fountains) f.update(dt, t);
    // blinkers
    for (const b of blinkers) {
      if (b.mesh) { const on = (Math.sin(t * 2.4 + b.phase) + 1) * 0.5 > 0.55; b.mesh.material.color.setRGB(on ? 1 : 0.25, on ? 0.2 : 0.05, on ? 0.16 : 0.04); }
      if (b.lighthouseBeam) {
        b.angle += dt * 0.7;
        const r = 46;
        b.lighthouseBeam.target.position.set(b.lighthousePivot.x + Math.cos(b.angle) * r, b.lighthousePivot.y + 6, b.lighthousePivot.z + Math.sin(b.angle) * r);
        b.lighthouseBeam.target.updateMatrixWorld();
        b.lighthouseBeam.intensity = nightF * 180;
      }
      if (b.boat) { b.boat.position.y = b.baseY + Math.sin(t * 0.9 + b.phase) * 0.16; b.boat.rotation.z = Math.sin(t * 0.7 + b.phase) * 0.04; }
    }
  }

  return { group, update };
}

/* ───────────────────────── builders ───────────────────────── */

/** Maqam frond spine: starts at radius R0 from the axis and leans inward, meeting at the apex (H) */
function frondSpine(t, H, R0) {
  const y = H * Math.pow(t, 0.96);
  const x = R0 * Math.pow(1 - t, 1.35) + Math.sin(Math.PI * t) * 2.1 + 0.12; // outward belly, then curving in to the apex
  return { x, y };
}
/** width profile: slender neck at the base, widest ~30 %, tapering to the tip */
function frondWidth(t, W0) {
  const rise = 0.45 + 0.62 * Math.min(1, t * 3.4);
  const fall = Math.pow(Math.max(0, 1 - t), 0.72);
  return Math.max(0.06, W0 * rise * fall);
}
/** frame along the frond spine: centre, outward normal, side (width) axis, thickness */
function frondFrame(t, H, R0) {
  const p = frondSpine(t, H, R0);
  const e = 0.004;
  const p2 = frondSpine(Math.min(1, t + e), H, R0);
  const dx = p2.x - p.x, dy = p2.y - p.y;
  const l = Math.hypot(dx, dy) || 1;
  const tx = dx / l, ty = dy / l;
  const nx = ty, ny = -tx;                      // normal pointing radially outward
  const center = new THREE.Vector3(p.x, p.y + 2.0, 0);
  const normal = new THREE.Vector3(nx, ny, 0);
  const side = new THREE.Vector3(0, 0, 1);
  const thick = 1.9 * Math.pow(Math.max(0, 1 - t), 0.5) + 0.06;
  return { center, normal, side, thick, tangent: new THREE.Vector3(tx, ty, 0) };
}

/** one palm frond of the Maqam: a tall curved blade */
function buildFrondGeometry(H, R0, W, T, steps = 30, radial = 12) {
  const pos = [], uv = [], idx = [];
  const rings = [];
  for (let i = 0; i <= steps; i++) {
    const t = i / steps;
    const f = frondFrame(t, H, R0);
    const w = frondWidth(t, W);
    const th = T * Math.pow(Math.max(0, 1 - t), 0.5) + 0.06;
    rings.push({ f, w: Math.max(w, 0.04), th: Math.max(th, 0.04) });
  }
  for (let i = 0; i <= steps; i++) {
    const { f, w, th } = rings[i];
    for (let j = 0; j <= radial; j++) {
      const a = (j / radial) * TAU;
      const cw = Math.cos(a) * w * 0.5, sw = Math.sin(a) * th * 0.5;
      _v.copy(f.center).addScaledVector(f.side, cw).addScaledVector(f.normal, sw);
      pos.push(_v.x, _v.y, _v.z);
      uv.push((j / radial) * 2, (i / steps) * 6);
    }
  }
  for (let i = 0; i < steps; i++) {
    for (let j = 0; j < radial; j++) {
      const a = i * (radial + 1) + j, b = a + 1, c = a + radial + 1, d = c + 1;
      idx.push(a, c, b, b, c, d);
    }
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.Float32BufferAttribute(pos, 3));
  g.setAttribute("uv", new THREE.Float32BufferAttribute(uv, 2));
  g.setIndex(idx);
  g.computeVertexNormals();
  return g;
}

/** the gold relief band that hugs the outer face of a frond between t0 and t1 */
function buildBandGeometry(H, R0, W, T, t0, t1, lift) {
  const steps = 14, radial = 6;
  const pos = [], uv = [], idx = [];
  for (let i = 0; i <= steps; i++) {
    const t = lerp(t0, t1, i / steps);
    const f = frondFrame(t, H, R0);
    const w = frondWidth(t, W) * 0.56;
    const th = (T * Math.pow(Math.max(0, 1 - t), 0.5) + 0.06) * 0.5 + lift * 0.02;
    for (let j = 0; j <= radial; j++) {
      const a = -0.78 + (j / radial) * 1.56;
      const cw = Math.cos(a) * w, sw = Math.sin(a) * (th + lift * 0.3);
      _v.copy(f.center).addScaledVector(f.side, cw).addScaledVector(f.normal, sw);
      pos.push(_v.x, _v.y, _v.z);
      uv.push(j / radial, i / steps);
    }
  }
  for (let i = 0; i < steps; i++) for (let j = 0; j < radial; j++) {
    const a = i * (radial + 1) + j, b = a + 1, c = a + radial + 1, d = c + 1;
    idx.push(a, c, b, b, c, d);
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.Float32BufferAttribute(pos, 3));
  g.setAttribute("uv", new THREE.Float32BufferAttribute(uv, 2));
  g.setIndex(idx);
  g.computeVertexNormals();
  return g;
}

function makeCalligraphyBandMaterial() {
  const W = 512, H = 128;
  const { c, ctx } = canvas2d(W, H);
  // gold gradient base
  const g = ctx.createLinearGradient(0, 0, 0, H);
  g.addColorStop(0, "#b8862b"); g.addColorStop(0.3, "#f4d06a"); g.addColorStop(0.55, "#d9a93c"); g.addColorStop(1, "#9a6f1f");
  ctx.fillStyle = g; ctx.fillRect(0, 0, W, H);
  // frame lines
  ctx.strokeStyle = "#6b4a12"; ctx.lineWidth = 5; ctx.strokeRect(3, 3, W - 6, H - 6);
  // kufic-like strokes
  ctx.strokeStyle = "#3d2a08"; ctx.lineCap = "square"; ctx.lineJoin = "round";
  const r = mulberry32(1962);
  let x = 26;
  while (x < W - 30) {
    const kind = r();
    ctx.lineWidth = 9 + r() * 4;
    ctx.beginPath();
    if (kind < 0.35) { ctx.moveTo(x, 96); ctx.lineTo(x, 34); ctx.lineTo(x + 16, 34); ctx.lineTo(x + 16, 96); x += 30; ctx.lineTo(x, 96); }
    else if (kind < 0.7) { ctx.moveTo(x, 70); ctx.lineTo(x + 22, 70); ctx.lineTo(x + 22, 40); ctx.lineTo(x + 40, 40); ctx.lineTo(x + 40, 92); x += 52; ctx.lineTo(x, 92); }
    else { ctx.moveTo(x, 96); ctx.quadraticCurveTo(x + 4, 44, x + 34, 54); ctx.quadraticCurveTo(x + 52, 62, x + 46, 96); x += 62; ctx.lineTo(x, 96); }
    ctx.stroke();
    // diacritic dot
    if (r() < 0.5) { ctx.fillStyle = "#3d2a08"; ctx.beginPath(); ctx.arc(x - 14, 30 + r() * 10, 4, 0, TAU); ctx.fill(); }
    x += 4;
  }
  const map = makeTexture(c, { aniso: 8 });
  map.wrapS = map.wrapT = THREE.ClampToEdgeWrapping;
  return new THREE.MeshStandardMaterial({ map, metalness: 0.75, roughness: 0.32, emissive: 0x2a1c02, emissiveIntensity: 0.4 });
}

function makeFlameRig(pos, scale = 2) {
  const grp = new THREE.Group();
  const tex = TEX.flameSprite().map;
  const sprites = [];
  for (let i = 0; i < 3; i++) {
    const m = new THREE.SpriteMaterial({ map: tex, transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, opacity: 0.9 });
    const s = new THREE.Sprite(m);
    s.position.copy(pos);
    s.scale.setScalar(scale * (i === 0 ? 1.15 : 0.8));
    grp.add(s); sprites.push(s);
  }
  return { group: grp, sprites, basePos: pos.clone(), baseScale: scale, light: null };
}

function makeFountain(radius, height, count) {
  const grp = new THREE.Group();
  // glossy water disc
  const disc = new THREE.Mesh(new THREE.CircleGeometry(radius * 0.96, 40).rotateX(-Math.PI / 2), new THREE.MeshStandardMaterial({ color: 0x1e6f8f, roughness: 0.08, metalness: 0.55, transparent: true, opacity: 0.9 }));
  disc.position.y = 0.02; grp.add(disc);
  // thin arc jets: 8 streams of small drops
  const jets = 8, perJet = Math.max(8, Math.floor(count / jets));
  const total = jets * perJet;
  const pos = new Float32Array(total * 3);
  const geo = new THREE.BufferGeometry();
  geo.setAttribute("position", new THREE.BufferAttribute(pos, 3));
  const mat = new THREE.PointsMaterial({ map: TEX.smokeSprite().map, size: 0.22, transparent: true, depthWrite: false, opacity: 0.85, color: 0xe6f7ff, blending: THREE.AdditiveBlending, sizeAttenuation: true });
  const points = new THREE.Points(geo, mat); points.frustumCulled = false; grp.add(points);
  points.add(disc); disc.position.set(0, 0.02, 0);
  const parts = [];
  let k = 0;
  for (let j = 0; j < jets; j++) for (let i = 0; i < perJet; i++) {
    parts.push({ a: (j / jets) * Math.PI * 2, speed: 1.15 + (i % 3) * 0.12, ph: i / perJet + Math.random() * 0.06, reach: radius * (0.5 + (i % 4) * 0.12) });
    k++;
  }
  return {
    points: grp,
    update(dt, time) {
      const p = geo.attributes.position;
      for (let i = 0; i < parts.length; i++) {
        const q = parts[i];
        const cyc = (time * q.speed * 0.55 + q.ph) % 1;
        const hMax = height;
        const y = 4 * cyc * (1 - cyc) * hMax;   // ballistic arc
        const rr = (radius * 0.12) + (q.reach - radius * 0.12) * cyc;
        const ang = q.a + Math.sin(time * 0.4 + i) * 0.05;
        p.setXYZ(i, Math.cos(ang) * rr, 0.06 + y, Math.sin(ang) * rr);
      }
      p.needsUpdate = true;
    },
  };
}

function makeFlagMesh(w, h) {
  const fg = new THREE.PlaneGeometry(w, h, 12, 7);
  fg.translate(w / 2, 0, 0);
  const tex = TEX.flagDZ().map;
  const mat = new THREE.MeshStandardMaterial({ map: tex, side: THREE.DoubleSide, roughness: 0.75 });
  const mesh = new THREE.Mesh(fg, mat);
  mesh.castShadow = true;
  mesh.userData.base = fg.attributes.position.array.slice();
  mesh.userData.w = w;
  return mesh;
}

function makeGreenTileTexture() {
  const S = 256; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#0c6b3c"; ctx.fillRect(0, 0, S, S);
  const n = 8, cell = S / n;
  const r = mulberry32(77);
  for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) {
    const sh = 0.82 + r() * 0.36;
    const g = ctx.createLinearGradient(i * cell, j * cell, (i + 1) * cell, (j + 1) * cell);
    g.addColorStop(0, `rgb(${Math.floor(20 * sh)},${Math.floor(150 * sh)},${Math.floor(86 * sh)})`);
    g.addColorStop(0.5, `rgb(${Math.floor(12 * sh)},${Math.floor(118 * sh)},${Math.floor(66 * sh)})`);
    g.addColorStop(1, `rgb(${Math.floor(8 * sh)},${Math.floor(84 * sh)},${Math.floor(48 * sh)})`);
    ctx.fillStyle = g; ctx.fillRect(i * cell + 1, j * cell + 1, cell - 2, cell - 2);
    ctx.fillStyle = "rgba(255,255,255,.16)"; ctx.fillRect(i * cell + 2, j * cell + 2, cell - 4, 3);
  }
  ctx.strokeStyle = "rgba(0,40,20,.6)"; ctx.lineWidth = 2;
  for (let i = 0; i <= n; i++) { ctx.beginPath(); ctx.moveTo(i * cell, 0); ctx.lineTo(i * cell, S); ctx.stroke(); ctx.beginPath(); ctx.moveTo(0, i * cell); ctx.lineTo(S, i * cell); ctx.stroke(); }
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.wrapS = t.wrapT = THREE.RepeatWrapping; t.anisotropy = 8; return t;
}

function makeTextPanel(ar, fr, bg, W = 512, H = 140) {
  const { c, ctx } = canvas2d(W, H);
  ctx.fillStyle = "#" + bg.toString(16).padStart(6, "0"); ctx.fillRect(0, 0, W, H);
  ctx.strokeStyle = "#f0b429"; ctx.lineWidth = 6; ctx.strokeRect(5, 5, W - 10, H - 10);
  ctx.fillStyle = "#fff"; ctx.textAlign = "center"; ctx.textBaseline = "middle";
  ctx.font = `700 ${Math.floor(H * 0.4)}px PlexAr, Tahoma, sans-serif`;
  ctx.fillText(ar, W / 2, H * 0.4);
  ctx.font = `700 ${Math.floor(H * 0.18)}px PlexLatin, Arial, sans-serif`;
  ctx.fillText(fr, W / 2, H * 0.78);
  const tex = new THREE.CanvasTexture(c); tex.colorSpace = THREE.SRGBColorSpace;
  return new THREE.MeshStandardMaterial({ map: tex, roughness: 0.55, emissive: 0x1a0a0a, emissiveIntensity: 0.3 });
}

function buildRoofPrism(w, h, d) {
  const pos = [
    -0.5, 0, 0.5, 0.5, 0, 0.5, 0.5, 1, 0, -0.5, 1, 0,
    0.5, 0, -0.5, -0.5, 0, -0.5, -0.5, 1, 0, 0.5, 1, 0,
    -0.5, 0, -0.5, -0.5, 0, 0.5, -0.5, 1, 0,
    0.5, 0, 0.5, 0.5, 0, -0.5, 0.5, 1, 0,
  ];
  const uv = [0, 0, 3, 0, 3, 1.5, 0, 1.5, 0, 0, 3, 0, 3, 1.5, 0, 1.5, 0, 0, 1, 0, 0.5, 1, 0, 0, 1, 0, 0.5, 1];
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.Float32BufferAttribute(pos, 3));
  g.setAttribute("uv", new THREE.Float32BufferAttribute(uv, 2));
  g.setIndex([0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7, 8, 9, 10, 11, 12, 13]);
  g.computeVertexNormals();
  g.scale(w, h, d);
  return g;
}

/** Tuareg tent: low pyramid with a slight sag and a front opening */
function makeTentGeometry() {
  const g = new THREE.ConeGeometry(3.4, 2.4, 4, 3, true);
  const p = g.attributes.position;
  for (let i = 0; i < p.count; i++) {
    const y = p.getY(i);
    const k = 1 + (y < 0 ? 0.12 * Math.sin(Math.atan2(p.getZ(i), p.getX(i)) * 4) : 0);
    p.setX(i, p.getX(i) * k);
    p.setZ(i, p.getZ(i) * k * 0.82);
  }
  g.translate(0, 1.2, 0);
  g.computeVertexNormals();
  return g;
}
