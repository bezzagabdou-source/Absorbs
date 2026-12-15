import * as THREE from 'three';
import { SURFACE } from '../core/Constants.js';
import { ObjectPool } from '../core/Pool.js';
import { terrainMath } from '../world/TerrainMath.js';

/**
 * High-performance pooled VFX manager:
 * muzzle flashes, glowing bullet tracers, physics-bouncing shell casings,
 * surface-specific impact decals & particle bursts, smoke grenade clouds,
 * explosions with expanding shockwave ring + debris, molotov fire zones, and footstep dust.
 */
export class VFXSystem {
  constructor(scene, sprites, lighting, quality) {
    this.scene = scene;
    this.sprites = sprites;
    this.lighting = lighting;
    this.quality = quality;

    this.group = new THREE.Group();
    this.group.name = 'VFX';
    this.scene.add(this.group);

    this.smokeZones = []; // { x, y, z, radius, life } for AI LOS blocking
    this.fireZones = [];  // { x, y, z, radius, life, dps, owner }

    const maxP = quality.maxParticles || 450;
    const maxD = quality.maxDecals || 120;

    // Pooled tracers (stretched glowing lines)
    this.tracerPool = new ObjectPool(
      () => {
        const geo = new THREE.BufferGeometry().setFromPoints([new THREE.Vector3(), new THREE.Vector3(0, 0, -1)]);
        const mat = new THREE.LineBasicMaterial({ color: 0xffde88, transparent: true, opacity: 0.9 });
        const line = new THREE.Line(geo, mat);
        line.visible = false;
        this.group.add(line);
        return { mesh: line, life: 0, maxLife: 0.06 };
      },
      (o, ax, ay, az, bx, by, bz, color) => {
        const p = o.mesh.geometry.attributes.position;
        p.setXYZ(0, ax, ay, az);
        p.setXYZ(1, bx, by, bz);
        p.needsUpdate = true;
        o.mesh.material.color.setHex(color);
        o.mesh.material.opacity = 0.92;
        o.mesh.visible = true;
        o.life = 0.065;
        o.maxLife = 0.065;
      },
      12, 80
    );

    // Pooled bullet impact decals
    const decalGeo = new THREE.PlaneGeometry(0.18, 0.18);
    this.decalPool = new ObjectPool(
      () => {
        const mat = new THREE.MeshBasicMaterial({ map: sprites.decalTex, transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2 });
        const m = new THREE.Mesh(decalGeo, mat);
        m.visible = false;
        this.group.add(m);
        return { mesh: m, life: 0 };
      },
      (o, x, y, z, nx, ny, nz, surface) => {
        o.mesh.position.set(x + nx * 0.02, y + ny * 0.02, z + nz * 0.02);
        o.mesh.lookAt(x + nx, y + ny, z + nz);
        o.mesh.rotation.z = Math.random() * Math.PI * 2;
        o.mesh.material.color.setHex(surface === SURFACE.FLESH ? 0x6b0808 : surface === SURFACE.WOOD ? 0x261a10 : 0x161618);
        o.mesh.scale.setScalar(surface === SURFACE.FLESH ? 1.6 : 1.0);
        o.mesh.visible = true;
        o.life = 18.0;
      },
      16, maxD
    );

    // Pooled sprites for smoke/dust/explosion fireballs/sparks
    this.particlePool = new ObjectPool(
      () => {
        const mat = new THREE.SpriteMaterial({ map: sprites.smokeTex, transparent: true, depthWrite: false });
        const sp = new THREE.Sprite(mat);
        sp.visible = false;
        this.group.add(sp);
        return { sprite: sp, vx: 0, vy: 0, vz: 0, life: 0, maxLife: 1, grow: 0, grav: 0, baseAlpha: 1 };
      },
      (o, x, y, z, vx, vy, vz, scale, color, life, grow = 0.8, grav = 0, alpha = 0.85, additive = false) => {
        o.sprite.position.set(x, y, z);
        o.sprite.scale.setScalar(scale);
        o.sprite.material.color.setHex(color);
        o.sprite.material.blending = additive ? THREE.AdditiveBlending : THREE.NormalBlending;
        o.sprite.material.opacity = alpha;
        o.sprite.visible = true;
        o.vx = vx; o.vy = vy; o.vz = vz;
        o.life = life; o.maxLife = life;
        o.grow = grow; o.grav = grav; o.baseAlpha = alpha;
      },
      24, maxP
    );

    // Pooled physics-bouncing brass shell casings
    const shellGeo = new THREE.CylinderGeometry(0.012, 0.012, 0.048, 5);
    const shellMat = new THREE.MeshStandardMaterial({ color: 0xd4a438, metalness: 0.9, roughness: 0.25 });
    this.shellPool = new ObjectPool(
      () => {
        const m = new THREE.Mesh(shellGeo, shellMat);
        m.visible = false;
        this.group.add(m);
        return { mesh: m, vx: 0, vy: 0, vz: 0, life: 0, rx: 0, rz: 0 };
      },
      (o, x, y, z, vx, vy, vz) => {
        o.mesh.position.set(x, y, z);
        o.mesh.visible = true;
        o.vx = vx; o.vy = vy; o.vz = vz;
        o.rx = 12 + Math.random() * 14;
        o.rz = 8 + Math.random() * 12;
        o.life = 2.8;
      },
      10, 48
    );

    // Pooled muzzle flash sprites
    this.muzzlePool = new ObjectPool(
      () => {
        const mat = new THREE.SpriteMaterial({ map: sprites.muzzleTex, blending: THREE.AdditiveBlending, transparent: true, depthWrite: false });
        const sp = new THREE.Sprite(mat);
        sp.visible = false;
        this.group.add(sp);
        return { sprite: sp, life: 0 };
      },
      (o, x, y, z, scale) => {
        o.sprite.position.set(x, y, z);
        o.sprite.scale.setScalar(scale);
        o.sprite.material.rotation = Math.random() * Math.PI * 2;
        o.sprite.visible = true;
        o.life = 0.055;
      },
      4, 24
    );

    // Shockwave rings for explosions
    const ringGeo = new THREE.RingGeometry(0.6, 1.0, 28);
    ringGeo.rotateX(-Math.PI / 2);
    this.rings = [];
    for (let i = 0; i < 4; i++) {
      const mat = new THREE.MeshBasicMaterial({ color: 0xffd38a, transparent: true, opacity: 0, side: THREE.DoubleSide, depthWrite: false });
      const m = new THREE.Mesh(ringGeo, mat);
      m.visible = false;
      this.group.add(m);
      this.rings.push({ mesh: m, life: 0, maxLife: 0.45, maxScale: 16 });
    }
  }

