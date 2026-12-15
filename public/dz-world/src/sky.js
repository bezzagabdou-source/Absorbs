/* DZ World — sky.js
 * Sky dome (custom shader: gradient + sun + moon + stars + drifting clouds),
 * a full time-of-day system driven by an hour-of-day keyframe table,
 * and the lighting rig (sun with shadows, hemisphere, ambient, fog).
 */
import * as THREE from "three";
import { clamp, lerp, smoothstep } from "./utils.js";

/* keyframes: hour → palette. Colours are sRGB hex. */
const SKY_KEYS = [
  { h: 0.0,  top: 0x060b1d, hor: 0x12203f, sun: 0x9db7ff, si: 0.22, hs: 0x2c3d70, hg: 0x10131c, hi: 0.55, fog: 0x0d1830, exp: 1.05, amb: 0x2a3558, ai: 0.32 },
  { h: 5.0,  top: 0x0b1230, hor: 0x2a2f55, sun: 0xffb37a, si: 0.25, hs: 0x3a4670, hg: 0x1a1a20, hi: 0.6,  fog: 0x1e2440, exp: 1.02, amb: 0x3a4066, ai: 0.34 },
  { h: 6.6,  top: 0x2d5a9e, hor: 0xffb46a, sun: 0xffc27a, si: 1.35, hs: 0x7da2d8, hg: 0x5a4a3a, hi: 0.72, fog: 0xe0a878, exp: 1.0,  amb: 0x6a78a0, ai: 0.35 },
  { h: 9.0,  top: 0x4f8bd6, hor: 0xcfe4f5, sun: 0xfff2dc, si: 2.6,  hs: 0xa8c8f0, hg: 0x8a7a5c, hi: 0.95, fog: 0xbdd6ea, exp: 1.0,  amb: 0x8aa0c0, ai: 0.32 },
  { h: 12.5, top: 0x2f74cf, hor: 0xa8d2f5, sun: 0xffffff, si: 3.1,  hs: 0xb8d8ff, hg: 0x9a8a66, hi: 1.0,  fog: 0xa6cdea, exp: 1.02, amb: 0x9ab2d2, ai: 0.3 },
  { h: 16.0, top: 0x3a7ad0, hor: 0xc0daf0, sun: 0xfff0d0, si: 2.8,  hs: 0xb0cdee, hg: 0x94845f, hi: 0.95, fog: 0xb2d0e8, exp: 1.0,  amb: 0x94aacd, ai: 0.31 },
  { h: 18.2, top: 0x27498f, hor: 0xff9350, sun: 0xffb066, si: 2.3,  hs: 0x8c7aa8, hg: 0x6a4a3a, hi: 0.68, fog: 0xd98a5c, exp: 1.04, amb: 0x7a6a95, ai: 0.36 },
  { h: 19.4, top: 0x131d4a, hor: 0xd8623a, sun: 0xff8a4a, si: 1.1,  hs: 0x51528a, hg: 0x33251f, hi: 0.58, fog: 0x6e3a3a, exp: 1.06, amb: 0x4a4468, ai: 0.36 },
  { h: 20.6, top: 0x081026, hor: 0x2a2d55, sun: 0x9db7ff, si: 0.25, hs: 0x2f3f6e, hg: 0x0f1218, hi: 0.56, fog: 0x141c38, exp: 1.05, amb: 0x2a3458, ai: 0.32 },
  { h: 24.0, top: 0x060b1d, hor: 0x12203f, sun: 0x9db7ff, si: 0.22, hs: 0x2c3d70, hg: 0x10131c, hi: 0.55, fog: 0x0d1830, exp: 1.05, amb: 0x2a3558, ai: 0.32 },
];

const _cA = new THREE.Color(), _cB = new THREE.Color();
function lerpHex(a, b, t, out) {
  _cA.setHex(a); _cB.setHex(b);
  out.copy(_cA).lerp(_cB, t);
  return out;
}

