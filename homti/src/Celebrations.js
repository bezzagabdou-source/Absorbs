import { CELEBRATIONS, FIELD } from './config.js';
import { clamp, distance2D } from './utils.js';

/** Goal slow-motion context, player reactions and selectable celebration state. */
export class CelebrationSystem {
  constructor() {
    this.active = false;
    this.elapsed = 0;
    this.selectionTime = 5;
    this.scorer = null;
    this.payload = null;
    this.selected = 'spin';
  }

  start(payload, match, unlocked = CELEBRATIONS.map((item) => item.id)) {
    this.active = true;
    this.elapsed = 0;
    this.selectionTime = 5;
    this.payload = payload;
    this.scorer = payload.scorer && !payload.ownGoal ? payload.scorer : match.players.find((p) => p.team === payload.scoringTeam && p.role === 'FWD');
    const available = CELEBRATIONS.filter((item) => unlocked.includes(item.id));
    this.selected = available[0]?.id || 'spin';
    this.anchor = this.scorer ? { x: this.scorer.position.x, z: this.scorer.position.z } : null;
    if (this.scorer) {
      this.scorer.action = { type: 'celebration', celebration: this.selected, time: 0, duration: 4.8 };
      this.scorer.velocity.set(0, 0, 0);
    }
    // Conceding players react differently from the scoring team.
    for (const player of match.players) {
      if (player === this.scorer) continue;
      player.action = null;
      player.aiState = player.team === payload.scoringTeam ? 'SUPPORT' : 'DEJECTED';
      if (player.team !== payload.scoringTeam && player.role !== 'GK') {
        player.aiState = 'DEJECTED';
        player.facing = Math.atan2(this.scorer?.position.x - player.position.x || 0, this.scorer?.position.z - player.position.z || 1);
      }
    }
  }

  select(id, match, unlocked) {
    if (!this.active || this.selectionTime <= 0 || !unlocked.includes(id) || !CELEBRATIONS.some((item) => item.id === id)) return false;
    this.selected = id;
    this.anchor = this.scorer ? { x: this.scorer.position.x, z: this.scorer.position.z } : null;
    if (this.scorer) this.scorer.action = { type: 'celebration', celebration: id, time: 0, duration: Math.max(1.2, 4.8 - this.elapsed) };
    return true;
  }

  update(dt, match) {
    if (!this.active) return null;
    this.elapsed += dt;
    this.selectionTime = Math.max(0, 5 - this.elapsed);
    if (this.scorer?.action?.type === 'celebration') {
      this.scorer.action.time += dt;
      if (this.scorer.action.time >= this.scorer.action.duration) this.scorer.action = null;
    }
    if (this.scorer && this.anchor) {
      const scorer = this.scorer;
      if (this.selected === 'corner' || this.selected === 'crowd') {
        const targetX = this.selected === 'corner'
          ? (this.anchor.x >= 0 ? 1 : -1) * (FIELD.halfWidth - 0.75)
          : (this.anchor.x >= 0 ? 1 : -1) * (FIELD.halfWidth - 0.9);
        const targetZ = this.selected === 'corner'
          ? (this.anchor.z >= 0 ? 1 : -1) * (FIELD.halfLength - 0.75)
          : this.anchor.z;
        const dx = targetX - scorer.position.x, dz = targetZ - scorer.position.z;
        const distance = Math.hypot(dx, dz);
        if (distance > 0.08) {
          const step = Math.min(distance, dt * 4.1);
          scorer.position.x += dx / distance * step;
          scorer.position.z += dz / distance * step;
          scorer.facing = Math.atan2(dx, dz);
        }
      } else if (this.selected === 'windmill') {
        const phase = this.elapsed * 2.4;
        scorer.position.x = this.anchor.x + Math.sin(phase) * 0.65;
        scorer.position.z = this.anchor.z + (1 - Math.cos(phase)) * 0.35;
        scorer.facing = Math.atan2(Math.cos(phase), Math.sin(phase) * 0.35);
      }
    }
    // Team-mates converge for a light-weight group hug/dance; no rigid-body hug solver.
    for (const player of match.players) {
      if (player.team !== this.payload.scoringTeam || player === this.scorer || player.role === 'GK') continue;
      if (this.elapsed > 0.8 && this.scorer && distance2D(player.position, this.scorer.position) > 1.25) {
        player.desired.copy(this.scorer.position).sub(player.position).setY(0).normalize().multiplyScalar(3.2);
        player.position.addScaledVector(player.desired, dt);
        player.facing = Math.atan2(player.desired.x, player.desired.z);
      }
      if (this.selected === 'dance' && distance2D(player.position, this.scorer?.position || player.position) < 2.4) {
        player.action = { type: 'celebration', celebration: 'dance', time: this.elapsed, duration: 4.8 };
      }
    }
    if (this.elapsed >= 6.4) {
      this.active = false;
      const conceding = 1 - this.payload.scoringTeam;
      match.restartAfterGoal(conceding);
      return { type: 'ended', conceding };
    }
    return { type: 'active', elapsed: this.elapsed, remaining: clamp(6.4 - this.elapsed, 0, 6.4), selected: this.selected };
  }
}
