import { POIS } from '../data/POIData.js';
import { WEAPONS } from '../data/WeaponsData.js';
import { MATCH_STATE, ARMOR_PER_PLATE, MAX_ARMOR_PLATES, RARITY_LIST } from '../core/Constants.js';
import { t } from '../data/I18n.js';

/**
 * Clean military AAA HUD controller:
 * Health + 3 Armor Plate segments, stamina, compass strip (bearings + POIs + ping),
 * weapon/ammo/fire-mode card, throwable slots, kill feed, dynamic hit/headshot/kill markers,
 * directional damage arcs, floating damage numbers, interaction prompts, safe-zone timer,
 * alive/kills/cash counters, contract badge, 8x sniper scope reticle, callout toast,
 * low-HP/gas/flash overlays, and F3 performance debug panel.
 */
export class HUD {
  constructor() {
    this.el = {
      root: document.getElementById('hud'),
      alive: document.getElementById('hud-alive'),
      kills: document.getElementById('hud-kills'),
      cash: document.getElementById('hud-cash'),
      zoneTimer: document.getElementById('hud-zone-timer'),
      zoneLabel: document.getElementById('hud-zone-label'),
      hpFill: document.getElementById('hud-hp-fill'),
      hpVal: document.getElementById('hud-hp-val'),
      armorSegs: [
        document.getElementById('hud-armor-0'),
        document.getElementById('hud-armor-1'),
        document.getElementById('hud-armor-2'),
      ],
      platesCount: document.getElementById('hud-plates-count'),
      medsCount: document.getElementById('hud-meds-count'),
      stamFill: document.getElementById('hud-stamina-fill'),
      compass: document.getElementById('hud-compass-track'),
      wpnName: document.getElementById('hud-wpn-name'),
      wpnRarity: document.getElementById('hud-wpn-rarity'),
      wpnMode: document.getElementById('hud-wpn-mode'),
      ammoMag: document.getElementById('hud-ammo-mag'),
      ammoRes: document.getElementById('hud-ammo-res'),
      throwCounts: document.getElementById('hud-throwables'),
      prompt: document.getElementById('hud-prompt'),
      banner: document.getElementById('hud-banner'),
      killFeed: document.getElementById('hud-killfeed'),
      crosshair: document.getElementById('hud-crosshair'),
      hitMarker: document.getElementById('hud-hitmarker'),
      dmgArc: document.getElementById('hud-dmg-arc'),
      dmgNums: document.getElementById('hud-dmg-nums'),
      channel: document.getElementById('hud-channel'),
      channelFill: document.getElementById('hud-channel-fill'),
      channelLabel: document.getElementById('hud-channel-label'),
      scopeOverlay: document.getElementById('scope-overlay'),
      gasBanner: document.getElementById('hud-gas-warn'),
      contract: document.getElementById('hud-contract'),
      callout: document.getElementById('hud-callout'),
      debug: document.getElementById('debug-overlay'),
      touchUI: document.getElementById('touch-controls'),
      hbList: document.getElementById('hud-heartbeat'),
    };

    this.hitTimer = 0;
    this.hitKind = 'hit';
    this.dmgArcTimer = 0;
    this.calloutTimer = 0;
    this.debugVisible = false;
    this.dmgPopups = [];
  }

  setVisible(vis) {
    if (this.el.root) this.el.root.classList.toggle('hidden', !vis);
  }

  setTouchVisible(vis) {
    if (this.el.touchUI) this.el.touchUI.classList.toggle('hidden', !vis);
  }

  toggleDebug() {
    this.debugVisible = !this.debugVisible;
    if (this.el.debug) this.el.debug.classList.toggle('hidden', !this.debugVisible);
  }

  triggerHitMarker(kind = 'hit') {
    this.hitTimer = kind === 'kill' ? 0.28 : 0.16;
    this.hitKind = kind;
  }

  triggerDamageArc() {
    this.dmgArcTimer = 0.6;
  }

