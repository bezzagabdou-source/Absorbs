import './ui/styles.css';
import { AssetLoader } from './core/assetLoader.ts';
import { loadProfileSync } from './core/storage.ts';
import { setLanguage, t } from './data/localization.ts';
import { GameEngine } from './render/gameEngine.ts';
import { UIManager } from './ui/uiManager.ts';

function hasWebGL2(): boolean {
  try {
    const c = document.createElement('canvas');
    return !!(window.WebGL2RenderingContext && c.getContext('webgl2')) || !!c.getContext('webgl');
  } catch {
    return false;
  }
}

async function boot(): Promise<void> {
  const canvas = document.getElementById('game-canvas') as HTMLCanvasElement | null;
  const uiRoot = document.getElementById('ui-root');
  if (!canvas || !uiRoot) return;

  const profile = loadProfileSync();
  setLanguage(profile.settings.language);

  if (!hasWebGL2()) {
    uiRoot.innerHTML = `<div class="ui-screen loading-screen"><div class="brand-mark">HOMTI <span>FOOT</span></div><p>${t('err_webgl')}</p></div>`;
    return;
  }

  let ui: UIManager;
  const engine = new GameEngine(canvas, profile, {
    onHud: (snap) => ui?.updateHud(snap),
    onPerf: (perf) => ui?.updatePerf(perf),
    onMatchEnd: (sim) => ui?.handleMatchEnded(sim),
    onContextLost: () => ui?.showError('WebGL context lost. Tap Retry to resume.'),
  });

  ui = new UIManager(uiRoot, engine, profile);

  // Global error boundary so players never hit a frozen blank screen
  window.addEventListener('error', (ev) => {
    console.error('[HOMTI FOOT]', ev.error ?? ev.message);
  });
  window.addEventListener('unhandledrejection', (ev) => {
    console.error('[HOMTI FOOT async]', ev.reason);
  });

  // Loading tips in Darija/EN/FR while initializing
  const tips = [t('loading_tip_1'), t('loading_tip_2'), t('loading_tip_3'), t('loading_tip_4')];
  const loader = new AssetLoader();
  await loader.runPipeline(
    [
      { label: tips[0], run: () => new Promise((r) => setTimeout(r, 80)) },
      { label: tips[1], run: () => engine.loadMap('cite') },
      { label: tips[2], run: () => new Promise((r) => setTimeout(r, 80)) },
    ],
    (p) => ui.showLoading(((p.done + 0.5) / p.total) * 100, p.label)
  );

  ui.showScreen('menu');

  // Register PWA service worker in production builds only (prevents stale dev caches)
  if (import.meta.env.PROD && 'serviceWorker' in navigator) {
    navigator.serviceWorker.register('./sw.js').catch(() => {});
  }
}

boot().catch((err) => {
  console.error('Boot failed:', err);
});
