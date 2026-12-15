import * as THREE from 'three';
import { WEAPONS } from '../data/WeaponsData.js';
import { terrainMath } from '../world/TerrainMath.js';

/**
 * Handles all 5 throwables (frag, smoke, flashbang, stun, molotov) with physics bounce arcs,
 * fuse timers, and area gameplay effects, plus melee combat knife lunge and heartbeat sensor pulse.
 */
export class ThrowablesSystem {
  constructor(scene, physics, vfx, audio, events) {
    this.scene = scene;
    this.physics = physics;
    this.vfx = vfx;
    this.audio = audio;
    this.events = events;
    this.active = [];
    this.geo = new THREE.SphereGeometry(0.11, 8, 6);
  }

  throwGrenade(owner, typeId, ox, oy, oz, dx, dy, dz, power = 21) {
    const def = WEAPONS[typeId] || WEAPONS.frag;
    const colMap = { frag: 0x3b4a33, smoke: 0x9aa4ad, flash: 0xdbe2e8, stun: 0x3f6b8a, molotov: 0xb85824 };
    const mat = new THREE.MeshStandardMaterial({ color: colMap[def.throwType] || 0x444444, roughness: 0.55 });
    const mesh = new THREE.Mesh(this.geo, mat);
    mesh.position.set(ox, oy, oz);
    this.scene.add(mesh);

    this.active.push({
      owner, def,
      x: ox, y: oy, z: oz,
      vx: dx * power, vy: dy * power + 4.8, vz: dz * power,
      fuse: def.fuseTime || 2.8,
      mesh,
    });
    if (this.audio) this.audio.playThrow();
  }

  update(dt, actors, onExplosion, onFlashPlayer, onStunActor) {
    for (let i = this.active.length - 1; i >= 0; i--) {
      const g = this.active[i];
      g.fuse -= dt;
      g.vy -= 18.5 * dt;
      const nx = g.x + g.vx * dt;
      const ny = g.y + g.vy * dt;
      const nz = g.z + g.vz * dt;

      // Ground bounce
      const groundY = terrainMath.getHeight(nx, nz) + 0.12;
      if (ny <= groundY) {
        g.y = groundY;
        g.vy = Math.abs(g.vy) * 0.36;
        g.vx *= 0.62;
        g.vz *= 0.62;
        if (g.def.throwType === 'molotov') g.fuse = 0; // Shatter on impact
      } else {
        g.x = nx; g.y = ny; g.z = nz;
      }

      // Wall bounce check using normalized horizontal direction + surface normal reflection
      const spdXZ = Math.hypot(g.vx, g.vz);
      if (spdXZ > 0.2) {
        const hit = this.physics.raycast(g.x, g.y, g.z, g.vx / spdXZ, 0, g.vz / spdXZ, Math.max(0.35, spdXZ * dt + 0.16), { includeActors: false, includeTerrain: false });
        if (hit) {
          const dot = g.vx * hit.nx + g.vz * hit.nz;
          if (dot < 0) {
            g.vx = (g.vx - 2 * dot * hit.nx) * 0.52;
            g.vz = (g.vz - 2 * dot * hit.nz) * 0.52;
          } else {
            g.vx *= -0.5;
            g.vz *= -0.5;
          }
          if (g.def.throwType === 'molotov') g.fuse = 0;
        }
      }

      g.mesh.position.set(g.x, g.y, g.z);
      g.mesh.rotation.x += dt * 7;

      if (g.fuse <= 0) {
        this._detonate(g, actors, onExplosion, onFlashPlayer, onStunActor);
        this.scene.remove(g.mesh);
        g.mesh.material.dispose();
        this.active.splice(i, 1);
      }
    }
  }

  _detonate(g, actors, onExplosion, onFlashPlayer, onStunActor) {
    const t = g.def.throwType;
    if (t === 'frag') {
      if (onExplosion) onExplosion(g.x, g.y, g.z, g.def.splashRadius || 8.5, g.def.damage || 180, g.owner, g.def);
    } else if (t === 'smoke') {
      if (this.vfx) this.vfx.spawnSmokeCloud(g.x, g.y, g.z, g.def.splashRadius || 9, g.def.duration || 15);
      if (this.audio) this.audio.playSmokeHiss({ x: g.x, y: g.y, z: g.z });
    } else if (t === 'molotov') {
      if (this.vfx) this.vfx.spawnFireZone(g.x, g.y, g.z, g.def.splashRadius || 5.5, g.def.duration || 7.5, g.owner);
      if (this.audio) this.audio.playExplosion({ x: g.x, y: g.y, z: g.z }, 0.45);
    } else if (t === 'flash' || t === 'stun') {
      if (this.vfx) this.vfx.spawnExplosion(g.x, g.y, g.z, 3.5);
      if (this.audio) this.audio.playExplosion({ x: g.x, y: g.y, z: g.z }, 0.55);
      const r = g.def.splashRadius || 12;
      for (const a of actors) {
        if (!a.alive) continue;
        const d = Math.hypot(a.x - g.x, a.y + 1.4 - g.y, a.z - g.z);
        if (d < r) {
          const factor = 1 - d / r;
          if (a.isPlayer && onFlashPlayer) onFlashPlayer(t === 'flash' ? factor : factor * 0.4, factor * 3.2);
          else if (!a.isPlayer && onStunActor) onStunActor(a, factor * (g.def.duration || 4.0));
        }
      }
    }
    if (this.events) {
      this.events.emit('explosion', { x: g.x, y: g.y, z: g.z, range: 260 });
    }
  }

  /**
   * Executes melee knife lunge raycast in front of actor.
   */
  meleeStrike(attacker, ox, oy, oz, dx, dy, dz, onHitActor) {
    const hit = this.physics.raycast(ox, oy, oz, dx, dy, dz, 2.75, { ignoreActorId: attacker.id, includeActors: true, includeTerrain: false });
    if (this.audio) this.audio.playMelee();
    if (hit && hit.kind === 'actor' && onHitActor) {
      onHitActor(hit.actor, 55, 'torso', hit, attacker, WEAPONS.knife);
      return true;
    }
    return false;
  }

  /**
   * Scans actors within 50m for the tactical heartbeat sensor.
   */
  heartbeatScan(origin, actors, maxRange = 50) {
    const hits = [];
    for (let i = 0; i < actors.length; i++) {
      const a = actors[i];
      if (!a.alive || a.id === origin.id) continue;
      const dist = Math.hypot(a.x - origin.x, a.z - origin.z);
      if (dist <= maxRange) {
        hits.push({ x: a.x, z: a.z, dist });
      }
    }
    return hits.sort((a, b) => a.dist - b.dist);
  }
}