  showCallout(name, text) {
    if (!this.el.callout) return;
    this.el.callout.textContent = `${name}: "${text}"`;
    this.el.callout.classList.remove('hidden');
    this.calloutTimer = 3.2;
  }

  spawnDamageNumber(amount, isHeadshot, screenX, screenY, enabled) {
    if (!enabled || !this.el.dmgNums) return;
    const div = document.createElement('div');
    div.className = `dmg-num${isHeadshot ? ' hs' : ''}`;
    div.textContent = `-${amount}`;
    div.style.left = `${Math.max(15, Math.min(85, screenX))}%`;
    div.style.top = `${Math.max(15, Math.min(75, screenY))}%`;
    this.el.dmgNums.appendChild(div);
    this.dmgPopups.push({ el: div, life: 0.72 });
  }

  update(dt, ctx) {
    const { lang, rules, player, inv, weaponSys, spread, promptText, useScope, inGas, aliveTotal, stats, heartbeatHits } = ctx;

    // Top counters
    if (this.el.alive) this.el.alive.textContent = String(aliveTotal);
    if (this.el.kills) this.el.kills.textContent = String(rules.matchStats.kills);
    if (this.el.cash) this.el.cash.textContent = `$${inv.cash}`;

    // Safe zone timer
    if (this.el.zoneTimer && this.el.zoneLabel) {
      const secs = Math.max(0, Math.ceil(rules.zone.timer));
      const m = Math.floor(secs / 60);
      const s = String(secs % 60).padStart(2, '0');
      this.el.zoneTimer.textContent = `${m}:${s}`;
      this.el.zoneLabel.textContent = rules.zone.closing ? t(lang, 'zoneClosing') : t(lang, 'zoneWait');
      this.el.zoneLabel.classList.toggle('danger', rules.zone.closing);
    }

    // Gas warning banner
    if (this.el.gasBanner) this.el.gasBanner.classList.toggle('hidden', !inGas);

    // Health & 3-plate armor bar
    const hpPct = Math.max(0, Math.min(100, (player.hp / player.maxHp) * 100));
    if (this.el.hpFill) {
      this.el.hpFill.style.width = `${hpPct}%`;
      this.el.hpFill.classList.toggle('crit', hpPct < 30);
    }
    if (this.el.hpVal) this.el.hpVal.textContent = Math.ceil(player.hp);

    for (let i = 0; i < MAX_ARMOR_PLATES; i++) {
      const seg = this.el.armorSegs[i];
      if (!seg) continue;
      const segAmt = Math.max(0, Math.min(ARMOR_PER_PLATE, player.armor - i * ARMOR_PER_PLATE));
      seg.style.width = `${(segAmt / ARMOR_PER_PLATE) * 100}%`;
    }
    if (this.el.platesCount) this.el.platesCount.textContent = String(inv.armorPlatesSpare);
    if (this.el.medsCount) {
      const totalMeds = inv.countItem('medkit') + inv.countItem('bandage') + inv.countItem('adrenaline');
      this.el.medsCount.textContent = String(totalMeds);
    }
    if (this.el.stamFill) this.el.stamFill.style.width = `${Math.round(ctx.stamina)}%`;

    // Compass bearings strip (shows nearest direction & POI dots)
    if (this.el.compass) {
      const heading = (((-player.yaw * 180) / Math.PI) % 360 + 360) % 360;
      const dirs = [
        [0, 'N'], [45, 'NE'], [90, 'E'], [135, 'SE'],
        [180, 'S'], [225, 'SW'], [270, 'W'], [315, 'NW'],
      ];
      let html = '';
      for (const [deg, lbl] of dirs) {
        let diff = ((deg - heading + 540) % 360) - 180;
        if (Math.abs(diff) <= 68) {
          const pct = 50 + (diff / 68) * 50;
          html += `<span class="cmp-mark" style="left:${pct}%">${lbl}</span>`;
        }
      }
      if (rules.ping) {
        const ang = (Math.atan2(rules.ping.x - player.x, -(rules.ping.z - player.z)) * 180) / Math.PI;
        let diff = ((ang - heading + 540) % 360) - 180;
        if (Math.abs(diff) <= 68) {
          html += `<span class="cmp-ping" style="left:${50 + (diff / 68) * 50}%">◆</span>`;
        }
      }
      const nearest = POIS[0];
      if (nearest) {
        const pAng = (Math.atan2(nearest.x - player.x, -(nearest.z - player.z)) * 180) / Math.PI;
        let diff = ((pAng - heading + 540) % 360) - 180;
        if (Math.abs(diff) <= 68) {
          html += `<span class="cmp-poi" style="left:${50 + (diff / 68) * 50}%">▾</span>`;
        }
      }
      this.el.compass.innerHTML = html;
    }

    // Active Weapon Card
    const wInst = inv.getActiveWeapon();
    const wDef = wInst ? WEAPONS[wInst.weaponId] : null;
    if (wDef && this.el.wpnName) {
      this.el.wpnName.textContent = wDef.name;
      const rInfo = RARITY_LIST[Math.min(4, wInst.rarity || 0)];
      if (this.el.wpnRarity) {
        this.el.wpnRarity.textContent = rInfo.label.toUpperCase();
        this.el.wpnRarity.style.color = rInfo.color;
      }
      if (this.el.wpnMode) {
        const m = wInst.fireMode || 'semi';
        this.el.wpnMode.textContent = m.toUpperCase();
      }
      if (this.el.ammoMag) this.el.ammoMag.textContent = wDef.category === 'MELEE' ? '∞' : String(wInst.mag);
      if (this.el.ammoRes) this.el.ammoRes.textContent = wDef.category === 'MELEE' ? '' : String(inv.getAmmo(wDef.ammo));
    }

    if (this.el.throwCounts) {
      const f = inv.throwables.frag || 0;
      const s = inv.throwables.smoke || 0;
      const fl = inv.throwables.flashbang || 0;
      const st = inv.throwables.stun || 0;
      const m = inv.throwables.molotov || 0;
      this.el.throwCounts.innerHTML = `<span>💣 ${f}</span><span>💨 ${s}</span><span>⚡ ${fl}</span><span>💫 ${st}</span><span>🔥 ${m}</span>`;
    }

    // Dynamic crosshair gap scaled by live weapon spread
    if (this.el.crosshair) {
      this.el.crosshair.classList.toggle('hidden', !!useScope || rules.state === MATCH_STATE.PLANE);
      const gap = Math.max(4, Math.min(28, 4 + (spread || 0.01) * 420));
      this.el.crosshair.style.setProperty('--gap', `${gap}px`);
    }

    // 8x sniper scope reticle overlay
    if (this.el.scopeOverlay) {
      this.el.scopeOverlay.classList.toggle('hidden', !useScope);
    }

    // Hit / Headshot / Kill marker fade
    if (this.hitTimer > 0) {
      this.hitTimer -= dt;
      if (this.el.hitMarker) {
        this.el.hitMarker.classList.remove('hidden', 'hs', 'kill');
        if (this.hitKind === 'headshot') this.el.hitMarker.classList.add('hs');
        if (this.hitKind === 'kill') this.el.hitMarker.classList.add('kill');
      }
    } else if (this.el.hitMarker) {
      this.el.hitMarker.classList.add('hidden');
    }

    // Damage direction arc flash
    if (this.dmgArcTimer > 0) {
      this.dmgArcTimer -= dt;
      if (this.el.dmgArc) {
        this.el.dmgArc.style.opacity = String(Math.min(1, this.dmgArcTimer * 1.8));
      }
    } else if (this.el.dmgArc) {
      this.el.dmgArc.style.opacity = '0';
    }

    // Center state banner (plane deploy, parachute, gulag)
    if (this.el.banner) {
      let msg = '';
      if (rules.state === MATCH_STATE.PLANE) msg = t(lang, 'pressJump');
      else if (rules.state === MATCH_STATE.FREEFALL) msg = t(lang, 'pressChute');
      else if (rules.state === MATCH_STATE.GULAG) msg = t(lang, 'gulagBanner');
      else if (rules.state === MATCH_STATE.SPECTATE) msg = t(lang, 'spectating');
      this.el.banner.textContent = msg;
      this.el.banner.classList.toggle('hidden', !msg);
    }

    // Interaction prompt
    if (this.el.prompt) {
      this.el.prompt.textContent = promptText || '';
      this.el.prompt.classList.toggle('hidden', !promptText);
    }

    // Healing / armor plating / reload progress bar
    if (this.el.channel && this.el.channelFill && this.el.channelLabel) {
      if (inv.channel) {
        const pct = (1 - inv.channel.timeLeft / Math.max(0.1, inv.channel.duration)) * 100;
        this.el.channel.classList.remove('hidden');
        this.el.channelFill.style.width = `${pct}%`;
        this.el.channelLabel.textContent = inv.channel.kind === 'plate' ? t(lang, 'plating') : t(lang, 'healing');
      } else if (weaponSys && weaponSys.isReloading) {
        const pct = (1 - weaponSys.reloadTimer / Math.max(0.1, weaponSys.reloadDuration)) * 100;
        this.el.channel.classList.remove('hidden');
        this.el.channelFill.style.width = `${pct}%`;
        this.el.channelLabel.textContent = t(lang, 'reloading');
      } else {
        this.el.channel.classList.add('hidden');
      }
    }

    // Kill feed
    if (this.el.killFeed) {
      this.el.killFeed.innerHTML = rules.killFeed
        .map((k) => `<div class="kf-row"><span class="kf-k">${k.killer}</span> <span class="kf-w">${k.hs ? '◎ ' : ''}[${k.weapon}]</span> <span class="kf-v">${k.victim}</span></div>`)
        .join('');
    }

    // Contract status pill
    if (this.el.contract) {
      if (rules.contract && !rules.contract.done) {
        this.el.contract.classList.remove('hidden');
        this.el.contract.textContent = `CONTRACT: ${rules.contract.label} (${rules.contract.progress}/${rules.contract.goal}) — $${rules.contract.reward}`;
      } else {
        this.el.contract.classList.add('hidden');
      }
    }

    // Heartbeat sensor pulse readout
    if (this.el.hbList) {
      if (heartbeatHits && heartbeatHits.length > 0) {
        this.el.hbList.classList.remove('hidden');
        this.el.hbList.textContent = `💓 ${heartbeatHits[0].dist.toFixed(1)}m (${heartbeatHits.length} contact${heartbeatHits.length > 1 ? 's' : ''})`;
      } else {
        this.el.hbList.classList.add('hidden');
      }
    }

    // AI callout toast
    if (this.calloutTimer > 0) {
      this.calloutTimer -= dt;
      if (this.calloutTimer <= 0 && this.el.callout) this.el.callout.classList.add('hidden');
    }

    // Damage popups drift & cleanup
    for (let i = this.dmgPopups.length - 1; i >= 0; i--) {
      const p = this.dmgPopups[i];
      p.life -= dt;
      p.el.style.transform = `translateY(${-(0.72 - p.life) * 46}px)`;
      p.el.style.opacity = String(Math.max(0, p.life / 0.72));
      if (p.life <= 0) {
        p.el.remove();
        this.dmgPopups.splice(i, 1);
      }
    }

    // F3 Debug overlay
    if (this.debugVisible && this.el.debug && stats) {
      this.el.debug.innerHTML = [
        `FPS: ${stats.fps} (${stats.frameMs.toFixed(1)}ms)`,
        `Draw Calls: ${stats.calls} | Tris: ${stats.tris}`,
        `Chunks: ${stats.chunks} | ECS Entities: ${stats.entities}`,
        `Physics: ${stats.rapier ? 'Rapier3D WASM' : 'SpatialHash Capsule'}`,
        `Pos: ${player.x.toFixed(1)}, ${player.y.toFixed(1)}, ${player.z.toFixed(1)}`,
        `Active Projectiles: ${stats.projectiles} | Bots Alive: ${stats.botsAlive}`,
      ].join('<br>');
    }
  }
}
