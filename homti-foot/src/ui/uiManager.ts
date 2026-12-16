import type {
  BallVariant,
  DifficultyLevel,
  GoalMarkerStyle,
  HudSnapshot,
  Language,
  MapId,
  MatchConfig,
  PerfMetrics,
  PlayerRatings,
  QualityTier,
  SaveProfile,
  SkillChallengeId,
} from '../core/types.ts';
import { DAILY_REWARDS, REPUTATION_TIERS } from '../core/constants.ts';
import { formatClock } from '../core/math.ts';
import { canClaimDaily, claimDailyReward, saveProfileSync } from '../core/storage.ts';
import { CAREER_STORY_KEYS, HAIR_STYLES, SHOP_ITEMS, SKIN_TONES, getTeamById } from '../data/catalog.ts';
import { MAP_ORDER, getMapDef } from '../maps/mapDefinitions.ts';
import { setLanguage, t } from '../data/localization.ts';
import {
  awardMatchRewards,
  claimChallengeReward,
  createTournament,
  getCurrentPlayerTournamentMatch,
  getReputationTierIndex,
  purchaseOrEquipItem,
  recordTournamentMatchResult,
  upgradeCareerAttribute,
} from '../gameplay/meta.ts';
import type { MatchSim } from '../gameplay/matchSim.ts';
import type { GameEngine } from '../render/gameEngine.ts';
import { TouchControlsUI } from './touchControls.ts';

type ScreenName =
  | 'loading'
  | 'menu'
  | 'setup'
  | 'tournament'
  | 'career'
  | 'skills'
  | 'customize'
  | 'shop'
  | 'daily'
  | 'settings'
  | 'playing'
  | 'pause'
  | 'results';

export class UIManager {
  private readonly root: HTMLElement;
  private readonly engine: GameEngine;
  private profile: SaveProfile;
  private screen: ScreenName = 'loading';
  private screenLayer: HTMLDivElement;
  private hudLayer: HTMLDivElement;
  private debugEl: HTMLDivElement;
  private touch: TouchControlsUI;
  private lastConfig: MatchConfig;
  private lastResultSim: MatchSim | null = null;
  private lastRewardSummary = { coins: 0, xp: 0, rankedUp: false, extra: '' };
  private tutStep = 0;

  // Cached HUD DOM nodes (zero innerHTML churn during 60 Hz match loop!)
  private sbHomeName!: HTMLElement;
  private sbHomeSwatch!: HTMLElement;
  private sbAwayName!: HTMLElement;
  private sbAwaySwatch!: HTMLElement;
  private sbScore!: HTMLElement;
  private sbClock!: HTMLElement;
  private sbRule!: HTMLElement;
  private staminaFill!: HTMLElement;
  private bannerBox!: HTMLElement;
  private bannerTitle!: HTMLElement;
  private bannerSub!: HTMLElement;
  private subtitleEl!: HTMLElement;
  private replayBar!: HTMLElement;
  private tutCard!: HTMLElement;
  private muteBtn!: HTMLElement;
  private activeBannerId = -1;

  constructor(root: HTMLElement, engine: GameEngine, profile: SaveProfile) {
    this.root = root;
    this.engine = engine;
    this.profile = profile;
    setLanguage(profile.settings.language);
    this.applyAccessibilityClasses();

    this.lastConfig = {
      mode: 'quick',
      mapId: 'cite',
      teamSize: 3,
      goalLimit: 3,
      durationSecs: 180,
      difficulty: 'medium',
      ballVariant: profile.equippedBall,
      goalStyle: profile.equippedGoal,
      rules: {
        oneTouchOnly: false,
        rushKeeper: false,
        noKeeper: false,
        nextGoalWins: false,
        winnerStays: false,
        disputedFouls: true,
        trafficEvents: true,
        chalkLines: profile.settings.chalkLines,
        whistleAudio: true,
      },
      homeTeamId: 'dz_houma',
      awayTeamId: 'bab_el_oued',
    };

    this.hudLayer = document.createElement('div');
    this.hudLayer.className = 'hud-layer';
    this.hudLayer.style.display = 'none';
    this.buildHudDom();

    this.touch = new TouchControlsUI(engine.input, profile.settings.controls);
    this.touch.setVisible(false);

    this.screenLayer = document.createElement('div');
    this.debugEl = document.createElement('div');
    this.debugEl.className = 'debug-overlay';
    this.debugEl.style.display = profile.settings.showDebug ? 'block' : 'none';

    const rotateHint = document.createElement('div');
    rotateHint.className = 'rotate-hint';
    rotateHint.textContent = '↻ Rotate to Landscape for best street view';

    this.root.append(this.hudLayer, this.touch.root, this.screenLayer, this.debugEl, rotateHint);

    // Quick triple-tap debug toggle or F3
    window.addEventListener('keydown', (e) => {
      if (e.code === 'F3') {
        e.preventDefault();
        this.profile.settings.showDebug = !this.profile.settings.showDebug;
        this.debugEl.style.display = this.profile.settings.showDebug ? 'block' : 'none';
        saveProfileSync(this.profile);
      }
    });
  }

  private applyAccessibilityClasses(): void {
    document.body.classList.toggle('large-text', this.profile.settings.accessibility.largeText);
    document.body.classList.toggle('reduced-motion', this.profile.settings.accessibility.reducedMotion);
  }

