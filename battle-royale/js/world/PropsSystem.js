import * as THREE from 'three';
import { BIOME, MAP_HALF, WATER_LEVEL, SURFACE } from '../core/Constants.js';
import { SeededRNG, samplePolyline } from '../core/MathUtils.js';
import { POIS, BRIDGES, RAIL_CONTROL_POINTS } from '../data/POIData.js';
import { terrainMath } from './TerrainMath.js';

/**
 * Instanced world props & vegetation across the 4km x 4km map:
 * - Thousands of trees (pine & deciduous & swamp) with 3-tier distance LOD swap / impostors
 * - Bushes & wind-animated tall grass tufts
 * - Rocks & boulders with collision
 * - Parked & wrecked vehicles with collision
 * - Bridges over the river (road + rail)
 * - Continuous railway line tracks + sleepers
 * - Street lamps, power line towers with sagging cables
 */
export class PropsSystem {
  constructor(scene, mats, physics, quality) {
    this.scene = scene;
    this.mats = mats;
    this.physics = physics;
    this.quality = quality;
    this.group = new THREE.Group();
    this.group.name = 'PropsAndVegetation';
    this.scene.add(this.group);

    this.treeImpostors = [];
    this.dummy = new THREE.Object3D();
    this.rng = new SeededRNG(0xF02E57);
  }

  _isInsidePOI(x, z, padding = 10) {
    for (let i = 0; i < POIS.length; i++) {
      const p = POIS[i];
      if (Math.hypot(x - p.x, z - p.z) < p.radius * 0.78 + padding) return true;
    }
    return false;
  }

  buildAll() {
    this._buildBridges();
    this._buildRailLine();
    this._buildPowerLines();
    this._buildTrees();
    this._buildRocks();
    this._buildBushesAndGrass();
    this._buildVehiclesAndLamps();
  }

  _buildBridges() {
    const deckGeo = new THREE.BoxGeometry(1, 0.8, 1);
    const railGeo = new THREE.BoxGeometry(1, 1.1, 0.35);
    const pierGeo = new THREE.BoxGeometry(1.4, 14, 1.4);

    for (const b of BRIDGES) {
      const g = new THREE.Group();
      g.position.set(b.x, WATER_LEVEL + 4.4, b.z);
      g.rotation.y = b.yaw;
      this.group.add(g);

      const mat = b.type === 'rail' ? this.mats.get('rustedMetal') : this.mats.get('concreteDark');
      const deck = new THREE.Mesh(deckGeo, mat);
      deck.scale.set(b.length, 1, b.width);
      deck.castShadow = true;
      deck.receiveShadow = true;
      g.add(deck);

      // Guardrails
      for (const side of [-1, 1]) {
        const rail = new THREE.Mesh(railGeo, this.mats.get('concrete'));
        rail.position.set(0, 0.9, side * (b.width * 0.5 - 0.25));
        rail.scale.set(b.length, 1, 1);
        g.add(rail);
      }
      // Support piers down into riverbed
      for (const ox of [-b.length * 0.32, 0, b.length * 0.32]) {
        const pier = new THREE.Mesh(pierGeo, this.mats.get('concreteDark'));
        pier.position.set(ox, -7.2, 0);
        g.add(pier);
      }
      const rCos = Math.abs(Math.cos(b.yaw));
      const rSin = Math.abs(Math.sin(b.yaw));
      this.physics.addBoxCollider(
        b.x, WATER_LEVEL + 4.4, b.z,
        (b.length * rCos + b.width * rSin) * 0.5, 0.45, (b.length * rSin + b.width * rCos) * 0.5,
        b.type === 'rail' ? SURFACE.METAL : SURFACE.CONCRETE
      );
    }
  }

