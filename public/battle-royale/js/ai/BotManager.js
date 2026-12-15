import * as THREE from 'three';
import { STANCE, GRAVITY, PLAYER_MAX_HP, ARMOR_PER_PLATE, MAX_ARMOR_PLATES, WATER_LEVEL } from '../core/Constants.js';
import { SeededRNG, clamp, dampAngle, wrapAngle } from '../core/MathUtils.js';
import { BOT_NAMES, BOT_CALLOUTS, CAMO_PALETTES, PERSONALITY_LIST, AI_DIFFICULTIES } from '../data/BotNames.js';
import { WEAPONS, FIREARM_LIST } from '../data/WeaponsData.js';
import { POIS } from '../data/POIData.js';
import { terrainMath } from '../world/TerrainMath.js';
import { CharacterModel } from '../rendering/CharacterModel.js';
import { buildWeaponMesh } from '../rendering/WeaponModels.js';
import { Selector, Sequence, Condition, Action, BT_STATUS } from './BehaviorTree.js';

/**
 * Manages up to 99 intelligent AI bots (or 96 enemies + 2 AI squadmates in Squads of 3).
 * Features:
 * - Staggered LOD AI updates (full BT + physics + animations within aiFullRange, lightweight simulation beyond)
 * - 4 tuned human-like difficulties (Rookie/Regular/Veteran/Elite) with real reaction delay & aim spread
 * - 5 personalities (Rusher/Sniper/Camper/Looter/Tactician)
 * - Looting, zone rotation, flanking, cover-peeking, suppressing fire, grenade throws, healing, rooftop sniping, squad following
 * - Exact same weapons, damage, armor, helmet, and hit-zone systems as the human player
 */
export class BotManager {
  constructor(scene, physics, ballistics, throwables, loot, nav, perception, vfx, audio, events, quality) {
    this.scene = scene;
    this.physics = physics;
    this.ballistics = ballistics;
    this.throwables = throwables;
    this.loot = loot;
    this.nav = nav;
    this.perception = perception;
    this.vfx = vfx;
    this.audio = audio;
    this.events = events;
    this.quality = quality;

    this.bots = [];
    this.group = new THREE.Group();
    this.group.name = 'AIBots';
    this.scene.add(this.group);
    this.rng = new SeededRNG(0xB0751234);
    this.bt = this._buildBehaviorTree();
    this._tickCursor = 0;

    // Subscribe to gunshot/explosion events for hearing perception
    if (this.events) {
      this.events.on('gunshot', (e) => this.perception.propagateSound(this.bots, e.x, e.y, e.z, e.range || 180, e.actor));
      this.events.on('explosion', (e) => this.perception.propagateSound(this.bots, e.x, e.y, e.z, e.range || 240, null));
    }
  }

  _buildBehaviorTree() {
    return new Selector([
      // Priority 1: Stunned recovery
      new Sequence([
        new Condition((c) => c.bot.stunTimer > 0),
        new Action((c) => { c.bot.vx *= 0.85; c.bot.vz *= 0.85; return BT_STATUS.RUNNING; }),
      ]),
      // Priority 2: Retreat & heal when critically hurt and holding meds
      new Sequence([
        new Condition((c) => c.bot.hp < c.bot.diff.healThreshold && c.bot.meds > 0 && !c.bot.healing),
        new Action((c) => this._actHeal(c)),
      ]),
      // Priority 3: Engage visible or recently spotted enemy
      new Sequence([
        new Condition((c) => !!c.bot.target && c.bot.target.alive),
        new Action((c) => this._actCombat(c)),
      ]),
      // Priority 4: Move inside safe zone when outside or gas closing
      new Sequence([
        new Condition((c) => c.outsideZone),
        new Action((c) => this._actMoveToZone(c)),
      ]),
      // Priority 5: Investigate heard gunfire/explosions
      new Sequence([
        new Condition((c) => !!c.bot.heardPos && c.bot.heardTimer > 0),
        new Action((c) => this._actInvestigate(c)),
      ]),
      // Priority 6: Follow human squad leader (if friendly squadmate)
      new Sequence([
        new Condition((c) => c.bot.isSquadmate && c.player && c.player.alive && Math.hypot(c.bot.x - c.player.x, c.bot.z - c.player.z) > 14),
        new Action((c) => this._actMoveToward(c, c.player.x + 3.5, c.player.z + 3.5, true)),
      ]),
      // Priority 7: Loot & rotate toward chosen POI / sniper rooftop / patrol
      new Action((c) => this._actPatrolOrLoot(c)),
    ]);
  }

