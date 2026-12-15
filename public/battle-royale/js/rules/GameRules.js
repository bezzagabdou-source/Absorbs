import * as THREE from 'three';
import {
  MATCH_STATE, ZONE_PHASES, GULAG_CENTER, WATER_LEVEL, TOTAL_PARTICIPANTS,
} from '../core/Constants.js';
import { clamp, lerp, SeededRNG } from '../core/MathUtils.js';
import { terrainMath } from '../world/TerrainMath.js';

/**
 * Complete Battle Royale match orchestrator:
 * - State machine (menu -> plane -> freefall -> parachute -> active -> gulag -> spectate -> victory/defeat)
 * - Cargo plane flyover with visible flight path, speed-controlled freefall/dive/glide, parachute canopy control
 * - 7-phase shrinking safe zone with visible glowing blue cylindrical gas wall & increasing DPS
 * - Scheduled Cargo Supply Drops via parachute crate
 * - Gulag 1v1 second-chance duel arena & respawn by parachute
 * - Optional Contracts (Bounty, Scavenger, Recon) + Cash rewards + UAV sweeps
 * - Kill feed, damage numbers, match stats summary
 */
export class GameRules {
  constructor(scene, camera, loot, audio, events) {
    this.scene = scene;
    this.camera = camera;
    this.loot = loot;
    this.audio = audio;
    this.events = events;

    this.state = MATCH_STATE.MENU;
    this.rng = new SeededRNG(0x5AFEC14C);
    this.matchTime = 0;
    this.gulagUsed = false;
    this.gulagEnabled = true;
    this.contractsEnabled = true;
    this.gulagTimer = 0;
    this.gulagOpponent = null;

    // Cargo plane + flight path
    this.flightPath = { ax: -1800, az: -900, bx: 1800, bz: 900 };
    this.planeT = 0;
    this.planeMesh = this._buildPlaneMesh();
    this.planeMesh.visible = false;
    this.scene.add(this.planeMesh);

    // Visible safe-zone blue gas wall cylinder
    this.zone = {
      phaseIdx: 0,
      cx: 0, cz: 0, radius: 1950,
      startCx: 0, startCz: 0, startRadius: 1950,
      nextCx: 0, nextCz: 0, nextRadius: ZONE_PHASES[0].radius,
      closing: false,
      timer: ZONE_PHASES[0].waitTime,
      dps: ZONE_PHASES[0].dps,
    };
    const wallGeo = new THREE.CylinderGeometry(1, 1, 240, 64, 1, true);
    this.zoneWallMat = new THREE.MeshBasicMaterial({
      color: 0x0ea5e9,
      transparent: true,
      opacity: 0.28,
      side: THREE.DoubleSide,
      depthWrite: false,
    });
    this.zoneWall = new THREE.Mesh(wallGeo, this.zoneWallMat);
    this.zoneWall.position.y = 85;
    this.zoneWall.visible = false;
    this.scene.add(this.zoneWall);

    // Supply drop & UAV timers
    this.supplyTimer = 45;
    this.uavTimer = 0;

    // Kill feed & floating notifications
    this.killFeed = [];
    this.contract = null; // { type: 'bounty'|'scavenger'|'recon', label, timer, target?, reward }
    this.matchStats = { kills: 0, damage: 0, shotsFired: 0, shotsHit: 0, survived: 0, placement: TOTAL_PARTICIPANTS };
    this.ping = null;
  }

  _buildPlaneMesh() {
    const g = new THREE.Group();
    const mat = new THREE.MeshStandardMaterial({ color: 0x4b5563, metalness: 0.55, roughness: 0.5 });
    const fus = new THREE.Mesh(new THREE.BoxGeometry(4.2, 4.0, 22), mat);
    g.add(fus);
    const wing = new THREE.Mesh(new THREE.BoxGeometry(28, 0.7, 4.8), mat);
    wing.position.set(0, 1.4, 1.5);
    g.add(wing);
    const tail = new THREE.Mesh(new THREE.BoxGeometry(10, 0.6, 2.8), mat);
    tail.position.set(0, 1.2, -9.8);
    g.add(tail);
    const fin = new THREE.Mesh(new THREE.BoxGeometry(0.6, 5.2, 3.2), mat);
    fin.position.set(0, 3.4, -9.6);
    g.add(fin);
    // Navigation strobe lights
    const red = new THREE.Mesh(new THREE.SphereGeometry(0.45, 6, 6), new THREE.MeshBasicMaterial({ color: 0xff2222 }));
    red.position.set(-14, 1.4, 1.5);
    const grn = new THREE.Mesh(new THREE.SphereGeometry(0.45, 6, 6), new THREE.MeshBasicMaterial({ color: 0x22ff55 }));
    grn.position.set(14, 1.4, 1.5);
    g.add(red, grn);
    return g;
  }

