/**
 * ALGER HOMTI — traffic + crowd systems.
 *
 * Traffic is a lane-graph of parked-free "roamers": cars and scooters follow the
 * road graph, slow at junctions, honk when the player cuts them off, and wrap
 * around so the city never empties. Crowd fills the café, the market, the
 * Casbah steps and the Corniche with animated pedestrians.
 */

import * as THREE from 'three';
import { heightAt, ROAD_SEGMENTS, ROADS } from './terrain.js';
import { Vehicle } from '../entities/vehicle.js';
import { buildPedestrian } from '../entities/models.js';
import { damp, clamp, rng } from '../core/math.js';

const CAR_COLORS = [0x8a1f2b, 0x22364f, 0xdcdcd2, 0x4a6b52, 0x1e1e22, 0xb0b6bd, 0xd8c592, 0x5c2a26, 0x2b4a6b];

/* ================================================================== TRAFFIC */

export function buildTraffic(scene, world, preset) {
  const group = new THREE.Group();
  group.name = 'traffic';
  scene.add(group);

  const count = Math.max(3, Math.round(11 * (preset.traffic || 0.6)));
  const routes = [];
  for (const r of ROADS) {
    if (r.id.startsWith('maq') || r.id.startsWith('cas')) continue;
    routes.push({ id: r.id, axis: r.dir, at: r.at, from: r.from, to: r.to, width: r.width });
  }

  const r = rng(2024);
  const vehicles = [];
  for (let i = 0; i < count; i++) {
    const route = routes[Math.floor(r() * routes.length)];
    const layout = new THREE.Vector3(randomLayout()) || 1;
    const type = r() < 0.16 ? 'tmax' : r() < 0.42 ? 'taxi' : r() < 0.86 ? 'sedan' : 'van';
    const lane = (r() > 0.5 ? 1 : -1) * (route.width * 0.24);
    const t = r();
    const x = route.axis === 'x' ? route.from + t * (route.to - route.from) : route.at + lane;
    const z = route.axis === 'x' ? route.at + lane : route.from + t * (route.to - route.from);
    const heading = route.axis === 'x' ? Math.PI / 2 : 0;
    const v = new Vehicle(scene, world, {
      type,
      x,
      z,
      heading,
      color: type === 'taxi' ? 0xf2c400 : CAR_COLORS[Math.floor(r() * CAR_COLORS.length)],
    });
    v.ai = {
      route,
      lane,
      dir: r() > 0.5 ? 1 : -1,
      cruise: 7 + r() * 7,
      pause: 0,
      honk: 0,
    };
    vehicles.push(v);
  }

  const system = {
    group,
    vehicles,
    update(dt) {
      for (const v of vehicles) {
        const ai = v.ai;
        const rt = ai.route;
        // how far along the route are we?
        const along = rt.axis === 'x' ? v.position.x : v.position.z;
        const lo = Math.min(rt.from, rt.to);
        const hi = Math.max(rt.from, rt.to);
        const lat = rt.axis === 'x' ? v.position.z - rt.at : v.position.x - rt.at;

        let target = ai.cruise;
        if (ai.pause > 0) target = 0;

        const fwd = v.speed > 0 ? 1 : -1;
        const dirSel = v.speed === 0 ? ai.dir : fwd || ai.dir;

        // steer back into the lane (P-controller, gentle)
        const steer = clamp(-lat * 0.22, -0.7, 0.7);
        const throttle = v.speed < target ? 0.75 : 0.05;
        const brake = v.speed > target + 2.5 ? 0.6 : 0;

        v.update(dt, { throttle, brake: Math.max(brake, ai.pause > 0 ? 0.9 : 0), steer, horn: false });
        v.ai.hornTimer = (v.ai.hornTimer || 0) - dt;

        // wrap at route ends
        if (along > hi + 6 || along < lo - 6) {
          const t = 0.05 + Math.random() * 0.9;
          if (rt.axis === 'x') {
            v.position.x = rt.from + t * (rt.to - rt.from);
            v.position.z = rt.at + ai.lane;
            v.heading = ai.dir > 0 ? Math.PI / 2 : -Math.PI / 2;
          } else {
            v.position.z = rt.from + t * (rt.to - rt.from);
            v.position.x = rt.at + ai.lane;
            v.heading = ai.dir > 0 ? 0 : Math.PI;
          }
          v.speed = 2;
        }
        ai.pause = Math.max(0, ai.pause - dt);
        if (Math.random() < 0.0012) ai.pause = 1.6;
        // wrap if the player left us in the sea
        if (v.position.z < -124) v.position.z = -120;
      }
    },
  };
  return system;
}

function randomLayout() {
  return 0;
}

/* =================================================================== CROWD */

