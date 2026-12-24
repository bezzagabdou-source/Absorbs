import { specOf, type CarSpec } from './specs.ts';
/** What the workshop did to one car. Parts have three stages; the sliders are the owner's own setting. */
export interface Tune { engine: number; turbo: number; gearbox: number; tyres: number; brakes: number; susp: number; weight: number; nitro: number; /** -1 short gears … 1 long gears */ final: number; /** 0 as built … 1 lowest */ low: number; /** -1 soft … 1 hard */ stiff: number; /** -1 rear … 1 front */ bias: number; rim: number; rimC: string; neon: string; glass: number; matt: number; wing: number; hex: string }
export const STOCK: Tune = { engine: 0, turbo: 0, gearbox: 0, tyres: 0, brakes: 0, susp: 0, weight: 0, nitro: 0, final: 0, low: 0, stiff: 0, bias: 0, rim: 0, rimC: '#c9ccd1', neon: '', glass: 0, matt: 0, wing: 0, hex: '' };
export type Part = 'engine' | 'turbo' | 'gearbox' | 'tyres' | 'brakes' | 'susp' | 'weight' | 'nitro';
export const PARTS: { id: Part; name: string; what: string[]; cost: number; view: string }[] = [
  { id: 'engine', name: 'المحرك', what: ['فلتر هواء وبرمجة', 'أعمدة كامات ومكابس مطروقة', 'محرك سباق كامل'], cost: 600, view: 'front' },
  { id: 'turbo', name: 'التيربو', what: ['تيربو أكبر', 'مبرد هواء أمامي', 'تيربو مزدوج'], cost: 550, view: 'front' },
  { id: 'gearbox', name: 'علبة السرعات', what: ['دبرياج رياضي', 'تروس قصيرة', 'علبة سباق تتابعية'], cost: 400, view: 'under' },
  { id: 'tyres', name: 'العجلات', what: ['مطاط رياضي', 'مطاط نصف سباق', 'مطاط سباق'], cost: 450, view: 'wheel' },
  { id: 'brakes', name: 'الفرامل', what: ['أقراص مهوّاة', 'ملاقط بستة مكابس', 'أقراص كربون'], cost: 350, view: 'wheel' },
  { id: 'susp', name: 'التعليق', what: ['نوابض رياضية', 'مساعدات قابلة للضبط', 'تعليق سباق'], cost: 400, view: 'wheel' },
  { id: 'weight', name: 'تخفيف الوزن', what: ['مقاعد خفيفة', 'غطاء محرك كربون', 'كربون كامل'], cost: 500, view: 'side' },
  { id: 'nitro', name: 'النيترو', what: ['قارورة صغيرة', 'قارورتان', 'نظام سباق'], cost: 650, view: 'rear' },
];
const K: Record<string, number> = { D: 0.5, C: 0.7, B: 1, A: 1.5, S: 2.2 };
/** price of the next stage of a part */
export const priceOf = (c: CarSpec, p: (typeof PARTS)[0], stage: number) => Math.round((p.cost * (K[c.klass] ?? 1) * [1, 2, 3.6][stage - 1]) / 50) * 50;
const pick = (l: number[], k: number) => l[Math.max(0, Math.min(l.length - 1, Math.round(k)))];
/** the car as it leaves the workshop: the physics, the garage and the sound all read this copy */
export function tuned(c: CarSpec, t?: Partial<Tune>): CarSpec {
  if (!t) return c; const q: Tune = { ...STOCK, ...t }; const rev = 1 + pick([0, 0.02, 0.045, 0.075], q.engine), eng = 1 + pick([0, 0.08, 0.17, 0.28], q.engine), tb = pick([0, 0.08, 0.17, 0.28], q.turbo); const lo = c.torque[0][0], hi = c.redline;
  /* a turbo gives little at low revs and most of it from the middle on */ const torque = c.torque.map(([r, n]): [number, number] => { const u = Math.min(1, Math.max(0, ((r - lo) / (hi - lo)) * 1.9)); return [Math.round(r * (r > hi * 0.5 ? rev : 1)), Math.round(n * eng * (1 + tb * u * u * (3 - 2 * u)))]; });
  const stiff = pick([1, 1.1, 1.24, 1.4], q.susp) * (1 + q.stiff * 0.22), grip = pick([0, 0.045, 0.09, 0.15], q.tyres);
  return { ...c, torque, redline: Math.round((c.redline * rev) / 50) * 50, mass: Math.round(c.mass * pick([1, 0.965, 0.925, 0.88], q.weight)), final: c.final * (1 + pick([0, 0.01, 0.03, 0.05], q.gearbox)) * (1 - q.final * 0.14), shiftK: pick([1, 0.72, 0.48, 0.24], q.gearbox), brake: Math.round(c.brake * pick([1, 1.13, 1.27, 1.45], q.brakes)), bias: Math.min(0.78, Math.max(0.46, c.bias + q.bias * 0.09)), mu: c.mu + grip + pick([0, 0.01, 0.02, 0.035], q.susp), muRear: c.muRear + grip + pick([0, 0.01, 0.02, 0.035], q.susp) + (q.wing ? 0.025 : 0), spring: c.spring * stiff, damp: c.damp * Math.sqrt(stiff), arb: c.arb * pick([1, 1.15, 1.35, 1.6], q.susp), com: c.com - pick([0, 0.01, 0.02, 0.03], q.susp) - q.low * 0.025, down: c.down + [0, 0.35, 0.8][q.wing], cda: c.cda * [1, 1.03, 1.07][q.wing], nos: pick([0, 2.4, 3.8, 5.6], q.nitro), low: q.low * 0.055 };
}
/** highest power in horsepower */
export const power = (c: CarSpec) => Math.round(Math.max(...curve(c).map(q => q[2])));
/** revs, torque and power every hundred revs */
export function curve(c: CarSpec): [number, number, number][] { const o: [number, number, number][] = []; const T = c.torque; for (let r = 1000; r <= c.redline; r += 100) { let n = T[T.length - 1][1]; for (let i = 1; i < T.length; i++) if (r <= T[i][0]) { n = T[i - 1][1] + ((T[i][1] - T[i - 1][1]) * (r - T[i - 1][0])) / (T[i][0] - T[i - 1][0]); break; } o.push([r, n, ((n * r) / 9549) * 1.341]); } return o; }
export const top = (c: CarSpec) => { /* drag against power; the last gear sets the other limit */ const kw = power(c) / 1.341, air = Math.cbrt((kw * 1000 * 0.9) / (0.6 * c.cda)), gear = (c.redline / 9.549 / (c.gears[c.gears.length - 1] * c.final)) * 0.33; return Math.min(air, gear) * 3.6; };
export { specOf };
/** seconds from standstill to 100 km/h: the best gear at every speed, held back by grip, air and the time of each gear change */
export function sprint(c: CarSpec) { const cv = curve(c), R = 0.33, grip = c.drive > 0.02 && c.drive < 0.98 ? 0.92 : 0.6; let v = 0.5, t = 0, g = 0; const tq = (r: number) => cv[Math.max(0, Math.min(cv.length - 1, Math.round((r - 1000) / 100)))][1]; while (v < 27.8 && t < 30) { while (g < c.gears.length - 1 && (v / R) * c.gears[g] * c.final * 9.549 > c.redline) { g++; t += 0.17 * (c.shiftK ?? 1); } const rpm = Math.max(1800, (v / R) * c.gears[g] * c.final * 9.549), F = Math.min((tq(rpm) * c.gears[g] * c.final * 0.88) / R, c.mu * c.mass * 9.81 * grip) - 0.6 * c.cda * v * v; v += (F / c.mass) * 0.01; t += 0.01; } return t; }