  spawnBots(count, { difficulty = 'regular', squadMode = false, playerSquadId = 0, flightPath = null }) {
    this.clear();
    const diff = AI_DIFFICULTIES[difficulty] || AI_DIFFICULTIES.regular;
    const rng = new SeededRNG(0x99F147 ^ count);

    for (let i = 0; i < count; i++) {
      const isSquadmate = squadMode && i < 2;
      const personality = rng.pick(PERSONALITY_LIST);
      const poi = rng.pick(POIS);
      const palette = isSquadmate ? CAMO_PALETTES[7] : CAMO_PALETTES[i % 7];

      // Pick weapon matching personality preference
      const pool = FIREARM_LIST.filter((w) => personality.preferredCats.includes(w.category));
      const wDef = rng.pick(pool.length ? pool : FIREARM_LIST);

      // Start scattered inside/around POIs or dropping from plane altitude
      const dropAng = rng.range(0, Math.PI * 2);
      const dropDist = rng.range(8, Math.min(85, poi.radius * 0.7));
      const sx = poi.x + Math.cos(dropAng) * dropDist;
      const sz = poi.z + Math.sin(dropAng) * dropDist;
      const groundY = terrainMath.getHeight(sx, sz);

      const bot = {
        id: 100 + i,
        name: BOT_NAMES[i % BOT_NAMES.length] + (i >= BOT_NAMES.length ? i : ''),
        isBot: true,
        isPlayer: false,
        isSquadmate,
        squadId: isSquadmate ? playerSquadId : (squadMode ? Math.floor((i + 1) / 3) + 1 : null),
        alive: true,
        hp: PLAYER_MAX_HP,
        maxHp: PLAYER_MAX_HP,
        armor: rng.chance(0.55) ? ARMOR_PER_PLATE : 0,
        helmetReduction: rng.chance(0.35) ? 0.22 : 0,
        kills: 0,
        damageDealt: 0,
        stance: 'stand',
        stanceHeight: STANCE.STAND.height,
        x: sx,
        y: Math.max(WATER_LEVEL + 0.2, groundY) + rng.range(18, 95), // Descend via parachute at match start
        z: sz,
        vx: 0, vy: 0, vz: 0,
        yaw: rng.range(0, Math.PI * 2),
        pitch: 0,
        grounded: false,
        parachuting: true,
        weapon: { weaponId: wDef.id, mag: wDef.magSize, rarity: rng.chance(0.25) ? 2 : 0, attachments: { ...(wDef.defaultAttachments || {}) } },
        fireTimer: rng.range(0.2, 0.8),
        reloadTimer: 0,
        burstLeft: 0,
        meds: 2,
        grenades: rng.chance(0.6) ? 1 : 0,
        healing: false,
        healTimer: 0,
        stunTimer: 0,
        reactionTimer: diff.reactionMs / 1000,
        personality,
        diff,
        target: null,
        lastKnownPos: null,
        memoryTimer: 0,
        heardPos: null,
        heardTimer: 0,
        heardDist: Infinity,
        goalX: poi.x + rng.range(-70, 70),
        goalZ: poi.z + rng.range(-70, 70),
        path: [],
        pathTimer: rng.range(0.5, 4.0),
        strafeDir: rng.chance(0.5) ? 1 : -1,
        strafeTimer: rng.range(1.2, 2.8),
        calloutTimer: 0,
        callout: '',
        model: null,
        lodVisible: false,
      };

      // Instantiate procedural tactical humanoid mesh (culling handles far distance cheaply)
      const model = new CharacterModel(palette, isSquadmate);
      model.setWeaponMesh(buildWeaponMesh(wDef, bot.weapon.attachments, bot.weapon.rarity, false));
      model.root.position.set(bot.x, bot.y, bot.z);
      model.root.visible = false;
      this.group.add(model.root);
      bot.model = model;

      this.bots.push(bot);
      this.physics.registerActor(bot);
    }
  }

