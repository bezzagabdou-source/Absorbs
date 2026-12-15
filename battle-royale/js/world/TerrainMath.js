import {
  WORLD_SEED, MAP_HALF, WATER_LEVEL, BIOME, SURFACE,
} from '../core/Constants.js';
import {
  Simplex2D, clamp, lerp, smoothstep, pointToSegment2D, samplePolyline,
} from '../core/MathUtils.js';
import {
  POIS, LAKE_DEF, RIVER_CONTROL_POINTS, ROAD_SEGMENTS, RAIL_CONTROL_POINTS,
} from '../data/POIData.js';

/**
 * Deterministic 4km x 4km terrain math shared identically across:
 * main thread, terrainWorker, navWorker, PhysicsWorld, PropsSystem, and MinimapRenderer.
 */
class TerrainEngine {
  constructor() {
    this.simplexA = new Simplex2D(WORLD_SEED);
    this.simplexB = new Simplex2D(WORLD_SEED ^ 0x4f1bbcdc);
    this.simplexC = new Simplex2D(WORLD_SEED ^ 0x2c1b3c6d);

    // Pre-sample river spline with interpolated widths
    this.riverSegs = this._buildRiverSegments();
    // Pre-sample roads & rail splines
    this.roadSegs = this._buildRoadSegments();
    this.railSegs = this._buildRailSegments();
    this.pois = POIS;
    this.lake = LAKE_DEF;
  }

  _buildRiverSegments() {
    const dense = [];
    const pts = RIVER_CONTROL_POINTS;
    for (let i = 0; i < pts.length - 1; i++) {
      const a = pts[i];
      const b = pts[i + 1];
      const p0 = pts[Math.max(0, i - 1)];
      const p3 = pts[Math.min(pts.length - 1, i + 2)];
      const steps = 6;
      for (let s = 0; s < steps; s++) {
        const t = s / steps;
        const t2 = t * t;
        const t3 = t2 * t;
        const x = 0.5 * ((2 * a.x) + (-p0.x + b.x) * t + (2 * p0.x - 5 * a.x + 4 * b.x - p3.x) * t2 + (-p0.x + 3 * a.x - 3 * b.x + p3.x) * t3);
        const z = 0.5 * ((2 * a.z) + (-p0.z + b.z) * t + (2 * p0.z - 5 * a.z + 4 * b.z - p3.z) * t2 + (-p0.z + 3 * a.z - 3 * b.z + p3.z) * t3);
        const w = lerp(a.width, b.width, t);
        dense.push({ x, z, width: w });
      }
    }
    dense.push({ ...pts[pts.length - 1] });

    const segs = [];
    for (let i = 0; i < dense.length - 1; i++) {
      const a = dense[i];
      const b = dense[i + 1];
      const maxW = Math.max(a.width, b.width) + 28;
      segs.push({
        ax: a.x, az: a.z, bx: b.x, bz: b.z, wa: a.width, wb: b.width,
        minX: Math.min(a.x, b.x) - maxW, maxX: Math.max(a.x, b.x) + maxW,
        minZ: Math.min(a.z, b.z) - maxW, maxZ: Math.max(a.z, b.z) + maxW,
      });
    }
    return segs;
  }

  _buildRoadSegments() {
    const segs = [];
    for (const r of ROAD_SEGMENTS) {
      const pts = r.points.map(([x, z]) => ({ x, z }));
      const sampled = samplePolyline(pts, 5);
      const pad = r.width + 14;
      for (let i = 0; i < sampled.length - 1; i++) {
        const a = sampled[i];
        const b = sampled[i + 1];
        segs.push({
          ax: a.x, az: a.z, bx: b.x, bz: b.z, width: r.width, type: r.type,
          minX: Math.min(a.x, b.x) - pad, maxX: Math.max(a.x, b.x) + pad,
          minZ: Math.min(a.z, b.z) - pad, maxZ: Math.max(a.z, b.z) + pad,
        });
      }
    }
    return segs;
  }

  _buildRailSegments() {
    const sampled = samplePolyline(RAIL_CONTROL_POINTS, 6);
    const segs = [];
    const pad = 16;
    for (let i = 0; i < sampled.length - 1; i++) {
      const a = sampled[i];
      const b = sampled[i + 1];
      segs.push({
        ax: a.x, az: a.z, bx: b.x, bz: b.z, width: 6.5,
        minX: Math.min(a.x, b.x) - pad, maxX: Math.max(a.x, b.x) + pad,
        minZ: Math.min(a.z, b.z) - pad, maxZ: Math.max(a.z, b.z) + pad,
      });
    }
    return segs;
  }

