import * as THREE from 'three';
import { FIELD, GOALKEEPER } from './config.js';
import { clamp, damp, dampAngle } from './utils.js';

const _target = new THREE.Vector3();
const _forward = new THREE.Vector3();
const _right = new THREE.Vector3();
const _center = new THREE.Vector3();
const _saveDirection = new THREE.Vector3();
const _contactNormal = new THREE.Vector3();

// Closest points between the swept ball segment and one shoulder->glove segment.
// Returns the contact time on the ball segment for synchronized save response.
function segmentContact(previous, current, shoulder, glove, radius) {
  const d1 = current.clone().sub(previous);
  const d2 = glove.clone().sub(shoulder);
  const r = previous.clone().sub(shoulder);
  const a = d1.dot(d1), e = d2.dot(d2), f = d2.dot(r);
  const epsilon = 0.0000001;
  let s = 0, t = 0;
  if (a <= epsilon && e <= epsilon) {
    s = 0; t = 0;
  } else if (a <= epsilon) {
    s = 0; t = clamp(f / e, 0, 1);
  } else {
    const c = d1.dot(r);
    if (e <= epsilon) {
      t = 0; s = clamp(-c / a, 0, 1);
    } else {
      const b = d1.dot(d2);
      const denominator = a * e - b * b;
      s = Math.abs(denominator) > epsilon ? clamp((b * f - c * e) / denominator, 0, 1) : 0;
      t = (b * s + f) / e;
      if (t < 0) { t = 0; s = clamp(-c / a, 0, 1); }
      else if (t > 1) { t = 1; s = clamp((b - c) / a, 0, 1); }
    }
  }
  const ballPoint = previous.clone().addScaledVector(d1, s);
  const armPoint = shoulder.clone().addScaledVector(d2, t);
  const delta = ballPoint.clone().sub(armPoint);
  const distance = delta.length();
  if (distance > radius) return null;
  return { ballT: s, armT: t, ballPoint, armPoint, distance, normal: delta.normalize() };
}

/** Reaction-delayed prediction, anatomical reach, dives, catches and parries. */
export class GoalkeeperSystem {
  constructor(random = Math.random) {
    this.random = random;
    this.lastReach = null;
  }

