import { Game } from './Game.ts';
const g = new Game(document.getElementById('view') as HTMLCanvasElement); (window as unknown as { game: Game }).game = g;
g.start().catch(e => { console.error(e); g.ui.fail('تعذّر التشغيل: ' + (e instanceof Error ? e.message : String(e))); });
