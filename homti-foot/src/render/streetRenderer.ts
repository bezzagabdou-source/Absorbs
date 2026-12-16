import * as THREE from 'three';
import type { GoalMarkerStyle, MapDefinition, QualityTier } from '../core/types.ts';
import { TIER_PRESETS } from '../core/constants.ts';
import { SeededRng } from '../core/math.ts';
import {
  createCurbTexture,
  createFacadeTextures,
  createGroundTextures,
  createLaundryTexture,
  createRadialGlowTexture,
} from './textureAtlas.ts';
import { createSkyDome, type SkyHandle } from './skyShader.ts';
import { buildVehicleMesh, type VehicleMeshHandle } from './vehicleFactory.ts';

export interface StreetSceneHandle {
  group: THREE.Group;
  trafficSlot: THREE.Group;
  update: (time: number, dt: number) => void;
  setGoalStyle: (style: GoalMarkerStyle) => void;
  setTrafficVisible: (visible: boolean, x: number, z: number, dir: 1 | -1, wheelAngle: number) => void;
  dispose: () => void;
}

function addWindShader(
  mat: THREE.MeshStandardMaterial,
  timeUniform: { value: number },
  amp = 0.08,
  pinTop = false
): void {
  mat.onBeforeCompile = (shader) => {
    shader.uniforms.uWindTime = timeUniform;
    shader.uniforms.uWindAmp = { value: amp };
    shader.vertexShader = `uniform float uWindTime;\nuniform float uWindAmp;\n` + shader.vertexShader;
    const weightExpr = pinTop ? 'clamp(0.58 - position.y, 0.0, 1.2)' : 'max(0.0, position.y + 0.5)';
    shader.vertexShader = shader.vertexShader.replace(
      '#include <begin_vertex>',
      /* glsl */ `
      #include <begin_vertex>
      float wWeight = ${weightExpr};
      float sway = sin(uWindTime * 1.9 + position.x * 1.7 + position.y * 1.1) * uWindAmp;
      transformed.x += sway * wWeight;
      transformed.z += sway * 0.55 * wWeight;
      `
    );
  };
}