export function createCrowd(scene, world, preset, spots = []) {
  const group = new THREE.Group();
  group.name = 'crowd';
  scene.add(group);

  const count = Math.max(6, Math.round(30 * (preset.pedestrians || 0.6)));
  const zones = [
    { x: -104, z: 24, r: 22, weight: 4 }, // café plaza
    { x: -26, z: 24, r: 20, weight: 4 }, // market
    { x: -64, z: 30, r: 40, weight: 3 }, // main avenue
    { x: 140, z: 6, r: 22, weight: 2 }, // mosque
    { x: 148, z: 20, r: 26, weight: 2 }, // casbah steps
    { x: -176, z: 200, r: 40, weight: 2 }, // memorial
    { x: 0, z: -112, r: 40, weight: 2 }, // corniche
    { x: -8, z: -8, r: 28, weight: 2 },
  ];
  const totalW = zones.reduce((a, z) => a + z.weight, 0);
  const r = rng(5566);
  const people = [];

  for (let i = 0; i < count; i++) {
    const model = buildPedestrian(i + 1);
    let pick = r() * totalW;
    let zone = zones[0];
    for (const z of zones) {
      pick -= z.weight;
      if (pick <= 0) {
        zone = z;
        break;
      }
    }
    const a = r() * Math.PI * 2;
    const rad = Math.sqrt(r()) * zone.r;
    const x = zone.x + Math.cos(a) * rad;
    const z2 = zone.z + Math.sin(a) * rad;
    model.position.set(x, heightAt(x, z2), z2);
    model.rotation.y = r() * 6.28;
    group.add(model);
    people.push({
      model,
      parts: model.userData.parts,
      homeX: x,
      homeZ: z2,
      zone,
      heading: model.rotation.y,
      speed: 0,
      phase: r() * 10,
      basePhase: 0,
      state: r() > 0.4 ? 'walk' : 'idle',
      timer: r() * 4,
      sit: r() > 0.82,
      seatY: heightAt(x, z2),
      bubble: 0,
    });
  }

  const system = {
    group,
    people,
    update(dt, playerPos) {
      const t = performance.now() / 1000;
      for (const p of people) {
        p.timer -= dt;
        if (p.timer <= 0) {
          p.timer = 2.5 + Math.random() * 6;
          if (Math.random() > 0.3) p.state = 'walk';
          else p.state = 'idle';
          if (Math.random() > 0.55) p.heading += (Math.random() - 0.5) * 3.4;
        }
        if (playerPos) {
          const dx = p.model.position.x - playerPos.x;
          const dz = p.model.position.z - playerPos.z;
          const d2 = dx * dx + dz * dz;
          if (d2 < 3.2 && d2 > 0.04) {
            p.heading = Math.atan2(dx, dz);
            p.state = 'walk';
            p.speed = 1.9;
          }
        }
        if (p.state === 'walk') {
          p.speed = damp(p.speed, 1.32, 5, dt);
          p.model.position.x += Math.sin(p.heading) * p.speed * dt;
          p.model.position.z += Math.cos(p.heading) * p.speed * dt;
          const away = Math.hypot(p.model.position.x - p.homeX, p.model.position.z - p.homeZ);
          if (away > p.zone.r * 1.2) {
            p.heading = Math.atan2(p.homeX - p.model.position.x, p.homeZ - p.model.position.z);
          }
          p.phase += dt * (5.6 + p.speed);
        } else {
          p.speed = damp(p.speed, 0, 7, dt);
          // shuffle in place
          p.phase = damp(p.phase, Math.round(p.phase / Math.PI) * Math.PI, 5, dt);
        }
        p.model.position.y = heightAt(p.model.position.x, p.model.position.z);
        p.model.rotation.y = damp(p.model.rotation.y, p.heading, 6, dt);
        const swing = Math.sin(p.phase) * clamp(p.speed / 1.4, 0, 1);
        const parts = p.parts;
        if (parts) {
          parts.legs[0].hip.rotation.x = swing * 0.72;
          parts.legs[1].hip.rotation.x = -swing * 0.72;
          parts.legs[0].knee.rotation.x = Math.max(0, -swing) * 0.95;
          parts.legs[1].knee.rotation.x = Math.max(0, swing) * 0.95;
          parts.arms[0].shoulder.rotation.x = -swing * 0.5;
          parts.arms[1].shoulder.rotation.x = swing * 0.5;
          parts.arms[0].elbow.rotation.x = 0.2 + Math.abs(swing) * 0.3;
          parts.arms[1].elbow.rotation.x = 0.2 + Math.abs(swing) * 0.3;
          parts.torso.position.y = Math.sin(p.phase * 2) * 0.014;
          // idle gesturing / phone holding
          if (p.state === 'idle') {
            parts.arms[1].shoulder.rotation.x = -0.55 + Math.sin(t * 0.9 + p.phase) * 0.1;
            parts.arms[1].elbow.rotation.x = 1.3;
          }
          // head turn to watch the player walk past
          if (playerPos) {
            const dx = playerPos.x - p.model.position.x;
            const dz = playerPos.z - p.model.position.z;
            const d = Math.hypot(dx, dz);
            if (d < 9) {
              const want = Math.atan2(dx, dz) - p.model.rotation.y;
              const wrapped = Math.atan2(Math.sin(want), Math.cos(want));
              parts.head.rotation.y = damp(parts.head.rotation.y, clamp(wrapped, -0.7, 0.7), 4, dt);
            } else {
              parts.head.rotation.y = damp(parts.head.rotation.y, Math.sin(t * 0.5 + p.phase) * 0.2, 3, dt);
            }
          }
        }
      }
    },
  };
  return system;
}
