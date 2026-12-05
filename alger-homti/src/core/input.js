/**
 * ALGER HOMTI — input layer.
 *
 * Unifies keyboard + mouse (desktop / CI smoke test) with the on-screen thumb
 * stick and look zone (mobile). Produces one input state that the player,
 * vehicles and camera all read from.
 */

import { clamp } from './math.js';

export class Input {
  constructor(canvas) {
    this.canvas = canvas;
    this.keys = new Set();
    this.state = {
      moveX: 0,
      moveY: 0,
      run: false,
      jump: false,
      action: false,
      brake: false,
      horn: false,
      throttle: 0,
      steer: 0,
      lookDX: 0,
      lookDY: 0,
      pointerLocked: false,
    };
    this.mouseDown = false;
    this.touchEnabled = 'ontouchstart' in window || navigator.maxTouchPoints > 0;
    this._stickTouch = null;
    this._lookTouch = null;
    this.stickVec = { x: 0, y: 0 };
    this._bindKeyboard();
    this._bindMouse();
    this._bindTouch();
    this.onAction = null;
    this.onToggleSmoke = null;
    this.onWeapon = null;
    this.onPause = null;
    this.onJump = null;
  }

  _bindKeyboard() {
    window.addEventListener('keydown', (e) => {
      if (e.repeat) return;
      const k = e.key.toLowerCase();
      this.keys.add(k);
      if (k === 'e') this.onAction?.();
      if (k === 'f') this.onToggleSmoke?.();
      if (k === 'q') this.onWeapon?.('knife');
      if (k === 'r') this.onWeapon?.('pistol');
      if (k === ' ') this.onJump?.();
      if (k === 'escape' || k === 'p') this.onPause?.();
      if ([' ', 'arrowup', 'arrowdown', 'arrowleft', 'arrowright'].includes(k)) e.preventDefault();
    });
    window.addEventListener('keyup', (e) => this.keys.delete(e.key.toLowerCase()));
    window.addEventListener('blur', () => this.keys.clear());
  }

  _bindMouse() {
    const c = this.canvas;
    c.addEventListener('mousedown', (e) => {
      this.mouseDown = true;
      if (document.pointerLockElement !== c && c.requestPointerLock) c.requestPointerLock();
    });
    window.addEventListener('mouseup', () => (this.mouseDown = false));
    window.addEventListener('mousemove', (e) => {
      if (document.pointerLockElement === c) {
        this.state.lookDX += e.movementX;
        this.state.lookDY += e.movementY;
      }
    });
    document.addEventListener('pointerlockchange', () => {
      this.state.pointerLocked = document.pointerLockElement === c;
    });
  }