export function buildStreetScene(
  map: MapDefinition,
  tier: QualityTier,
  chalkLines: boolean,
  goalStyle: GoalMarkerStyle
): StreetSceneHandle {
  const preset = TIER_PRESETS[tier];
  const group = new THREE.Group();
  const trafficSlot = new THREE.Group();
  group.add(trafficSlot);

  const disposables: Array<{ dispose: () => void }> = [];
  const vehicleHandles: VehicleMeshHandle[] = [];
  const windTimeUniform = { value: 0 };
  const rng = new SeededRng(map.id.length * 7919 + 16);

  // 1. Sky Dome + Sunset Stars + Sun Disc
  const sky: SkyHandle = createSkyDome(map, tier);
  group.add(sky.group);

  // 2. Lighting Rig (warm sunset key + cool blue dusk hemisphere + 0..2 sodium point lights)
  const hemi = new THREE.HemisphereLight(
    new THREE.Color(map.palette.ambientColor),
    new THREE.Color('#2c2420'),
    map.palette.ambientIntensity
  );
  group.add(hemi);

  const sun = new THREE.DirectionalLight(new THREE.Color(map.palette.keyColor), map.palette.keyIntensity);
  sun.position.set(28, map.timeOfDay === 'afternoon' ? 30 : 12, -10);
  if (preset.shadows) {
    sun.castShadow = true;
    sun.shadow.mapSize.set(preset.shadowSize, preset.shadowSize);
    sun.shadow.camera.near = 2;
    sun.shadow.camera.far = 85;
    sun.shadow.camera.left = -24;
    sun.shadow.camera.right = 24;
    sun.shadow.camera.top = 18;
    sun.shadow.camera.bottom = -18;
    sun.shadow.bias = -0.0005;
  }
  group.add(sun);

  // Rim/fill directional light (no shadows, super cheap!)
  const rim = new THREE.DirectionalLight(new THREE.Color('#6b88c9'), 0.48);
  rim.position.set(-20, 8, 16);
  group.add(rim);

  // 3. Road Surface PBR Plane (asphalt / cobble / concrete / dirt + puddle roughness + chalk lines)
  const groundTex = createGroundTextures(map, preset.textureSize, chalkLines, preset.anisotropy);
  const groundGeo = new THREE.PlaneGeometry(map.streetHalfX * 2 + 8, map.streetHalfZ * 2 + 1.2);
  const groundMat = new THREE.MeshStandardMaterial({
    map: groundTex.map,
    roughnessMap: preset.puddleSheen ? groundTex.roughnessMap : null,
    bumpMap: groundTex.bumpMap,
    bumpScale: 0.035,
    roughness: map.baseSurface === 'dirt' ? 0.94 : 0.72,
    metalness: preset.puddleSheen ? 0.14 : 0.04,
  });
  const ground = new THREE.Mesh(groundGeo, groundMat);
  ground.rotation.x = -Math.PI * 0.5;
  ground.receiveShadow = preset.shadows;
  group.add(ground);
  disposables.push(groundTex.map, groundTex.roughnessMap, groundTex.bumpMap, groundGeo, groundMat);

  // Outer extended horizon terrain skirt so world never shows empty void
  const skirtGeo = new THREE.PlaneGeometry(180, 180);
  const skirtMat = new THREE.MeshStandardMaterial({ color: map.id === 'village' ? '#6d543c' : '#262932', roughness: 0.95 });
  const skirt = new THREE.Mesh(skirtGeo, skirtMat);
  skirt.rotation.x = -Math.PI * 0.5;
  skirt.position.y = -0.08;
  group.add(skirt);
  disposables.push(skirtGeo, skirtMat);

  // 4. Manhole covers & Speed bump (dos d'âne)
  const ironMat = new THREE.MeshStandardMaterial({ color: 0x3b3e45, roughness: 0.58, metalness: 0.65 });
  const mhGeo = new THREE.CylinderGeometry(0.42, 0.44, 0.025, 12);
  const mhPositions = map.id === 'cite' ? [[-4.8, -1.6], [6.8, 1.4]] : [[0, -2.5]];
  for (const [mx, mz] of mhPositions) {
    const mh = new THREE.Mesh(mhGeo, ironMat);
    mh.position.set(mx, 0.012, mz);
    mh.receiveShadow = true;
    group.add(mh);
  }
  disposables.push(ironMat, mhGeo);

  if (map.id === 'cite' || map.id === 'toits_rouges') {
    const bumpGeo = new THREE.BoxGeometry(0.95, 0.075, map.streetHalfZ * 1.9);
    const bumpMat = new THREE.MeshStandardMaterial({ color: 0xd9a72e, roughness: 0.85 });
    const bump = new THREE.Mesh(bumpGeo, bumpMat);
    bump.position.set(-14.6, 0.02, 0);
    group.add(bump);
    // Dark asphalt stripes across dos d'âne
    const sGeo = new THREE.BoxGeometry(0.98, 0.08, 0.72);
    const sMat = new THREE.MeshStandardMaterial({ color: 0x1c1e24, roughness: 0.9 });
    for (let sz = -map.streetHalfZ + 1.2; sz < map.streetHalfZ - 1.0; sz += 1.55) {
      const s = new THREE.Mesh(sGeo, sMat);
      s.position.set(-14.6, 0.022, sz);
      group.add(s);
    }
    disposables.push(bumpGeo, bumpMat, sGeo, sMat);
  }

  // 5. Sidewalks & Yellow/White Curbs (alternating authentic Algerian painted curb!)
  const curbTex = createCurbTexture(map.palette.curbA, map.palette.curbB);
  const curbMat = new THREE.MeshStandardMaterial({ map: curbTex, roughness: 0.82 });
  const sidewalkMat = new THREE.MeshStandardMaterial({ color: map.id === 'village' ? '#8c7252' : '#7b7872', roughness: 0.9 });
  const curbGeo = new THREE.BoxGeometry(map.streetHalfX * 2 + 8, 0.18, 0.28);
  const swGeo = new THREE.BoxGeometry(map.streetHalfX * 2 + 8, 0.17, 3.6);
  for (const side of [-1, 1]) {
    const curb = new THREE.Mesh(curbGeo, curbMat);
    curb.position.set(0, 0.09, side * (map.streetHalfZ + 0.1));
    curb.receiveShadow = true;
    const sw = new THREE.Mesh(swGeo, sidewalkMat);
    sw.position.set(0, 0.085, side * (map.streetHalfZ + 1.98));
    sw.receiveShadow = true;
    group.add(curb, sw);
  }
  disposables.push(curbTex, curbMat, sidewalkMat, curbGeo, swGeo);

  // 6. Architecture per map!
  const tvEmissiveMeshes: THREE.Mesh[] = [];
  if (map.id === 'cite') {
    buildCiteDesBlocsArchitecture(group, map, preset.textureSize, windTimeUniform, tvEmissiveMeshes, disposables, rng);
  } else if (map.id === 'casbah') {
    buildCasbahArchitecture(group, map, disposables, rng);
  } else if (map.id === 'toits_rouges') {
    buildToitsRougesArchitecture(group, map, preset.textureSize, disposables, rng);
  } else if (map.id === 'place') {
    buildPlaceArchitecture(group, map, disposables, rng);
  } else {
    buildVillageArchitecture(group, map, disposables, rng);
  }

  // 7. Orange Sodium Street Lamps (emissive + fake volumetric cones + optional 1-2 real lights)
  const lampGlowTex = createRadialGlowTexture('rgba(255,152,48,0.88)', 'rgba(255,112,20,0.0)');
  const poleMat = new THREE.MeshStandardMaterial({ color: 0x3b4048, metalness: 0.65, roughness: 0.5 });
  const bulbMat = new THREE.MeshBasicMaterial({ color: map.lampsEnabled ? 0xffd280 : 0xa3a3a3 });
  const coneMat = new THREE.MeshBasicMaterial({
    map: lampGlowTex,
    transparent: true,
    opacity: map.lampsEnabled ? 0.34 : 0.0,
    blending: THREE.AdditiveBlending,
    depthWrite: false,
    side: THREE.DoubleSide,
  });
  const poleGeo = new THREE.CylinderGeometry(0.08, 0.11, 6.2, 6);
  const armGeo = new THREE.BoxGeometry(0.08, 0.08, 1.4);
  const globeGeo = new THREE.SphereGeometry(0.24, 8, 8);
  const haloGeo = new THREE.PlaneGeometry(3.2, 3.2);
  const poolGeo = new THREE.PlaneGeometry(6.8, 6.8);

  const lampXs = [-14.0, -4.5, 5.0, 14.2];
  let pointLightsUsed = 0;
  const insectMeshes: THREE.Points[] = [];
  for (let i = 0; i < lampXs.length; i++) {
    const lx = lampXs[i];
    const side = -1; // Iconic line of lamps curving over the block sidewalk!
    const lz = side * (map.streetHalfZ + 0.55);

    const pole = new THREE.Mesh(poleGeo, poleMat);
    pole.position.set(lx, 3.1, lz);
    const arm = new THREE.Mesh(armGeo, poleMat);
    arm.position.set(lx, 6.15, lz - side * 0.65);
    const globe = new THREE.Mesh(globeGeo, bulbMat);
    globe.position.set(lx, 6.02, lz - side * 1.3);
    group.add(pole, arm, globe);

    if (map.lampsEnabled) {
      const halo = new THREE.Mesh(haloGeo, coneMat);
      halo.position.set(lx, 5.95, lz - side * 1.3);
      group.add(halo);

      const lightPool = new THREE.Mesh(poolGeo, coneMat);
      lightPool.rotation.x = -Math.PI * 0.5;
      lightPool.position.set(lx, 0.03, lz - side * 2.2);
      group.add(lightPool);

      // Only 1..2 real dynamic point lights per quality tier
      if (pointLightsUsed < preset.maxPointLights && (i === 1 || i === 2)) {
        const pl = new THREE.PointLight(0xff922e, 18, 16, 1.8);
        pl.position.set(lx, 5.6, lz - side * 1.3);
        group.add(pl);
        pointLightsUsed++;
      }

      // Tiny circling insects around lamps on High tier
      if (preset.insects && i === 1) {
        const bugPos = new Float32Array(18 * 3);
        for (let b = 0; b < 18; b++) {
          bugPos[b * 3] = lx + rng.range(-0.6, 0.6);
          bugPos[b * 3 + 1] = 5.9 + rng.range(-0.35, 0.35);
          bugPos[b * 3 + 2] = lz - side * 1.3 + rng.range(-0.6, 0.6);
        }
        const bGeo = new THREE.BufferGeometry();
        bGeo.setAttribute('position', new THREE.BufferAttribute(bugPos, 3));
        const bMat = new THREE.PointsMaterial({ color: 0xffe8a3, size: 0.07 });
        const bugs = new THREE.Points(bGeo, bMat);
        group.add(bugs);
        insectMeshes.push(bugs);
        disposables.push(bGeo, bMat);
      }
    }
  }
  disposables.push(lampGlowTex, poleMat, bulbMat, coneMat, poleGeo, armGeo, globeGeo, haloGeo, poolGeo);

  // 8. Leafy Mediterranean Trees (yellow-green leaves swaying with vertex wind shader!)
  const trunkMat = new THREE.MeshStandardMaterial({ color: 0x56412f, roughness: 0.94 });
  const leafColor = map.id === 'village' ? 0x6f7f46 : map.id === 'cite' ? 0x89993c : 0x5f8f3e;
  const leafMat = new THREE.MeshStandardMaterial({ color: leafColor, roughness: 0.85 });
  addWindShader(leafMat, windTimeUniform, 0.055);
  const trunkGeo = new THREE.CylinderGeometry(0.16, 0.24, 2.8, 6);
  const crownGeo = new THREE.IcosahedronGeometry(1.45, 1);

  const treeCoords: Array<[number, number, number]> =
    map.id === 'casbah'
      ? [[-16.5, -5.6, 0.9], [16.5, -5.6, 1.0]]
      : map.id === 'place'
      ? [[-18, -8.5, 1.1], [-7, -8.8, 1.2], [7, -8.8, 1.15], [18, -8.4, 1.25]]
      : [[-18.2, -8.1, 1.15], [0.6, -8.0, 1.25], [17.8, -8.2, 1.2]];
  for (const [tx, tz, sc] of treeCoords) {
    const tr = new THREE.Mesh(trunkGeo, trunkMat);
    tr.position.set(tx, 1.4 * sc, tz);
    tr.scale.setScalar(sc);
    const cr = new THREE.Mesh(crownGeo, leafMat);
    cr.position.set(tx, 3.6 * sc, tz);
    cr.scale.set(sc * 1.18, sc * 0.95, sc * 1.08);
    cr.castShadow = preset.shadows;
    const cr2 = new THREE.Mesh(crownGeo, leafMat);
    cr2.position.set(tx + 0.8 * sc, 3.3 * sc, tz + 0.3 * sc);
    cr2.scale.setScalar(sc * 0.72);
    group.add(tr, cr, cr2);
  }
  disposables.push(trunkMat, leafMat, trunkGeo, crownGeo);

  // 9. Overhead Catenary Electric Wires crossing the dusk sky!
  const wireMat = new THREE.LineBasicMaterial({ color: 0x161922, transparent: true, opacity: 0.78 });
  const wireAnchors: Array<[THREE.Vector3, THREE.Vector3]> = [
    [new THREE.Vector3(-12, 8.6, -map.streetHalfZ - 1.2), new THREE.Vector3(-3, 7.2, map.streetHalfZ + 1.8)],
    [new THREE.Vector3(-4, 9.2, -map.streetHalfZ - 1.2), new THREE.Vector3(6, 7.6, map.streetHalfZ + 1.8)],
    [new THREE.Vector3(5, 8.8, -map.streetHalfZ - 1.2), new THREE.Vector3(14, 7.1, map.streetHalfZ + 1.8)],
    [new THREE.Vector3(-14, 6.2, -map.streetHalfZ + 0.8), new THREE.Vector3(-4.5, 6.2, -map.streetHalfZ + 0.8)],
    [new THREE.Vector3(-4.5, 6.2, -map.streetHalfZ + 0.8), new THREE.Vector3(5.0, 6.2, -map.streetHalfZ + 0.8)],
    [new THREE.Vector3(5.0, 6.2, -map.streetHalfZ + 0.8), new THREE.Vector3(14.2, 6.2, -map.streetHalfZ + 0.8)],
  ];
  for (const [a, b] of wireAnchors) {
    const pts: THREE.Vector3[] = [];
    for (let s = 0; s <= 12; s++) {
      const t = s / 12;
      const p = new THREE.Vector3().lerpVectors(a, b, t);
      p.y -= Math.sin(t * Math.PI) * 0.75;
      pts.push(p);
    }
    const wGeo = new THREE.BufferGeometry().setFromPoints(pts);
    group.add(new THREE.Line(wGeo, wireMat));
    disposables.push(wGeo);
  }
  disposables.push(wireMat);

  // 10. Parked Algerian Fleet Vehicles
  map.parkedCars.forEach((car, i) => {
    const vh = buildVehicleMesh(car.spec, i + 1, false);
    vh.group.position.set(car.x, 0, car.z);
    vh.group.rotation.y = car.yaw;
    group.add(vh.group);
    vehicleHandles.push(vh);
  });

  // 11. Dynamic Moving Traffic Vehicle (Dark Fiat 500 with glowing headlights & motion-blur streaks!)
  const movingFiatSpec = {
    id: 'moving_fiat500',
    name: 'Fiat 500',
    kind: 'fiat500' as const,
    color: '#202633',
    length: 3.55,
    width: 1.62,
    height: 1.48,
    wilayaCode: '16',
    plateRearYellow: false,
  };
  const trafficVehicle = buildVehicleMesh(movingFiatSpec, 99, true);
  trafficSlot.add(trafficVehicle.group);
  trafficSlot.visible = false;
  vehicleHandles.push(trafficVehicle);

  // 12. Lived-in Street Props (trash bin, wooden crate, bobbing pigeons, stray cat)
  const binMat = new THREE.MeshStandardMaterial({ color: 0x264c38, roughness: 0.75 });
  const binGeo = new THREE.BoxGeometry(0.85, 1.0, 0.72);
  const bin = new THREE.Mesh(binGeo, binMat);
  bin.position.set(-18.3, 0.5, -6.5);
  group.add(bin);
  const crateMat = new THREE.MeshStandardMaterial({ color: 0x997043, roughness: 0.92 });
  const crateGeo = new THREE.BoxGeometry(0.95, 0.6, 0.85);
  const crate = new THREE.Mesh(crateGeo, crateMat);
  crate.position.set(17.0, 0.3, 6.1);
  group.add(crate);

  // Stray street cat near the curb
  const catMat = new THREE.MeshStandardMaterial({ color: 0xd98f43, roughness: 0.8 });
  const catBody = new THREE.Mesh(new THREE.BoxGeometry(0.42, 0.22, 0.18), catMat);
  catBody.position.set(-6.8, 0.28, -map.streetHalfZ - 0.6);
  const catHead = new THREE.Mesh(new THREE.BoxGeometry(0.16, 0.16, 0.16), catMat);
  catHead.position.set(-6.54, 0.42, -map.streetHalfZ - 0.6);
  group.add(catBody, catHead);

  // Bobbing street pigeons
  const pigeonMat = new THREE.MeshStandardMaterial({ color: 0x7c8594, roughness: 0.8 });
  const pigeonGeo = new THREE.ConeGeometry(0.1, 0.28, 5);
  const pigeons: THREE.Mesh[] = [];
  for (let i = 0; i < 4; i++) {
    const pg = new THREE.Mesh(pigeonGeo, pigeonMat);
    pg.position.set(2.5 + i * 0.75, 0.28, -map.streetHalfZ - 0.45);
    pg.rotation.z = Math.PI * 0.42;
    group.add(pg);
    pigeons.push(pg);
  }
  disposables.push(binMat, binGeo, crateMat, crateGeo, catMat, catBody.geometry, catHead.geometry, pigeonMat, pigeonGeo);

  // 13. Goal Marker Groups (switchable: stones / bricks / sandals / backpacks!)
  const goalGroup = new THREE.Group();
  group.add(goalGroup);
  let goalDisposables: Array<{ dispose: () => void }> = [];

  const rebuildGoals = (style: GoalMarkerStyle) => {
    while (goalGroup.children.length > 0) goalGroup.remove(goalGroup.children[0]);
    goalDisposables.forEach((d) => d.dispose());
    goalDisposables = [];

    const positions: Array<[number, number]> = [
      [-map.pitchHalfX, -map.goalHalfW],
      [-map.pitchHalfX, map.goalHalfW],
      [map.pitchHalfX, -map.goalHalfW],
      [map.pitchHalfX, map.goalHalfW],
    ];

    for (const [gx, gz] of positions) {
      if (style === 'bricks') {
        const bMat = new THREE.MeshStandardMaterial({ color: 0xb84c35, roughness: 0.9 });
        const bGeo = new THREE.BoxGeometry(0.36, 0.16, 0.22);
        const b1 = new THREE.Mesh(bGeo, bMat);
        b1.position.set(gx, 0.08, gz);
        const b2 = new THREE.Mesh(bGeo, bMat);
        b2.position.set(gx, 0.24, gz);
        b2.rotation.y = 0.28;
        goalGroup.add(b1, b2);
        goalDisposables.push(bMat, bGeo);
      } else if (style === 'sandals') {
        const sMat = new THREE.MeshStandardMaterial({ color: 0x2563eb, roughness: 0.72 });
        const strapMat = new THREE.MeshStandardMaterial({ color: 0xf4efe6, roughness: 0.65 });
        const sGeo = new THREE.BoxGeometry(0.46, 0.06, 0.22);
        const stGeo = new THREE.BoxGeometry(0.14, 0.08, 0.24);
        const sole = new THREE.Mesh(sGeo, sMat);
        sole.position.set(gx, 0.03, gz);
        const strap = new THREE.Mesh(stGeo, strapMat);
        strap.position.set(gx + 0.06, 0.08, gz);
        goalGroup.add(sole, strap);
        goalDisposables.push(sMat, strapMat, sGeo, stGeo);
      } else if (style === 'backpacks') {
        const bpMat = new THREE.MeshStandardMaterial({ color: gz > 0 ? 0x0e7a43 : 0x1e3a5f, roughness: 0.85 });
        const pMat = new THREE.MeshStandardMaterial({ color: 0xf5b85b, roughness: 0.7 });
        const bpGeo = new THREE.BoxGeometry(0.32, 0.48, 0.42);
        const pktGeo = new THREE.BoxGeometry(0.1, 0.22, 0.26);
        const bp = new THREE.Mesh(bpGeo, bpMat);
        bp.position.set(gx, 0.24, gz);
        const pkt = new THREE.Mesh(pktGeo, pMat);
        pkt.position.set(gx + (gx < 0 ? 0.18 : -0.18), 0.18, gz);
        goalGroup.add(bp, pkt);
        goalDisposables.push(bpMat, pMat, bpGeo, pktGeo);
      } else {
        // Classic Algerian limestone stones!
        const stMat = new THREE.MeshStandardMaterial({ color: 0xbcb4a6, roughness: 0.94 });
        const stGeo = new THREE.DodecahedronGeometry(0.24, 0);
        const stone = new THREE.Mesh(stGeo, stMat);
        stone.position.set(gx, 0.16, gz);
        stone.scale.set(1.15, 0.82, 1.05);
        stone.castShadow = preset.shadows;
        goalGroup.add(stone);
        goalDisposables.push(stMat, stGeo);
      }

      // Subtle glowing goal chalk marker dot on ground for instant sightline readability
      const dotGeo = new THREE.RingGeometry(0.24, 0.34, 14);
      const dotMat = new THREE.MeshBasicMaterial({ color: 0xf4efe6, transparent: true, opacity: 0.45, side: THREE.DoubleSide });
      const dot = new THREE.Mesh(dotGeo, dotMat);
      dot.rotation.x = -Math.PI * 0.5;
      dot.position.set(gx, 0.016, gz);
      goalGroup.add(dot);
      goalDisposables.push(dotGeo, dotMat);
    }
  };
  rebuildGoals(goalStyle);

  // Subtle ambient street dust / floating dusk specks
  const dustCount = map.timeOfDay === 'sunset' || map.timeOfDay === 'dusk' ? 65 : 30;
  const dustPos = new Float32Array(dustCount * 3);
  for (let i = 0; i < dustCount; i++) {
    dustPos[i * 3] = rng.range(-map.streetHalfX, map.streetHalfX);
    dustPos[i * 3 + 1] = rng.range(0.4, 6.2);
    dustPos[i * 3 + 2] = rng.range(-map.streetHalfZ, map.streetHalfZ);
  }
  const dustGeo = new THREE.BufferGeometry();
  dustGeo.setAttribute('position', new THREE.BufferAttribute(dustPos, 3));
  const dustMat = new THREE.PointsMaterial({
    color: map.timeOfDay === 'sunset' ? 0xffcb88 : 0xe9dfc9,
    size: 0.11,
    transparent: true,
    opacity: 0.42,
    depthWrite: false,
  });
  const dustPoints = new THREE.Points(dustGeo, dustMat);
  group.add(dustPoints);
  disposables.push(dustGeo, dustMat);

  return {
    group,
    trafficSlot,
    update(time: number, dt: number) {
      windTimeUniform.value = time;
      sky.update(time);

      // Gentle drifting street dust specks
      dustPoints.position.x = Math.sin(time * 0.18) * 1.4;
      dustPoints.position.y = Math.cos(time * 0.25) * 0.2;

      // Animate bobbing pigeons
      for (let i = 0; i < pigeons.length; i++) {
        pigeons[i].position.y = 0.26 + Math.abs(Math.sin(time * 3.8 + i * 1.7)) * 0.05;
      }

      // Orbiting lamp insects
      for (let i = 0; i < insectMeshes.length; i++) {
        insectMeshes[i].rotation.y += dt * 0.9;
      }

      // Subtle apartment TV glow flicker
      for (let i = 0; i < tvEmissiveMeshes.length; i++) {
        const mat = tvEmissiveMeshes[i].material as THREE.MeshBasicMaterial;
        mat.opacity = 0.5 + Math.sin(time * 6.5 + i * 2.1) * 0.28;
      }
    },
    setGoalStyle(style: GoalMarkerStyle) {
      rebuildGoals(style);
    },
    setTrafficVisible(visible: boolean, x: number, z: number, dir: 1 | -1, wheelAngle: number) {
      trafficSlot.visible = visible;
      if (!visible) return;
      trafficSlot.position.set(x, 0, z);
      trafficSlot.rotation.y = dir === 1 ? Math.PI * 0.5 : -Math.PI * 0.5;
      for (let i = 0; i < trafficVehicle.wheels.length; i++) {
        trafficVehicle.wheels[i].rotation.x = wheelAngle;
      }
    },
    dispose() {
      sky.dispose();
      vehicleHandles.forEach((vh) => vh.dispose());
      goalDisposables.forEach((d) => d.dispose());
      disposables.forEach((d) => d.dispose());
    },
  };
}

