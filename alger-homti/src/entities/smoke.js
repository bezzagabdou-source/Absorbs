/**
 * ALGER HOMTI — 3D smoke & particle systems.
 *
 * Cigarette smoke: real billboarded volumetric puffs that rise, expand, swirl
 * and fade — GPU points with a soft shader, so a lit cigarette costs one draw
 * call. Also used for tyre smoke, dust, seagull-free confetti of the market and
 * impact sparks.
 */

import * as THREE from 'three';
import { textures } from '../world/textures.js';

const VERT = /* glsl */ `
  attribute float aSeed;
  attribute float aLife;
  attribute vec3 aVel;
  attribute float aSize;
  uniform float uTime;
  uniform float uScale;
  varying float vLife;
  varying float vSeed;
  void main() {
    vSeed = aSeed;
    vLife = aLife;
    vec3 p = position;
    // age the particle: it recycles every cycleSec
    float age = fract(aLife + uTime * (0.10 + aSeed * 0.05));
    p += aVel * age * 6.0;
    p.y += age * age * 1.8;
    p.x += sin(age * 6.28 + aSeed * 6.28) * age * 0.5;
    p.z += cos(age * 5.12 + aSeed * 6.28) * age * 0.4;
    vec4 mv = modelViewMatrix * vec4(p, 1.0);
    gl_Position = projectionMatrix * mv;
    gl_PointSize = aSize * (0.35 + age * 2.6) * uScale * (300.0 / -mv.z);
  }
`;

const FRAG = /* glsl */ `
  uniform sampler2D uMap;
  uniform vec3 uColor;
  uniform float uOpacity;
  varying float vLife;
  varying float vSeed;
  void main() {
    vec4 t = texture2D(uMap, gl_PointCoord);
    float age = fract(vLife);
    float a = t.a * uOpacity * smoothstep(0.0, 0.18, age) * (1.0 - smoothstep(0.45, 1.0, age));
    if (a < 0.008) discard;
    gl_FragColor = vec4(uColor, a);
  }
`;

/**
 * A pool of `count` recycled smoke puffs. Emit by calling emit(origin, opts).
 */
export class SmokeSystem {
  constructor(scene, { count = 60, color = 0xdadada, opacity = 0.55, size = 0.9 } = {}) {
    this.count = count;
    this.cursor = 0;
    const geo = new THREE.BufferGeometry();
    this.pos = new Float32Array(count * 3);
    this.seed = new Float32Array(count);
    this.life = new Float32Array(count);
    this.vel = new Float32Array(count * 3);
    this.size = new Float32Array(count);
    for (let i = 0; i < count; i++) {
      this.pos[i * 3 + 1] = -9999;
      this.seed[i] = Math.random();
      this.life[i] = Math.random();
      this.size[i] = size * (0.7 + Math.random() * 0.7);
    }
    geo.setAttribute('position', new THREE.BufferAttribute(this.pos, 3));
    geo.setAttribute('aSeed', new THREE.BufferAttribute(this.seed, 1));
    geo.setAttribute('aLife', new THREE.BufferAttribute(this.life, 1));
    geo.setAttribute('aVel', new THREE.BufferAttribute(this.vel, 3));
    geo.setAttribute('aSize', new THREE.BufferAttribute(this.size, 1));
    this.geo = geo;

    this.mat = new THREE.ShaderMaterial({
      uniforms: {
        uTime: { value: 0 },
        uMap: { value: textures.sprite('smoke') },
        uColor: { value: new THREE.Color(color) },
        uOpacity: { value: opacity },
        uScale: { value: 1 },
      },
      vertexShader: VERT,
      fragmentShader: FRAG,
      transparent: true,
      depthWrite: false,
    });
    this.points = new THREE.Points(geo, this.mat);
    this.points.frustumCulled = false;
    scene.add(this.points);

    this._active = new Array(count).fill(null);
  }

