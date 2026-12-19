import { CELEBRATIONS, DEFAULT_SETTINGS, TEAMS, translate } from './config.js';
import { clamp, formatClock } from './utils.js';
import { icon } from './Icons.js';

const SCREEN_IDS = ['loading', 'menu', 'setup', 'pause', 'fulltime', 'settings', 'info', 'tutorial'];

export class UI {
  constructor({ settings, profile, actions }) {
    this.settings = settings;
    this.profile = profile;
    this.actions = actions;
    this.root = document.querySelector('#game');
    this.currentScreen = 'loading';
    this.modalReturn = 'menu';
    this.infoReturn = 'menu';
    this.editorReturn = 'settings';
    this.selectedTeam = settings.userTeam || 0;
    this.currentUserTeam = settings.userTeam || 0;
    this.lastScore = [0, 0];
    this.lastCountdown = null;
    this.toastTimer = null;
    this.captionTimer = null;
    this.editing = null;
    this.originalControlStyles = new Map();
    this.squadSignature = '';
    this.squadButtons = new Map();
    for (const element of this.root.querySelectorAll('[data-layout]')) this.originalControlStyles.set(element.dataset.layout, element.style.cssText);
    this._bind();
    this.applySettings(settings);
  }

  t(key, variables) {
    return translate(this.settings.language, key, variables);
  }

  _bind() {
    this.root.addEventListener('click', (event) => {
      const button = event.target.closest('[data-action]');
      if (!button || button.disabled) return;
      event.preventDefault();
      this.actions(button.dataset.action, { ...button.dataset, element: button });
    });
    // Squad selection is gameplay input, so react on pointer-down rather than
    // waiting for a click. The following click is harmless: selecting the
    // already-active player is a no-op in Match.selectControlled().
    this.root.addEventListener('pointerdown', (event) => {
      const button = event.target.closest('[data-action="select-player"]');
      if (!button || button.disabled) return;
      event.preventDefault();
      this.actions('select-player', { ...button.dataset, element: button });
    }, { passive: false });
    const form = this.root.querySelector('#settings');
    form.addEventListener('change', (event) => {
      if (event.target.matches('input,select')) this.actions('settings-changed', this.collectSettings());
    });
    form.addEventListener('input', (event) => {
      if (event.target.type !== 'range') return;
      this._updateRangeLabels();
      if (event.target.id === 'setting-control-scale') this.root.style.setProperty('--control-scale', event.target.value);
      if (event.target.id === 'setting-opacity') this.root.style.setProperty('--control-opacity', event.target.value);
    });
    const formation = this.root.querySelector('#setup-formation');
    formation?.addEventListener('change', () => {
      this.settings.formation = formation.value;
      this.actions('settings-changed', { formation: formation.value });
    });
    this.root.querySelector('#minimap').width = 180;
    this.root.querySelector('#minimap').height = 112;
    this._bindControlEditor();
  }

  _bindControlEditor() {
    this.root.addEventListener('pointerdown', (event) => {
      const item = event.target.closest('[data-layout]');
      if (!item || !this.root.classList.contains('editing-controls')) return;
      event.preventDefault();
      event.stopImmediatePropagation();
      const rect = this.root.getBoundingClientRect();
      const itemRect = item.getBoundingClientRect();
      this.editing = { item, id: item.dataset.layout, dx: event.clientX - itemRect.left, dy: event.clientY - itemRect.top, rect };
      item.setPointerCapture?.(event.pointerId);
    }, true);
    window.addEventListener('pointermove', (event) => {
      if (!this.editing) return;
      const { item, dx, dy, rect } = this.editing;
      const width = item.offsetWidth, height = item.offsetHeight;
      const x = clamp(event.clientX - rect.left - dx, 0, rect.width - width);
      const y = clamp(event.clientY - rect.top - dy, 0, rect.height - height);
      item.style.left = `${x}px`; item.style.top = `${y}px`;
      item.style.right = 'auto'; item.style.bottom = 'auto';
    });
    window.addEventListener('pointerup', () => {
      if (!this.editing) return;
      this.editing = null;
      this.actions('control-layout', this.controlLayout());
    });
  }

