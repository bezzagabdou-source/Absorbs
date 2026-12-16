import * as THREE from 'three';
import type { MapDefinition, QualityTier } from '../core/types.ts';
import { TIER_PRESETS } from '../core/constants.ts';
import { SeededRng } from '../core/math.ts';

export interface SkyHandle {
  group: THREE.Group;
  update: (time: number) => void;
  dispose: () => void;
}

/**
 * Custom GLSL dusk/sunset sky dome with deep indigo zenith fading to red-orange horizon,
 * glowing sun disc + halo bloom, twinkling stars, and soft drifting clouds.
 */
export function createSkyDome(map: MapDefinition, tier: QualityTier): SkyHandle {
  const group = new THREE.Group();
  const preset = TIER_PRESETS[tier];
  const disposables: Array<{ dispose: () => void }> = [];

  const uniforms = {
    uTop: { value: new THREE.Color(map.palette.skyTop) },
    uMid: { value: new THREE.Color(map.palette.skyMid) },
    uHorizon: { value: new THREE.Color(map.palette.skyHorizon) },
    uSunColor: { value: new THREE.Color(map.palette.sunColor) },
    uSunDir: {
      value: new THREE.Vector3(
        Math.cos(map.palette.sunElevation) * Math.cos(map.palette.sunAzimuth),
        Math.sin(map.palette.sunElevation),
        Math.cos(map.palette.sunElevation) * Math.sin(map.palette.sunAzimuth)
      ).normalize(),
    },
    uTime: { value: 0 },
  };

  const geo = new THREE.SphereGeometry(120, 24, 16);
  const mat = new THREE.ShaderMaterial({
    side: THREE.BackSide,
    depthWrite: false,
    fog: false,
    uniforms,
    vertexShader: /* glsl */ `
      varying vec3 vWorldDir;
      void main() {
        vec4 wp = modelMatrix * vec4(position, 1.0);
        vWorldDir = normalize(wp.xyz);
        gl_Position = projectionMatrix * viewMatrix * wp;
      }
    `,
    fragmentShader: /* glsl */ `
      uniform vec3 uTop;
      uniform vec3 uMid;
      uniform vec3 uHorizon;
      uniform vec3 uSunColor;
      uniform vec3 uSunDir;
      uniform float uTime;
      varying vec3 vWorldDir;

      void main() {
        vec3 d = normalize(vWorldDir);
        float h = clamp(d.y, 0.0, 1.0);
        vec3 col = mix(uHorizon, uMid, smoothstep(0.0, 0.36, h));
        col = mix(col, uTop, smoothstep(0.28, 0.88, h));

        // Subtle warm sunset glow band along horizon
        float sunDot = max(dot(d, uSunDir), 0.0);
        float halo = pow(sunDot, 10.0) * 0.55;
        float core = smoothstep(0.9965, 0.9992, sunDot) * 1.45;
        col += uSunColor * (halo + core);

        // Soft drifting cloud wisps
        float band = smoothstep(0.04, 0.32, h) * (1.0 - smoothstep(0.32, 0.72, h));
        float wave = sin(d.x * 11.0 + uTime * 0.03) * cos(d.z * 9.0 - uTime * 0.02);
        float cloud = smoothstep(0.15, 0.75, wave) * band * 0.16;
        vec3 cloudCol = mix(uHorizon * 1.15, uSunColor, pow(sunDot, 3.0) * 0.7);
        col = mix(col, cloudCol, cloud);

        gl_FragColor = vec4(col, 1.0);
      }
    `,
  });

  const dome = new THREE.Mesh(geo, mat);
  group.add(dome);
  disposables.push(geo, mat);

  // Twinkling stars visible at sunset & dusk
  let starMat: THREE.PointsMaterial | null = null;
  if (map.timeOfDay === 'sunset' || map.timeOfDay === 'dusk' || map.timeOfDay === 'golden') {
    const count = preset.starsCount;
    const pos = new Float32Array(count * 3);
    const rng = new SeededRng(505);
    for (let i = 0; i < count; i++) {
      const theta = rng.range(0, Math.PI * 2);
      const phi = rng.range(0.08, Math.PI * 0.42);
      const r = 105;
      pos[i * 3] = Math.cos(phi) * Math.cos(theta) * r;
      pos[i * 3 + 1] = Math.sin(phi) * r + 10;
      pos[i * 3 + 2] = Math.cos(phi) * Math.sin(theta) * r;
    }
    const sGeo = new THREE.BufferGeometry();
    sGeo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
    starMat = new THREE.PointsMaterial({
      color: 0xfff5dc,
      size: 0.7,
      transparent: true,
      opacity: map.timeOfDay === 'golden' ? 0.25 : 0.72,
      fog: false,
      depthWrite: false,
    });
    const stars = new THREE.Points(sGeo, starMat);
    group.add(stars);
    disposables.push(sGeo, starMat);
  }

  return {
    group,
    update(time: number) {
      uniforms.uTime.value = time;
      if (starMat) {
        const base = map.timeOfDay === 'golden' ? 0.25 : 0.65;
        starMat.opacity = base + Math.sin(time * 1.9) * 0.14;
      }
    },
    dispose() {
      for (const d of disposables) d.dispose();
    },
  };
}
