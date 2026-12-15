/* DZ World — vehicles.js
 * Algerian street life on wheels, modelled from extruded side profiles:
 *  · رينو سيمبول (Renault Symbol) · كليو · سويفت · غولف · داسيا دوستر (SUV)
 *  · حافلة هيجر (Higer coach) · شاحنة فوسو (Fuso truck with blue cargo box)
 *  · ترامواي الجزائر (Citadis tram, 3 articulated modules, pantograph)
 * Each car has spinning wheels, steering front axle, headlights, brake lights and
 * a real Algerian number plate (12345-118-16). Traffic AI drives them along the roads.
 */
import * as THREE from "three";
import { mergeGeometries } from "three/addons/BufferGeometryUtils.js";
import { ROADS, WORLD } from "./layout.js";
import { clamp, hash2, mulberry32, canvas2d, lerp, TAU } from "./utils.js";
import * as TEX from "./textures.js";

const CAR_COLORS = [0xf2f2ee, 0xd9dde2, 0xb9c0c8, 0x23262b, 0x1c3f7a, 0xa8232a, 0xcdbfa3, 0x4c525c, 0x2c6e4f, 0xe9e4d8];
const WILAYAS = [16, 31, 25, 19, 23, 6, 9, 15, 35, 13, 5, 18];

/* ══════════════ geometry helpers ══════════════ */

/** extrude a side profile (x = length, y = height) across the car width (z) */
function profileBody(points, width, bevel = 0.07) {
  const shape = new THREE.Shape();
  points.forEach(([x, y], i) => (i ? shape.lineTo(x, y) : shape.moveTo(x, y)));
  shape.closePath();
  const geo = new THREE.ExtrudeGeometry(shape, {
    depth: width - bevel * 2, bevelEnabled: true, bevelThickness: bevel, bevelSize: bevel, bevelSegments: 2, curveSegments: 4,
  });
  geo.translate(0, 0, -(width - bevel * 2) / 2);
  geo.computeVertexNormals();
  return geo;
}

function wheelGeometry(r, w) {
  // tire + rim merged, rotating around local z axis
  const tire = new THREE.CylinderGeometry(r, r, w, 18, 1).rotateX(Math.PI / 2);
  const rim = new THREE.CylinderGeometry(r * 0.62, r * 0.62, w + 0.02, 12, 1).rotateX(Math.PI / 2);
  const spokes = [];
  for (let i = 0; i < 5; i++) {
    const s = new THREE.BoxGeometry(r * 0.95, r * 0.16, w + 0.03);
    s.rotateZ((i / 5) * Math.PI);
    spokes.push(s);
  }
  return { tire, rim, spokes };
}

const wheelMats = {
  tire: new THREE.MeshStandardMaterial({ color: 0x14161a, roughness: 0.92 }),
  rim: new THREE.MeshStandardMaterial({ color: 0xc9ced6, roughness: 0.32, metalness: 0.85 }),
};

let _wheelGeoCache = null;
function wheelParts(r, w) {
  if (!_wheelGeoCache) _wheelGeoCache = new Map();
  const key = r + ":" + w;
  if (_wheelGeoCache.has(key)) return _wheelGeoCache.get(key);
  const { tire, rim, spokes } = wheelGeometry(r, w);
  const res = {
    tire: new THREE.CylinderGeometry(r, r, w, 18, 1).rotateX(Math.PI / 2),
    rim: mergeGeometries(spokes.map((s) => s), false),
  };
  _wheelGeoCache.set(key, res);
  return res;
}

function makeWheel(r, w) {
  const parts = wheelParts(r, w);
  const g = new THREE.Group();
  const tire = new THREE.Mesh(parts.tire, wheelMats.tire); tire.castShadow = true; g.add(tire);
  const rim = new THREE.Mesh(parts.rim, wheelMats.rim); g.add(rim);
  const hub = new THREE.Mesh(new THREE.CylinderGeometry(r * 0.22, r * 0.22, w + 0.05, 10).rotateX(Math.PI / 2), wheelMats.rim); g.add(hub);
  return g;
}

function plateTexture(code) {
  const W = 256, H = 64;
  const { c, ctx } = canvas2d(W, H);
  ctx.fillStyle = "#f7f7f5"; ctx.fillRect(0, 0, W, H);
  ctx.strokeStyle = "#1a1a1a"; ctx.lineWidth = 5; ctx.strokeRect(3, 3, W - 6, H - 6);
  ctx.fillStyle = "#1a1a1a"; ctx.font = "700 38px Arial, sans-serif"; ctx.textAlign = "center"; ctx.textBaseline = "middle";
  ctx.fillText(code, W / 2 + 8, H / 2 + 3);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; return t;
}

const glassMat = new THREE.MeshStandardMaterial({ color: 0x1b2836, roughness: 0.08, metalness: 0.9, envMapIntensity: 1.6 });
const chromeMat = new THREE.MeshStandardMaterial({ color: 0xd8dde4, roughness: 0.18, metalness: 0.95 });
const trimMat = new THREE.MeshStandardMaterial({ color: 0x1d2025, roughness: 0.7, metalness: 0.1 });

/* ══════════════ car model builders ══════════════ */

