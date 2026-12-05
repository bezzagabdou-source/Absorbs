/**
 * ALGER HOMTI — vehicle physics.
 *
 * An arcade-but-credible bicycle model: front/rear slip, lateral grip that
 * falls off with speed, engine torque curve with gears, lean-into-corner for
 * the TMAX (motorcycles must roll), weight transfer, terrain-following with
 * suspension smoothing, and collision response against the building grid.
 */

import * as THREE from 'three';
import { clamp, damp, lerp, angleDelta } from '../core/math.js';
import { heightAt, normalAt, insideRoad } from '../world/terrain.js';
import { buildTMAX, buildTaxi, buildSedan, buildVan } from './models.js';
import { audio } from '../audio/audio.js';

const SPECS = {
  tmax: {
    kind: 'tmax',
    label: 'TMAX',
    maxSpeed: 44, // m/s ≈ 158 km/h
    accel: 13.5,
    brake: 26,
    grip: 12.5,
    turnRate: 2.35,
    leanMax: 0.62,
    mass: 210,
    wheelBase: 1.55,
    reverse: 7,
    engineKind: 'tmax',
  },
  taxi: {
    kind: 'car',
    label: 'TAXI',
    maxSpeed: 36,
    accel: 9,
    brake: 22,
    grip: 9.5,
    turnRate: 1.6,
    leanMax: 0.1,
    mass: 1150,
    wheelBase: 2.8,
    reverse: 10,
    engineKind: 'car',
  },
  sedan: {
    kind: 'car',
    label: 'SEDAN',
    maxSpeed: 41,
    accel: 11,
    brake: 24,
    grip: 10.2,
    turnRate: 1.7,
    leanMax: 0.11,
    mass: 1300,
    wheelBase: 2.9,
    reverse: 10,
    engineKind: 'car',
  },
  van: {
    kind: 'van',
    label: 'VAN',
    maxSpeed: 30,
    accel: 7,
    brake: 18,
    grip: 8.4,
    turnRate: 1.35,
    leanMax: 0.14,
    mass: 1800,
    wheelBase: 3.2,
    reverse: 8,
    engineKind: 'car',
  },
};

export class Vehicle {
  constructor(scene, world, { type = 'tmax', x = 0, z = 0, heading = 0, color } = {}) {
    this.scene = scene;
    this.world = world;
    this.spec = SPECS[type] || SPECS.tmax;
    this.type = type;
    this.kind = this.spec.engineKind;

    if (type === 'tmax') this.model = buildTMAX(color ?? 0x1b2a4a);
    else if (type === 'taxi') this.model = buildTaxi(color ?? 0xf2c400);
    else if (type === 'van') this.model = buildVan(color ?? 0xe8e6de);
    else this.model = buildSedan(color ?? 0x8a1f2b);

    this.model.position.set(x, heightAt(x, z), z);
    this.model.rotation.y = heading;
    scene.add(this.model);

    this.position = this.model.position;
    this.heading = heading;
    this.speed = 0; // forward m/s
    this.lateral = 0;
    this.steer = 0;
    this.throttle = 0;
    this.brakeInput = 0;
    this.lean = 0;
    this.pitch = 0;
    this.roll = 0;
    this.wheelSpin = 0;
    this.driver = null;
    this.gear = 1;
    this.rpm = 0.2;
    this.suspension = 0;
    this.scrapeCooldown = 0;
    this.onImpact = null;
    this.turbo = 0;
    this.hornT = 0;
  }

  get kmh() {
    return Math.abs(this.speed) * 3.6;
  }