  private buildHudDom(): void {
    this.hudLayer.innerHTML = `
      <div class="hud-top">
        <div class="hud-icon-group">
          <button class="hud-icon-btn" data-hud="pause" title="Pause">❚❚</button>
          <button class="hud-icon-btn" data-hud="cam" title="Camera">CAM</button>
        </div>
        <div class="scoreboard">
          <div class="sb-team"><span class="sb-swatch" data-el="hSw"></span><span data-el="hNm">H16</span></div>
          <div class="sb-score" data-el="score">0 - 0</div>
          <div class="sb-team"><span data-el="aNm">BEO</span><span class="sb-swatch" data-el="aSw"></span></div>
          <div class="sb-clock" data-el="clock">3:00</div>
          <span class="sb-rule" data-el="rule" style="display:none"></span>
        </div>
        <div class="hud-icon-group">
          <button class="hud-icon-btn" data-hud="traffic" title="Pass a Fiat 500">🚗</button>
          <button class="hud-icon-btn" data-hud="mute" title="Sound">🔊</button>
        </div>
      </div>
      <div class="stamina-bar"><div class="stamina-fill" data-el="stam" style="width:100%"></div></div>
      <div class="event-banner" data-el="banner" style="display:none">
        <div class="event-banner-title" data-el="bTitle">GOOOOL!</div>
        <div class="event-banner-sub" data-el="bSub"></div>
      </div>
      <div class="subtitle-pill" data-el="sub" style="display:none"></div>
      <div class="replay-bar" data-el="replayBar" style="display:none">
        <strong style="color:#f5b85b">${t('replay_label')}</strong>
        <button class="btn btn-sm btn-gold" data-hud="skipReplay">${t('skip')}</button>
        <button class="btn btn-sm" data-hud="clip">${t('save_replay')}</button>
      </div>
      <div class="tut-card" data-el="tutCard" style="display:none">
        <span data-el="tutText"></span>
        <button class="btn btn-sm btn-primary" data-hud="tutNext">OK</button>
      </div>
    `;

    this.sbHomeName = this.hudLayer.querySelector('[data-el="hNm"]')!;
    this.sbHomeSwatch = this.hudLayer.querySelector('[data-el="hSw"]')!;
    this.sbAwayName = this.hudLayer.querySelector('[data-el="aNm"]')!;
    this.sbAwaySwatch = this.hudLayer.querySelector('[data-el="aSw"]')!;
    this.sbScore = this.hudLayer.querySelector('[data-el="score"]')!;
    this.sbClock = this.hudLayer.querySelector('[data-el="clock"]')!;
    this.sbRule = this.hudLayer.querySelector('[data-el="rule"]')!;
    this.staminaFill = this.hudLayer.querySelector('[data-el="stam"]')!;
    this.bannerBox = this.hudLayer.querySelector('[data-el="banner"]')!;
    this.bannerTitle = this.hudLayer.querySelector('[data-el="bTitle"]')!;
    this.bannerSub = this.hudLayer.querySelector('[data-el="bSub"]')!;
    this.subtitleEl = this.hudLayer.querySelector('[data-el="sub"]')!;
    this.replayBar = this.hudLayer.querySelector('[data-el="replayBar"]')!;
    this.tutCard = this.hudLayer.querySelector('[data-el="tutCard"]')!;
    this.muteBtn = this.hudLayer.querySelector('[data-hud="mute"]')!;

    this.hudLayer.querySelector('[data-hud="pause"]')!.addEventListener('click', () => {
      this.engine.sound.playUiClick();
      this.engine.setPaused(true);
      this.showScreen('pause');
    });
    this.hudLayer.querySelector('[data-hud="cam"]')!.addEventListener('click', () => {
      this.engine.sound.playUiClick();
      this.engine.cycleCamera();
      saveProfileSync(this.profile);
    });
    this.hudLayer.querySelector('[data-hud="traffic"]')!.addEventListener('click', () => {
      this.engine.sound.playUiClick(true);
      this.engine.triggerTrafficNow();
    });
    this.muteBtn.addEventListener('click', () => {
      const m = this.engine.toggleMute();
      this.muteBtn.textContent = m ? '🔇' : '🔊';
    });
    this.hudLayer.querySelector('[data-hud="skipReplay"]')!.addEventListener('click', () => {
      this.engine.skipReplay();
    });
    this.hudLayer.querySelector('[data-hud="clip"]')!.addEventListener('click', async (ev) => {
      const btn = ev.currentTarget as HTMLButtonElement;
      btn.textContent = t('exporting');
      await this.engine.saveHighlightClip();
      btn.textContent = t('replay_saved');
      setTimeout(() => { btn.textContent = t('save_replay'); }, 2200);
    });
    this.hudLayer.querySelector('[data-hud="tutNext"]')!.addEventListener('click', () => {
      this.tutStep++;
      if (this.tutStep >= 4) {
        this.profile.tutorialDone = true;
        saveProfileSync(this.profile);
        this.tutCard.style.display = 'none';
      } else {
        this.refreshTutText();
      }
    });
  }

  private refreshTutText(): void {
    const keys = ['tut_step_1', 'tut_step_2', 'tut_step_3', 'tut_step_4'] as const;
    const el = this.tutCard.querySelector('[data-el="tutText"]')!;
    el.textContent = t(keys[Math.min(3, this.tutStep)]);
  }

  showLoading(pct: number, tipText: string): void {
    this.screen = 'loading';
    this.hudLayer.style.display = 'none';
    this.touch.setVisible(false);
    this.screenLayer.innerHTML = `
      <div class="ui-screen loading-screen">
        <div class="brand-mark">HOMTI <span>FOOT</span></div>
        <div class="brand-sub">${t('app_subtitle')} • حومتي فوت</div>
        <div class="progress-track"><div class="progress-bar" style="width:${Math.round(pct)}%"></div></div>
        <div style="font-size:0.86rem;font-weight:700;color:var(--text-muted)">${tipText}</div>
      </div>
    `;
  }

  showError(msg: string): void {
    this.screenLayer.innerHTML = `
      <div class="ui-screen loading-screen">
        <div class="brand-mark"><span>${t('err_title')}</span></div>
        <div style="max-width:420px;font-weight:700">${msg}</div>
        <button class="btn btn-primary" id="err-retry">${t('retry')}</button>
      </div>
    `;
    this.screenLayer.querySelector('#err-retry')?.addEventListener('click', () => window.location.reload());
  }

  showScreen(name: ScreenName): void {
    this.screen = name;
    const inGame = name === 'playing';
    this.hudLayer.style.display = inGame ? 'block' : 'none';
    this.touch.setVisible(inGame);

    if (inGame) {
      this.screenLayer.innerHTML = '';
      if (this.lastConfig.mode === 'tutorial') {
        this.tutStep = 0;
        this.refreshTutText();
        this.tutCard.style.display = 'flex';
      } else {
        this.tutCard.style.display = 'none';
      }
      return;
    }

    switch (name) {
      case 'menu': this.renderMenu(); break;
      case 'setup': this.renderSetup(); break;
      case 'tournament': this.renderTournament(); break;
      case 'career': this.renderCareer(); break;
      case 'skills': this.renderSkills(); break;
      case 'customize': this.renderCustomize(); break;
      case 'shop': this.renderShop(); break;
      case 'daily': this.renderDaily(); break;
      case 'settings': this.renderSettings(); break;
      case 'pause': this.renderPause(); break;
      case 'results': this.renderResults(); break;
    }
  }