  _bindTouch() {
    const stick = document.getElementById('stick');
    const knob = document.getElementById('stickKnob');
    const look = document.getElementById('lookZone');
    const R = 48;

    if (stick) {
      const onStart = (e) => {
        const t = e.changedTouches[0];
        this._stickTouch = { id: t.identifier, x0: t.clientX, y0: t.clientY };
        e.preventDefault();
      };
      const onMove = (e) => {
        if (!this._stickTouch) return;
        for (const t of e.changedTouches) {
          if (t.identifier !== this._stickTouch.id) continue;
          let dx = t.clientX - this._stickTouch.x0;
          let dy = t.clientY - this._stickTouch.y0;
          const len = Math.hypot(dx, dy);
          if (len > R) {
            dx = (dx / len) * R;
            dy = (dy / len) * R;
          }
          if (knob) knob.style.transform = `translate(${dx}px, ${dy}px)`;
          this.stickVec.x = dx / R;
          this.stickVec.y = dy / R;
        }
        e.preventDefault();
      };
      const onEnd = (e) => {
        for (const t of e.changedTouches) {
          if (this._stickTouch && t.identifier === this._stickTouch.id) {
            this._stickTouch = null;
            this.stickVec.x = 0;
            this.stickVec.y = 0;
            if (knob) knob.style.transform = 'translate(0px, 0px)';
          }
        }
      };
      stick.addEventListener('touchstart', onStart, { passive: false });
      stick.addEventListener('touchmove', onMove, { passive: false });
      stick.addEventListener('touchend', onEnd);
      stick.addEventListener('touchcancel', onEnd);
    }

    if (look) {
      const onStart = (e) => {
        for (const t of e.changedTouches) {
          if (this._lookTouch === null) {
            this._lookTouch = { id: t.identifier, x: t.clientX, y: t.clientY };
            break;
          }
        }
      };
      const onMove = (e) => {
        for (const t of e.changedTouches) {
          if (this._lookTouch && t.identifier === this._lookTouch.id) {
            this.state.lookDX += (t.clientX - this._lookTouch.x) * 1.5;
            this.state.lookDY += (t.clientY - this._lookTouch.y) * 1.5;
            this._lookTouch.x = t.clientX;
            this._lookTouch.y = t.clientY;
          }
        }
        e.preventDefault();
      };
      const onEnd = (e) => {
        for (const t of e.changedTouches) {
          if (this._lookTouch && t.identifier === this._lookTouch.id) this._lookTouch = null;
        }
      };
      look.addEventListener('touchstart', onStart, { passive: true });
      look.addEventListener('touchmove', onMove, { passive: false });
      look.addEventListener('touchend', onEnd);
      look.addEventListener('touchcancel', onEnd);
    }

    // action buttons
    document.querySelectorAll('.tbtn').forEach((btn) => {
      const fire = (e) => {
        e.preventDefault();
        const t = btn.dataset.t;
        if (t === 'jump') this.onJump?.();
        else if (t === 'action') this.onAction?.();
        else if (t === 'smoke') this.onToggleSmoke?.();
        else if (t === 'knife') this.onWeapon?.('knife');
        else if (t === 'run') this.state.run = !this.state.run;
        else if (t === 'brake') this.state.brake = true;
        else if (t === 'horn') this.state.horn = true;
        btn.classList.add('pressed');
      };
      const release = (e) => {
        const t = btn.dataset.t;
        if (t === 'brake') this.state.brake = false;
        if (t === 'horn') this.state.horn = false;
        btn.classList.remove('pressed');
      };
      btn.addEventListener('touchstart', fire, { passive: false });
      btn.addEventListener('touchend', release);
      btn.addEventListener('mousedown', fire);
      btn.addEventListener('mouseup', release);
    });
  }

  /** Produce the per-frame input snapshot. */
  update(isDriving, sens = 1) {
    const s = this.state;
    const k = this.keys;
    // keyboard movement (relative to camera on foot)
    let kx = 0;
    let ky = 0;
    if (k.has('w') || k.has('arrowup')) ky += 1;
    if (k.has('s') || k.has('arrowdown')) ky -= 1;
    if (k.has('a') || k.has('arrowleft')) kx -= 1;
    if (k.has('d') || k.has('arrowright')) kx += 1;

    s.moveX = clamp(kx + this.stickVec.x, -1, 1);
    s.moveY = clamp(ky - this.stickVec.y, -1, 1);
    s.run = k.has('shift') || s.run;

    if (isDriving) {
      // throttle from forward stick / W, steer from lateral
      s.throttle = clamp(s.moveY, -1, 1);
      s.steer = clamp(s.moveX, -1, 1);
      s.brake = s.brake || k.has(' ');
      s.horn = s.horn || k.has('h');
    } else {
      s.throttle = 0;
      s.steer = 0;
    }
    s.lookDX = 0;
    s.lookDY = 0;
    return s;
  }

  consumeLook() {
    const dx = this.state.lookDX;
    const dy = this.state.lookDY;
    this.state.lookDX = 0;
    this.state.lookDY = 0;
    return { dx, dy };
  }
}
