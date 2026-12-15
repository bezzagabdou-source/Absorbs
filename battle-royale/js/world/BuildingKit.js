import * as THREE from 'three';
import { SURFACE, GULAG_CENTER } from '../core/Constants.js';
import { SeededRNG } from '../core/MathUtils.js';
import { POIS, GULAG_ARENA_SIZE } from '../data/POIData.js';
import { terrainMath } from './TerrainMath.js';

/**
 * Modular architectural kit and procedural composers for all 14 unique POIs
 * plus the elevated Gulag 1v1 duel arena.
 * Builds enterable multi-story structures with interactive opening doors, window frames,
 * penetrable glass panes, interior stairs, rooftop access ladders, furniture, cover points,
 * buy stations, and weighted loot spawn markers.
 */
export class BuildingKit {
  constructor(scene, mats, physics) {
    this.scene = scene;
    this.mats = mats;
    this.physics = physics;
    this.root = new THREE.Group();
    this.root.name = 'BuildingsAndPOIs';
    this.scene.add(this.root);

    this.doors = []; // Interactive door records
    this.ladders = []; // Ladder climb volumes
    this.lootSpawns = []; // { x, y, z, tier, kind: 'floor'|'crate'|'locker' }
    this.coverPoints = []; // { x, y, z, radius } for AI tactical cover
    this.buyStations = []; // { x, y, z, mesh }
    this.sniperSpots = []; // Rooftops & watchtowers for sniper AI
    this.beaconLight = null;
    this.rng = new SeededRNG(0xB11D19);

    this._sharedBox = new THREE.BoxGeometry(1, 1, 1);
    this._sharedCyl = new THREE.CylinderGeometry(0.5, 0.5, 1, 12);
    this._sharedCone = new THREE.ConeGeometry(0.5, 1, 12);
  }

  _addPart(group, matKey, x, y, z, sx, sy, sz, surface = SURFACE.CONCRETE, addCollider = true, opts = {}) {
    const mesh = new THREE.Mesh(this._sharedBox, this.mats.get(matKey));
    mesh.position.set(x, y, z);
    mesh.scale.set(sx, sy, sz);
    mesh.castShadow = opts.castShadow ?? true;
    mesh.receiveShadow = opts.receiveShadow ?? true;
    if (opts.ry) mesh.rotation.y = opts.ry;
    group.add(mesh);

    if (addCollider) {
      // Transform local AABB into world space assuming group has position & rotation.y
      const cos = Math.cos(group.rotation.y);
      const sin = Math.sin(group.rotation.y);
      const wx = group.position.x + x * cos + z * sin;
      const wz = group.position.z - x * sin + z * cos;
      const wy = group.position.y + y;
      // Rotate half extents conservatively for clean axis-aligned collision or store rotated
      const rot = (group.rotation.y || 0) + (opts.ry || 0);
      const rCos = Math.abs(Math.cos(rot));
      const rSin = Math.abs(Math.sin(rot));
      const hx = (sx * rCos + sz * rSin) * 0.5;
      const hz = (sx * rSin + sz * rCos) * 0.5;
      const col = this.physics.addBoxCollider(wx, wy, wz, hx, sy * 0.5, hz, surface, {
        isPenetrable: surface === SURFACE.WOOD || surface === SURFACE.GLASS || surface === SURFACE.METAL,
        isStair: !!opts.isStair,
      });
      mesh.userData.colliderId = col.id;
    }
    return mesh;
  }

  _addDoor(group, x, y, z, width, height, matKey = 'woodDark', hingeSide = -1) {
    const pivot = new THREE.Group();
    pivot.position.set(x + (hingeSide * width * 0.5), y, z);
    group.add(pivot);

    const mesh = new THREE.Mesh(this._sharedBox, this.mats.get(matKey));
    mesh.position.set(-hingeSide * width * 0.5, height * 0.5, 0);
    mesh.scale.set(width, height, 0.14);
    mesh.castShadow = true;
    mesh.receiveShadow = true;
    pivot.add(mesh);

    // Handle accent
    const handle = new THREE.Mesh(this._sharedBox, this.mats.get('paintedMetal'));
    handle.position.set(-hingeSide * width * 0.85, height * 0.46, 0.09);
    handle.scale.set(0.14, 0.05, 0.08);
    pivot.add(handle);

    const cos = Math.cos(group.rotation.y);
    const sin = Math.sin(group.rotation.y);
    const wx = group.position.x + x * cos + z * sin;
    const wz = group.position.z - x * sin + z * cos;
    const wy = group.position.y + y + height * 0.5;

    const rCos = Math.abs(Math.cos(group.rotation.y));
    const rSin = Math.abs(Math.sin(group.rotation.y));
    const col = this.physics.addBoxCollider(wx, wy, wz, (width * rCos + 0.18 * rSin) * 0.5, height * 0.5, (width * rSin + 0.18 * rCos) * 0.5, SURFACE.WOOD, { isDoor: true, isPenetrable: true });

    const door = {
      id: this.doors.length + 1,
      pivot,
      mesh,
      x: wx, y: wy, z: wz,
      open: false,
      angle: 0,
      targetAngle: 0,
      hingeSide,
      collider: col,
    };
    this.doors.push(door);
    return door;
  }

