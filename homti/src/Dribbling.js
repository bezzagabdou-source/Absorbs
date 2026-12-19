import * as THREE from 'three';
import { DRIBBLING } from './config.js';
import { clamp, distance2D } from './utils.js';

const _forward = new THREE.Vector3();
const _right = new THREE.Vector3();
const _target = new THREE.Vector3();
const _acceleration = new THREE.Vector3();
const _offset = new THREE.Vector3();

/**
 * Deterministic close control. The spring is a force, never a parent/attachment;
 * impulses are emitted only by the same gait-contact clock used by the view.
 */
export class DribblingSystem {
  // Kept as an ignored legacy argument so old integrations do not break.
  constructor(_legacyRandom = null) {}

  pressureOn(player, match) {
    let pressure = 0;
    for (const opponent of match.players) {
      if (opponent.team === player.team) continue;
      const distance = distance2D(player.position, opponent.position);
      if (distance < 2.4) pressure += 1 - distance / 2.4;
    }
    return clamp(pressure, 0, 1.5);
  }

  /** Advance deterministic animation contact events once per authoritative step. */
  beginStep(match, dt) {
    for (const player of match.players) {
      player.animationContact = false;
      player.contactPulse = Math.max(0, (player.contactPulse || 0) - dt * 8);
      player.contactCooldown = Math.max(0, (player.contactCooldown ?? (player.id * 0.017)) - dt);
      const speed = Math.hypot(player.velocity.x, player.velocity.z);
      const rate = (1.25 + speed * 0.52) * (0.88 + clamp(player.skill, 0, 1) * 0.24);
      player.gaitPhase = ((player.gaitPhase ?? (player.id * 0.137)) + dt * rate) % 1;
      const wrapped = (player.gaitPhase ?? 0) < dt * rate;
      if (!wrapped || player.contactCooldown > 0 || player.fall > 0 || player.recovering > 0) continue;
      player.animationContact = true;
      player.contactPulse = 1;
      player.contactCount = (player.contactCount || 0) + 1;
      player.contactSide = player.contactCount % 2 === 0 ? 'Left' : 'Right';
      const pressure = this.pressureOn(player, match);
      player.contactCooldown = clamp(
        DRIBBLING.baseTouchInterval - speed * DRIBBLING.speedTouchInterval + pressure * 0.012,
        DRIBBLING.minTouchInterval,
        DRIBBLING.maxTouchInterval,
      );
    }
  }

  metrics(player, ball) {
    _forward.set(Math.sin(player.facing), 0, Math.cos(player.facing));
    _right.set(Math.cos(player.facing), 0, -Math.sin(player.facing));
    _offset.copy(ball.position).sub(player.position).setY(0);
    const forward = _offset.dot(_forward);
    const lateral = _offset.dot(_right);
    const distance = Math.hypot(_offset.x, _offset.z);
    const inside = distance >= DRIBBLING.innerControlRadius
      && distance <= DRIBBLING.controlRadius && forward > 0.12 && ball.position.y <= DRIBBLING.captureHeight;
    return { distance, forward, lateral, inside };
  }

