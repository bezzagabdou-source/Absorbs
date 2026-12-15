/* DZ World — input.js
 * Keyboard + mouse/touch input:
 *  · WASD / arrows to move, Shift to run, Space to jump, E to enter/exit a car,
 *    C to switch camera, T to change time of day, M for the map, H to hide HUD.
 *  · Touch: left virtual stick (DOM), drag on the canvas to look around,
 *    right-side buttons (jump / run / car) wired from main.js.
 */
import { clamp } from "./utils.js";

export class Input {
  constructor(canvas) {
    this.canvas = canvas;
    this.keys = new Set();
    this.stick = { x: 0, y: 0, active: false, id: null, cx: 0, cy: 0 };
    this.look = { dx: 0, dy: 0, dragging: false, lastX: 0, lastY: 0, id: null, pinch: 0, zoom: 0 };
    this.runHeld = false;
    this.actions = { jump: false, car: false, cam: false, time: false, map: false, hud: false, shot: false };
    this.isTouch = "ontouchstart" in window || navigator.maxTouchPoints > 0;

    /* ── keyboard ── */
    window.addEventListener("keydown", (e) => {
      if (e.repeat) return;
      const k = e.key.toLowerCase();
      if (["arrowup", "arrowdown", "arrowleft", "arrowright", " "].includes(k)) e.preventDefault();
      this.keys.add(k);
      if (k === " " || k === "spacebar") this.actions.jump = true;
      if (k === "e") this.actions.car = true;
      if (k === "c") this.actions.cam = true;
      if (k === "t") this.actions.time = true;
      if (k === "m") this.actions.map = true;
      if (k === "h") this.actions.hud = true;
      if (k === "p") this.actions.shot = true;
    });
    window.addEventListener("keyup", (e) => this.keys.delete(e.key.toLowerCase()));
    window.addEventListener("blur", () => this.keys.clear());

    /* ── pointer look (mouse drag + touch drag) ── */
    canvas.addEventListener("pointerdown", (e) => {
      if (e.pointerType === "mouse" && e.button !== 0) return;
      this.look.dragging = true; this.look.id = e.pointerId;
      this.look.lastX = e.clientX; this.look.lastY = e.clientY;
      canvas.setPointerCapture?.(e.pointerId);
    });
    canvas.addEventListener("pointermove", (e) => {
      if (!this.look.dragging || e.pointerId !== this.look.id) return;
      const dx = e.clientX - this.look.lastX, dy = e.clientY - this.look.lastY;
      this.look.lastX = e.clientX; this.look.lastY = e.clientY;
      this.look.dx += dx; this.look.dy += dy;
    });
    const endLook = (e) => { if (e.pointerId === this.look.id) { this.look.dragging = false; this.look.id = null; } };
    canvas.addEventListener("pointerup", endLook);
    canvas.addEventListener("pointercancel", endLook);
    canvas.addEventListener("wheel", (e) => { e.preventDefault(); this.look.zoom += Math.sign(e.deltaY) * 0.8; }, { passive: false });
    canvas.addEventListener("contextmenu", (e) => e.preventDefault());

    /* ── virtual stick ── */
    const stickEl = document.getElementById("stick");
    const knob = document.getElementById("stick-knob");
    this._stickEl = stickEl; this._knob = knob;
    const stickStart = (e) => {
      e.preventDefault();
      const r = stickEl.getBoundingClientRect();
      this.stick.active = true; this.stick.id = e.pointerId;
      this.stick.cx = r.left + r.width / 2; this.stick.cy = r.top + r.height / 2;
      stickMove(e);
    };
    const stickMove = (e) => {
      if (!this.stick.active || e.pointerId !== this.stick.id) return;
      e.preventDefault();
      const maxR = 44;
      let dx = e.clientX - this.stick.cx, dy = e.clientY - this.stick.cy;
      const len = Math.hypot(dx, dy);
      if (len > maxR) { dx = (dx / len) * maxR; dy = (dy / len) * maxR; }
      this.stick.x = dx / maxR; this.stick.y = dy / maxR;
      knob.style.transform = `translate(${dx}px, ${dy}px)`;
    };
    const stickEnd = (e) => {
      if (e.pointerId !== this.stick.id) return;
      this.stick.active = false; this.stick.id = null; this.stick.x = 0; this.stick.y = 0;
      knob.style.transform = "translate(0px, 0px)";
    };
    stickEl.addEventListener("pointerdown", stickStart);
    stickEl.addEventListener("pointermove", stickMove);
    stickEl.addEventListener("pointerup", stickEnd);
    stickEl.addEventListener("pointercancel", stickEnd);
  }

  /** horizontal input vector: x = strafe (right+), y = forward+ ; magnitude ≤ 1 */
  moveVector() {
    let x = 0, y = 0;
    const k = this.keys;
    if (k.has("w") || k.has("arrowup")) y += 1;
    if (k.has("s") || k.has("arrowdown")) y -= 1;
    if (k.has("d") || k.has("arrowright")) x += 1;
    if (k.has("a") || k.has("arrowleft")) x -= 1;
    if (this.stick.active) { x += this.stick.x; y += -this.stick.y; }
    const len = Math.hypot(x, y);
    if (len > 1) { x /= len; y /= len; }
    return { x, y };
  }
  running() {
    return this.keys.has("shift") || this.runHeld;
  }
  /** consume look deltas accumulated since last frame */
  takeLook() {
    const d = { dx: this.look.dx, dy: this.look.dy, zoom: this.look.zoom };
    this.look.dx = 0; this.look.dy = 0; this.look.zoom = 0;
    return d;
  }
  takeAction(name) {
    if (this.actions[name]) { this.actions[name] = false; return true; }
    return false;
  }
  /** called by UI buttons (touch) */
  triggerAction(name) { this.actions[name] = true; }
}