  getRiverInfo(x, z) {
    let bestDist = Infinity;
    let bestWidth = 30;
    for (let i = 0; i < this.riverSegs.length; i++) {
      const s = this.riverSegs[i];
      if (x < s.minX || x > s.maxX || z < s.minZ || z > s.maxZ) continue;
      const hit = pointToSegment2D(x, z, s.ax, s.az, s.bx, s.bz);
      if (hit.dist < bestDist) {
        bestDist = hit.dist;
        bestWidth = lerp(s.wa, s.wb, hit.t);
      }
    }
    return { dist: bestDist, width: bestWidth };
  }

  getLakeFactor(x, z) {
    const dx = (x - this.lake.x) / this.lake.rx;
    const dz = (z - this.lake.z) / this.lake.rz;
    const warp = this.simplexB.noise(x * 0.004, z * 0.004) * 0.14;
    const d = Math.hypot(dx, dz) + warp;
    if (d > 1.28) return 0;
    return 1 - smoothstep(0.68, 1.2, d);
  }

  getRoadInfo(x, z) {
    let bestDist = Infinity;
    let bestWidth = 0;
    let bestType = null;
    for (let i = 0; i < this.roadSegs.length; i++) {
      const s = this.roadSegs[i];
      if (x < s.minX || x > s.maxX || z < s.minZ || z > s.maxZ) continue;
      const hit = pointToSegment2D(x, z, s.ax, s.az, s.bx, s.bz);
      const norm = hit.dist - s.width * 0.5;
      if (norm < bestDist) {
        bestDist = norm;
        bestWidth = s.width;
        bestType = s.type;
      }
    }
    return { edgeDist: bestDist, width: bestWidth, type: bestType };
  }

  getRailDist(x, z) {
    let bestDist = Infinity;
    for (let i = 0; i < this.railSegs.length; i++) {
      const s = this.railSegs[i];
      if (x < s.minX || x > s.maxX || z < s.minZ || z > s.maxZ) continue;
      const hit = pointToSegment2D(x, z, s.ax, s.az, s.bx, s.bz);
      if (hit.dist < bestDist) bestDist = hit.dist;
    }
    return bestDist;
  }

  /**
   * Computes raw un-flattened terrain height from domain-warped Simplex fBm + ridged peaks
   * + hydraulic-erosion-style slope attenuation.
   */
  _sampleBaseHeight(x, z) {
    // Domain warping for natural geological flow lines
    const wx = x + this.simplexA.noise(x * 0.00055, z * 0.00055) * 185;
    const wz = z + this.simplexB.noise(x * 0.00055 + 17.3, z * 0.00055 - 11.7) * 185;

    // Island radial coastline mask with irregular peninsulas & coves
    const nx = x / (MAP_HALF * 0.91);
    const nz = z / (MAP_HALF * 0.91);
    const radial = Math.hypot(nx, nz);
    const coastNoise = this.simplexA.fbm(x * 0.0009, z * 0.0009, 3) * 0.16;
    const islandMask = 1.0 - smoothstep(0.68, 1.04, radial + coastNoise);

    // Continental base rolling hills
    const cont = (this.simplexA.fbm(wx * 0.00062, wz * 0.00062, 5, 2.0, 0.5) * 0.5 + 0.5);
    const hills = (this.simplexB.fbm(wx * 0.0021, wz * 0.0021, 4, 2.05, 0.48) * 0.5 + 0.5);
    const detail = this.simplexC.fbm(x * 0.0085, z * 0.0085, 2) * 1.65;

    // Mountain ridge belts: northern alpine range + central-east Sentinel peak + western quarry ridge
    const northMask = smoothstep(-500, -1450, z) * smoothstep(1850, 900, Math.abs(x));
    const ridgeNoise = this.simplexB.ridged(wx * 0.00092 + 5.1, wz * 0.00092 - 2.3, 4);
    const sentinelBoost = Math.exp(-((x - 680) ** 2 + (z + 130) ** 2) / (2 * 240 * 240)) * 68;
    const canyonEast = smoothstep(550, 1280, x) * smoothstep(-800, 350, -Math.abs(z + 120));

    // Hydraulic-erosion-style smoothing (attenuates sharp micro-peaks on lower valleys)
    let h = 4.5 + cont * 26.0 + hills * 11.5 * (0.45 + cont * 0.55) + detail * clamp(cont + 0.2, 0.2, 1.0);
    // Add northern mountain spine
    h += ridgeNoise * northMask * 118.0;
    // Add dramatic canyon mesas in the east
    if (canyonEast > 0.01) {
      const mesaRaw = this.simplexC.fbm(x * 0.0014, z * 0.0014, 3) * 0.5 + 0.5;
      const terrace = Math.floor(mesaRaw * 5) / 5 + smoothstep(0.15, 0.85, (mesaRaw * 5) % 1) * 0.2;
      h += terrace * canyonEast * 42.0;
    }
    h += sentinelBoost;

    // Gentle slope flattening around mid-altitude plains (erosion deposition feel)
    const valleySmooth = smoothstep(26, 8, h);
    h = lerp(h, 11.5 + hills * 4.5, valleySmooth * 0.22);

    // Blend seamlessly to ocean seabed at perimeter
    const seabed = -24.0 + this.simplexC.noise(x * 0.003, z * 0.003) * 4.0;
    h = lerp(seabed, h, islandMask);

    return h;
  }