  updateHud(snap: HudSnapshot): void {
    if (this.screen !== 'playing') return;

    this.sbHomeName.textContent = snap.homeAbbr;
    this.sbHomeSwatch.style.background = snap.homeColor;
    this.sbAwayName.textContent = snap.awayAbbr;
    this.sbAwaySwatch.style.background = snap.awayColor;
    this.sbScore.textContent =
      snap.mode === 'skills'
        ? `${snap.skillScore ?? 0} / ${snap.skillTarget ?? 5}`
        : `${snap.score[0]} - ${snap.score[1]}`;
    this.sbClock.textContent =
      snap.clockSecs > 0 ? formatClock(snap.clockSecs) : snap.goalLimit > 0 ? `→${snap.goalLimit}` : formatClock(snap.elapsedSecs);
    this.sbRule.style.display = snap.activeRuleBadge ? 'inline-block' : 'none';
    this.sbRule.textContent = snap.activeRuleBadge;
    this.staminaFill.style.width = `${Math.round(snap.stamina * 100)}%`;
    this.muteBtn.textContent = snap.muted ? '🔇' : '🔊';

    // Banner
    if (snap.banner) {
      this.bannerBox.style.display = 'block';
      if (snap.banner.id !== this.activeBannerId) {
        this.activeBannerId = snap.banner.id;
        this.bannerBox.className = `event-banner variant-${snap.banner.variant}`;
        this.bannerTitle.textContent = snap.banner.title;
        this.bannerSub.textContent = snap.banner.subtitle ?? '';
        this.bannerBox.style.animation = 'none';
        void this.bannerBox.offsetWidth;
        this.bannerBox.style.animation = '';
      }
    } else {
      this.bannerBox.style.display = 'none';
      this.activeBannerId = -1;
    }

    // Darija subtitle pill
    if (snap.subtitle && this.profile.settings.audio.subtitles) {
      this.subtitleEl.style.display = 'block';
      this.subtitleEl.textContent = snap.subtitle;
    } else {
      this.subtitleEl.style.display = 'none';
    }

    // Replay controls bar
    this.replayBar.style.display = snap.phase === 'replay' ? 'flex' : 'none';
    this.touch.updateContext(snap.humanHasBall, snap.chargeRatio, snap.contextAction);
  }

  updatePerf(p: PerfMetrics): void {
    if (!this.profile.settings.showDebug) return;
    this.debugEl.innerHTML =
      `FPS: ${p.fps} (${p.frameMs}ms | sim ${p.simMs}ms)<br/>` +
      `DC: ${p.drawCalls} | TRI: ${p.triangles.toLocaleString()}<br/>` +
      `TIER: ${p.tier.toUpperCase()} | DPR: ${p.dpr.toFixed(2)}<br/>` +
      `BALL: ${p.ballSpeedKmh} km/h | FX: ${p.poolActive}`;
  }

  handleMatchEnded(sim: MatchSim): void {
    this.lastResultSim = sim;
    const rewards = awardMatchRewards(
      this.profile,
      sim.score,
      sim.stats,
      sim.config.mode === 'career'
    );
    let extra = '';
    if (sim.config.mode === 'tournament') {
      const tr = recordTournamentMatchResult(this.profile, sim.score);
      if (tr.champion) extra = t('tourney_champ');
      else if (tr.unlockedMap) extra = `${t('unlock_map')}: ${t(getMapDef(tr.unlockedMap).nameKey as Parameters<typeof t>[0])}`;
    } else if (sim.config.mode === 'skills') {
      const sid = sim.config.skillChallengeId ?? 'target_shot';
      if (sim.skillScore > (this.profile.bestSkills[sid] ?? 0)) {
        this.profile.bestSkills[sid] = sim.skillScore;
        saveProfileSync(this.profile);
        extra = `NEW RECORD: ${sim.skillScore}!`;
      }
    }
    this.lastRewardSummary = { coins: rewards.coinsEarned, xp: rewards.xpEarned, rankedUp: rewards.rankedUp, extra };
    this.showScreen('results');
  }

  private renderTopBar(titleKey?: Parameters<typeof t>[0], showBack = false): string {
    const tierIdx = getReputationTierIndex(this.profile.xp);
    const tierName = t(REPUTATION_TIERS[tierIdx].nameKey);
    return `
      <div class="top-bar">
        <div style="display:flex;align-items:center;gap:10px">
          ${showBack ? `<button class="btn btn-sm" data-nav="menu">← ${t('back')}</button>` : ''}
          ${titleKey ? `<strong style="font-size:1.05rem;letter-spacing:0.04em">${t(titleKey)}</strong>` : ''}
        </div>
        <div class="currency-row">
          <div class="stat-pill"><span class="accent">★</span> ${tierName}</div>
          <div class="stat-pill"><span class="accent">${this.profile.coins}</span> ${t('coins')}</div>
          ${canClaimDaily(this.profile) ? `<button class="btn btn-sm btn-gold" data-nav="daily">🎁</button>` : ''}
        </div>
      </div>
    `;
  }

  private bindNavButtons(): void {
    this.screenLayer.querySelectorAll('[data-nav]').forEach((el) => {
      el.addEventListener('click', () => {
        this.engine.sound.unlock();
        this.engine.sound.playUiClick();
        const dest = el.getAttribute('data-nav') as ScreenName;
        this.showScreen(dest);
      });
    });
  }

  private renderMenu(): void {
    this.screenLayer.innerHTML = `
      <div class="ui-screen menu-overlay">
        ${this.renderTopBar()}
        <div class="menu-layout">
          <div style="margin-top:4vh">
            <div class="brand-mark">HOMTI <span>FOOT</span></div>
            <div class="brand-sub">${t('app_subtitle')} • حومتي فوت</div>
            <div class="zellige-strip" style="margin-top:10px;max-width:280px"></div>
          </div>
          <div class="menu-actions" style="margin-bottom:6px">
            <button class="btn btn-primary" data-action="quick-play">⚽ ${t('play')} — ${t('map_cite')}</button>
            <div class="menu-grid">
              <button class="btn" data-nav="setup">⚙️ ${t('quick_match')}</button>
              <button class="btn" data-nav="tournament">🏆 ${t('tournament')}</button>
              <button class="btn" data-nav="career">🔥 ${t('career')}</button>
              <button class="btn" data-nav="skills">🎯 ${t('skills')}</button>
            </div>
            <div class="menu-mini-row">
              <button class="btn btn-sm" data-action="penalty">🥅 ${t('penalty')}</button>
              <button class="btn btn-sm" data-nav="customize">👕 ${t('customize')}</button>
              <button class="btn btn-sm" data-nav="shop">🛍️ ${t('shop')}</button>
              <button class="btn btn-sm" data-nav="daily">🎁 ${t('daily')}</button>
              <button class="btn btn-sm" data-action="tutorial">❓ ${t('tutorial')}</button>
              <button class="btn btn-sm" data-nav="settings">⚡ ${t('settings')}</button>
            </div>
          </div>
        </div>
      </div>
    `;
    this.bindNavButtons();
    this.screenLayer.querySelector('[data-action="quick-play"]')?.addEventListener('click', () => {
      this.engine.sound.unlock();
      this.engine.sound.playUiClick(true);
      this.lastConfig = {
        ...this.lastConfig,
        mode: 'quick',
        mapId: 'cite',
        ballVariant: this.profile.equippedBall,
        goalStyle: this.profile.equippedGoal,
        rules: { ...this.lastConfig.rules, chalkLines: this.profile.settings.chalkLines },
      };
      this.engine.startMatch(this.lastConfig);
      this.showScreen('playing');
    });
    this.screenLayer.querySelector('[data-action="penalty"]')?.addEventListener('click', () => {
      this.engine.sound.unlock();
      this.lastConfig = { ...this.lastConfig, mode: 'penalty', mapId: 'cite', goalLimit: 0, durationSecs: 0 };
      this.engine.startMatch(this.lastConfig);
      this.showScreen('playing');
    });
    this.screenLayer.querySelector('[data-action="tutorial"]')?.addEventListener('click', () => {
      this.engine.sound.unlock();
      this.lastConfig = { ...this.lastConfig, mode: 'tutorial', mapId: 'cite', teamSize: 2, durationSecs: 0, goalLimit: 0 };
      this.engine.startMatch(this.lastConfig);
      this.showScreen('playing');
    });
  }

