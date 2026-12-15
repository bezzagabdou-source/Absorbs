import * as THREE from 'three';
import { Sky } from 'three/addons/objects/Sky.js';
import { TIME_PRESETS, WEATHER_PRESETS } from '../core/Constants.js';
import { terrainMath } from '../world/TerrainMath.js';

/**
 * Physically-inspired sky (Preetham Sky), volumetric-looking layered noise clouds,
 * sun/moon discs, starfield, PMREM environment IBL, rain/snow particle systems,
 * wet-surface state, and dynamic fog/lighting state vector.
 */
export class SkyAndWeather {
  constructor(scene, renderer, quality) {
    this.scene = scene;
    this.renderer = renderer;
    this.quality = quality;
    this.timeKey = 'golden';
    this.weatherKey = 'clear';

    this.state = {
      sunDir: new THREE.Vector3(0.4, 0.35, -0.8).normalize(),
      sunColor: new THREE.Color(0xffbd6d),
      skyColor: new THREE.Color(0x6da6d9),
      ambientColor: new THREE.Color(0x8d82a3),
      fogColor: new THREE.Color(0xd9a87c),
      fogDensity: 0.0004,
      sunIntensity: 3.0,
      ambientIntensity: 0.6,
      wetness: 0.0,
      wind: 1.0,
      night: 0.0,
      rain: 0.0,
      snow: 0.0,
    };

    this._initSky();
    this._initStars();
    this._initClouds();
    this._initMoon();
    this._initPrecip();
    this.apply(this.timeKey, this.weatherKey);
  }

  _initSky() {
    this.sky = new Sky();
    this.sky.scale.setScalar(12000);
    this.scene.add(this.sky);
    this.skyUniforms = this.sky.material.uniforms;
    this.skyUniforms.mieCoefficient.value = 0.0055;
    this.skyUniforms.mieDirectionalG.value = 0.82;

    this.pmrem = new THREE.PMREMGenerator(this.renderer);
    this.pmrem.compileEquirectangularShader();
    this.envRT = null;
  }

  _initStars() {
    const count = 1600;
    const pos = new Float32Array(count * 3);
    for (let i = 0; i < count; i++) {
      const u = Math.random();
      const v = Math.random();
      const theta = u * Math.PI * 2;
      const phi = Math.acos(Math.min(1, v * 0.92 + 0.08));
      const r = 4600;
      pos[i * 3] = r * Math.sin(phi) * Math.cos(theta);
      pos[i * 3 + 1] = r * Math.cos(phi);
      pos[i * 3 + 2] = r * Math.sin(phi) * Math.sin(theta);
    }
    const geo = new THREE.BufferGeometry();
    geo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
    this.starsMat = new THREE.PointsMaterial({ color: 0xe6eeff, size: 7.5, transparent: true, opacity: 0, fog: false, depthWrite: false });
    this.stars = new THREE.Points(geo, this.starsMat);
    this.scene.add(this.stars);
  }

  _initMoon() {
    const geo = new THREE.SphereGeometry(115, 20, 16);
    this.moonMat = new THREE.MeshBasicMaterial({ color: 0xdce6f5, fog: false });
    this.moon = new THREE.Mesh(geo, this.moonMat);
    this.scene.add(this.moon);
  }

  _initClouds() {
    const geo = new THREE.PlaneGeometry(14000, 14000, 1, 1);
    geo.rotateX(Math.PI / 2);
    this.cloudUniforms = {
      uTime: { value: 0 },
      uCover: { value: 0.42 },
      uSunDir: { value: new THREE.Vector3(0.4, 0.3, -0.8) },
      uSunColor: { value: new THREE.Color(0xffbd6d) },
      uSkyTint: { value: new THREE.Color(0x6d8aa8) },
      uNight: { value: 0.0 },
    };
    const mat = new THREE.ShaderMaterial({
      uniforms: this.cloudUniforms,
      transparent: true,
      depthWrite: false,
      side: THREE.DoubleSide,
      vertexShader: /* glsl */ `
        varying vec2 vUv;
        varying vec3 vWorldPos;
        void main() {
          vUv = uv;
          vec4 wp = modelMatrix * vec4(position, 1.0);
          vWorldPos = wp.xyz;
          gl_Position = projectionMatrix * viewMatrix * wp;
        }
      `,
      fragmentShader: /* glsl */ `
        uniform float uTime;
        uniform float uCover;
        uniform vec3 uSunDir;
        uniform vec3 uSunColor;
        uniform vec3 uSkyTint;
        uniform float uNight;
        varying vec2 vUv;
        varying vec3 vWorldPos;

        float hash(vec2 p) {
          return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
        }
        float noise(vec2 p) {
          vec2 i = floor(p);
          vec2 f = fract(p);
          f = f * f * (3.0 - 2.0 * f);
          return mix(
            mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
            mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x),
            f.y
          );
        }
        float fbm(vec2 p) {
          float v = 0.0, a = 0.5;
          for (int i = 0; i < 5; i++) {
            v += a * noise(p);
            p *= 2.04;
            a *= 0.5;
          }
          return v;
        }

        void main() {
          vec2 p = vWorldPos.xz * 0.00055 + vec2(uTime * 0.006, uTime * 0.0025);
          float d1 = fbm(p);
          float d2 = fbm(p * 2.1 - vec2(uTime * 0.004, 0.0));
          float density = smoothstep(1.0 - uCover - 0.14, 1.0 - uCover + 0.34, d1 * 0.72 + d2 * 0.28);

          // Fade smoothly toward horizon so cloud dome feels infinite
          float dist = length(vWorldPos.xz - cameraPosition.xz);
          float edgeFade = 1.0 - smoothstep(2600.0, 6200.0, dist);
          float alpha = density * edgeFade * 0.78;
          if (alpha < 0.01) discard;

          // Silver-lining sun scattering through cloud tops vs darker bases
          float lightSample = fbm(p + normalize(uSunDir.xz + 0.001) * 0.14);
          float lit = clamp((d1 - lightSample) * 2.8 + 0.65, 0.15, 1.25);
          vec3 darkBase = mix(uSkyTint * 0.52, vec3(0.06, 0.08, 0.13), uNight);
          vec3 brightTop = mix(vec3(0.96, 0.96, 0.98) * (0.7 + 0.45 * uSunColor), vec3(0.22, 0.27, 0.38), uNight);
          vec3 col = mix(darkBase, brightTop, lit);
          gl_FragColor = vec4(col, alpha);
        }
      `,
    });
    this.clouds = new THREE.Mesh(geo, mat);
    this.clouds.position.y = 780;
    this.clouds.renderOrder = -1;
    this.scene.add(this.clouds);
  }