  update(player, match, dt) {
    const ball = match.ball;
    const ownGoalZ = player.team === 0 ? -FIELD.halfLength : FIELD.halfLength;
    const inward = player.team === 0 ? 1 : -1;
    const state = player.keeperState ||= {
      decision: 0, distribute: 0, lastSave: -10, reactionRemaining: 0, threatActive: false,
    };
    state.decision = Math.max(0, (state.decision || 0) - dt);
    state.distribute = Math.max(0, (state.distribute || 0) - dt);
    state.lastSave ??= -10;
    state.reactionRemaining ??= 0;
    state.threatActive ??= false;

    const intersection = ball.predictGoal(ownGoalZ, 2.2);
    const approaching = Boolean(intersection && intersection.time > 0 && ball.velocity.z * ownGoalZ > 0.2);
    if (approaching && !state.threatActive) {
      state.threatActive = true;
      state.threatId = (state.threatId || 0) + 1;
      state.saveThreatId = null;
      state.perceived = null;
      state.reactionRemaining = GOALKEEPER.reactionMax
        - (GOALKEEPER.reactionMax - GOALKEEPER.reactionMin) * clamp(player.skill, 0, 1);
      state.threatSpeed = ball.velocity.length();
      match.emit({ type: 'keeperRead', player, reaction: state.reactionRemaining });
    } else if (!approaching) {
      state.threatActive = false;
      state.perceived = null;
      state.reactionRemaining = 0;
    }

    if (approaching) {
      state.reactionRemaining = Math.max(0, state.reactionRemaining - dt);
      if (state.reactionRemaining <= 0 && !state.perceived) {
        const speed = ball.velocity.length();
        const errorMagnitude = Math.min(
          GOALKEEPER.maxPredictionError,
          GOALKEEPER.reactionError * (1 - player.skill) + GOALKEEPER.speedError * speed,
        );
        state.perceived = {
          x: intersection.position.x + (this.random() - 0.5) * 2 * errorMagnitude,
          y: intersection.position.y + (this.random() - 0.5) * errorMagnitude,
          error: errorMagnitude,
        };
      }
    }

    const perceived = state.perceived;
    const predictedX = perceived?.x ?? ball.position.x * 0.72;
    const predictedY = perceived?.y ?? ball.position.y;
    const halfGoal = FIELD.goalWidth / 2;
    const targetX = clamp(predictedX, -halfGoal + 0.20, halfGoal - 0.20);
    const widthAngle = clamp(Math.abs(ball.position.x) / (halfGoal + 2.5), 0, 1);
    const distanceFromGoal = Math.abs(ball.position.z - ownGoalZ);
    const angleClose = (1.15 * (1 - widthAngle) + 0.35 * widthAngle)
      * clamp(1 - distanceFromGoal / 28, 0, 1);
    const baseZ = ownGoalZ + inward * (0.38 + angleClose);
    const lowBall = Math.min(predictedY, ball.position.y) < 0.55;
    const crouchTarget = player.action?.type === 'dive' ? 0 : lowBall ? GOALKEEPER.lowReadyCrouch : GOALKEEPER.readyCrouch;
    player.readyCrouch = damp(player.readyCrouch || 0, crouchTarget, 9, dt);
    player.keeperStance = player.action?.type === 'dive' ? 'DIVE' : lowBall ? 'LOW_READY' : 'READY';

    const diveAction = player.action?.type === 'dive' ? player.action : null;
    if (diveAction) {
      diveAction.time += dt;
      const progress = clamp(diveAction.time / diveAction.duration, 0, 1);
      const wave = Math.sin(progress * Math.PI);
      player.diveHeight = wave * (diveAction.high ? 0.92 : 0.48);
      const lateral = diveAction.targetX - player.position.x;
      const speed = GOALKEEPER.diveSpeed * (1 - progress * 0.68);
      player.desired.set(Math.abs(lateral) < 0.06 ? 0 : clamp(lateral * 9, -speed, speed), 0, 0);
      diveAction.bodyRoll = diveAction.direction * wave * 1.12;
      if (diveAction.time >= diveAction.duration) {
        player.action = null;
        player.diveHeight = 0;
        player.recovering = Math.max(player.recovering, GOALKEEPER.diveRecovery + (diveAction.high ? 0.16 : 0));
        player.balance = clamp((player.balance ?? 1) - 0.20 - (diveAction.impact || 0) * 0.025, 0.35, 1);
        state.decision = Math.max(state.decision, player.recovering);
        match.emit({ type: 'keeperRecovery', player, balance: player.balance, duration: player.recovering });
      }
    } else {
      player.diveHeight = 0;
      player.desired.copy(_target.set(targetX, 0, baseZ)).sub(player.position);
      player.desired.y = 0;
      const distance = player.desired.length();
      const shuffle = GOALKEEPER.shuffleSpeed * (0.82 + player.skill * 0.18);
      if (distance > 0.06) player.desired.multiplyScalar(Math.min(shuffle, distance * 4.4) / distance);
      else player.desired.set(0, 0, 0);
      const faceAngle = Math.atan2(ball.position.x - player.position.x, ball.position.z - player.position.z);
      player.facing = dampAngle(player.facing, faceAngle, 8, dt);

      const timeToGoal = intersection?.time ?? Infinity;
      const predictedInside = approaching && Math.abs(predictedX) < halfGoal + 0.65
        && predictedY < FIELD.goalHeight + 0.35 && predictedY > -0.1;
      const lateral = Math.abs((perceived?.x ?? predictedX) - player.position.x);
      const centralHigh = lateral < 0.38 && predictedY > 1.35;
      if (approaching && state.reactionRemaining <= 0 && perceived && timeToGoal < 0.84
        && timeToGoal > 0 && predictedInside && state.decision <= 0 && (lateral > 0.34 || centralHigh)) {
        const direction = Math.sign((perceived?.x ?? predictedX) - player.position.x) || (this.random() > 0.5 ? 1 : -1);
        const high = predictedY > 1.18;
        const reflex = timeToGoal < 0.30;
        const diveX = clamp(perceived.x, -halfGoal - 0.25, halfGoal + 0.25);
        const duration = clamp(0.38 + lateral * 0.075 + (high ? 0.08 : 0), 0.40, 0.74);
        player.action = {
          type: 'dive', time: 0, duration, direction, targetX: diveX, targetY: predictedY,
          high, reflex, contacted: false, impact: 0, bodyRoll: 0,
          diveKind: `${reflex ? 'reflex-' : ''}${high ? 'high' : 'low'}-${centralHigh ? 'center' : direction < 0 ? 'left' : 'right'}`,
        };
        state.decision = duration + GOALKEEPER.diveRecovery;
        match.emit({ type: 'keeperDive', player, direction, kind: player.action.diveKind, predicted: intersection.position.clone() });
      }
    }

    this._trySave(player, match);
    if (state.distribute <= 0 && match.ballOwner === player && player.recovering <= 0) {
      const mate = match.shooting.bestPass(player, match);
      if (mate) {
        match.shooting.start(player, 'clearance', { target: mate.position, power: 0.72 });
        state.distribute = 1.4;
      }
    }
    return player.desired;
  }

