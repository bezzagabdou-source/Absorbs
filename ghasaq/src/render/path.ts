/** Which road the picture takes to the screen: 0 WebGPU, 1 WebGL2, 2 WebGL2 without the effects chain (last resort).
 *  Apple's browsers start on 1: their WebGPU is young and can leave the canvas empty without reporting anything. A road that showed nothing is remembered and skipped next time. */
export type Path = 0 | 1 | 2;
const KEY = 'ghasaq.path', DAYS = 14 * 864e5; const q = new URLSearchParams(location.search);
const stored = (): number => { try { const [l, t] = (localStorage.getItem(KEY) || '0,0').split(',').map(Number); return Date.now() - t < DAYS ? l : 0; } catch { return 0; } };
export const path: Path = (q.has('webgpu') ? 0 : Math.min(2, Math.max(q.has('safe') ? 2 : q.has('webgl') || /Apple/.test(navigator.vendor) ? 1 : 0, stored()))) as Path;
/** remembers that this road failed; false when there is none left */
export function nextPath(): boolean { if (path >= 2 || q.has('webgpu')) return false; try { localStorage.setItem(KEY, path + 1 + ',' + Date.now()); return true; } catch { return false; } }
/** the first few problems, shown to the player if nothing works, so a screenshot is enough to find the cause */
export const notes: string[] = []; export const note = (m: unknown) => { const s = String(m instanceof Error ? m.message : m).slice(0, 160); if (notes.length < 3 && !notes.includes(s)) notes.push(s); };
/** true when the canvas shows nothing at all. Must run in the same task as the drawing. */
let probe: CanvasRenderingContext2D | null = null;
export function blank(c: HTMLCanvasElement): boolean { if (!probe) { const p = document.createElement('canvas'); p.width = 24; p.height = 12; probe = p.getContext('2d', { willReadFrequently: true }); } if (!probe) return false; probe.clearRect(0, 0, 24, 12); probe.drawImage(c, 0, 0, 24, 12); const d = probe.getImageData(0, 0, 24, 12).data; for (let i = 0; i < d.length; i += 4) if (d[i + 3] > 20 && Math.max(d[i], d[i + 1], d[i + 2]) > 9) return false; return true; }