  _initPrecip() {
    const count = Math.max(600, this.quality.rainParticles || 2400);
    // Rain streaks
    const rPos = new Float32Array(count * 3);
    for (let i = 0; i < count; i++) {
      rPos[i * 3] = (Math.random() - 0.5) * 90;
      rPos[i * 3 + 1] = Math.random() * 55;
      rPos[i * 3 + 2] = (Math.random() - 0.5) * 90;
    }
    const rGeo = new THREE.BufferGeometry();
    rGeo.setAttribute('position', new THREE.BufferAttribute(rPos, 3));
    this.rainMat = new THREE.PointsMaterial({ color: 0xc8def2, size: 0.28, transparent: true, opacity: 0.55, depthWrite: false });
    this.rainPoints = new THREE.Points(rGeo, this.rainMat);
    this.rainPoints.frustumCulled = false;
    this.rainPoints.visible = false;
    this.scene.add(this.rainPoints);

    // Snow flakes
    const sCount = Math.floor(count * 0.65);
    const sPos = new Float32Array(sCount * 3);
    for (let i = 0; i < sCount; i++) {
      sPos[i * 3] = (Math.random() - 0.5) * 95;
      sPos[i * 3 + 1] = Math.random() * 48;
      sPos[i * 3 + 2] = (Math.random() - 0.5) * 95;
    }
    const sGeo = new THREE.BufferGeometry();
    sGeo.setAttribute('position', new THREE.BufferAttribute(sPos, 3));
    this.snowMat = new THREE.PointsMaterial({ color: 0xf0f6ff, size: 0.42, transparent: true, opacity: 0.85, depthWrite: false });
    this.snowPoints = new THREE.Points(sGeo, this.snowMat);
    this.snowPoints.frustumCulled = false;
    this.snowPoints.visible = false;
    this.scene.add(this.snowPoints);
  }

