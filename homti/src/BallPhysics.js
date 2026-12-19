import * as THREE from 'three';
import { DRIBBLING, FIELD, PHYSICS } from './config.js';
import { clamp } from './utils.js';
import { createNativeBallCore } from './native/NativeBallCore.js';

const _force = new THREE.Vector3();
const _magnus = new THREE.Vector3();
const _normal = new THREE.Vector3();
const _closest = new THREE.Vector3();
const _segmentStart = new THREE.Vector3();
const _outerPrevious = new THREE.Vector3();
const _hitNormal = new THREE.Vector3();
const _bestNormal = new THREE.Vector3();
const _relativeVelocity = new THREE.Vector3();
const _contactPosition = new THREE.Vector3();

/** Return the first closing root of a swept point and a circle in two axes. */
function sweptCircle(a0, b0, da, db, centerA, centerB, radius) {
  const oa = a0 - centerA;
  const ob = b0 - centerB;
  const aa = da * da + db * db;
  if (aa < 1e-12) return Infinity;
  const bb = 2 * (oa * da + ob * db);
  const cc = oa * oa + ob * ob - radius * radius;
  if (cc <= 0) {
    if (oa * da + ob * db >= 0) return Infinity;
    const magnitude = Math.hypot(oa, ob) || 1;
    _hitNormal.set(oa / magnitude, 0, ob / magnitude);
    return 0;
  }
  const discriminant = bb * bb - 4 * aa * cc;
  if (discriminant < 0) return Infinity;
  const t = (-bb - Math.sqrt(discriminant)) / (2 * aa);
  if (t < -1e-6 || t > 1 + 1e-6) return Infinity;
  const x = oa + da * t;
  const z = ob + db * t;
  const magnitude = Math.hypot(x, z) || 1;
  _hitNormal.set(x / magnitude, 0, z / magnitude);
  return clamp(t, 0, 1);
}

/** Swept sphere against one spherical cap; writes the contact normal. */
function sweptSphere(start, delta, center, radius) {
  const ox = start.x - center.x;
  const oy = start.y - center.y;
  const oz = start.z - center.z;
  const a = delta.lengthSq();
  if (a < 1e-12) return Infinity;
  const b = 2 * (ox * delta.x + oy * delta.y + oz * delta.z);
  const c = ox * ox + oy * oy + oz * oz - radius * radius;
  if (c <= 0) {
    if (ox * delta.x + oy * delta.y + oz * delta.z >= 0) return Infinity;
    _hitNormal.set(ox, oy, oz).normalize();
    return 0;
  }
  const discriminant = b * b - 4 * a * c;
  if (discriminant < 0) return Infinity;
  const t = (-b - Math.sqrt(discriminant)) / (2 * a);
  if (t < -1e-6 || t > 1 + 1e-6) return Infinity;
  _hitNormal.set(ox + delta.x * t, oy + delta.y * t, oz + delta.z * t).normalize();
  return clamp(t, 0, 1);
}

// The compatibility predictor mirrors the native prediction integrator. It is
// deliberately separate from the older live fallback stepper: prediction must
// never freeze merely because a quadratic-drag approximation becomes negative.
function createPredictionState(ball) {
  return {
    position: ball.position.clone(), previous: ball.position.clone(),
    velocity: ball.velocity.clone(), spin: ball.spin.clone(),
    radius: ball.radius, mass: ball.mass,
  };
}

function predictionAcceleration(state, dt) {
  const speed = state.velocity.length();
  const area = Math.PI * state.radius * state.radius;
  const dragK = 0.5 * PHYSICS.airDensity * PHYSICS.dragCoefficient * area
    / Math.max(0.0001, state.mass) * PHYSICS.dragScale;
  _force.copy(state.velocity).multiplyScalar(-dragK * speed);
  _magnus.crossVectors(state.spin, state.velocity).multiplyScalar(PHYSICS.magnusScale);
  _force.add(_magnus);
  const spinDrag = PHYSICS.spinDrag * Math.abs(state.spin.x);
  _force.x -= state.velocity.x * spinDrag;
  _force.z -= state.velocity.z * spinDrag;
  _force.y -= PHYSICS.gravity;
  state.velocity.addScaledVector(_force, dt);
  const cappedSpeed = state.velocity.length();
  if (cappedSpeed > PHYSICS.maxBallSpeed) state.velocity.multiplyScalar(PHYSICS.maxBallSpeed / cappedSpeed);
}

