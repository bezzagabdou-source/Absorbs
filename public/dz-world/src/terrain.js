/* DZ World — terrain.js
 * The ground of Algeria: a 1040 m × 1040 m sculpted landscape with elevation zones
 * (coast → hills → steppe → Sahara dunes in the south), flattened district pads,
 * the sea in the north, a painted albedo canvas and a detail normal map.
 */
import * as THREE from "three";
import { WORLD, DISTRICTS } from "./layout.js";
import { clamp, lerp, smoothstep, fbm, makeNoise2D, canvas2d, makeTexture, mulberry32 } from "./utils.js";

const SIZE = WORLD.half * 2;
const SEG = 200;
const GRID = SEG + 1;

/* per-district base elevation (metres) — keeps each neighbourhood readable */
const DISTRICT_Y = {
  central: 0, maqam: 5, casbah: 11, bab: 1, hydra: 20, oran: 0,
  tlemcen: 15, constantine: 22, ghardaia: 9, tam: 15, annaba: 1, tizi: 14, bejaia: 1,
};

export function createTerrain() {
  const noise = makeNoise2D(WORLD.seed);
  const noise2 = makeNoise2D(WORLD.seed + 77);

  /** raw landscape before flattening */
  function wild(x, z) {
    // slow rolling base (0..1 elevation factor, matches ZONES)
    const e1 = fbm(noise, x * 0.00115 + 3.1, z * 0.00115 + 7.7, 4);
    const e2 = fbm(noise2, x * 0.004, z * 0.004, 3);
    let elev = 0.5 + 0.42 * e1 + 0.1 * e2; // 0..1

    // Sahara gradient to the south (z grows south)
    const south = smoothstep(140, 470, z);
    elev = lerp(elev, 0.95, south * 0.85);

    // gentle mountain rise on the far west (Atlas-ish)
    const west = smoothstep(-380, -520, x);
    elev = clamp(elev + west * 0.12, 0, 1);

    // fine texture
    let h = elev * 26 + e2 * 2.2 + (noise(x * 0.02, z * 0.02) * 0.4);

    // Sahara dunes: sharp-ish ridges in the south strip
    if (south > 0.05) {
      const dune = Math.abs(Math.sin(x * 0.02 + noise(x * 0.01, z * 0.01) * 2.2) + 0.6 * Math.sin(z * 0.016 + x * 0.004));
      h += south * dune * 5.2;
    }

    // the sea in the north (and the bay of Bejaia in the south-east)
    const seaN = smoothstep(-430, -505, z);
    const seaE = smoothstep(390, 500, x) * smoothstep(150, 250, z);
    const sea = clamp(seaN + seaE, 0, 1);
    h = lerp(h, -7, sea);
    return { h, elev, sea };
  }

  /** final height with district pads blended in (highest-weight district wins) */
  function heightAt(x, z) {
    const w = wild(x, z);
    if (w.sea > 0.55) return w.h;
    let h = w.h, bestW = 0, bestTarget = 0, bestD = null;
    for (const d of DISTRICTS) {
      const dx = x - d.x, dz = z - d.z;
      const dist = Math.hypot(dx, dz);
      if (dist > d.r * 1.95) continue;
      const blend = smoothstep(d.r * 1.9, d.r * 0.9, dist);
      if (blend <= bestW) continue;
      let target = DISTRICT_Y[d.id] ?? 0;
      if (d.id === "casbah") target = target + clamp((dz * -0.9 + dx * 0.4) * 0.11, -6, 7);
      if (d.id === "constantine") target = target + clamp(dist * 0.16, 0, 9);
      // gentle mound at the Maqam plaza edge (a hill the monument sits on)
      if (d.id === "maqam") target += smoothstep(d.r * 0.9, d.r * 0.25, dist) * 1.6;
      bestW = blend; bestTarget = target; bestD = d;
    }
    if (bestD) h = lerp(h, bestTarget, bestW);
    // keep the far corners from going below zero next to water
    return h;
  }

  function elevAt(x, z) { return wild(x, z).elev; }
  function seaAt(x, z) { return wild(x, z).sea; }

  // ── geometry ─────────────────────────────────────────────
  const geo = new THREE.PlaneGeometry(SIZE, SIZE, SEG, SEG);
  geo.rotateX(-Math.PI / 2);
  const pos = geo.attributes.position;
  const uv = geo.attributes.uv;
  const heights = new Float32Array(GRID * GRID);
  const cols = new Float32Array(GRID * GRID * 3);

  const cCoast = new THREE.Color(0x6f8f5a), cHill = new THREE.Color(0x7d8a4e);
  const cSteppe = new THREE.Color(0x9c8f5a), cSahara = new THREE.Color(0xc9a25c);
  const cRock = new THREE.Color(0x8a7f6e), cSandLight = new THREE.Color(0xe0b978);
  const cSea = new THREE.Color(0x6e7d63);
  const tmp = new THREE.Color();

  for (let iz = 0; iz < GRID; iz++) {
    for (let ix = 0; ix < GRID; ix++) {
      // PlaneGeometry rotated: x spans -half..half and z spans -half..half with uv (0,0) at (x=-half, z=-half)
      const i = iz * GRID + ix;
      const x = pos.getX(i), z = pos.getZ(i);
      const w = wild(x, z);
      const h = heightAt(x, z);
      pos.setY(i, h);
      heights[i] = h;

      // colour by elevation factor + noise
      const n = noise(x * 0.012 + 40, z * 0.012 - 12);
      let c;
      if (w.sea > 0.5) c = tmp.copy(cSea);
      else if (w.elev < 0.55) c = tmp.copy(cCoast).lerp(cHill, smoothstep(0.35, 0.55, w.elev));
      else if (w.elev < 0.73) c = tmp.copy(cHill).lerp(cSteppe, smoothstep(0.55, 0.73, w.elev));
      else if (w.elev < 0.88) c = tmp.copy(cSteppe).lerp(cSahara, smoothstep(0.73, 0.88, w.elev));
      else c = tmp.copy(cSahara).lerp(cSandLight, smoothstep(0.88, 1.0, w.elev));
      // rocky tint on the steep north band and on high plateaus
      const rocky = clamp(smoothstep(0.55, 15, h) * 0.25 + Math.abs(n) * 0.25, 0, 0.42);
      c.lerp(cRock, rocky * 0.5);
      // subtle noise brightness
      c.multiplyScalar(0.92 + n * 0.16);
      cols[i * 3] = c.r; cols[i * 3 + 1] = c.g; cols[i * 3 + 2] = c.b;
    }
  }
  geo.setAttribute("color", new THREE.BufferAttribute(cols, 3));
  geo.computeVertexNormals();
  geo.computeBoundingSphere();

  // ── painted albedo canvas (whole map) ────────────────────
  const albedo = paintAlbedo(noise);
  const mapTex = makeTexture(albedo, { wrapS: THREE.ClampToEdgeWrapping, wrapT: THREE.ClampToEdgeWrapping, aniso: 8 });
  // detail normal map (tiling) — gives the ground "tooth" up close
  const detail = makeDetailNormal();

  const mat = new THREE.MeshStandardMaterial({
    map: mapTex,
    normalMap: detail.tex,
    normalScale: new THREE.Vector2(0.9, 0.9),
    roughness: 0.96,
    metalness: 0.0,
    vertexColors: false,
  });
  detail.tex.repeat.set(160, 160);

  const mesh = new THREE.Mesh(geo, mat);
  mesh.receiveShadow = true;
  mesh.name = "terrain";

  // ── water ────────────────────────────────────────────────
  const water = createWater();
  water.position.y = -0.55;

  // height sampler (bilinear on the grid)
  const cell = SIZE / SEG;
  function sampleHeight(x, z) {
    const fx = clamp((x + WORLD.half) / cell, 0, SEG - 0.001);
    const fz = clamp((z + WORLD.half) / cell, 0, SEG - 0.001);
    const x0 = Math.floor(fx), z0 = Math.floor(fz);
    const tx = fx - x0, tz = fz - z0;
    const h00 = heights[z0 * GRID + x0], h10 = heights[z0 * GRID + x0 + 1];
    const h01 = heights[(z0 + 1) * GRID + x0], h11 = heights[(z0 + 1) * GRID + x0 + 1];
    return lerp(lerp(h00, h10, tx), lerp(h01, h11, tx), tz);
  }
  function normalAt(x, z, out = new THREE.Vector3()) {
    const e = 1.2;
    const hL = sampleHeight(x - e, z), hR = sampleHeight(x + e, z);
    const hD = sampleHeight(x, z - e), hU = sampleHeight(x, z + e);
    return out.set(hL - hR, 2 * e, hD - hU).normalize();
  }

  return {
    mesh, water, heightAt: sampleHeight, heightRaw: heightAt, normalAt, elevAt, seaAt,
    size: SIZE, seaLevel: -0.55,
    waterY: water.position.y,
    update(t, camPos) {
      water.material.uniforms.uTime.value = t;
      water.material.uniforms.uCam.value.copy(camPos);
    },
  };
}