  apply(timeKey = 'golden', weatherKey = 'clear') {
    this.timeKey = timeKey;
    this.weatherKey = weatherKey;
    const tp = TIME_PRESETS[timeKey] || TIME_PRESETS.golden;
    const wp = WEATHER_PRESETS[weatherKey] || WEATHER_PRESETS.clear;

    const phi = THREE.MathUtils.degToRad(90 - tp.elevation);
    const theta = THREE.MathUtils.degToRad(tp.azimuth);
    const sunDir = new THREE.Vector3().setFromSphericalCoords(1, phi, theta).normalize();

    this.state.sunDir.copy(sunDir);
    // Keep directional light slightly elevated at night for crisp moonlight shadows
    if (tp.night > 0.6) {
      this.state.sunDir.set(-0.35, 0.58, 0.72).normalize();
    }

    this.state.sunColor.setHex(tp.sunColor);
    this.state.ambientColor.setHex(tp.ambient);
    this.state.fogColor.setHex(tp.fogColor);
    if (weatherKey === 'overcast' || weatherKey === 'rain') {
      this.state.fogColor.lerp(new THREE.Color(0x6c7a88), 0.45);
    } else if (weatherKey === 'snow') {
      this.state.fogColor.lerp(new THREE.Color(0xcddae6), 0.5);
    }
    this.state.skyColor.copy(this.state.fogColor).lerp(new THREE.Color(tp.night > 0.5 ? 0x0e192b : 0x3b80c9), 0.55);
    this.state.fogDensity = tp.fogDensity * wp.fogMult;
    this.state.sunIntensity = tp.sunIntensity * wp.sunMult;
    this.state.ambientIntensity = tp.ambientInt;
    this.state.wetness = wp.wetness;
    this.state.wind = wp.wind;
    this.state.night = tp.night;
    this.state.rain = wp.rain;
    this.state.snow = wp.snow;

    // Update Three.js Sky shader
    this.skyUniforms.turbidity.value = tp.skyTurbidity + wp.cloudCover * 2.5;
    this.skyUniforms.rayleigh.value = tp.night > 0.7 ? 0.25 : tp.rayleigh;
    const skySun = sunDir.clone();
    if (tp.night > 0.7) skySun.y = -0.18;
    this.skyUniforms.sunPosition.value.copy(skySun);

    // Moon opposite sun
    this.moon.position.copy(this.state.sunDir).multiplyScalar(4200);
    this.moon.visible = tp.night > 0.25;
    this.starsMat.opacity = tp.stars;

    // Clouds
    this.cloudUniforms.uCover.value = wp.cloudCover;
    this.cloudUniforms.uSunDir.value.copy(this.state.sunDir);
    this.cloudUniforms.uSunColor.value.copy(this.state.sunColor);
    this.cloudUniforms.uSkyTint.value.copy(this.state.skyColor);
    this.cloudUniforms.uNight.value = tp.night;

    // Fog
    if (!this.scene.fog) {
      this.scene.fog = new THREE.FogExp2(this.state.fogColor, this.state.fogDensity);
    } else {
      this.scene.fog.color.copy(this.state.fogColor);
      this.scene.fog.density = this.state.fogDensity;
    }

    // Bake IBL environment map from the procedural sky (fast offscreen pass)
    this._bakeIBL();
    return this.state;
  }

  _bakeIBL() {
    try {
      const envScene = new THREE.Scene();
      const skyClone = new Sky();
      skyClone.scale.setScalar(200);
      skyClone.material.uniforms.turbidity.value = this.skyUniforms.turbidity.value;
      skyClone.material.uniforms.rayleigh.value = this.skyUniforms.rayleigh.value;
      skyClone.material.uniforms.mieCoefficient.value = this.skyUniforms.mieCoefficient.value;
      skyClone.material.uniforms.mieDirectionalG.value = this.skyUniforms.mieDirectionalG.value;
      skyClone.material.uniforms.sunPosition.value.copy(this.skyUniforms.sunPosition.value);
      envScene.add(skyClone);

      const rt = this.pmrem.fromScene(envScene, 0.04);
      if (this.envRT) this.envRT.dispose();
      this.envRT = rt;
      this.scene.environment = rt.texture;
      skyClone.geometry.dispose();
      skyClone.material.dispose();
    } catch {
      // Fallback: hemisphere ambient still illuminates everything cleanly
    }
  }

  update(dt, time, cameraPos) {
    this.cloudUniforms.uTime.value = time;
    this.sky.position.set(cameraPos.x, 0, cameraPos.z);
    this.clouds.position.set(cameraPos.x, 780, cameraPos.z);
    this.stars.position.set(cameraPos.x, 0, cameraPos.z);

    // Rain volume tracks camera
    const raining = this.state.rain > 0.05;
    this.rainPoints.visible = raining;
    if (raining) {
      this.rainPoints.position.set(cameraPos.x, Math.max(0, cameraPos.y - 22), cameraPos.z);
      const pos = this.rainPoints.geometry.attributes.position;
      const fall = 38 * dt;
      const windX = 5.2 * this.state.wind * dt;
      for (let i = 0; i < pos.count; i++) {
        let x = pos.getX(i) + windX;
        let y = pos.getY(i) - fall;
        if (y < -8) {
          y = 48;
          x = (Math.random() - 0.5) * 90;
        }
        if (x > 45) x -= 90;
        pos.setX(i, x);
        pos.setY(i, y);
      }
      pos.needsUpdate = true;
    }

    // Snow active in snow weather OR high elevation mountain peaks
    const elev = terrainMath.getHeight(cameraPos.x, cameraPos.z);
    const snowing = this.state.snow > 0.2 || elev > 62;
    this.snowPoints.visible = snowing;
    if (snowing) {
      this.snowPoints.position.set(cameraPos.x, Math.max(0, cameraPos.y - 18), cameraPos.z);
      const pos = this.snowPoints.geometry.attributes.position;
      const fall = 4.6 * dt;
      for (let i = 0; i < pos.count; i++) {
        let x = pos.getX(i) + Math.sin(time + i) * 1.4 * dt;
        let y = pos.getY(i) - fall;
        if (y < -8) y = 40;
        pos.setX(i, x);
        pos.setY(i, y);
      }
      pos.needsUpdate = true;
    }
  }

  dispose() {
    if (this.envRT) this.envRT.dispose();
    this.pmrem.dispose();
  }
}
