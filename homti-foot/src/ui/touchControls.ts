import type { ControlSettings } from '../core/types.ts';
import type { InputManager } from '../core/input.ts';
import { t } from '../data/localization.ts';

/**
 * Multi-touch floating virtual joystick + ergonomic right-thumb button arc.
 * Adapted from iampopovich/OpenPitchbox (src/game/touch_controls.gd, MIT) and
 * Godot multitouch_view pointer isolation.
 */
export class TouchControlsUI {
  readonly root: HTMLDivElement;
  private readonly stickZone: HTMLDivElement;
  private readonly stickBase: HTMLDivElement;
  private readonly stickKnob: HTMLDivElement;
  private readonly btnPad: HTMLDivElement;
  private readonly shootRing: SVGCircleElement;
  private readonly passBtn: HTMLButtonElement;
  private readonly shootBtn: HTMLButtonElement;
  private readonly lobBtn: HTMLButtonElement;
  private readonly skillBtn: HTMLButtonElement;
  private readonly runBtn: HTMLButtonElement;
  private readonly switchBtn: HTMLButtonElement;

  private stickPointerId: number | null = null;
  private stickOriginX = 0;
  private stickOriginY = 0;
  private skillStartX = 0;
  private skillStartY = 0;
  private readonly input: InputManager;
  private settings: ControlSettings;

  constructor(input: InputManager, settings: ControlSettings) {
    this.input = input;
    this.settings = structuredClone(settings);

    this.root = document.createElement('div');
    this.root.className = 'touch-layer';

    // Left floating joystick area
    this.stickZone = document.createElement('div');
    this.stickZone.className = 'stick-zone';
    this.stickBase = document.createElement('div');
    this.stickBase.className = 'stick-base';
    this.stickKnob = document.createElement('div');
    this.stickKnob.className = 'stick-knob';
    this.stickBase.appendChild(this.stickKnob);
    this.stickZone.appendChild(this.stickBase);

    // Right thumb button arc
    this.btnPad = document.createElement('div');
    this.btnPad.className = 'action-pad';

    this.passBtn = this.makeBtn('btn-pass', t('btn_pass'));
    this.shootBtn = this.makeBtn('btn-shoot', t('btn_shoot'));
    this.shootBtn.insertAdjacentHTML(
      'beforeend',
      `<svg class="charge-svg" viewBox="0 0 80 80"><circle class="charge-track" cx="40" cy="40" r="36"/><circle class="charge-fill" cx="40" cy="40" r="36"/></svg>`
    );
    this.shootRing = this.shootBtn.querySelector('.charge-fill') as SVGCircleElement;
    this.lobBtn = this.makeBtn('btn-lob', t('btn_lob'));
    this.skillBtn = this.makeBtn('btn-skill', t('btn_skill'));
    this.runBtn = this.makeBtn('btn-run', t('btn_sprint'));
    this.switchBtn = this.makeBtn('btn-switch', t('btn_switch'));

    this.btnPad.append(this.passBtn, this.shootBtn, this.lobBtn, this.skillBtn, this.runBtn, this.switchBtn);
    this.root.append(this.stickZone, this.btnPad);

    this.bindEvents();
    this.applySettings(settings);
  }

  private makeBtn(cls: string, label: string): HTMLButtonElement {
    const b = document.createElement('button');
    b.type = 'button';
    b.className = `touch-btn ${cls}`;
    b.textContent = label;
    return b;
  }

  applySettings(settings: ControlSettings): void {
    this.settings = structuredClone(settings);
    this.root.classList.toggle('left-handed', settings.handedness === 'left');
    this.root.style.setProperty('--btn-scale', String(settings.buttonScale));
    this.root.style.setProperty('--btn-opacity', String(settings.buttonOpacity));
    this.root.style.setProperty('--btn-off-x', `${settings.offsetX}px`);
    this.root.style.setProperty('--btn-off-y', `${settings.offsetY}px`);
    this.refreshLabels();
  }

  refreshLabels(): void {
    this.passBtn.textContent = t('btn_pass');
    this.shootBtn.childNodes[0].textContent = t('btn_shoot');
    this.lobBtn.textContent = t('btn_lob');
    this.skillBtn.textContent = t('btn_skill');
    this.runBtn.textContent = t('btn_sprint');
    this.switchBtn.textContent = t('btn_switch');
  }

