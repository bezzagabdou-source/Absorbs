/**
 * ALGER HOMTI — render engine.
 *
 * Three.js (MIT) WebGL2 renderer with:
 *   • physically-toned lighting (ACES filmic, sRGB output, PCF soft shadows)
 *   • a custom sky shader (golden-hour Algiers, sun disc, haze, stars)
 *   • optional Unreal bloom for the neon / shop-sign glow
 *   • adaptive quality: every tier rebuilds shadow maps, pixel ratio, fog and
 *     post-processing without reloading the world
 *   • an automatic performance governor that drops resolution before the
 *     phone ever stutters hard
 */

import * as THREE from 'three';
import { EffectComposer } from 'three/examples/jsm/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/examples/jsm/postprocessing/RenderPass.js';
import { UnrealBloomPass } from 'three/examples/jsm/postprocessing/UnrealBloomPass.js';
import { OutputPass } from 'three/examples/jsm/postprocessing/OutputPass.js';
import { setAnisotropy } from '../world/textures.js';

const SKY_VERT = /* glsl */ `
  varying vec3 vWorld;
  void main() {
    vec4 wp = modelMatrix * vec4(position, 1.0);
    vWorld = wp.xyz;
    gl_Position = projectionMatrix * viewMatrix * wp;
  }
`;

const SKY_FRAG = /* glsl */ `
  varying vec3 vWorld;
  uniform vec3 uTop;
  uniform vec3 uHorizon;
  uniform vec3 uSunColor;
  uniform vec3 uSunDir;
  uniform float uStars;
  uniform float uHaze;

  float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
  }

  void main() {
    vec3 dir = normalize(vWorld);
    float h = clamp(dir.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 sky = mix(uHorizon, uTop, pow(smoothstep(0.48, 1.0, h), 0.85));
    // warm haze band near the horizon
    float haze = pow(1.0 - clamp(dir.y, 0.0, 1.0), 6.0);
    sky = mix(sky, uHorizon * 1.12, haze * uHaze);

    float sd = max(dot(dir, normalize(uSunDir)), 0.0);
    // sun disc + two-stage glow
    sky += uSunColor * pow(sd, 900.0) * 6.0;
    sky += uSunColor * pow(sd, 22.0) * 0.55;
    sky += uSunColor * pow(sd, 5.0) * 0.16;

    // stars
    if (uStars > 0.01) {
      vec2 uv = floor(dir.xz * 260.0);
      float star = step(0.9985, hash(uv)) * smoothstep(0.02, 0.35, dir.y);
      sky += vec3(0.8, 0.9, 1.0) * star * uStars * 1.4;
    }
    gl_FragColor = vec4(sky, 1.0);
  }
`;