function predictionGround(state, dt) {
  const p = state.position;
  const v = state.velocity;
  if (p.y < state.radius) {
    p.y = state.radius;
    if (v.y < 0) {
      const impact = -v.y;
      const restitution = PHYSICS.groundRestitution * (PHYSICS.lowSpeedRestitution
        + (1 - PHYSICS.lowSpeedRestitution) * clamp(impact / 4, 0, 1));
      v.y = impact > 0.72 ? impact * restitution : 0;
    }
  }
  if (p.y > state.radius + 0.001 || Math.abs(v.y) >= 0.72) return;
  const turf = Math.abs(p.x) <= FIELD.halfWidth && Math.abs(p.z) <= FIELD.halfLength;
  let friction = turf ? PHYSICS.grassFriction : PHYSICS.asphaltFriction;
  if (turf) friction *= 1 + PHYSICS.moisture * 0.25;
  const factor = 1 / (1 + friction * dt);
  v.x *= factor;
  v.z *= factor;
  const horizontal = Math.hypot(v.x, v.z);
  if (horizontal > 0) {
    const reduced = Math.max(0, horizontal - PHYSICS.rollingResistance * dt);
    const scale = horizontal > 0.00001 ? reduced / horizontal : 0;
    v.x *= scale;
    v.z *= scale;
  }
  if (Math.hypot(v.x, v.z) < PHYSICS.sleepSpeed) { v.x = 0; v.z = 0; }
  state.spin.y *= 1 / (1 + 1.8 * dt);
}

function predictionSpin(state, dt) {
  state.spin.multiplyScalar(1 / (1 + PHYSICS.spinDamping * dt));
}

