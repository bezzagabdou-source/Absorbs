import { clamp, damp } from './utils.js';

/**
 * Lightweight active-ragdoll approximation for phones.
 * It preserves balance, knockdown direction and gradual recovery. It is NOT a
 * per-bone rigid-body solver; that remains a production milestone (see README).
 */
export class RagdollSystem {
  update(player, dt) {
    if (player.fall <= 0) {
      player.balance = damp(player.balance ?? 1, 1, 5, dt);
      player.fallDirection = damp(player.fallDirection ?? 0, 0, 7, dt);
      return;
    }
    player.fall = Math.max(0, player.fall - dt);
    player.balance = 0;
    player.desired.multiplyScalar(0.08);
    player.velocity.multiplyScalar(Math.max(0, 1 - 4.5 * dt));
    if (player.fall === 0) {
      player.recovering = 0.42;
      player.action = null;
    }
  }

  knock(player, force = 1, direction = 0, duration = null) {
    if (!player) return;
    const scaled = clamp(force, 0.25, 2.5);
    player.fall = duration ?? clamp(0.48 + scaled * 0.42, 0.55, 1.55);
    player.fallDuration = player.fall;
    player.fallDirection = direction;
    player.balance = 0;
    player.charge = null;
    player.action = null;
  }

  /** Normalized 0..1 pose used by PlayerView; recovery smoothly stands up. */
  pose(player) {
    if (player.recovering > 0) {
      const amount = clamp(player.recovering / 0.42, 0, 1);
      return { tilt: amount * 0.7 * (player.fallDirection || 1), lift: 0, fallen: true };
    }
    if (player.fall <= 0) return { tilt: 0, lift: 0, fallen: false };
    const elapsed = player.fallDuration - player.fall;
    const fallIn = clamp(elapsed / 0.22, 0, 1);
    const standUp = clamp(player.fall / 0.32, 0, 1);
    const amount = Math.min(fallIn, standUp);
    return {
      tilt: amount * 1.34 * (player.fallDirection >= 0 ? 1 : -1),
      lift: -amount * 0.48,
      fallen: true,
    };
  }
}