/**
 * HERO MAP: Cité des Blocs — faithful recreation of the iconic Algerian evening housing estate!
 */
function buildCiteDesBlocsArchitecture(
  group: THREE.Group,
  map: MapDefinition,
  texSize: 512 | 1024,
  windTimeUniform: { value: number },
  tvMeshes: THREE.Mesh[],
  disposables: Array<{ dispose: () => void }>,
  rng: SeededRng
): void {
  const blockZ = -map.streetHalfZ - 4.4;
  const facadeTex = createFacadeTextures(map.palette.buildingPrimary, '#0e7a43', 7, 10, 0.44, 1962, texSize);
  const blockMat = new THREE.MeshStandardMaterial({
    map: facadeTex.map,
    emissiveMap: facadeTex.emissiveMap,
    emissive: new THREE.Color('#ffbe6b'),
    emissiveIntensity: 0.95,
    roughness: 0.88,
  });
  const blockGeo = new THREE.BoxGeometry(map.streetHalfX * 2 + 12, 22, 6.2);
  const block = new THREE.Mesh(blockGeo, blockMat);
  block.position.set(0, 11, blockZ - 1.2);
  group.add(block);
  disposables.push(facadeTex.map, facadeTex.emissiveMap, blockMat, blockGeo);

  // Continuous projecting concrete balconies & iron railings (6 floors!)
  const slabMat = new THREE.MeshStandardMaterial({ color: '#9c8e7d', roughness: 0.92 });
  const railMat = new THREE.MeshStandardMaterial({ color: '#20242c', metalness: 0.6, roughness: 0.55 });
  const slabGeo = new THREE.BoxGeometry(map.streetHalfX * 2 + 10, 0.24, 1.35);
  const railBarGeo = new THREE.BoxGeometry(map.streetHalfX * 2 + 10, 0.1, 0.08);
  const balZ = blockZ + 2.45;
  for (let floor = 1; floor <= 6; floor++) {
    const fy = floor * 3.1 + 0.5;
    const slab = new THREE.Mesh(slabGeo, slabMat);
    slab.position.set(0, fy, balZ);
    const topRail = new THREE.Mesh(railBarGeo, railMat);
    topRail.position.set(0, fy + 1.02, balZ + 0.62);
    group.add(slab, topRail);
  }
  disposables.push(slabMat, railMat, slabGeo, railBarGeo);

  // Instanced vertical iron railing pickets (ultra-fast single draw call!)
  const picketCount = 120;
  const picketGeo = new THREE.BoxGeometry(0.05, 1.0, 0.05);
  const pickets = new THREE.InstancedMesh(picketGeo, railMat, picketCount);
  const dummy = new THREE.Object3D();
  let pIdx = 0;
  for (let floor = 1; floor <= 6 && pIdx < picketCount; floor++) {
    const fy = floor * 3.1 + 1.0;
    for (let x = -22; x <= 22 && pIdx < picketCount; x += 2.25) {
      dummy.position.set(x, fy, balZ + 0.62);
      dummy.updateMatrix();
      pickets.setMatrixAt(pIdx++, dummy.matrix);
    }
  }
  pickets.instanceMatrix.needsUpdate = true;
  group.add(pickets);
  disposables.push(picketGeo);

  // Hanging colorful laundry swaying via vertex wind shader!
  const clothGeo = new THREE.PlaneGeometry(0.95, 1.15, 2, 3);
  for (let i = 0; i < 12; i++) {
    const lTex = createLaundryTexture(i * 77 + 13);
    const lMat = new THREE.MeshStandardMaterial({
      map: lTex,
      side: THREE.DoubleSide,
      roughness: 0.9,
    });
    addWindShader(lMat, windTimeUniform, 0.16, true);
    const cloth = new THREE.Mesh(clothGeo, lMat);
    const fl = rng.int(1, 5);
    cloth.position.set(rng.range(-17, 17), fl * 3.1 + 1.0, balZ + 0.72);
    group.add(cloth);
    disposables.push(lTex, lMat);
  }
  disposables.push(clothGeo);

  // Subtle glowing neighborhood "HANOUT / CAFÉ" sign above shop on far right
  const signCanvas = document.createElement('canvas');
  signCanvas.width = 256;
  signCanvas.height = 64;
  const sCtx = signCanvas.getContext('2d')!;
  sCtx.fillStyle = '#0e7a43';
  sCtx.fillRect(0, 0, 256, 64);
  sCtx.strokeStyle = '#f5b85b';
  sCtx.lineWidth = 6;
  sCtx.strokeRect(3, 3, 250, 58);
  sCtx.fillStyle = '#fff5dc';
  sCtx.font = 'bold 28px system-ui, sans-serif';
  sCtx.textAlign = 'center';
  sCtx.textBaseline = 'middle';
  sCtx.fillText('CAFÉ EL-HOUMA', 128, 34);
  const signTex = new THREE.CanvasTexture(signCanvas);
  signTex.colorSpace = THREE.SRGBColorSpace;
  const signMat = new THREE.MeshBasicMaterial({ map: signTex });
  const signGeo = new THREE.PlaneGeometry(4.2, 1.05);
  const sign = new THREE.Mesh(signGeo, signMat);
  sign.position.set(17.5, 3.65, map.streetHalfZ + 1.82);
  sign.rotation.y = Math.PI;
  group.add(sign);
  disposables.push(signTex, signMat, signGeo);

  // Festive Algerian street bunting flags strung high across the far end
  const buntColors = [0x0e7a43, 0xf4efe6, 0xc8372d];
  const flagGeo = new THREE.ConeGeometry(0.18, 0.38, 3);
  flagGeo.rotateX(Math.PI);
  for (let i = 0; i < 12; i++) {
    const fMat = new THREE.MeshBasicMaterial({ color: buntColors[i % 3] });
    const fm = new THREE.Mesh(flagGeo, fMat);
    const t = i / 11;
    fm.position.set(16.0, 6.2 - Math.sin(t * Math.PI) * 0.65, -map.streetHalfZ + t * map.streetHalfZ * 2);
    group.add(fm);
    disposables.push(fMat);
  }
  disposables.push(flagGeo);

  // Satellite dishes (paraboles) & rusted AC units
  const dishMat = new THREE.MeshStandardMaterial({ color: 0xe3e5e8, roughness: 0.45, metalness: 0.3 });
  const dishGeo = new THREE.CylinderGeometry(0.45, 0.1, 0.16, 10);
  dishGeo.rotateX(Math.PI * 0.38);
  const acGeo = new THREE.BoxGeometry(0.75, 0.52, 0.36);
  for (let i = 0; i < 8; i++) {
    const d = new THREE.Mesh(dishGeo, dishMat);
    d.position.set(-16 + i * 4.6, 3.1 * ((i % 4) + 2) + 0.9, balZ + 0.75);
    d.rotation.y = 0.35;
    group.add(d);
    const ac = new THREE.Mesh(acGeo, slabMat);
    ac.position.set(-14 + i * 4.2, 3.1 * ((i % 5) + 1) + 1.8, balZ + 0.25);
    group.add(ac);
  }
  disposables.push(dishMat, dishGeo, acGeo);

  // Blue flickering TV glow planes on 3 apartment windows
  const tvGeo = new THREE.PlaneGeometry(1.5, 1.3);
  for (let i = 0; i < 3; i++) {
    const tvMat = new THREE.MeshBasicMaterial({ color: 0x62b2ff, transparent: true, opacity: 0.55 });
    const tv = new THREE.Mesh(tvGeo, tvMat);
    tv.position.set(-9 + i * 9.5, 3.1 * (i + 2) + 1.7, balZ - 0.15);
    group.add(tv);
    tvMeshes.push(tv);
    disposables.push(tvMat);
  }
  disposables.push(tvGeo);

  // Low perimeter wall & distant Hanout shop glow on far-right side (+X/+Z behind curb so broadcast cam stays clear!)
  const lowWallGeo = new THREE.BoxGeometry(map.streetHalfX * 2 + 8, 1.35, 0.45);
  const lowWallMat = new THREE.MeshStandardMaterial({ color: '#7e7366', roughness: 0.92 });
  const lowWall = new THREE.Mesh(lowWallGeo, lowWallMat);
  lowWall.position.set(0, 0.67, map.streetHalfZ + 3.8);
  group.add(lowWall);

  // Shop shutters & lit hanout near the far right (+X, +Z corner)
  const shopGeo = new THREE.BoxGeometry(9.5, 4.2, 3.5);
  const shopTex = createFacadeTextures('#8f8476', '#c8372d', 2, 4, 0.65, 300, 512);
  const shopMat = new THREE.MeshStandardMaterial({
    map: shopTex.map,
    emissiveMap: shopTex.emissiveMap,
    emissive: 0xffc873,
    emissiveIntensity: 1.0,
    roughness: 0.85,
  });
  const shop = new THREE.Mesh(shopGeo, shopMat);
  shop.position.set(17.5, 2.1, map.streetHalfZ + 3.6);
  group.add(shop);
  disposables.push(lowWallGeo, lowWallMat, shopGeo, shopTex.map, shopTex.emissiveMap, shopMat);

  // Distant housing tower silhouettes framing the fiery sunset horizon (+X & -X)
  const farMat = new THREE.MeshStandardMaterial({ color: '#1b243b', roughness: 0.95 });
  const towers: Array<[number, number, number, number, number]> = [
    [36, 12, -11, 10, 24],
    [40, 8, 6, 9, 16],
    [46, 15, -2, 12, 30],
    [-36, 11, -10, 10, 22],
    [-38, 9, 9, 8, 18],
  ];
  for (const [x, y, z, w, h] of towers) {
    const tGeo = new THREE.BoxGeometry(w, h, 8);
    const tm = new THREE.Mesh(tGeo, farMat);
    tm.position.set(x, y, z);
    group.add(tm);
    disposables.push(tGeo);
  }
  disposables.push(farMat);
}

