import * as THREE from 'three';
import { FIELD, PHYSICS } from './config.js';
import { clamp } from './utils.js';
import { createNativeBallCore } from './native/NativeBallCore.js';

const _force = new THREE.Vector3();
const _magnus = new THREE.Vector3();
const _normal = new THREE.Vector3();
const _closest = new THREE.Vector3();

/**
 * Fixed-step size-5 football physics. The production path executes the original
 * C++17 core in WebAssembly; the old integrator remains only as a clearly
 * reported compatibility fallback for engines without WebAssembly.
 */
export class BallPhysics {
  constructor({ native = true } = {}) {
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
    this.surface = 'grass';
    this.native = native ? createNativeBallCore(FIELD, PHYSICS) : null;
    this.backend = this.native ? 'C++17 / WebAssembly' : 'JavaScript compatibility fallback';
    this._state = {
      position: [0, 0, 0], previous: [0, 0, 0], velocity: [0, 0, 0], spin: [0, 0, 0],
      radius: this.radius, mass: this.mass, goalPending: false, outPending: false,
      inNet: false, surface: 1,
    };
  }

  _snapshot() {
    const state = this._state;
    state.position[0] = this.position.x; state.position[1] = this.position.y; state.position[2] = this.position.z;
    state.previous[0] = this.previousPosition.x; state.previous[1] = this.previousPosition.y; state.previous[2] = this.previousPosition.z;
    state.velocity[0] = this.velocity.x; state.velocity[1] = this.velocity.y; state.velocity[2] = this.velocity.z;
    state.spin[0] = this.spin.x; state.spin[1] = this.spin.y; state.spin[2] = this.spin.z;
    state.radius = this.radius; state.mass = this.mass;
    state.goalPending = this.goalPending; state.outPending = this.outPending; state.inNet = this.inNet;
    state.surface = this.surface === 'grass' ? 1 : this.surface === 'asphalt' ? 2 : 0;
    return state;
  }

  _applySnapshot(state) {
    this.position.fromArray(state.position);
    this.previousPosition.fromArray(state.previous);
    this.velocity.fromArray(state.velocity);
    this.spin.fromArray(state.spin);
    this.goalPending = state.goalPending;
    this.outPending = state.outPending;
    this.inNet = state.inNet;
    this.surface = state.surface;
  }

  reset(x = 0, z = 0) {
    if (this.native) this._applySnapshot(this.native.reset(this._snapshot(), x, z));
    else {
      this.previousPosition.set(x, this.radius, z);
      this.position.copy(this.previousPosition);
      this.velocity.set(0, 0, 0);
      this.spin.set(0, 0, 0);
      this.outPending = false;
      this.goalPending = false;
      this.inNet = false;
      this.surface = 'grass';
    }
    this.lastTouch = null;
    this.lastTouchTeam = null;
  }

  kick({ direction, speed = 12, loft = 0, curve = 0, backspin = 0, player = null, team = null }) {
    const dir = new THREE.Vector3(direction.x, 0, direction.z);
    if (dir.lengthSq() < 0.0001) dir.set(0, 0, 1);
    dir.normalize();
    const cappedSpeed = clamp(speed, 0, PHYSICS.maxBallSpeed);
    if (this.native) {
      this._applySnapshot(this.native.kick(this._snapshot(), {
        direction: dir, speed: cappedSpeed, loft: Math.max(0, loft), curve, backspin,
        maxSpeed: PHYSICS.maxBallSpeed,
      }));
    } else {
      this.velocity.set(dir.x * cappedSpeed, Math.max(0, loft), dir.z * cappedSpeed);
      this.spin.set(backspin, curve * 18, -curve * 5);
      this.outPending = false;
      this.goalPending = false;
      this.inNet = false;
    }
    this.lastTouch = player;
    this.lastTouchTeam = team ?? player?.team ?? null;
  }