function addDetails(g, o) {
  // o: {len, wid, h, noseY, tailY, plateCode, headY, roofY, tailH}
  const { len, wid } = o;
  // headlights (front +x)
  const headMat = new THREE.MeshStandardMaterial({ color: 0xfff6d6, emissive: 0xfff1c0, emissiveIntensity: 0.25, roughness: 0.2 });
  for (const z of [-1, 1]) {
    const hl = new THREE.Mesh(new THREE.BoxGeometry(0.06, 0.17, 0.34), headMat);
    hl.position.set(len / 2 - 0.03, o.headY, z * (wid / 2 - 0.32));
    g.add(hl);
    // indicator
    const ind = new THREE.Mesh(new THREE.BoxGeometry(0.06, 0.09, 0.12), new THREE.MeshStandardMaterial({ color: 0xff9a1a, emissive: 0xff7a00, emissiveIntensity: 0.3, roughness: 0.3 }));
    ind.position.set(len / 2 - 0.03, o.headY - 0.16, z * (wid / 2 - 0.2));
    g.add(ind);
  }
  // tail lights (rear −x)
  const tailMat = new THREE.MeshStandardMaterial({ color: 0x8a0f0f, emissive: 0xff1a1a, emissiveIntensity: 0.35, roughness: 0.25 });
  for (const z of [-1, 1]) {
    const tl = new THREE.Mesh(new THREE.BoxGeometry(0.06, 0.20, 0.30), tailMat);
    tl.position.set(-len / 2 + 0.02, o.tailY, z * (wid / 2 - 0.3));
    g.add(tl);
  }
  // bumpers
  const bump = new THREE.MeshStandardMaterial({ color: 0x2a2d32, roughness: 0.7 });
  const fb = new THREE.Mesh(new THREE.BoxGeometry(0.14, 0.24, wid - 0.12), bump); fb.position.set(len / 2 - 0.04, o.bumperY ?? 0.42, 0); g.add(fb);
  const rb = new THREE.Mesh(new THREE.BoxGeometry(0.14, 0.24, wid - 0.12), bump); rb.position.set(-len / 2 + 0.04, o.bumperY ?? 0.42, 0); g.add(rb);
  // plates
  const pTex = plateTexture(o.plate);
  const pMat = new THREE.MeshStandardMaterial({ map: pTex, roughness: 0.5 });
  const pf = new THREE.Mesh(new THREE.PlaneGeometry(0.5, 0.125), pMat);
  pf.rotation.y = Math.PI / 2; pf.position.set(len / 2 + 0.035, (o.bumperY ?? 0.42) + 0.02, 0); g.add(pf);
  const pr = new THREE.Mesh(new THREE.PlaneGeometry(0.5, 0.125), pMat);
  pr.rotation.y = -Math.PI / 2; pr.position.set(-len / 2 - 0.035, o.tailY - 0.32, 0); g.add(pr);
  return { headMat, tailMat };
}