  private renderSetup(): void {
    const cfg = this.lastConfig;
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        ${this.renderTopBar('quick_match', true)}
        <div class="panel-card">
          <div class="setup-grid">
            <div>
              <span class="field-label">Street / Map</span>
              <div class="chip-row">
                ${MAP_ORDER.map((mid) => {
                  const def = getMapDef(mid);
                  const unlocked = this.profile.unlockedMaps.includes(mid);
                  return `<button class="chip ${cfg.mapId === mid ? 'selected' : ''} ${!unlocked ? 'locked' : ''}" data-map="${mid}">
                    ${!unlocked ? '🔒 ' : ''}${t(def.nameKey as Parameters<typeof t>[0])}
                  </button>`;
                }).join('')}
              </div>
            </div>
            <div>
              <span class="field-label">${t('team_size')}</span>
              <div class="chip-row">
                ${([2, 3, 4, 5] as const).map((n) => `<button class="chip ${cfg.teamSize === n ? 'selected' : ''}" data-size="${n}">${n}v${n}</button>`).join('')}
              </div>
              <span class="field-label" style="margin-top:8px">${t('difficulty')}</span>
              <div class="chip-row">
                ${(['easy', 'medium', 'hard', 'legend'] as DifficultyLevel[]).map((d) => `<button class="chip ${cfg.difficulty === d ? 'selected' : ''}" data-diff="${d}">${t(d)}</button>`).join('')}
              </div>
            </div>
            <div>
              <span class="field-label">${t('duration')} / ${t('goals_to')}</span>
              <div class="chip-row">
                ${([180, 300, 0] as const).map((s) => `<button class="chip ${cfg.durationSecs === s ? 'selected' : ''}" data-dur="${s}">${s === 0 ? '∞' : `${s / 60}m`}</button>`).join('')}
                ${([3, 5, 7] as const).map((g) => `<button class="chip ${cfg.goalLimit === g ? 'selected' : ''}" data-gl="${g}">→${g}</button>`).join('')}
              </div>
            </div>
            <div>
              <span class="field-label">${t('goal_marker')} & ${t('ball_type')}</span>
              <div class="chip-row">
                ${(['stones', 'bricks', 'sandals', 'backpacks'] as GoalMarkerStyle[]).map((g) => `<button class="chip ${cfg.goalStyle === g ? 'selected' : ''}" data-goal="${g}">${t(`goal_${g}` as Parameters<typeof t>[0])}</button>`).join('')}
              </div>
              <div class="chip-row" style="margin-top:6px">
                ${(['leather', 'plastic', 'heavy', 'retro', 'gold'] as BallVariant[]).map((b) => `<button class="chip ${cfg.ballVariant === b ? 'selected' : ''}" data-ball="${b}">${t(`ball_${b}` as Parameters<typeof t>[0])}</button>`).join('')}
              </div>
            </div>
          </div>

          <span class="field-label">${t('rules')}</span>
          <div class="toggle-grid">
            ${this.ruleToggle('oneTouchOnly', 'rule_onetouch')}
            ${this.ruleToggle('rushKeeper', 'rule_rush_gk')}
            ${this.ruleToggle('noKeeper', 'rule_no_gk')}
            ${this.ruleToggle('nextGoalWins', 'rule_golden')}
            ${this.ruleToggle('disputedFouls', 'rule_fouls')}
            ${this.ruleToggle('trafficEvents', 'rule_traffic')}
            ${this.ruleToggle('chalkLines', 'rule_chalk')}
          </div>

          <div style="margin-top:14px;display:flex;justify-content:flex-end">
            <button class="btn btn-primary" id="btn-kickoff">${t('start_match')}</button>
          </div>
        </div>
      </div>
    `;
    this.bindNavButtons();

    this.screenLayer.querySelectorAll('[data-map]').forEach((el) => {
      el.addEventListener('click', () => {
        const id = el.getAttribute('data-map') as MapId;
        if (!this.profile.unlockedMaps.includes(id)) return;
        this.lastConfig.mapId = id;
        this.renderSetup();
      });
    });
    this.screenLayer.querySelectorAll('[data-size]').forEach((el) => {
      el.addEventListener('click', () => {
        this.lastConfig.teamSize = Number(el.getAttribute('data-size')) as 2 | 3 | 4 | 5;
        this.renderSetup();
      });
    });
    this.screenLayer.querySelectorAll('[data-diff]').forEach((el) => {
      el.addEventListener('click', () => {
        this.lastConfig.difficulty = el.getAttribute('data-diff') as DifficultyLevel;
        this.renderSetup();
      });
    });
    this.screenLayer.querySelectorAll('[data-dur]').forEach((el) => {
      el.addEventListener('click', () => {
        this.lastConfig.durationSecs = Number(el.getAttribute('data-dur')) as 0 | 180 | 300;
        this.renderSetup();
      });
    });
    this.screenLayer.querySelectorAll('[data-gl]').forEach((el) => {
      el.addEventListener('click', () => {
        this.lastConfig.goalLimit = Number(el.getAttribute('data-gl')) as 0 | 3 | 5 | 7;
        this.renderSetup();
      });
    });
    this.screenLayer.querySelectorAll('[data-goal]').forEach((el) => {
      el.addEventListener('click', () => {
        this.lastConfig.goalStyle = el.getAttribute('data-goal') as GoalMarkerStyle;
        this.profile.settings.goalStyle = this.lastConfig.goalStyle;
        this.renderSetup();
      });
    });
    this.screenLayer.querySelectorAll('[data-ball]').forEach((el) => {
      el.addEventListener('click', () => {
        this.lastConfig.ballVariant = el.getAttribute('data-ball') as BallVariant;
        this.renderSetup();
      });
    });
    this.screenLayer.querySelectorAll('[data-rule]').forEach((el) => {
      el.addEventListener('change', (ev) => {
        const key = el.getAttribute('data-rule') as keyof MatchConfig['rules'];
        this.lastConfig.rules[key] = (ev.target as HTMLInputElement).checked;
        if (key === 'chalkLines') {
          this.profile.settings.chalkLines = this.lastConfig.rules.chalkLines;
        }
      });
    });
    this.screenLayer.querySelector('#btn-kickoff')?.addEventListener('click', () => {
      this.engine.sound.unlock();
      this.engine.sound.playUiClick(true);
      this.lastConfig.mode = 'quick';
      saveProfileSync(this.profile);
      this.engine.startMatch(this.lastConfig);
      this.showScreen('playing');
    });
  }

  private ruleToggle(key: keyof MatchConfig['rules'], labelKey: Parameters<typeof t>[0]): string {
    return `<label class="toggle-item"><span>${t(labelKey)}</span><input type="checkbox" data-rule="${key}" ${this.lastConfig.rules[key] ? 'checked' : ''}/></label>`;
  }

  private renderTournament(): void {
    const tr = this.profile.tournament;
    const nextMatch = getCurrentPlayerTournamentMatch(tr);
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        ${this.renderTopBar('tourney_title', true)}
        <div class="panel-card">
          ${tr.champion ? `<div style="text-align:center;color:var(--dz-gold);font-size:1.4rem;font-weight:900;margin-bottom:10px">🏆 ${t('tourney_champ')}</div>` : ''}
          <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:10px">
            <strong>${t('tourney_round')} ${tr.currentRound + 1} / 3</strong>
            <button class="btn btn-sm btn-gold" id="btn-new-cup">${t('tourney_start')}</button>
          </div>
          <div class="bracket-row">
            ${tr.matches.map((m) => {
              const h = getTeamById(m.homeId);
              const a = getTeamById(m.awayId);
              return `<div class="panel-card" style="padding:10px">
                <div style="font-size:0.75rem;color:var(--dz-gold)">R${m.round + 1} • M${m.slot + 1}</div>
                <div style="font-weight:800;margin-top:4px">${h.name} vs ${a.name}</div>
                ${m.played && m.score ? `<div style="color:#86efac;font-weight:900">${m.score[0]} - ${m.score[1]}</div>` : ''}
              </div>`;
            }).join('')}
          </div>
          ${nextMatch ? `<div style="margin-top:14px;display:flex;justify-content:flex-end">
            <button class="btn btn-primary" id="btn-play-cup">${t('start_match')}</button>
          </div>` : ''}
        </div>
      </div>
    `;
    this.bindNavButtons();
    this.screenLayer.querySelector('#btn-new-cup')?.addEventListener('click', () => {
      this.profile.tournament = createTournament('dz_houma', this.lastConfig.teamSize);
      saveProfileSync(this.profile);
      this.renderTournament();
    });
    this.screenLayer.querySelector('#btn-play-cup')?.addEventListener('click', () => {
      if (!nextMatch) return;
      const mapId = tr.wilayaOrder[Math.min(tr.currentRound, tr.wilayaOrder.length - 1)];
      this.lastConfig = {
        ...this.lastConfig,
        mode: 'tournament',
        mapId,
        homeTeamId: nextMatch.homeId,
        awayTeamId: nextMatch.awayId,
        difficulty: tr.currentRound === 0 ? 'easy' : tr.currentRound === 1 ? 'medium' : 'hard',
        durationSecs: 180,
        goalLimit: 5,
      };
      this.engine.startMatch(this.lastConfig);
      this.showScreen('playing');
    });
  }