  /** Emit one puff. `dir` biases the initial velocity. */
  emit(x, y, z, { dir = [0, 1, 0], speed = 0.3, life = 1, sizeMul = 1, cycle = 1 } = {}) {
    const i = this.cursor;
    this.cursor = (this.cursor + 1) % this.count;
    this.pos[i * 3] = x;
    this.pos[i * 3 + 1] = y;
    this.pos[i * 3 + 2] = z;
    this.vel[i * 3] = dir[0] * speed + (Math.random() - 0.5) * 0.1;
    this.vel[i * 3 + 1] = Math.abs(dir[1]) * speed + 0.12;
    this.vel[i * 3 + 2] = dir[2] * speed + (Math.random() - 0.5) * 0.1;
    this.seed[i] = Math.random();
    // reset the age so the puff starts fresh
    this.life[i] = 0;
    this.size[i] = sizeMul * (0.7 + Math.random() * 0.7);
    const time = this.mat.uniforms.uTime.value;
    // store the global "birth" inside aLife via the shader's fract() clock:
    // life = current clock position so age starts at 0
    this.life[i] = -time * 0.1 - Math.random() * 0.02;
    this.geo.attributes.position.needsUpdate = true;
    this.geo.attributes.aVel.needsUpdate = true;
    this.geo.attributes.aSize.needsUpdate = true;
    this.geo.attributes.aLife.needsUpdate = true;
    this.geo.attributes.aSeed.needsUpdate = true;
  }

  update(dt, time) {
    this.mat.uniforms.uTime.value = time;
  }

  /** Jump every particle in the pool to a new world position (fast travel). */
  relocate(x, y, z) {
    for (let i = 0; i < this.count; i++) {
      // keep the pool spread around the new origin so old puffs never linger
      this.pos[i * 3] = x + (Math.random() - 0.5) * 0.4;
      this.pos[i * 3 + 1] = y + Math.random() * 0.3;
      this.pos[i * 3 + 2] = z + (Math.random() - 0.5) * 0.4;
      this.life[i] = -this.mat.uniforms.uTime.value * 0.1 - Math.random();
    }
    this.geo.attributes.position.needsUpdate = true;
    this.geo.attributes.aLife.needsUpdate = true;
  }

  setScale(s) {
    this.mat.uniforms.uScale.value = s;
  }

  dispose() {
    this.points.parent?.remove(this.points);
    this.geo.dispose();
    this.mat.dispose();
  }
}

/**
 * Cigarette smoke rig attached to the hero's mouth. Emits slow, curling puffs
 * that drift up and downwind, plus a brighter ember glow when drawing.
 */
export class CigaretteSmoke {
  constructor(scene, opts = {}) {
    this.sys = new SmokeSystem(scene, { count: opts.count ?? 46, color: 0xe8e8ea, opacity: 0.42, size: 0.42 });
    this.accum = 0;
    this.rate = 2.2; // puffs per second while idle-smoking
    this.wind = new THREE.Vector3(0.35, 0.06, -0.2);
  }

  update(dt, time, mouthPos, dir) {
    this.sys.update(dt, time);
    this.accum += dt * this.rate;
    while (this.accum > 1) {
      this.accum -= 1;
      this.sys.emit(mouthPos.x + (Math.random() - 0.5) * 0.03, mouthPos.y, mouthPos.z + (Math.random() - 0.5) * 0.03, {
        dir: [this.wind.x + dir.x * 0.2, 0.55, this.wind.z + dir.z * 0.2],
        speed: 0.32,
        sizeMul: 0.8 + Math.random() * 0.5,
      });
    }
  }

  burst(mouthPos, dir, n = 14) {
    for (let i = 0; i < n; i++) {
      this.sys.emit(mouthPos.x, mouthPos.y, mouthPos.z, {
        dir: [dir.x * 1.4 + (Math.random() - 0.5) * 0.4, 0.9, dir.z * 1.4 + (Math.random() - 0.5) * 0.4],
        speed: 0.9 + Math.random() * 0.6,
        sizeMul: 1.3 + Math.random() * 0.8,
      });
    }
  }
}

/** Tyre smoke, dust and impact sparks share this light wrapper. */
export class WorldParticles {
  constructor(scene, preset) {
    const density = Math.max(0.25, preset.particles || 0.5);
    this.dust = new SmokeSystem(scene, { count: Math.round(70 * density), color: 0xcbb897, opacity: 0.4, size: 1.5 });
    this.tyre = new SmokeSystem(scene, { count: Math.round(50 * density), color: 0xd8d8d8, opacity: 0.5, size: 1.2 });
    this.accumDust = 0;
  }

  update(dt, time) {
    this.dust.update(dt, time);
    this.tyre.update(dt, time);
  }

  puffDust(x, y, z, n = 3) {
    for (let i = 0; i < n; i++) this.dust.emit(x, y, z, { dir: [0, 0.3, 0], speed: 0.5, sizeMul: 1.2 });
  }

  puffTyre(x, y, z, n = 4) {
    for (let i = 0; i < n; i++) this.tyre.emit(x, y, z, { dir: [0, 0.2, 0], speed: 0.6, sizeMul: 1.4 });
  }
}