  startMatch(player, options = {}) {
    this.rng = new SeededRNG(Date.now() & 0xffffffff);
    this.gulagEnabled = options.gulagEnabled !== false;
    this.contractsEnabled = options.contractsEnabled !== false;
    this.gulagUsed = false;
    this.gulagOpponent = null;
    this.matchTime = 0;
    this.supplyTimer = 42;
    this.uavTimer = 0;
    this.killFeed.length = 0;
    this.ping = null;
    this.matchStats = { kills: 0, damage: 0, shotsFired: 0, shotsHit: 0, survived: 0, placement: TOTAL_PARTICIPANTS };

    // Random diagonal cargo plane flight path crossing the 4km island
    const ang = this.rng.range(0, Math.PI * 2);
    const dist = 1750;
    this.flightPath = {
      ax: -Math.cos(ang) * dist,
      az: -Math.sin(ang) * dist,
      bx: Math.cos(ang) * dist,
      bz: Math.sin(ang) * dist,
    };
    this.planeT = 0.08;
    this.planeMesh.visible = true;

    // Initialize 7-phase safe zone
    const first = ZONE_PHASES[0];
    this.zone = {
      phaseIdx: 0,
      cx: 0, cz: 0, radius: 1950,
      startCx: 0, startCz: 0, startRadius: 1950,
      nextCx: this.rng.range(-360, 360),
      nextCz: this.rng.range(-360, 360),
      nextRadius: first.radius,
      closing: false,
      timer: first.waitTime,
      dps: first.dps,
    };
    this.zoneWall.visible = true;
    this._syncZoneMesh();

    // Place player on cargo plane
    player.alive = true;
    player.hp = 100;
    player.armor = 100;
    player.x = lerp(this.flightPath.ax, this.flightPath.bx, this.planeT);
    player.y = 265;
    player.z = lerp(this.flightPath.az, this.flightPath.bz, this.planeT);
    player.vx = 0; player.vy = 0; player.vz = 0;
    player.yaw = Math.atan2(-(this.flightPath.bx - this.flightPath.ax), -(this.flightPath.bz - this.flightPath.az));
    player.pitch = -0.35;

    if (this.contractsEnabled) {
      this.contract = { type: 'recon', label: 'Eliminate 2 Hostiles', progress: 0, goal: 2, reward: 2500, done: false };
    } else {
      this.contract = null;
    }

    this.state = MATCH_STATE.PLANE;
  }

  _syncZoneMesh() {
    this.zoneWall.position.set(this.zone.cx, 85, this.zone.cz);
    const r = Math.max(0.5, this.zone.radius);
    this.zoneWall.scale.set(r, 1, r);
  }

  jumpFromPlane(player) {
    if (this.state !== MATCH_STATE.PLANE) return;
    this.state = MATCH_STATE.FREEFALL;
    this.planeMesh.visible = false;
    player.vy = -22;
  }

  deployParachute(player) {
    if (this.state !== MATCH_STATE.FREEFALL) return;
    this.state = MATCH_STATE.PARACHUTE;
    player.vy = -6.5;
  }

  addKillFeed(killerName, victimName, weaponName, isHeadshot = false) {
    this.killFeed.unshift({
      killer: killerName,
      victim: victimName,
      weapon: weaponName,
      hs: isHeadshot,
      life: 7.0,
    });
    if (this.killFeed.length > 6) this.killFeed.pop();
  }