  controlLayout() {
    const rect = this.root.getBoundingClientRect();
    const layout = {};
    for (const item of this.root.querySelectorAll('[data-layout]')) {
      const box = item.getBoundingClientRect();
      layout[item.dataset.layout] = {
        left: `${clamp((box.left - rect.left) / rect.width * 100, 0, 100)}%`,
        top: `${clamp((box.top - rect.top) / rect.height * 100, 0, 100)}%`,
      };
    }
    return layout;
  }

  applyControlLayout(layout = {}) {
    for (const [id, position] of Object.entries(layout)) {
      const item = this.root.querySelector(`[data-layout="${id}"]`);
      if (!item || !position) continue;
      item.style.left = position.left; item.style.top = position.top;
      item.style.right = 'auto'; item.style.bottom = 'auto';
    }
  }

  resetControlLayout() {
    for (const item of this.root.querySelectorAll('[data-layout]')) item.style.cssText = this.originalControlStyles.get(item.dataset.layout) || '';
    this.actions('control-layout', {});
  }

  setControlEditor(enabled) {
    if (enabled) {
      this.editorReturn = this.currentScreen === 'settings' ? 'settings' : (this.currentScreen === 'hud' ? 'hud' : 'menu');
      this.showOnly(null);
      this.currentScreen = 'controls';
      this.root.classList.add('editing-controls');
      this.root.querySelector('#control-edit-bar').classList.add('active');
      this.root.querySelector('#touch-controls').classList.add('active');
    } else {
      this.actions('control-layout', this.controlLayout());
      this.root.classList.remove('editing-controls');
      this.root.querySelector('#control-edit-bar').classList.remove('active');
      if (this.editorReturn === 'hud') this.showGame();
      else this.showOnly(this.editorReturn);
      if (this.editorReturn !== 'hud') this.root.querySelector('#touch-controls').classList.remove('active');
    }
  }

  showOnly(id) {
    for (const screen of SCREEN_IDS) this.root.querySelector(`#${screen}`)?.classList.toggle('active', screen === id);
    if (id) this.currentScreen = id;
  }

  setLoading(progress, asset = '') {
    const percent = Math.round(clamp(progress, 0, 1) * 100);
    this.root.querySelector('#loading-progress').style.width = `${percent}%`;
    this.root.querySelector('#loading-percent').textContent = `${percent}%`;
    if (asset) this.root.querySelector('#loading-asset').textContent = asset;
  }

  showMenu() {
    this.showOnly('menu');
    this.setHudVisible(false);
    this.hideGoal();
    this.root.classList.remove('in-match', 'rotate-dismissed');
    document.body.classList.remove('in-match', 'rotate-dismissed');
  }

  showSetup() {
    this.showOnly('setup');
    this._updateSetupSelection();
  }

  showGame() {
    this.showOnly(null);
    this.currentScreen = 'hud';
    this.setHudVisible(true);
    this.hideGoal();
    this.root.classList.add('in-match');
    document.body.classList.add('in-match');
  }

  showPause() {
    this.showOnly('pause');
    this.root.querySelector('#touch-controls').classList.remove('active');
  }

  setHudVisible(visible) {
    this.root.querySelector('#hud').classList.toggle('active', visible);
    this.root.querySelector('#touch-controls').classList.toggle('active', visible);
    if (!visible) this.root.querySelector('#touch-controls').classList.remove('active');
  }

  openSettings() {
    if (this.currentScreen !== 'settings') this.modalReturn = this.currentScreen;
    this.showOnly('settings');
    this._writeSettingsForm();
  }

  closeSettings() {
    const target = this.modalReturn || 'menu';
    if (target === 'hud') this.showGame();
    else this.showOnly(target);
  }

  openInfo(type) {
    if (this.currentScreen !== 'info') this.infoReturn = this.currentScreen;
    const titles = { how: 'how', store: 'store', missions: 'missions', leaders: 'leaders' };
    this.root.querySelector('#info-title').textContent = this.t(titles[type] || type);
    this.renderInfo(type);
    this.showOnly('info');
  }

