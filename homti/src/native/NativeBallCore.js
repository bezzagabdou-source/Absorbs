import {
  NATIVE_PHYSICS_BASE64,
  NATIVE_PHYSICS_SHA256,
  NATIVE_PHYSICS_SOURCE_SHA256,
  NATIVE_PHYSICS_VERSION,
} from './physics-binary.js';

const STATE_DOUBLES = 16;
const CONFIG_DOUBLES = 28;
const EVENT_STRIDE = 8;
const MAX_EVENTS = 16;
const FLAG_GOAL = 1;
const FLAG_OUT = 2;
const FLAG_NET = 4;

export const NATIVE_ABI = Object.freeze({
  stateDoubles: STATE_DOUBLES,
  configDoubles: CONFIG_DOUBLES,
  eventStride: EVENT_STRIDE,
  maxEvents: MAX_EVENTS,
  configNames: Object.freeze([
    'gravity', 'airDensity', 'dragCoefficient', 'dragScale', 'magnusScale',
    'groundRestitution', 'postRestitution', 'grassFriction', 'asphaltFriction',
    'rollingResistance', 'spinDamping', 'maxBallSpeed', 'halfWidth', 'halfLength',
    'goalWidth', 'goalHeight', 'postRadius', 'netDepth', 'netRestitution', 'netDamping',
    'moisture', 'fixedDt', 'lowSpeedRestitution', 'sleepSpeed', 'sleepSpin', 'sleepTime',
    'maxSubstepDistance', 'spinDrag',
  ]),
});

function decodeBase64(base64) {
  const binary = atob(base64);
  const bytes = new Uint8Array(binary.length);
  for (let index = 0; index < binary.length; index += 1) bytes[index] = binary.charCodeAt(index);
  return bytes;
}

function align8(value) {
  return Math.ceil(value / 8) * 8;
}

/**
 * Synchronous ABI around the original C++17 football core; the module and
 * scratch buffers are reused rather than recompiling or fetching per step.
 * The small Wasm binary is bundled locally, so Android WebView needs no network,
 * compiler, WASI shim, or asynchronous fetch before a match can start.
 */
export class NativeBallCore {
  constructor(field, physics) {
    this.bytes = decodeBase64(NATIVE_PHYSICS_BASE64);
    this.module = new WebAssembly.Module(this.bytes);
    this.instance = new WebAssembly.Instance(this.module, {});
    this.exports = this.instance.exports;
    if (this.exports.homti_version() !== NATIVE_PHYSICS_VERSION) throw new Error('Native physics version mismatch');
    const memory = this.exports.memory;
    // Reserve fresh pages after the module's existing memory instead of
    // writing past __heap_base, which could overlap compiler-managed data.
    this.statePointer = align8(memory.buffer.byteLength);
    this.configPointer = this.statePointer + STATE_DOUBLES * 8;
    this.eventPointer = this.configPointer + CONFIG_DOUBLES * 8;
    this.predictPointer = this.eventPointer + MAX_EVENTS * EVENT_STRIDE * 8;
    this.intersectionPointer = this.predictPointer + 3 * 8;
    const required = this.intersectionPointer + 3 * 8;
    const missing = Math.max(0, required - memory.buffer.byteLength);
    if (missing) memory.grow(Math.ceil(missing / 65536));
    this.state = new Float64Array(memory.buffer, this.statePointer, STATE_DOUBLES);
    this.config = new Float64Array(memory.buffer, this.configPointer, CONFIG_DOUBLES);
    this.events = new Float64Array(memory.buffer, this.eventPointer, MAX_EVENTS * EVENT_STRIDE);
    this.out = new Float64Array(memory.buffer, this.predictPointer, 3);
    this.intersection = new Float64Array(memory.buffer, this.intersectionPointer, 3);
    this._writeConfig(field, physics);
    this.diagnostics = Object.freeze({
      backend: 'C++17 / WebAssembly',
      version: NATIVE_PHYSICS_VERSION,
      bytes: this.bytes.length,
      sha256: NATIVE_PHYSICS_SHA256,
      sourceSha256: NATIVE_PHYSICS_SOURCE_SHA256,
    });
  }

  _writeConfig(field, p) {
    const values = [
      p.gravity, p.airDensity, p.dragCoefficient, p.dragScale, p.magnusScale,
      p.groundRestitution, p.postRestitution, p.grassFriction, p.asphaltFriction,
      p.rollingResistance, p.spinDamping, p.maxBallSpeed,
      field.halfWidth, field.halfLength, field.goalWidth, field.goalHeight,
      field.postRadius, p.netDepth, p.netRestitution, p.netDamping,
      p.moisture, p.fixedDt,
      p.lowSpeedRestitution, p.sleepSpeed, p.sleepSpin, p.sleepTime,
      p.maxSubstepDistance, p.spinDrag,
    ];
    if (values.length !== CONFIG_DOUBLES || values.some((value) => !Number.isFinite(value))) {
      throw new Error('Invalid native physics configuration');
    }
    this.config.set(values);
  }