  spawnMuzzleFlash(x, y, z, scale = 0.42, withLight = true) {
    this.muzzlePool.acquire(x, y, z, scale);
    if (withLight && this.lighting) {
      this.lighting.spawnFlash(x, y, z, 0xffc055, 11, 14, 0.055);
    }
  }

  spawnShellCasing(x, y, z, rightX, rightZ) {
    this.shellPool.acquire(
      x, y, z,
      rightX * (1.8 + Math.random() * 1.1) + (Math.random() - 0.5) * 0.4,
      2.1 + Math.random() * 1.0,
      rightZ * (1.8 + Math.random() * 1.1) + (Math.random() - 0.5) * 0.4
    );
  }

  spawnTracer(ax, ay, az, bx, by, bz, color = 0xffdf80) {
    this.tracerPool.acquire(ax, ay, az, bx, by, bz, color);
  }

  spawnSmokePuff(x, y, z, scale = 1.0, life = 0.7, color = 0xd4d8de) {
    this.particlePool.acquire(x, y, z, (Math.random() - 0.5) * 0.8, 0.6 + Math.random() * 0.6, (Math.random() - 0.5) * 0.8, scale, color, life, 1.4, 0, 0.52, false);
  }

  spawnFootstepDust(x, y, z, surface) {
    const col = surface === SURFACE.SAND ? 0xd9be8a : surface === SURFACE.SNOW ? 0xeef5fc : surface === SURFACE.WATER ? 0xbce6f5 : 0x8f826c;
    this.particlePool.acquire(x, y + 0.12, z, (Math.random() - 0.5) * 0.7, 0.55, (Math.random() - 0.5) * 0.7, 0.42, col, 0.45, 0.8, -0.3, 0.35, false);
  }