  closeInfo() {
    const target = this.infoReturn || 'menu';
    if (target === 'hud') this.showGame(); else this.showOnly(target);
  }

  renderInfo(type) {
    const content = this.root.querySelector('#info-content');
    if (type === 'how') {
      content.innerHTML = `<p>${this.t('tutorialBody')}</p><div class="key-list"><div><span>Move / الحركة</span><kbd>WASD · Stick</kbd></div><div><span>Shoot / تسديد</span><kbd>Space · Hold</kbd></div><div><span>Pass / باس</span><kbd>E</kbd></div><div><span>Sprint / جري</span><kbd>Shift</kbd></div><div><span>Tackle / تدخل</span><kbd>Q</kbd></div><div><span>Switch / تبديل بالترتيب</span><kbd>C</kbd></div><div><span>Choose player / اختار لاعب</span><kbd>1–5 · Squad bar</kbd></div><div><span>Chip / لوب</span><kbd>L</kbd></div><div><span>Pause / وقفة</span><kbd>Esc · P</kbd></div></div><p>${this.t('manualHelp')}</p><h3>Real licensed assets</h3><p>Kenney Animated Characters Protagonists + Kenney environment GLB, CC0; licensed 32-panel PBR football with bundled provenance and Meshopt decoder. Original code, textures, icon and Web Audio effects. No real clubs, player likenesses or copyrighted commentary.</p><h3>Prototype scope</h3><p>Arcade active-ragdoll approximation, procedural kick/celebration poses blended over real Idle/Run clips, flat-street foot IK. Full mocap football moves, cloth clothing, online multiplayer and studio voice packs are not included in v0.3.</p>`;
    } else if (type === 'store') {
      content.innerHTML = `<p>◆ <b>${this.settings.coins}</b> ${this.t('coins')} · Unlocks are saved on this device.</p><div class="info-grid">${CELEBRATIONS.map((item) => {
        const unlocked = this.settings.unlocked.includes(item.id);
        return `<div class="info-card"><span style="color:var(--gold);font-size:24px">${icon(item.icon)}</span><strong>${item.name[this.settings.language] || item.name.en}</strong><small>${unlocked ? this.t('purchased') : `${item.cost} ◆`}</small><button class="game-button ${unlocked ? 'compact' : 'primary'}" data-action="buy" data-id="${item.id}" ${unlocked || this.settings.coins < item.cost ? 'disabled' : ''}>${unlocked ? '✓' : this.t('buy')}</button></div>`;
      }).join('')}</div>`;
    } else if (type === 'missions') {
      const missions = [
        { name: { ar: 'أول ماتش في الحومة', fr: 'Premier match', en: 'First street match' }, value: this.profile.matches, target: 1, reward: 20 },
        { name: { ar: 'سجّل 3 أهداف', fr: 'Marque 3 buts', en: 'Score 3 goals' }, value: this.profile.goals, target: 3, reward: 50 },
        { name: { ar: 'اربح ماتش', fr: 'Gagne un match', en: 'Win a match' }, value: this.profile.wins, target: 1, reward: 40 },
        { name: { ar: 'افتح احتفالين', fr: 'Débloque 2 célébrations', en: 'Unlock 2 celebrations' }, value: this.settings.unlocked.length, target: 2, reward: 20 },
      ];
      content.innerHTML = `<p>XP: <b>${this.profile.xp}</b> · Matches: <b>${this.profile.matches}</b></p>${missions.map((mission) => {
        const progress = clamp(mission.value / mission.target, 0, 1);
        return `<div class="info-card" style="margin-bottom:10px"><strong>${mission.name[this.settings.language] || mission.name.en}</strong><small>${Math.min(mission.value, mission.target)} / ${mission.target} · +${mission.reward} ◆</small><div class="mission-progress"><i style="width:${progress * 100}%"></i></div></div>`;
      }).join('')}`;
    } else if (type === 'leaders') {
      const history = this.profile.history || [];
      content.innerHTML = `<p>Local results on this device only — no online leaderboard in v0.2.</p>${history.length ? history.map((match) => `<div class="history-row"><span>${new Date(match.date).toLocaleDateString(this.settings.language === 'ar' ? 'ar-DZ' : this.settings.language)}</span><strong>${match.own} — ${match.opponent}</strong><span style="color:${match.result === 'win' ? 'var(--green-bright)' : match.result === 'loss' ? '#ff8d8d' : 'var(--gold)'}">${match.result.toUpperCase()}</span></div>`).join('') : '<p>No completed matches yet. Your results will appear here.</p>'}`;
    }
  }