  update(dt, input) {
    const s = this.spec;
    const maxSpeed = s.maxSpeed * (1 + this.turbo * 0.18);
    this.throttle = damp(this.throttle, input.throttle || 0, 6, dt);
    this.brakeInput = damp(this.brakeInput, input.brake || 0, 10, dt);

    // engine / brake force
    let force = 0;
    if (this.throttle > 0.02) {
      const speedRatio = clamp(this.speed / maxSpeed, 0, 1);
      const torque = (1 - Math.pow(speedRatio, 1.7)) * s.accel;
      force += torque * this.throttle;
    }
    if (this.brakeInput > 0.02) {
      if (this.speed > 0.4) force -= s.brake * this.brakeInput;
      else force -= s.accel * 0.55 * this.brakeInput; // reverse
    }
    // drag + rolling resistance
    const drag = 0.0032 * this.speed * Math.abs(this.speed) + 0.6 * Math.sign(this.speed) * (Math.abs(this.speed) > 0.1 ? 1 : 0);
    this.speed += (force - drag) * dt;
    if (Math.abs(this.speed) < 0.05 && Math.abs(this.throttle) < 0.05) this.speed = 0;
    this.speed = clamp(this.speed, -s.reverse, maxSpeed);

    // steering: reduced at speed, sign flips in reverse
    const speedFactor = 1 - clamp(Math.abs(this.speed) / (maxSpeed * 1.15), 0, 0.78);
    const targetSteer = clamp(input.steer || 0, -1, 1) * speedFactor;
    this.steer = damp(this.steer, targetSteer, 8, dt);
    if (Math.abs(this.speed) > 0.15) {
      const dir = this.speed > 0 ? 1 : -1;
      this.heading += this.steer * s.turnRate * dt * clamp(Math.abs(this.speed) / 6, 0, 1) * dir;
    }

    // bicycle lateral slip: keeps the car from turning like a turntable
    const slipTarget = -this.steer * this.speed * 0.06;
    this.lateral = damp(this.lateral, slipTarget, s.grip, dt);

    // handbrake drift
    if (input.brake > 0.5 && Math.abs(this.speed) > 8) {
      this.lateral = lerp(this.lateral, -this.steer * this.speed * 0.32, 0.25);
      this.speed *= 1 - 0.9 * dt;
    }

    // integrate position
    const fx = Math.sin(this.heading);
    const fz = Math.cos(this.heading);
    const rx = Math.cos(this.heading);
    const rz = -Math.sin(this.heading);
    this.position.x += (fx * this.speed + rx * this.lateral) * dt;
    this.position.z += (fz * this.speed + rz * this.lateral) * dt;

    // collisions against the city
    this._collide(dt);

    // terrain following + suspension
    const g = heightAt(this.position.x, this.position.z);
    this.suspension = damp(this.suspension, g, 14, dt);
    this.position.y = this.suspension;

    const n = normalAt(this.position.x, this.position.z);
    const slopePitch = Math.atan2(-(n.x * fx + n.z * fz), n.y);
    const slopeRoll = Math.atan2(n.x * rx + n.z * rz, n.y);

    // body lean: motorcycles must lean into the turn, cars just roll a little
    const leanTarget = -this.steer * clamp(Math.abs(this.speed) / s.maxSpeed, 0, 1) * s.leanMax * Math.sign(this.speed || 1);
    this.lean = damp(this.lean, this.spec.kind === 'tmax' ? leanTarget : leanTarget * 0.25, 6, dt);
    this.pitch = damp(this.pitch, slopePitch + (this.throttle > 0.5 ? -0.02 : 0) + (this.brakeInput > 0.5 ? 0.03 : 0), 8, dt);
    this.roll = damp(this.roll, slopeRoll, 8, dt);

    this.model.rotation.set(this.pitch, this.heading, this.lean + this.roll * 0.5, 'YXZ');
    if (this.spec.kind !== 'tmax') {
      // cars don't lean, they roll
      this.model.rotation.z = this.roll * 0.9;
    }
    // slight squat under acceleration
    if (this.spec.kind === 'tmax') {
      this.model.rotation.x = this.pitch + this.throttle * 0.04;
    }

    // wheel animation
    this.wheelSpin += this.speed * dt * 3.2;
    const wheels = this.model.userData.wheels || [];
    wheels.forEach((w) => {
      if (this.spec.kind === 'tmax') w.rotation.x = this.wheelSpin;
      else w.rotation.x = this.wheelSpin;
      if (this.spec.kind === 'tmax') w.rotation.z = this.steer * 0.4;
    });

    // engine audio
    if (this.driver) {
      this.rpm = clamp(0.14 + Math.abs(this.speed) / s.maxSpeed * 0.82 + this.throttle * 0.2, 0, 1);
      audio.updateEngine({ rpm: this.rpm, kind: this.kind });
      if (input.horn) audio.horn(0.2, 2600);
    }

    // exhaust / tyre particles hook
    this.scrapeCooldown = Math.max(0, this.scrapeCooldown - dt);
  }

  _collide(dt) {
    const r = this.spec.kind === 'tmax' ? 0.9 : 1.5;
    let hit = false;
    for (const c of this.world.colliders) {
      if (c.type !== 'AABB') {
        if (c.type === 'CYL') {
          const dx = this.position.x - c.x;
          const dz = this.position.z - c.z;
          const d = Math.hypot(dx, dz);
          const rr = c.radius + r;
          if (d < rr && d > 0.001) {
            const nx = dx / d;
            const nz = dz / d;
            this.position.x = c.x + nx * rr;
            this.position.z = c.z + nz * rr;
            const vn = Math.sin(this.heading) * this.speed * nx + Math.cos(this.heading) * this.speed * nz;
            if (vn < -2) hit = true;
            this.speed *= 0.35;
          }
        }
        continue;
      }
      if (this.position.y > c.height + 0.5) continue;
      const cx = clamp(this.position.x, c.minX, c.maxX);
      const cz = clamp(this.position.z, c.minZ, c.maxZ);
      const dx = this.position.x - cx;
      const dz = this.position.z - cz;
      const d2 = dx * dx + dz * dz;
      if (d2 < r * r) {
        let d = Math.sqrt(d2);
        let nx = dx;
        let nz = dz;
        if (d < 0.001) {
          nx = this.position.x - (c.minX + c.maxX) / 2;
          nz = this.position.z - (c.minZ + c.maxZ) / 2;
          const l = Math.hypot(nx, nz) || 1;
          nx /= l;
          nz /= l;
          d = 0;
        } else {
          nx /= d;
          nz /= d;
        }
        const push = r - d;
        this.position.x += nx * push;
        this.position.z += nz * push;
        // kill velocity into the wall
        const vx = Math.sin(this.heading) * this.speed;
        const vz = Math.cos(this.heading) * this.speed;
        const vn = vx * nx + vz * nz;
        if (vn < 0) {
          this.speed *= 0.45;
          if (vn < -6) {
            hit = true;
          }
        }
      }
    }
    // world bounds
    const lim = 308;
    if (this.position.x < -lim) this.position.x = -lim;
    if (this.position.x > lim) this.position.x = lim;
    if (this.position.z > lim) this.position.z = lim;
    if (this.position.z < -130) {
      this.position.z = -130;
      this.speed *= 0.5;
    }
    if (hit && this.scrapeCooldown <= 0) {
      this.scrapeCooldown = 0.45;
      audio.impact(clamp(Math.abs(this.speed) / 18, 0.3, 1.2));
      this.onImpact?.(this.position.clone(), Math.abs(this.speed));
    }
  }

  serialize() {
    return { type: this.type, x: this.position.x, z: this.position.z, heading: this.heading, color: this.model.children[0]?.material?.color?.getHex?.() };
  }
}