  _addLadder(group, x, yBase, z, height) {
    // Two rails + rungs
    this._addPart(group, 'rustedMetal', x - 0.25, yBase + height * 0.5, z, 0.06, height, 0.06, SURFACE.METAL, false);
    this._addPart(group, 'rustedMetal', x + 0.25, yBase + height * 0.5, z, 0.06, height, 0.06, SURFACE.METAL, false);
    const steps = Math.max(3, Math.floor(height / 0.42));
    for (let i = 1; i <= steps; i++) {
      this._addPart(group, 'rustedMetal', x, yBase + i * 0.42, z, 0.52, 0.04, 0.05, SURFACE.METAL, false);
    }
    const cos = Math.cos(group.rotation.y);
    const sin = Math.sin(group.rotation.y);
    const wx = group.position.x + x * cos + z * sin;
    const wz = group.position.z - x * sin + z * cos;
    this.ladders.push({ x: wx, yMin: group.position.y + yBase, yMax: group.position.y + yBase + height, z: wz, radius: 1.15 });
  }

  _regLoot(group, lx, ly, lz, tier, kind = 'floor') {
    const cos = Math.cos(group.rotation.y);
    const sin = Math.sin(group.rotation.y);
    this.lootSpawns.push({
      x: group.position.x + lx * cos + lz * sin,
      y: group.position.y + ly,
      z: group.position.z - lx * sin + lz * cos,
      tier, kind,
    });
  }

  _regCover(group, lx, ly, lz) {
    const cos = Math.cos(group.rotation.y);
    const sin = Math.sin(group.rotation.y);
    this.coverPoints.push({
      x: group.position.x + lx * cos + lz * sin,
      y: group.position.y + ly,
      z: group.position.z - lx * sin + lz * cos,
    });
  }

  _addBuyStation(x, y, z) {
    const g = new THREE.Group();
    g.position.set(x, y, z);
    const base = new THREE.Mesh(this._sharedBox, this.mats.get('paintedOlive'));
    base.position.set(0, 0.8, 0);
    base.scale.set(1.4, 1.6, 0.9);
    base.castShadow = true;
    g.add(base);
    const screen = new THREE.Mesh(this._sharedBox, new THREE.MeshStandardMaterial({ color: 0x35c97a, emissive: 0x20a85b, emissiveIntensity: 1.4 }));
    screen.position.set(0, 1.12, 0.46);
    screen.scale.set(0.9, 0.5, 0.05);
    g.add(screen);
    this.root.add(g);
    this.physics.addBoxCollider(x, y + 0.8, z, 0.7, 0.8, 0.45, SURFACE.METAL, { isPenetrable: false });
    this.buyStations.push({ x, y, z, mesh: g });
  }

