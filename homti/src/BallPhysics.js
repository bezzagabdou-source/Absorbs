import * as THREE from 'three';
import { FIELD, PHYSICS } from './config.js';
import { clamp } from './utils.js';

const _force = new THREE.Vector3();
const _magnus = new THREE.Vector3();
const _normal = new THREE.Vector3();
const _closest = new THREE.Vector3();

/**
 * Fixed-step size-5 football physics.
 * The renderer never changes these integration values: Match calls step() at 120 Hz.
 */
export class BallPhysics {
  constructor() {
    this.position = new THREE.Vector3(0, FIELD.ballRadius, 0);
    this.previousPosition = this.position.clone();
    this.velocity = new THREE.Vector3();
    this.spin = new THREE.Vector3();
    this.radius = FIELD.ballRadius;
    this.mass = FIELD.ballMass;
    this.lastTouch = null;
    this.lastTouchTeam = null;
    this.outPending = false;
    this.goalPending = false;
    this.inNet = false;
  }

  reset(x = 0, z = 0) {
    this.previousPosition.set(x, this.radius, z);
    this.position.copy(this.previousPosition);
    this.velocity.set(0, 0, 0);
    this.spin.set(0, 0, 0);
    this.lastTouch = null;
    this.lastTouchTeam = null;
    this.outPending = false;
    this.goalPending = false;
    this.inNet = false;
  }

  kick({ direction, speed = 12, loft = 0, curve = 0, backspin = 0, player = null, team = null }) {
    const dir = new THREE.Vector3(direction.x, 0, direction.z);
    if (dir.lengthSq() < 0.0001) dir.set(0, 0, 1);
    dir.normalize();
    const cappedSpeed = clamp(speed, 0, PHYSICS.maxBallSpeed);
    this.velocity.set(dir.x * cappedSpeed, Math.max(0, loft), dir.z * cappedSpeed);
    // Offset contact creates spin; curve is vertical-axis side spin, backspin is x-axis.
    this.spin.set(backspin, curve * 18, -curve * 5);
    this.lastTouch = player;
    this.lastTouchTeam = team ?? player?.team ?? null;
    this.outPending = false;
    this.goalPending = false;
    this.inNet = false;
  }

  step(dt, emit = () => {}) {
    if (dt <= 0) return;
    this.previousPosition.copy(this.position);
    const speed = this.velocity.length();

    // Quadratic aerodynamic drag: opposite to velocity and proportional to v².
    _force.copy(this.velocity).multiplyScalar(-PHYSICS.dragScale * speed);
    // Magnus lift/side force: omega × v. Spin decays instead of living forever.
    _magnus.crossVectors(this.spin, this.velocity).multiplyScalar(PHYSICS.magnusScale);
    _force.add(_magnus);
    _force.y -= PHYSICS.gravity;
    this.velocity.addScaledVector(_force, dt);
    if (this.velocity.length() > PHYSICS.maxBallSpeed) this.velocity.setLength(PHYSICS.maxBallSpeed);
    this.position.addScaledVector(this.velocity, dt);
    this.spin.multiplyScalar(Math.max(0, 1 - PHYSICS.spinDamping * dt));

    this._collideGround(dt);
    this._collideGoalframes(emit);
    this._checkGoalAndBounds(emit);
  }

  _collideGround(dt) {
    if (this.position.y > this.radius) return;
    this.position.y = this.radius;
    if (this.velocity.y < 0) {
      const impact = -this.velocity.y;
      this.velocity.y = impact > 0.72 ? impact * PHYSICS.groundRestitution : 0;
      if (impact > 2.2) this.onBounce?.(impact, this.position.clone());
    }
    const grounded = this.position.y <= this.radius + 0.001 && Math.abs(this.velocity.y) < 0.72;
    if (grounded) {
      const friction = Math.max(0, 1 - PHYSICS.rollingFriction * dt);
      this.velocity.x *= friction;
      this.velocity.z *= friction;
      this.spin.y *= Math.max(0, 1 - 1.8 * dt);
      if (Math.hypot(this.velocity.x, this.velocity.z) < 0.025) {
        this.velocity.x = 0;
        this.velocity.z = 0;
      }
    }
  }