function buildCar(kind, colorHex, plateCode) {
  const g = new THREE.Group();
  const paint = new THREE.MeshStandardMaterial({ color: colorHex, roughness: 0.34, metalness: 0.55, envMapIntensity: 1.25 });
  let len, wid, h, wheelR, wheelBase, track;
  let wheelZ = []; // axle x positions
  const addSaloon = (cfg) => {
    // cfg: profile points, window plates
    const body = new THREE.Mesh(profileBody(cfg.profile, cfg.wid, 0.07), paint);
    body.castShadow = true; body.receiveShadow = true;
    g.add(body);
    // side windows (both sides)
    const sw = cfg.sideWin;
    for (const z of [-1, 1]) {
      const m = new THREE.Mesh(new THREE.BoxGeometry(sw.x1 - sw.x0, sw.y1 - sw.y0, 0.03), glassMat);
      m.position.set((sw.x0 + sw.x1) / 2, (sw.y0 + sw.y1) / 2, z * (cfg.wid / 2 - 0.02));
      g.add(m);
      // B pillar
      const bp = new THREE.Mesh(new THREE.BoxGeometry(0.09, sw.y1 - sw.y0, 0.05), trimMat);
      bp.position.set(sw.pillar ?? (sw.x0 + sw.x1) / 2, (sw.y0 + sw.y1) / 2, z * (cfg.wid / 2 - 0.012));
      g.add(bp);
      // door line
      const dl = new THREE.Mesh(new THREE.BoxGeometry(0.02, cfg.doorH ?? 0.5, 0.02), trimMat);
      dl.position.set(cfg.doorX ?? 0, cfg.doorY ?? 0.75, z * (cfg.wid / 2 + 0.01));
      g.add(dl);
      // side mirror
      const mr = new THREE.Mesh(new THREE.BoxGeometry(0.16, 0.1, 0.14), paint);
      mr.position.set(cfg.mirrorX, cfg.mirrorY, z * (cfg.wid / 2 + 0.09));
      g.add(mr);
    }
    // windshield + rear window (tilted plates)
    if (cfg.windshield) {
      const [x0, y0, x1, y1] = cfg.windshield;
      const wlen = Math.hypot(x1 - x0, y1 - y0);
      const wm = new THREE.Mesh(new THREE.PlaneGeometry(cfg.wid - 0.34, wlen), glassMat);
      wm.position.set((x0 + x1) / 2, (y0 + y1) / 2, 0);
      wm.rotation.y = -Math.PI / 2;
      wm.rotation.x = Math.atan2(x1 - x0, y1 - y0) * -1 + Math.PI; // tilt forward
      wm.rotation.order = "YXZ";
      wm.material.side = THREE.DoubleSide;
      // Simpler: use a thin box aligned with the slope
      g.remove(wm);
      const box = new THREE.Mesh(new THREE.BoxGeometry(wlen, 0.03, cfg.wid - 0.34), glassMat);
      box.position.set((x0 + x1) / 2, (y0 + y1) / 2, 0);
      box.rotation.z = Math.atan2(y1 - y0, x1 - x0);
      g.add(box);
    }
    if (cfg.rearGlass) {
      const [x0, y0, x1, y1] = cfg.rearGlass;
      const wlen = Math.hypot(x1 - x0, y1 - y0);
      const box = new THREE.Mesh(new THREE.BoxGeometry(wlen, 0.03, cfg.wid - 0.38), glassMat);
      box.position.set((x0 + x1) / 2, (y0 + y1) / 2, 0);
      box.rotation.z = Math.atan2(y1 - y0, x1 - x0);
      g.add(box);
    }
    // grille
    if (cfg.grilleY !== undefined) {
      const gr = new THREE.Mesh(new THREE.BoxGeometry(0.05, 0.16, cfg.wid * 0.42), trimMat);
      gr.position.set(cfg.len / 2 - 0.01, cfg.grilleY, 0); g.add(gr);
      const badge = new THREE.Mesh(new THREE.BoxGeometry(0.06, 0.09, 0.12), chromeMat);
      badge.position.set(cfg.len / 2 + 0.01, cfg.grilleY, 0); g.add(badge);
    }
    len = cfg.len; wid = cfg.wid; h = cfg.h; wheelR = cfg.wheelR;
    wheelZ = cfg.wheelZ;
    const details = addDetails(g, { len, wid, headY: cfg.headY, tailY: cfg.tailY, headlights: cfg.headY, plate: plateCode, bumperY: cfg.bumperY, tailH: cfg.tailH });
    return details;
  };

  if (kind === "symbol") { // Renault Symbol — 3-box sedan
    const o = addSaloon({
      len: 4.42, wid: 1.76, h: 1.44, wheelR: 0.32, wheelZ: [-1.32, 1.34],
      profile: [[-2.21, 0.34], [-2.21, 0.86], [-1.62, 0.98], [-1.12, 1.41], [-0.25, 1.46], [0.42, 1.44], [1.06, 1.0], [2.06, 0.9], [2.21, 0.78], [2.21, 0.34], [1.8, 0.24], [-1.8, 0.24]],
      sideWin: { x0: -1.05, x1: 0.78, y0: 1.03, y1: 1.38, pillar: -0.14 },
      windshield: [0.42, 1.42, 1.02, 1.03], rearGlass: [-1.1, 1.39, -1.58, 1.0],
      headY: 0.78, tailY: 0.84, mirrorX: 0.72, mirrorY: 1.06, doorX: -0.15, doorY: 0.72, grilleY: 0.62, bumperY: 0.42,
    });
    return { group: g, lights: o, len, wid, h, wheelR, wheelZ, track: wid / 2 - 0.1 };
  }
  if (kind === "clio") { // Clio hatchback
    const o = addSaloon({
      len: 4.05, wid: 1.72, h: 1.45, wheelR: 0.31, wheelZ: [-1.25, 1.25],
      profile: [[-2.02, 0.34], [-2.02, 0.98], [-1.72, 1.38], [-0.4, 1.46], [0.4, 1.44], [1.0, 1.0], [1.9, 0.9], [2.02, 0.78], [2.02, 0.34], [1.6, 0.24], [-1.6, 0.24]],
      sideWin: { x0: -1.55, x1: 0.72, y0: 1.03, y1: 1.38, pillar: -0.2 },
      windshield: [0.42, 1.42, 0.98, 1.03], rearGlass: [-1.7, 1.38, -1.98, 1.02],
      headY: 0.78, tailY: 0.95, mirrorX: 0.68, mirrorY: 1.06, doorX: -0.2, doorY: 0.72, grilleY: 0.62, bumperY: 0.42,
    });
    return { group: g, lights: o, len, wid, h, wheelR, wheelZ, track: wid / 2 - 0.1 };
  }
  if (kind === "swift") { // Suzuki Swift — compact hatch
    const o = addSaloon({
      len: 3.85, wid: 1.73, h: 1.5, wheelR: 0.3, wheelZ: [-1.2, 1.2],
      profile: [[-1.92, 0.34], [-1.92, 1.02], [-1.6, 1.42], [-0.35, 1.5], [0.3, 1.47], [0.92, 1.02], [1.8, 0.92], [1.92, 0.8], [1.92, 0.34], [1.5, 0.25], [-1.5, 0.25]],
      sideWin: { x0: -1.45, x1: 0.62, y0: 1.06, y1: 1.42, pillar: -0.22 },
      windshield: [0.34, 1.46, 0.9, 1.05], rearGlass: [-1.6, 1.42, -1.88, 1.06],
      headY: 0.8, tailY: 1.0, mirrorX: 0.62, mirrorY: 1.1, doorX: -0.2, doorY: 0.75, grilleY: 0.64, bumperY: 0.44,
    });
    return { group: g, lights: o, len, wid, h, wheelR, wheelZ, track: wid / 2 - 0.1 };
  }
  if (kind === "golf") { // VW Golf
    const o = addSaloon({
      len: 4.28, wid: 1.8, h: 1.46, wheelR: 0.33, wheelZ: [-1.3, 1.3],
      profile: [[-2.14, 0.34], [-2.14, 0.98], [-1.85, 1.4], [-0.45, 1.46], [0.4, 1.44], [1.04, 1.0], [2.02, 0.9], [2.14, 0.78], [2.14, 0.34], [1.7, 0.24], [-1.7, 0.24]],
      sideWin: { x0: -1.7, x1: 0.76, y0: 1.04, y1: 1.39, pillar: -0.25 },
      windshield: [0.42, 1.42, 1.0, 1.03], rearGlass: [-1.85, 1.39, -2.1, 1.02],
      headY: 0.8, tailY: 0.98, mirrorX: 0.7, mirrorY: 1.07, doorX: -0.22, doorY: 0.72, grilleY: 0.62, bumperY: 0.42,
    });
    return { group: g, lights: o, len, wid, h, wheelR, wheelZ, track: wid / 2 - 0.1 };
  }
  if (kind === "duster") { // Dacia Duster SUV
    const o = addSaloon({
      len: 4.34, wid: 1.82, h: 1.7, wheelR: 0.37, wheelZ: [-1.34, 1.33],
      profile: [[-2.17, 0.42], [-2.17, 1.1], [-1.98, 1.6], [-0.5, 1.7], [0.42, 1.66], [1.12, 1.12], [2.05, 1.02], [2.17, 0.88], [2.17, 0.42], [1.75, 0.32], [-1.75, 0.32]],
      sideWin: { x0: -1.85, x1: 0.82, y0: 1.14, y1: 1.6, pillar: -0.4 },
      windshield: [0.44, 1.64, 1.08, 1.16], rearGlass: [-1.98, 1.6, -2.13, 1.16],
      headY: 0.9, tailY: 1.05, mirrorX: 0.74, mirrorY: 1.2, doorX: -0.35, doorY: 0.82, grilleY: 0.74, bumperY: 0.5,
    });
    // roof rails + skid plates + spare wheel on the back (very Duster)
    for (const z of [-1, 1]) {
      const rail = new THREE.Mesh(new THREE.BoxGeometry(2.2, 0.07, 0.07), chromeMat);
      rail.position.set(-0.05, 1.75, z * (wid / 2 - 0.22)); g.add(rail);
      for (const ox of [-1.0, 0.9]) {
        const foot = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.1, 0.08), trimMat);
        foot.position.set(ox, 1.71, z * (wid / 2 - 0.22)); g.add(foot);
      }
    }
    const skid = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.18, 1.0), chromeMat); skid.position.set(2.17, 0.42, 0); g.add(skid);
    const skidR = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.18, 1.0), chromeMat); skidR.position.set(-2.17, 0.42, 0); g.add(skidR);
    return { group: g, lights: o, len, wid, h, wheelR, wheelZ, track: wid / 2 - 0.06 };
  }
  if (kind === "higer") { // Higer coach bus
    len = 9.2; wid = 2.32; h = 3.05; wheelR = 0.5;
    const bodyMat = paint; // painted with livery color
    // main body (rounded box via extruded profile)
    const prof = [[-4.6, 0.55], [-4.6, 2.95], [-4.45, 3.05], [4.3, 3.05], [4.6, 2.75], [4.6, 0.55], [4.2, 0.38], [-4.2, 0.38]];
    const body = new THREE.Mesh(profileBody(prof, wid, 0.1), bodyMat); body.castShadow = true; g.add(body);
    // white roof band + window band (dark glass wrapping around)
    const band = new THREE.Mesh(new THREE.BoxGeometry(8.3, 0.95, wid + 0.02), glassMat); band.position.set(0.1, 2.15, 0); g.add(band);
    // pillars
    for (let i = 0; i < 6; i++) {
      const p = new THREE.Mesh(new THREE.BoxGeometry(0.12, 0.98, wid + 0.05), trimMat);
      p.position.set(-3.8 + i * 1.55, 2.15, 0); g.add(p);
    }
    // stripe livery
    const stripe = new THREE.Mesh(new THREE.BoxGeometry(8.8, 0.16, wid + 0.03), new THREE.MeshStandardMaterial({ color: 0xd21034, roughness: 0.4, metalness: 0.3 }));
    stripe.position.set(0, 1.42, 0); g.add(stripe);
    // windshield + rear
    const ws = new THREE.Mesh(new THREE.BoxGeometry(0.04, 1.25, wid - 0.3), glassMat); ws.position.set(4.58, 2.2, 0); ws.rotation.z = 0.28; g.add(ws);
    const rw = new THREE.Mesh(new THREE.BoxGeometry(0.04, 0.8, wid - 0.5), glassMat); rw.position.set(-4.59, 2.35, 0); g.add(rw);
    // roof AC pods + destination board
    for (const ox of [-2, 1.5]) { const ac = new THREE.Mesh(new THREE.BoxGeometry(1.6, 0.22, 1.5), new THREE.MeshStandardMaterial({ color: 0xe6e8ea, roughness: 0.6 })); ac.position.set(ox, 3.15, 0); g.add(ac); }
    const board = new THREE.Mesh(new THREE.BoxGeometry(0.06, 0.34, 1.5), new THREE.MeshStandardMaterial({ color: 0x0b0d10, emissive: 0xff9d1a, emissiveIntensity: 0.55 }));
    board.position.set(4.6, 2.82, 0); g.add(board);
    // bumpers + lights + plates
    const o = addDetails(g, { len, wid, headY: 0.92, tailY: 1.0, plate: plateCode, bumperY: 0.6 });
    wheelZ = [-3.15, 2.85];
    return { group: g, lights: o, len, wid, h, wheelR, wheelZ, track: wid / 2 - 0.14 };
  }
  if (kind === "fuso") { // Fuso light truck: white cab + blue cargo box + yellow stripe
    len = 6.6; wid = 2.2; h = 2.85; wheelR = 0.43;
    // chassis
    const chassis = new THREE.Mesh(new THREE.BoxGeometry(6.2, 0.3, 1.1), trimMat); chassis.position.set(0, 0.62, 0); g.add(chassis);
    // cab
    const cab = new THREE.Mesh(profileBody([[-0.65, 0.55], [-0.65, 2.3], [0.6, 2.3], [1.05, 1.9], [1.15, 1.2], [1.15, 0.55], [0.9, 0.42], [-0.5, 0.42]], wid - 0.1, 0.08), paint);
    cab.position.x = 2.2; cab.castShadow = true; g.add(cab);
    const cws = new THREE.Mesh(new THREE.BoxGeometry(0.04, 0.78, wid - 0.44), glassMat); cws.position.set(2.2 + 0.92, 1.86, 0); cws.rotation.z = 0.55; g.add(cws);
    for (const z of [-1, 1]) {
      const sw = new THREE.Mesh(new THREE.BoxGeometry(0.75, 0.55, 0.03), glassMat); sw.position.set(2.2 + 0.05, 1.82, z * (wid / 2 - 0.06)); g.add(sw);
      const mr = new THREE.Mesh(new THREE.BoxGeometry(0.08, 0.3, 0.14), trimMat); mr.position.set(2.2 + 1.1, 2.0, z * (wid / 2 + 0.1)); g.add(mr);
    }
    // cargo box
    const cargoMat = new THREE.MeshStandardMaterial({ color: 0x1d4e89, roughness: 0.55, metalness: 0.25 });
    const cargo = new THREE.Mesh(new THREE.BoxGeometry(4.1, 2.15, wid), cargoMat); cargo.position.set(-0.95, 1.95, 0); cargo.castShadow = true; g.add(cargo);
    const cargoTop = new THREE.Mesh(new THREE.BoxGeometry(4.1, 0.08, wid), new THREE.MeshStandardMaterial({ color: 0xe8e8e4, roughness: 0.6 })); cargoTop.position.set(-0.95, 3.06, 0); g.add(cargoTop);
    // yellow stripe + white band with lettering
    const stripe = new THREE.Mesh(new THREE.BoxGeometry(4.12, 0.3, wid + 0.02), new THREE.MeshStandardMaterial({ color: 0xf0b429, roughness: 0.5 })); stripe.position.set(-0.95, 1.3, 0); g.add(stripe);
    const bandTxt = makeCargoTextTexture();
    const bandMat = new THREE.MeshStandardMaterial({ map: bandTxt, roughness: 0.55 });
    for (const z of [-1, 1]) {
      const b = new THREE.Mesh(new THREE.PlaneGeometry(3.6, 0.7), bandMat);
      b.position.set(-0.95, 2.35, z * (wid / 2 + 0.012)); b.rotation.y = z > 0 ? 0 : Math.PI; g.add(b);
    }
    const o = addDetails(g, { len, wid, headY: 0.85, tailY: 0.9, plate: plateCode, bumperY: 0.5 });
    wheelZ = [-2.3, 1.95];
    return { group: g, lights: o, len, wid, h, wheelR, wheelZ, track: wid / 2 - 0.12, dualRear: true };
  }
  // fallback: symbol
  return buildCar("symbol", colorHex, plateCode);
}