  /**
   * Builds an enterable modular building with ground foundation, doorways, windows,
   * interior stairs/ladder to upper floors and roof, furniture props, and loot spawns.
   */
  _buildModularBuilding(wx, wz, yaw, w, d, floors, style, tier) {
    const wy = terrainMath.getHeight(wx, wz);
    const g = new THREE.Group();
    g.position.set(wx, wy, wz);
    g.rotation.y = yaw;
    this.root.add(g);

    const fh = 3.5; // Floor height
    const wallT = 0.28;
    const wallMat = style.wallMat || 'concrete';
    const floorMat = style.floorMat || 'concreteDark';
    const roofMat = style.roofMat || 'concreteDark';
    const surface = style.surface || SURFACE.CONCRETE;

    // Foundation slab buried deep enough so slopes never expose underside gaps
    this._addPart(g, floorMat, 0, -0.75, 0, w + 0.6, 1.6, d + 0.6, surface, true);

    for (let f = 0; f < floors; f++) {
      const y0 = f * fh;
      // Floor / ceiling slab with small stairwell cutout on upper floors
      if (f > 0) {
        this._addPart(g, floorMat, -1.2, y0, 0, w - 2.4, 0.22, d, surface, true);
        this._addPart(g, floorMat, w * 0.5 - 1.2, y0, -d * 0.26, 2.4, 0.22, d * 0.48, surface, true);
      }

      // Front wall (+Z) with door opening on ground floor or windows above
      const doorW = 1.65;
      if (f === 0) {
        const sideW = (w - doorW) * 0.5;
        this._addPart(g, wallMat, -(doorW * 0.5 + sideW * 0.5), y0 + fh * 0.5, d * 0.5, sideW, fh, wallT, surface, true);
        this._addPart(g, wallMat, (doorW * 0.5 + sideW * 0.5), y0 + fh * 0.5, d * 0.5, sideW, fh, wallT, surface, true);
        this._addPart(g, wallMat, 0, y0 + 2.95, d * 0.5, doorW, fh - 2.4, wallT, surface, true);
        this._addDoor(g, 0, y0 + 0.05, d * 0.5, doorW - 0.08, 2.32, style.doorMat || 'woodDark', -1);
      } else {
        this._buildWindowWallZ(g, wallMat, surface, y0, fh, w, d * 0.5, wallT);
      }

      // Back wall (-Z) with window opening (or rear door on large structures)
      if (f === 0 && w >= 11) {
        const sideW = (w - doorW) * 0.5;
        this._addPart(g, wallMat, -(doorW * 0.5 + sideW * 0.5), y0 + fh * 0.5, -d * 0.5, sideW, fh, wallT, surface, true);
        this._addPart(g, wallMat, (doorW * 0.5 + sideW * 0.5), y0 + fh * 0.5, -d * 0.5, sideW, fh, wallT, surface, true);
        this._addPart(g, wallMat, 0, y0 + 2.95, -d * 0.5, doorW, fh - 2.4, wallT, surface, true);
        this._addDoor(g, 0, y0 + 0.05, -d * 0.5, doorW - 0.08, 2.32, style.doorMat || 'woodDark', 1);
      } else {
        this._buildWindowWallZ(g, wallMat, surface, y0, fh, w, -d * 0.5, wallT);
      }

      // Side walls (+X / -X) with windows
      this._buildWindowWallX(g, wallMat, surface, y0, fh, d, -w * 0.5, wallT);
      this._buildWindowWallX(g, wallMat, surface, y0, fh, d, w * 0.5, wallT);

      // Interior stair flight climbing along +X wall
      if (floors > 1 && f < floors) {
        const stairSteps = 8;
        for (let s = 0; s < stairSteps; s++) {
          const sy = y0 + ((s + 0.5) / stairSteps) * fh;
          const sz = d * 0.36 - (s / stairSteps) * (d * 0.52);
          this._addPart(g, 'concreteDark', w * 0.5 - 1.15, sy - 0.14, sz, 1.8, 0.28, 0.72, SURFACE.CONCRETE, true, { isStair: true });
        }
      }

      // Simple tactical furniture (tables / crates / cover)
      this._addPart(g, 'woodDark', -w * 0.25, y0 + 0.42, -d * 0.18, 1.7, 0.84, 0.8, SURFACE.WOOD, true);
      this._addPart(g, 'paintedOlive', -w * 0.28, y0 + 0.52, d * 0.16, 1.1, 1.04, 0.8, SURFACE.METAL, true);
      this._regLoot(g, -w * 0.25, y0 + 0.92, -d * 0.18, tier, 'floor');
      this._regLoot(g, w * 0.12, y0 + 0.25, 0, tier, f === 0 ? 'crate' : 'floor');
      if (this.rng.chance(0.55)) {
        this._regLoot(g, -w * 0.34, y0 + 0.25, -d * 0.34, tier, 'locker');
      }
    }

    // Flat walkable rooftop + parapet walls + exterior ladder access
    const roofY = floors * fh;
    this._addPart(g, roofMat, -0.7, roofY, 0, w - 1.2, 0.24, d + 0.2, surface, true);
    this._addPart(g, roofMat, w * 0.5 - 0.6, roofY, -d * 0.25, 1.4, 0.24, d * 0.52, surface, true);
    if (style.parapet !== false) {
      this._addPart(g, wallMat, 0, roofY + 0.55, d * 0.5, w + 0.2, 0.95, 0.24, surface, true);
      this._addPart(g, wallMat, 0, roofY + 0.55, -d * 0.5, w + 0.2, 0.95, 0.24, surface, true);
      this._addPart(g, wallMat, -w * 0.5, roofY + 0.55, 0, 0.24, 0.95, d, surface, true);
      this._addPart(g, wallMat, w * 0.5, roofY + 0.55, 0, 0.24, 0.95, d, surface, true);
    }

    // Exterior rooftop ladder on the right rear corner
    this._addLadder(g, w * 0.5 + 0.22, 0.05, d * 0.18, roofY + 0.1);
    this._regLoot(g, 0, roofY + 0.25, -d * 0.15, Math.min(3, tier + (floors >= 3 ? 1 : 0)), 'crate');
    if (floors >= 2) {
      this.sniperSpots.push({ x: wx, y: wy + roofY + 0.2, z: wz });
    }

    // Exterior cover corners
    this._regCover(g, -w * 0.5 - 1.4, 0.1, d * 0.4);
    this._regCover(g, w * 0.5 + 1.4, 0.1, -d * 0.4);
    return g;
  }

  _buildWindowWallZ(g, mat, surface, y0, fh, w, zPos, wallT) {
    const winW = Math.min(2.6, w * 0.28);
    const sideW = (w - winW) * 0.5;
    this._addPart(g, mat, -(winW * 0.5 + sideW * 0.5), y0 + fh * 0.5, zPos, sideW, fh, wallT, surface, true);
    this._addPart(g, mat, (winW * 0.5 + sideW * 0.5), y0 + fh * 0.5, zPos, sideW, fh, wallT, surface, true);
    this._addPart(g, mat, 0, y0 + 0.55, zPos, winW, 1.1, wallT, surface, true);
    this._addPart(g, mat, 0, y0 + 2.95, zPos, winW, 1.1, wallT, surface, true);
    // Penetrable window glass
    this._addPart(g, 'glass', 0, y0 + 1.75, zPos, winW - 0.1, 1.3, 0.06, SURFACE.GLASS, false, { castShadow: false });
  }