export class Engine {
  constructor(canvas, preset) {
    this.canvas = canvas;
    this.preset = preset;

    this.renderer = new THREE.WebGLRenderer({
      canvas,
      antialias: preset.msaa > 0,
      powerPreference: 'high-performance',
      alpha: false,
      stencil: false,
      depth: true,
      preserveDrawingBuffer: false,
    });
    this.renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, preset.pixelRatio));
    this.renderer.shadowMap.enabled = preset.shadows;
    this.renderer.shadowMap.type = preset.shadowSoft ? THREE.PCFSoftShadowMap : THREE.PCFShadowMap;
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.renderer.toneMappingExposure = 1.02;
    this.renderer.outputColorSpace = THREE.SRGBColorSpace;
    this.renderer.info.autoReset = false;

    this.scene = new THREE.Scene();
    this.camera = new THREE.PerspectiveCamera(preset.fov, 1, 0.25, preset.drawDistance + 260);

    this.clock = new THREE.Clock();
    this.time = 0;
    this.sunDir = new THREE.Vector3(-0.55, 0.42, 0.72).normalize();

    this._buildSky();
    this._buildLights();
    this._buildFog();
    this._buildComposer();

    this._onResize = () => this.resize();
    window.addEventListener('resize', this._onResize);
    window.addEventListener('orientationchange', this._onResize);
    this.resize();

    // frame-time governor
    this._frameTimes = new Float32Array(90);
    this._frameIdx = 0;
    this._slowRun = 0;
    this._fastRun = 0;
    this.autoQuality = true;
    this._resScale = 1;
    this.fps = 60;
    this.onAutoQuality = null;
  }

  _buildSky() {
    this.skyUniforms = {
      uTop: { value: new THREE.Color('#2c6fb5') },
      uHorizon: { value: new THREE.Color('#f6c98d') },
      uSunColor: { value: new THREE.Color('#ffe1b0') },
      uSunDir: { value: this.sunDir.clone() },
      uStars: { value: 0.0 },
      uHaze: { value: 0.8 },
    };
    const geo = new THREE.SphereGeometry(1200, 32, 20);
    const mat = new THREE.ShaderMaterial({
      uniforms: this.skyUniforms,
      vertexShader: SKY_VERT,
      fragmentShader: SKY_FRAG,
      side: THREE.BackSide,
      depthWrite: false,
      fog: false,
    });
    this.sky = new THREE.Mesh(geo, mat);
    this.sky.frustumCulled = false;
    this.sky.renderOrder = -1000;
    this.scene.add(this.sky);

    // distant sea haze band so the horizon reads as the Mediterranean
    const horizonGeo = new THREE.CylinderGeometry(1100, 1100, 90, 48, 1, true);
    const horizonMat = new THREE.MeshBasicMaterial({
      color: new THREE.Color('#e9c39a'),
      transparent: true,
      opacity: 0.35,
      side: THREE.BackSide,
      depthWrite: false,
      fog: false,
    });
    this.horizon = new THREE.Mesh(horizonGeo, horizonMat);
    this.horizon.position.y = -20;
    this.horizon.renderOrder = -999;
    this.horizon.frustumCulled = false;
    this.scene.add(this.horizon);
  }

  _buildLights() {
    this.hemi = new THREE.HemisphereLight(0xdfeeff, 0xb08a5c, 0.85);
    this.scene.add(this.hemi);

    this.sun = new THREE.DirectionalLight(0xffe3b8, 2.5);
    this.sun.position.copy(this.sunDir.clone().multiplyScalar(180));
    this.sun.castShadow = this.preset.shadows;
    this.sun.shadow.mapSize.set(this.preset.shadowMap || 1024, this.preset.shadowMap || 1024);
    const s = 130;
    this.sun.shadow.camera.left = -s;
    this.sun.shadow.camera.right = s;
    this.sun.shadow.camera.top = s;
    this.sun.shadow.camera.bottom = -s;
    this.sun.shadow.camera.near = 1;
    this.sun.shadow.camera.far = 460;
    this.sun.shadow.bias = -0.00022;
    this.sun.shadow.normalBias = 0.045;
    this.scene.add(this.sun);
    this.scene.add(this.sun.target);

    // cool bounce from the sea so shadows are never black
    this.fill = new THREE.DirectionalLight(0x9ecbff, 0.42);
    this.fill.position.set(120, 60, -160);
    this.scene.add(this.fill);

    // warm bounce off the limestone
    this.bounce = new THREE.DirectionalLight(0xffc98a, 0.24);
    this.bounce.position.set(-90, -30, 90);
    this.scene.add(this.bounce);
  }

  _buildFog() {
    this.fog = new THREE.Fog(new THREE.Color('#e6c9a4'), this.preset.fogNear, this.preset.fogFar);
    this.scene.fog = this.fog;
  }

  _buildComposer() {
    this.composer = null;
    if (!this.preset.bloom) return;
    const size = new THREE.Vector2();
    this.renderer.getSize(size);
    this.composer = new EffectComposer(this.renderer);
    this.composer.setSize(size.x, size.y);
    this.renderPass = new RenderPass(this.scene, this.camera);
    this.composer.addPass(this.renderPass);

    const w = Math.max(8, Math.floor(size.x * (this.preset.bloomRes || 0.5)));
    const h = Math.max(8, Math.floor(size.y * (this.preset.bloomRes || 0.5)));
    this.bloomPass = new UnrealBloomPass(new THREE.Vector2(w, h), this.preset.bloomStrength, this.preset.bloomRadius, 0.72);
    this.composer.addPass(this.bloomPass);
    this.composer.addPass(new OutputPass());
  }

  rebuildComposer() {
    if (this.composer) {
      this.composer.dispose?.();
      this.composer = null;
    }
    this._buildComposer();
    this.resize();
  }

  resize() {
    const w = window.innerWidth;
    const h = window.innerHeight;
    const dpr = Math.min(window.devicePixelRatio || 1, this.preset.pixelRatio) * this._resScale;
    this.renderer.setPixelRatio(Math.max(0.6, dpr));
    this.renderer.setSize(w, h, false);
    this.camera.aspect = w / h;
    this.camera.updateProjectionMatrix();
    this.camera.fov = this.preset.fov;
    this.camera.far = this.preset.drawDistance + 260;
    this.camera.updateProjectionMatrix();
    if (this.composer) {
      this.composer.setPixelRatio?.(Math.max(0.6, dpr));
      this.composer.setSize(w, h);
      if (this.bloomPass) this.bloomPass.resolution.set(w * 0.5, h * 0.5);
    }
  }

  /** Default quality mandated by the brief: ULTRA on first launch. */
  applyPreset(preset, { keepResScale = true } = {}) {
    const shadowsChanged = preset.shadows !== this.preset.shadows || preset.shadowMap !== this.preset.shadowMap;
    const bloomChanged = preset.bloom !== this.preset.bloom || preset.bloomStrength !== this.preset.bloomStrength;
    const msaaChanged = preset.msaa !== this.preset.msaa;
    this.preset = preset;
    if (!keepResScale) this._resScale = 1;

    setAnisotropy(preset.anisotropy);
    this.renderer.shadowMap.enabled = preset.shadows;
    this.renderer.shadowMap.type = preset.shadowSoft ? THREE.PCFSoftShadowMap : THREE.PCFShadowMap;
    this.sun.castShadow = preset.shadows;
    if (shadowsChanged) {
      if (this.sun.shadow.map) {
        this.sun.shadow.map.dispose();
        this.sun.shadow.map = null;
      }
      this.sun.shadow.mapSize.set(preset.shadowMap || 512, preset.shadowMap || 512);
      this.sun.shadow.needsUpdate = true;
    }
    this.scene.fog.near = preset.fogNear;
    this.scene.fog.far = preset.fogFar;
    if (bloomChanged || msaaChanged) this.rebuildComposer();
    this.camera.fov = preset.fov;
    this.camera.updateProjectionMatrix();
    this.resize();
  }

  /** Follow the player with the shadow frustum so shadows stay crisp far out. */
  updateShadowFocus(target, radius = 110) {
    if (!this.sun.castShadow) return;
    this.sun.target.position.set(target.x, 0, target.z);
    this.sun.position.set(target.x - this.sunDir.x * 170, this.sunDir.y * 170, target.z - this.sunDir.z * 170);
    const cam = this.sun.shadow.camera;
    if (cam.right !== radius) {
      cam.left = -radius;
      cam.right = radius;
      cam.top = radius;
      cam.bottom = -radius;
      cam.updateProjectionMatrix();
    }
    this.sun.target.updateMatrixWorld();
  }

  setTimeOfDay(t) {
    // t: 0 = dawn, 0.5 = noon, 1 = dusk
    const elev = Math.sin(t * Math.PI) * 0.75 + 0.06;
    const azim = -0.9 + t * 1.9;
    this.sunDir.set(Math.cos(azim) * Math.cos(elev * 1.2), elev, Math.sin(azim) * Math.cos(elev * 1.2)).normalize();
    this.skyUniforms.uSunDir.value.copy(this.sunDir);
    const warm = 1 - THREE.MathUtils.clamp(elev * 1.6, 0, 1);
    const top = new THREE.Color('#2c6fb5').lerp(new THREE.Color('#12234a'), warm * 0.85);
    const hor = new THREE.Color('#cfe7ff').lerp(new THREE.Color('#f7bf7c'), THREE.MathUtils.clamp(warm * 1.15, 0, 1));
    this.skyUniforms.uTop.value.copy(top);
    this.skyUniforms.uHorizon.value.copy(hor);
    this.skyUniforms.uSunColor.value.set('#ffe1b0').lerp(new THREE.Color('#ff9d4d'), warm);
    this.skyUniforms.uStars.value = elev < 0.12 ? (0.12 - elev) * 3.2 : 0;
    this.skyUniforms.uHaze.value = 0.55 + warm * 0.45;
    this.sun.color.set('#ffe9c9').lerp(new THREE.Color('#ffab5e'), warm);
    this.sun.intensity = 2.1 + elev * 1.1;
    this.hemi.intensity = 0.62 + elev * 0.35;
    this.fog.color.copy(hor).lerp(new THREE.Color('#e6c9a4'), 0.35);
    this.horizon.material.color.copy(hor);
  }

  /** Frame governor: samples FPS and trims resolution if the device struggles. */
  governor(dt) {
    if (!this.autoQuality) return;
    this._frameTimes[this._frameIdx++ % this._frameTimes.length] = dt;
    this._fpsAcc = (this._fpsAcc || 0) + dt;
    this._fpsCount = (this._fpsCount || 0) + 1;
    if (this._fpsCount < 30) return;
    const fps = this._fpsCount / this._fpsAcc;
    this.fps = fps;
    this._fpsAcc = 0;
    this._fpsCount = 0;
    if (fps < 41) this._slowRun++;
    else this._slowRun = Math.max(0, this._slowRun - 1);
    if (fps > 57) this._fastRun++;
    else this._fastRun = 0;

    if (this._slowRun >= 2 && this._resScale > 0.62) {
      this._resScale = Math.max(0.62, this._resScale - 0.12);
      this._slowRun = 0;
      this.resize();
      this.onAutoQuality?.('down', this._resScale);
    } else if (this._fastRun >= 12 && this._resScale < 1) {
      this._resScale = Math.min(1, this._resScale + 0.08);
      this._fastRun = 0;
      this.resize();
      this.onAutoQuality?.('up', this._resScale);
    }
  }

  render(dt) {
    this.time += dt;
    this.renderer.info.reset();
    if (this.composer) this.composer.render(dt);
    else this.renderer.render(this.scene, this.camera);
  }

  dispose() {
    window.removeEventListener('resize', this._onResize);
    window.removeEventListener('orientationchange', this._onResize);
    this.composer?.dispose?.();
    this.renderer.dispose();
  }
}