  _armSegments(player, ball) {
    const scale = player.height / 1.75;
    const action = player.action?.type === 'dive' ? player.action : null;
    const progress = action ? clamp(action.time / action.duration, 0, 1) : 0;
    const roll = action?.bodyRoll || 0;
    _forward.set(Math.sin(player.facing), 0, Math.cos(player.facing));
    const flatRightX = Math.cos(player.facing), flatRightZ = -Math.sin(player.facing);
    _right.set(flatRightX * Math.cos(roll), Math.sin(roll), flatRightZ * Math.cos(roll)).normalize();
    const crouch = player.readyCrouch || 0;
    _center.copy(player.position);
    _center.y += 1.30 * scale - crouch + (player.diveHeight || 0);
    if (action) _center.addScaledVector(_forward.set(flatRightX, 0, flatRightZ), -Math.sin(roll) * 0.82);
    _forward.set(Math.sin(player.facing), 0, Math.cos(player.facing));
    const armLength = GOALKEEPER.armLength * scale;
    const segments = [];
    for (const side of [-1, 1]) {
      const shoulder = _center.clone().addScaledVector(_right, side * GOALKEEPER.shoulderWidth * 0.5 * scale);
      let glove;
      if (action) {
        const direction = action.direction || (side >= 0 ? 1 : -1);
        const high = action.high ? 0.72 : 0.10;
        const reachDirection = new THREE.Vector3(
          flatRightX * direction * 0.88 + Math.sin(player.facing) * 0.22,
          high + Math.sin(roll) * 0.35,
          flatRightZ * direction * 0.88 + Math.cos(player.facing) * 0.22,
        ).normalize();
        const extension = armLength * (0.80 + 0.20 * Math.sin(progress * Math.PI));
        glove = shoulder.clone().addScaledVector(reachDirection, extension);
      } else {
        // Both gloves track the real ball height within anatomical arm limits.
        const gloveForward = ball.position.y < 0.55 ? GOALKEEPER.lowGloveForward : GOALKEEPER.readyGloveForward;
        const gloveWidth = GOALKEEPER.readyGloveWidth + clamp(
          Math.abs(ball.position.x - player.position.x) * GOALKEEPER.gloveWidthBallFactor,
          0,
          GOALKEEPER.gloveWidthExtraMax,
        );
        const target = player.position.clone()
          .addScaledVector(_right, side * gloveWidth * scale)
          .addScaledVector(_forward, gloveForward * scale);
        target.y = player.position.y + clamp(ball.position.y + 0.10, 0.24, 1.78) * scale;
        const direction = target.sub(shoulder);
        if (direction.lengthSq() < 0.00001) direction.copy(_forward);
        direction.normalize();
        glove = shoulder.clone().addScaledVector(direction, armLength);
      }
      segments.push({ side, shoulder, glove });
    }
    return segments;
  }