  step(dt, emit = () => {}) {
    if (dt <= 0) return;
    if (this.native) {
      const result = this.native.step(this._snapshot(), dt);
      this._applySnapshot(result.state);
      for (const event of result.events) {
        event.position = new THREE.Vector3().fromArray(event.position);
        if (event.type === 'bounce') {
          this.onBounce?.(event.strength, event.position.clone());
        } else if (event.type === 'net') {
          this.onNet?.(event.position.clone(), event.strength);
        } else {
          if (event.type === 'out') event.lastTouchTeam = this.lastTouchTeam;
          emit(event);
        }
      }
      return;
    }

    // Compatibility path only. Production diagnostics explicitly report when
    // this less precise fallback is active instead of silently claiming C++.
    this.previousPosition.copy(this.position);
    const speed = this.velocity.length();
    _force.copy(this.velocity).multiplyScalar(-PHYSICS.rollingFriction * 0.027 * speed);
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
      for (const postSide of [-1, 1]) {
        const x = postSide * FIELD.goalWidth / 2;
        _closest.set(x, clamp(this.position.y, 0, FIELD.goalHeight), z);
        this._sphereCollision(_closest, PHYSICS.postRestitution, emit, 'post');
      }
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
          emit({ type: 'goal', scoringTeam: side > 0 ? 0 : 1, side, position: this.position.clone() });
        }
      }
    }
    if (Math.abs(p.z) > FIELD.halfLength && Math.abs(p.x) < FIELD.goalWidth / 2 && p.y < FIELD.goalHeight) {
      this.inNet = true;
      const limit = FIELD.halfLength + PHYSICS.netDepth;
      if (Math.abs(p.z) > limit) {
        p.z = Math.sign(p.z) * limit;
        this.velocity.z *= -PHYSICS.netRestitution;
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

  /** Same C++ drag/Magnus/gravity model used by the live ball, not a second world. */
  predict(time) {
    if (this.native) return new THREE.Vector3().fromArray(this.native.predict(this._snapshot(), Math.max(0, time)));
    const t = Math.max(0, time);
    const drag = Math.max(0, 1 - PHYSICS.dragScale * this.velocity.length() * t * 0.5);
    return new THREE.Vector3(
      this.position.x + this.velocity.x * t * drag + this.spin.y * this.velocity.z * PHYSICS.magnusScale * t * t,
      Math.max(this.radius, this.position.y + this.velocity.y * t - 0.5 * PHYSICS.gravity * t * t),
      this.position.z + this.velocity.z * t * drag,
    );
  }

  /** Time and exact goal-plane intersection, including drag and Curve/Magnus. */
  predictGoal(goalZ, maxTime = 2.5) {
    if (this.native) {
      const result = this.native.goalIntersection(this._snapshot(), goalZ, maxTime);
      return result ? { time: result.time, position: new THREE.Vector3().fromArray(result.position) } : null;
    }
    const steps = Math.ceil(maxTime / PHYSICS.fixedDt);
    let previousTime = 0;
    let previousZ = this.position.z;
    for (let index = 1; index <= steps; index += 1) {
      const time = index * PHYSICS.fixedDt;
      const point = this.predict(time);
      if ((previousZ - goalZ) * (point.z - goalZ) <= 0 && Math.abs(point.z - previousZ) > 0.00001) {
        let low = previousTime, high = time;
        for (let iteration = 0; iteration < 12; iteration += 1) {
          const middle = (low + high) * 0.5;
          const z = this.predict(middle).z;
          if ((previousZ - goalZ) * (z - goalZ) <= 0) high = middle; else low = middle;
        }
        const hitTime = (low + high) * 0.5;
        return { time: hitTime, position: this.predict(hitTime) };
      }
      previousTime = time;
      previousZ = point.z;
    }
    return null;
  }

  diagnostics() {
    return {
      backend: this.backend,
      continuousCollision: Boolean(this.native),
      ...(this.native?.diagnostics || {}),
    };
  }
}