function buildCasbahArchitecture(
  group: THREE.Group,
  map: MapDefinition,
  disposables: Array<{ dispose: () => void }>,
  rng: SeededRng
): void {
  const whiteMat = new THREE.MeshStandardMaterial({ color: '#ece7de', roughness: 0.88 });
  const blueMat = new THREE.MeshStandardMaterial({ color: '#2b6da8', roughness: 0.72 });
  const bougMat = new THREE.MeshStandardMaterial({ color: '#c94c8a', roughness: 0.8 });
  const woodMat = new THREE.MeshStandardMaterial({ color: '#5c3c24', roughness: 0.9 });

  // Stepped white-blue Mediterranean Casbah walls along -Z
  for (let x = -18; x <= 18; x += 6) {
    const h = rng.range(7.5, 13.5);
    const wGeo = new THREE.BoxGeometry(6.1, h, 4.5);
    const wall = new THREE.Mesh(wGeo, whiteMat);
    wall.position.set(x, h * 0.5, -map.streetHalfZ - 3.0);
    group.add(wall);
    // Blue base dado stripe
    const dGeo = new THREE.BoxGeometry(6.12, 1.5, 4.56);
    const dado = new THREE.Mesh(dGeo, blueMat);
    dado.position.set(x, 0.75, -map.streetHalfZ - 3.0);
    group.add(dado);
    // Blue wooden arched door
    const doorGeo = new THREE.BoxGeometry(1.4, 2.3, 0.16);
    const door = new THREE.Mesh(doorGeo, x % 12 === 0 ? blueMat : woodMat);
    door.position.set(x, 1.15, -map.streetHalfZ - 0.72);
    group.add(door);
    // Bougainvillea spill
    if (rng.chance(0.55)) {
      const fGeo = new THREE.IcosahedronGeometry(0.95, 0);
      const fl = new THREE.Mesh(fGeo, bougMat);
      fl.position.set(x + 1.8, 3.6, -map.streetHalfZ - 0.65);
      group.add(fl);
      disposables.push(fGeo);
    }
    disposables.push(wGeo, dGeo, doorGeo);
  }
  // Stepped Casbah alley stairs backdrop at +X end
  for (let s = 0; s < 8; s++) {
    const stGeo = new THREE.BoxGeometry(1.0, 0.45 * (s + 1), map.streetHalfZ * 2.1);
    const st = new THREE.Mesh(stGeo, whiteMat);
    st.position.set(map.streetHalfX + 3.2 + s * 1.1, 0.22 * (s + 1), 0);
    group.add(st);
    disposables.push(stGeo);
  }
  disposables.push(whiteMat, blueMat, bougMat, woodMat);
}