  _buildWindowWallX(g, mat, surface, y0, fh, d, xPos, wallT) {
    const winW = Math.min(2.2, d * 0.28);
    const sideW = (d - winW) * 0.5;
    this._addPart(g, mat, xPos, y0 + fh * 0.5, -(winW * 0.5 + sideW * 0.5), wallT, fh, sideW, surface, true);
    this._addPart(g, mat, xPos, y0 + fh * 0.5, (winW * 0.5 + sideW * 0.5), wallT, fh, sideW, surface, true);
    this._addPart(g, mat, xPos, y0 + 0.55, 0, wallT, 1.1, winW, surface, true);
    this._addPart(g, mat, xPos, y0 + 2.95, 0, wallT, 1.1, winW, surface, true);
    this._addPart(g, 'glass', xPos, y0 + 1.75, 0, 0.06, 1.3, winW - 0.1, SURFACE.GLASS, false, { castShadow: false });
  }

  _buildHangar(wx, wz, yaw, w, d, h, matKey, tier) {
    const wy = terrainMath.getHeight(wx, wz);
    const g = new THREE.Group();
    g.position.set(wx, wy, wz);
    g.rotation.y = yaw;
    this.root.add(g);

    this._addPart(g, 'concreteDark', 0, -0.5, 0, w + 0.8, 1.2, d + 0.8, SURFACE.CONCRETE, true);
    this._addPart(g, matKey, -w * 0.5, h * 0.5, 0, 0.35, h, d, SURFACE.METAL, true);
    this._addPart(g, matKey, w * 0.5, h * 0.5, 0, 0.35, h, d, SURFACE.METAL, true);
    this._addPart(g, matKey, 0, h, 0, w + 0.6, 0.45, d + 0.4, SURFACE.METAL, true);
    this._addPart(g, matKey, 0, h * 0.5, -d * 0.5, w, h, 0.35, SURFACE.METAL, true);
    // Open front doors flank
    this._addPart(g, 'paintedOlive', -w * 0.38, h * 0.5, d * 0.5, w * 0.24, h, 0.25, SURFACE.METAL, true);
    this._addPart(g, 'paintedOlive', w * 0.38, h * 0.5, d * 0.5, w * 0.24, h, 0.25, SURFACE.METAL, true);
    // Crates & loot inside
    this._addPart(g, 'woodDark', -w * 0.2, 0.9, -d * 0.2, 2.2, 1.8, 2.2, SURFACE.WOOD, true);
    this._addPart(g, 'corrugatedOrange', w * 0.22, 1.2, -d * 0.12, 2.5, 2.4, 5.5, SURFACE.METAL, true);
    this._regLoot(g, 0, 0.25, -d * 0.22, tier, 'crate');
    this._regLoot(g, -w * 0.25, 0.25, d * 0.18, tier, 'floor');
    this._regLoot(g, w * 0.28, 0.25, d * 0.2, tier, 'floor');
  }

  _buildContainer(wx, wz, yaw, colorMat, stacked = false, tier = 3) {
    const wy = terrainMath.getHeight(wx, wz);
    const g = new THREE.Group();
    g.position.set(wx, wy, wz);
    g.rotation.y = yaw;
    this.root.add(g);
    this._addPart(g, colorMat, 0, 1.3, 0, 2.6, 2.6, 6.2, SURFACE.METAL, true);
    if (stacked) {
      this._addPart(g, this.rng.pick(['corrugatedBlue', 'corrugatedRed', 'corrugatedOrange', 'corrugatedGreen']), 0, 3.9, 0.2, 2.6, 2.6, 6.2, SURFACE.METAL, true);
    }
    this._regCover(g, 0, 0.1, 4.0);
    if (this.rng.chance(0.45)) this._regLoot(g, 2.0, 0.25, 0, tier, 'floor');
  }

  _buildCoolingTower(wx, wz, radius, height) {
    const wy = terrainMath.getHeight(wx, wz);
    const g = new THREE.Group();
    g.position.set(wx, wy, wz);
    // Hyperbolic silhouette built from lathe profile
    const pts = [];
    for (let i = 0; i <= 10; i++) {
      const t = i / 10;
      const r = radius * (1.0 - 0.34 * Math.sin(t * Math.PI * 0.85) + 0.06 * t);
      pts.push(new THREE.Vector2(r, t * height));
    }
    const geo = new THREE.LatheGeometry(pts, 24);
    const towerMat = this.mats.get('concrete').clone();
    towerMat.side = THREE.DoubleSide;
    const mesh = new THREE.Mesh(geo, towerMat);
    mesh.castShadow = true;
    mesh.receiveShadow = true;
    g.add(mesh);
    this.root.add(g);
    this.physics.addBoxCollider(wx, wy + height * 0.5, wz, radius * 0.72, height * 0.5, radius * 0.72, SURFACE.CONCRETE, { isPenetrable: false });
  }

