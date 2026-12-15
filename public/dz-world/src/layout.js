/* DZ World — layout.js
 * The city skeleton: everything that decides WHERE things are (pure math, no rendering).
 * 11 districts split over the world, an AABB collider list, road strips and a procedural
 * map renderer shared by the minimap + the big map.
 *
 * Coordinates: x east, z south. Player spawns at (0, 0) — قلب العاصمة.
 */
import * as THREE from "three";
import { clamp, hash2, hashPick, randRange } from "./utils.js";

export const WORLD = {
  seed: 1962,            // 5 July 1962 — independence
  half: 520,             // world spans [-520, 520] on x and z
  floorY: 0,
  buildLimit: 1300,      // max building instances
  carCount: 26,
  tramStops: 6,
};

/** Ground palette by zone — semi-arid Algeria */
export const ZONES = [
  { id: "coast",  y0: 0,    y1: 0.50, name: "الساحل",      color: "#6f8f5a" },
  { id: "hill",   y0: 0.50, y1: 0.72, name: "التلال",      color: "#7d8a4e" },
  { id: "steppe", y0: 0.72, y1: 0.86, name: "السهوب",      color: "#9c8f5a" },
  { id: "sahara", y0: 0.86, y1: 1.01, name: "الصحراء",     color: "#c9a25c" },
];

export function zoneAt(elev) {
  for (const z of ZONES) if (elev >= z.y0 && elev < z.y1) return z;
  return ZONES[ZONES.length - 1];
}

/** 11 districts — centres chosen so every spot of the map is within ~260 m of one */
export const DISTRICTS = [
  { id: "central", name: "قلب العاصمة",       fr: "ALGER CENTRE",     x: 0,    z: 0,    r: 92,  style: "capital",  land: "mixed",   dense: 1.0,  landmark: "المقام",      tag: "أبراج الجزائر العاصمة وواجهة الخليج" },
  { id: "maqam",   name: "مقام الشهيد",        fr: "MAQAM ECHAHID",    x: 150,  z: -45,  r: 78,  style: "maqam",    land: "public",  dense: 0.35, landmark: "مقام الشهيد",  tag: "نصب الشهيد التذكاري — 3 أوراق نخيل مفتوحة على السماء" },
  { id: "casbah",  name: "القصبة",             fr: "LA CASBAH",        x: -95,  z: 55,   r: 68,  style: "casbah",   land: "slope",   dense: 1.15, landmark: "قصر الداي",    tag: "أزقة ضيقة بيضاء وذهبية على المنحدر — قلب العاصمة التاريخي" },
  { id: "bab",     name: "باب الوادي",          fr: "BAB EL OUED",      x: -160, z: -100, r: 66,  style: "medina",   land: "mixed",   dense: 1.1,  landmark: "ساحة الشهداء", tag: "سوق شعبي وأزقة عتيقة على الواجهة" },
  { id: "hydra",   name: "حيدرة",              fr: "HYDRA",            x: 55,   z: -170, r: 66,  style: "modern",   land: "hill",    dense: 0.85, landmark: "أبراج حيدرة",  tag: "أبراج إدارية وحدائق — هضبة حيدرة" },
  { id: "oran",    name: "وهران",              fr: "ORAN",             x: 205,  z: 135,  r: 72,  style: "oran",     land: "mixed",   dense: 0.95, landmark: "مسرح وهران",   tag: "الباهية — واجهة بحرية ومسرح ومقاهي" },
  { id: "tlemcen", name: "تلمسان",             fr: "TLEMCEN",          x: -265, z: 170,  r: 68,  style: "andalus",  land: "hill",    dense: 0.85, landmark: "مسجد سيدي بومدين", tag: "لؤلؤة المغرب العربي — فن العمارة الأندلسية" },
  { id: "constantine", name: "قسنطينة",        fr: "CONSTANTINE",      x: 165,  z: -235, r: 66,  style: "bridge",   land: "gorge",   dense: 0.9,  landmark: "جسر سيدي مسيد", tag: "مدينة الجسور المعلّقة على الوادي" },
  { id: "ghardaia", name: "غرداية",            fr: "GHARDAIA",         x: -120, z: -255, r: 66,  style: "mzab",     land: "sahara",  dense: 0.8,  landmark: "سوق غرداية",   tag: "وادي مزاب — عمارة صحراوية وردية متدرجة" },
  { id: "tam",     name: "تمنراست",            fr: "TAMANRASSET",      x: 305,  z: 45,   r: 50,  style: "touareg",  land: "sahara",  dense: 0.35, landmark: "خيم الطوارق",  tag: "عاصمة الهقار — أزرق الطوارق وكثبان الرمل" },
  { id: "annaba",  name: "عنابة",              fr: "ANNABA",           x: 95,   z: 345,  r: 56,  style: "seaside",  land: "coast",   dense: 0.85, landmark: "كورنيش عنابة", tag: "بونة — شاطئ أخضر وغابات" },
  { id: "tizi",    name: "تيزي وزو",           fr: "TIZI OUZOU",       x: -345,  z: -20,  r: 58,  style: "kabyle",   land: "hill",    dense: 0.75, landmark: "قرية القبائل", tag: "قرى القبائل — منازل حجرية وسقوف قرميدية" },
  { id: "bejaia",  name: "بجاية",              fr: "BEJAIA",           x: 55,   z: 250,  r: 50,  style: "seaside",  land: "coast",   dense: 0.8,  landmark: "ميناء بجاية",   tag: "لؤلؤة الساحل — خليج ومرسى" },
];