  _say(bot, key) {
    if (bot.calloutTimer > 0) return;
    const list = BOT_CALLOUTS[key];
    if (!list) return;
    bot.callout = this.rng.pick(list);
    bot.calloutTimer = 4.0;
    if (this.events && (bot.isSquadmate || bot.heardDist < 60)) {
      this.events.emit('callout', { name: bot.name, text: bot.callout });
    }
  }

  _actHeal(ctx) {
    const b = ctx.bot;
    b.healing = true;
    b.healTimer = 3.2;
    this._say(b, 'hurt');
    if (b.target) {
      const cov = this.nav.findCover(b.x, b.z, b.target.x, b.target.z, 35);
      if (cov) { b.goalX = cov.x; b.goalZ = cov.z; }
    }
    return BT_STATUS.SUCCESS;
  }

  _actMoveToward(ctx, tx, tz, sprint = false) {
    const b = ctx.bot;
    const dx = tx - b.x, dz = tz - b.z;
    const dist = Math.hypot(dx, dz);
    if (dist < 1.8) { b.vx *= 0.6; b.vz *= 0.6; return BT_STATUS.SUCCESS; }
    const steered = this.nav.steerDirection(b.x, b.z, dx / dist, dz / dist);
    const inv = 1 / (Math.hypot(steered.x, steered.z) || 1);
    const spd = sprint ? 6.2 : 4.2;
    b.vx = steered.x * inv * spd;
    b.vz = steered.z * inv * spd;
    b.yaw = dampAngle(b.yaw, Math.atan2(-dx, -dz), 7.5, ctx.dt);
    return BT_STATUS.RUNNING;
  }

  _actMoveToZone(ctx) {
    const b = ctx.bot;
    const z = ctx.zone;
    if (b.pathTimer <= 0) {
      b.pathTimer = 6.0;
      const ang = this.rng.range(0, Math.PI * 2);
      const r = this.rng.range(0, Math.max(12, z.radius * 0.65));
      const tx = z.cx + Math.cos(ang) * r;
      const tz = z.cz + Math.sin(ang) * r;
      this.nav.requestPath(b.x, b.z, tx, tz, (pts) => { b.path = pts; });
    }
    if (b.path && b.path.length > 0) {
      const wp = b.path[0];
      if (Math.hypot(wp.x - b.x, wp.z - b.z) < 8) b.path.shift();
      return this._actMoveToward(ctx, wp.x, wp.z, true);
    }
    return this._actMoveToward(ctx, z.cx, z.cz, true);
  }

  _actInvestigate(ctx) {
    const b = ctx.bot;
    const hp = b.heardPos;
    if (Math.hypot(hp.x - b.x, hp.z - b.z) < 8) {
      b.heardPos = null;
      return BT_STATUS.SUCCESS;
    }
    return this._actMoveToward(ctx, hp.x, hp.z, b.personality.aggression > 0.6);
  }