  /**
   * Composes all 14 unique POIs + Gulag arena deterministically.
   */
  buildAllPOIs() {
    for (const poi of POIS) {
      this.rng = new SeededRNG(0x102030 ^ poi.x ^ (poi.z << 3));
      const baseY = poi.targetHeight;

      if (poi.kind === 'city') {
        // DOWNTOWN CORE: 9 multi-story enterable high/mid-rises + street grid
        const offsets = [
          [-56, -50, 14, 12, 4], [0, -56, 16, 12, 3], [58, -48, 13, 13, 4],
          [-62, 6, 12, 14, 3], [0, 4, 18, 14, 5], [60, 8, 14, 12, 3],
          [-50, 58, 13, 12, 2], [4, 62, 15, 11, 3], [56, 56, 12, 12, 2],
        ];
        offsets.forEach(([ox, oz, w, d, fl], i) => {
          this._buildModularBuilding(poi.x + ox, poi.z + oz, (i % 2) * Math.PI * 0.5, w, d, fl, {
            wallMat: i % 3 === 0 ? 'concrete' : i % 3 === 1 ? 'brick' : 'concreteDark',
            floorMat: 'tiles', roofMat: 'concreteDark', doorMat: 'paintedMetal',
          }, poi.tier);
        });
        this._addBuyStation(poi.x + 26, terrainMath.getHeight(poi.x + 26, poi.z + 24), poi.z + 24);
      } else if (poi.kind === 'military') {
        // FORT VALKYRIE: Barracks, command center, watchtowers, sandbag bunkers, perimeter fence
        this._buildModularBuilding(poi.x, poi.z, 0, 16, 12, 2, { wallMat: 'concreteDark', floorMat: 'concrete', roofMat: 'concreteDark', doorMat: 'paintedOlive' }, 3);
        this._buildModularBuilding(poi.x - 42, poi.z - 28, 0, 15, 8, 1, { wallMat: 'paintedOlive', floorMat: 'concrete', roofMat: 'corrugated', surface: SURFACE.METAL }, 3);
        this._buildModularBuilding(poi.x + 42, poi.z - 28, 0, 15, 8, 1, { wallMat: 'paintedOlive', floorMat: 'concrete', roofMat: 'corrugated', surface: SURFACE.METAL }, 3);
        this._buildHangar(poi.x - 36, poi.z + 44, 0, 18, 22, 9, 'corrugatedGreen', 3);
        this._buildHangar(poi.x + 36, poi.z + 44, 0, 18, 22, 9, 'corrugatedGreen', 3);
        // 4 Guard watchtowers with sniper positions
        [[-82, -78], [82, -78], [-82, 78], [82, 78]].forEach(([ox, oz]) => {
          const g = new THREE.Group();
          const tx = poi.x + ox, tz = poi.z + oz;
          const ty = terrainMath.getHeight(tx, tz);
          g.position.set(tx, ty, tz);
          this.root.add(g);
          this._addPart(g, 'rustedMetal', -1.8, 4, -1.8, 0.35, 8, 0.35, SURFACE.METAL, true);
          this._addPart(g, 'rustedMetal', 1.8, 4, -1.8, 0.35, 8, 0.35, SURFACE.METAL, true);
          this._addPart(g, 'rustedMetal', -1.8, 4, 1.8, 0.35, 8, 0.35, SURFACE.METAL, true);
          this._addPart(g, 'rustedMetal', 1.8, 4, 1.8, 0.35, 8, 0.35, SURFACE.METAL, true);
          this._addPart(g, 'concreteDark', 0, 8.1, 0, 4.6, 0.35, 4.6, SURFACE.CONCRETE, true);
          this._addPart(g, 'paintedOlive', 0, 8.9, 2.2, 4.6, 1.1, 0.2, SURFACE.METAL, true);
          this._addLadder(g, 0, 0, 2.35, 8.2);
          this._regLoot(g, 0, 8.5, 0, 3, 'crate');
          this.sniperSpots.push({ x: tx, y: ty + 8.3, z: tz });
        });
        this._addBuyStation(poi.x + 18, terrainMath.getHeight(poi.x + 18, poi.z + 18), poi.z + 18);
      } else if (poi.kind === 'airfield') {
        // IRONWING AIRFIELD: 400m asphalt runway, 3 hangars, ATC tower
        const rw = new THREE.Mesh(this._sharedBox, this.mats.get('asphalt'));
        rw.position.set(poi.x, baseY + 0.08, poi.z);
        rw.scale.set(390, 0.2, 42);
        rw.receiveShadow = true;
        this.root.add(rw);
        [-95, -20, 55].forEach((ox) => {
          this._buildHangar(poi.x + ox, poi.z - 52, 0, 22, 26, 10.5, 'corrugated', 3);
        });
        // ATC Control Tower
        this._buildModularBuilding(poi.x + 115, poi.z - 48, 0, 9, 9, 4, { wallMat: 'concrete', floorMat: 'tiles', roofMat: 'paintedMetal' }, 3);
        this._addBuyStation(poi.x + 18, terrainMath.getHeight(poi.x + 18, poi.z - 32), poi.z - 32);
      } else if (poi.kind === 'port') {
        // HARBOR PORT: Shipping container maze, warehouses, 2 gantry cranes
        const cols = ['corrugatedBlue', 'corrugatedRed', 'corrugatedGreen', 'corrugatedOrange'];
        for (let r = 0; r < 4; r++) {
          for (let c = 0; c < 5; c++) {
            this._buildContainer(poi.x - 56 + c * 22, poi.z - 42 + r * 18, 0, cols[(r + c) % cols.length], this.rng.chance(0.55), 3);
          }
        }
        this._buildHangar(poi.x - 20, poi.z - 84, Math.PI * 0.5, 18, 28, 8.5, 'corrugatedBlue', 3);
        // Gantry cranes
        [-45, 38].forEach((ox) => {
          const g = new THREE.Group();
          g.position.set(poi.x + ox, terrainMath.getHeight(poi.x + ox, poi.z + 52), poi.z + 52);
          this.root.add(g);
          this._addPart(g, 'paintedYellow', -6, 13, 0, 1.4, 26, 1.4, SURFACE.METAL, true);
          this._addPart(g, 'paintedYellow', 6, 13, 0, 1.4, 26, 1.4, SURFACE.METAL, true);
          this._addPart(g, 'paintedYellow', 0, 25, 0, 32, 2.2, 2.8, SURFACE.METAL, true);
          this._addLadder(g, -6, 0, 0.9, 25.2);
        });
        this._addBuyStation(poi.x + 56, terrainMath.getHeight(poi.x + 56, poi.z - 22), poi.z - 22);
      } else if (poi.kind === 'suburb') {
        // OAKRIDGE SUBURB: 8 two-story enterable houses
        [
          [-54, -44, 0], [0, -48, 0.1], [54, -42, -0.05],
          [-58, 12, Math.PI * 0.5], [56, 10, -Math.PI * 0.5],
          [-46, 56, Math.PI], [8, 52, Math.PI], [56, 54, Math.PI],
        ].forEach(([ox, oz, ry], i) => {
          this._buildModularBuilding(poi.x + ox, poi.z + oz, ry, 10.5, 9, i % 2 === 0 ? 2 : 1, {
            wallMat: i % 3 === 0 ? 'brickRed' : i % 3 === 1 ? 'wood' : 'concrete',
            roofMat: 'woodDark', floorMat: 'wood', surface: SURFACE.WOOD,
          }, 2);
        });
        this._addBuyStation(poi.x, terrainMath.getHeight(poi.x, poi.z), poi.z);
      } else if (poi.kind === 'farm') {
        // REDWOOD FARM: Red barns, concrete silos, farmhouse
        this._buildModularBuilding(poi.x, poi.z - 26, 0, 14, 20, 2, { wallMat: 'woodRed', roofMat: 'corrugated', floorMat: 'wood', surface: SURFACE.WOOD }, 1);
        this._buildModularBuilding(poi.x - 36, poi.z + 18, 0.4, 10, 9, 2, { wallMat: 'wood', roofMat: 'woodDark', floorMat: 'wood', surface: SURFACE.WOOD }, 1);
        this._buildModularBuilding(poi.x + 36, poi.z + 10, -0.2, 12, 10, 1, { wallMat: 'woodRed', roofMat: 'rustedMetal', floorMat: 'wood', surface: SURFACE.WOOD }, 1);
        // Grain silos
        [16, 26].forEach((ox) => {
          const sx = poi.x + ox, sz = poi.z - 24;
          const sy = terrainMath.getHeight(sx, sz);
          const silo = new THREE.Mesh(this._sharedCyl, this.mats.get('paintedMetal'));
          silo.position.set(sx, sy + 7.5, sz);
          silo.scale.set(7.5, 15, 7.5);
          silo.castShadow = true;
          this.root.add(silo);
          this.physics.addBoxCollider(sx, sy + 7.5, sz, 3.6, 7.5, 3.6, SURFACE.METAL, { isPenetrable: false });
        });
      } else if (poi.kind === 'radio') {
        // SENTINEL PEAK: Tall steel radio mast + comms bunker
        const g = new THREE.Group();
        g.position.set(poi.x, terrainMath.getHeight(poi.x, poi.z), poi.z);
        this.root.add(g);
        this._addPart(g, 'rustedMetal', 0, 34, 0, 1.4, 68, 1.4, SURFACE.METAL, true);
        this._addPart(g, 'corrugatedRed', 0, 56, 0, 2.2, 4, 2.2, SURFACE.METAL, false);
        const beacon = new THREE.Mesh(new THREE.SphereGeometry(1.1, 10, 8), new THREE.MeshBasicMaterial({ color: 0xff2b2b }));
        beacon.position.set(0, 69, 0);
        g.add(beacon);
        this.beaconLight = beacon;
        this._buildModularBuilding(poi.x + 18, poi.z + 12, 0.3, 10, 8, 1, { wallMat: 'concreteDark', roofMat: 'concreteDark' }, 3);
        this.sniperSpots.push({ x: poi.x + 18, y: terrainMath.getHeight(poi.x + 18, poi.z + 12) + 4, z: poi.z + 12 });
      } else if (poi.kind === 'powerplant') {
        // REACTOR GRID: Twin cooling towers, turbine hall, switchyard
        this._buildCoolingTower(poi.x - 42, poi.z - 22, 24, 52);
        this._buildCoolingTower(poi.x + 42, poi.z - 22, 24, 52);
        this._buildModularBuilding(poi.x, poi.z + 34, 0, 26, 14, 2, { wallMat: 'concrete', floorMat: 'concreteDark', roofMat: 'corrugated' }, 2);
        this._addBuyStation(poi.x - 24, terrainMath.getHeight(poi.x - 24, poi.z + 52), poi.z + 52);
      } else if (poi.kind === 'quarry') {
        // BASALT QUARRY: Crusher building, conveyor ramps, stacked boulders/blocks
        this._buildModularBuilding(poi.x - 48, poi.z - 32, 0.2, 16, 12, 3, { wallMat: 'rustedMetal', roofMat: 'corrugated', surface: SURFACE.METAL }, 2);
        this._buildContainer(poi.x + 42, poi.z + 24, 0.6, 'corrugatedOrange', true, 2);
        this._buildHangar(poi.x + 58, poi.z - 18, 1.2, 14, 18, 7.5, 'rustedMetal', 2);
        this._addBuyStation(poi.x - 20, terrainMath.getHeight(poi.x - 20, poi.z - 42), poi.z - 42);
      } else if (poi.kind === 'ruins') {
        // ASHEN RUINS: Crumbling stone cottages + central chapel
        this._buildModularBuilding(poi.x, poi.z, 0, 12, 18, 2, { wallMat: 'brick', roofMat: 'rock', floorMat: 'rock', surface: SURFACE.BRICK, parapet: false }, 2);
        [[-36, -24, 0.4], [38, -20, -0.3], [-32, 30, 0.8], [34, 32, -0.7]].forEach(([ox, oz, ry]) => {
          this._buildModularBuilding(poi.x + ox, poi.z + oz, ry, 9, 8, 1, { wallMat: 'brick', floorMat: 'rock', roofMat: 'woodDark', surface: SURFACE.BRICK }, 2);
        });
      } else if (poi.kind === 'lighthouse') {
        // CAPE BEACON: Red/white coastal lighthouse + boathouse + stone pier
        const lx = poi.x, lz = poi.z;
        const ly = terrainMath.getHeight(lx, lz);
        const tower = new THREE.Mesh(new THREE.CylinderGeometry(2.6, 4.4, 32, 16), this.mats.get('concrete'));
        tower.position.set(lx, ly + 16, lz);
        tower.castShadow = true;
        this.root.add(tower);
        const stripe = new THREE.Mesh(new THREE.CylinderGeometry(3.2, 3.6, 8, 16), this.mats.get('woodRed'));
        stripe.position.set(lx, ly + 20, lz);
        this.root.add(stripe);
        const lamp = new THREE.Mesh(new THREE.SphereGeometry(2.2, 12, 10), this.mats.get('emissiveLamp'));
        lamp.position.set(lx, ly + 33.5, lz);
        this.root.add(lamp);
        this.physics.addBoxCollider(lx, ly + 16, lz, 3.6, 16, 3.6, SURFACE.CONCRETE, { isPenetrable: false });
        this._buildModularBuilding(lx - 22, lz - 10, 0.5, 10, 8, 1, { wallMat: 'wood', floorMat: 'wood', roofMat: 'woodDark', surface: SURFACE.WOOD }, 1);
      } else if (poi.kind === 'station') {
        // GRAND DEPOT: Main ticket hall, covered rail platform, cargo train cars
        this._buildModularBuilding(poi.x, poi.z - 28, 0, 26, 12, 2, { wallMat: 'brickRed', floorMat: 'tiles', roofMat: 'concreteDark', surface: SURFACE.BRICK }, 2);
        // Train cars parked along east-west track
        [-38, -14, 10, 34].forEach((ox, i) => {
          this._buildContainer(poi.x + ox, poi.z + 2, Math.PI * 0.5, i % 2 === 0 ? 'corrugatedBlue' : 'rustedMetal', false, 2);
        });
        this._addBuyStation(poi.x + 28, terrainMath.getHeight(poi.x + 28, poi.z - 16), poi.z - 16);
      } else if (poi.kind === 'lumber') {
        // TIMBER MILL: Open sawmill shed + stacked log cabins
        this._buildHangar(poi.x, poi.z, 0.25, 14, 22, 7.5, 'woodDark', 1);
        this._buildModularBuilding(poi.x + 26, poi.z - 16, 0, 9, 8, 1, { wallMat: 'wood', roofMat: 'corrugated', floorMat: 'wood', surface: SURFACE.WOOD }, 1);
      } else if (poi.kind === 'observatory') {
        // CANYON ARRAY: White radar domes & research outpost
        [-28, 28].forEach((ox) => {
          const dx = poi.x + ox, dz = poi.z - 12;
          const dy = terrainMath.getHeight(dx, dz);
          const cyl = new THREE.Mesh(new THREE.CylinderGeometry(8.5, 9.2, 9, 18), this.mats.get('concrete'));
          cyl.position.set(dx, dy + 4.5, dz);
          cyl.castShadow = true;
          this.root.add(cyl);
          const dome = new THREE.Mesh(new THREE.SphereGeometry(8.6, 18, 12, 0, Math.PI * 2, 0, Math.PI * 0.5), this.mats.get('paintedMetal'));
          dome.position.set(dx, dy + 9, dz);
          dome.castShadow = true;
          this.root.add(dome);
          this.physics.addBoxCollider(dx, dy + 4.5, dz, 8, 4.5, 8, SURFACE.CONCRETE, { isPenetrable: false });
        });
        this._buildModularBuilding(poi.x, poi.z + 24, 0, 14, 10, 2, { wallMat: 'concrete', floorMat: 'tiles', roofMat: 'paintedMetal' }, 2);
        this._addBuyStation(poi.x + 18, terrainMath.getHeight(poi.x + 18, poi.z + 24), poi.z + 24);
      }
    }

    this._buildGulagArena();
  }