  updateContext(hasBall: boolean, chargeRatio: number, ctxAction: string): void {
    // Charge ring SVG stroke
    const circumference = 2 * Math.PI * 36;
    this.shootRing.style.strokeDasharray = `${circumference}`;
    this.shootRing.style.strokeDashoffset = `${circumference * (1 - chargeRatio)}`;
    this.shootBtn.classList.toggle('charging', chargeRatio > 0.04);

    // Dynamic contextual labels matching possession
    if (!hasBall) {
      this.skillBtn.textContent = t('btn_tackle');
    } else if (ctxAction === 'volley') {
      this.shootBtn.childNodes[0].textContent = 'VOLLEY';
    } else if (ctxAction === 'header') {
      this.shootBtn.childNodes[0].textContent = 'HEAD';
    } else {
      this.shootBtn.childNodes[0].textContent = t('btn_shoot');
      this.skillBtn.textContent = t('btn_skill');
    }
  }

  setVisible(vis: boolean): void {
    this.root.style.display = vis ? 'block' : 'none';
  }

  private bindEvents(): void {
    const maxR = 46;

    this.stickZone.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      if (this.stickPointerId !== null) return;
      this.stickPointerId = e.pointerId;
      this.stickZone.setPointerCapture(e.pointerId);
      const rect = this.stickZone.getBoundingClientRect();
      this.stickOriginX = e.clientX;
      this.stickOriginY = e.clientY;
      this.stickBase.style.left = `${e.clientX - rect.left}px`;
      this.stickBase.style.top = `${e.clientY - rect.top}px`;
      this.stickBase.classList.add('active');
      this.stickKnob.style.transform = `translate(-50%, -50%)`;
    });

    this.stickZone.addEventListener('pointermove', (e) => {
      if (e.pointerId !== this.stickPointerId) return;
      e.preventDefault();
      const dx = e.clientX - this.stickOriginX;
      const dy = e.clientY - this.stickOriginY;
      const d = Math.hypot(dx, dy);
      const cl = Math.min(maxR, d);
      const nx = d > 0.5 ? (dx / d) * cl : 0;
      const ny = d > 0.5 ? (dy / d) * cl : 0;
      this.stickKnob.style.transform = `translate(calc(-50% + ${nx}px), calc(-50% + ${ny}px))`;
      this.input.setTouchStick(nx / maxR, ny / maxR);
    });

    const releaseStick = (e: PointerEvent) => {
      if (e.pointerId !== this.stickPointerId) return;
      this.stickPointerId = null;
      this.stickBase.classList.remove('active');
      this.stickKnob.style.transform = `translate(-50%, -50%)`;
      this.input.setTouchStick(0, 0);
    };
    this.stickZone.addEventListener('pointerup', releaseStick);
    this.stickZone.addEventListener('pointercancel', releaseStick);

    // Action buttons with pointer isolation & swipe skill detection
    const tap = (el: HTMLButtonElement, fn: () => void) => {
      el.addEventListener('pointerdown', (e) => {
        e.preventDefault();
        e.stopPropagation();
        el.classList.add('pressed');
        fn();
        if (this.settings.haptics && navigator.vibrate) {
          try { navigator.vibrate(10); } catch {}
        }
      });
      const up = () => el.classList.remove('pressed');
      el.addEventListener('pointerup', up);
      el.addEventListener('pointercancel', up);
      el.addEventListener('pointerleave', up);
    };

    tap(this.passBtn, () => this.input.triggerPass());
    tap(this.lobBtn, () => this.input.triggerLob());
    tap(this.switchBtn, () => this.input.triggerSwitch());

    this.shootBtn.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      e.stopPropagation();
      this.shootBtn.classList.add('pressed');
      this.input.triggerShootDown();
    });
    const relShoot = (e: PointerEvent) => {
      e.preventDefault();
      this.shootBtn.classList.remove('pressed');
      this.input.triggerShootUp();
    };
    this.shootBtn.addEventListener('pointerup', relShoot);
    this.shootBtn.addEventListener('pointercancel', relShoot);

    this.skillBtn.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      e.stopPropagation();
      this.skillBtn.classList.add('pressed');
      this.skillStartX = e.clientX;
      this.skillStartY = e.clientY;
    });
    const relSkill = (e: PointerEvent) => {
      this.skillBtn.classList.remove('pressed');
      const sx = e.clientX - this.skillStartX;
      const sy = e.clientY - this.skillStartY;
      this.input.triggerSkill(Math.abs(sx) > 12 ? sx / 40 : 0, Math.abs(sy) > 12 ? sy / 40 : 0);
    };
    this.skillBtn.addEventListener('pointerup', relSkill);
    this.skillBtn.addEventListener('pointercancel', () => this.skillBtn.classList.remove('pressed'));

    this.runBtn.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      e.stopPropagation();
      this.runBtn.classList.add('pressed');
      this.input.setTouchSprint(true);
    });
    const relRun = () => {
      this.runBtn.classList.remove('pressed');
      this.input.setTouchSprint(false);
    };
    this.runBtn.addEventListener('pointerup', relRun);
    this.runBtn.addEventListener('pointercancel', relRun);
    this.runBtn.addEventListener('pointerleave', relRun);
  }
}