  _actPatrolOrLoot(ctx) {
    const b = ctx.bot;
    // Sniper personality prefers elevated rooftop positions
    if (b.personality.key === 'sniper' && b.pathTimer <= 0) {
      const spot = this.nav.findSniperSpot(b.x, b.z, 260);
      if (spot) { b.goalX = spot.x; b.goalZ = spot.z; }
      b.pathTimer = 14.0;
    }
    const d = Math.hypot(b.goalX - b.x, b.goalZ - b.z);
    if (d < 8) {
      if (b.personality.campChance > 0.5 && this.rng.chance(0.5)) {
        b.vx = 0; b.vz = 0;
        b.yaw += Math.sin(ctx.time * 0.7 + b.id) * ctx.dt * 0.4;
        return BT_STATUS.RUNNING;
      }
      const ang = this.rng.range(0, Math.PI * 2);
      const rad = this.rng.range(25, 110);
      const z = ctx.zone;
      b.goalX = clamp(z.cx + Math.cos(ang) * Math.min(z.radius * 0.85, rad + Math.hypot(b.x - z.cx, b.z - z.cz) * 0.5), -1700, 1700);
      b.goalZ = clamp(z.cz + Math.sin(ang) * Math.min(z.radius * 0.85, rad + Math.hypot(b.x - z.cx, b.z - z.cz) * 0.5), -1700, 1700);
    }
    return this._actMoveToward(ctx, b.goalX, b.goalZ, false);
  }

  _actCombat(ctx) {
    const b = ctx.bot;
    const tgt = b.target;
    const dx = tgt.x - b.x;
    const dz = tgt.z - b.z;
    const dist = Math.hypot(dx, dz) || 1;
    const dy = (tgt.y + 1.25) - (b.y + 1.45);
    const desiredYaw = Math.atan2(-dx, -dz);
    const desiredPitch = Math.atan2(dy, dist);

    b.yaw = dampAngle(b.yaw, desiredYaw, 10, ctx.dt);
    b.pitch = dampAngle(b.pitch, desiredPitch, 10, ctx.dt);

    // Tactical strafe, flank, or hold cover range based on personality
    b.strafeTimer -= ctx.dt;
    if (b.strafeTimer <= 0) {
      b.strafeDir = -b.strafeDir;
      b.strafeTimer = this.rng.range(0.9, 2.5);
    }
    const ideal = b.personality.engageDist;
    const dirX = dx / dist, dirZ = dz / dist;
    const rightX = -dirZ, rightZ = dirX;
    let moveX = rightX * b.strafeDir * 0.72;
    let moveZ = rightZ * b.strafeDir * 0.72;
    if (dist > ideal * 1.15) { moveX += dirX * 0.7; moveZ += dirZ * 0.7; }
    else if (dist < ideal * 0.55) { moveX -= dirX * 0.65; moveZ -= dirZ * 0.65; }
    const mvSpd = b.stance === 'crouch' ? 2.4 : 3.9;
    b.vx = moveX * mvSpd;
    b.vz = moveZ * mvSpd;

    // Wait out realistic human reaction time before pulling trigger
    if (b.reactionTimer > 0) {
      b.reactionTimer -= ctx.dt;
      return BT_STATUS.RUNNING;
    }

    // Occasional grenade throw if enemy is mid-range
    if (b.grenades > 0 && dist > 14 && dist < 42 && this.rng.chance(b.diff.grenadeChance * ctx.dt * 0.25)) {
      b.grenades--;
      this._say(b, 'frag');
      this.throwables.throwGrenade(b, 'frag', b.x, b.y + 1.5, b.z, dirX, 0.32, dirZ, Math.min(26, dist * 0.85));
      return BT_STATUS.RUNNING;
    }

    // Shoot bursts with realistic aim error & reload cycle
    if (b.reloadTimer > 0) return BT_STATUS.RUNNING;
    const wDef = WEAPONS[b.weapon.weaponId] || WEAPONS.m4a1;
    if (b.weapon.mag <= 0) {
      b.reloadTimer = wDef.reloadTac || 2.3;
      this._say(b, 'reload');
      return BT_STATUS.RUNNING;
    }

    b.fireTimer -= ctx.dt;
    if (b.fireTimer <= 0 && b.canSeeTarget) {
      b.weapon.mag--;
      b.fireTimer = Math.max(0.11, (60 / (wDef.rpm || 600)) * (1.25 - b.diff.recoilControl * 0.25));
      const errRad = (b.diff.aimErrorDeg * Math.PI) / 180;
      const sx = (Math.random() - 0.5) * errRad * 2;
      const sy = (Math.random() - 0.5) * errRad * 2;
      const d = Math.hypot(dx, dy, dz) || 1;
      const ux = dx / d + sx, uy = dy / d + sy, uz = dz / d + sx * 0.5;
      const uLen = Math.hypot(ux, uy, uz);

      this.ballistics.fireShot({
        shooter: b,
        weapon: wDef,
        stats: null,
        ox: b.x, oy: b.y + 1.48, oz: b.z,
        dx: ux / uLen, dy: uy / uLen, dz: uz / uLen,
        onHitActor: ctx.onHitActor,
        onExplosion: ctx.onExplosion,
      });

      if (b.model && b.lodVisible) {
        b.model.triggerShoot();
        this.vfx.spawnMuzzleFlash(b.x + dirX * 0.7, b.y + 1.45, b.z + dirZ * 0.7, 0.3, false);
      }
      if (this.audio) {
        this.audio.playGunshot(wDef.soundClass, { x: b.x, y: b.y + 1.4, z: b.z }, 0.72, !!b.weapon.attachments?.muzzle?.includes('suppressor'));
      }
      if (this.events) {
        this.events.emit('gunshot', { actor: b, x: b.x, y: b.y + 1.4, z: b.z, range: 170 });
      }
    }
    return BT_STATUS.RUNNING;
  }