  private renderCareer(): void {
    const c = this.profile.career;
    const storyKey = CAREER_STORY_KEYS[Math.min(CAREER_STORY_KEYS.length - 1, c.storyStage)];
    const attrs: Array<[keyof PlayerRatings, string]> = [
      ['pac', 'PAC'], ['sho', 'SHO'], ['pas', 'PAS'], ['dri', 'DRI'], ['def', 'DEF'], ['phy', 'PHY'],
    ];
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        ${this.renderTopBar('career', true)}
        <div class="panel-card">
          <div style="display:flex;justify-content:space-between;flex-wrap:wrap;gap:8px;margin-bottom:10px">
            <div>
              <strong style="font-size:1.15rem">${this.profile.customPlayer.name} #${this.profile.customPlayer.number}</strong>
              <div style="font-size:0.84rem;color:var(--dz-gold)">${t(REPUTATION_TIERS[c.tierIndex].nameKey)} • W${c.wins}-D${c.draws}-L${c.losses}</div>
            </div>
            <div class="stat-pill">${t('career_points')}: <span class="accent">${c.upgradesAvailable}</span></div>
          </div>
          <div style="padding:10px;border-radius:10px;background:rgba(255,255,255,0.06);font-weight:700;margin-bottom:10px">“${t(storyKey)}”</div>
          <div class="cards-grid">
            ${attrs.map(([k, lbl]) => `
              <div class="shop-card">
                <div style="font-size:0.78rem;color:var(--text-muted)">${lbl}</div>
                <div style="font-size:1.25rem;font-weight:900;color:var(--dz-gold)">${c.attributes[k]}</div>
                <button class="btn btn-sm ${c.upgradesAvailable > 0 ? 'btn-gold' : ''}" data-upg="${k}" ${c.upgradesAvailable <= 0 ? 'disabled' : ''}>+2 ${t('career_upgrade')}</button>
              </div>
            `).join('')}
          </div>
          <div style="margin-top:12px;display:flex;justify-content:flex-end">
            <button class="btn btn-primary" id="btn-career-play">${t('next_match')}</button>
          </div>
        </div>
      </div>
    `;
    this.bindNavButtons();
    this.screenLayer.querySelectorAll('[data-upg]').forEach((el) => {
      el.addEventListener('click', () => {
        upgradeCareerAttribute(this.profile, el.getAttribute('data-upg') as keyof PlayerRatings);
        this.renderCareer();
      });
    });
    this.screenLayer.querySelector('#btn-career-play')?.addEventListener('click', () => {
      const unlocked = this.profile.unlockedMaps;
      const mapId = unlocked[c.storyStage % unlocked.length];
      this.lastConfig = {
        ...this.lastConfig,
        mode: 'career',
        mapId,
        teamSize: 3,
        durationSecs: 180,
        goalLimit: 5,
        difficulty: c.wins < 2 ? 'easy' : c.wins < 5 ? 'medium' : 'hard',
      };
      this.engine.startMatch(this.lastConfig);
      this.showScreen('playing');
    });
  }

  private renderSkills(): void {
    const items: Array<[SkillChallengeId, Parameters<typeof t>[0]]> = [
      ['target_shot', 'skill_target_shot'],
      ['wall_pass', 'skill_wall_pass'],
      ['nutmeg', 'skill_nutmeg'],
      ['juggling', 'skill_juggling'],
    ];
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        ${this.renderTopBar('skills', true)}
        <div class="panel-card">
          <div class="cards-grid">
            ${items.map(([id, key]) => `
              <div class="shop-card">
                <strong>${t(key)}</strong>
                <div style="font-size:0.82rem;color:var(--dz-gold)">${t('best')}: ${this.profile.bestSkills[id] ?? 0}</div>
                <button class="btn btn-sm btn-primary" data-skill="${id}">${t('play')}</button>
              </div>
            `).join('')}
          </div>
        </div>
      </div>
    `;
    this.bindNavButtons();
    this.screenLayer.querySelectorAll('[data-skill]').forEach((el) => {
      el.addEventListener('click', () => {
        const sid = el.getAttribute('data-skill') as SkillChallengeId;
        this.lastConfig = { ...this.lastConfig, mode: 'skills', skillChallengeId: sid, mapId: 'cite', durationSecs: 45, goalLimit: 0 };
        this.engine.startMatch(this.lastConfig);
        this.showScreen('playing');
      });
    });
  }

