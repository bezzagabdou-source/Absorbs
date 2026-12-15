import * as THREE from 'three';

/**
 * Manages directional sun/moon lighting with multi-cascade-style shadow frustum
 * tracking (snapped to texel grid to stop shadow shimmering), hemisphere sky bounce,
 * and pooled dynamic point lights for muzzle flashes & explosions.
 */
export class LightingSystem {
  constructor(scene, quality) {
    this.scene = scene;
    this.quality = quality;

    this.hemi = new THREE.HemisphereLight(0x8bb6df, 0x3f4a32, 0.72);
    this.scene.add(this.hemi);

    this.sun = new THREE.DirectionalLight(0xfff0d6, 3.0);
    this.sun.castShadow = !!quality.shadowsEnabled;
    this.sun.shadow.mapSize.set(quality.shadowMapSize, quality.shadowMapSize);
    this.sun.shadow.bias = -0.00045;
    this.sun.shadow.normalBias = 0.04;
    const d = 110;
    this.sun.shadow.camera.left = -d;
    this.sun.shadow.camera.right = d;
    this.sun.shadow.camera.top = d;
    this.sun.shadow.camera.bottom = -d;
    this.sun.shadow.camera.near = 1;
    this.sun.shadow.camera.far = 420;
    this.scene.add(this.sun);
    this.scene.add(this.sun.target);

    // Secondary wide soft cascade fill light for mid-range shadow continuity (High/Ultra)
    this.farSun = null;
    if (quality.shadowCascades >= 3) {
      this.farSun = new THREE.DirectionalLight(0xfff0d6, 0.25);
      this.farSun.castShadow = true;
      this.farSun.shadow.mapSize.set(1024, 1024);
      this.farSun.shadow.bias = -0.0012;
      const fd = 340;
      this.farSun.shadow.camera.left = -fd;
      this.farSun.shadow.camera.right = fd;
      this.farSun.shadow.camera.top = fd;
      this.farSun.shadow.camera.bottom = -fd;
      this.farSun.shadow.camera.near = 5;
      this.farSun.shadow.camera.far = 760;
      this.scene.add(this.farSun);
      this.scene.add(this.farSun.target);
    }

    // Subtle rim/fill directional from opposite side for AAA silhouette pop
    this.fill = new THREE.DirectionalLight(0x88b4e6, 0.35);
    this.fill.position.set(-100, 40, -100);
    this.scene.add(this.fill);

    // Pooled transient point lights (muzzle flashes, explosions, molotov fire)
    this.flashPool = [];
    for (let i = 0; i < 6; i++) {
      const l = new THREE.PointLight(0xffb347, 0, 18, 2);
      l.visible = false;
      this.scene.add(l);
      this.flashPool.push({ light: l, life: 0, maxLife: 0.08, intensity: 0 });
    }
    this._dir = new THREE.Vector3();
  }

  applyLightingState(state) {
    this.sun.color.copy(state.sunColor);
    this.sun.intensity = state.sunIntensity;
    this.hemi.color.copy(state.ambientColor);
    this.hemi.intensity = state.ambientIntensity;
    this.fill.intensity = 0.25 + (1 - state.night) * 0.2;
    this._dir.copy(state.sunDir).normalize();
    if (this.farSun) {
      this.farSun.color.copy(state.sunColor);
    }
  }

  spawnFlash(x, y, z, color = 0xffbb55, intensity = 9.0, distance = 16, duration = 0.07) {
    let slot = this.flashPool.find((f) => f.life <= 0) || this.flashPool[0];
    slot.light.position.set(x, y, z);
    slot.light.color.setHex(color);
    slot.light.intensity = intensity;
    slot.light.distance = distance;
    slot.light.visible = true;
    slot.life = duration;
    slot.maxLife = duration;
    slot.intensity = intensity;
  }

  update(dt, focusPos) {
    // Snap near shadow camera to 2m grid to avoid shadow-edge crawling while walking
    const sx = Math.round(focusPos.x / 2) * 2;
    const sz = Math.round(focusPos.z / 2) * 2;
    const sy = Math.max(-5, focusPos.y);

    this.sun.target.position.set(sx, sy, sz);
    this.sun.position.set(
      sx + this._dir.x * 190,
      sy + this._dir.y * 190,
      sz + this._dir.z * 190
    );

    if (this.farSun) {
      const fx = Math.round(focusPos.x / 10) * 10;
      const fz = Math.round(focusPos.z / 10) * 10;
      this.farSun.target.position.set(fx, sy, fz);
      this.farSun.position.set(
        fx + this._dir.x * 340,
        sy + this._dir.y * 340,
        fz + this._dir.z * 340
      );
    }

    // Update transient flash lights
    for (let i = 0; i < this.flashPool.length; i++) {
      const f = this.flashPool[i];
      if (f.life > 0) {
        f.life -= dt;
        if (f.life <= 0) {
          f.light.visible = false;
          f.light.intensity = 0;
        } else {
          f.light.intensity = f.intensity * (f.life / f.maxLife);
        }
      }
    }
  }
}