  spawnImpact(x, y, z, nx, ny, nz, surface) {
    if (surface !== SURFACE.WATER) {
      this.decalPool.acquire(x, y, z, nx, ny, nz, surface);
    }
    const isMetal = surface === SURFACE.METAL;
    const isBlood = surface === SURFACE.FLESH;
    const isWood = surface === SURFACE.WOOD;
    const isWater = surface === SURFACE.WATER;
    const color = isBlood ? 0xa11212 : isMetal ? 0xffc857 : isWood ? 0x9c6e44 : isWater ? 0xbde6f5 : surface === SURFACE.SAND ? 0xe2c792 : 0xb5afa3;
    const count = isBlood ? 5 : isMetal ? 6 : 4;
    for (let i = 0; i < count; i++) {
      this.particlePool.acquire(
        x, y, z,
        nx * (1.8 + Math.random() * 2.5) + (Math.random() - 0.5) * 2.6,
        ny * (1.6 + Math.random() * 2.4) + Math.random() * 2.2,
        nz * (1.8 + Math.random() * 2.5) + (Math.random() - 0.5) * 2.6,
        isMetal ? 0.18 : 0.36, color, isMetal ? 0.25 : 0.48, isMetal ? -0.3 : 1.1, isMetal ? -9 : -3.5, isMetal ? 1.0 : 0.75, isMetal
      );
    }
  }

  spawnExplosion(x, y, z, radius = 9) {
    if (this.lighting) this.lighting.spawnFlash(x, y + 1.5, z, 0xff8a2b, 32, radius * 5, 0.38);
    // Fireball + thick black smoke + flying debris
    for (let i = 0; i < 16; i++) {
      const a = Math.random() * Math.PI * 2;
      const spd = 2 + Math.random() * (radius * 0.9);
      this.particlePool.acquire(
        x, y + 0.5, z,
        Math.cos(a) * spd, 3 + Math.random() * 7, Math.sin(a) * spd,
        2.2 + Math.random() * 1.8, i < 8 ? 0xff8d24 : 0x2c2c30, i < 8 ? 0.65 : 2.1, 2.2, i < 8 ? 1.2 : -1.4, 0.92, i < 8
      );
    }
    const ring = this.rings.find((r) => r.life <= 0) || this.rings[0];
    ring.mesh.position.set(x, y + 0.25, z);
    ring.mesh.scale.setScalar(0.5);
    ring.mesh.visible = true;
    ring.life = ring.maxLife;
    ring.maxScale = radius * 1.9;
  }

  spawnSmokeCloud(x, y, z, radius = 9, duration = 15) {
    this.smokeZones.push({ x, y, z, radius, life: duration });
    for (let i = 0; i < 14; i++) {
      const a = Math.random() * Math.PI * 2;
      const r = Math.random() * radius * 0.55;
      this.particlePool.acquire(
        x + Math.cos(a) * r, y + 1.4 + Math.random() * 2.2, z + Math.sin(a) * r,
        (Math.random() - 0.5) * 0.6, 0.45, (Math.random() - 0.5) * 0.6,
        5.5 + Math.random() * 2.5, 0xcad2db, duration * (0.75 + Math.random() * 0.3), 0.35, 0, 0.85, false
      );
    }
  }

  spawnFireZone(x, y, z, radius = 5.5, duration = 7.5, owner = null) {
    this.fireZones.push({ x, y, z, radius, life: duration, dps: 24, owner });
    for (let i = 0; i < 12; i++) {
      const a = Math.random() * Math.PI * 2;
      const r = Math.random() * radius * 0.65;
      this.particlePool.acquire(
        x + Math.cos(a) * r, y + 0.6, z + Math.sin(a) * r,
        (Math.random() - 0.5) * 0.5, 1.8 + Math.random() * 1.5, (Math.random() - 0.5) * 0.5,
        1.8, i % 2 === 0 ? 0xff7b1f : 0xffcc33, duration * 0.65, 0.4, 0.3, 0.9, true
      );
    }
  }

  /**
   * Returns true if segment A->B passes through an active smoke grenade cloud.
   */
  isBlockedBySmoke(ax, az, bx, bz) {
    for (let i = 0; i < this.smokeZones.length; i++) {
      const s = this.smokeZones[i];
      const vx = bx - ax, vz = bz - az;
      const lenSq = vx * vx + vz * vz || 1;
      const t = Math.max(0, Math.min(1, ((s.x - ax) * vx + (s.z - az) * vz) / lenSq));
      const cx = ax + vx * t, cz = az + vz * t;
      if (Math.hypot(s.x - cx, s.z - cz) < s.radius) return true;
    }
    return false;
  }