/* ───────── painted ground albedo (1024²) ───────── */
function paintAlbedo(noise) {
  const S = 1024;
  const { c, ctx } = canvas2d(S, S);
  const r = mulberry32(WORLD.seed + 5);

  // zone bands by z (north coast → south sahara) with noisy boundaries
  const img = ctx.createImageData(S, S);
  const d = img.data;
  const top = new THREE.Color(0x5f7f52), hill = new THREE.Color(0x74854e);
  const steppe = new THREE.Color(0x9a8b58), sahara = new THREE.Color(0xc59a55), sand = new THREE.Color(0xdcb26e);
  const tmp = new THREE.Color();
  for (let py = 0; py < S; py++) {
    for (let px = 0; px < S; px++) {
      const u = px / S, v = py / S; // u→x (west→east), v→z (north→south)
      const n = noise(u * 9 + 1.5, v * 9 - 2.5) * 0.08 + noise(u * 31, v * 31) * 0.03;
      const south = smoothstep(0.63, 0.94, v + n);
      const hillT = smoothstep(0.32, 0.58, v + 0.25 * noise(u * 4 + 9, v * 4) + n);
      const steppeT = smoothstep(0.52, 0.74, v + n * 1.4 + 0.08 * noise(u * 6, v * 6 + 3));
      tmp.copy(top).lerp(hill, hillT).lerp(steppe, steppeT).lerp(sahara, south);
      tmp.lerp(sand, smoothstep(0.86, 1.0, v + n) * 0.75);
      // organic speckle
      const sp = noise(u * 90, v * 90) * 0.09 + (r() - 0.5) * 0.05;
      const k = 1 + sp;
      const i = (py * S + px) * 4;
      d[i] = clamp(tmp.r * 255 * k, 0, 255);
      d[i + 1] = clamp(tmp.g * 255 * k, 0, 255);
      d[i + 2] = clamp(tmp.b * 255 * k, 0, 255);
      d[i + 3] = 255;
    }
  }
  ctx.putImageData(img, 0, 0);

  // dark green patches (oases / groves) in the south & coast
  for (let i = 0; i < 46; i++) {
    const x = r() * S, y = S * (0.12 + r() * 0.86);
    const rad = 14 + r() * 44;
    const g = ctx.createRadialGradient(x, y, 2, x, y, rad);
    const isOasis = y > S * 0.62;
    g.addColorStop(0, isOasis ? "rgba(52,110,60,.55)" : "rgba(48,92,44,.32)");
    g.addColorStop(1, "rgba(48,92,44,0)");
    ctx.fillStyle = g;
    ctx.beginPath(); ctx.ellipse(x, y, rad * (1.3 + r()), rad * 0.8, r() * 3, 0, Math.PI * 2); ctx.fill();
  }
  // dune ripples in the far south (v > 0.72)
  ctx.lineCap = "round";
  for (let i = 0; i < 130; i++) {
    const y = S * (0.68 + r() * 0.32), x = r() * S, w = 60 + r() * 200;
    ctx.strokeStyle = r() < 0.5 ? "rgba(255,232,180,.22)" : "rgba(120,80,35,.2)";
    ctx.lineWidth = 3 + r() * 6;
    ctx.beginPath();
    ctx.moveTo(x, y);
    ctx.bezierCurveTo(x + w * 0.3, y - 14 - r() * 10, x + w * 0.7, y + 12 + r() * 8, x + w, y - 4);
    ctx.stroke();
  }
  // coast: pale beach band at the very north (v < 0.09) and along the east bay
  const beach = ctx.createLinearGradient(0, 0, 0, S * 0.1);
  beach.addColorStop(0, "rgba(226,205,160,.85)"); beach.addColorStop(1, "rgba(226,205,160,0)");
  ctx.fillStyle = beach; ctx.fillRect(0, 0, S, S * 0.1);
  const beachE = ctx.createLinearGradient(S, S * 0.25, S * 0.9, S * 0.45);
  beachE.addColorStop(0, "rgba(226,205,160,.7)"); beachE.addColorStop(1, "rgba(226,205,160,0)");
  ctx.fillStyle = beachE; ctx.fillRect(S * 0.86, S * 0.22, S * 0.14, S * 0.24);

  // fine grain
  const g2 = ctx.getImageData(0, 0, S, S);
  const dd = g2.data;
  for (let i = 0; i < dd.length; i += 4) {
    const g = (r() - 0.5) * 16;
    dd[i] += g; dd[i + 1] += g; dd[i + 2] += g;
  }
  ctx.putImageData(g2, 0, 0);
  return c;
}

