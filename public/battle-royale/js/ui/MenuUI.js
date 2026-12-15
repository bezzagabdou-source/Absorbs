import { t, I18N } from '../data/I18n.js';
import { BUY_STATION_CATALOG } from '../data/ItemsData.js';
import { TIME_PRESETS, WEATHER_PRESETS, QUALITY_PRESETS } from '../core/Constants.js';

/**
 * Manages Loading Screen, Main Menu, Settings Modal (including EN/AR RTL & Keybind Rebinding),
 * Pause Menu, Buy Station Modal, Full-Screen Map Overlay, and End-of-Match Summary.
 */
export class MenuUI {
  constructor(settings, callbacks) {
    this.settings = settings;
    this.cb = callbacks; // { onDeploy, onResume, onSettingsChanged, onRebind, onBuy, onMainMenu, onPingMap }

    this.el = {
      loading: document.getElementById('loading-screen'),
      loadBar: document.getElementById('loading-bar-fill'),
      loadText: document.getElementById('loading-text'),
      menu: document.getElementById('main-menu'),
      pause: document.getElementById('pause-menu'),
      settingsModal: document.getElementById('settings-modal'),
      buyModal: document.getElementById('buy-modal'),
      buyList: document.getElementById('buy-list'),
      buyCash: document.getElementById('buy-cash'),
      mapModal: document.getElementById('map-modal'),
      endModal: document.getElementById('end-modal'),
      endTitle: document.getElementById('end-title'),
      endStats: document.getElementById('end-stats'),
      keybindList: document.getElementById('keybind-list'),
    };

    this._bindControls();
    this.applyLanguage(settings.language || 'en');
  }

  _bindControls() {
    const on = (id, ev, fn) => {
      const node = document.getElementById(id);
      if (node) node.addEventListener(ev, fn);
    };

    on('btn-deploy', 'click', () => this.cb.onDeploy());
    on('btn-open-settings', 'click', () => this.openSettings());
    on('btn-pause-settings', 'click', () => this.openSettings());
    on('btn-close-settings', 'click', () => this.closeSettings());
    on('btn-resume', 'click', () => this.cb.onResume());
    on('btn-pause-menu', 'click', () => this.cb.onMainMenu());
    on('btn-end-again', 'click', () => this.cb.onDeploy());
    on('btn-end-menu', 'click', () => this.cb.onMainMenu());
    on('btn-close-buy', 'click', () => this.toggleBuy(false));
    on('btn-close-map', 'click', () => this.toggleMap(false));

    // Quick lobby dropdowns on Main Menu
    const bindSelect = (id, key, cast = (v) => v) => {
      const el = document.getElementById(id);
      if (!el) return;
      el.value = String(this.settings[key]);
      el.addEventListener('change', () => {
        this.settings[key] = cast(el.value);
        if (key === 'language') this.applyLanguage(this.settings.language);
        this.cb.onSettingsChanged(this.settings, key);
      });
    };

    bindSelect('opt-mode', 'mode');
    bindSelect('opt-difficulty', 'difficulty');
    bindSelect('opt-time', 'timeOfDay');
    bindSelect('opt-weather', 'weather');
    bindSelect('opt-quality', 'quality');
    bindSelect('opt-language', 'language');
    bindSelect('set-quality', 'quality');
    bindSelect('set-language', 'language');
    bindSelect('set-perspective', 'perspective');

    const bindCheck = (id, key) => {
      const el = document.getElementById(id);
      if (!el) return;
      el.checked = !!this.settings[key];
      el.addEventListener('change', () => {
        this.settings[key] = el.checked;
        this.cb.onSettingsChanged(this.settings, key);
      });
    };
    bindCheck('opt-gulag', 'gulagEnabled');
    bindCheck('opt-contracts', 'contractsEnabled');
    bindCheck('set-invertY', 'invertY');
    bindCheck('set-motionBlur', 'motionBlur');
    bindCheck('set-damageNums', 'damageNumbers');
    bindCheck('set-autoPickup', 'autoPickupAmmo');
    bindCheck('set-touch', 'touchMode');

    const bindRange = (id, valId, key, fmt = (v) => v) => {
      const el = document.getElementById(id);
      const vEl = document.getElementById(valId);
      if (!el) return;
      el.value = String(this.settings[key]);
      if (vEl) vEl.textContent = fmt(this.settings[key]);
      el.addEventListener('input', () => {
        const num = parseFloat(el.value);
        this.settings[key] = num;
        if (vEl) vEl.textContent = fmt(num);
        this.cb.onSettingsChanged(this.settings, key);
      });
    };
    bindRange('set-fov', 'val-fov', 'fov', (v) => `${Math.round(v)}°`);
    bindRange('set-sens', 'val-sens', 'sensitivity', (v) => v.toFixed(2));
    bindRange('set-master', 'val-master', 'masterVolume', (v) => `${Math.round(v * 100)}%`);
    bindRange('set-sfx', 'val-sfx', 'sfxVolume', (v) => `${Math.round(v * 100)}%`);
    bindRange('set-amb', 'val-amb', 'ambienceVolume', (v) => `${Math.round(v * 100)}%`);

    // Full-map ping on click
    const fullMap = document.getElementById('full-map-canvas');
    if (fullMap) {
      fullMap.addEventListener('contextmenu', (e) => {
        e.preventDefault();
        if (this.cb.onPingMap) this.cb.onPingMap(e.clientX, e.clientY);
      });
    }

    this._renderKeybinds();
  }