  _sphereCollision(closest, restitution, emit, label) {
    _normal.copy(this.position).sub(closest);
    const minDistance = this.radius + (label === 'post' ? FIELD.postRadius : 0.025);
    const distance = _normal.length();
    if (distance >= minDistance) return false;
    if (distance < 0.00001) _normal.set(0, 0, 1);
    else _normal.multiplyScalar(1 / distance);
    this.position.copy(closest).addScaledVector(_normal, minDistance + 0.001);
    const toward = this.velocity.dot(_normal);
    if (toward < 0) {
      this.velocity.addScaledVector(_normal, -(1 + restitution) * toward);
      this.velocity.multiplyScalar(0.88);
      emit({ type: label === 'post' ? 'post' : 'crossbar', position: this.position.clone(), strength: Math.abs(toward) });
    }
    return true;
  }

  _collideGoalframes(emit) {
    for (const side of [-1, 1]) {
      const z = side * FIELD.halfLength;
      // Vertical posts: sphere versus capped cylinder.
      for (const postSide of [-1, 1]) {
        const x = postSide * FIELD.goalWidth / 2;
        _closest.set(x, clamp(this.position.y, 0, FIELD.goalHeight), z);
        this._sphereCollision(_closest, PHYSICS.postRestitution, emit, 'post');
      }
      // Crossbar: sphere versus horizontal cylinder, closest point on its segment.
      _closest.set(clamp(this.position.x, -FIELD.goalWidth / 2, FIELD.goalWidth / 2), FIELD.goalHeight, z);
      this._sphereCollision(_closest, PHYSICS.postRestitution, emit, 'crossbar');
    }
  }

  _checkGoalAndBounds(emit) {
    const p = this.position;
    const prev = this.previousPosition;
    for (const side of [-1, 1]) {
      const plane = side * FIELD.halfLength;
      const crossed = side > 0 ? prev.z <= plane && p.z > plane : prev.z >= plane && p.z < plane;
      if (!crossed) continue;
      const denominator = p.z - prev.z || 1;
      const t = clamp((plane - prev.z) / denominator, 0, 1);
      const x = prev.x + (p.x - prev.x) * t;
      const y = prev.y + (p.y - prev.y) * t;
      if (Math.abs(x) < FIELD.goalWidth / 2 - this.radius * 0.25 && y >= 0 && y < FIELD.goalHeight - this.radius * 0.2) {
        if (!this.goalPending) {
          this.goalPending = true;
          // Team 0 attacks +z; team 1 attacks -z.
          emit({ type: 'goal', scoringTeam: side > 0 ? 0 : 1, side, position: this.position.clone() });
        }
      }
    }

    // Net pocket: absorb energy and keep the ball visible behind the line.
    if (Math.abs(p.z) > FIELD.halfLength && Math.abs(p.x) < FIELD.goalWidth / 2 && p.y < FIELD.goalHeight) {
      this.inNet = true;
      const limit = FIELD.halfLength + 1.05;
      if (Math.abs(p.z) > limit) {
        p.z = Math.sign(p.z) * limit;
        this.velocity.z *= -0.12;
      }
      this.velocity.multiplyScalar(Math.max(0, 1 - 4.5 * (1 / 120)));
      this.velocity.x *= 0.94;
      this.velocity.y *= 0.90;
      this.onNet?.(this.position.clone(), this.velocity.length());
    }

    const outX = Math.abs(p.x) > FIELD.halfWidth + 1.4;
    const outZ = Math.abs(p.z) > FIELD.halfLength + 1.5 && !this.goalPending;
    if ((outX || outZ) && !this.outPending && !this.goalPending) {
      this.outPending = true;
      emit({ type: 'out', position: p.clone(), outX, outZ, lastTouchTeam: this.lastTouchTeam });
    }
  }

  /** Simple ballistic prediction used by the goalkeeper, not a second physics world. */
  predict(time) {
    const t = Math.max(0, time);
    const drag = Math.max(0, 1 - PHYSICS.dragScale * this.velocity.length() * t * 0.5);
    return new THREE.Vector3(
      this.position.x + this.velocity.x * t * drag + this.spin.y * this.velocity.z * PHYSICS.magnusScale * t * t,
      Math.max(this.radius, this.position.y + this.velocity.y * t - 0.5 * PHYSICS.gravity * t * t),
      this.position.z + this.velocity.z * t * drag,
    );
  }
}