  update(dt, actors = [], onFireDamage = null) {
    // Tracers
    for (let i = this.tracerPool.active.length - 1; i >= 0; i--) {
      const t = this.tracerPool.active[i];
      t.life -= dt;
      if (t.life <= 0) { t.mesh.visible = false; this.tracerPool.releaseAt(i); }
      else t.mesh.material.opacity = t.life / t.maxLife;
    }

    // Muzzle flashes
    for (let i = this.muzzlePool.active.length - 1; i >= 0; i--) {
      const m = this.muzzlePool.active[i];
      m.life -= dt;
      if (m.life <= 0) { m.sprite.visible = false; this.muzzlePool.releaseAt(i); }
    }

    // Decals
    for (let i = this.decalPool.active.length - 1; i >= 0; i--) {
      const d = this.decalPool.active[i];
      d.life -= dt;
      if (d.life <= 0) { d.mesh.visible = false; this.decalPool.releaseAt(i); }
    }

    // Particles
    for (let i = this.particlePool.active.length - 1; i >= 0; i--) {
      const p = this.particlePool.active[i];
      p.life -= dt;
      if (p.life <= 0) { p.sprite.visible = false; this.particlePool.releaseAt(i); continue; }
      p.vy += p.grav * dt;
      p.sprite.position.x += p.vx * dt;
      p.sprite.position.y += p.vy * dt;
      p.sprite.position.z += p.vz * dt;
      p.sprite.scale.addScalar(p.grow * dt);
      p.sprite.material.opacity = p.baseAlpha * (p.life / p.maxLife);
    }

    // Shell casings bounce on terrain
    for (let i = this.shellPool.active.length - 1; i >= 0; i--) {
      const s = this.shellPool.active[i];
      s.life -= dt;
      if (s.life <= 0) { s.mesh.visible = false; this.shellPool.releaseAt(i); continue; }
      s.vy -= 18 * dt;
      s.mesh.position.x += s.vx * dt;
      s.mesh.position.y += s.vy * dt;
      s.mesh.position.z += s.vz * dt;
      s.mesh.rotation.x += s.rx * dt;
      s.mesh.rotation.z += s.rz * dt;
      const g = terrainMath.getHeight(s.mesh.position.x, s.mesh.position.z) + 0.03;
      if (s.mesh.position.y < g) {
        s.mesh.position.y = g;
        s.vy *= -0.35;
        s.vx *= 0.5;
        s.vz *= 0.5;
      }
    }

    // Shockwave rings
    for (let i = 0; i < this.rings.length; i++) {
      const r = this.rings[i];
      if (r.life > 0) {
        r.life -= dt;
        const t = 1 - Math.max(0, r.life / r.maxLife);
        r.mesh.scale.setScalar(0.5 + t * r.maxScale);
        r.mesh.material.opacity = (1 - t) * 0.72;
        if (r.life <= 0) r.mesh.visible = false;
      }
    }

    // Smoke & fire gameplay zones
    for (let i = this.smokeZones.length - 1; i >= 0; i--) {
      this.smokeZones[i].life -= dt;
      if (this.smokeZones[i].life <= 0) this.smokeZones.splice(i, 1);
    }
    for (let i = this.fireZones.length - 1; i >= 0; i--) {
      const f = this.fireZones[i];
      f.life -= dt;
      if (Math.random() < dt * 7) {
        const a = Math.random() * 6.28;
        const r = Math.random() * f.radius * 0.65;
        this.particlePool.acquire(f.x + Math.cos(a) * r, f.y + 0.3, f.z + Math.sin(a) * r, 0, 2.2, 0, 1.3, 0xff8a22, 0.45, 0.4, 0, 0.85, true);
      }
      if (onFireDamage) {
        for (let a = 0; a < actors.length; a++) {
          const act = actors[a];
          if (!act.alive) continue;
          if (Math.hypot(act.x - f.x, act.z - f.z) < f.radius && Math.abs(act.y - f.y) < 3.0) {
            onFireDamage(act, f.dps * dt, f.owner);
          }
        }
      }
      if (f.life <= 0) this.fireZones.splice(i, 1);
    }
  }
}
