import * as THREE from 'three';
import { MAP_SIZE, WATER_LEVEL } from '../core/Constants.js';
import { terrainMath } from './TerrainMath.js';

/**
 * Animated AAA water shader covering the ocean border, central lake, and winding river:
 * Fresnel sky/sun reflection, dual scrolling normal-mapped waves, depth-based absorption,
 * shore foam ripples, fog integration, and swimming/buoyancy queries.
 */
export class WaterSystem {
  constructor(scene, normalTex, quality) {
    this.scene = scene;
    this.level = WATER_LEVEL;
    const segs = Math.max(48, quality.waterResolution || 72);

    // Oversized ocean/water plane extending past map border to horizon
    const geo = new THREE.PlaneGeometry(MAP_SIZE * 2.2, MAP_SIZE * 2.2, segs, segs);
    geo.rotateX(-Math.PI / 2);

    // Encode approximate shoreline depth into a vertex attribute for realistic teal->navy & foam
    const pos = geo.attributes.position;
    const depths = new Float32Array(pos.count);
    for (let i = 0; i < pos.count; i++) {
      const wx = pos.getX(i);
      const wz = pos.getZ(i);
      const h = terrainMath.getHeight(wx, wz);
      depths[i] = Math.max(0, WATER_LEVEL - h);
    }
    geo.setAttribute('aDepth', new THREE.BufferAttribute(depths, 1));

    this.uniforms = {
      uTime: { value: 0 },
      uNormalMap: { value: normalTex },
      uSunDir: { value: new THREE.Vector3(0.4, 0.7, 0.5).normalize() },
      uSunColor: { value: new THREE.Color(0xfff0d6) },
      uSkyColor: { value: new THREE.Color(0x6da6d9) },
      uDeepColor: { value: new THREE.Color(0x062338) },
      uShallowColor: { value: new THREE.Color(0x167486) },
      uFogColor: { value: new THREE.Color(0xaec8df) },
      uFogDensity: { value: 0.00035 },
      uWind: { value: 1.0 },
    };

    const mat = new THREE.ShaderMaterial({
      uniforms: this.uniforms,
      transparent: true,
      depthWrite: false,
      vertexShader: /* glsl */ `
        attribute float aDepth;
        varying vec3 vWorldPos;
        varying float vDepth;
        varying float vFogDepth;
        uniform float uTime;
        uniform float uWind;

        void main() {
          vec3 p = position;
          float wave = sin(p.x * 0.045 + uTime * 1.4) * 0.14 * uWind
                     + cos(p.z * 0.052 - uTime * 1.15) * 0.12 * uWind
                     + sin((p.x + p.z) * 0.11 + uTime * 2.1) * 0.05 * uWind;
          float shoreAtten = smoothstep(0.0, 2.5, aDepth);
          p.y += wave * shoreAtten;

          vec4 wp = modelMatrix * vec4(p, 1.0);
          vWorldPos = wp.xyz;
          vDepth = aDepth;
          vec4 mv = viewMatrix * wp;
          vFogDepth = -mv.z;
          gl_Position = projectionMatrix * mv;
        }
      `,
      fragmentShader: /* glsl */ `
        varying vec3 vWorldPos;
        varying float vDepth;
        varying float vFogDepth;

        uniform float uTime;
        uniform sampler2D uNormalMap;
        uniform vec3 uSunDir;
        uniform vec3 uSunColor;
        uniform vec3 uSkyColor;
        uniform vec3 uDeepColor;
        uniform vec3 uShallowColor;
        uniform vec3 uFogColor;
        uniform float uFogDensity;

        void main() {
          vec2 uv1 = vWorldPos.xz * 0.018 + vec2(uTime * 0.018, uTime * 0.011);
          vec2 uv2 = vWorldPos.xz * 0.031 + vec2(-uTime * 0.014, uTime * 0.022);

          vec3 n1 = texture2D(uNormalMap, uv1).rgb * 2.0 - 1.0;
          vec3 n2 = texture2D(uNormalMap, uv2).rgb * 2.0 - 1.0;
          vec3 N = normalize(vec3((n1.x + n2.x) * 0.42, 1.0, (n1.y + n2.y) * 0.42));

          vec3 V = normalize(cameraPosition - vWorldPos);
          float fresnel = pow(1.0 - max(dot(N, V), 0.0), 4.0);
          fresnel = clamp(0.06 + fresnel * 0.94, 0.0, 1.0);

          // Depth absorption tint (rich tropical teal near beaches -> deep cobalt ocean)
          float depthT = clamp(vDepth / 10.0, 0.0, 1.0);
          vec3 baseCol = mix(uShallowColor, uDeepColor, depthT);

          // Sky reflection approximation
          vec3 R = reflect(-V, N);
          float skyElev = clamp(R.y * 0.5 + 0.5, 0.0, 1.0);
          vec3 refl = mix(uFogColor * 0.85, uSkyColor * 1.15, skyElev);

          // Sun specular glints (GGX-like sharp highlight)
          vec3 H = normalize(uSunDir + V);
          float spec = pow(max(dot(N, H), 0.0), 220.0) * 2.4;
          float broadSpec = pow(max(dot(N, H), 0.0), 28.0) * 0.22;

          vec3 col = mix(baseCol, refl, fresnel) + uSunColor * (spec + broadSpec);

          // Shore foam wave rings
          float foamBand = (1.0 - smoothstep(0.0, 1.65, vDepth));
          float foamWave = 0.5 + 0.5 * sin(vDepth * 7.5 - uTime * 3.0 + n1.x * 2.4);
          float foam = foamBand * smoothstep(0.25, 0.82, foamWave) * 0.78;
          col = mix(col, vec3(0.92, 0.96, 1.0), foam);

          // Exponential squared fog matching scene atmosphere
          float fogFactor = 1.0 - exp(-uFogDensity * uFogDensity * vFogDepth * vFogDepth);
          col = mix(col, uFogColor, clamp(fogFactor, 0.0, 1.0));

          float alpha = mix(0.62, 0.96, smoothstep(0.0, 3.2, vDepth));
          alpha = max(alpha, foam * 0.9);
          gl_FragColor = vec4(col, alpha);
        }
      `,
    });

    this.mesh = new THREE.Mesh(geo, mat);
    this.mesh.position.y = WATER_LEVEL;
    this.mesh.name = 'WaterSurface';
    this.mesh.renderOrder = 2;
    this.scene.add(this.mesh);
  }

  update(time, lightingState) {
    this.uniforms.uTime.value = time;
    if (lightingState) {
      this.uniforms.uSunDir.value.copy(lightingState.sunDir);
      this.uniforms.uSunColor.value.copy(lightingState.sunColor);
      this.uniforms.uSkyColor.value.copy(lightingState.skyColor);
      this.uniforms.uFogColor.value.copy(lightingState.fogColor);
      this.uniforms.uFogDensity.value = lightingState.fogDensity;
      this.uniforms.uWind.value = lightingState.wind;
    }
  }

  isInWater(x, y, z) {
    const groundY = terrainMath.getHeight(x, z);
    return groundY < WATER_LEVEL - 0.55 && y < WATER_LEVEL + 0.25;
  }

  getWaterDepth(x, z) {
    return Math.max(0, WATER_LEVEL - terrainMath.getHeight(x, z));
  }
}