  /**
   * Sealed concrete 1v1 Gulag duel arena positioned high above the map center.
   */
  _buildGulagArena() {
    const g = new THREE.Group();
    g.position.set(GULAG_CENTER.x, GULAG_CENTER.y, GULAG_CENTER.z);
    this.root.add(g);
    const s = GULAG_ARENA_SIZE;
    this._addPart(g, 'concreteDark', 0, -0.5, 0, s, 1.0, s, SURFACE.CONCRETE, true);
    this._addPart(g, 'concrete', 0, 5.5, -s * 0.5, s, 12, 1.0, SURFACE.CONCRETE, true);
    this._addPart(g, 'concrete', 0, 5.5, s * 0.5, s, 12, 1.0, SURFACE.CONCRETE, true);
    this._addPart(g, 'concrete', -s * 0.5, 5.5, 0, 1.0, 12, s, SURFACE.CONCRETE, true);
    this._addPart(g, 'concrete', s * 0.5, 5.5, 0, 1.0, 12, s, SURFACE.CONCRETE, true);
    // Symmetrical shower-room style cover lanes
    this._addPart(g, 'brick', 0, 1.5, 0, 3.6, 3.0, 6.2, SURFACE.BRICK, true);
    this._addPart(g, 'concrete', -10, 1.2, -5, 4.5, 2.4, 1.2, SURFACE.CONCRETE, true);
    this._addPart(g, 'concrete', 10, 1.2, 5, 4.5, 2.4, 1.2, SURFACE.CONCRETE, true);
    this._addPart(g, 'concrete', -10, 1.2, 6, 1.2, 2.4, 4.5, SURFACE.CONCRETE, true);
    this._addPart(g, 'concrete', 10, 1.2, -6, 1.2, 2.4, 4.5, SURFACE.CONCRETE, true);
  }