  /**
   * Returns exact ground height (meters) including rivers, lake, POI pads, and subtle road smoothing.
   */
  getHeight(x, z) {
    let h = this._sampleBaseHeight(x, z);

    // Carve lake basin smoothly
    const lakeF = this.getLakeFactor(x, z);
    if (lakeF > 0) {
      h = lerp(h, WATER_LEVEL - this.lake.depth, lakeF);
    }

    // Carve winding river channel
    const river = this.getRiverInfo(x, z);
    if (river.dist < river.width + 24) {
      const bank = 1.0 - smoothstep(river.width * 0.42, river.width * 0.5 + 22, river.dist);
      const bed = WATER_LEVEL - 4.8 - smoothstep(river.width * 0.5, 0, river.dist) * 2.2;
      h = lerp(h, bed, bank * 0.96);
    }

    // Blend POI flattened pads so modular buildings sit cleanly on ground
    for (let i = 0; i < this.pois.length; i++) {
      const p = this.pois[i];
      const dx = x - p.x;
      const dz = z - p.z;
      const outer = p.radius + p.blendRadius;
      if (Math.abs(dx) > outer || Math.abs(dz) > outer) continue;
      const d = Math.hypot(dx, dz);
      if (d < outer) {
        const w = 1.0 - smoothstep(p.radius * 0.72, outer, d);
        if (p.id === 'quarry' && d < 92) {
          // Stepped excavation pit inside Quarry
          const step = Math.floor(clamp(1 - d / 92, 0, 1) * 4) * 3.8;
          h = lerp(h, p.targetHeight - step, w);
        } else {
          h = lerp(h, p.targetHeight, w);
        }
      }
    }

    return h;
  }

  /**
   * Computes terrain surface normal via central finite differences.
   */
  getNormal(x, z, eps = 1.5) {
    const hL = this.getHeight(x - eps, z);
    const hR = this.getHeight(x + eps, z);
    const hD = this.getHeight(x, z - eps);
    const hU = this.getHeight(x, z + eps);
    const nx = hL - hR;
    const ny = 2 * eps;
    const nz = hD - hU;
    const inv = 1 / Math.hypot(nx, ny, nz);
    return { x: nx * inv, y: ny * inv, z: nz * inv };
  }

  getSlope(x, z) {
    const n = this.getNormal(x, z, 2.0);
    return 1.0 - clamp(n.y, 0, 1);
  }

  getMoisture(x, z) {
    const base = this.simplexC.fbm(x * 0.0007 + 41.2, z * 0.0007 - 19.8, 3) * 0.5 + 0.5;
    // Eastern desert is drier, southern marsh & riverbanks are wetter
    const desertDry = smoothstep(420, 1300, x) * 0.58;
    const river = this.getRiverInfo(x, z);
    const riverWet = river.dist < river.width + 130 ? (1 - river.dist / (river.width + 130)) * 0.45 : 0;
    const lakeWet = this.getLakeFactor(x, z) * 0.45;
    return clamp(base - desertDry + riverWet + lakeWet, 0, 1);
  }