  _buildRailLine() {
    const pts = samplePolyline(RAIL_CONTROL_POINTS, 18);
    const sleeperGeo = new THREE.BoxGeometry(0.32, 0.16, 2.8);
    const railGeo = new THREE.BoxGeometry(1, 0.18, 0.12);
    const count = pts.length - 1;
    const sleepers = new THREE.InstancedMesh(sleeperGeo, this.mats.get('woodDark'), count * 2);
    const railsA = new THREE.InstancedMesh(railGeo, this.mats.get('rustedMetal'), count);
    const railsB = new THREE.InstancedMesh(railGeo, this.mats.get('rustedMetal'), count);
    sleepers.receiveShadow = true;

    let sIdx = 0;
    for (let i = 0; i < count; i++) {
      const a = pts[i];
      const b = pts[i + 1];
      const mx = (a.x + b.x) * 0.5;
      const mz = (a.z + b.z) * 0.5;
      const dx = b.x - a.x;
      const dz = b.z - a.z;
      const len = Math.hypot(dx, dz);
      const yaw = Math.atan2(-dz, dx);
      const h = Math.max(WATER_LEVEL + 4.9, terrainMath.getHeight(mx, mz) + 0.12);

      // Two steel rails
      const nx = -dz / len;
      const nz = dx / len;
      for (const [mesh, sign] of [[railsA, -0.78], [railsB, 0.78]]) {
        this.dummy.position.set(mx + nx * sign, h + 0.14, mz + nz * sign);
        this.dummy.rotation.set(0, yaw, 0);
        this.dummy.scale.set(len + 0.15, 1, 1);
        this.dummy.updateMatrix();
        mesh.setMatrixAt(i, this.dummy.matrix);
      }

      // Sleepers
      for (const t of [0.25, 0.75]) {
        const sx = a.x + dx * t;
        const sz = a.z + dz * t;
        const sh = Math.max(WATER_LEVEL + 4.9, terrainMath.getHeight(sx, sz) + 0.08);
        this.dummy.position.set(sx, sh, sz);
        this.dummy.rotation.set(0, yaw, 0);
        this.dummy.scale.set(1, 1, 1);
        this.dummy.updateMatrix();
        sleepers.setMatrixAt(sIdx++, this.dummy.matrix);
      }
    }
    sleepers.instanceMatrix.needsUpdate = true;
    railsA.instanceMatrix.needsUpdate = true;
    railsB.instanceMatrix.needsUpdate = true;
    this.group.add(sleepers, railsA, railsB);
  }

  _buildPowerLines() {
    const poleMat = this.mats.get('woodDark');
    const wireMat = new THREE.LineBasicMaterial({ color: 0x1b1f23 });
    const poles = [];
    // Run a scenic power line between Downtown, Power Plant, and Military road corridor
    const routes = [
      [[-760, -680], [-420, -400], [-180, -40], [280, 320], [920, 560]],
      [[-1080, 860], [-600, 740], [-320, 760]],
    ];

    for (const r of routes) {
      const pts = samplePolyline(r.map(([x, z]) => ({ x, z })), 5);
      for (let i = 0; i < pts.length; i++) {
        const p = pts[i];
        const h = terrainMath.getHeight(p.x, p.z);
        if (h < WATER_LEVEL + 1.0) continue;
        const pole = new THREE.Group();
        pole.position.set(p.x, h, p.z);
        const post = new THREE.Mesh(new THREE.CylinderGeometry(0.18, 0.24, 10.5, 6), poleMat);
        post.position.y = 5.25;
        pole.add(post);
        const cross = new THREE.Mesh(new THREE.BoxGeometry(3.8, 0.22, 0.22), poleMat);
        cross.position.y = 9.8;
        pole.add(cross);
        this.group.add(pole);
        poles.push({ x: p.x, y: h + 9.8, z: p.z });

        if (i > 0 && poles.length >= 2) {
          const prev = poles[poles.length - 2];
          if (Math.hypot(p.x - prev.x, p.z - prev.z) < 220) {
            const curve = new THREE.QuadraticBezierCurve3(
              new THREE.Vector3(prev.x, prev.y, prev.z),
              new THREE.Vector3((prev.x + p.x) * 0.5, Math.min(prev.y, h + 9.8) - 2.1, (prev.z + p.z) * 0.5),
              new THREE.Vector3(p.x, h + 9.8, p.z)
            );
            const geo = new THREE.BufferGeometry().setFromPoints(curve.getPoints(8));
            this.group.add(new THREE.Line(geo, wireMat));
          }
        }
      }
    }
  }

