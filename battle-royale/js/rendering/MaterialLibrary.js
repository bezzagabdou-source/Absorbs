import * as THREE from 'three';

/**
 * Full PBR material library built from procedural TextureGenerator outputs.
 * Includes dynamic rain wetness roughness adjustment and a custom 6-layer
 * triplanar terrain splatting shader with macro-variation to eliminate tiling.
 */
export class MaterialLibrary {
  constructor(texGen) {
    this.texGen = texGen;
    this.materials = {};
    this.baseRoughness = new Map();
    this.terrainUniforms = null;
    this._build();
  }

  _pbr(key, texName, opts = {}) {
    const t = this.texGen.get(texName);
    const repeat = opts.repeat || 1;
    let map = t.map;
    let normalMap = t.normalMap;
    let roughnessMap = t.roughnessMap;
    if (repeat !== 1) {
      map = t.map.clone(); map.repeat.set(repeat, repeat); map.needsUpdate = true;
      normalMap = t.normalMap.clone(); normalMap.repeat.set(repeat, repeat); normalMap.needsUpdate = true;
      roughnessMap = t.roughnessMap.clone(); roughnessMap.repeat.set(repeat, repeat); roughnessMap.needsUpdate = true;
    }
    const mat = new THREE.MeshStandardMaterial({
      color: opts.color ?? 0xffffff,
      map,
      normalMap,
      normalScale: new THREE.Vector2(opts.normalScale ?? 1.0, opts.normalScale ?? 1.0),
      roughnessMap,
      roughness: opts.roughness ?? 1.0,
      metalness: opts.metalness ?? 0.0,
      aoMap: t.aoMap,
      aoMapIntensity: opts.aoIntensity ?? 0.45,
      envMapIntensity: opts.envIntensity ?? 0.85,
      side: opts.side ?? THREE.FrontSide,
      transparent: !!opts.transparent,
      opacity: opts.opacity ?? 1.0,
    });
    this.materials[key] = mat;
    this.baseRoughness.set(key, mat.roughness);
    return mat;
  }