function buildToitsRougesArchitecture(
  group: THREE.Group,
  map: MapDefinition,
  texSize: 512 | 1024,
  disposables: Array<{ dispose: () => void }>,
  rng: SeededRng
): void {
  const fTex = createFacadeTextures('#b5563b', '#38bdf8', 4, 6, 0.35, 777, texSize);
  const brickMat = new THREE.MeshStandardMaterial({ map: fTex.map, emissiveMap: fTex.emissiveMap, emissive: 0xffc66e, emissiveIntensity: 0.75, roughness: 0.94 });
  const tankMat = new THREE.MeshStandardMaterial({ color: '#1d4ed8', roughness: 0.45 });
  const rebarMat = new THREE.MeshStandardMaterial({ color: '#3b302a', metalness: 0.6 });
  const rebarGeo = new THREE.CylinderGeometry(0.03, 0.03, 1.3, 4);
  const tankGeo = new THREE.CylinderGeometry(0.65, 0.65, 1.35, 10);

  for (let x = -18; x <= 18; x += 8.8) {
    const h = rng.range(7.0, 12.5);
    const bGeo = new THREE.BoxGeometry(8.2, h, 5.2);
    const b = new THREE.Mesh(bGeo, brickMat);
    b.position.set(x, h * 0.5, -map.streetHalfZ - 3.6);
    group.add(b);
    // Unfinished rooftop rebar columns!
    for (const rx of [-3.4, 3.4]) {
      const r = new THREE.Mesh(rebarGeo, rebarMat);
      r.position.set(x + rx, h + 0.65, -map.streetHalfZ - 1.5);
      group.add(r);
    }
    // Blue rooftop water tank (citerne!)
    const tank = new THREE.Mesh(tankGeo, tankMat);
    tank.position.set(x + 1.2, h + 0.68, -map.streetHalfZ - 2.6);
    group.add(tank);
    disposables.push(bGeo);
  }
  disposables.push(fTex.map, fTex.emissiveMap, brickMat, tankMat, rebarMat, rebarGeo, tankGeo);
}

