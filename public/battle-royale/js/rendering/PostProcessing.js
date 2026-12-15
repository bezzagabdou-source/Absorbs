import * as THREE from 'three';
import { EffectComposer } from 'three/addons/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/addons/postprocessing/RenderPass.js';
import { UnrealBloomPass } from 'three/addons/postprocessing/UnrealBloomPass.js';
import { ShaderPass } from 'three/addons/postprocessing/ShaderPass.js';
import { SMAAPass } from 'three/addons/postprocessing/SMAAPass.js';
import { FXAAShader } from 'three/addons/shaders/FXAAShader.js';
import { GTAOPass } from 'three/addons/postprocessing/GTAOPass.js';
import { OutputPass } from 'three/addons/postprocessing/OutputPass.js';

/**
 * Custom AAA color grading + vignette + subtle film grain + damage chromatic aberration
 * + ADS peripheral depth-of-field + optional camera-velocity motion blur shader.
 */
const CinematicShader = {
  uniforms: {
    tDiffuse: { value: null },
    uTime: { value: 0 },
    uContrast: { value: 1.09 },
    uSaturation: { value: 1.22 },
    uExposure: { value: 1.06 },
    uVignette: { value: 0.28 },
    uGrain: { value: 0.018 },
    uDamageCA: { value: 0.0 },
    uLowHp: { value: 0.0 },
    uGasTint: { value: 0.0 },
    uFlashWhite: { value: 0.0 },
    uADS: { value: 0.0 },
    uMotionBlur: { value: 0.0 },
    uBlurDir: { value: new THREE.Vector2(0, 0) },
    uGodRays: { value: 0.0 },
    uSunScreen: { value: new THREE.Vector2(0.5, 0.7) },
  },
  vertexShader: /* glsl */ `
    varying vec2 vUv;
    void main() {
      vUv = uv;
      gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0);
    }
  `,
  fragmentShader: /* glsl */ `
    uniform sampler2D tDiffuse;
    uniform float uTime;
    uniform float uContrast;
    uniform float uSaturation;
    uniform float uExposure;
    uniform float uVignette;
    uniform float uGrain;
    uniform float uDamageCA;
    uniform float uLowHp;
    uniform float uGasTint;
    uniform float uFlashWhite;
    uniform float uADS;
    uniform float uMotionBlur;
    uniform vec2 uBlurDir;
    uniform float uGodRays;
    uniform vec2 uSunScreen;
    varying vec2 vUv;

    float rand(vec2 p) {
      return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
    }

    void main() {
      vec2 uv = vUv;
      vec2 center = uv - 0.5;
      float distC = length(center);

      // Optional motion blur during fast turn/sprint
      vec3 col = vec3(0.0);
      if (uMotionBlur > 0.001 && length(uBlurDir) > 0.0005) {
        vec2 stepUv = uBlurDir * uMotionBlur * 0.015;
        col += texture2D(tDiffuse, clamp(uv - stepUv * 2.0, 0.0, 1.0)).rgb * 0.14;
        col += texture2D(tDiffuse, clamp(uv - stepUv, 0.0, 1.0)).rgb * 0.22;
        col += texture2D(tDiffuse, uv).rgb * 0.28;
        col += texture2D(tDiffuse, clamp(uv + stepUv, 0.0, 1.0)).rgb * 0.22;
        col += texture2D(tDiffuse, clamp(uv + stepUv * 2.0, 0.0, 1.0)).rgb * 0.14;
      } else {
        col = texture2D(tDiffuse, uv).rgb;
      }

      // Peripheral depth-of-field softening while Aiming Down Sights
      if (uADS > 0.1) {
        float dof = smoothstep(0.18, 0.62, distC) * uADS * 0.0045;
        if (dof > 0.0004) {
          vec3 blur = (
            texture2D(tDiffuse, clamp(uv + vec2(dof, 0.0), 0.0, 1.0)).rgb +
            texture2D(tDiffuse, clamp(uv - vec2(dof, 0.0), 0.0, 1.0)).rgb +
            texture2D(tDiffuse, clamp(uv + vec2(0.0, dof), 0.0, 1.0)).rgb +
            texture2D(tDiffuse, clamp(uv - vec2(0.0, dof), 0.0, 1.0)).rgb
          ) * 0.25;
          col = mix(col, blur, smoothstep(0.22, 0.56, distC) * uADS * 0.72);
        }
      }

      // Chromatic aberration triggered strictly on taking damage / explosions
      if (uDamageCA > 0.002) {
        float shift = uDamageCA * 0.012 * (0.4 + distC * 1.6);
        col.r = texture2D(tDiffuse, clamp(uv + center * shift, 0.0, 1.0)).r;
        col.b = texture2D(tDiffuse, clamp(uv - center * shift, 0.0, 1.0)).b;
      }

      // Subtle atmospheric screen-space god-ray glow when looking toward sun
      if (uGodRays > 0.01) {
        float sDist = distance(uv, uSunScreen);
        float glow = exp(-sDist * 2.8) * uGodRays * 0.24;
        col += vec3(1.0, 0.84, 0.58) * glow;
      }

      // Color grading: vivid contrast, warm sunlight highs, rich shadows
      col *= uExposure;
      col = (col - 0.5) * uContrast + 0.5;
      col = max(col, vec3(0.0));
      float luma = dot(col, vec3(0.2126, 0.7152, 0.0722));
      col = mix(vec3(luma), col, uSaturation);
      // Warm highlights / crisp cool shadows
      col.r *= mix(0.98, 1.04, smoothstep(0.2, 0.9, luma));
      col.b *= mix(1.04, 0.97, smoothstep(0.2, 0.9, luma));

      // Vignette + low-HP red pulse + safe-zone toxic blue/teal gas edge
      float vig = smoothstep(0.32, 0.92, distC) * (uVignette + uADS * 0.14);
      col *= (1.0 - vig);
      col = mix(col, vec3(0.65, 0.04, 0.04), smoothstep(0.25, 0.85, distC) * uLowHp * 0.65);
      col = mix(col, vec3(0.08, 0.42, 0.68), smoothstep(0.22, 0.92, distC) * uGasTint * 0.48);

      // Subtle film grain
      col += (rand(uv * 800.0 + fract(uTime) * 19.3) - 0.5) * uGrain;

      // Flashbang whiteout
      col = mix(col, vec3(1.0, 0.99, 0.95), clamp(uFlashWhite, 0.0, 1.0));

      gl_FragColor = vec4(clamp(col, 0.0, 4.0), 1.0);
    }
  `,
};