  applySettings(settings) {
    this.settings = settings;
    const language = settings.language || 'ar';
    document.documentElement.lang = language;
    document.documentElement.dir = translate(language, 'dir');
    document.body.classList.remove('quality-low', 'quality-medium', 'quality-high');
    document.body.classList.add(`quality-${settings.quality}`);
    this.root.style.setProperty('--control-scale', settings.controlScale);
    this.root.style.setProperty('--control-opacity', settings.controlOpacity);
    for (const element of this.root.querySelectorAll('[data-i18n]')) element.textContent = this.t(element.dataset.i18n);
    for (const element of this.root.querySelectorAll('[data-coins]')) element.textContent = settings.coins;
    this.root.querySelectorAll('[data-team]').forEach((card) => {
      const team = TEAMS[Number(card.dataset.team)];
      card.querySelector('strong').textContent = team.name[language] || team.name.en;
    });
    this.applyControlLayout(settings.controlLayout || {});
    this._writeSettingsForm();
    this._updateSetupSelection();
  }

  _writeSettingsForm() {
    const s = this.settings;
    const values = {
      '#setting-language': s.language, '#setting-quality': s.quality, '#setting-camera': s.camera,
      '#setting-camera-zoom': s.cameraZoom ?? 1,
      '#setup-formation': s.formation || '5v5',
      '#setting-exposure': s.exposure, '#setting-saturation': s.saturation, '#setting-contrast': s.contrast,
      '#setting-fog': s.fogDensity, '#setting-resolution': s.resolutionScale,
      '#setting-sound': s.sound, '#setting-crowd': s.crowd, '#setting-commentary-language': s.commentaryLanguage,
      '#setting-control-scale': s.controlScale, '#setting-opacity': s.controlOpacity,
    };
    for (const [selector, value] of Object.entries(values)) {
      const element = this.root.querySelector(selector);
      if (element) element.value = value;
    }
    this.root.querySelector('#setting-commentary').checked = s.commentary;
    this.root.querySelector('#setting-haptics').checked = s.haptics;
    this.root.querySelector('#setting-debug').checked = Boolean(s.debug);
    this._updateRangeLabels();
  }

  collectSettings() {
    return {
      language: this.root.querySelector('#setting-language').value,
      quality: this.root.querySelector('#setting-quality').value,
      camera: this.root.querySelector('#setting-camera').value,
      cameraZoom: Number(this.root.querySelector('#setting-camera-zoom').value),
      formation: this.root.querySelector('#setup-formation')?.value || this.settings.formation || '5v5',
      exposure: Number(this.root.querySelector('#setting-exposure').value),
      saturation: Number(this.root.querySelector('#setting-saturation').value),
      contrast: Number(this.root.querySelector('#setting-contrast').value),
      fogDensity: Number(this.root.querySelector('#setting-fog').value),
      resolutionScale: Number(this.root.querySelector('#setting-resolution').value),
      sound: Number(this.root.querySelector('#setting-sound').value),
      crowd: Number(this.root.querySelector('#setting-crowd').value),
      commentary: this.root.querySelector('#setting-commentary').checked,
      commentaryLanguage: this.root.querySelector('#setting-commentary-language').value,
      haptics: this.root.querySelector('#setting-haptics').checked,
      debug: this.root.querySelector('#setting-debug').checked,
      controlScale: Number(this.root.querySelector('#setting-control-scale').value),
      controlOpacity: Number(this.root.querySelector('#setting-opacity').value),
    };
  }

