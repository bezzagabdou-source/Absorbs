/**
 * ALGER HOMTI — entry point.
 * Creates the game, boots it, and exposes a small debug handle for the CI
 * smoke test (window.__ALGER).
 */

import { Game } from './game.js';
import { paintIcon } from './ui/logo.js';

const boot = async () => {
  const game = new Game();
  window.__ALGER = game;
  window.__ALGER_READY = false;
  try {
    await game.boot();
    window.__ALGER_READY = true;
  } catch (e) {
    console.error('[ALGER HOMTI] boot failed', e);
    window.__ALGER_ERROR = String(e && e.stack ? e.stack : e);
    const bootEl = document.getElementById('boot');
    const stepEl = document.getElementById('bootStep');
    if (stepEl) stepEl.textContent = 'تعذر تشغيل اللعبة: ' + (e?.message || e);
    if (bootEl) bootEl.classList.remove('hidden');
  }

  window.__ALGER_ICON = paintIcon;
};

if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', boot);
else boot();

export { paintIcon };