/** Areas reserved for landmarks / plazas (buildings never spawn inside) — shared with landmarks.js */
export const RESERVED = [
  { id: "maqam", x: 150, z: -45, r: 44 },
  { id: "centralPlaza", x: 0, z: 0, r: 40 },
  { id: "fountainSW", x: -22, z: 22, r: 14 },
  { id: "towerA", x: -22, z: -22, r: 13 },
  { id: "towerB", x: 22, z: -22, r: 13 },
  { id: "towerC", x: 24, z: 24, r: 13 },
  { id: "cafe1", x: -31, z: 12.5, r: 4.5 },
  { id: "cafe2", x: -12.5, z: 12.5, r: 4.5 },
  { id: "cafe3", x: -31, z: 31.5, r: 4.5 },
  { id: "cafe4", x: -12.5, z: 31.5, r: 4.5 },
  { id: "arcadeSouth", x: -22, z: 44, r: 16 },
  { id: "casbahPalace", x: -77, z: 43, r: 13 },
  { id: "babSquare", x: -160, z: -100, r: 13 },
  { id: "hydraTowers", x: 63, z: -164, r: 15 },
  { id: "oranTheatre", x: 216, z: 129, r: 12 },
  { id: "tlemcenMosque", x: -271, z: 174, r: 15 },
  { id: "constBridges", x: 165, z: -235, r: 19 },
  { id: "constSchool", x: 183, z: -219, r: 12 },
  { id: "ghardaiaMarket", x: -116, z: -263, r: 13 },
  { id: "tamTents", x: 305, z: 45, r: 30 },
  { id: "annabaCorniche", x: 95, z: 320, r: 17 },
  { id: "bejaiaPort", x: 55, z: 268, r: 15 },
  { id: "tiziVillage", x: -345, z: -20, r: 15 },
];
export function isReserved(x, z, margin = 0) {
  for (const r of RESERVED) if (Math.hypot(x - r.x, z - r.z) < r.r + margin) return true;
  return false;
}