function buildPlaceArchitecture(
  group: THREE.Group,
  map: MapDefinition,
  disposables: Array<{ dispose: () => void }>,
  rng: SeededRng
): void {
  const plasterMat = new THREE.MeshStandardMaterial({ color: '#d8ccb8', roughness: 0.88 });
  const benchMat = new THREE.MeshStandardMaterial({ color: '#7a5230', roughness: 0.85 });
  const frameMat = new THREE.MeshStandardMaterial({ color: '#c8372d', roughness: 0.55 });
  for (let x = -18; x <= 18; x += 9.5) {
    const h = rng.range(9, 14);
    const bGeo = new THREE.BoxGeometry(8.6, h, 4.8);
    const b = new THREE.Mesh(bGeo, plasterMat);
    b.position.set(x, h * 0.5, -map.streetHalfZ - 5.2);
    group.add(b);
    disposables.push(bGeo);
  }
  // Wooden square benches
  const bSeat = new THREE.BoxGeometry(2.2, 0.14, 0.62);
  for (const bx of [-10, 0, 10]) {
    const bench = new THREE.Mesh(bSeat, benchMat);
    bench.position.set(bx, 0.45, -map.streetHalfZ - 1.3);
    group.add(bench);
  }
  // Kids playground slide silhouette in back corner
  const slideGeo = new THREE.BoxGeometry(1.1, 2.2, 1.1);
  const slide = new THREE.Mesh(slideGeo, frameMat);
  slide.position.set(14.5, 1.1, -map.streetHalfZ - 2.1);
  group.add(slide);
  disposables.push(plasterMat, benchMat, frameMat, bSeat, slideGeo);
}