  private renderCustomize(): void {
    const cp = this.profile.customPlayer;
    const shirts = ['#0e7a43', '#c8372d', '#f4efe6', '#eab308', '#1d4ed8', '#18181b'];
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        ${this.renderTopBar('customize', true)}
        <div class="panel-card">
          <div class="setup-grid">
            <div>
              <span class="field-label">${t('name_label')}</span>
              <input type="text" id="cp-name" maxlength="14" value="${cp.name}" />
            </div>
            <div>
              <span class="field-label">${t('number_label')}</span>
              <input type="number" id="cp-num" min="1" max="99" value="${cp.number}" />
            </div>
            <div>
              <span class="field-label">${t('shirt_label')}</span>
              <div class="chip-row">
                ${shirts.map((c) => `<button class="chip ${cp.shirtColor === c ? 'selected' : ''}" data-shirt="${c}" style="background:${c};width:28px;height:28px;padding:0"></button>`).join('')}
              </div>
            </div>
            <div>
              <span class="field-label">${t('skin_label')}</span>
              <div class="chip-row">
                ${SKIN_TONES.map((c) => `<button class="chip ${cp.skinColor === c ? 'selected' : ''}" data-skin="${c}" style="background:${c};width:28px;height:28px;padding:0"></button>`).join('')}
              </div>
            </div>
            <div>
              <span class="field-label">${t('hair_label')}</span>
              <div class="chip-row">
                ${HAIR_STYLES.map((h) => `<button class="chip ${cp.hairStyle === h ? 'selected' : ''}" data-hair="${h}">${h}</button>`).join('')}
              </div>
            </div>
            <div>
              <span class="field-label">${t('shoes_label')}</span>
              <div class="chip-row">
                ${(['sneakers', 'flipflops', 'high_tops'] as const).map((s) => `<button class="chip ${cp.shoeStyle === s ? 'selected' : ''}" data-shoe="${s}">${s}</button>`).join('')}
              </div>
            </div>
          </div>
          <button class="btn btn-primary" id="btn-save-cp">${t('save_player')}</button>
        </div>
      </div>
    `;
    this.bindNavButtons();
    this.screenLayer.querySelectorAll('[data-shirt]').forEach((el) => el.addEventListener('click', () => { cp.shirtColor = el.getAttribute('data-shirt')!; this.renderCustomize(); }));
    this.screenLayer.querySelectorAll('[data-skin]').forEach((el) => el.addEventListener('click', () => { cp.skinColor = el.getAttribute('data-skin')!; this.renderCustomize(); }));
    this.screenLayer.querySelectorAll('[data-hair]').forEach((el) => el.addEventListener('click', () => { cp.hairStyle = el.getAttribute('data-hair') as typeof cp.hairStyle; this.renderCustomize(); }));
    this.screenLayer.querySelectorAll('[data-shoe]').forEach((el) => el.addEventListener('click', () => { cp.shoeStyle = el.getAttribute('data-shoe') as typeof cp.shoeStyle; this.renderCustomize(); }));
    this.screenLayer.querySelector('#btn-save-cp')?.addEventListener('click', () => {
      cp.name = (this.screenLayer.querySelector('#cp-name') as HTMLInputElement).value.trim() || 'Amine';
      cp.number = Math.max(1, Math.min(99, Number((this.screenLayer.querySelector('#cp-num') as HTMLInputElement).value) || 10));
      saveProfileSync(this.profile);
      this.showScreen('menu');
    });
  }

  private renderShop(): void {
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        ${this.renderTopBar('shop', true)}
        <div class="panel-card">
          <div class="cards-grid">
            ${SHOP_ITEMS.map((item) => {
              const owned = item.category === 'map'
                ? this.profile.unlockedMaps.includes(item.value as MapId)
                : this.profile.unlockedItems.includes(item.id);
              const equipped =
                (item.category === 'ball' && this.profile.equippedBall === item.value) ||
                (item.category === 'goal' && this.profile.equippedGoal === item.value) ||
                (item.category === 'celebration' && this.profile.equippedCelebration === item.value) ||
                (item.category === 'kit' && this.profile.equippedKitId === item.id);
              return `
                <div class="shop-card">
                  <div class="shop-swatch" style="background:${item.previewColor}"></div>
                  <div style="font-size:0.7rem;text-transform:uppercase;color:var(--dz-gold)">${item.category}</div>
                  <strong style="font-size:0.84rem">${t(item.nameKey as Parameters<typeof t>[0])}</strong>
                  <button class="btn btn-sm ${equipped ? 'btn-primary' : owned ? '' : 'btn-gold'}" data-shop="${item.id}">
                    ${equipped ? t('equipped') : owned ? t('equip') : `${item.cost} ${t('coins')}`}
                  </button>
                </div>
              `;
            }).join('')}
          </div>
        </div>
      </div>
    `;
    this.bindNavButtons();
    this.screenLayer.querySelectorAll('[data-shop]').forEach((el) => {
      el.addEventListener('click', () => {
        purchaseOrEquipItem(this.profile, el.getAttribute('data-shop')!);
        this.engine.updateProfile(this.profile);
        this.renderShop();
      });
    });
  }