  _updateRangeLabels() {
    const pairs = [['#setting-sound', '#sound-value'], ['#setting-crowd', '#crowd-value'], ['#setting-control-scale', '#scale-value'], ['#setting-opacity', '#opacity-value'], ['#setting-resolution', '#resolution-value']];
    for (const [input, output] of pairs) {
      const field = this.root.querySelector(input);
      this.root.querySelector(output).textContent = `${Math.round(Number(field.value) * 100)}%`;
    }
    const zoom = this.root.querySelector('#setting-camera-zoom');
    this.root.querySelector('#camera-zoom-value').textContent = `${Math.round(Number(zoom.value) * 100)}%`;
    for (const [input, output, digits] of [['#setting-exposure', '#exposure-value', 2], ['#setting-saturation', '#saturation-value', 2], ['#setting-contrast', '#contrast-value', 2], ['#setting-fog', '#fog-value', 3]]) {
      const field = this.root.querySelector(input);
      this.root.querySelector(output).textContent = Number(field.value).toFixed(digits);
    }
  }

  _updateSetupSelection() {
    this.root.querySelectorAll('[data-team]').forEach((card) => card.classList.toggle('selected', Number(card.dataset.team) === this.selectedTeam));
    this.root.querySelectorAll('[data-minutes]').forEach((button) => button.classList.toggle('selected', Number(button.dataset.minutes) === this.settings.matchMinutes));
  }

  selectTeam(team) { this.selectedTeam = team; this._updateSetupSelection(); }
  selectDuration(minutes) { this.settings.matchMinutes = minutes; this._updateSetupSelection(); }

  showTutorial() { this.showOnly('tutorial'); }
  closeTutorial() { this.showOnly('menu'); }

  showGoal(payload, celebration, userTeam = 0) {
    this.currentUserTeam = userTeam;
    const userScore = payload.score[this.currentUserTeam];
    const otherScore = payload.score[1 - this.currentUserTeam];
    this.root.querySelector('#goal-home').textContent = userScore;
    this.root.querySelector('#goal-away').textContent = otherScore;
    this.root.querySelector('#goal-scorer').textContent = `${payload.ownGoal ? 'OG · ' : ''}${payload.scorerName} · ${payload.minute}'`;
    this.renderCelebrations(celebration.selected);
    this.root.querySelector('#goal-overlay').classList.add('active');
    this.root.querySelector('#touch-controls').classList.remove('active');
  }

  renderCelebrations(selected) {
    const container = this.root.querySelector('#celebration-options');
    container.innerHTML = CELEBRATIONS.filter((item) => this.settings.unlocked.includes(item.id)).map((item) => `<button data-action="celebration" data-id="${item.id}" class="${item.id === selected ? 'selected' : ''}">${icon(item.icon)}${item.name[this.settings.language] || item.name.en}</button>`).join('');
  }

  updateCelebration(celebration) {
    this.root.querySelector('#celebration-timer').textContent = celebration.selectionTime.toFixed(1);
    for (const button of this.root.querySelectorAll('#celebration-options [data-id]')) {
      button.classList.toggle('selected', button.dataset.id === celebration.selected);
      button.disabled = celebration.selectionTime <= 0;
    }
  }

  hideGoal() { this.root.querySelector('#goal-overlay').classList.remove('active'); }