  _build() {
    this._pbr('concrete', 'concrete', { color: 0xedeae2, roughness: 0.92, normalScale: 0.9 });
    this._pbr('concreteDark', 'concrete', { color: 0x8f9296, roughness: 0.9, normalScale: 1.0 });
    this._pbr('brick', 'brick', { color: 0xe6d4c8, roughness: 0.94, normalScale: 1.2 });
    this._pbr('brickRed', 'brick', { color: 0xd98f7a, roughness: 0.92, normalScale: 1.1 });
    this._pbr('wood', 'wood', { color: 0xe2c7a8, roughness: 0.86, normalScale: 1.0 });
    this._pbr('woodDark', 'wood', { color: 0x7c5a3d, roughness: 0.88, normalScale: 1.1 });
    this._pbr('woodRed', 'wood', { color: 0x9e3428, roughness: 0.86, normalScale: 1.0 });
    this._pbr('asphalt', 'asphalt', { color: 0xffffff, roughness: 0.9, normalScale: 0.8 });
    this._pbr('corrugated', 'corrugated', { color: 0xdce2e8, roughness: 0.56, metalness: 0.58, normalScale: 1.3 });
    this._pbr('corrugatedBlue', 'corrugated', { color: 0x3b6c94, roughness: 0.52, metalness: 0.55, normalScale: 1.3 });
    this._pbr('corrugatedRed', 'corrugated', { color: 0x9c3f34, roughness: 0.55, metalness: 0.52, normalScale: 1.3 });
    this._pbr('corrugatedGreen', 'corrugated', { color: 0x436a4a, roughness: 0.55, metalness: 0.52, normalScale: 1.3 });
    this._pbr('corrugatedOrange', 'corrugated', { color: 0xb96c2d, roughness: 0.55, metalness: 0.48, normalScale: 1.3 });
    this._pbr('rustedMetal', 'rusted_metal', { color: 0xffffff, roughness: 0.82, metalness: 0.48, normalScale: 1.1 });
    this._pbr('paintedMetal', 'painted_metal', { color: 0xdde3e8, roughness: 0.42, metalness: 0.65, normalScale: 0.6 });
    this._pbr('paintedOlive', 'painted_metal', { color: 0x5c6848, roughness: 0.68, metalness: 0.25, normalScale: 0.7 });
    this._pbr('paintedYellow', 'painted_metal', { color: 0xd4a634, roughness: 0.46, metalness: 0.35, normalScale: 0.6 });
    this._pbr('tiles', 'tiles', { color: 0xe6e4de, roughness: 0.45, normalScale: 0.7 });
    this._pbr('fabric', 'fabric', { color: 0xffffff, roughness: 0.94, normalScale: 0.7 });
    this._pbr('leather', 'leather', { color: 0xffffff, roughness: 0.65, normalScale: 0.8 });
    this._pbr('gunmetal', 'gunmetal', { color: 0xffffff, roughness: 0.34, metalness: 0.88, normalScale: 0.5 });
    this._pbr('bark', 'bark', { color: 0xd8c6b4, roughness: 0.96, normalScale: 1.4 });
    this._pbr('rock', 'rock', { color: 0xded9cf, roughness: 0.94, normalScale: 1.5 });

    // Physical clear glass for windows (penetrable!)
    this.materials.glass = new THREE.MeshPhysicalMaterial({
      color: 0xaad2e8,
      metalness: 0.05,
      roughness: 0.08,
      transparent: true,
      opacity: 0.36,
      reflectivity: 0.9,
      envMapIntensity: 1.5,
      side: THREE.DoubleSide,
    });

    // Foliage materials (rich saturated deep greens)
    this.materials.pineFoliage = new THREE.MeshStandardMaterial({ color: 0x1f4f28, roughness: 0.88, metalness: 0.0 });
    this.materials.deciduousFoliage = new THREE.MeshStandardMaterial({ color: 0x3b7a2c, roughness: 0.85, metalness: 0.0 });
    this.materials.autumnFoliage = new THREE.MeshStandardMaterial({ color: 0x8f6b24, roughness: 0.86, metalness: 0.0 });
    this.materials.swampFoliage = new THREE.MeshStandardMaterial({ color: 0x3b5835, roughness: 0.9, metalness: 0.0 });
    this.materials.bush = new THREE.MeshStandardMaterial({ color: 0x2f6326, roughness: 0.92, metalness: 0.0 });
    this.materials.emissiveLamp = new THREE.MeshStandardMaterial({ color: 0xfff2c6, emissive: 0xffc66e, emissiveIntensity: 0.2 });

    // Custom wind-animated tall grass shader material
    this.grassUniforms = {
      uTime: { value: 0 },
      uWind: { value: 1.0 },
      uSunDir: { value: new THREE.Vector3(0.4, 0.7, 0.5).normalize() },
      uSunColor: { value: new THREE.Color(0xfff0d0) },
      uAmbientColor: { value: new THREE.Color(0x6b8899) },
      uFogColor: { value: new THREE.Color(0xaec8df) },
      uFogDensity: { value: 0.00035 },
    };
    this.materials.grass = new THREE.ShaderMaterial({
      uniforms: this.grassUniforms,
      side: THREE.DoubleSide,
      vertexShader: /* glsl */ `
        uniform float uTime;
        uniform float uWind;
        varying float vH;
        varying float vFogDepth;
        void main() {
          vH = clamp(uv.y, 0.0, 1.0);
          vec4 wp = modelMatrix * instanceMatrix * vec4(position, 1.0);
          float sway = sin(uTime * 1.9 + wp.x * 0.18 + wp.z * 0.14) * 0.28 * uWind * vH * vH;
          float gust = sin(uTime * 0.7 + wp.x * 0.04) * 0.18 * uWind * vH;
          wp.x += sway + gust;
          wp.z += sway * 0.45;
          vec4 mv = viewMatrix * wp;
          vFogDepth = -mv.z;
          gl_Position = projectionMatrix * mv;
        }
      `,
      fragmentShader: /* glsl */ `
        uniform vec3 uSunDir;
        uniform vec3 uSunColor;
        uniform vec3 uAmbientColor;
        uniform vec3 uFogColor;
        uniform float uFogDensity;
        varying float vH;
        varying float vFogDepth;
        void main() {
          vec3 col = mix(vec3(0.10, 0.26, 0.07), vec3(0.36, 0.58, 0.16), vH);
          float sunLit = 0.55 + 0.45 * max(uSunDir.y, 0.0);
          vec3 lit = col * (uAmbientColor * 0.75 + uSunColor * sunLit * (0.45 + 0.55 * vH));
          float fogFactor = 1.0 - exp(-uFogDensity * uFogDensity * vFogDepth * vFogDepth);
          gl_FragColor = vec4(mix(lit, uFogColor, clamp(fogFactor, 0.0, 1.0)), 1.0);
        }
      `,
    });

    // Build custom 6-layer triplanar splatting terrain ShaderMaterial (8 samplers total!)
    this._buildTerrainMaterial();
  }

