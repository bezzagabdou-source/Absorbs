import * as THREE from 'three';
import { FIELD } from './config.js';
import { clamp } from './utils.js';

const _target = new THREE.Vector3();
const _saveDirection = new THREE.Vector3();

/** Goalkeeper positioning, trajectory prediction, dives, saves and distribution. */
export class GoalkeeperSystem {
  constructor(random = Math.random) {
    this.random = random;
  }

  update(player, match, dt) {
    const ball = match.ball;
    const ownGoalZ = player.team === 0 ? -FIELD.halfLength : FIELD.halfLength;
    const inward = player.team === 0 ? 1 : -1;
    const state = player.keeperState ||= { decision: 0, distribute: 0, lastSave: -10 };
    state.decision -= dt;
    state.distribute = Math.max(0, state.distribute - dt);

    const approaching = ball.velocity.z * ownGoalZ > 0.4;
    const timeToGoal = approaching && Math.abs(ball.velocity.z) > 0.2
      ? (ownGoalZ - ball.position.z) / ball.velocity.z
      : Infinity;
    const predicted = Number.isFinite(timeToGoal) && timeToGoal > 0 && timeToGoal < 2.2
      ? ball.predict(timeToGoal)
      : ball.position;

    let targetX = clamp((Number.isFinite(timeToGoal) ? predicted.x : ball.position.x * 0.72), -FIELD.goalWidth / 2 + 0.25, FIELD.goalWidth / 2 - 0.25);
    const baseZ = ownGoalZ + inward * (0.65 + clamp((FIELD.halfLength - Math.abs(ball.position.z)) / FIELD.halfLength, 0, 1) * 0.55);
    _target.set(targetX, 0, baseZ);

    const diveAction = player.action?.type === 'dive' ? player.action : null;
    if (diveAction) {
      diveAction.time += dt;
      const progress = clamp(diveAction.time / diveAction.duration, 0, 1);
      player.diveHeight = Math.sin(progress * Math.PI) * 0.72;
      const lateral = diveAction.targetX - player.position.x;
      player.desired.set(Math.abs(lateral) < 0.1 ? 0 : clamp(lateral * 9, -7.8, 7.8), 0, 0);
      if (diveAction.time >= diveAction.duration) {
        player.action = null;
        player.diveHeight = 0;
      }
    } else {
      player.diveHeight = 0;
      player.desired.copy(_target).sub(player.position);
      player.desired.y = 0;
      const distance = player.desired.length();
      if (distance > 0.08) player.desired.multiplyScalar(Math.min(5.4, distance * 4.2) / distance);
      else player.desired.set(0, 0, 0);

      const predictedInside = Math.abs(predicted.x) < FIELD.goalWidth / 2 + 0.8 && predicted.y < FIELD.goalHeight + 0.45;
      if (approaching && timeToGoal > 0 && timeToGoal < 0.72 && predictedInside && Math.abs(ball.position.z) > FIELD.halfLength - 15 && state.decision <= 0) {
        const diveX = clamp(predicted.x, -FIELD.goalWidth / 2 - 0.35, FIELD.goalWidth / 2 + 0.35);
        const direction = Math.sign(diveX - player.position.x) || (this.random() > 0.5 ? 1 : -1);
        // Dive only when lateral coverage is actually needed. A bounded target
        // prevents the old constant-velocity dive overshooting the goalmouth.
        const reactionError = (1 - player.skill) * 0.4;
        const lateral = Math.abs(diveX - player.position.x);
        if (lateral > 0.42 + reactionError && this.random() < 0.62 + player.skill * 0.3) {
          player.action = {
            type: 'dive', time: 0, duration: clamp(0.42 + lateral * 0.1, 0.48, 0.82),
            direction, targetX: diveX, contacted: false,
          };
          state.decision = 0.8;
          match.emit({ type: 'keeperDive', player, direction });
        }
      }
    }

    this._trySave(player, match);
    if (state.distribute <= 0 && match.ballOwner === player) {
      const mate = match.shooting.bestPass(player, match);
      if (mate) {
        match.shooting.start(player, 'clearance', { target: mate.position, power: 0.72 });
        state.distribute = 1.4;
      }
    }
    return player.desired;
  }

  _trySave(player, match) {
    const ball = match.ball;
    if (match.ballOwner === player || player.action?.type === 'clearance') return;
    if (match.time - (player.keeperState?.lastSave ?? -10) < 0.45) return;
    const handHeight = clamp(ball.position.y + 0.45, 0.55, 1.35);
    const hands = new THREE.Vector3(player.position.x, player.position.y + handHeight + (player.diveHeight || 0), player.position.z);
    const diving = player.action?.type === 'dive';
    const reach = diving ? 1.12 : 0.68 + player.skill * 0.22;
    if (hands.distanceTo(ball.position) > reach || ball.position.y > FIELD.goalHeight + 0.35) return;
    const ownGoalZ = player.team === 0 ? -FIELD.halfLength : FIELD.halfLength;
    // Only an incoming threat is a save. In particular, never repeatedly
    // "save" a parry that is already leaving the keeper's hands.
    if (ball.velocity.z * ownGoalZ <= 0.15 || ball.velocity.length() < 1.5) return;

    const speed = ball.velocity.length();
    const saveChance = clamp(0.98 - speed * 0.022 + player.skill * 0.18 - (diving ? 0.08 : 0), 0.38, 0.96);
    // Roll once per threat, not once per 120 Hz frame. A failed attempt gets
    // the same short cooldown so the ball can legitimately beat the keeper.
    player.keeperState.lastSave = match.time;
    if (this.random() > saveChance) return;
    _saveDirection.set((this.random() - 0.5) * 0.9, 0, player.team === 0 ? 1 : -1).normalize();
    const caught = speed < 6.8 && this.random() < 0.22 + player.skill * 0.3;
    if (caught) {
      ball.velocity.set(0, 0, 0);
      ball.spin.set(0, 0, 0);
      match.ballOwner = player;
      match.possessionTeam = player.team;
      player.keeperState.distribute = 0.65;
    } else {
      ball.kick({ direction: _saveDirection, speed: Math.max(4, speed * 0.38), loft: 2.1 + this.random() * 2.2, curve: (this.random() - 0.5) * 0.4, player, team: player.team });
      match.ballOwner = null;
    }
    match.stats[player.team].saves += 1;
    match.emit({ type: 'save', player, caught, strength: speed, position: ball.position.clone() });
  }
}