export function skyParamsAt(hour) {
  const h = ((hour % 24) + 24) % 24;
  let a = SKY_KEYS[0], b = SKY_KEYS[SKY_KEYS.length - 1];
  for (let i = 0; i < SKY_KEYS.length - 1; i++) {
    if (h >= SKY_KEYS[i].h && h <= SKY_KEYS[i + 1].h) { a = SKY_KEYS[i]; b = SKY_KEYS[i + 1]; break; }
  }
  const t = smoothstep(a.h, b.h, h);
  const p = {
    hour: h,
    top: new THREE.Color(), hor: new THREE.Color(), sunColor: new THREE.Color(),
    hemiSky: new THREE.Color(), hemiGround: new THREE.Color(), fog: new THREE.Color(), amb: new THREE.Color(),
    sunIntensity: lerp(a.si, b.si, t), hemiIntensity: lerp(a.hi, b.hi, t), ambIntensity: lerp(a.ai, b.ai, t), exposure: lerp(a.exp, b.exp, t),
  };
  lerpHex(a.top, b.top, t, p.top);
  lerpHex(a.hor, b.hor, t, p.hor);
  lerpHex(a.sun, b.sun, t, p.sunColor);
  lerpHex(a.hs, b.hs, t, p.hemiSky);
  lerpHex(a.hg, b.hg, t, p.hemiGround);
  lerpHex(a.fog, b.fog, t, p.fog);
  lerpHex(a.amb, b.amb, t, p.amb);
  // sun direction: rises in the east (+x at 6h) and sets in the west (−x at 18h)
  const ang = ((h - 6) / 12) * Math.PI; // 0 at sunrise, PI at sunset
  const elev = Math.sin(ang);
  const dir = new THREE.Vector3(Math.cos(ang), Math.max(elev, -1), 0.42).normalize();
  // when the sun is below the horizon, use the same direction for the moon (opposite-ish)
  p.sunDir = dir;
  p.isNight = elev < -0.08;
  p.sunElevation = elev;
  return p;
}

const SKY_VERT = /* glsl */ `
varying vec3 vDir;
void main() {
  vDir = normalize(position);
  vec4 mv = modelViewMatrix * vec4(position, 1.0);
  gl_Position = projectionMatrix * mv;
  gl_Position.z = gl_Position.w; // push to far plane
}`;

const SKY_FRAG = /* glsl */ `
precision highp float;
varying vec3 vDir;
uniform vec3 uTop;
uniform vec3 uHorizon;
uniform vec3 uSunColor;
uniform vec3 uSunDir;
uniform float uTime;
uniform float uCloudCover;
uniform float uStars;
uniform float uSunSize;
uniform float uNight;

float hash21(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float noise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  vec2 u = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash21(i), hash21(i + vec2(1.0, 0.0)), u.x), mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), u.x), u.y);
}
float fbm(vec2 p) {
  float s = 0.0, a = 0.5;
  for (int i = 0; i < 5; i++) { s += a * noise(p); p = p * 2.03 + vec2(17.7, 9.2); a *= 0.5; }
  return s;
}
void main() {
  vec3 d = normalize(vDir);
  float h = clamp(d.y, -0.08, 1.0);
  // gradient: horizon band → top
  float t = pow(clamp(h, 0.0, 1.0), 0.42);
  vec3 col = mix(uHorizon, uTop, t);
  // warm band near the horizon around the sun azimuth
  float sunAmt = max(dot(d, normalize(uSunDir)), 0.0);
  float horizonBoost = exp(-abs(d.y) * 9.0) * pow(sunAmt, 2.0) * 0.55;
  col += uSunColor * horizonBoost * 0.5;

  // sun disc + glow
  float cosSun = dot(d, normalize(uSunDir));
  float disc = smoothstep(1.0 - uSunSize, 1.0 - uSunSize * 0.55, cosSun);
  float glow = pow(max(cosSun, 0.0), 64.0) * 0.55 + pow(max(cosSun, 0.0), 8.0) * 0.18;
  col += uSunColor * (disc * 1.8 + glow) * (1.0 - uNight * 0.85);

  // moon (opposite hemisphere)
  if (uNight > 0.01) {
    vec3 md = normalize(vec3(-uSunDir.x * 0.6, 0.55, -0.5));
    float cm = dot(d, md);
    float mdisc = smoothstep(0.9985, 0.9994, cm);
    float mglow = pow(max(cm, 0.0), 180.0) * 0.35;
    vec3 mcol = vec3(0.82, 0.88, 1.0);
    col += mcol * (mdisc * 1.5 + mglow) * uNight;
  }

  // stars
  if (uStars > 0.01 && d.y > -0.02) {
    vec2 sp = d.xz / (d.y + 0.35) * 32.0;
    vec2 gid = floor(sp);
    vec2 gf = fract(sp) - 0.5;
    float rnd = hash21(gid);
    float star = smoothstep(0.985, 1.0, rnd) * smoothstep(0.42, 0.0, length(gf + (vec2(hash21(gid + 3.1), hash21(gid + 7.7)) - 0.5) * 0.7));
    float tw = 0.65 + 0.35 * sin(uTime * (1.5 + rnd * 4.0) + rnd * 40.0);
    col += vec3(star) * tw * uStars * smoothstep(-0.02, 0.3, d.y) * 0.9;
  }

  // clouds on a virtual plane
  if (d.y > 0.015) {
    vec2 uv = d.xz / (d.y + 0.12);
    float c = fbm(uv * 0.9 + vec2(uTime * 0.012, uTime * 0.004));
    float c2 = fbm(uv * 2.2 - vec2(uTime * 0.02, 0.0));
    float cover = smoothstep(1.0 - uCloudCover, 1.0 - uCloudCover + 0.28, c * 0.78 + c2 * 0.22);
    float lit = pow(max(dot(d, normalize(uSunDir)), 0.0), 3.0);
    vec3 cloudCol = mix(vec3(0.62, 0.66, 0.74), vec3(1.0, 0.98, 0.95), 0.35 + 0.4 * (1.0 - uNight));
    cloudCol = mix(cloudCol, uSunColor * 1.15, lit * 0.55);
    cloudCol *= mix(0.55, 1.0, 1.0 - uNight * 0.75);
    float fade = smoothstep(0.015, 0.16, d.y);
    col = mix(col, cloudCol, cover * fade * 0.82);
  }

  // slight vignette toward the nadir
  col *= mix(0.72, 1.0, smoothstep(-0.08, 0.12, d.y));
  gl_FragColor = vec4(col, 1.0);
}`;

