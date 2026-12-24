/** The car factory behind the eastern ring road, in world metres: x to the east, z to the south. Shared by the map, the physics, the enemies' path finding and the 3D model. */
export interface Block { x: number; z: number; hx: number; hz: number; h: number; k: 'wall' | 'hall' | 'glass' | 'crate' | 'line' | 'robot' | 'column' | 'desk' | 'container' | 'booth' | 'shelf' | 'power' }
export const AREA = { x0: 470, x1: 607, z0: -4, z1: 144 }; export const HALL = { x0: 516, x1: 592, z0: 36, z1: 104, h: 8.6 }; export const GATE = { x: 474, z0: 61, z1: 79 };
const B: Block[] = []; const box = (k: Block['k'], x0: number, x1: number, z0: number, z1: number, h: number) => B.push({ k, x: (x0 + x1) / 2, z: (z0 + z1) / 2, hx: (x1 - x0) / 2, hz: (z1 - z0) / 2, h });
const T = 0.2; const w = 3.1;
box('wall', 474 - T, 474 + T, 0, GATE.z0, w); box('wall', 474 - T, 474 + T, GATE.z1, 140, w); box('wall', 474, 604, 0 - T, T, w); box('wall', 474, 604, 140 - T, 140 + T, w); box('wall', 604 - T, 604 + T, 0, 140, w); box('booth', 477, 480.4, 81, 85, 2.7);
// hall: a big shutter in the middle, a small door to the left of it and one at the back
const H = HALL, h = H.h; box('hall', H.x0 - T, H.x0 + T, H.z0, 46, h); box('hall', H.x0 - T, H.x0 + T, 48.2, 66, h); box('hall', H.x0 - T, H.x0 + T, 74, H.z1, h); box('hall', H.x0, H.x1, H.z0 - T, H.z0 + T, h); box('hall', H.x0, H.x1, H.z1 - T, H.z1 + T, h); box('hall', H.x1 - T, H.x1 + T, H.z0, 90, h); box('hall', H.x1 - T, H.x1 + T, 92.2, H.z1, h);
// two production lines with welding robots
export const LINES_Z = [51, 90]; export const SHELLS: [number, number][] = []; export const ROBOTS: { x: number; z: number; a: number }[] = []; for (const z of LINES_Z) { box('line', 528, 566, z - 1.35, z + 1.35, 0.5); for (let i = 0; i < 6; i++) SHELLS.push([531.5 + i * 6.2, z]); for (let i = 0; i < 5; i++) for (const s of [-1, 1]) { const x = 534.6 + i * 6.2, zz = z + s * 2.75; ROBOTS.push({ x, z: zz, a: s > 0 ? Math.PI : 0 }); B.push({ k: 'robot', x, z: zz, hx: 0.5, hz: 0.5, h: 1.5 }); } }
for (const x of [530, 544, 558]) for (const z of [61.5, 78.5]) B.push({ k: 'column', x, z, hx: 0.28, hz: 0.28, h: 8.4 });
// the glass vault with the prototype, and the control room
export const VAULT = { x: 580.5, z: 70, yaw: -Math.PI / 2 }; box('glass', 571, 590, 59.9, 60.1, 3.4); box('glass', 571, 590, 79.9, 80.1, 3.4); box('glass', 570.9, 571.1, 60, 66, 3.4); box('glass', 570.9, 571.1, 74, 80, 3.4); box('hall', 589.8, 590.2, 60, 80, 3.6);
box('hall', 575.8, 576.2, 36, 41.5, 3.4); box('hall', 575.8, 576.2, 43.7, 52, 3.4); box('hall', 576, 592, 51.8, 52.2, 3.4); box('desk', 582, 588.6, 38.2, 39.2, 1.05); export const CONSOLE = { x: 585, z: 40.4 };
// cover: pallets of parts, shelves, engines
for (const [x, z, a, b, y] of [[522, 63.5, 1, 0.8, 1.15], [523.2, 77, 0.8, 1.1, 1.15], [536.5, 66.6, 1.3, 0.7, 1.1], [539, 74, 0.7, 1.2, 1.2], [550, 65, 0.8, 1, 1.15], [551.5, 75, 1.2, 0.8, 1.1], [563.5, 66.2, 0.8, 1.1, 1.15], [564, 74.6, 1, 0.8, 1.15], [525, 57.5, 1.1, 0.8, 1.2], [570.5, 56.2, 0.8, 0.8, 1.2], [570, 85, 1, 1, 1.2], [580, 46, 1, 0.7, 1.1], [520.5, 41, 0.9, 0.9, 1.7], [521, 98.5, 0.9, 0.9, 1.7]] as number[][]) B.push({ k: 'crate', x, z, hx: a, hz: b, h: y });
for (const x of [534, 544, 554]) { B.push({ k: 'shelf', x, z: 38.2, hx: 3.4, hz: 0.7, h: 3.2 }); B.push({ k: 'shelf', x, z: 101.8, hx: 3.4, hz: 0.7, h: 3.2 }); }
// yard
for (const [x, z, a, b] of [[488, 20, 6.1, 1.22], [488, 23.2, 6.1, 1.22], [503, 16, 1.22, 6.1], [492, 118, 6.1, 1.22], [507, 124, 1.22, 6.1], [492, 44, 1.22, 6.1], [496.5, 98, 6.1, 1.22], [540, 16, 6.1, 1.22], [560, 14, 6.1, 1.22], [552, 124, 6.1, 1.22]]) B.push({ k: 'container', x, z, hx: a, hz: b, h: 2.6 });
for (const [x, z] of [[486, 57], [500, 62.5], [501.5, 78.6], [508, 52.5], [488, 90]]) B.push({ k: 'crate', x, z, hx: 1, hz: 0.8, h: 1.15 }); B.push({ k: 'power', x: 514.9, z: 88, hx: 0.6, hz: 1.4, h: 2 }); export const POWER = { x: 513, z: 88 };
export const BLOCKS = B;
/** things that open; the numbers are the closed opening */
export const DOORS = { boom: { x: GATE.x, z: 70, hx: 0.12, hz: 8.8, h: 1.1 }, shutter: { x: H.x0, z: 70, hx: 0.12, hz: 4, h: 5 }, vault: { x: 571, z: 70, hx: 0.08, hz: 4, h: 3.4 } }; export type DoorId = keyof typeof DOORS;
export const inHall = (x: number, z: number) => x > H.x0 - 0.3 && x < H.x1 && z > H.z0 && z < H.z1;
/** parked cars of the staff, lamps and their light */
export const STAFF: [number, number, number][] = [[482, 104, 0], [485.2, 104, 0], [491.6, 104, Math.PI], [494.8, 104, 0], [520, 118, 1.57], [520, 24, 1.57], [528, 24, 1.57]];
export const LAMPS: [number, number, number, number][] = [[484, 50, 15, 1.4], [484, 92, 15, 1.4], [505, 70, 17, 1.6], [506, 30, 15, 1.2], [506, 110, 15, 1.2], [540, 25, 16, 1], [560, 116, 16, 1], ...[526, 541, 556, 571, 584].flatMap(x => [46, 58, 70, 82, 95].map(z => [x, z, 12, 1.15] as [number, number, number, number]))];
