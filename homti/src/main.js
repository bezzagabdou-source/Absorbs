import { HomtiGame } from './Game.js';

// Android back button: return true only when Android should exit the app.
window.homtiBack = () => {
  const game = window.__HOMTI_GAME__;
  if (!game?.ready) return true;
  if (game.root.classList.contains('editing-controls')) { game.handleAction('done-controls'); return false; }
  if (game.ui.currentScreen === 'settings') { game.handleAction('close-settings'); return false; }
  if (game.ui.currentScreen === 'info') { game.handleAction('close-info'); return false; }
  if (game.ui.currentScreen === 'tutorial') { game.handleAction('skip-tutorial'); return false; }
  if (game.paused) { game.togglePause(); return false; }
  if (game.match.mode !== 'demo' && ['playing', 'countdown'].includes(game.match.state)) { game.togglePause(); return false; }
  if (game.ui.currentScreen !== 'menu') { game.quitToMenu(); return false; }
  return true;
};

async function boot() {
  const root = document.querySelector('#game');
  try {
    const game = new HomtiGame(root);
    window.__HOMTI_GAME__ = game;
    await game.init();
  } catch (error) {
    console.error('HOMTI boot failed:', error);
    window.__HOMTI_ERROR__ = error.message;
    const loading = document.querySelector('#loading');
    loading.classList.add('active');
    const card = loading.querySelector('.loading-card');
    card.innerHTML = `<p class="eyebrow">HOMTI · LOAD ERROR</p><h2>ما قدرنا نحمّلو الحومة</h2><p class="muted">${String(error.message).replace(/[<>&]/g, '')}</p><p class="tip">Check that WebGL is enabled and all local licensed assets are present, then reload.</p><button class="game-button primary" onclick="location.reload()">Retry / عاود</button>`;
  }
}

boot();