export class SkySystem {
  constructor(scene, renderer) {
    this.scene = scene;
    this.renderer = renderer;
    this.hour = 17.3;
    this.mode = "sunset"; // day | sunset | night | cycle
    this.cycleSpeed = 0.09; // hours per real second at 1x
    this.timeScale = 1;

    this.uniforms = {
      uTop: { value: new THREE.Color(0x27498f) },
      uHorizon: { value: new THREE.Color(0xff9350) },
      uSunColor: { value: new THREE.Color(0xffb066) },
      uSunDir: { value: new THREE.Vector3(0.6, 0.3, 0.4) },
      uTime: { value: 0 },
      uCloudCover: { value: 0.42 },
      uStars: { value: 0 },
      uSunSize: { value: 0.0016 },
      uNight: { value: 0 },
    };
    const geo = new THREE.SphereGeometry(1600, 32, 20);
    const mat = new THREE.ShaderMaterial({
      vertexShader: SKY_VERT, fragmentShader: SKY_FRAG, uniforms: this.uniforms,
      side: THREE.BackSide, depthWrite: false, fog: false,
    });
    this.dome = new THREE.Mesh(geo, mat);
    this.dome.frustumCulled = false;
    this.dome.renderOrder = -10;
    scene.add(this.dome);

    // lights
    this.sun = new THREE.DirectionalLight(0xffffff, 2.5);
    this.sun.castShadow = true;
    this.sun.shadow.mapSize.set(2048, 2048);
    this.sun.shadow.camera.left = -110; this.sun.shadow.camera.right = 110; this.sun.shadow.camera.top = 110; this.sun.shadow.camera.bottom = -110;
    const sc = this.sun.shadow.camera;
    sc.near = 1; sc.far = 520; sc.left = -95; sc.right = 95; sc.top = 95; sc.bottom = -95;
    this.sun.shadow.bias = -0.0006;
    this.sun.shadow.normalBias = 0.35;
    scene.add(this.sun);
    scene.add(this.sun.target);

    this.hemi = new THREE.HemisphereLight(0xb8d8ff, 0x8a7a5c, 0.9);
    scene.add(this.hemi);
    this.ambient = new THREE.AmbientLight(0x8aa0c0, 0.32);
    scene.add(this.ambient);

    scene.fog = new THREE.FogExp2(0xbdd6ea, 0.00115);

    this.params = skyParamsAt(this.hour);
    this._target = null;
    this._tmp = new THREE.Color();
    this.setTime("sunset", true);
  }