/**
 * Fixed-step size-5 football physics. The production path executes the original
 * C++17 core in WebAssembly. Player capsules are swept between native substeps;
 * the old integrator remains only as a clearly reported compatibility fallback.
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
    this.controlOwner = null;
    this.ignorePlayer = null;
    this.ignoreTime = 0;
    this._sleepSeconds = 0;
    this._sleeping = false;
    this.nativeRequested = Boolean(native);
    this.fallbackReason = native ? null : 'Explicit JavaScript compatibility fallback requested';
    this.native = native ? createNativeBallCore(FIELD, PHYSICS, (reason) => { this.fallbackReason = reason; }) : null;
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
    state.surface = this.surface === 'grass' || this.surface === 1 ? 1
      : this.surface === 'asphalt' || this.surface === 2 ? 2 : 0;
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
    this.surface = state.surface === 1 || state.surface === 'grass' ? 'grass'
      : state.surface === 2 || state.surface === 'asphalt' ? 'asphalt' : 'air';
  }

  _wake() {
    this._sleepSeconds = 0;
    this._sleeping = false;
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
    this.surface = Math.abs(x) <= FIELD.halfWidth && Math.abs(z) <= FIELD.halfLength ? 'grass' : 'asphalt';
    this.lastTouch = null;
    this.lastTouchTeam = null;
    this.controlOwner = null;
    this.ignorePlayer = null;
    this.ignoreTime = 0;
    this._wake();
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
    // The striking player must not immediately re-collide with his own kick.
    this.ignorePlayer = player;
    this.ignoreTime = player ? 0.12 : 0;
    this.controlOwner = null;
    this._wake();
  }

  _processNativeEvents(result, emit) {
    for (const event of result.events) {
      event.position = new THREE.Vector3().fromArray(event.position);
      if (event.type === 'bounce') this.onBounce?.(event.strength, event.position.clone());
      else if (event.type === 'net') this.onNet?.(event.position.clone(), event.strength);
      else {
        if (event.type === 'out') event.lastTouchTeam = this.lastTouchTeam;
        emit(event);
      }
    }
  }

  _updateSleep(dt) {
    const horizontal = Math.hypot(this.velocity.x, this.velocity.z);
    const grounded = this.position.y <= this.radius + 0.002;
    const quiet = grounded && horizontal <= PHYSICS.sleepSpeed
      && Math.abs(this.velocity.y) <= PHYSICS.sleepSpeed
      && this.spin.length() <= PHYSICS.sleepSpin;
    if (!quiet) {
      this._sleepSeconds = 0;
      this._sleeping = false;
      return;
    }
    this._sleepSeconds += dt;
    if (this._sleepSeconds < PHYSICS.sleepTime) return;
    this._sleeping = true;
    this.velocity.set(0, 0, 0);
    this.spin.set(0, 0, 0);
    this.position.y = this.radius;
  }

  step(dt, emit = () => {}, colliders = null) {
    if (dt <= 0) return;
    this.ignoreTime = Math.max(0, this.ignoreTime - dt);
    if (this.ignoreTime <= 0) this.ignorePlayer = null;
    if (this.native) {
      if (!colliders?.length) {
        const result = this.native.step(this._snapshot(), dt);
        this._applySnapshot(result.state);
        this._processNativeEvents(result, emit);
        this._updateSleep(dt);
        return;
      }
      // Native environment CCD remains intact. These shorter outer slices let
      // the same fixed step sweep the moving ball against player capsules too.
      // Preserve this step's start, not the preceding step's previous snapshot.
      _outerPrevious.copy(this.position);
      _segmentStart.copy(this.position);
      const slices = clamp(Math.ceil(this.velocity.length() * dt / PHYSICS.maxSubstepDistance), 1, 32);
      const h = dt / slices;
      for (let index = 0; index < slices; index += 1) {
        const result = this.native.step(this._snapshot(), h);
        this._applySnapshot(result.state);
        this._collidePlayerSegment(_segmentStart, this.position, h, colliders, emit);
        this._processNativeEvents(result, emit);
        _segmentStart.copy(this.position);
      }
      // Keeper/contact code needs the segment for the whole authoritative step.
      this.previousPosition.copy(_outerPrevious);
      this._updateSleep(dt);
      return;
    }

    // Compatibility path only. Production diagnostics explicitly report when
    // this less precise fallback is active instead of silently claiming C++.
    if (colliders?.length) {
      _outerPrevious.copy(this.position);
      _segmentStart.copy(this.position);
      const slices = clamp(Math.ceil(this.velocity.length() * dt / PHYSICS.maxSubstepDistance), 1, 32);
      const h = dt / slices;
      for (let index = 0; index < slices; index += 1) {
        this._stepFallback(h, emit);
        this._collidePlayerSegment(_segmentStart, this.position, h, colliders, emit);
        _segmentStart.copy(this.position);
      }
      this.previousPosition.copy(_outerPrevious);
    } else this._stepFallback(dt, emit);
    this._updateSleep(dt);
  }

  _stepFallback(dt, emit) {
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
      const restitution = PHYSICS.groundRestitution * (PHYSICS.lowSpeedRestitution
        + (1 - PHYSICS.lowSpeedRestitution) * clamp(impact / 4, 0, 1));
      this.velocity.y = impact > 0.72 ? impact * restitution : 0;
      if (impact > 2.2) this.onBounce?.(impact, this.position.clone());
    }
    const grounded = this.position.y <= this.radius + 0.001 && Math.abs(this.velocity.y) < 0.72;
    if (grounded) {
      const turf = Math.abs(this.position.x) <= FIELD.halfWidth && Math.abs(this.position.z) <= FIELD.halfLength;
      const friction = turf ? PHYSICS.grassFriction * (1 + PHYSICS.moisture * 0.25) : PHYSICS.asphaltFriction;
      const factor = 1 / (1 + friction * dt);
      this.velocity.x *= factor;
      this.velocity.z *= factor;
      const horizontal = Math.hypot(this.velocity.x, this.velocity.z);
      const reduced = Math.max(0, horizontal - PHYSICS.rollingResistance * dt);
      if (horizontal > 0.00001) {
        this.velocity.x *= reduced / horizontal;
        this.velocity.z *= reduced / horizontal;
      }
      this.spin.y *= Math.max(0, 1 - 1.8 * dt);
      if (Math.hypot(this.velocity.x, this.velocity.z) < PHYSICS.sleepSpeed) {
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
    // The whole ball must cross the line; restarts happen at the boundary,
    // not after it has rolled another 1.4–1.5 m into the street.
    const outX = Math.abs(p.x) > FIELD.halfWidth + this.radius;
    const outZ = Math.abs(p.z) > FIELD.halfLength + this.radius && !this.goalPending;
    if ((outX || outZ) && !this.outPending && !this.goalPending) {
      this.outPending = true;
      emit({ type: 'out', position: p.clone(), outX, outZ, lastTouchTeam: this.lastTouchTeam });
    }
  }

  /** Swept vertical capsules for legs/body, with a bounded 0.38 restitution. */
  _collidePlayerSegment(start, end, dt, players, emit) {
    const delta = _closest.copy(end).sub(start);
    let bestT = Infinity;
    let bestPlayer = null;
    _bestNormal.set(0, 0, 0);
    for (const player of players) {
      if (!player?.position) continue;
      if (player === this.ignorePlayer) continue;
      // The dribbling force already handles the owner's foot. Do not let the
      // owner's own body capsule knock the ball away at the edge of that region.
      if (player === this.controlOwner && Math.hypot(start.x - player.position.x, start.z - player.position.z) < DRIBBLING.releaseDistance + this.radius) continue;
      const capsules = player.role === 'GK'
        ? [[0.10, Math.min(1.55, (player.height || 1.75) * 0.88), (player.radius || FIELD.playerRadius) * 0.72]]
        : [[0.08, 0.64, (player.radius || FIELD.playerRadius) * 0.52 + 0.02], [0.52, Math.min(1.42, (player.height || 1.75) * 0.82), (player.radius || FIELD.playerRadius) * 0.82]];
      for (const [bottom, top, bodyRadius] of capsules) {
        const radius = bodyRadius + this.radius;
        const t = sweptCircle(start.x, start.z, delta.x, delta.z, player.position.x, player.position.z, radius);
        if (Number.isFinite(t)) {
          const y = start.y + delta.y * t;
          if (y >= bottom - this.radius && y <= top + this.radius && t < bestT) {
            bestT = t; bestPlayer = player; _bestNormal.copy(_hitNormal);
          }
        }
        for (const y of [bottom, top]) {
          _contactPosition.set(player.position.x, y, player.position.z);
          const capT = sweptSphere(start, delta, _contactPosition, radius);
          if (capT < bestT) {
            bestT = capT; bestPlayer = player; _bestNormal.copy(_hitNormal);
          }
        }
      }
    }
    if (!bestPlayer || !Number.isFinite(bestT)) return;
    const normal = _bestNormal;
    _relativeVelocity.copy(this.velocity).sub(bestPlayer.velocity || _force.set(0, 0, 0));
    const toward = _relativeVelocity.dot(normal);
    if (toward >= 0) return;
    this.position.copy(start).addScaledVector(delta, bestT).addScaledVector(normal, 0.001);
    this.velocity.copy(bestPlayer.velocity || _force.set(0, 0, 0));
    this.velocity.addScaledVector(_relativeVelocity, 1);
    this.velocity.addScaledVector(normal, -(1 + PHYSICS.playerRestitution) * toward);
    const horizontal = Math.hypot(this.velocity.x, this.velocity.z);
    const playerSpeed = Math.hypot(bestPlayer.velocity?.x || 0, bestPlayer.velocity?.z || 0);
    const maximum = Math.min(10, Math.max(4, playerSpeed + Math.abs(toward) * 0.65 + 1));
    if (horizontal > maximum) {
      this.velocity.x *= maximum / horizontal;
      this.velocity.z *= maximum / horizontal;
    }
    this.lastTouch = bestPlayer;
    this.lastTouchTeam = bestPlayer.team;
    emit({
      type: 'playerContact', player: bestPlayer, strength: Math.abs(toward),
      restitution: PHYSICS.playerRestitution, position: this.position.clone(), normal: normal.clone(),
    });
  }

  /** Same C++ drag/Magnus/gravity model used by the live ball, not a second world. */
  predict(time, target = null) {
    const t = Math.max(0, time);
    if (this.native) {
      const result = this.native.predict(this._snapshot(), t, target);
      return target || new THREE.Vector3().fromArray(result);
    }
    const state = createPredictionState(this);
    const steps = clamp(Math.ceil(t / PHYSICS.fixedDt), 0, 720);
    const h = steps > 0 ? t / steps : 0;
    for (let index = 0; index < steps; index += 1) {
      predictionAcceleration(state, h);
      state.position.addScaledVector(state.velocity, h);
      predictionSpin(state, h);
      predictionGround(state, h);
    }
    state.position.y = Math.max(state.radius, state.position.y);
    return target ? target.copy(state.position) : state.position;
  }

  /** Time and exact goal-plane intersection, including drag and Curve/Magnus. */
  predictGoal(goalZ, maxTime = 2.5) {
    const horizon = Math.max(0.001, maxTime);
    if (this.native) {
      const result = this.native.goalIntersection(this._snapshot(), goalZ, horizon);
      return result ? { time: result.time, position: new THREE.Vector3().fromArray(result.position) } : null;
    }
    const state = createPredictionState(this);
    const steps = clamp(Math.ceil(horizon / PHYSICS.fixedDt), 1, 720);
    for (let index = 0; index < steps; index += 1) {
      state.previous.copy(state.position);
      predictionAcceleration(state, PHYSICS.fixedDt);
      state.position.addScaledVector(state.velocity, PHYSICS.fixedDt);
      predictionSpin(state, PHYSICS.fixedDt);
      const previousZ = state.previous.z;
      const nextZ = state.position.z;
      if ((previousZ - goalZ) * (nextZ - goalZ) <= 0 && Math.abs(nextZ - previousZ) > 1e-10) {
        const t = clamp((goalZ - previousZ) / (nextZ - previousZ), 0, 1);
        const position = state.previous.clone().lerp(state.position, t);
        position.y = Math.max(state.radius, position.y);
        return { time: (index + t) * PHYSICS.fixedDt, position };
      }
      predictionGround(state, PHYSICS.fixedDt);
    }
    return null;
  }

  diagnostics() {
    return {
      backend: this.backend,
      nativeRequested: this.nativeRequested,
      nativeActive: Boolean(this.native),
      fallbackReason: this.fallbackReason,
      continuousCollision: Boolean(this.native),
      nativeEnvironmentCCD: Boolean(this.native),
      playerCapsuleCCD: true,
      playerCapsuleBackend: this.native ? 'JavaScript swept adapter around native substeps' : 'JavaScript compatibility sweep',
      stateDoubles: 16,
      configDoubles: 28,
      eventStride: 8,
      sleeping: this._sleeping,
      sleepSeconds: this._sleepSeconds,
      fixedHz: Math.round(1 / PHYSICS.fixedDt),
      maxSubstepDistance: PHYSICS.maxSubstepDistance,
      ...(this.native?.diagnostics || {}),
    };
  }
}
