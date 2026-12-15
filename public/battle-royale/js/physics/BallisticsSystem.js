import { SURFACE_PENETRATION, SURFACE } from '../core/Constants.js';
import { clamp, lerp } from '../core/MathUtils.js';

/**
 * Hybrid AAA ballistics system:
 * - Hitscan inside 100m for ultra-crisp gunplay responsiveness with instant material penetration
 * - Physical simulated projectiles beyond 100m (and always for RPG rockets!) with
 *   muzzle velocity, gravity drop, air drag, distance damage falloff, penetration retention,
 *   hit zones (head/torso/limb), helmet mitigation, and armor plate damage reduction.
 */
export class BallisticsSystem {
  constructor(physics, vfx, audio, events) {
    this.physics = physics;
    this.vfx = vfx;
    this.audio = audio;
    this.events = events;
    this.projectiles = [];
    this.hitscanRange = 100.0;
  }

  /**
   * Computes final damage given weapon stats, distance, hit zone, armor/helmet, and retention.
   */
  computeDamage(weapon, dist, zone, target, retention = 1.0) {
    const fallStart = weapon.falloffStart || 40;
    const fallEnd = weapon.falloffEnd || 120;
    const minRatio = weapon.minDmgRatio ?? 0.55;
    let fallMult = 1.0;
    if (dist > fallStart) {
      const t = clamp((dist - fallStart) / Math.max(1, fallEnd - fallStart), 0, 1);
      fallMult = lerp(1.0, minRatio, t);
    }

    let dmg = weapon.damage * fallMult * retention;
    if (zone === 'head') {
      const hsMult = weapon.headshotMult || 1.8;
      const helmetRed = target && target.helmetReduction ? target.helmetReduction : 0;
      dmg *= hsMult * (1.0 - helmetRed);
    } else if (zone === 'limb') {
      dmg *= weapon.limbMult || 0.82;
    }
    return Math.max(1, Math.round(dmg));
  }

  /**
   * Fires a single bullet/pellet or explosive rocket from shooter along unit direction (dx, dy, dz).
   */
  fireShot({ shooter, weapon, stats, ox, oy, oz, dx, dy, dz, onHitActor, onExplosion }) {
    const muzzleVel = stats ? stats.velocity : weapon.velocity;
    const isRocket = !!weapon.explosive;

    // Explosive rockets always simulate as visible physical projectiles
    if (isRocket) {
      this.projectiles.push({
        shooter, weapon, stats,
        x: ox, y: oy, z: oz,
        vx: dx * muzzleVel, vy: dy * muzzleVel, vz: dz * muzzleVel,
        dist: 0, maxDist: 650, gravity: -3.2, drag: 0.0001,
        retention: 1.0, penLeft: 0,
        isRocket: true,
        onHitActor, onExplosion,
      });
      return;
    }

    // Phase 1: Instant hitscan raycast out to 100m (with thin-material penetration!)
    let curOx = ox, curOy = oy, curOz = oz;
    let remaining = this.hitscanRange;
    let retention = 1.0;
    let penLeft = weapon.penetration ?? 0.6;
    let ignoreColliderId = -1;
    let hitDone = false;

    for (let bounce = 0; bounce < 2 && remaining > 1; bounce++) {
      const hit = this.physics.raycast(curOx, curOy, curOz, dx, dy, dz, remaining, {
        ignoreActorId: shooter.id,
        ignoreColliderId,
        includeActors: true,
        includeTerrain: true,
      });
      if (!hit) break;

      if (hit.kind === 'actor') {
        const dmg = this.computeDamage(weapon, hit.dist + (this.hitscanRange - remaining), hit.zone, hit.actor, retention);
        if (this.vfx) {
          this.vfx.spawnTracer(ox, oy, oz, hit.x, hit.y, hit.z, shooter.isPlayer ? 0xffdf80 : 0xffaa60);
          this.vfx.spawnImpact(hit.x, hit.y, hit.z, hit.nx, hit.ny, hit.nz, SURFACE.FLESH);
        }
        if (onHitActor) onHitActor(hit.actor, dmg, hit.zone, hit, shooter, weapon);
        hitDone = true;
        break;
      }

      // World / terrain hit VFX
      if (this.vfx) {
        this.vfx.spawnTracer(ox, oy, oz, hit.x, hit.y, hit.z, shooter.isPlayer ? 0xffdf80 : 0xffbb66);
        this.vfx.spawnImpact(hit.x, hit.y, hit.z, hit.nx, hit.ny, hit.nz, hit.surface);
      }

      // Check thin-material penetration (wood, glass, sheet metal)
      const penSpec = SURFACE_PENETRATION[hit.surface];
      if (hit.penetrable && penSpec && penSpec.canPenetrate && penLeft >= penSpec.cost) {
        penLeft -= penSpec.cost;
        retention *= penSpec.retention;
        ignoreColliderId = hit.collider ? hit.collider.id : -1;
        curOx = hit.x + dx * 0.05;
        curOy = hit.y + dy * 0.05;
        curOz = hit.z + dz * 0.05;
        remaining -= hit.dist + 0.05;
        continue;
      }

      hitDone = true;
      break;
    }

    // Phase 2: Beyond 100m, hand off seamlessly to physical ballistic projectile with gravity & drag
    if (!hitDone) {
      const startX = ox + dx * this.hitscanRange;
      const startY = oy + dy * this.hitscanRange;
      const startZ = oz + dz * this.hitscanRange;
      this.projectiles.push({
        shooter, weapon, stats,
        x: startX, y: startY, z: startZ,
        vx: dx * muzzleVel, vy: dy * muzzleVel, vz: dz * muzzleVel,
        dist: this.hitscanRange, maxDist: weapon.category === 'SNIPER' ? 950 : 480,
        gravity: -9.81, drag: weapon.drag ?? 0.00045,
        retention, penLeft,
        isRocket: false,
        onHitActor, onExplosion,
      });
      if (this.vfx) {
        this.vfx.spawnTracer(ox, oy, oz, startX, startY, startZ, 0xffe296);
      }
    }
  }