/** road segments: a main east-west boulevard + a north-south avenue + spokes */
export const ROADS = (() => {
  const W = [
    // main boulevard (east-west through centre)
    { x0: -470, z0: 0, x1: 470, z1: 0, w: 14, kind: "road" },
    // north-south avenue
    { x0: 0, z0: -470, x1: 0, z1: 470, w: 14, kind: "road" },
    // ring / outer loop
    { x0: -330, z0: -300, x1: 330, z1: -300, w: 10, kind: "road" },
    { x0: -330, z0: 300, x1: 330, z1: 300, w: 10, kind: "road" },
    { x0: -330, z0: -300, x1: -330, z1: 300, w: 10, kind: "road" },
    { x0: 330, z0: -300, x1: 330, z1: 300, w: 10, kind: "road" },
    // spokes to districts
    { x0: 0, z0: 0, x1: 150, z1: -45, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: -95, z1: 55, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: -160, z1: -100, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: 55, z1: -170, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: 205, z1: 135, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: -265, z1: 170, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: 165, z1: -235, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: -120, z1: -255, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: 305, z1: 45, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: 95, z1: 345, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: -345, z1: -20, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: 55, z1: 250, w: 8, kind: "road" },
    { x0: 0, z0: 0, x1: 150, z1: -45, w: 8, kind: "road" },
  ];
  // tram line: runs parallel to the two main axes
  const tram = [
    { x0: -12, z0: -300, x1: -12, z1: 300, w: 5, kind: "tram" },
    { x0: -300, z0: -12, x1: 300, z1: -12, w: 5, kind: "tram" },
  ];
  return [...W, ...tram];
})();

/** distance from point to segment, plus closest point */
export function segDist(px, pz, x0, z0, x1, z1) {
  const dx = x1 - x0, dz = z1 - z0;
  const len2 = dx * dx + dz * dz || 1e-6;
  let t = ((px - x0) * dx + (pz - z0) * dz) / len2;
  t = clamp(t, 0, 1);
  const cx = x0 + dx * t, cz = z0 + dz * t;
  return { d: Math.hypot(px - cx, pz - cz), t, cx, cz };
}

/** nearest district for a world position (for signage, zone logic) */
export function nearestDistrict(x, z) {
  let best = DISTRICTS[0], bd = 1e9;
  for (const d of DISTRICTS) {
    const dist = Math.hypot(x - d.x, z - d.z);
    if (dist < bd) { bd = dist; best = d; }
  }
  return { d: best, dist: bd };
}

export function districtById(id) { return DISTRICTS.find((d) => d.id === id) || DISTRICTS[0]; }

/** point inside any road? returns the road object (used for car lane choice + building exclusion) */
export function roadAt(x, z, margin = 0) {
  for (const r of ROADS) {
    const s = segDist(x, z, r.x0, r.z0, r.x1, r.z1);
    if (s.d <= r.w * 0.5 + margin) return { road: r, ...s };
  }
  return null;
}

/**
 * AABB collider store — the single source of truth for solidity used by the
 * player physics, cars and the camera. Each box: {x0,z0,x1,z1,y0,y1,tag}
 */
export class Colliders {
  constructor() {
    this.boxes = [];
  }
  add(cx, cz, w, d, y0 = 0, y1 = 4, tag = "solid") {
    this.boxes.push({ x0: cx - w / 2, z0: cz - d / 2, x1: cx + w / 2, z1: cz + d / 2, y0, y1, tag });
    return this.boxes[this.boxes.length - 1];
  }
  addBox(x0, z0, x1, z1, y0, y1, tag) {
    this.boxes.push({ x0: Math.min(x0, x1), z0: Math.min(z0, z1), x1: Math.max(x0, x1), z1: Math.max(z0, z1), y0, y1, tag });
    return this.boxes[this.boxes.length - 1];
  }
  /** resolve a circle (x,z,r) against boxes within [y, y+height]. Returns corrected x,z. */
  resolveCircle(x, z, r, y, height = 1.7) {
    for (const b of this.boxes) {
      if (y + height < b.y0 || y > b.y1) continue;
      const nx = clamp(x, b.x0, b.x1), nz = clamp(z, b.z0, b.z1);
      let dx = x - nx, dz = z - nz;
      const d2 = dx * dx + dz * dz;
      if (d2 >= r * r) continue;
      if (d2 > 1e-8) {
        const d = Math.sqrt(d2);
        const push = r - d;
        x += (dx / d) * push; z += (dz / d) * push;
      } else {
        // centre is inside the box: push out along the shallowest axis
        const pl = x - b.x0, pr = b.x1 - x, pt = z - b.z0, pb = b.z1 - z;
        const m = Math.min(pl, pr, pt, pb);
        if (m === pl) x = b.x0 - r; else if (m === pr) x = b.x1 + r;
        else if (m === pt) z = b.z0 - r; else z = b.z1 + r;
      }
    }
    return { x, z };
  }
  /** is a circle free of boxes? */
  isFree(x, z, r) {
    for (const b of this.boxes) {
      const nx = clamp(x, b.x0, b.x1), nz = clamp(z, b.z0, b.z1);
      const dx = x - nx, dz = z - nz;
      if (dx * dx + dz * dz < r * r) return false;
    }
    return true;
  }
  raycastXZ(x, z, dx, dz, maxD, y, height = 1.5) {
    // crude ray march for the camera — good enough and fast
    const step = 0.35;
    for (let d = 0.4; d < maxD; d += step) {
      const px = x + dx * d, pz = z + dz * d;
      for (const b of this.boxes) {
        if (y + height < b.y0 || y > b.y1) continue;
        if (px > b.x0 - 0.3 && px < b.x1 + 0.3 && pz > b.z0 - 0.3 && pz < b.z1 + 0.3) return d;
      }
    }
    return maxD;
  }
  /** 2D distance from a box centre for spatial lookups */
  nearest(x, z, maxD = 50, tag = null) {
    let best = null, bd = maxD;
    for (const b of this.boxes) {
      if (tag && b.tag !== tag) continue;
      const cx = (b.x0 + b.x1) / 2, cz = (b.z0 + b.z1) / 2;
      const d = Math.hypot(cx - x, cz - z);
      if (d < bd) { bd = d; best = b; }
    }
    return best;
  }
}