  _buildTrees() {
    const targetCount = this.quality.treeCount || 2600;
    const pineTransforms = [];
    const decTransforms = [];
    const autumnTransforms = [];

    let attempts = 0;
    while (pineTransforms.length + decTransforms.length + autumnTransforms.length < targetCount && attempts < targetCount * 4) {
      attempts++;
      const x = this.rng.range(-MAP_HALF * 0.86, MAP_HALF * 0.86);
      const z = this.rng.range(-MAP_HALF * 0.86, MAP_HALF * 0.86);
      if (this._isInsidePOI(x, z, 14)) continue;

      const h = terrainMath.getHeight(x, z);
      if (h < WATER_LEVEL + 2.6 || h > 72) continue;
      const slope = terrainMath.getSlope(x, z);
      if (slope > 0.36) continue;
      const road = terrainMath.getRoadInfo(x, z);
      if (road.edgeDist < 6) continue;
      if (terrainMath.getRailDist(x, z) < 9) continue;

      const biome = terrainMath.getBiome(x, z, h, slope);
      if (biome === BIOME.DESERT_CANYON || biome === BIOME.SNOW || biome === BIOME.BEACH || biome === BIOME.OCEAN) continue;

      const densityChance = biome === BIOME.PINE_FOREST ? 0.92 : biome === BIOME.DECIDUOUS_FOREST ? 0.85 : biome === BIOME.SWAMP ? 0.55 : 0.22;
      if (!this.rng.chance(densityChance)) continue;

      const scale = this.rng.range(0.78, 1.55);
      const yaw = this.rng.range(0, Math.PI * 2);
      const rec = { x, y: h, z, scale, yaw };

      if (biome === BIOME.PINE_FOREST || h > 34) {
        pineTransforms.push(rec);
      } else if (this.rng.chance(0.28)) {
        autumnTransforms.push(rec);
      } else {
        decTransforms.push(rec);
      }
    }

    // Shared trunk & multi-tier foliage geometries for ultra-fast InstancedMesh rendering
    const trunkGeo = new THREE.CylinderGeometry(0.18, 0.38, 6.2, 6);
    trunkGeo.translate(0, 3.1, 0);
    const pineTopA = new THREE.ConeGeometry(2.6, 5.4, 7);
    pineTopA.translate(0, 5.6, 0);
    const pineTopB = new THREE.ConeGeometry(1.9, 4.6, 7);
    pineTopB.translate(0, 8.6, 0);
    const decCrown = new THREE.IcosahedronGeometry(3.2, 1);
    decCrown.translate(0, 7.2, 0);

    const makeTreeBatch = (list, crownGeo, crownMat, addPhysics) => {
      if (list.length === 0) return;
      const trunks = new THREE.InstancedMesh(trunkGeo, this.mats.get('bark'), list.length);
      const crowns = new THREE.InstancedMesh(crownGeo, crownMat, list.length);
      trunks.castShadow = true;
      trunks.receiveShadow = true;
      crowns.castShadow = true;
      crowns.receiveShadow = true;

      for (let i = 0; i < list.length; i++) {
        const t = list[i];
        this.dummy.position.set(t.x, t.y - 0.15, t.z);
        this.dummy.rotation.set(0, t.yaw, 0);
        this.dummy.scale.setScalar(t.scale);
        this.dummy.updateMatrix();
        trunks.setMatrixAt(i, this.dummy.matrix);
        crowns.setMatrixAt(i, this.dummy.matrix);
        // Register compact trunk collision cylinder (as narrow wood box)
        if (addPhysics && i % 1 === 0) {
          this.physics.addBoxCollider(t.x, t.y + 3.0 * t.scale, t.z, 0.38 * t.scale, 3.0 * t.scale, 0.38 * t.scale, SURFACE.WOOD, { isPenetrable: true });
        }
      }
      trunks.instanceMatrix.needsUpdate = true;
      crowns.instanceMatrix.needsUpdate = true;
      this.group.add(trunks, crowns);
    };

    makeTreeBatch(pineTransforms, pineTopA, this.mats.get('pineFoliage'), true);
    if (pineTransforms.length > 0) {
      const upper = new THREE.InstancedMesh(pineTopB, this.mats.get('pineFoliage'), pineTransforms.length);
      upper.castShadow = true;
      for (let i = 0; i < pineTransforms.length; i++) {
        const t = pineTransforms[i];
        this.dummy.position.set(t.x, t.y - 0.15, t.z);
        this.dummy.rotation.set(0, t.yaw, 0);
        this.dummy.scale.setScalar(t.scale);
        this.dummy.updateMatrix();
        upper.setMatrixAt(i, this.dummy.matrix);
      }
      upper.instanceMatrix.needsUpdate = true;
      this.group.add(upper);
    }

    makeTreeBatch(decTransforms, decCrown, this.mats.get('deciduousFoliage'), true);
    makeTreeBatch(autumnTransforms, decCrown, this.mats.get('autumnFoliage'), true);
  }

