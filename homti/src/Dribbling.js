import * as THREE from 'three';
import { DRIBBLING } from './config.js';
import { clamp, distance2D } from './utils.js';

const _forward = new THREE.Vector3();
const _right = new THREE.Vector3();
const _target = new THREE.Vector3();
const _acceleration = new THREE.Vector3();

/** Close-control dribbling with speed/pressure/fatigue-dependent first touches. */
export class DribblingSystem {
  constructor(random = Math.random) {
    this.random = random;
  }

  pressureOn(player, match) {
    let pressure = 0;
    for (const opponent of match.players) {
      if (opponent.team === player.team) continue;
      const distance = distance2D(player.position, opponent.position);
      if (distance < 2.4) pressure += 1 - distance / 2.4;
    }
    return clamp(pressure, 0, 1.5);
  }

  updateOwner(match, owner, dt) {
    const ball = match.ball;
    const speed = Math.hypot(owner.velocity.x, owner.velocity.z);
    const pressure = this.pressureOn(owner, match);
    const fatigue = 1 - clamp(owner.stamina, 0, 1);
    owner.firstTouch = Math.max(0, (owner.firstTouch || 0) - dt);
    owner.heavyTouch = Math.max(0, (owner.heavyTouch || 0) - dt);
    const firstTouch = owner.firstTouch > 0;

    _forward.set(Math.sin(owner.facing), 0, Math.cos(owner.facing));
    _right.set(Math.cos(owner.facing), 0, -Math.sin(owner.facing));
    let touchAhead = Math.min(
      DRIBBLING.maxTouchAhead,
      DRIBBLING.touchAhead + speed * DRIBBLING.speedTouchAhead,
    );
    if (firstTouch) touchAhead *= 0.82;
    if (owner.heavyTouch > 0) touchAhead += DRIBBLING.heavyTouchDistance;
    _target.copy(owner.position).addScaledVector(_forward, touchAhead);
    _target.y = ball.radius;

    // A damped spring tracks the foot instead of pinning the ball to the player.
    // Relative velocity damping prevents the old per-frame energy build-up.
    const spring = DRIBBLING.spring + owner.skill * DRIBBLING.skillSpring;
    _acceleration.set(
      (_target.x - ball.position.x) * spring - (ball.velocity.x - owner.velocity.x) * DRIBBLING.damping,
      0,
      (_target.z - ball.position.z) * spring - (ball.velocity.z - owner.velocity.z) * DRIBBLING.damping,
    );
    if (_acceleration.length() > DRIBBLING.maxAcceleration) _acceleration.setLength(DRIBBLING.maxAcceleration);
    ball.velocity.addScaledVector(_acceleration, dt);
    const horizontalSpeed = Math.hypot(ball.velocity.x, ball.velocity.z);
    const maximum = speed + 3.2;
    if (horizontalSpeed > maximum && horizontalSpeed > 0) {
      const scale = maximum / horizontalSpeed;
      ball.velocity.x *= scale;
      ball.velocity.z *= scale;
    }

    ball.lastTouch = owner;
    ball.lastTouchTeam = owner.team;
    match.possessionTeam = owner.team;
    if (owner.touchCooldown > 0 || speed < 0.45) return;

    const interval = clamp(
      DRIBBLING.baseTouchInterval - speed * DRIBBLING.speedTouchInterval - pressure * 0.02,
      DRIBBLING.minTouchInterval,
      DRIBBLING.baseTouchInterval,
    );
    owner.touchCooldown = interval;
    let error = DRIBBLING.skillError * (1 - owner.skill)
      + DRIBBLING.speedError * speed + DRIBBLING.pressureError * pressure
      + DRIBBLING.fatigueError * fatigue + (firstTouch ? 0.08 : 0);
    if (owner.feintGrace > 0) error *= DRIBBLING.feintErrorReduction;
    const heavyChance = clamp(
      pressure * DRIBBLING.heavyTouchPressure + fatigue * DRIBBLING.heavyTouchFatigue + speed * 0.008,
      0,
      0.42,
    );
    const heavy = this.random() < heavyChance;
    if (heavy) {
      error *= 1.8;
      owner.heavyTouch = 0.28;
    }
    const lateral = (this.random() - 0.5) * 2 * error;
    ball.velocity.addScaledVector(_right, lateral);
    if (heavy) ball.velocity.addScaledVector(_forward, error * 1.4);
    owner.lastTouchError = Math.abs(lateral);
    owner.lastTouchPressure = pressure;
    match.emit({
      type: firstTouch ? 'firstTouch' : 'touch',
      player: owner,
      speed,
      pressure,
      fatigue,
      error: lateral,
      heavy,
      position: ball.position.clone(),
    });
  }
}