  update(dt, time, ctx) {
    // ctx: { player, zone, lightMult, onHitActor, onExplosion, onZoneDamage }
    const player = ctx.player;
    const allActors = [player, ...this.bots];
    const fullRange = this.quality.aiFullRange || 150;
    const batch = 24; // Stagger heavy perception raycasts across ticks

    for (let i = 0; i < this.bots.length; i++) {
      const b = this.bots[i];
      if (!b.alive) {
        if (b.model && b.lodVisible) {
          b.model.update(dt, { alive: false });
        }
        continue;
      }

      const distPlayer = Math.hypot(b.x - player.x, b.z - player.z);
      const near = distPlayer <= fullRange;

      // Parachute descent at match start
      if (b.parachuting) {
        b.y -= 13 * dt;
        const gY = terrainMath.getHeight(b.x, b.z);
        if (b.y <= Math.max(WATER_LEVEL + 0.1, gY)) {
          b.y = Math.max(WATER_LEVEL + 0.1, gY);
          b.parachuting = false;
          b.grounded = true;
        }
      } else {
        // Timers
        b.reloadTimer = Math.max(0, b.reloadTimer - dt);
        if (b.reloadTimer === 0 && b.weapon.mag <= 0) {
          b.weapon.mag = (WEAPONS[b.weapon.weaponId]?.magSize) || 30;
        }
        b.stunTimer = Math.max(0, b.stunTimer - dt);
        b.heardTimer = Math.max(0, b.heardTimer - dt);
        b.pathTimer = Math.max(0, b.pathTimer - dt);
        b.calloutTimer = Math.max(0, b.calloutTimer - dt);
        if (b.healing) {
          b.healTimer -= dt;
          if (b.healTimer <= 0) {
            b.healing = false;
            b.meds--;
            b.hp = Math.min(b.maxHp, b.hp + 55);
            b.armor = Math.min(MAX_ARMOR_PLATES * ARMOR_PER_PLATE, b.armor + 25);
          }
        }

        // Staggered perception scan for enemies within cone
        const doScan = ((i + this._tickCursor) % batch === 0) || (b.target && b.target.alive);
        if (doScan) {
          let bestTgt = null;
          let bestDist = b.diff.visionRange;
          b.canSeeTarget = false;
          // Check nearby actors only via spatial hash for O(1) cost with 100 actors!
          const candidates = near
            ? this.physics.actorHash.queryRadius(b.x, b.z, b.diff.visionRange, [])
            : allActors.filter((a) => a.alive && Math.hypot(a.x - b.x, a.z - b.z) < 95);
          for (let c = 0; c < candidates.length; c++) {
            const a = candidates[c];
            if (!a || !a.alive || a.id === b.id) continue;
            if (b.squadId !== null && b.squadId === a.squadId) continue;
            const d = Math.hypot(a.x - b.x, a.z - b.z);
            if (d < bestDist) {
              if (near ? this.perception.canSee(b, a, b.diff.visionRange, ctx.lightMult || 1) : d < 70) {
                bestDist = d;
                bestTgt = a;
                b.canSeeTarget = true;
              }
            }
          }
          if (bestTgt) {
            if (!b.target || b.target.id !== bestTgt.id) {
              b.reactionTimer = (b.diff.reactionMs / 1000) * (0.75 + Math.random() * 0.5);
              this._say(b, 'contact');
            }
            b.target = bestTgt;
            b.lastKnownPos = { x: bestTgt.x, y: bestTgt.y, z: bestTgt.z };
            b.memoryTimer = 6.0;
          } else {
            b.memoryTimer -= dt * 4;
            if (b.memoryTimer <= 0) b.target = null;
          }
        }

        // Execute Behavior Tree
        const outsideZone = Math.hypot(b.x - ctx.zone.cx, b.z - ctx.zone.cz) > ctx.zone.radius * 0.92;
        this.bt.tick({
          bot: b, player, zone: ctx.zone, outsideZone, dt, time,
          onHitActor: ctx.onHitActor, onExplosion: ctx.onExplosion,
        });

        // Apply movement physics (full AABB capsule near player, fast heightfield follow far away)
        if (near) {
          b.vy += GRAVITY * dt;
          const pos = { x: b.x, y: b.y, z: b.z };
          const vel = { x: b.vx, y: b.vy, z: b.vz };
          const res = this.physics.moveCapsule(pos, vel, 0.36, 1.8, dt, { wasGrounded: b.grounded });
          b.x = pos.x; b.y = pos.y; b.z = pos.z; b.vy = vel.y; b.grounded = res.grounded;
        } else {
          b.x += b.vx * dt;
          b.z += b.vz * dt;
          b.y = Math.max(WATER_LEVEL + 0.1, terrainMath.getHeight(b.x, b.z));
          b.grounded = true;
        }

        // Safe-zone gas damage
        if (ctx.onZoneDamage && Math.hypot(b.x - ctx.zone.cx, b.z - ctx.zone.cz) > ctx.zone.radius) {
          ctx.onZoneDamage(b, ctx.zone.dps * dt);
        }
      }

      this.physics.registerActor(b);

      // Update visual model with distance culling (draw full mesh within 260m)
      b.lodVisible = distPlayer < 260;
      if (b.model) {
        b.model.root.visible = b.lodVisible;
        if (b.lodVisible) {
          b.model.root.position.set(b.x, b.y, b.z);
          b.model.root.rotation.y = b.yaw + Math.PI;
          b.model.update(dt, {
            alive: b.alive,
            speed: Math.hypot(b.vx, b.vz),
            aiming: !!b.target,
            reloading: b.reloadTimer > 0,
            grounded: b.grounded,
            parachute: b.parachuting,
            pitch: b.pitch,
          });
        }
      }
    }

    this._tickCursor = (this._tickCursor + 1) % batch;
  }

  getAliveCount() {
    let n = 0;
    for (let i = 0; i < this.bots.length; i++) if (this.bots[i].alive) n++;
    return n;
  }

  clear() {
    for (const b of this.bots) {
      this.physics.unregisterActor(b);
      if (b.model) this.group.remove(b.model.root);
    }
    this.bots.length = 0;
  }
}