/* ───────── tiling detail normal map for the ground ───────── */
function makeDetailNormal() {
  const S = 256;
  const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#808080"; ctx.fillRect(0, 0, S, S);
  const r = mulberry32(4242);
  for (let i = 0; i < 5200; i++) {
    const v = 100 + Math.floor(r() * 60);
    ctx.fillStyle = `rgba(${v},${v},${v},.5)`;
    ctx.fillRect(r() * S, r() * S, 1 + r() * 2.5, 1 + r() * 2.5);
  }
  // import lazily to avoid a cycle: inline Sobel here
  const w = S, h = S;
  const src = ctx.getImageData(0, 0, w, h).data;
  const lum = new Float32Array(w * h);
  for (let i = 0, p = 0; i < lum.length; i++, p += 4) lum[i] = (src[p] * 0.299 + src[p + 1] * 0.587 + src[p + 2] * 0.114) / 255;
  const out = canvas2d(w, h);
  const img = out.ctx.createImageData(w, h);
  const at = (x, y) => lum[((y + h) % h) * w + ((x + w) % w)];
  const strength = 3.4;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const dx = (at(x + 1, y) - at(x - 1, y)) * strength;
    const dy = (at(x, y + 1) - at(x, y - 1)) * strength;
    const nx = -dx / Math.hypot(dx, dy, 1), ny = -dy / Math.hypot(dx, dy, 1);
    const nz = Math.sqrt(Math.max(0, 1 - nx * nx - ny * ny));
    const p = (y * w + x) * 4;
    img.data[p] = (nx * 0.5 + 0.5) * 255;
    img.data[p + 1] = (ny * 0.5 + 0.5) * 255;
    img.data[p + 2] = (nz * 0.5 + 0.5) * 255;
    img.data[p + 3] = 255;
  }
  out.ctx.putImageData(img, 0, 0);
  const tex = new THREE.CanvasTexture(out.c);
  tex.colorSpace = THREE.NoColorSpace;
  tex.wrapS = tex.wrapT = THREE.RepeatWrapping;
  tex.anisotropy = 4;
  tex.needsUpdate = true;
  return { tex };
}