  _renderKeybinds() {
    if (!this.el.keybindList) return;
    const actions = [
      ['forward', 'Move Forward'], ['backward', 'Move Backward'], ['left', 'Strafe Left'], ['right', 'Strafe Right'],
      ['jump', 'Jump / Parachute'], ['sprint', 'Sprint'], ['crouch', 'Crouch / Slide'], ['prone', 'Prone'],
      ['reload', 'Reload'], ['interact', 'Interact / Loot'], ['leanLeft', 'Lean Left'], ['leanRight', 'Lean Right'],
      ['grenade', 'Throw Grenade'], ['melee', 'Melee Knife'], ['armorPlate', 'Armor Plate'], ['heal', 'Use Med'],
      ['map', 'Tactical Map'], ['inventory', 'Inventory'], ['perspective', '1P / 3P Camera'], ['buyStation', 'Buy Station'],
    ];
    this.el.keybindList.innerHTML = '';
    for (const [act, label] of actions) {
      const row = document.createElement('div');
      row.className = 'kb-row';
      row.innerHTML = `<span>${label}</span>`;
      const btn = document.createElement('button');
      btn.className = 'kb-btn';
      btn.textContent = (this.settings.keybinds?.[act] || act).replace('Key', '').replace('Digit', '');
      btn.addEventListener('click', () => {
        btn.textContent = '...';
        this.cb.onRebind(act, (updated) => {
          this.settings.keybinds = { ...updated };
          this._renderKeybinds();
          this.cb.onSettingsChanged(this.settings, 'keybinds');
        });
      });
      row.appendChild(btn);
      this.el.keybindList.appendChild(row);
    }
  }

  applyLanguage(lang) {
    const dict = I18N[lang] || I18N.en;
    document.documentElement.dir = dict.dir;
    document.documentElement.lang = lang;
    document.querySelectorAll('[data-i18n]').forEach((el) => {
      const key = el.getAttribute('data-i18n');
      if (dict[key]) el.textContent = dict[key];
    });
  }

  setLoading(pct, message) {
    if (this.el.loadBar) this.el.loadBar.style.width = `${Math.round(pct * 100)}%`;
    if (this.el.loadText && message) this.el.loadText.textContent = message;
  }

  hideLoading() {
    if (this.el.loading) this.el.loading.classList.add('hidden');
  }

  showMainMenu(show) {
    if (this.el.menu) this.el.menu.classList.toggle('hidden', !show);
    if (show) {
      if (this.el.pause) this.el.pause.classList.add('hidden');
      if (this.el.endModal) this.el.endModal.classList.add('hidden');
    }
  }

  showPause(show) {
    if (this.el.pause) this.el.pause.classList.toggle('hidden', !show);
  }

  openSettings() {
    if (this.el.settingsModal) this.el.settingsModal.classList.remove('hidden');
  }

  closeSettings() {
    if (this.el.settingsModal) this.el.settingsModal.classList.add('hidden');
  }

  toggleMap(show) {
    if (!this.el.mapModal) return false;
    const next = show !== undefined ? show : this.el.mapModal.classList.contains('hidden');
    this.el.mapModal.classList.toggle('hidden', !next);
    return next;
  }

  toggleBuy(show, cash = 0) {
    if (!this.el.buyModal) return false;
    const next = show !== undefined ? show : this.el.buyModal.classList.contains('hidden');
    this.el.buyModal.classList.toggle('hidden', !next);
    if (next && this.el.buyList) {
      if (this.el.buyCash) this.el.buyCash.textContent = `$${cash}`;
      this.el.buyList.innerHTML = '';
      for (const item of BUY_STATION_CATALOG) {
        const card = document.createElement('button');
        card.className = 'buy-card';
        card.disabled = cash < item.price;
        card.innerHTML = `<div class="buy-name">${item.name}</div><div class="buy-desc">${item.desc}</div><div class="buy-price">$${item.price}</div>`;
        card.addEventListener('click', () => {
          const ok = this.cb.onBuy(item);
          if (ok) this.toggleBuy(false);
        });
        this.el.buyList.appendChild(card);
      }
    }
    return next;
  }

  showEndScreen(victory, stats) {
    if (!this.el.endModal) return;
    this.el.endModal.classList.remove('hidden');
    const lang = this.settings.language || 'en';
    if (this.el.endTitle) {
      this.el.endTitle.textContent = victory ? t(lang, 'victory') : t(lang, 'defeat');
      this.el.endTitle.className = `end-title ${victory ? 'win' : 'lose'}`;
    }
    const acc = stats.shotsFired > 0 ? Math.round((stats.shotsHit / stats.shotsFired) * 100) : 0;
    const mins = Math.floor(stats.survived / 60);
    const secs = String(stats.survived % 60).padStart(2, '0');
    if (this.el.endStats) {
      this.el.endStats.innerHTML = `
        <div class="stat-box"><span>${t(lang, 'placement')}</span><strong>#${stats.placement} / 100</strong></div>
        <div class="stat-box"><span>${t(lang, 'kills')}</span><strong>${stats.kills}</strong></div>
        <div class="stat-box"><span>${t(lang, 'damageDealt')}</span><strong>${Math.round(stats.damage)}</strong></div>
        <div class="stat-box"><span>${t(lang, 'accuracy')}</span><strong>${acc}%</strong></div>
        <div class="stat-box"><span>${t(lang, 'survival')}</span><strong>${mins}:${secs}</strong></div>
      `;
    }
  }
}