  writeState(snapshot) {
    this.state.set(snapshot.position, 0);
    this.state.set(snapshot.previous, 3);
    this.state.set(snapshot.velocity, 6);
    this.state.set(snapshot.spin, 9);
    this.state[12] = snapshot.radius;
    this.state[13] = snapshot.mass;
    this.state[14] = (snapshot.goalPending ? FLAG_GOAL : 0)
      | (snapshot.outPending ? FLAG_OUT : 0)
      | (snapshot.inNet ? FLAG_NET : 0);
    this.state[15] = snapshot.surface === 1 || snapshot.surface === 'grass' ? 1
      : snapshot.surface === 2 || snapshot.surface === 'asphalt' ? 2 : 0;
  }

  readState() {
    return {
      position: Array.from(this.state.slice(0, 3)),
      previous: Array.from(this.state.slice(3, 6)),
      velocity: Array.from(this.state.slice(6, 9)),
      spin: Array.from(this.state.slice(9, 12)),
      radius: this.state[12],
      mass: this.state[13],
      goalPending: (this.state[14] & FLAG_GOAL) !== 0,
      outPending: (this.state[14] & FLAG_OUT) !== 0,
      inNet: (this.state[14] & FLAG_NET) !== 0,
      surface: this.state[15] === 1 ? 'grass' : this.state[15] === 2 ? 'asphalt' : 'air',
    };
  }

  reset(snapshot, x, z) {
    this.writeState(snapshot);
    this.exports.homti_reset(this.statePointer, x, z);
    return this.readState();
  }

  kick(snapshot, { direction, speed, loft, curve, backspin, maxSpeed }) {
    this.writeState(snapshot);
    this.exports.homti_kick(
      this.statePointer, direction.x, direction.z, speed, loft, curve, backspin, maxSpeed,
    );
    return this.readState();
  }

  step(snapshot, dt) {
    this.writeState(snapshot);
    const count = Math.min(MAX_EVENTS, Math.max(0, this.exports.homti_step(this.statePointer, this.configPointer, dt, this.eventPointer)));
    const state = this.readState();
    const events = [];
    for (let index = 0; index < count; index += 1) {
      const offset = index * EVENT_STRIDE;
      const typeCode = this.events[offset];
      const a = this.events[offset + 1];
      const b = this.events[offset + 2];
      const position = Array.from(this.events.slice(offset + 3, offset + 6));
      const strength = this.events[offset + 6];
      if (typeCode === 1) events.push({ type: 'bounce', position, strength });
      else if (typeCode === 2) events.push({ type: 'post', side: a, position, strength });
      else if (typeCode === 3) events.push({ type: 'crossbar', side: a, position, strength });
      else if (typeCode === 4) events.push({ type: 'goal', scoringTeam: a, side: b, position });
      else if (typeCode === 5) events.push({ type: 'out', outX: a !== 0, outZ: b !== 0, position });
      else if (typeCode === 6) events.push({ type: 'net', side: a, position, strength });
    }
    return { state, events };
  }

  predict(snapshot, time, target = null) {
    this.writeState(snapshot);
    this.exports.homti_predict(this.statePointer, this.configPointer, Math.max(0, time), this.predictPointer);
    return target ? target.fromArray(this.out) : Array.from(this.out);
  }

  goalIntersection(snapshot, goalZ, maxTime = 2.5) {
    this.writeState(snapshot);
    const time = this.exports.homti_goal_intersection(
      this.statePointer, this.configPointer, goalZ, Math.max(0.001, maxTime), this.intersectionPointer,
    );
    return time >= 0 ? { time, position: Array.from(this.intersection) } : null;
  }
}

export function createNativeBallCore(field, physics, onFallback = null) {
  const unavailable = (reason) => {
    if (onFallback) onFallback(reason);
    return null;
  };
  if (typeof WebAssembly !== 'object') return unavailable('WebAssembly is unavailable in this runtime');
  if (typeof atob !== 'function') return unavailable('Base64 decoding is unavailable in this runtime');
  try {
    return new NativeBallCore(field, physics);
  } catch (error) {
    const reason = error instanceof Error ? error.message : String(error);
    console.warn(`HOMTI native physics unavailable (${reason}); using the labelled JavaScript compatibility fallback.`);
    return unavailable(reason);
  }
}