  private renderDaily(): void {
    const canClaim = canClaimDaily(this.profile);
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        ${this.renderTopBar('daily_rewards', true)}
        <div class="panel-card" style="margin-bottom:10px">
          <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:10px">
            <strong>${t('streak')}: ${this.profile.dailyStreakDay}/7</strong>
            <button class="btn btn-sm ${canClaim ? 'btn-gold' : ''}" id="btn-claim-daily" ${!canClaim ? 'disabled' : ''}>${canClaim ? t('claim') : t('claimed')}</button>
          </div>
          <div class="chip-row">
            ${DAILY_REWARDS.map((r, i) => `<div class="chip ${i < this.profile.dailyStreakDay ? 'selected' : ''}">D${i + 1}: ${r} ${t('coins')}</div>`).join('')}
          </div>
        </div>
        <div class="panel-card">
          <strong style="display:block;margin-bottom:8px">${t('daily_challenges')}</strong>
          <div class="cards-grid">
            ${this.profile.dailyChallenges.map((c) => {
              const done = c.progress >= c.target;
              return `<div class="shop-card">
                <strong style="font-size:0.84rem">${t(c.descKey as Parameters<typeof t>[0])}</strong>
                <div style="font-size:0.8rem;color:var(--dz-gold)">${c.progress}/${c.target} • +${c.rewardCoins} ${t('coins')}</div>
                <button class="btn btn-sm ${done && !c.claimed ? 'btn-gold' : ''}" data-chal="${c.id}" ${!done || c.claimed ? 'disabled' : ''}>
                  ${c.claimed ? t('claimed') : t('claim')}
                </button>
              </div>`;
            }).join('')}
          </div>
        </div>
      </div>
    `;
    this.bindNavButtons();
    this.screenLayer.querySelector('#btn-claim-daily')?.addEventListener('click', () => {
      claimDailyReward(this.profile);
      this.renderDaily();
    });
    this.screenLayer.querySelectorAll('[data-chal]').forEach((el) => {
      el.addEventListener('click', () => {
        claimChallengeReward(this.profile, el.getAttribute('data-chal')!);
        this.renderDaily();
      });
    });
  }

  private renderSettings(): void {
    const s = this.profile.settings;
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        ${this.renderTopBar('settings', true)}
        <div class="panel-card">
          <div class="setup-grid">
            <div>
              <span class="field-label">${t('language')}</span>
              <div class="chip-row">
                ${([['en', 'EN'], ['fr', 'FR'], ['ar', 'العربية']] as Array<[Language, string]>).map(([l, lbl]) => `<button class="chip ${s.language === l ? 'selected' : ''}" data-lang="${l}">${lbl}</button>`).join('')}
              </div>
              <span class="field-label" style="margin-top:8px">${t('graphics')}</span>
              <div class="chip-row">
                ${(['auto', 'low', 'medium', 'high'] as Array<QualityTier | 'auto'>).map((q) => `<button class="chip ${s.quality === q ? 'selected' : ''}" data-tier="${q}">${t(`tier_${q}` as Parameters<typeof t>[0])}</button>`).join('')}
              </div>
              <button class="btn btn-sm btn-gold" id="btn-bench" style="margin-top:8px">Run 3s Benchmark</button>
            </div>
            <div>
              <span class="field-label">${t('controls')}</span>
              <div class="chip-row">
                <button class="chip ${s.controls.handedness === 'right' ? 'selected' : ''}" data-hand="right">${t('right_hand')}</button>
                <button class="chip ${s.controls.handedness === 'left' ? 'selected' : ''}" data-hand="left">${t('left_hand')}</button>
              </div>
              <label class="field-label" style="margin-top:6px">${t('btn_size')} (${Math.round(s.controls.buttonScale * 100)}%)</label>
              <input type="range" id="r-size" min="0.75" max="1.35" step="0.05" value="${s.controls.buttonScale}" />
              <label class="field-label">${t('btn_opacity')} (${Math.round(s.controls.buttonOpacity * 100)}%)</label>
              <input type="range" id="r-op" min="0.3" max="0.95" step="0.05" value="${s.controls.buttonOpacity}" />
            </div>
            <div>
              <span class="field-label">${t('audio')}</span>
              <label class="field-label">${t('music')} (${Math.round(s.audio.musicVolume * 100)}%)</label>
              <input type="range" id="r-mus" min="0" max="1" step="0.05" value="${s.audio.musicVolume}" />
              <label class="field-label">${t('ambience')} (${Math.round(s.audio.ambienceVolume * 100)}%)</label>
              <input type="range" id="r-amb" min="0" max="1" step="0.05" value="${s.audio.ambienceVolume}" />
            </div>
            <div>
              <span class="field-label">${t('accessibility')}</span>
              <div class="toggle-grid">
                <label class="toggle-item"><span>${t('subtitles')}</span><input type="checkbox" id="c-sub" ${s.audio.subtitles ? 'checked' : ''}/></label>
                <label class="toggle-item"><span>${t('voices')}</span><input type="checkbox" id="c-vox" ${s.audio.voicesEnabled ? 'checked' : ''}/></label>
                <label class="toggle-item"><span>${t('azan_option')}</span><input type="checkbox" id="c-azan" ${s.audio.azanAmbience ? 'checked' : ''}/></label>
                <label class="toggle-item"><span>${t('haptics')}</span><input type="checkbox" id="c-hap" ${s.controls.haptics ? 'checked' : ''}/></label>
                <label class="toggle-item"><span>${t('colorblind')}</span><input type="checkbox" id="c-cb" ${s.accessibility.colorBlindMarkers ? 'checked' : ''}/></label>
                <label class="toggle-item"><span>${t('large_text')}</span><input type="checkbox" id="c-lg" ${s.accessibility.largeText ? 'checked' : ''}/></label>
                <label class="toggle-item"><span>${t('reduced_motion')}</span><input type="checkbox" id="c-rm" ${s.accessibility.reducedMotion ? 'checked' : ''}/></label>
                <label class="toggle-item"><span>${t('debug_overlay')}</span><input type="checkbox" id="c-dbg" ${s.showDebug ? 'checked' : ''}/></label>
              </div>
            </div>
          </div>
        </div>
      </div>
    `;
    this.bindNavButtons();

    this.screenLayer.querySelectorAll('[data-lang]').forEach((el) => {
      el.addEventListener('click', () => {
        s.language = el.getAttribute('data-lang') as Language;
        setLanguage(s.language);
        this.touch.refreshLabels();
        saveProfileSync(this.profile);
        this.renderSettings();
      });
    });
    this.screenLayer.querySelectorAll('[data-tier]').forEach((el) => {
      el.addEventListener('click', () => {
        s.quality = el.getAttribute('data-tier') as QualityTier | 'auto';
        this.engine.updateProfile(this.profile);
        saveProfileSync(this.profile);
        this.renderSettings();
      });
    });
    this.screenLayer.querySelector('#btn-bench')?.addEventListener('click', async (ev) => {
      const btn = ev.currentTarget as HTMLButtonElement;
      btn.textContent = 'Running...';
      const res = await this.engine.runAutoBenchmark();
      saveProfileSync(this.profile);
      btn.textContent = `→ ${res.tier.toUpperCase()} (${res.fps} FPS)`;
    });
    this.screenLayer.querySelectorAll('[data-hand]').forEach((el) => {
      el.addEventListener('click', () => {
        s.controls.handedness = el.getAttribute('data-hand') as 'right' | 'left';
        this.touch.applySettings(s.controls);
        saveProfileSync(this.profile);
        this.renderSettings();
      });
    });
    const bindRange = (id: string, fn: (v: number) => void) => {
      this.screenLayer.querySelector(id)?.addEventListener('input', (ev) => {
        fn(Number((ev.target as HTMLInputElement).value));
        this.touch.applySettings(s.controls);
        this.engine.updateProfile(this.profile);
        saveProfileSync(this.profile);
      });
    };
    bindRange('#r-size', (v) => { s.controls.buttonScale = v; });
    bindRange('#r-op', (v) => { s.controls.buttonOpacity = v; });
    bindRange('#r-mus', (v) => { s.audio.musicVolume = v; });
    bindRange('#r-amb', (v) => { s.audio.ambienceVolume = v; });

    const bindCheck = (id: string, fn: (v: boolean) => void) => {
      this.screenLayer.querySelector(id)?.addEventListener('change', (ev) => {
        fn((ev.target as HTMLInputElement).checked);
        this.applyAccessibilityClasses();
        this.debugEl.style.display = s.showDebug ? 'block' : 'none';
        this.engine.updateProfile(this.profile);
        saveProfileSync(this.profile);
      });
    };
    bindCheck('#c-sub', (v) => { s.audio.subtitles = v; });
    bindCheck('#c-vox', (v) => { s.audio.voicesEnabled = v; });
    bindCheck('#c-azan', (v) => { s.audio.azanAmbience = v; });
    bindCheck('#c-hap', (v) => { s.controls.haptics = v; });
    bindCheck('#c-cb', (v) => { s.accessibility.colorBlindMarkers = v; });
    bindCheck('#c-lg', (v) => { s.accessibility.largeText = v; });
    bindCheck('#c-rm', (v) => { s.accessibility.reducedMotion = v; });
    bindCheck('#c-dbg', (v) => { s.showDebug = v; });
  }

