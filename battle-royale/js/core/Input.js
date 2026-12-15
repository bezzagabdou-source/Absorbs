import { DEFAULT_KEYBINDS } from './Constants.js';

/**
 * Unified input handler supporting desktop keyboard/mouse with Pointer Lock,
 * fully rebindable key map, invert-Y, sensitivity, and optional mobile touch joysticks.
 */
export class InputManager {
  constructor(canvas, settings = {}) {
    this.canvas = canvas;
    this.keybinds = { ...DEFAULT_KEYBINDS, ...(settings.keybinds || {}) };
    this.sensitivity = settings.sensitivity ?? 1.0;
    this.invertY = !!settings.invertY;
    this.touchMode = !!settings.touchMode;

    this.keysDown = new Set();
    this.keysPressed = new Set();
    this.mouseButtons = new Set();
    this.mousePressed = new Set();
    this.mouseDX = 0;
    this.mouseDY = 0;
    this.wheelDelta = 0;
    this.pointerLocked = false;
    this.lockedEnabled = true;

    // Virtual touch state
    this.touchMove = { x: 0, y: 0 };
    this.touchLook = { x: 0, y: 0 };
    this.touchFire = false;
    this.touchADS = false;
    this.touchJump = false;
    this.touchCrouch = false;
    this.touchReload = false;
    this.touchSprint = false;
    this.touchInteract = false;

    this._rebindingAction = null;
    this._onRebindDone = null;
    this._listeners = [];
    this._bindEvents();
  }

  _addListener(target, type, fn, opts) {
    target.addEventListener(type, fn, opts);
    this._listeners.push({ target, type, fn, opts });
  }

  _bindEvents() {
    this._addListener(window, 'keydown', (e) => {
      if (this._rebindingAction) {
        e.preventDefault();
        if (e.code !== 'Escape') {
          this.keybinds[this._rebindingAction] = e.code;
        }
        const done = this._onRebindDone;
        this._rebindingAction = null;
        this._onRebindDone = null;
        if (done) done(this.keybinds);
        return;
      }

      if (['Tab', 'Space', 'F3', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(e.code)) {
        if (this.pointerLocked || e.code === 'F3' || e.code === 'Tab') {
          e.preventDefault();
        }
      }
      if (!this.keysDown.has(e.code)) {
        this.keysPressed.add(e.code);
      }
      this.keysDown.add(e.code);
    });

    this._addListener(window, 'keyup', (e) => {
      this.keysDown.delete(e.code);
    });

    this._addListener(window, 'blur', () => {
      this.keysDown.clear();
      this.mouseButtons.clear();
    });

    this._addListener(document, 'pointerlockchange', () => {
      this.pointerLocked = document.pointerLockElement === this.canvas;
      if (this.onPointerLockChange) this.onPointerLockChange(this.pointerLocked);
    });

    this._addListener(window, 'mousemove', (e) => {
      if (!this.pointerLocked) return;
      const mult = 0.0022 * this.sensitivity;
      this.mouseDX += e.movementX * mult;
      this.mouseDY += e.movementY * mult * (this.invertY ? -1 : 1);
    });

    this._addListener(this.canvas, 'mousedown', (e) => {
      if (!this.mouseButtons.has(e.button)) this.mousePressed.add(e.button);
      this.mouseButtons.add(e.button);
      if (e.button === 1) e.preventDefault();
      if (this.lockedEnabled && !this.touchMode && !this.pointerLocked) {
        this.requestLock();
      }
    });

    this._addListener(window, 'mouseup', (e) => {
      this.mouseButtons.delete(e.button);
    });

    this._addListener(this.canvas, 'wheel', (e) => {
      if (!this.pointerLocked) return;
      this.wheelDelta += Math.sign(e.deltaY);
      e.preventDefault();
    }, { passive: false });

    this._addListener(this.canvas, 'contextmenu', (e) => e.preventDefault());
  }

  requestLock() {
    if (this.touchMode || !this.lockedEnabled) return;
    try {
      if (this.canvas.requestPointerLock) {
        const res = this.canvas.requestPointerLock();
        if (res && typeof res.catch === 'function') res.catch(() => {});
      }
    } catch {
      // Ignore pointer lock rejection in automated/iframe contexts
    }
  }

  exitLock() {
    try {
      if (document.pointerLockElement && document.exitPointerLock) {
        document.exitPointerLock();
      }
    } catch {
      // Ignore
    }
  }

  startRebind(action, onDone) {
    this._rebindingAction = action;
    this._onRebindDone = onDone;
  }

  cancelRebind() {
    this._rebindingAction = null;
    this._onRebindDone = null;
  }

  setSettings(settings) {
    if (settings.sensitivity !== undefined) this.sensitivity = settings.sensitivity;
    if (settings.invertY !== undefined) this.invertY = !!settings.invertY;
    if (settings.touchMode !== undefined) this.touchMode = !!settings.touchMode;
    if (settings.keybinds) this.keybinds = { ...DEFAULT_KEYBINDS, ...settings.keybinds };
  }

  isDown(action) {
    if (this.touchMode) {
      if (action === 'sprint' && this.touchSprint) return true;
      if (action === 'jump' && this.touchJump) return true;
      if (action === 'crouch' && this.touchCrouch) return true;
      if (action === 'reload' && this.touchReload) return true;
      if (action === 'interact' && this.touchInteract) return true;
    }
    const code = this.keybinds[action] || action;
    return this.keysDown.has(code);
  }

  wasPressed(action) {
    const code = this.keybinds[action] || action;
    return this.keysPressed.has(code);
  }

  isCodePressed(code) {
    return this.keysPressed.has(code);
  }

  isMouseDown(button) {
    if (this.touchMode) {
      if (button === 0 && this.touchFire) return true;
      if (button === 2 && this.touchADS) return true;
    }
    return this.mouseButtons.has(button);
  }

  wasMousePressed(button) {
    return this.mousePressed.has(button);
  }

  getMoveAxis() {
    let x = 0, z = 0;
    if (this.isDown('forward')) z += 1;
    if (this.isDown('backward')) z -= 1;
    if (this.isDown('right')) x += 1;
    if (this.isDown('left')) x -= 1;
    if (this.touchMode) {
      x += this.touchMove.x;
      z -= this.touchMove.y;
    }
    const len = Math.hypot(x, z);
    if (len > 1) {
      x /= len;
      z /= len;
    }
    return { x, z };
  }

  consumeLookDelta() {
    let dx = this.mouseDX;
    let dy = this.mouseDY;
    if (this.touchMode) {
      const tMult = 0.045 * this.sensitivity;
      dx += this.touchLook.x * tMult;
      dy += this.touchLook.y * tMult * (this.invertY ? -1 : 1);
      this.touchLook.x = 0;
      this.touchLook.y = 0;
    }
    this.mouseDX = 0;
    this.mouseDY = 0;
    return { dx, dy };
  }

  consumeWheel() {
    const w = this.wheelDelta;
    this.wheelDelta = 0;
    return w;
  }

  /**
   * Clears one-shot pressed events at the end of each simulation tick.
   */
  endTick() {
    this.keysPressed.clear();
    this.mousePressed.clear();
    this.touchJump = false;
    this.touchReload = false;
  }

  dispose() {
    for (const l of this._listeners) {
      l.target.removeEventListener(l.type, l.fn, l.opts);
    }
    this._listeners.length = 0;
  }
}