  sendPlayerToGulag(player, bots) {
    this.gulagUsed = true;
    this.state = MATCH_STATE.GULAG;
    this.gulagTimer = 45;
    player.alive = true;
    player.hp = 100;
    player.armor = 50;
    player.x = GULAG_CENTER.x;
    player.y = GULAG_CENTER.y + 0.1;
    player.z = GULAG_CENTER.z + 16;
    player.yaw = 0;
    player.pitch = 0;

    // Grab an available bot to serve as 1v1 Gulag opponent
    const opp = bots.find((b) => !b.alive) || bots[bots.length - 1];
    if (opp) {
      opp.alive = true;
      opp.hp = 100;
      opp.armor = 0;
      opp.x = GULAG_CENTER.x;
      opp.y = GULAG_CENTER.y + 0.1;
      opp.z = GULAG_CENTER.z - 16;
      opp.yaw = Math.PI;
      opp.target = player;
      opp.parachuting = false;
      opp.model.root.visible = true;
      this.gulagOpponent = opp;
    }
  }

  redeployFromGulag(player) {
    this.state = MATCH_STATE.PARACHUTE;
    player.hp = 100;
    player.armor = 50;
    player.x = this.zone.cx + this.rng.range(-120, 120);
    player.z = this.zone.cz + this.rng.range(-120, 120);
    player.y = 185;
    player.vy = -6.5;
    this.gulagOpponent = null;
  }