/* ───────── sea shader ───────── */
function createWater() {
  const geo = new THREE.PlaneGeometry(3400, 3400, 1, 1);
  geo.rotateX(-Math.PI / 2);
  const mat = new THREE.ShaderMaterial({
    transparent: true,
    depthWrite: false,
    uniforms: {
      uTime: { value: 0 },
      uCam: { value: new THREE.Vector3() },
      uShallow: { value: new THREE.Color(0x2e7f96) },
      uDeep: { value: new THREE.Color(0x0d3a55) },
      uSky: { value: new THREE.Color(0x9fc3e8) },
      uSun: { value: new THREE.Vector3(0.5, 0.6, 0.4) },
      uHorizon: { value: new THREE.Color(0x9fc3e8) },
      uNight: { value: 0 },
      uFogDensity: { value: 0.00105 },
    },
    vertexShader: /* glsl */`
      varying vec3 vW;
      void main() {
        vec4 wp = modelMatrix * vec4(position, 1.0);
        vW = wp.xyz;
        gl_Position = projectionMatrix * viewMatrix * wp;
      }`,
    fragmentShader: /* glsl */`
      precision highp float;
      varying vec3 vW;
      uniform float uTime, uNight, uFogDensity;
      uniform vec3 uCam, uShallow, uDeep, uSky, uSun, uHorizon;

      float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
      float noise(vec2 p) {
        vec2 i = floor(p), f = fract(p);
        vec2 u = f * f * (3.0 - 2.0 * f);
        return mix(mix(hash(i), hash(i + vec2(1, 0)), u.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), u.x), u.y);
      }
      float wave(vec2 p, float t) {
        float w = noise(p * 0.11 + vec2(t * 0.35, t * 0.18)) * 0.6
                + noise(p * 0.27 - vec2(t * 0.22, t * 0.4)) * 0.3
                + noise(p * 0.71 + vec2(t * 0.5, -t * 0.3)) * 0.1;
        return w;
      }
      void main() {
        vec2 p = vW.xz;
        float w = wave(p, uTime);
        float e = 0.75;
        float wx = wave(p + vec2(e, 0.0), uTime) - w;
        float wz = wave(p + vec2(0.0, e), uTime) - w;
        vec3 n = normalize(vec3(-wx * 6.0, 1.0, -wz * 6.0));
        vec3 v = normalize(uCam - vW);
        float fres = pow(1.0 - max(dot(n, v), 0.0), 3.0);
        float depthMix = smoothstep(0.25, 0.85, w);
        vec3 base = mix(uShallow, uDeep, depthMix);
        vec3 col = mix(base, uSky, fres * 0.75);
        // sun glints
        vec3 r = reflect(-v, n);
        float spec = pow(max(dot(r, normalize(uSun)), 0.0), 90.0);
        col += vec3(1.0, 0.95, 0.85) * spec * (1.2 - uNight * 1.05);
        // foam-ish crests
        float foam = smoothstep(0.72, 0.86, w) * 0.25 * (1.0 - uNight * 0.6);
        col = mix(col, vec3(0.92, 0.96, 1.0), foam);
        col *= mix(1.0, 0.55, uNight);
        // distance haze: far water melts into the horizon exactly like the fog does
        float dist = length(uCam - vW);
        float haze = 1.0 - exp(-pow(dist * uFogDensity * 1.25, 2.0));
        col = mix(col, uHorizon, clamp(haze, 0.0, 1.0));
        gl_FragColor = vec4(col, mix(0.9, 1.0, haze));
      }`,
  });
  const mesh = new THREE.Mesh(geo, mat);
  mesh.name = "water";
  mesh.renderOrder = 1;
  return mesh;
}