  _buildTerrainMaterial() {
    const grass = this.texGen.get('grass');
    const dirt = this.texGen.get('dirt');
    const sand = this.texGen.get('sand');
    const rock = this.texGen.get('rock');
    const snow = this.texGen.get('snow');
    const asphalt = this.texGen.get('asphalt');

    this.terrainUniforms = {
      uTexGrass: { value: grass.map },
      uTexDirt: { value: dirt.map },
      uTexSand: { value: sand.map },
      uTexRock: { value: rock.map },
      uTexSnow: { value: snow.map },
      uTexAsphalt: { value: asphalt.map },
      uDetailNormal: { value: rock.normalMap },
      uSunDir: { value: new THREE.Vector3(0.4, 0.7, 0.5).normalize() },
      uSunColor: { value: new THREE.Color(0xfff1d6) },
      uAmbientColor: { value: new THREE.Color(0x7d9bb8) },
      uGroundBounce: { value: new THREE.Color(0x3a4730) },
      uFogColor: { value: new THREE.Color(0xaec8df) },
      uFogDensity: { value: 0.00035 },
      uWetness: { value: 0.0 },
    };

    this.materials.terrain = new THREE.ShaderMaterial({
      uniforms: this.terrainUniforms,
      vertexShader: /* glsl */ `
        attribute vec3 splatA;
        attribute vec3 splatB;
        varying vec3 vWorldPos;
        varying vec3 vWorldNormal;
        varying vec3 vSplatA;
        varying vec3 vSplatB;
        varying float vFogDepth;
        void main() {
          vec4 wp = modelMatrix * vec4(position, 1.0);
          vWorldPos = wp.xyz;
          vWorldNormal = normalize(mat3(modelMatrix) * normal);
          vSplatA = splatA;
          vSplatB = splatB;
          vec4 mv = viewMatrix * wp;
          vFogDepth = -mv.z;
          gl_Position = projectionMatrix * mv;
        }
      `,
      fragmentShader: /* glsl */ `
        uniform sampler2D uTexGrass;
        uniform sampler2D uTexDirt;
        uniform sampler2D uTexSand;
        uniform sampler2D uTexRock;
        uniform sampler2D uTexSnow;
        uniform sampler2D uTexAsphalt;
        uniform sampler2D uDetailNormal;
        uniform vec3 uSunDir;
        uniform vec3 uSunColor;
        uniform vec3 uAmbientColor;
        uniform vec3 uGroundBounce;
        uniform vec3 uFogColor;
        uniform float uFogDensity;
        uniform float uWetness;

        varying vec3 vWorldPos;
        varying vec3 vWorldNormal;
        varying vec3 vSplatA;
        varying vec3 vSplatB;
        varying float vFogDepth;

        // Cheap hash noise for macro color variation (breaks repetitive tiling on 4km terrain)
        float hash21(vec2 p) {
          p = fract(p * vec2(123.34, 456.21));
          p += dot(p, p + 45.32);
          return fract(p.x * p.y);
        }
        float vnoise(vec2 p) {
          vec2 i = floor(p);
          vec2 f = fract(p);
          f = f * f * (3.0 - 2.0 * f);
          return mix(
            mix(hash21(i), hash21(i + vec2(1.0, 0.0)), f.x),
            mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), f.x),
            f.y
          );
        }

        // True triplanar sampling for steep cliffs (prevents vertical UV stretching)
        vec3 triplanar(sampler2D tex, vec3 wp, vec3 w, float scale) {
          vec3 x = texture2D(tex, wp.zy * scale).rgb;
          vec3 y = texture2D(tex, wp.xz * scale).rgb;
          vec3 z = texture2D(tex, wp.xy * scale).rgb;
          return x * w.x + y * w.y + z * w.z;
        }

        void main() {
          vec3 N = normalize(vWorldNormal);
          vec3 triW = pow(abs(N), vec3(4.0));
          triW /= max(triW.x + triW.y + triW.z, 0.0001);

          vec2 uvNear = vWorldPos.xz * 0.085;
          vec2 uvFar = vWorldPos.xz * 0.017;

          // Blend near & far scales to kill repetition at aerial altitudes
          float distFade = smoothstep(55.0, 260.0, vFogDepth);
          vec3 cGrass = mix(texture2D(uTexGrass, uvNear).rgb, texture2D(uTexGrass, uvFar).rgb, distFade * 0.55);
          vec3 cDirt = mix(texture2D(uTexDirt, uvNear * 0.9).rgb, texture2D(uTexDirt, uvFar).rgb, distFade * 0.45);
          vec3 cSand = texture2D(uTexSand, uvNear * 0.72).rgb;
          vec3 cRock = triplanar(uTexRock, vWorldPos, triW, 0.055);
          vec3 cSnow = texture2D(uTexSnow, uvNear * 0.65).rgb;
          vec3 cAsph = texture2D(uTexAsphalt, vWorldPos.xz * 0.11).rgb;

          vec3 albedo = cGrass * vSplatA.x + cDirt * vSplatA.y + cSand * vSplatA.z
                      + cRock * vSplatB.x + cSnow * vSplatB.y + cAsph * vSplatB.z;

          // Macro color variation & warm/cool tint shifts across landscape
          float macro = vnoise(vWorldPos.xz * 0.006) * 0.6 + vnoise(vWorldPos.xz * 0.022) * 0.4;
          albedo *= mix(0.84, 1.16, macro);

          // Richer saturation for vivid grass & golden rock
          float lum = dot(albedo, vec3(0.299, 0.587, 0.114));
          albedo = mix(vec3(lum), albedo, 1.18);

          // Close-range detail normal perturbation (micro-detail)
          float detailAmt = (1.0 - smoothstep(15.0, 95.0, vFogDepth)) * 0.35;
          if (detailAmt > 0.005) {
            vec3 dn = texture2D(uDetailNormal, vWorldPos.xz * 0.38).rgb * 2.0 - 1.0;
            N = normalize(N + vec3(dn.x, 0.0, dn.y) * detailAmt);
          }

          // Rain wetness darkens porous terrain & adds sheen
          float wet = uWetness;
          albedo *= mix(1.0, 0.72, wet * (1.0 - vSplatB.y));

          // Hemisphere + directional sun shading
          vec3 L = normalize(uSunDir);
          vec3 V = normalize(cameraPosition - vWorldPos);
          float ndl = max(dot(N, L), 0.0);
          // Slight wrap diffuse for rich backlit slopes
          float wrap = max((dot(N, L) + 0.18) / 1.18, 0.0);
          vec3 hemi = mix(uGroundBounce, uAmbientColor, N.y * 0.5 + 0.5);

          // Specular response on snow & wet surfaces/asphalt
          vec3 H = normalize(L + V);
          float specPow = mix(18.0, 64.0, clamp(wet + vSplatB.z * 0.5, 0.0, 1.0));
          float specStrength = vSplatB.y * 0.14 + wet * (0.28 + vSplatB.z * 0.4);
          float spec = pow(max(dot(N, H), 0.0), specPow) * specStrength * ndl;

          vec3 color = albedo * (hemi * 0.82 + uSunColor * wrap * 1.15) + uSunColor * spec;

          // Subtle coastline/slope ambient darkening in valleys
          color *= mix(0.86, 1.0, smoothstep(-2.0, 10.0, vWorldPos.y));

          // Exponential squared atmospheric fog
          float fogFactor = 1.0 - exp(-uFogDensity * uFogDensity * vFogDepth * vFogDepth);
          color = mix(color, uFogColor, clamp(fogFactor, 0.0, 1.0));

          gl_FragColor = vec4(color, 1.0);
        }
      `,
    });
  }

