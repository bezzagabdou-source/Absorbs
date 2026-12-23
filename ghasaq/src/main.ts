import { Game } from './Game.ts'; import { note } from './render/path.ts';
const g = new Game(document.getElementById('view') as HTMLCanvasElement); (window as unknown as { game: Game }).game = g;
addEventListener('unhandledrejection', e => note(e.reason)); addEventListener('error', e => note(e.message));
g.start().catch(e => { console.error(e); g.ui.fail('تعذّر التشغيل: ' + (e instanceof Error ? e.message : String(e))); });
