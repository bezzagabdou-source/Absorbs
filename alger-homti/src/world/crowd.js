/**
 * ALGER HOMTI — crowd system.
 * Fills the Casbah steps, the café, the market and the Corniche with animated
 * pedestrians that walk, idle, gesture, smoke, watch the hero and dodge him.
 */

import * as THREE from 'three';
import { heightAt } from '../world/terrain.js';
import { buildPedestrian } from '../entities/models.js';
import { rng, clamp, damp, angleDelta } from '../core/math.js';

const ZONES = [
  { x: -104, z: 24, r: 24, w: 5, name: 'cafe' },
  { x: -26, z: 24, r: 22, w: 5, name: 'market' },
  { x: -64, z: 30, r: 46, w: 4, name: 'avenue' },
  { x: -8, z: -8, r: 30, w: 3, name: 'centre' },
  { x: 140, z: 4, r: 20, w: 2, name: 'mosque' },
  { x: 150, z: 26, r: 24, w: 2, name: 'casbah-steps' },
  { x: -176, z: 196, r: 44, w: 2, name: 'maqam' },
  { x: 0, z: -108, r: 44, w: 2, name: 'corniche' },
];

export class Crowd {
  constructor(scene, world, preset) {
    this.scene = scene;
    this.world = world;
    this.group = new THREE.Group();
    this.group.name = 'crowd';
    scene.add(this.group);
    this.people = [];
    const count = Math.max(4, Math.round(34 * (preset.pedestrians || 0.6)));
    const r = rng(9182);
    const totalW = ZONES.reduce((a, z) => a + z.w, 0);

    for (let i = 0; i < count; i++) {
      let pickW = r() * totalW;
      let zone = ZONES[0];
      for (const z of ZONES) {
        pickW -= z.w;
        if (pickW <= 0) {
          zone = z;
          break;
        }
      }
      const a = r() * Math.PI * 2;
      const rad = Math.sqrt(r()) * zone.r;
      const x = zone.x + Math.cos(a) * rad;
      const z = zone.z + Math.sin(a) * rad;
      const model = buildPedestrian(i + 1);
      model.position.set(x, heightAt(x, z), z);
      model.rotation.y = r() * Math.PI * 2;
      this.group.add(model);
      this.people.push({
        model,
        parts: model.userData.parts,
        homeX: x,
        homeZ: z,
        zone,
        heading: model.rotation.y,
        speed: 0,
        phase: r() * 10,
        state: r() > 0.35 ? 'walk' : 'idle',
        timer: 1 + r() * 5,
        mood: r(),
        talkT: 0,
      });
    }
    this._t = 0;
  }

  update(dt, playerPos) {
    this._t += dt;
    const t = this._t;
    for (const p of this.people) {
      p.timer -= dt;
      if (p.timer <= 0) {
        p.timer = 2.6 + Math.random() * 6;
        p.state = Math.random() > 0.32 ? 'walk' : 'idle';
        if (Math.random() > 0.5) p.heading += (Math.random() - 0.5) * 3.6;
      }

      // step aside for the hero
      if (playerPos) {
        const dx = p.model.position.x - playerPos.x;
        const dz = p.model.position.z - playerPos.z;
        const d2 = dx * dx + dz * dz;
        if (d2 < 4.2 && d2 > 0.02) {
          p.heading = Math.atan2(dx, dz);
          p.state = 'walk';
          p.speed = Math.max(p.speed, 1.6);
        }
      }

      if (p.state === 'walk') {
        p.speed = damp(p.speed, p.mood > 0.8 ? 1.7 : 1.25, 5, dt);
        p.model.position.x += Math.sin(p.heading) * p.speed * dt;
        p.model.position.z += Math.cos(p.heading) * p.speed * dt;
        p.phase += dt * (5.2 + p.speed);
        const away = Math.hypot(p.model.position.x - p.homeX, p.model.position.z - p.homeZ);
        if (away > p.zone.r * 1.25) {
          p.heading = Math.atan2(p.homeX - p.model.position.x, p.homeZ - p.model.position.z);
        }
      } else {
        p.speed = damp(p.speed, 0, 7, dt);
        p.phase = damp(p.phase, Math.round(p.phase / Math.PI) * Math.PI, 5, dt);
      }

      p.model.position.y = heightAt(p.model.position.x, p.model.position.z);
      p.model.rotation.y = damp(p.model.rotation.y, p.heading, 6, dt);

      const swing = Math.sin(p.phase) * clamp(p.speed / 1.4, 0, 1);
      const parts = p.parts;
      if (!parts) continue;
      parts.legs[0].hip.rotation.x = swing * 0.7;
      parts.legs[1].hip.rotation.x = -swing * 0.7;
      parts.legs[0].knee.rotation.x = Math.max(0, -swing) * 0.95;
      parts.legs[1].knee.rotation.x = Math.max(0, swing) * 0.95;
      parts.arms[0].shoulder.rotation.x = -swing * 0.5;
      parts.arms[1].shoulder.rotation.x = swing * 0.5;
      parts.arms[0].elbow.rotation.x = 0.22 + Math.abs(swing) * 0.25;
      parts.arms[1].elbow.rotation.x = 0.22 + Math.abs(swing) * 0.25;
      parts.torso.position.y = Math.sin(p.phase * 2) * 0.014;
      parts.torso.rotation.x = damp(parts.torso.rotation.x, clamp(p.speed * 0.03, 0, 0.12), 4, dt);

      if (p.state === 'idle') {
        // idle gesturing: some on the phone, some chatting, one smoking
        if (p.mood < 0.3) {
          parts.arms[1].shoulder.rotation.x = -0.62;
          parts.arms[1].elbow.rotation.x = 1.45;
          parts.head.rotation.x = -0.28;
        } else if (p.mood < 0.55) {
          parts.arms[0].shoulder.rotation.x = -0.4 + Math.sin(t * 1.4 + p.phase) * 0.18;
          parts.arms[0].elbow.rotation.x = 1.1 + Math.sin(t * 1.1) * 0.2;
          parts.head.rotation.y = Math.sin(t * 0.8 + p.phase) * 0.3;
        }
      }

      if (playerPos) {
        const dx = playerPos.x - p.model.position.x;
        const dz = playerPos.z - p.model.position.z;
        const d = Math.hypot(dx, dz);
        if (d < 10) {
          const want = Math.atan2(dx, dz) - p.model.rotation.y;
          const wrapped = Math.atan2(Math.sin(want), Math.cos(want));
          parts.head.rotation.y = damp(parts.head.rotation.y, clamp(wrapped, -0.75, 0.75), 4, dt);
        } else {
          parts.head.rotation.y = damp(parts.head.rotation.y, Math.sin(t * 0.5 + p.phase) * 0.22, 3, dt);
        }
      }
    }
  }
}