/**
 * Procedural city-map texture (shared by the minimap + big map canvas renderer).
 * Draws roads, district discs with labels, and (optionally) live markers.
 */
export function drawMap(ctx, W, H, opts = {}) {
  const { half = WORLD.half, markers = [], player = null, showLabels = true, zoom = 1, cx = 0, cz = 0 } = opts;
  const scale = (W / (2 * half)) * zoom;
  const toX = (x) => W / 2 + (x - cx) * scale;
  const toY = (z) => H / 2 + (z - cz) * scale;

  // background: desert-greens gradient
  const g = ctx.createLinearGradient(0, 0, W, H);
  g.addColorStop(0, "#12251c"); g.addColorStop(0.5, "#1a2f24"); g.addColorStop(1, "#2a2618");
  ctx.fillStyle = g; ctx.fillRect(0, 0, W, H);

  // grid ticks
  ctx.strokeStyle = "rgba(255,255,255,.045)"; ctx.lineWidth = 1;
  for (let i = -half; i <= half; i += 50) {
    ctx.beginPath(); ctx.moveTo(toX(i), 0); ctx.lineTo(toX(i), H); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(0, toY(i)); ctx.lineTo(W, toY(i)); ctx.stroke();
  }

  // districts
  for (const d of DISTRICTS) {
    const px = toX(d.x), py = toY(d.z), pr = d.r * scale;
    const rg = ctx.createRadialGradient(px, py, pr * 0.1, px, py, pr);
    rg.addColorStop(0, "rgba(240,180,41,.34)"); rg.addColorStop(1, "rgba(240,180,41,0)");
    ctx.fillStyle = rg; ctx.beginPath(); ctx.arc(px, py, pr, 0, Math.PI * 2); ctx.fill();
    ctx.strokeStyle = "rgba(240,180,41,.4)"; ctx.lineWidth = 1.2;
    ctx.beginPath(); ctx.arc(px, py, pr * 0.96, 0, Math.PI * 2); ctx.stroke();
    if (showLabels) {
      ctx.fillStyle = "rgba(255,255,255,.92)";
      ctx.font = `600 ${Math.max(11, Math.min(15, pr * 0.42))}px PlexAr, sans-serif`;
      ctx.textAlign = "center"; ctx.textBaseline = "middle";
      ctx.fillText(d.name, px, py - 3);
      ctx.fillStyle = "rgba(240,180,41,.85)"; ctx.font = "600 8px PlexLatin, monospace";
      ctx.fillText("📍 " + d.landmark, px, py + 11);
    }
  }

  // roads: asphalt + centre line
  for (const r of ROADS) {
    ctx.lineCap = "round";
    ctx.strokeStyle = r.kind === "tram" ? "rgba(170,120,255,.75)" : "#39414d";
    ctx.lineWidth = Math.max(2, r.w * scale);
    ctx.beginPath(); ctx.moveTo(toX(r.x0), toY(r.z0)); ctx.lineTo(toX(r.x1), toY(r.z1)); ctx.stroke();
    if (r.kind === "road") {
      ctx.strokeStyle = "rgba(255,255,255,.5)"; ctx.lineWidth = Math.max(0.6, 0.35 * scale);
      ctx.setLineDash([6, 6]);
      ctx.beginPath(); ctx.moveTo(toX(r.x0), toY(r.z0)); ctx.lineTo(toX(r.x1), toY(r.z1)); ctx.stroke();
      ctx.setLineDash([]);
    }
  }

  // markers
  for (const m of markers) {
    const px = toX(m.x), py = toY(m.z);
    ctx.save();
    ctx.translate(px, py);
    if (m.type === "car") {
      ctx.fillStyle = "#facc15"; ctx.beginPath(); ctx.arc(0, 0, 3.4, 0, Math.PI * 2); ctx.fill();
    } else if (m.type === "tram") {
      ctx.fillStyle = "#c084fc"; ctx.fillRect(-6, -2.5, 12, 5);
    } else if (m.type === "landmark") {
      ctx.fillStyle = "#fb923c"; ctx.beginPath();
      ctx.moveTo(0, -6); ctx.lineTo(6, 0); ctx.lineTo(0, 6); ctx.lineTo(-6, 0); ctx.closePath(); ctx.fill();
      ctx.fillStyle = "#fff"; ctx.beginPath(); ctx.arc(0, 0, 1.8, 0, Math.PI * 2); ctx.fill();
    }
    ctx.restore();
  }

  // player
  if (player) {
    const px = toX(player.x), py = toY(player.z);
    ctx.save(); ctx.translate(px, py); ctx.rotate(player.heading || 0);
    ctx.fillStyle = "rgba(74,222,128,.25)"; ctx.beginPath(); ctx.arc(0, 0, 14, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = "#4ade80"; ctx.beginPath();
    ctx.moveTo(0, -9); ctx.lineTo(6.5, 7); ctx.lineTo(0, 3.5); ctx.lineTo(-6.5, 7); ctx.closePath(); ctx.fill();
    ctx.strokeStyle = "#fff"; ctx.lineWidth = 1.2; ctx.stroke();
    ctx.restore();
  }
}

/** Random helper: pick a hashtag-like attribute from coordinates (deterministic per building) */
export function districtHashPick(district, ix, iz, arr, salt = 0) {
  return arr[Math.floor(hash2(ix, iz, (district ? district.x * 3 + district.z * 7 : 0) + salt) * arr.length) % arr.length];
}

export const randInt = (a, b, r = Math.random) => Math.floor(randRange(a, b + 1, r));
export { hashPick as pickHash };

/**
 * A quad that hugs the terrain (used for plazas, squares, courtyards).
 * Returns a BufferGeometry sitting `lift` above the ground.
 */
export function conformQuad(terrain, cx, cz, w, d, lift = 0.14, segX = 6, segZ = 6, rot = 0) {
  const nx = Math.max(1, segX), nz = Math.max(1, segZ);
  const positions = [], uvs = [], indices = [];
  const c = Math.cos(rot), sn = Math.sin(rot);
  for (let iz = 0; iz <= nz; iz++) for (let ix = 0; ix <= nx; ix++) {
    const lx = (ix / nx - 0.5) * w, lz = (iz / nz - 0.5) * d;
    const x = cx + lx * c - lz * sn, z = cz + lx * sn + lz * c;
    positions.push(x, terrain.heightAt(x, z) + lift, z);
    uvs.push((ix / nx) * (w / 8), (iz / nz) * (d / 8));
  }
  for (let iz = 0; iz < nz; iz++) for (let ix = 0; ix < nx; ix++) {
    const a = iz * (nx + 1) + ix, b = a + 1, cc = a + nx + 1, dd = cc + 1;
    indices.push(a, cc, b, b, cc, dd);
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.Float32BufferAttribute(positions, 3));
  g.setAttribute("uv", new THREE.Float32BufferAttribute(uvs, 2));
  g.setIndex(indices);
  g.computeVertexNormals();
  return g;
}