  /** switch preset instantly (or animate via hour tweening) */
  setTime(mode, instant = false) {
    this.mode = mode;
    const targets = { day: 12.5, sunset: 17.9, night: 22.5, cycle: null };
    if (mode !== "cycle") this._target = targets[mode] ?? 17.9;
    if (instant && this._target !== null) { this.hour = this._target; this._apply(this.params = skyParamsAt(this.hour)); }
    else if (instant) this._apply(this.params = skyParamsAt(this.hour));
  }

  /** returns human clock string "17:32" and an icon */
  clock() {
    const h = ((this.hour % 24) + 24) % 24;
    const hh = Math.floor(h), mm = Math.floor((h - hh) * 60);
    const icon = hh >= 6 && hh < 8 ? "🌅" : hh >= 8 && hh < 17 ? "☀️" : hh >= 17 && hh < 20 ? "🌇" : "🌙";
    return `${icon} ${String(hh).padStart(2, "0")}:${String(mm).padStart(2, "0")}`;
  }

  _apply(p) {
    this.uniforms.uTop.value.copy(p.top);
    this.uniforms.uHorizon.value.copy(p.hor);
    this.uniforms.uSunColor.value.copy(p.sunColor);
    this.uniforms.uSunDir.value.copy(p.sunDir);
    this.uniforms.uNight.value = p.isNight ? 1 : 0;
    this.uniforms.uStars.value = clamp(1 - smoothstep(-0.25, 0.05, p.sunElevation), 0, 1);
    this.uniforms.uCloudCover.value = 0.36 + 0.12 * Math.sin(p.hour * 0.7);

    this.sun.color.copy(p.sunColor);
    this.sun.intensity = p.isNight ? 0.55 : p.sunIntensity;
    if (p.isNight) {
      // moonlight direction (a fixed cool key light so the city reads at night)
      this.sun.color.setHex(0x9db7ff);
      this.sun.intensity = 1.0;
      this._moonDir = this._moonDir || new THREE.Vector3(-0.45, 0.75, -0.4);
    }
    this.hemi.color.copy(p.hemiSky);
    this.hemi.groundColor.copy(p.hemiGround);
    this.hemi.intensity = p.hemiIntensity;
    this.ambient.color.copy(p.amb);
    this.ambient.intensity = p.ambIntensity;
    this.scene.fog.color.copy(p.fog);
    this.scene.fog.density = p.isNight ? 0.00135 : 0.00105;
    this.renderer.toneMappingExposure = p.exposure;
    this.params = p;
  }

  /** call every frame */
  update(dt, focus, camera) {
    if (this.mode === "cycle") {
      this.hour = (this.hour + dt * this.cycleSpeed * this.timeScale) % 24;
    } else if (this._target !== null && Math.abs(this._target - this.hour) > 0.01) {
      // tween towards the target hour (shortest way on the 24h clock)
      let diff = this._target - this.hour;
      if (diff > 12) diff -= 24; if (diff < -12) diff += 24;
      this.hour = (this.hour + diff * Math.min(1, dt * 1.6) + 24) % 24;
    }
    const p = skyParamsAt(this.hour);
    this._apply(p);
    this.uniforms.uTime.value += dt;

    // sun follows the player with shadow frustum snapping (no shimmering)
    let dir = p.isNight && this._moonDir ? this._moonDir : p.sunDir;
    if (p.isNight) dir = this._moonDir || dir;
    if (dir.y < 0.12) { dir = dir.clone(); dir.y = 0.12; dir.normalize(); }
    const dist = 200;
    const tx = Math.round(focus.x / 4) * 4, tz = Math.round(focus.z / 4) * 4;
    this.sun.target.position.set(tx, 0, tz);
    this.sun.position.set(tx + dir.x * dist, Math.max(30, dir.y * dist), tz + dir.z * dist);
    this.sun.target.updateMatrixWorld();

    // keep the sky dome centred on the camera
    if (camera) this.dome.position.copy(camera.position);
  }

  get isNight() { return this.params.isNight; }
  get nightFactor() { return clamp(1 - smoothstep(-0.22, 0.06, this.params.sunElevation), 0, 1); }
  get goldenFactor() { // 1 during sunset/sunrise
    const e = this.params.sunElevation;
    return clamp(1 - Math.abs(e - 0.12) / 0.3, 0, 1);
  }
}