function buildVillageArchitecture(
  group: THREE.Group,
  map: MapDefinition,
  disposables: Array<{ dispose: () => void }>,
  rng: SeededRng
): void {
  const adobeMat = new THREE.MeshStandardMaterial({ color: '#c7a47e', roughness: 0.96 });
  const hillMat = new THREE.MeshStandardMaterial({ color: '#45303c', roughness: 1.0 });
  const roofMat = new THREE.MeshStandardMaterial({ color: '#9c4e35', roughness: 0.92 });
  for (let x = -18; x <= 18; x += 8.6) {
    const h = rng.range(3.6, 5.8);
    const wGeo = new THREE.BoxGeometry(7.2, h, 4.6);
    const w = new THREE.Mesh(wGeo, adobeMat);
    w.position.set(x, h * 0.5, -map.streetHalfZ - 4.0);
    const rGeo = new THREE.BoxGeometry(7.5, 0.45, 4.9);
    const r = new THREE.Mesh(rGeo, roofMat);
    r.position.set(x, h + 0.2, -map.streetHalfZ - 4.0);
    group.add(w, r);
    disposables.push(wGeo, rGeo);
  }
  // Distant Atlas mountain silhouettes at sunset
  const hillGeo = new THREE.ConeGeometry(28, 22, 6);
  const hills: Array<[number, number, number]> = [[-22, 8, -32], [12, 10, -34], [38, 9, -18], [-38, 8, -14]];
  for (const [hx, hy, hz] of hills) {
    const hm = new THREE.Mesh(hillGeo, hillMat);
    hm.position.set(hx, hy, hz);
    group.add(hm);
  }
  disposables.push(adobeMat, hillMat, roofMat, hillGeo);
}