function makeCargoTextTexture() {
  const W = 512, H = 100; const { c, ctx } = canvas2d(W, H);
  ctx.fillStyle = "#f4f2ec"; ctx.fillRect(0, 0, W, H);
  ctx.fillStyle = "#1d4e89"; ctx.fillRect(0, 0, W, 10); ctx.fillRect(0, H - 10, W, 10);
  ctx.fillStyle = "#1d4e89"; ctx.textAlign = "center"; ctx.textBaseline = "middle";
  ctx.direction = "rtl";
  ctx.font = "700 44px PlexAr, Tahoma, sans-serif";
  ctx.fillText("نقل البضائع — الجزائر", W / 2, H / 2 + 2);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; return t;
}

/* ══════════════ traffic ══════════════ */

function carSpecWithWheels(spec) {
  // attach wheel groups
  const g = spec.group;
  const wheels = [];
  for (const ax of spec.wheelZ) {
    for (const s of [-1, 1]) {
      const w = makeWheel(spec.wheelR, 0.24);
      w.position.set(ax, spec.wheelR, s * spec.track);
      g.add(w);
      wheels.push({ mesh: w, front: ax > 0, side: s });
    }
  }
  spec.wheels = wheels;
  return spec;
}

const carBounds = (spec) => ({ len: spec.len, wid: spec.wid, h: spec.h });