  updateOwner(match, owner, dt) {
    const ball = match.ball;
    const speed = Math.hypot(owner.velocity.x, owner.velocity.z);
    const pressure = this.pressureOn(owner, match);
    const fatigue = 1 - clamp(owner.stamina, 0, 1);
    owner.firstTouch = Math.max(0, (owner.firstTouch || 0) - dt);
    owner.heavyTouch = Math.max(0, (owner.heavyTouch || 0) - dt);
    const firstTouch = owner.firstTouch > 0;
    const metrics = this.metrics(owner, ball);
    owner.controlDistance = metrics.distance;
    owner.controlForward = metrics.forward;
    owner.controlLateral = metrics.lateral;
    owner.footBallDistance = Math.max(0, metrics.distance - 0.24);
    owner.controlState = metrics.inside ? 'CONTROL' : metrics.distance > DRIBBLING.releaseDistance ? 'LOOSE' : 'RECOVER';

    _forward.set(Math.sin(owner.facing), 0, Math.cos(owner.facing));
    _right.set(Math.cos(owner.facing), 0, -Math.sin(owner.facing));
    let touchAhead = clamp(
      DRIBBLING.touchAhead + speed * DRIBBLING.speedTouchAhead + owner.skill * 0.06,
      DRIBBLING.innerControlRadius,
      DRIBBLING.maxTouchAhead,
    );
    if (firstTouch) touchAhead = Math.max(DRIBBLING.innerControlRadius, touchAhead * 0.82);
    // Heavy touches are a threshold result of pressure/fatigue/contact speed,
    // not a random chance. The bounded extra distance is explicit and short.
    const heavyScore = pressure * DRIBBLING.heavyTouchPressure
      + fatigue * DRIBBLING.heavyTouchFatigue + speed * 0.035 + (1 - owner.skill) * 0.16;
    const heavy = heavyScore > 0.72 && speed > 1.2;
    if (heavy) owner.heavyTouch = Math.max(owner.heavyTouch, 0.28);
    if (owner.heavyTouch > 0) touchAhead = Math.min(1.0, touchAhead + DRIBBLING.heavyTouchDistance);
    _target.copy(owner.position).addScaledVector(_forward, touchAhead);
    _target.y = ball.radius;

    // Only the control region receives the soft spring. Outside it the ball is
    // completely free, so a distant ball cannot be dragged back by a magnet.
    if (metrics.distance <= DRIBBLING.releaseDistance) {
      const spring = DRIBBLING.spring + owner.skill * DRIBBLING.skillSpring;
      _acceleration.set(
        (_target.x - ball.position.x) * spring - (ball.velocity.x - owner.velocity.x) * DRIBBLING.damping,
        0,
        (_target.z - ball.position.z) * spring - (ball.velocity.z - owner.velocity.z) * DRIBBLING.damping,
      );
      if (_acceleration.length() > DRIBBLING.maxAcceleration) _acceleration.setLength(DRIBBLING.maxAcceleration);
      ball.velocity.addScaledVector(_acceleration, dt);
    }

    // The horizontal cap is relative to the player's current speed, rather
    // than the old speed + 3.2 m/s impulse that caused possession escapes.
    const horizontalSpeed = Math.hypot(ball.velocity.x, ball.velocity.z);
    const maximum = Math.max(0.05, speed * DRIBBLING.ballSpeedRatio);
    if (horizontalSpeed > maximum && horizontalSpeed > 0) {
      const scale = maximum / horizontalSpeed;
      ball.velocity.x *= scale;
      ball.velocity.z *= scale;
    }
    match.possessionTeam = owner.team;
    const preparingKick = owner.action && !owner.action.contacted
      && ['shot', 'finesse', 'power', 'low', 'pass', 'through', 'chip', 'cross', 'clearance'].includes(owner.action.type);
    // Plant/wind-up may use the soft control spring, but cannot emit a second
    // dribble impulse before the shooting contact capsule commits the kick.
    if (!owner.animationContact || !metrics.inside || preparingKick) return;

    // Contact-point error is geometric: boot offset, body angle, pressure,
    // balance and speed all contribute; there is no dice roll or random walk.
    const contactOffset = metrics.lateral - DRIBBLING.touchSide;
    const balance = clamp(owner.balance ?? 1, 0, 1);
    const error = Math.min(0.16,
      DRIBBLING.skillError * (1 - owner.skill)
      + DRIBBLING.speedError * speed + DRIBBLING.pressureError * pressure
      + DRIBBLING.fatigueError * fatigue + (1 - balance) * 0.08
      + Math.abs(contactOffset) * 0.08 + (firstTouch ? 0.025 : 0));
    const errorDirection = Math.sign(contactOffset) || (owner.id % 2 === 0 ? 1 : -1);
    const lateral = errorDirection * error * (owner.feintGrace > 0 ? DRIBBLING.feintErrorReduction : 1);
    const touchForce = Math.min(DRIBBLING.touchImpulse, 0.16 + speed * 0.12 + owner.skill * 0.08);
    ball.velocity.addScaledVector(_forward, touchForce * (heavy ? 1.2 : 1));
    ball.velocity.addScaledVector(_right, lateral);
    const capped = Math.hypot(ball.velocity.x, ball.velocity.z);
    if (capped > maximum && capped > 0) {
      ball.velocity.x *= maximum / capped;
      ball.velocity.z *= maximum / capped;
    }
    ball.lastTouch = owner;
    ball.lastTouchTeam = owner.team;
    owner.lastTouchError = lateral;
    owner.lastTouchPressure = pressure;
    owner.lastTouchHeavy = heavy;
    match.emit({
      type: firstTouch ? 'firstTouch' : 'touch', player: owner, speed, pressure, fatigue,
      error: lateral, heavy, force: touchForce, contactSide: owner.contactSide,
      contactPoint: contactOffset, position: ball.position.clone(),
    });
  }
}
