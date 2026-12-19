import * as THREE from 'three';
import { DRIBBLING, PRO } from './config.js';
import { clamp, distance2D } from './utils.js';

const _forward = new THREE.Vector3();
const _right = new THREE.Vector3();
const _target = new THREE.Vector3();
const _acceleration = new THREE.Vector3();
const _offset = new THREE.Vector3();
const _steer = new THREE.Vector3();
const _velDir = new THREE.Vector3();

/**
 * Deterministic foot-based close control. The spring is a force, never a
 * parent/attachment; impulses are emitted by the same gait-contact clock used
 * by the view. A bounded recovery force exists only while the carrier is
 * actively moving and the ball is still slow enough to be played.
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

  /** True only for a short, active recovery—not a permanent ownership magnet. */
  recoveryActive(owner, ball) {
    const distance = distance2D(owner.position, ball.position);
    const playerSpeed = Math.hypot(owner.velocity.x, owner.velocity.z);
    const ballSpeed = Math.hypot(ball.velocity.x, ball.velocity.z);
    return distance <= DRIBBLING.releaseDistance + DRIBBLING.recoveryMargin
      && ball.position.y <= DRIBBLING.captureHeight
      && ballSpeed <= DRIBBLING.maxRecoverySpeed
      && (playerSpeed > 0.25 || owner.desired.lengthSq() > 0.04)
      && (owner.controlCooldown || 0) <= 0;
  }

  updateOwner(match, owner, dt) {
    const ball = match.ball;
    const speed = Math.hypot(owner.velocity.x, owner.velocity.z);
    const pressure = this.pressureOn(owner, match);
    const fatigue = 1 - clamp(owner.stamina, 0, 1);
    owner.firstTouch = Math.max(0, (owner.firstTouch || 0) - dt);
    if ((owner.skillTimer || 0) > 0) { match.possessionTeam = owner.team; owner.releaseTimer = 0; return; } // skill move in flight: ball is free
    owner.heavyTouch = Math.max(0, (owner.heavyTouch || 0) - dt);
    const firstTouch = owner.firstTouch > 0;
    const metrics = this.metrics(owner, ball);
    const recovering = metrics.distance > DRIBBLING.controlRadius && this.recoveryActive(owner, ball);
    owner.controlDistance = metrics.distance;
    owner.controlForward = metrics.forward;
    owner.controlLateral = metrics.lateral;
    const actualFootSide = owner.contactSide === 'Left' ? -1 : owner.contactSide === 'Right' ? 1 : 0;
    const footX = owner.position.x + Math.sin(owner.facing) * 0.43 + Math.cos(owner.facing) * actualFootSide * 0.16;
    const footZ = owner.position.z + Math.cos(owner.facing) * 0.43 - Math.sin(owner.facing) * actualFootSide * 0.16;
    owner.footBallDistance = Math.hypot(footX - ball.position.x, footZ - ball.position.z);
    owner.controlState = metrics.inside ? 'CONTROL' : recovering ? 'RECOVER' : metrics.distance > DRIBBLING.releaseDistance ? 'LOOSE' : 'RECOVER';

    _forward.set(Math.sin(owner.facing), 0, Math.cos(owner.facing));
    // Steering heading: where the user is pushing the stick (blended with the
    // real velocity). Using the lagging body facing made the ball trail behind
    // on sharp turns and escape at sprint speed.
    let steered = false;
    if (owner.desired.lengthSq() > 0.04) {
      _steer.set(owner.desired.x, 0, owner.desired.z).normalize().multiplyScalar(DRIBBLING.steerBlend);
      if (speed > 0.4) _steer.addScaledVector(_velDir.set(owner.velocity.x, 0, owner.velocity.z).normalize(), 1 - DRIBBLING.steerBlend);
      else _steer.addScaledVector(_forward, 1 - DRIBBLING.steerBlend);
      if (_steer.lengthSq() > 1e-4) { _forward.copy(_steer).normalize(); steered = true; }
    }
    _right.set(_forward.z, 0, -_forward.x);
    let touchAhead = clamp(
      DRIBBLING.touchAhead + speed * DRIBBLING.speedTouchAhead + owner.skill * 0.04,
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
    // Alternate the target between the two boots instead of pulling toward an
    // invisible point at the player's centre. The target itself is damped so a
    // foot switch or a sharp stick change cannot snap the ball sideways.
    const footSide = owner.contactSide === 'Left' ? -1 : owner.contactSide === 'Right' ? 1 : 0;
    _target.addScaledVector(_right, footSide * DRIBBLING.footOffset);
    if (owner.shielding) {
      // Keep the ball tight and on the far side from the nearest opponent.
      let near = null; let nd = PRO.shieldRadius;
      for (const o of match.players) {
        if (o.team === owner.team) continue;
        const dd = distance2D(o.position, owner.position);
        if (dd < nd) { nd = dd; near = o; }
      }
      _target.copy(owner.position).addScaledVector(_forward, Math.min(touchAhead, 0.36));
      if (near) {
        _offset.copy(owner.position).sub(near.position).setY(0);
        if (_offset.lengthSq() > 1e-4) _target.addScaledVector(_offset.normalize(), PRO.shieldSide);
      }
    }
    _target.y = ball.radius;
    if (!owner.controlTarget || owner.controlTarget.distanceToSquared(_target) > 9) owner.controlTarget = _target.clone();
    else owner.controlTarget.lerp(_target, 1 - Math.exp(-DRIBBLING.targetDamping * dt));
    _target.copy(owner.controlTarget);

    // The normal spring acts in the foot region. The wider recovery region is
    // available only during active movement and never applies to a fast loose
    // ball, a tackle, a shot, or a stationary stale ownership record.
    const controlRegion = (metrics.distance <= DRIBBLING.controlRadius || recovering)
      && ball.position.y <= DRIBBLING.captureHeight;
    if (controlRegion) {
      const spring = recovering
        ? DRIBBLING.recoverySpring + owner.skill * 4
        : DRIBBLING.spring + owner.skill * DRIBBLING.skillSpring;
      const damping = recovering ? DRIBBLING.recoveryDamping : DRIBBLING.damping;
      _acceleration.set(
        (_target.x - ball.position.x) * spring - (ball.velocity.x - owner.velocity.x) * damping,
        0,
        (_target.z - ball.position.z) * spring - (ball.velocity.z - owner.velocity.z) * damping,
      );
      if (steered && speed > 0.8) {
        // Quick direction change: the ball is dragged around with the foot.
        const bvx = ball.velocity.x - owner.velocity.x;
        const bvz = ball.velocity.z - owner.velocity.z;
        const mismatch = clamp(Math.hypot(bvx, bvz) / Math.max(1, speed), 0, 1.5);
        const cutScale = recovering ? 0.16 : 0.25;
        _acceleration.x -= bvx * DRIBBLING.cutAssist * mismatch * cutScale;
        _acceleration.z -= bvz * DRIBBLING.cutAssist * mismatch * cutScale;
      }
      if (_acceleration.length() > DRIBBLING.maxAcceleration) _acceleration.setLength(DRIBBLING.maxAcceleration);
      ball.velocity.addScaledVector(_acceleration, dt);
    }

    // Cap ordinary dribbling relative to the player's speed. Recovery uses the
    // spring/damper instead of instantly deleting a deflection's momentum.
    const horizontalSpeed = Math.hypot(ball.velocity.x, ball.velocity.z);
    const maximum = Math.max(0.28, speed * DRIBBLING.ballSpeedRatio);
    if (controlRegion && !recovering && horizontalSpeed > maximum && horizontalSpeed > 0) {
      const scale = maximum / horizontalSpeed;
      ball.velocity.x *= scale;
      ball.velocity.z *= scale;
    }
    match.possessionTeam = owner.team;
    const preparingKick = owner.action && !owner.action.contacted
      && ['shot', 'finesse', 'power', 'low', 'pass', 'through', 'chip', 'cross', 'clearance'].includes(owner.action.type);
    // Plant/wind-up may use the soft control spring, but cannot emit a second
    // dribble impulse before the shooting contact capsule commits the kick.
    if (!owner.animationContact || !metrics.inside || preparingKick || recovering) return;

    // Contact-point error is geometric: boot offset, body angle, pressure,
    // balance and speed all contribute; there is no dice roll or random walk.
    const contactOffset = metrics.lateral - DRIBBLING.touchSide * footSide;
    const balance = clamp(owner.balance ?? 1, 0, 1);
    const error = Math.min(0.14,
      DRIBBLING.skillError * (1 - owner.skill)
      + DRIBBLING.speedError * speed + DRIBBLING.pressureError * pressure
      + DRIBBLING.fatigueError * fatigue + (1 - balance) * 0.08
      + Math.abs(contactOffset) * 0.08 + (firstTouch ? 0.018 : 0));
    const errorDirection = Math.sign(contactOffset) || (owner.id % 2 === 0 ? 1 : -1);
    const lateral = errorDirection * error * (owner.feintGrace > 0 ? DRIBBLING.feintErrorReduction : 1);
    const touchForce = Math.min(DRIBBLING.touchImpulse, 0.12 + speed * 0.10 + owner.skill * 0.07);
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