  toggleDoor(door) {
    if (!door) return false;
    door.open = !door.open;
    door.targetAngle = door.open ? door.hingeSide * Math.PI * 0.52 : 0;
    // Toggle collider active state cleanly when opened
    door.collider.enabled = !door.open;
    return door.open;
  }

  getNearestDoor(x, y, z, maxDist = 2.8) {
    let best = null;
    let bestD = maxDist;
    for (let i = 0; i < this.doors.length; i++) {
      const d = this.doors[i];
      const dist = Math.hypot(x - d.x, y - d.y, z - d.z);
      if (dist < bestD) {
        bestD = dist;
        best = d;
      }
    }
    return best;
  }

  getLadderAt(x, y, z) {
    for (let i = 0; i < this.ladders.length; i++) {
      const l = this.ladders[i];
      if (y >= l.yMin - 0.5 && y <= l.yMax + 0.6) {
        if (Math.hypot(x - l.x, z - l.z) <= l.radius) return l;
      }
    }
    return null;
  }

  getNearestBuyStation(x, y, z, maxDist = 3.6) {
    let best = null;
    let bestD = maxDist;
    for (let i = 0; i < this.buyStations.length; i++) {
      const b = this.buyStations[i];
      const d = Math.hypot(x - b.x, y - b.y, z - b.z);
      if (d < bestD) {
        bestD = d;
        best = b;
      }
    }
    return best;
  }

  update(dt, time) {
    // Smoothly animate swinging doors
    for (let i = 0; i < this.doors.length; i++) {
      const d = this.doors[i];
      const diff = d.targetAngle - d.angle;
      if (Math.abs(diff) > 0.005) {
        d.angle += diff * Math.min(1, dt * 8.5);
        d.pivot.rotation.y = d.angle;
      }
    }
    // Pulse radio tower warning beacon
    if (this.beaconLight) {
      this.beaconLight.visible = Math.sin(time * 3.5) > -0.25;
    }
  }
}