  showFulltime(payload, match, reward) {
    const user = match.userTeam;
    const home = TEAMS[user], away = TEAMS[1 - user];
    this.root.querySelector('#final-home-name').textContent = home.name[this.settings.language] || home.name.en;
    this.root.querySelector('#final-away-name').textContent = away.name[this.settings.language] || away.name.en;
    this.root.querySelector('#final-home-score').textContent = payload.score[user];
    this.root.querySelector('#final-away-score').textContent = payload.score[1 - user];
    const possession = match.possessionPercent();
    const rows = [
      { label: this.t('possession'), values: possession, suffix: '%' },
      { label: this.t('shots'), values: [match.stats[user].shots, match.stats[1 - user].shots] },
      { label: this.t('passes'), values: [match.stats[user].passes, match.stats[1 - user].passes] },
      { label: this.t('fouls'), values: [match.stats[user].fouls, match.stats[1 - user].fouls] },
      { label: this.settings.language === 'ar' ? 'التصديات' : 'Saves', values: [match.stats[user].saves, match.stats[1 - user].saves] },
    ];
    this.root.querySelector('#match-stats').innerHTML = rows.map((row) => {
      const max = Math.max(1, ...row.values);
      return `<div class="stat-row"><b>${row.values[0]}${row.suffix || ''}</b><span>${row.label}</span><b>${row.values[1]}${row.suffix || ''}</b><div class="stat-bars"><i style="width:${row.values[0] / max * 100}%"></i><i style="width:${row.values[1] / max * 100}%"></i></div></div>`;
    }).join('');
    const candidates = match.players.filter((player) => player.team === user);
    candidates.sort((a, b) => (b.matchGoals || 0) - (a.matchGoals || 0) || b.skill - a.skill);
    const motm = candidates[0];
    this.root.querySelector('#motm-name').textContent = `${motm.name} · ${motm.number}`;
    this.root.querySelector('#motm-rating').textContent = (7.4 + motm.skill + (motm.matchGoals || 0) * 0.8).toFixed(1);
    this.root.querySelector('#reward-coins').textContent = reward;
    this.showOnly('fulltime');
    this.setHudVisible(false);
    this.hideGoal();
    this.root.classList.remove('in-match');
    document.body.classList.remove('in-match');
  }

  updateHUD(snapshot, userTeam = 0) {
    this.currentUserTeam = userTeam;
    const other = 1 - userTeam;
    const home = TEAMS[userTeam], away = TEAMS[other];
    this.root.querySelector('#hud-home-short').textContent = home.short;
    this.root.querySelector('#hud-away-short').textContent = away.short;
    this.root.querySelector('#hud-home-color').style.background = home.color;
    this.root.querySelector('#hud-away-color').style.background = away.color;
    const homeScore = this.root.querySelector('#hud-home-score');
    const awayScore = this.root.querySelector('#hud-away-score');
    if (Number(homeScore.textContent) !== snapshot.score[userTeam]) { homeScore.textContent = snapshot.score[userTeam]; homeScore.classList.remove('bump'); void homeScore.offsetWidth; homeScore.classList.add('bump'); }
    if (Number(awayScore.textContent) !== snapshot.score[other]) { awayScore.textContent = snapshot.score[other]; awayScore.classList.remove('bump'); void awayScore.offsetWidth; awayScore.classList.add('bump'); }
    this.root.querySelector('#hud-clock').textContent = snapshot.mode === 'training' ? this._realClock(snapshot.time) : formatClock(snapshot.time, snapshot.duration);
    this.root.querySelector('#hud-mode').textContent = snapshot.mode === 'training' ? 'TRAINING ∞' : (snapshot.formation || '5v5').toUpperCase();
    this._updateSquadSelector(snapshot, userTeam);
    const controlled = snapshot.players.find((player) => player.id === snapshot.controlledId);
    if (controlled) {
      this.root.querySelector('#hud-player-name').textContent = `${controlled.name} · ${controlled.number}`;
      this.root.querySelector('#stamina-fill').style.width = `${controlled.stamina * 100}%`;
    }
    this.root.querySelector('#power-fill').style.width = `${clamp(snapshot.charge / 1.25, 0, 1) * 100}%`;
    this._drawMinimap(snapshot);
    const countdown = this.root.querySelector('#countdown');
    if (snapshot.state === 'countdown') {
      const value = String(Math.max(1, Math.ceil(snapshot.countdown)));
      if (value !== this.lastCountdown) {
        countdown.textContent = value; countdown.classList.remove('pop'); void countdown.offsetWidth; countdown.classList.add('pop'); this.lastCountdown = value;
      }
    } else if (this.lastCountdown !== null) {
      countdown.textContent = '' ; countdown.classList.remove('pop'); this.lastCountdown = null;
    }
  }