  get(key) {
    return this.materials[key] || this.materials.concrete;
  }

  /**
   * Modulates material roughness and terrain shader uniforms smoothly with weather/lighting.
   */
  updateEnvironment(lightingState) {
    const wet = lightingState.wetness || 0;
    if (this.terrainUniforms) {
      this.terrainUniforms.uSunDir.value.copy(lightingState.sunDir);
      this.terrainUniforms.uSunColor.value.copy(lightingState.sunColor);
      this.terrainUniforms.uAmbientColor.value.copy(lightingState.ambientColor);
      this.terrainUniforms.uFogColor.value.copy(lightingState.fogColor);
      this.terrainUniforms.uFogDensity.value = lightingState.fogDensity;
      this.terrainUniforms.uWetness.value = wet;
    }
    if (this.grassUniforms) {
      this.grassUniforms.uSunDir.value.copy(lightingState.sunDir);
      this.grassUniforms.uSunColor.value.copy(lightingState.sunColor);
      this.grassUniforms.uAmbientColor.value.copy(lightingState.ambientColor);
      this.grassUniforms.uFogColor.value.copy(lightingState.fogColor);
      this.grassUniforms.uFogDensity.value = lightingState.fogDensity;
      this.grassUniforms.uWind.value = lightingState.wind || 1.0;
    }
    // Lower surface roughness during rain for crisp wet specular reflections
    for (const [key, base] of this.baseRoughness.entries()) {
      const mat = this.materials[key];
      if (!mat) continue;
      mat.roughness = THREE.MathUtils.clamp(base * (1.0 - wet * 0.55), 0.14, 1.0);
    }
    // Turn on street/building lamp glow at dusk & night
    if (this.materials.emissiveLamp) {
      this.materials.emissiveLamp.emissiveIntensity = THREE.MathUtils.lerp(0.15, 3.8, lightingState.night || 0);
    }
  }

  updateTime(t) {
    if (this.grassUniforms) this.grassUniforms.uTime.value = t;
  }
}
