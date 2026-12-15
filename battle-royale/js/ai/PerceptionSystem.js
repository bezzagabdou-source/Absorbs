import { wrapAngle } from '../core/MathUtils.js';

/**
 * Human-like AI perception: no wallhacks, no 360-degree vision!
 * - Vision cone with distance, time-of-day light modifier, smoke occlusion, and raycast LOS
 * - Hearing system reacting to nearby gunshots, explosions, and sprinting footsteps
 * - Decaying last-known-enemy-position memory
 */
export class PerceptionSystem {
  constructor(physics, vfx) {
    this.physics = physics;
    this.vfx = vfx;
  }

  canSee(observer, target, maxRange, lightMult = 1.0) {
    if (!target || !target.alive || target.id === observer.id) return false;
    if (observer.squadId !== null && observer.squadId === target.squadId) return false;

    const dx = target.x - observer.x;
    const dz = target.z - observer.z;
    const dist = Math.hypot(dx, dz);
    const effectiveRange = maxRange * lightMult * (target.stance === 'prone' ? 0.62 : target.stance === 'crouch' ? 0.82 : 1.0);
    if (dist > effectiveRange) return false;

    // 115-degree forward vision cone (wider if very close < 6m peripheral awareness)
    if (dist > 6.5) {
      const angToTarget = Math.atan2(-dx, -dz);
      const diff = Math.abs(wrapAngle(angToTarget - observer.yaw));
      if (diff > 1.08) return false; // ~62 deg half-angle
    }

    // Smoke grenade blocks visual detection
    if (this.vfx && this.vfx.isBlockedBySmoke(observer.x, observer.z, target.x, target.z)) return false;

    // World raycast line-of-sight
    return this.physics.hasLineOfSight(
      observer.x, observer.y + 1.5, observer.z,
      target.x, target.y + (target.stanceHeight ? target.stanceHeight * 0.72 : 1.25), target.z
    );
  }

  /**
   * Registers an audible event (gunshot / explosion) so nearby bots turn & investigate realistically.
   */
  propagateSound(bots, x, y, z, range, sourceActor) {
    for (let i = 0; i < bots.length; i++) {
      const b = bots[i];
      if (!b.alive) continue;
      if (sourceActor && (sourceActor.id === b.id || (b.squadId !== null && b.squadId === sourceActor.squadId))) continue;
      const d = Math.hypot(b.x - x, b.z - z);
      const effRange = range * b.diff.hearingMult;
      if (d <= effRange) {
        if (!b.target && (!b.heardPos || d < b.heardDist)) {
          b.heardPos = { x, y, z };
          b.heardTimer = 7.5;
          b.heardDist = d;
        }
      }
    }
  }
}