  /**
   * Advances simulated ballistic projectiles & rockets at fixed 60 Hz.
   */
  update(dt, listenerPos) {
    for (let i = this.projectiles.length - 1; i >= 0; i--) {
      const p = this.projectiles[i];
      const speed = Math.hypot(p.vx, p.vy, p.vz);
      const dragForce = speed * speed * p.drag;
      if (speed > 1e-3) {
        const decel = Math.min(speed * 0.5, dragForce * dt);
        const factor = (speed - decel) / speed;
        p.vx *= factor;
        p.vy *= factor;
        p.vz *= factor;
      }
      p.vy += p.gravity * dt;

      const stepX = p.vx * dt;
      const stepY = p.vy * dt;
      const stepZ = p.vz * dt;
      const stepLen = Math.hypot(stepX, stepY, stepZ);
      if (stepLen < 1e-4) continue;

      const dx = stepX / stepLen, dy = stepY / stepLen, dz = stepZ / stepLen;

      // Bullet whizz / supersonic crack near player camera
      if (listenerPos && !p.whizzed && !p.shooter.isPlayer) {
        const toLx = listenerPos.x - p.x;
        const toLy = listenerPos.y - p.y;
        const toLz = listenerPos.z - p.z;
        const proj = toLx * dx + toLy * dy + toLz * dz;
        if (proj > 0 && proj < stepLen + 3) {
          const perp = Math.hypot(toLx - dx * proj, toLy - dy * proj, toLz - dz * proj);
          if (perp < 4.5 && this.audio) {
            this.audio.playBulletCrack(perp);
            p.whizzed = true;
          }
        }
      }

      const hit = this.physics.raycast(p.x, p.y, p.z, dx, dy, dz, stepLen, {
        ignoreActorId: p.shooter.id,
        includeActors: true,
        includeTerrain: true,
      });

      if (p.isRocket && this.vfx) {
        this.vfx.spawnSmokePuff(p.x, p.y, p.z, 0.55, 0.45, 0xcbd5e1);
      }

      if (hit) {
        if (p.isRocket) {
          if (p.onExplosion) p.onExplosion(hit.x, hit.y, hit.z, p.weapon.splashRadius || 9, p.weapon.damage, p.shooter, p.weapon);
        } else if (hit.kind === 'actor') {
          const dmg = this.computeDamage(p.weapon, p.dist + hit.dist, hit.zone, hit.actor, p.retention);
          if (this.vfx) this.vfx.spawnImpact(hit.x, hit.y, hit.z, hit.nx, hit.ny, hit.nz, SURFACE.FLESH);
          if (p.onHitActor) p.onHitActor(hit.actor, dmg, hit.zone, hit, p.shooter, p.weapon);
        } else if (this.vfx) {
          this.vfx.spawnImpact(hit.x, hit.y, hit.z, hit.nx, hit.ny, hit.nz, hit.surface);
        }
        this.projectiles.splice(i, 1);
        continue;
      }

      p.x += stepX;
      p.y += stepY;
      p.z += stepZ;
      p.dist += stepLen;
      if (p.dist >= p.maxDist || p.y < -30) {
        this.projectiles.splice(i, 1);
      }
    }
  }
}