  _trySave(player, match) {
    const ball = match.ball;
    const state = player.keeperState;
    if (match.ballOwner === player || player.action?.type === 'clearance' || player.recovering > 0) return null;
    if (match.time - (state?.lastSave ?? -10) < 0.45) return null;
    const ownGoalZ = player.team === 0 ? -FIELD.halfLength : FIELD.halfLength;
    const outward = player.team === 0 ? 1 : -1;
    // Only an incoming threat is a save; never re-save an outgoing parry.
    if (ball.velocity.z * ownGoalZ <= 0.15 || ball.velocity.length() < 1.5) return null;
    if (ball.position.y > FIELD.goalHeight + 0.55) return null;

    const speed = ball.velocity.length();
    const segments = this._armSegments(player, ball);
    let best = null;
    for (const segment of segments) {
      const contact = segmentContact(
        ball.previousPosition, ball.position, segment.shoulder, segment.glove,
        ball.radius + GOALKEEPER.gloveRadius + 0.025,
      );
      if (contact && (!best || contact.distance < best.contact.distance)) best = { ...segment, contact };
    }
    this.lastReach = segments.map((segment) => ({
      side: segment.side,
      shoulder: segment.shoulder.toArray(),
      glove: segment.glove.toArray(),
      armLength: segment.shoulder.distanceTo(segment.glove),
    }));
    if (!best) return null;
    // Latch the complete incoming threat, not just a short time window. A
    // parry or a failed roll can never be rerolled on subsequent 120 Hz frames.
    const threatId = state?.threatId ?? 0;
    if (state && state.saveThreatId === threatId) return null;

    const diving = player.action?.type === 'dive';
    const reacting = (state?.reactionRemaining || 0) > 0;
    const contactQuality = clamp(1 - best.contact.distance / (ball.radius + GOALKEEPER.gloveRadius + 0.025), 0, 1);
    let saveChance = clamp(0.98 - speed * 0.022 + player.skill * 0.18 - (diving ? 0.06 : 0) + contactQuality * 0.08, 0.30, 0.97);
    if (reacting) saveChance *= 0.55;
    // One roll per contact threat, including a failed attempt, prevents 120 Hz rerolls.
    if (state) { state.lastSave = match.time; state.saveThreatId = threatId; }
    if (this.random() > saveChance) {
      match.emit({ type: 'keeperMiss', player, strength: speed, contact: best.contact.ballPoint.clone() });
      return null;
    }

    const direct = Math.abs(ball.velocity.x) < GOALKEEPER.catchDirectSpeed
      && Math.abs(ball.spin.y) < GOALKEEPER.catchSpin
      && best.contact.ballPoint.y > 0.30 && best.contact.ballPoint.y < 1.65;
    const catchChance = speed < GOALKEEPER.catchSpeed && direct
      ? GOALKEEPER.catchBaseChance + player.skill * GOALKEEPER.catchSkillChance
      : speed < 3.8 ? 0.20 : 0;
    const caught = this.random() < catchChance;
    const contactPosition = best.contact.ballPoint.clone();
    ball.position.copy(contactPosition);
    if (diving) player.action.impact = Math.max(player.action.impact || 0, speed);

    if (caught) {
      ball.velocity.set(0, 0, 0);
      ball.spin.set(0, 0, 0);
      match.ballOwner = player;
      match.possessionTeam = player.team;
      if (state) state.distribute = 0.65;
    } else {
      _contactNormal.copy(best.contact.normal);
      if (!Number.isFinite(_contactNormal.x) || _contactNormal.lengthSq() < 0.1) _contactNormal.set(0, 0.25, outward);
      // Reflect around the actual glove/contact normal, then bias to a safe outlet.
      const toward = ball.velocity.dot(_contactNormal);
      if (toward < 0) ball.velocity.addScaledVector(_contactNormal, -(1 + GOALKEEPER.parryStrength) * toward);
      const reflectedSpeed = ball.velocity.length();
      _saveDirection.set(
        ball.velocity.x * 0.65 + _contactNormal.x * 0.20 + (this.random() - 0.5) * 0.32,
        0,
        outward * Math.max(0.72, Math.abs(ball.velocity.z) * 0.45),
      ).normalize();
      const parrySpeed = clamp(
        GOALKEEPER.parryBaseSpeed * 0.35 + reflectedSpeed * (0.55 + player.skill * 0.15),
        2.8,
        GOALKEEPER.parryMaxSpeed,
      );
      ball.kick({
        direction: _saveDirection,
        speed: parrySpeed,
        loft: GOALKEEPER.parryLift + this.random() * 1.4 + (diving ? 0.4 : 0),
        curve: clamp(ball.spin.y * 0.018, -0.35, 0.35),
        player,
        team: player.team,
      });
      match.ballOwner = null;
      match.possessionTeam = null;
    }
    match.stats[player.team].saves += 1;
    const event = {
      type: 'save', player, caught, strength: speed, position: contactPosition,
      contactTime: best.contact.ballT, arm: best.side, diveKind: player.action?.diveKind || 'ready',
      reboundSpeed: caught ? 0 : ball.velocity.length(), anatomicalReach: this.lastReach,
    };
    match.emit(event);
    return event;
  }
}