export function createVehicles(terrain, scene) {
  const group = new THREE.Group();
  group.name = "vehicles";
  scene.add(group);
  const rnd = mulberry32(WORLD.seed + 1962);

  /* route pool: all road segments longer than 45 m */
  const routes = ROADS.filter((r) => r.kind === "road").map((r) => {
    const dx = r.x1 - r.x0, dz = r.z1 - r.z0, len = Math.hypot(dx, dz);
    return { x0: r.x0, z0: r.z0, x1: r.x1, z1: r.z1, len, w: r.w, ux: dx / len, uz: dz / len };
  }).filter((r) => r.len > 45);

  const kinds = ["symbol", "symbol", "clio", "clio", "swift", "swift", "golf", "golf", "duster", "duster", "symbol", "clio", "higer", "fuso", "fuso"];
  const cars = [];
  const N = WORLD.carCount;
  for (let i = 0; i < N; i++) {
    const kind = kinds[i % kinds.length];
    let color = CAR_COLORS[Math.floor(rnd() * CAR_COLORS.length)];
    if (kind === "higer") color = [0xf3f3f0, 0x2b6fb0, 0xf0b429][Math.floor(rnd() * 3)];
    if (kind === "fuso") color = [0xf3f3f0, 0xe8e6e0, 0xd8d8d4][Math.floor(rnd() * 3)];
    const plate = `${1000 + Math.floor(rnd() * 89000)}-${118 + Math.floor(rnd() * 20)}-${WILAYAS[Math.floor(rnd() * WILAYAS.length)]}`;
    const spec = carSpecWithWheels(buildCar(kind, color, plate));
    // route + placement
    const route = routes[Math.floor(rnd() * routes.length)];
    const lane = 1.75 + (kind === "higer" || kind === "fuso" ? 0.55 : 0);
    const dir = rnd() < 0.5 ? 1 : -1;
    const car = {
      ...spec, kind, color, plate, route, dir, s: rnd() * route.len, lane,
      speed: (kind === "higer" ? 7.5 : kind === "fuso" ? 6.5 : 8 + rnd() * 4.5), v: 0,
      heading: 0, wheelSpin: 0, driven: false, tailBase: 0.35, honk: 0,
      bounds: carBounds(spec),
    };
    spec.group.userData.car = car;
    placeCarOnRoute(car, terrain);
    group.add(spec.group);
    cars.push(car);
  }

  /* ── the tram ── */
  const tramLineNS = { x0: -12, z0: -296, x1: -12, z1: 296 };
  const tramLineEW = { x0: -296, z0: -12, x1: 296, z1: -12 };
  const trams = [];
  for (const line of [tramLineNS, tramLineEW]) {
    const spec = buildTram();
    const dx = line.x1 - line.x0, dz = line.z1 - line.z0, len = Math.hypot(dx, dz);
    const tram = {
      ...spec, line, len, s: line === tramLineNS ? 60 : 200, dir: 1, speed: 7.2, v: 7.2,
      heading: Math.atan2(dz / len, dx / len), phase: rnd() * 6, wheelSpin: 0,
    };
    placeTram(tram, terrain);
    group.add(spec.group);
    trams.push(tram);
  }

  function placeCarOnRoute(car, terrain) {
    const r = car.route;
    const px = r.x0 + r.ux * car.s + -r.uz * car.lane * car.dir * -1;
    const pz = r.z0 + r.uz * car.s + r.ux * car.lane * car.dir * -1;
    // lateral offset sign: for dir=+1 the lane is to the right of travel
    const lx = -r.uz * car.dir, lz = r.ux * car.dir;
    const x = r.x0 + r.ux * car.s + lx * car.lane;
    const z = r.z0 + r.uz * car.s + lz * car.lane;
    const y = terrain.heightAt(x, z);
    car.x = x; car.z = z;
    car.heading = Math.atan2(r.uz * car.dir, r.ux * car.dir);
    const slope = slopeAt(terrain, x, z, r.ux * car.dir, r.uz * car.dir);
    car.group.position.set(x, y, z);
    car.group.rotation.set(0, -car.heading, 0);
    car.pitch = slope;
    car.group.rotateZ(slope);
  }
  function placeTram(t, terrain) {
    const { line } = t;
    const dx = line.x1 - line.x0, dz = line.z1 - line.z0, len = t.len;
    const ux = dx / len, uz = dz / len;
    const x = line.x0 + ux * t.s, z = line.z0 + uz * t.s;
    const y = terrain.heightAt(x, z) + 0.12;
    t.x = x; t.z = z;
    t.heading = Math.atan2(uz * t.dir, ux * t.dir);
    t.group.position.set(x, y, z);
    t.group.rotation.set(0, -t.heading, 0);
  }

  /* ── driving update ── */
  const tmpF = new THREE.Vector3();
  function update(dt, t, nightF) {
    // cars
    for (const car of cars) {
      if (car.driven) { spinWheels(car, dt, car.vDrive || 0); updateLights(car, nightF, car.braking); continue; }
      const r = car.route;
      // slow down if another car is close ahead on the same route & dir
      let target = car.speed;
      for (const o of cars) {
        if (o === car || o.route !== r || o.dir !== car.dir) continue;
        let gap = (o.s - car.s) * car.dir;
        if (gap > 0 && gap < 9.5) target = Math.min(target, Math.max(0, o.v * 0.9));
      }
      car.v = lerp(car.v, target, 1 - Math.exp(-2.2 * dt));
      const braking = car.v < target - 0.2 || target < 0.5;
      car.braking = braking;
      car.s += car.dir * car.v * dt;
      if (car.s > r.len) { car.s = r.len; car.dir = -1; }
      if (car.s < 0) { car.s = 0; car.dir = 1; }
      const lx = -r.uz * car.dir, lz = r.ux * car.dir;
      const x = r.x0 + r.ux * car.s + lx * car.lane;
      const z = r.z0 + r.uz * car.s + lz * car.lane;
      const y = terrain.heightAt(x, z);
      car.x = x; car.z = z;
      const targetH = Math.atan2(r.uz * car.dir, r.ux * car.dir);
      car.heading = rotToward(car.heading, targetH, 3.2 * dt);
      car.group.position.set(x, y, z);
      car.group.rotation.set(0, -car.heading, 0);
      const slope = slopeAt(terrain, x, z, r.ux * car.dir, r.uz * car.dir);
      car.group.rotateZ(slope);
      spinWheels(car, dt, car.v * car.dir);
      updateLights(car, nightF, braking);
    }
    // trams
    for (const tr of trams) {
      tr.s += tr.dir * tr.speed * dt;
      if (tr.s > tr.len - 4) { tr.s = tr.len - 4; tr.dir = -1; }
      if (tr.s < 4) { tr.s = 4; tr.dir = 1; }
      placeTram(tr, terrain);
      spinWheels(tr, dt, tr.speed * tr.dir);
    }
  }

  function spinWheels(spec, dt, speed) {
    spec.wheelSpin += speed * dt / spec.wheelR;
    for (const w of spec.wheels) w.mesh.rotation.z = -spec.wheelSpin * (w.side > 0 ? 1 : 1);
  }

  const _c = new THREE.Color();
  function updateLights(car, nightF, braking) {
    if (!car.lights) return;
    car.lights.headMat.emissiveIntensity = 0.2 + nightF * 2.2;
    car.lights.tailMat.emissiveIntensity = braking ? 1.9 : 0.35 + nightF * 0.75;
  }

  /** nearest car within radius — used by the "press E to drive" prompt */
  function nearestCar(x, z, maxD = 4.2) {
    let best = null, bd = maxD;
    for (const c of cars) {
      if (c.driven) continue;
      const d = Math.hypot(c.x - x, c.z - z);
      if (d < bd) { bd = d; best = c; }
    }
    return best;
  }

  /** list of solid boxes for the player to collide with (world-space AABB approximations) */
  function carBoxes() {
    return cars.map((c) => {
      const hw = c.bounds.wid / 2, hl = c.bounds.len / 2;
      const cs = Math.abs(Math.cos(c.heading)), sn = Math.abs(Math.sin(c.heading));
      const ex = cs * hl + sn * hw, ez = sn * hl + cs * hw;
      return { car: c, x0: c.x - ex, z0: c.z - ez, x1: c.x + ex, z1: c.z + ez, y0: c.group.position.y, y1: c.group.position.y + c.bounds.h };
    });
  }

  return { group, cars, trams, update, nearestCar, carBoxes };
}