  private renderPause(): void {
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        <div class="panel-card results-center">
          <div class="brand-mark" style="font-size:2rem">${t('pause')}</div>
          <button class="btn btn-primary" id="btn-resume">${t('resume')}</button>
          <button class="btn" id="btn-restart">${t('rematch')}</button>
          <button class="btn btn-accent" id="btn-quit">${t('quit_menu')}</button>
        </div>
      </div>
    `;
    this.screenLayer.querySelector('#btn-resume')?.addEventListener('click', () => {
      this.engine.setPaused(false);
      this.showScreen('playing');
    });
    this.screenLayer.querySelector('#btn-restart')?.addEventListener('click', () => {
      this.engine.startMatch(this.lastConfig);
      this.showScreen('playing');
    });
    this.screenLayer.querySelector('#btn-quit')?.addEventListener('click', () => {
      this.engine.exitToMenu();
      this.showScreen('menu');
    });
  }

  private renderResults(): void {
    const sim = this.lastResultSim;
    const score = sim?.score ?? [0, 0];
    const st = sim?.stats;
    const totPoss = Math.max(1, (st?.possessionTicks[0] ?? 1) + (st?.possessionTicks[1] ?? 1));
    const poss0 = Math.round(((st?.possessionTicks[0] ?? 1) / totPoss) * 100);
    const title = score[0] > score[1] ? t('victory') : score[0] < score[1] ? t('defeat') : t('draw');
    this.screenLayer.innerHTML = `
      <div class="ui-screen">
        <div class="panel-card results-center">
          <div class="zellige-strip"></div>
          <div class="brand-mark" style="font-size:2rem"><span>${title}</span></div>
          <div style="font-size:2.4rem;font-weight:900">${score[0]} - ${score[1]}</div>
          <div style="font-weight:800;color:#86efac">+${this.lastRewardSummary.coins} ${t('coins')} • +${this.lastRewardSummary.xp} ${t('xp')}</div>
          ${this.lastRewardSummary.extra ? `<div style="font-weight:900;color:var(--dz-gold)">${this.lastRewardSummary.extra}</div>` : ''}
          ${st ? `<div class="stats-table">
            <span class="l">${st.shots[0]}</span><span class="lbl">${t('stats_shots')}</span><span class="r">${st.shots[1]}</span>
            <span class="l">${st.passes[0]}</span><span class="lbl">${t('stats_passes')}</span><span class="r">${st.passes[1]}</span>
            <span class="l">${poss0}%</span><span class="lbl">${t('stats_poss')}</span><span class="r">${100 - poss0}%</span>
            <span class="l">${st.wallPasses[0]}</span><span class="lbl">${t('stats_wall')}</span><span class="r">${st.wallPasses[1]}</span>
            <span class="l">${st.nutmegs[0]}</span><span class="lbl">${t('stats_nutmegs')}</span><span class="r">${st.nutmegs[1]}</span>
          </div>` : ''}
          <div class="menu-grid">
            <button class="btn btn-primary" id="btn-rematch">${t('rematch')}</button>
            <button class="btn btn-gold" id="btn-save-clip">${t('save_replay')}</button>
          </div>
          <button class="btn" id="btn-back-menu">${t('quit_menu')}</button>
        </div>
      </div>
    `;
    this.screenLayer.querySelector('#btn-rematch')?.addEventListener('click', () => {
      this.engine.startMatch(this.lastConfig);
      this.showScreen('playing');
    });
    this.screenLayer.querySelector('#btn-save-clip')?.addEventListener('click', async (ev) => {
      const btn = ev.currentTarget as HTMLButtonElement;
      btn.textContent = t('exporting');
      await this.engine.saveHighlightClip();
      btn.textContent = t('replay_saved');
    });
    this.screenLayer.querySelector('#btn-back-menu')?.addEventListener('click', () => {
      this.engine.exitToMenu();
      this.showScreen('menu');
    });
  }
}