  /**
   * Classifies biome ID at world coordinate (x, z).
   */
  getBiome(x, z, preHeight = null, preSlope = null) {
    const h = preHeight !== null ? preHeight : this.getHeight(x, z);
    const slope = preSlope !== null ? preSlope : this.getSlope(x, z);
    const moist = this.getMoisture(x, z);

    if (h < WATER_LEVEL - 0.6) return BIOME.OCEAN;
    if (h < WATER_LEVEL + 3.2) return BIOME.BEACH;
    if (h > 82 || (h > 64 && slope < 0.25 && z < -200)) return BIOME.SNOW;
    if (h > 48 || slope > 0.34) return BIOME.MOUNTAIN;

    // Eastern desert/canyon belt
    if (x > 620 && z > -650 && z < 480 && moist < 0.48) return BIOME.DESERT_CANYON;
    // Southern marsh/swamp around lower lake and river mouth
    if (z > 650 && x > -180 && x < 760 && h < 12.5 && moist > 0.52) return BIOME.SWAMP;
    // Northern & western pine forests
    if ((z < -260 || x < -550) && moist > 0.44) return BIOME.PINE_FOREST;
    if (moist > 0.56) return BIOME.DECIDUOUS_FOREST;
    return BIOME.GRASSLAND;
  }

  /**
   * Surface material ID for footsteps, bullet impacts, decals.
   */
  getSurfaceAt(x, z) {
    const h = this.getHeight(x, z);
    if (h < WATER_LEVEL + 0.15) return SURFACE.WATER;
    const road = this.getRoadInfo(x, z);
    if (road.edgeDist < 0.2) return road.type === 'asphalt' ? SURFACE.ASPHALT : SURFACE.DIRT;
    const biome = this.getBiome(x, z, h);
    if (biome === BIOME.BEACH || biome === BIOME.DESERT_CANYON) return SURFACE.SAND;
    if (biome === BIOME.SNOW) return SURFACE.SNOW;
    if (biome === BIOME.MOUNTAIN) return SURFACE.ROCK;
    if (biome === BIOME.SWAMP) return SURFACE.MUD;
    return SURFACE.GRASS;
  }

  /**
   * Returns 6-channel terrain splat weights summing to 1.0:
   * [grass, dirt, sand, rock, snow, asphalt/mud] encoded as two vec3/RGBA colors.
   */
  getSplatWeights(x, z, h, slope) {
    const moist = this.getMoisture(x, z);
    const road = this.getRoadInfo(x, z);
    const noiseVar = this.simplexA.noise(x * 0.015, z * 0.015) * 0.1;

    let grass = 0;
    let dirt = 0;
    let sand = 0;
    let rock = 0;
    let snow = 0;
    let asphalt = 0;

    // Elevation & biome base weights
    const sandShore = 1.0 - smoothstep(WATER_LEVEL - 0.5, WATER_LEVEL + 4.8, h);
    const desertFactor = smoothstep(520, 1080, x) * smoothstep(580, 180, Math.abs(z + 120));
    sand = clamp(sandShore + desertFactor * (1.0 - smoothstep(42, 68, h)) * 0.9, 0, 1);

    const snowFactor = smoothstep(58, 78, h + noiseVar * 12) * (1.0 - smoothstep(0.32, 0.52, slope));
    snow = clamp(snowFactor, 0, 1);

    const rockFactor = smoothstep(0.16, 0.34, slope + noiseVar * 0.08) + smoothstep(38, 62, h) * 0.55;
    rock = clamp(rockFactor * (1.0 - snow * 0.85), 0, 1);

    const swampMud = smoothstep(650, 950, z) * (1.0 - smoothstep(6, 15, h)) * smoothstep(0.45, 0.72, moist);
    dirt = clamp(swampMud * 0.7 + (1 - moist) * 0.25 + smoothstep(0.12, 0.26, slope) * 0.3, 0, 1);

    grass = clamp((1.0 - sand) * (1.0 - snow) * (1.0 - rock * 0.8) * (1.0 - desertFactor * 0.85), 0, 1);

    // Asphalt / dirt roads carved crisply into splat weights
    if (road.edgeDist < 2.2) {
      const roadW = 1.0 - smoothstep(-0.2, 2.0, road.edgeDist);
      if (road.type === 'asphalt') {
        asphalt = roadW;
        grass *= (1 - roadW);
        dirt *= (1 - roadW);
        sand *= (1 - roadW);
        rock *= (1 - roadW);
      } else {
        dirt = Math.max(dirt, roadW);
        grass *= (1 - roadW * 0.88);
      }
    }

    // Airfield concrete/asphalt runway pad override
    const afDx = x - 920;
    const afDz = z + 860;
    if (Math.abs(afDx) < 205 && Math.abs(afDz) < 26) {
      asphalt = 1; grass = 0; dirt = 0; sand = 0; rock = 0; snow = 0;
    }

    const sum = grass + dirt + sand + rock + snow + asphalt || 1;
    return [grass / sum, dirt / sum, sand / sum, rock / sum, snow / sum, asphalt / sum];
  }
}

export const terrainMath = new TerrainEngine();