  _updateSquadSelector(snapshot, userTeam) {
    const container = this.root.querySelector('#squad-buttons');
    if (!container) return;
    const players = snapshot.players.filter((player) => player.team === userTeam)
      .sort((a, b) => a.index - b.index || a.id - b.id);
    const signature = `${userTeam}:${snapshot.formation}:${players.map((player) => player.id).join(',')}`;
    if (signature !== this.squadSignature) {
      container.replaceChildren();
      this.squadButtons.clear();
      for (const player of players) {
        const button = document.createElement('button');
        button.type = 'button';
        button.className = 'squad-player';
        button.dataset.action = 'select-player';
        button.dataset.playerIndex = String(player.index);
        button.dataset.playerId = String(player.id);
        const order = player.index + 1;
        button.setAttribute('aria-label', `${player.name} · squad ${order} · shirt ${player.number} · ${player.role}`);
        const number = document.createElement('b');
        // Large 1–5 labels match number keys and fixed-order SWITCH. The small
        // label retains the real shirt number so the two cannot be confused.
        number.textContent = String(order);
        const role = document.createElement('small');
        role.textContent = `${player.number} · ${player.role}`;
        button.append(number, role);
        container.append(button);
        this.squadButtons.set(player.id, button);
      }
      this.squadSignature = signature;
    }
    for (const player of players) {
      const button = this.squadButtons.get(player.id);
      if (!button) continue;
      const selected = player.id === snapshot.controlledId;
      button.classList.toggle('selected', selected);
      button.classList.toggle('has-ball', player.id === snapshot.ballOwnerId);
      button.classList.toggle('unavailable', player.fall > 0 || player.recovering > 0);
      button.setAttribute('aria-pressed', String(selected));
      button.title = `${player.name} · squad ${player.index + 1} · shirt ${player.number} · ${player.role}`;
    }
  }

  _realClock(seconds) {
    const minutes = Math.floor(seconds / 60);
    return `${String(minutes).padStart(2, '0')}:${String(Math.floor(seconds % 60)).padStart(2, '0')}`;
  }

  _drawMinimap(snapshot) {
    const canvas = this.root.querySelector('#minimap');
    const ctx = canvas.getContext('2d');
    const w = canvas.width, h = canvas.height;
    ctx.clearRect(0, 0, w, h);
    ctx.fillStyle = 'rgba(20,43,29,.88)'; ctx.fillRect(0, 0, w, h);
    ctx.strokeStyle = 'rgba(235,231,211,.48)'; ctx.lineWidth = 1;
    ctx.strokeRect(12, 7, w - 24, h - 14);
    ctx.beginPath(); ctx.moveTo(12, h / 2); ctx.lineTo(w - 12, h / 2); ctx.stroke();
    ctx.beginPath(); ctx.arc(w / 2, h / 2, 12, 0, Math.PI * 2); ctx.stroke();
    ctx.strokeStyle = '#e8e1cb'; ctx.strokeRect(w / 2 - 13, 7, 26, 7); ctx.strokeRect(w / 2 - 13, h - 14, 26, 7);
    const mapX = (x) => w / 2 + x / 15 * (w / 2 - 12);
    const mapY = (z) => h / 2 + z / 22 * (h / 2 - 7);
    for (const player of snapshot.players) {
      ctx.beginPath(); ctx.arc(mapX(player.x), mapY(player.z), player.id === snapshot.controlledId ? 4 : 3, 0, Math.PI * 2);
      ctx.fillStyle = player.team === 0 ? '#19d47c' : '#f04b52'; ctx.fill();
      if (player.id === snapshot.controlledId) { ctx.strokeStyle = '#f4c542'; ctx.lineWidth = 2; ctx.stroke(); }
    }
    ctx.beginPath(); ctx.arc(mapX(snapshot.ball.x), mapY(snapshot.ball.z), 2.4, 0, Math.PI * 2); ctx.fillStyle = '#fff'; ctx.fill();
  }

  toast(message, duration = 2400) {
    const toast = this.root.querySelector('#toast');
    toast.textContent = message; toast.classList.add('visible');
    clearTimeout(this.toastTimer);
    this.toastTimer = setTimeout(() => toast.classList.remove('visible'), duration);
  }

  caption(message) {
    const caption = this.root.querySelector('#commentary-caption');
    caption.textContent = message; caption.classList.add('visible');
    clearTimeout(this.captionTimer);
    this.captionTimer = setTimeout(() => caption.classList.remove('visible'), 3600);
  }
}