/**
 * Post-processing stack via Three.js EffectComposer with graceful fallback.
 */
export class PostProcessing {
  constructor(renderer, scene, camera, quality) {
    this.renderer = renderer;
    this.scene = scene;
    this.camera = camera;
    this.quality = quality;
    this.composer = null;
    this.gradePass = null;
    this.bloomPass = null;
    this.fxaaPass = null;
    this.gtaoPass = null;
    this.enabled = true;
    this.motionBlurToggle = !!quality.useMotionBlur;
    this.build(quality);
  }

  build(quality) {
    this.quality = quality;
    const w = window.innerWidth;
    const h = window.innerHeight;
    try {
      this.composer = new EffectComposer(this.renderer);
      this.composer.setSize(w, h);
      this.composer.setPixelRatio(Math.min(window.devicePixelRatio || 1, quality.pixelRatio));

      const renderPass = new RenderPass(this.scene, this.camera);
      this.composer.addPass(renderPass);

      this.gtaoPass = null;
      if (quality.useAO) {
        try {
          this.gtaoPass = new GTAOPass(this.scene, this.camera, Math.floor(w * 0.5), Math.floor(h * 0.5));
          this.gtaoPass.blendIntensity = 0.55;
          this.composer.addPass(this.gtaoPass);
        } catch {
          this.gtaoPass = null;
        }
      }

      this.bloomPass = null;
      if (quality.useBloom) {
        this.bloomPass = new UnrealBloomPass(new THREE.Vector2(w, h), 0.22, 0.45, 0.94);
        this.composer.addPass(this.bloomPass);
      }

      this.gradePass = new ShaderPass(CinematicShader);
      this.composer.addPass(this.gradePass);

      this.fxaaPass = null;
      if (quality.useSMAA) {
        const smaa = new SMAAPass(w * this.renderer.getPixelRatio(), h * this.renderer.getPixelRatio());
        this.composer.addPass(smaa);
      } else if (quality.useFXAA) {
        this.fxaaPass = new ShaderPass(FXAAShader);
        const pr = this.renderer.getPixelRatio();
        this.fxaaPass.material.uniforms.resolution.value.set(1 / (w * pr), 1 / (h * pr));
        this.composer.addPass(this.fxaaPass);
      }

      this.composer.addPass(new OutputPass());
      this.enabled = true;
    } catch {
      this.enabled = false;
      this.composer = null;
    }
  }

  resize(w, h) {
    if (!this.composer) return;
    this.composer.setSize(w, h);
    if (this.fxaaPass) {
      const pr = this.renderer.getPixelRatio();
      this.fxaaPass.material.uniforms.resolution.value.set(1 / (w * pr), 1 / (h * pr));
    }
  }

  render(time, effects = {}) {
    if (!this.enabled || !this.composer) {
      this.renderer.render(this.scene, this.camera);
      return;
    }
    const u = this.gradePass.uniforms;
    u.uTime.value = time;
    u.uDamageCA.value = effects.damageCA || 0;
    u.uLowHp.value = effects.lowHp || 0;
    u.uGasTint.value = effects.gasTint || 0;
    u.uFlashWhite.value = effects.flashWhite || 0;
    u.uADS.value = effects.ads || 0;
    u.uMotionBlur.value = this.motionBlurToggle ? (effects.motionBlur || 0) : 0;
    if (effects.blurDir) u.uBlurDir.value.copy(effects.blurDir);
    u.uGodRays.value = this.quality.useGodRays ? (effects.godRays || 0) : 0;
    if (effects.sunScreen) u.uSunScreen.value.copy(effects.sunScreen);

    this.composer.render();
  }
}