/* ══════════════ tram model ══════════════ */
function buildTram() {
  const g = new THREE.Group();
  const len = 32, wid = 2.5, h = 3.35;
  const whiteMat = new THREE.MeshStandardMaterial({ color: 0xf4f5f2, roughness: 0.32, metalness: 0.35 });
  const blueMat = new THREE.MeshStandardMaterial({ color: 0x1c5fa8, roughness: 0.32, metalness: 0.45 });
  const orangeMat = new THREE.MeshStandardMaterial({ color: 0xf08c1a, roughness: 0.4, metalness: 0.3 });
  const darkMat = new THREE.MeshStandardMaterial({ color: 0x22262c, roughness: 0.6, metalness: 0.4 });
  const glass = new THREE.MeshStandardMaterial({ color: 0x152230, roughness: 0.06, metalness: 0.95, envMapIntensity: 1.8 });

  // 5 modules (Citadis style): ends tapered
  const modLens = [6.4, 5.6, 5.6, 5.6, 6.4];
  let cx = -len / 2;
  modLens.forEach((ml, mi) => {
    const isEnd = mi === 0 || mi === modLens.length - 1;
    const sgn = mi === 0 ? -1 : 1;
    // body
    const body = new THREE.Mesh(new THREE.BoxGeometry(ml, h - 0.55, wid), whiteMat);
    body.position.set(cx + ml / 2, 0.55 + (h - 0.55) / 2, 0);
    body.castShadow = true; g.add(body);
    // lower blue skirt
    const skirt = new THREE.Mesh(new THREE.BoxGeometry(ml + 0.02, 0.55, wid + 0.02), blueMat);
    skirt.position.set(cx + ml / 2, 0.55, 0); g.add(skirt);
    // window band
    const wb = new THREE.Mesh(new THREE.BoxGeometry(ml - 0.7, 1.05, wid + 0.03), glass);
    wb.position.set(cx + ml / 2, 2.15, 0); g.add(wb);
    // orange stripe under windows
    const st = new THREE.Mesh(new THREE.BoxGeometry(ml - 0.1, 0.16, wid + 0.04), orangeMat);
    st.position.set(cx + ml / 2, 1.42, 0); g.add(st);
    // roof equipment
    const roof = new THREE.Mesh(new THREE.BoxGeometry(ml - 1.4, 0.34, wid - 0.7), new THREE.MeshStandardMaterial({ color: 0xd9dbd9, roughness: 0.5, metalness: 0.3 }));
    roof.position.set(cx + ml / 2, h + 0.1, 0); g.add(roof);
    // end nose: sloped cab + headlight
    if (isEnd) {
      const nose = new THREE.Mesh(new THREE.BoxGeometry(1.25, 2.2, wid - 0.05), blueMat);
      nose.position.set(cx + (mi === 0 ? 0.25 : ml - 0.25), 1.55, 0);
      nose.rotation.z = sgn * -0.32;
      g.add(nose);
      const ws = new THREE.Mesh(new THREE.BoxGeometry(0.9, 1.0, wid - 0.3), glass);
      ws.position.set(cx + (mi === 0 ? 0.5 : ml - 0.5), 2.3, 0);
      ws.rotation.z = sgn * -0.32;
      g.add(ws);
      const hl = new THREE.Mesh(new THREE.BoxGeometry(0.08, 0.22, 0.5), new THREE.MeshStandardMaterial({ color: 0xfff6d6, emissive: 0xfff0c0, emissiveIntensity: 1.4 }));
      hl.position.set(cx + (mi === 0 ? -0.18 : ml + 0.18), 1.0, 0); g.add(hl);
    }
    // doors (2 per module)
    for (const dOff of [ml * 0.3, ml * 0.7]) {
      for (const z of [-1, 1]) {
        const door = new THREE.Mesh(new THREE.BoxGeometry(1.25, 1.95, 0.04), darkMat);
        door.position.set(cx + dOff, 1.55, z * (wid / 2 + 0.025)); g.add(door);
        const dg = new THREE.Mesh(new THREE.BoxGeometry(0.95, 0.75, 0.05), glass);
        dg.position.set(cx + dOff, 2.05, z * (wid / 2 + 0.03)); g.add(dg);
      }
    }
    // bellows between modules
    if (mi < modLens.length - 1) {
      const bel = new THREE.Mesh(new THREE.BoxGeometry(0.7, h - 0.9, wid - 0.25), darkMat);
      bel.position.set(cx + ml + 0.05, 0.55 + (h - 0.9) / 2, 0); g.add(bel);
    }
    cx += ml + 0.35;
  });
  // pantograph on module 2
  const pMat = darkMat;
  const px = -4.2;
  const base = new THREE.Mesh(new THREE.BoxGeometry(1.2, 0.12, 1.0), pMat); base.position.set(px, h + 0.3, 0); g.add(base);
  const arm1 = new THREE.Mesh(new THREE.BoxGeometry(1.7, 0.07, 0.07), pMat); arm1.position.set(px + 0.55, h + 0.95, 0); arm1.rotation.z = 0.62; g.add(arm1);
  const arm2 = new THREE.Mesh(new THREE.BoxGeometry(1.9, 0.07, 0.07), pMat); arm2.position.set(px - 0.1, h + 1.55, 0); arm2.rotation.z = -0.5; g.add(arm2);
  const bow = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.08, 1.5), pMat); bow.position.set(px - 0.95, h + 2.05, 0); g.add(bow);

  // wheels/bogies: 3 bogies with 2 axles each
  const wheelR = 0.36;
  const wheels = [];
  const bogieX = [-len / 2 + 3.2, 0, len / 2 - 3.2];
  for (const bx of bogieX) {
    for (const ax of [-0.85, 0.85]) {
      for (const z of [-1, 1]) {
        const w = makeWheel(wheelR, 0.16);
        w.position.set(bx + ax, wheelR, z * (wid / 2 - 0.28));
        g.add(w);
        wheels.push({ mesh: w, side: z, front: false });
      }
    }
    const frame = new THREE.Mesh(new THREE.BoxGeometry(2.6, 0.24, wid - 0.8), darkMat);
    frame.position.set(bx, 0.5, 0); g.add(frame);
  }
  return { group: g, lights: null, len, wid, h: h + 2.1, wheelR, wheels, boot: [] };
}

/* ══════════════ helpers ══════════════ */
function slopeAt(terrain, x, z, dx, dz) {
  const d = 1.6;
  const h0 = terrain.heightAt(x - dx * d, z - dz * d);
  const h1 = terrain.heightAt(x + dx * d, z + dz * d);
  return clamp(Math.atan2(h1 - h0, d * 2), -0.22, 0.22);
}
function rotToward(a, b, maxStep) {
  let d = ((b - a + Math.PI) % TAU + TAU) % TAU - Math.PI;
  if (Math.abs(d) <= maxStep) return b;
  return a + Math.sign(d) * maxStep;
}