  update(dt, player, input, aliveBots, bots) {
    if (this.state === MATCH_STATE.MENU || this.state === MATCH_STATE.VICTORY || this.state === MATCH_STATE.DEFEAT) {
      return;
    }

    this.matchTime += dt;
    this.matchStats.survived = Math.round(this.matchTime);
    if (this.uavTimer > 0) this.uavTimer = Math.max(0, this.uavTimer - dt);

    // Decay kill feed entries
    for (let i = this.killFeed.length - 1; i >= 0; i--) {
      this.killFeed[i].life -= dt;
      if (this.killFeed[i].life <= 0) this.killFeed.splice(i, 1);
    }

    // ── Plane / Freefall / Parachute ──────────────────────────────────
    if (this.state === MATCH_STATE.PLANE) {
      this.planeT += dt * 0.036;
      const px = lerp(this.flightPath.ax, this.flightPath.bx, this.planeT);
      const pz = lerp(this.flightPath.az, this.flightPath.bz, this.planeT);
      const py = 265;
      const planeYaw = Math.atan2(-(this.flightPath.bx - this.flightPath.ax), -(this.flightPath.bz - this.flightPath.az));
      this.planeMesh.position.set(px, py, pz);
      this.planeMesh.rotation.y = planeYaw;
      player.x = px; player.y = py; player.z = pz;

      // Orbiting external chase camera behind cargo plane
      const { dx, dy } = input.consumeLookDelta();
      player.yaw -= dx;
      player.pitch = clamp(player.pitch - dy, -1.2, 0.2);
      this.camera.position.set(px + Math.sin(player.yaw) * 26, py + 9, pz + Math.cos(player.yaw) * 26);
      this.camera.lookAt(px, py, pz);

      if (input.wasPressed('jump') || this.planeT >= 0.92) {
        this.jumpFromPlane(player);
      }
      return;
    }

    if (this.state === MATCH_STATE.FREEFALL || this.state === MATCH_STATE.PARACHUTE) {
      const isChute = this.state === MATCH_STATE.PARACHUTE;
      const { dx, dy } = input.consumeLookDelta();
      player.yaw -= dx;
      player.pitch = clamp(player.pitch - dy, -1.35, 0.5);
      const axis = input.getMoveAxis();
      const fwdX = -Math.sin(player.yaw), fwdZ = -Math.cos(player.yaw);
      const rightX = Math.cos(player.yaw), rightZ = -Math.sin(player.yaw);
      const horizSpd = isChute ? 19.5 : 30.0;
      player.vx = (fwdX * axis.z + rightX * axis.x) * horizSpd;
      player.vz = (fwdZ * axis.z + rightZ * axis.x) * horizSpd;
      player.vy = isChute ? (axis.z > 0.2 ? -9.5 : -6.2) : (axis.z > 0.2 ? -42.0 : -24.0);

      player.x += player.vx * dt;
      player.y += player.vy * dt;
      player.z += player.vz * dt;

      const groundY = Math.max(WATER_LEVEL + 0.1, terrainMath.getHeight(player.x, player.z));
      if (!isChute && (input.wasPressed('jump') || player.y - groundY < 26)) {
        this.deployParachute(player);
      }
      if (player.y <= groundY) {
        player.y = groundY;
        player.vy = 0;
        player.grounded = true;
        this.state = MATCH_STATE.ACTIVE;
      }

      this.camera.position.set(player.x, player.y + (isChute ? 2.4 : 1.6), player.z);
      this.camera.quaternion.setFromEuler(new THREE.Euler(player.pitch, player.yaw, 0, 'YXZ'));
      return;
    }

    // ── Safe Zone 7-Phase Shrinking Logic ─────────────────────────────
    this.zone.timer -= dt;
    const phase = ZONE_PHASES[this.zone.phaseIdx] || ZONE_PHASES[ZONE_PHASES.length - 1];
    if (!this.zone.closing) {
      if (this.zone.timer <= 0) {
        this.zone.closing = true;
        this.zone.startCx = this.zone.cx;
        this.zone.startCz = this.zone.cz;
        this.zone.startRadius = this.zone.radius;
        this.zone.timer = phase.shrinkTime;
      }
    } else {
      const t = 1 - clamp(this.zone.timer / Math.max(1, phase.shrinkTime), 0, 1);
      this.zone.cx = lerp(this.zone.startCx, this.zone.nextCx, t);
      this.zone.cz = lerp(this.zone.startCz, this.zone.nextCz, t);
      this.zone.radius = lerp(this.zone.startRadius, this.zone.nextRadius, t);
      if (this.zone.timer <= 0) {
        this.zone.closing = false;
        this.zone.phaseIdx = Math.min(ZONE_PHASES.length - 1, this.zone.phaseIdx + 1);
        const nextP = ZONE_PHASES[this.zone.phaseIdx];
        this.zone.dps = nextP.dps;
        this.zone.timer = nextP.waitTime;
        const maxShift = Math.max(0, this.zone.radius - nextP.radius) * 0.55;
        const shiftA = this.rng.range(0, Math.PI * 2);
        this.zone.nextCx = this.zone.cx + Math.cos(shiftA) * this.rng.range(0, maxShift);
        this.zone.nextCz = this.zone.cz + Math.sin(shiftA) * this.rng.range(0, maxShift);
        this.zone.nextRadius = nextP.radius;
      }
    }
    this._syncZoneMesh();

    // ── Supply Drop Scheduler ─────────────────────────────────────────
    if (this.state === MATCH_STATE.ACTIVE && this.loot) {
      this.supplyTimer -= dt;
      if (this.supplyTimer <= 0 && this.loot.supplyDrops.length < 4) {
        this.supplyTimer = 65;
        const a = this.rng.range(0, Math.PI * 2);
        const r = this.rng.range(0, Math.max(20, this.zone.radius * 0.6));
        const dx = this.zone.cx + Math.cos(a) * r;
        const dz = this.zone.cz + Math.sin(a) * r;
        const gy = Math.max(WATER_LEVEL + 0.5, terrainMath.getHeight(dx, dz));
        this.loot.spawnSupplyDrop(dx, 195, dz, gy);
        this.addKillFeed('COMMAND', 'SUPPLY DROP INBOUND', 'CARE PKG', false);
      }
    }

    // ── Gulag Duel Resolution ─────────────────────────────────────────
    if (this.state === MATCH_STATE.GULAG) {
      this.gulagTimer -= dt;
      if (this.gulagOpponent && !this.gulagOpponent.alive) {
        this.redeployFromGulag(player);
        this.addKillFeed(player.name, 'GULAG', 'REDEPLOYED', false);
      } else if (this.gulagTimer <= 0) {
        this.redeployFromGulag(player);
      }
      return;
    }

    // ── Victory Check ─────────────────────────────────────────────────
    if (this.state === MATCH_STATE.ACTIVE && player.alive && aliveBots === 0) {
      this.matchStats.placement = 1;
      this.state = MATCH_STATE.VICTORY;
    }

    // ── Spectate Orbit Camera if Eliminated ───────────────────────────
    if (this.state === MATCH_STATE.SPECTATE) {
      const target = bots.find((b) => b.alive);
      if (target) {
        this.camera.position.set(target.x + 5, target.y + 3.2, target.z + 5);
        this.camera.lookAt(target.x, target.y + 1.4, target.z);
      }
    }
  }
}