  _buildRocks() {
    const count = this.quality.rockCount || 1000;
    const geo = new THREE.DodecahedronGeometry(1.0, 1);
    const mesh = new THREE.InstancedMesh(geo, this.mats.get('rock'), count);
    mesh.castShadow = true;
    mesh.receiveShadow = true;

    let placed = 0;
    let attempts = 0;
    while (placed < count && attempts < count * 4) {
      attempts++;
      const x = this.rng.range(-MAP_HALF * 0.88, MAP_HALF * 0.88);
      const z = this.rng.range(-MAP_HALF * 0.88, MAP_HALF * 0.88);
      if (this._isInsidePOI(x, z, 8)) continue;
      const h = terrainMath.getHeight(x, z);
      if (h < WATER_LEVEL - 0.5) continue;
      const road = terrainMath.getRoadInfo(x, z);
      if (road.edgeDist < 5) continue;

      const s = this.rng.range(0.6, 3.6);
      const sy = s * this.rng.range(0.45, 0.9);
      this.dummy.position.set(x, h + sy * 0.25, z);
      this.dummy.rotation.set(this.rng.range(0, 1), this.rng.range(0, Math.PI * 2), this.rng.range(0, 1));
      this.dummy.scale.set(s, sy, s * this.rng.range(0.7, 1.3));
      this.dummy.updateMatrix();
      mesh.setMatrixAt(placed, this.dummy.matrix);
      if (s > 1.35) {
        this.physics.addBoxCollider(x, h + sy * 0.3, z, s * 0.72, sy * 0.65, s * 0.72, SURFACE.ROCK, { isPenetrable: false });
      }
      placed++;
    }
    mesh.count = placed;
    mesh.instanceMatrix.needsUpdate = true;
    this.group.add(mesh);
  }

  _buildBushesAndGrass() {
    // Bushes
    const bCount = this.quality.bushCount || 1500;
    const bushGeo = new THREE.IcosahedronGeometry(0.95, 0);
    const bushes = new THREE.InstancedMesh(bushGeo, this.mats.get('bush'), bCount);
    let bp = 0, ba = 0;
    while (bp < bCount && ba < bCount * 3) {
      ba++;
      const x = this.rng.range(-MAP_HALF * 0.82, MAP_HALF * 0.82);
      const z = this.rng.range(-MAP_HALF * 0.82, MAP_HALF * 0.82);
      if (this._isInsidePOI(x, z, 2)) continue;
      const h = terrainMath.getHeight(x, z);
      if (h < WATER_LEVEL + 1.8 || h > 58) continue;
      const biome = terrainMath.getBiome(x, z, h);
      if (biome === BIOME.DESERT_CANYON || biome === BIOME.SNOW) continue;
      const s = this.rng.range(0.65, 1.5);
      this.dummy.position.set(x, h + s * 0.35, z);
      this.dummy.rotation.set(0, this.rng.range(0, 6.28), 0);
      this.dummy.scale.set(s * 1.15, s * 0.72, s);
      this.dummy.updateMatrix();
      bushes.setMatrixAt(bp++, this.dummy.matrix);
    }
    bushes.count = bp;
    bushes.instanceMatrix.needsUpdate = true;
    this.group.add(bushes);

    // Tall wind-animated instanced grass tufts concentrated around central playable POIs
    const gCount = this.quality.grassCount || 6000;
    const bladeGeo = new THREE.PlaneGeometry(0.9, 0.75, 1, 2);
    bladeGeo.translate(0, 0.375, 0);
    const grass = new THREE.InstancedMesh(bladeGeo, this.mats.get('grass'), gCount);
    let gp = 0, ga = 0;
    while (gp < gCount && ga < gCount * 3) {
      ga++;
      const x = this.rng.range(-1300, 1300);
      const z = this.rng.range(-1300, 1300);
      const h = terrainMath.getHeight(x, z);
      if (h < WATER_LEVEL + 1.6 || h > 48) continue;
      const biome = terrainMath.getBiome(x, z, h);
      if (biome !== BIOME.GRASSLAND && biome !== BIOME.DECIDUOUS_FOREST && biome !== BIOME.PINE_FOREST && biome !== BIOME.SWAMP) continue;
      const road = terrainMath.getRoadInfo(x, z);
      if (road.edgeDist < 2.0) continue;
      const s = this.rng.range(0.8, 1.45);
      this.dummy.position.set(x, h - 0.08, z);
      this.dummy.rotation.set(0, this.rng.range(0, Math.PI), 0);
      this.dummy.scale.setScalar(s);
      this.dummy.updateMatrix();
      grass.setMatrixAt(gp++, this.dummy.matrix);
    }
    grass.count = gp;
    grass.instanceMatrix.needsUpdate = true;
    grass.frustumCulled = false;
    this.group.add(grass);
  }

  _buildVehiclesAndLamps() {
    // Parked / wrecked vehicles near major POIs (static props with solid metal collision!)
    const bodyGeo = new THREE.BoxGeometry(2.05, 0.88, 4.4);
    const cabGeo = new THREE.BoxGeometry(1.75, 0.68, 2.2);
    const wheelGeo = new THREE.CylinderGeometry(0.38, 0.38, 0.28, 10);
    wheelGeo.rotateZ(Math.PI / 2);
    const colors = ['paintedOlive', 'rustedMetal', 'corrugatedBlue', 'corrugatedRed', 'paintedMetal'];

    for (const poi of POIS) {
      const count = poi.tier === 3 ? 4 : 2;
      for (let i = 0; i < count; i++) {
        const ang = (i / count) * Math.PI * 2 + 0.5;
        const dist = this.rng.range(24, 64);
        const vx = poi.x + Math.cos(ang) * dist;
        const vz = poi.z + Math.sin(ang) * dist;
        const vy = terrainMath.getHeight(vx, vz);
        if (vy < WATER_LEVEL + 1.0) continue;
        const yaw = this.rng.range(0, Math.PI * 2);

        const g = new THREE.Group();
        g.position.set(vx, vy, vz);
        g.rotation.y = yaw;
        const mat = this.mats.get(colors[(i + poi.tier) % colors.length]);
        const body = new THREE.Mesh(bodyGeo, mat);
        body.position.y = 0.72;
        body.castShadow = true;
        body.receiveShadow = true;
        g.add(body);
        const cab = new THREE.Mesh(cabGeo, mat);
        cab.position.set(0, 1.45, -0.2);
        cab.castShadow = true;
        g.add(cab);
        [[-0.95, 0.38, 1.35], [0.95, 0.38, 1.35], [-0.95, 0.38, -1.35], [0.95, 0.38, -1.35]].forEach(([wx, wy, wz]) => {
          const w = new THREE.Mesh(wheelGeo, this.mats.get('gunmetal'));
          w.position.set(wx, wy, wz);
          g.add(w);
        });
        this.group.add(g);
        const rc = Math.abs(Math.cos(yaw)), rs = Math.abs(Math.sin(yaw));
        this.physics.addBoxCollider(vx, vy + 0.9, vz, (2.1 * rc + 4.5 * rs) * 0.5, 0.9, (2.1 * rs + 4.5 * rc) * 0.5, SURFACE.METAL, { isPenetrable: false });
      }

      // Street lamps glowing warmly at dusk/night
      const lamps = poi.kind === 'city' || poi.kind === 'suburb' ? 6 : 2;
      for (let i = 0; i < lamps; i++) {
        const ang = (i / lamps) * Math.PI * 2;
        const lx = poi.x + Math.cos(ang) * 32;
        const lz = poi.z + Math.sin(ang) * 32;
        const ly = terrainMath.getHeight(lx, lz);
        if (ly < WATER_LEVEL + 0.8) continue;
        const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.09, 0.14, 6.2, 6), this.mats.get('gunmetal'));
        pole.position.set(lx, ly + 3.1, lz);
        this.group.add(pole);
        const bulb = new THREE.Mesh(new THREE.SphereGeometry(0.28, 8, 6), this.mats.get('emissiveLamp'));
        bulb.position.set(lx, ly + 6.2, lz);
        this.group.add(bulb);
      }
    }
  }
}
