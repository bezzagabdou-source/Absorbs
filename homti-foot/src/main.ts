import * as THREE from 'three';
import './style.css';
import { createInitialState, FixedStepper, kickBall, stepSimulation, type InputFrame, type SimState } from './core/sim';
import { loadWasmBackend, type WasmBackend } from './core/wasm';

const canvas = document.querySelector<HTMLCanvasElement>('#world');
const must = <T extends Element>(selector: string): T => {
  const element = document.querySelector<T>(selector);
  if (!element) throw new Error(`Required game element missing: ${selector}`);
  return element;
};
const fpsLabel = must<HTMLElement>('#debug-fps');
const renderLabel = must<HTMLElement>('#debug-render');
const qualityLabel = must<HTMLElement>('#debug-quality');
const coreLabel = must<HTMLElement>('#debug-core');
const qualityPicker = must<HTMLSelectElement>('#quality');
const debugPanel = must<HTMLElement>('#debug-panel');
const toast = must<HTMLElement>('#toast');
const pauseShade = must<HTMLElement>('#pause-shade');
const tipLabel = must<HTMLElement>('#tip');
const eventLabel = must<HTMLElement>('#event-label');
const scoreHome = must<HTMLElement>('#score-home');
const scoreAway = must<HTMLElement>('#score-away');
const stickZone = must<HTMLElement>('#stick-zone');
const stickKnob = must<HTMLElement>('#stick-knob');

if (!canvas) throw new Error('The WebGL canvas could not be found.');

const tips = ['Yalla, pass it off the wall!', 'Keep a little energy for the sprint.', 'Two stones. One perfect shot.', 'Ma tdirch sprint dima — stamina mazal.'];
let tipIndex = 0;
window.setInterval(() => {
  tipIndex = (tipIndex + 1) % tips.length;
  tipLabel.textContent = tips[tipIndex] ?? tips[0] ?? '';
}, 6500);

let renderer: THREE.WebGLRenderer;
try {
  renderer = new THREE.WebGLRenderer({ canvas, antialias: false, alpha: false, powerPreference: 'low-power', stencil: false, depth: true });
} catch (error) {
  console.error('Homti Foot could not initialize WebGL.', error);
  eventLabel.textContent = 'WEBGL2 NEEDED · TRY A RECENT BROWSER';
  throw error;
}
renderer.outputColorSpace = THREE.SRGBColorSpace;
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 1.1;
renderer.shadowMap.enabled = false;

const scene = new THREE.Scene();
scene.background = new THREE.Color('#23364c');
scene.fog = new THREE.FogExp2('#7f5151', 0.014);
const camera = new THREE.PerspectiveCamera(52, 1, 0.1, 90);
camera.position.set(0.5, 8.8, 17);
camera.lookAt(0, 0.4, -1.8);
scene.add(new THREE.HemisphereLight('#a9c5df', '#8a6953', 1.8));
const sun = new THREE.DirectionalLight('#ffbf85', 2.3);
sun.position.set(-8, 14, 7);
scene.add(sun);
const warmFill = new THREE.PointLight('#ff9b53', 24, 19, 2);
warmFill.position.set(0, 5, -5);
scene.add(warmFill);

const mats = {
  road: new THREE.MeshStandardMaterial({ color: '#35383a', roughness: 0.98 }),
  roadPatch: new THREE.MeshStandardMaterial({ color: '#454343', roughness: 1 }),
  concrete: new THREE.MeshStandardMaterial({ color: '#b9aa91', roughness: 0.92 }),
  concreteShade: new THREE.MeshStandardMaterial({ color: '#877c70', roughness: 1 }),
  redBand: new THREE.MeshStandardMaterial({ color: '#875144', roughness: 0.96 }),
  balcony: new THREE.MeshStandardMaterial({ color: '#252a2c', roughness: 0.76, metalness: 0.35 }),
  windowLit: new THREE.MeshStandardMaterial({ color: '#ffc879', emissive: '#efa94f', emissiveIntensity: 1.9, roughness: 0.6 }),
  windowDark: new THREE.MeshStandardMaterial({ color: '#263340', roughness: 0.8 }),
  curb: new THREE.MeshStandardMaterial({ color: '#aaa492', roughness: 1 }),
  yellow: new THREE.MeshStandardMaterial({ color: '#d5a752', roughness: 0.85 }),
  green: new THREE.MeshStandardMaterial({ color: '#777b45', roughness: 1 }),
  leaf: new THREE.MeshStandardMaterial({ color: '#8c8b50', roughness: 0.94 }),
  leafLight: new THREE.MeshStandardMaterial({ color: '#b1a65c', roughness: 0.93 }),
  white: new THREE.MeshStandardMaterial({ color: '#d5d6d0', roughness: 0.75 }),
  ball: new THREE.MeshStandardMaterial({ color: '#eee9d7', roughness: 0.68 }),
  player: new THREE.MeshStandardMaterial({ color: '#398d68', roughness: 0.85 }),
  playerShort: new THREE.MeshStandardMaterial({ color: '#222b34', roughness: 0.9 }),
  skin: new THREE.MeshStandardMaterial({ color: '#b87553', roughness: 0.8 }),
  stone: new THREE.MeshStandardMaterial({ color: '#d8c9a6', roughness: 1 }),
};
const sharedBox = new THREE.BoxGeometry(1, 1, 1);
const unitSphere = new THREE.SphereGeometry(1, 10, 8);
const unitCylinder = new THREE.CylinderGeometry(1, 1, 1, 8);
type BoxInstance = { x: number; y: number; z: number; sx: number; sy: number; sz: number; rotation?: number; color?: THREE.ColorRepresentation };
function addBoxInstances(material: THREE.Material, items: BoxInstance[]): void {
  if (items.length === 0) return;
  const instances = new THREE.InstancedMesh(sharedBox, material, items.length);
  const transform = new THREE.Object3D();
  items.forEach((item, index) => {
    transform.position.set(item.x, item.y, item.z);
    transform.scale.set(item.sx, item.sy, item.sz);
    transform.rotation.set(0, item.rotation ?? 0, 0);
    transform.updateMatrix();
    instances.setMatrixAt(index, transform.matrix);
    if (item.color !== undefined) instances.setColorAt(index, new THREE.Color(item.color));
  });
  instances.instanceMatrix.needsUpdate = true;
  if (instances.instanceColor) instances.instanceColor.needsUpdate = true;
  scene.add(instances);
}
function addObjectInstances(geometry: THREE.BufferGeometry, material: THREE.Material, transforms: THREE.Object3D[]): void {
  if (transforms.length === 0) return;
  const instances = new THREE.InstancedMesh(geometry, material, transforms.length);
  transforms.forEach((transform, index) => {
    transform.updateMatrix();
    instances.setMatrixAt(index, transform.matrix);
  });
  instances.instanceMatrix.needsUpdate = true;
  scene.add(instances);
}

function box(x: number, y: number, z: number, sx: number, sy: number, sz: number, material: THREE.Material, parent: THREE.Object3D = scene): THREE.Mesh {
  const mesh = new THREE.Mesh(sharedBox, material);
  mesh.position.set(x, y, z);
  mesh.scale.set(sx, sy, sz);
  mesh.castShadow = false;
  mesh.receiveShadow = false;
  parent.add(mesh);
  return mesh;
}
// Street plane and a subtle repaired asphalt pattern.
box(0, -0.32, 0, 11.8, 0.48, 29, mats.road);
const asphaltPatches: BoxInstance[] = [];
for (let i = 0; i < 16; i += 1) {
  asphaltPatches.push({ x: Math.sin(i * 12.7) * 4.7, y: -0.065, z: -12 + i * 1.55, sx: 0.28 + (i % 3) * 0.2, sy: 0.018, sz: 0.65 + (i % 4) * 0.16, rotation: Math.sin(i * 3.1) * 0.3 });
}
addBoxInstances(mats.roadPatch, asphaltPatches);
box(-5.75, 0.02, 0, 0.28, 0.18, 29, mats.curb);
box(5.75, 0.02, 0, 0.28, 0.18, 29, mats.curb);
box(-6.5, 0.12, 0, 1.25, 0.18, 29, mats.concreteShade);
const wornYellow: BoxInstance[] = [];
const wornWhite: BoxInstance[] = [];
for (let i = 0; i < 18; i += 1) {
  const item = { x: i % 2 === 0 ? -5.77 : 5.77, y: 0.12, z: -13 + i * 1.6, sx: 0.18, sy: 0.035, sz: 0.72 };
  (i % 3 === 0 ? wornYellow : wornWhite).push(item);
}
addBoxInstances(mats.yellow, wornYellow);
addBoxInstances(mats.white, wornWhite);
const manhole = new THREE.Mesh(new THREE.CylinderGeometry(0.57, 0.57, 0.035, 18), new THREE.MeshStandardMaterial({ color: '#55534c', metalness: 0.43, roughness: 0.7 }));
manhole.rotation.x = Math.PI / 2;
manhole.position.set(2.7, -0.055, 3.2);
scene.add(manhole);
const litterYellow: BoxInstance[] = [];
const litterPaper: BoxInstance[] = [];
for (let i = 0; i < 18; i += 1) {
  const item = { x: -5.2 + (i * 0.79) % 10.3, y: -0.02, z: Math.cos(i * 7.4) * 11, sx: 0.055, sy: 0.012, sz: 0.12, rotation: i * 0.8 };
  (i % 2 ? litterYellow : litterPaper).push(item);
}
addBoxInstances(mats.yellow, litterYellow);
addBoxInstances(mats.concrete, litterPaper);

// Long apartment facade. Repeated windows/rails are instanced to avoid hundreds of draw calls.
box(-7.65, 0.08, -0.1, 3.45, 0.5, 29, mats.concreteShade);
box(-7.6, 1.55, 0, 3.25, 2.65, 29.4, mats.redBand);
const litWindows: BoxInstance[] = [];
const darkWindows: BoxInstance[] = [];
const sills: BoxInstance[] = [];
const balconySlabs: BoxInstance[] = [];
const balconyRails: BoxInstance[] = [];
const railUprights: BoxInstance[] = [];
const balconyCovers: BoxInstance[] = [];
const drainPipes: BoxInstance[] = [];
for (let floor = 0; floor < 6; floor += 1) {
  const y = 3.1 + floor * 2.05;
  box(-7.55, y, 0, 3.3, 1.95, 29, mats.concrete);
  drainPipes.push({ x: -5.86, y: y + 0.86, z: 0, sx: 0.13, sy: 0.15, sz: 29.15 });
  for (let bay = 0; bay < 9; bay += 1) {
    const z = -13.2 + bay * 3.25;
    const lit = (floor * 7 + bay * 3) % 5 !== 0;
    (lit ? litWindows : darkWindows).push({ x: -5.91, y: y + 0.22, z, sx: 0.1, sy: 0.83, sz: 1.15 });
    sills.push({ x: -5.78, y: y - 0.02, z, sx: 0.13, sy: 0.09, sz: 1.35 });
    balconySlabs.push({ x: -5.48, y: y + 0.48, z, sx: 0.83, sy: 0.09, sz: 1.9 });
    balconyRails.push({ x: -5.08, y: y + 0.87, z, sx: 0.05, sy: 0.68, sz: 1.84 });
    for (let bar = 0; bar < 6; bar += 1) railUprights.push({ x: -5.08, y: y + 0.87, z: z - 0.78 + bar * 0.31, sx: 0.045, sy: 0.68, sz: 0.035 });
    if ((floor + bay) % 4 === 0) balconyCovers.push({ x: -5.35, y: y + 1.01, z: z + 0.17, sx: 0.55, sy: 0.07, sz: 0.63 });
  }
}
addBoxInstances(mats.windowLit, litWindows);
addBoxInstances(mats.windowDark, darkWindows);
addBoxInstances(mats.concreteShade, sills);
addBoxInstances(mats.concreteShade, balconySlabs);
addBoxInstances(mats.balcony, balconyRails);
addBoxInstances(mats.balcony, railUprights);
addBoxInstances(mats.green, balconyCovers);
addBoxInstances(mats.concreteShade, drainPipes);
box(-7.5, 15.55, 0, 3.4, 0.35, 29.3, mats.concreteShade);
const drainGeometry = new THREE.CylinderGeometry(0.065, 0.065, 13.5, 6);
const drainInstances = new THREE.InstancedMesh(drainGeometry, mats.balcony, 4);
[-12, -5, 4.5, 12].forEach((z, index) => {
  const transform = new THREE.Object3D();
  transform.position.set(-5.8, 7.05, z);
  transform.updateMatrix();
  drainInstances.setMatrixAt(index, transform.matrix);
});
scene.add(drainInstances);
const laundry = new THREE.MeshStandardMaterial({ color: '#e2d2bd', roughness: 0.92, side: THREE.DoubleSide });
for (let i = 0; i < 4; i += 1) {
  const fabric = box(-4.98, 6.4, -3.4 + i * 0.47, 0.045, 0.85 + (i % 2) * 0.25, 0.43, i % 2 ? mats.redBand : laundry);
  fabric.rotation.z = Math.sin(i * 4) * 0.06;
}

// Quiet far-side walls and distant skyline silhouettes.
const skylineConcrete: BoxInstance[] = [];
const skylineBrick: BoxInstance[] = [];
const skylineCaps: BoxInstance[] = [];
for (let i = 0; i < 6; i += 1) {
  const z = -18 - i * 4.4;
  const h = 7 + (i % 3) * 1.2;
  (i % 2 ? skylineConcrete : skylineBrick).push({ x: 8.5, y: h / 2, z, sx: 3.4, sy: h, sz: 5.6 });
  skylineCaps.push({ x: 8.5, y: h + 0.1, z, sx: 3.55, sy: 0.25, sz: 5.8 });
}
addBoxInstances(mats.concrete, skylineConcrete);
addBoxInstances(mats.redBand, skylineBrick);
addBoxInstances(mats.concreteShade, skylineCaps);

const carPaint = new THREE.MeshStandardMaterial({ color: '#ffffff', roughness: 0.64, metalness: 0.12 });
const glassMat = new THREE.MeshStandardMaterial({ color: '#263b4b', roughness: 0.28, metalness: 0.2 });
const tireMat = new THREE.MeshStandardMaterial({ color: '#181a1a', roughness: 1 });
const headlightMat = new THREE.MeshStandardMaterial({ color: '#fff1c4', emissive: '#ffc45f', emissiveIntensity: 2.1 });
const carBodies: BoxInstance[] = [];
const carCabins: BoxInstance[] = [];
const carGlass: BoxInstance[] = [];
const carLamps: BoxInstance[] = [];
const carWheelTransforms: THREE.Object3D[] = [];
const carWheelGeometry = new THREE.CylinderGeometry(0.27, 0.27, 0.32, 8);
for (const [x, z, color, size] of [[4.8, -3.4, '#343b3c', 0.93], [4.85, 1.2, '#777c78', 0.86], [4.75, 6.1, '#5d4a41', 1], [3.3, -9.3, '#ede4ce', 1.08]] as const) {
  carBodies.push({ x, y: 0.59 * size, z, sx: 1.68 * size, sy: 0.67 * size, sz: 3.35 * size, color });
  carCabins.push({ x, y: 1.12 * size, z: z - 0.15 * size, sx: 1.42 * size, sy: 0.62 * size, sz: 1.72 * size, color });
  carGlass.push({ x, y: 1.16 * size, z: z - 0.15 * size, sx: 1.34 * size, sy: 0.44 * size, sz: 1.62 * size });
  for (const wx of [-0.81, 0.81]) for (const wz of [-1.1, 1.1]) {
    const wheel = new THREE.Object3D();
    wheel.rotation.z = Math.PI / 2;
    wheel.position.set(x + wx * size, 0.35 * size, z + wz * size);
    wheel.scale.setScalar(size);
    wheel.updateMatrix();
    carWheelTransforms.push(wheel);
  }
  for (const hx of [-0.53, 0.53]) carLamps.push({ x: x + hx * size, y: 0.7 * size, z: z - 1.69 * size, sx: 0.22 * size, sy: 0.15 * size, sz: 0.035 * size });
}
addBoxInstances(carPaint, carBodies);
addBoxInstances(carPaint, carCabins);
addBoxInstances(glassMat, carGlass);
addBoxInstances(headlightMat, carLamps);
const allWheels = new THREE.InstancedMesh(carWheelGeometry, tireMat, carWheelTransforms.length);
carWheelTransforms.forEach((wheel, index) => {
  allWheels.setMatrixAt(index, wheel.matrix);
});
allWheels.instanceMatrix.needsUpdate = true;
scene.add(allWheels);

const treeTrunk = new THREE.MeshStandardMaterial({ color: '#514336', roughness: 1 });
const trunks: THREE.Object3D[] = [];
const darkCanopies: THREE.Object3D[] = [];
const lightCanopies: THREE.Object3D[] = [];
for (const [x, z] of [[-2.9, -13.8], [0.1, -14.2], [3.05, -14.5]] as const) {
  const trunk = new THREE.Object3D(); trunk.position.set(x, 1.35, z); trunk.scale.set(0.19, 2.7, 0.19); trunks.push(trunk);
  for (let leaf = 0; leaf < 7; leaf += 1) {
    const crown = new THREE.Object3D();
    crown.position.set(x + Math.sin(leaf * 5) * 0.63, 2.55 + (leaf % 3) * 0.27, z + Math.cos(leaf * 4) * 0.55);
    crown.scale.set(0.84 + (leaf % 2) * 0.15, 0.75, 0.82);
    (leaf % 3 === 0 ? lightCanopies : darkCanopies).push(crown);
  }
}
addObjectInstances(unitCylinder, treeTrunk, trunks);
addObjectInstances(unitSphere, mats.leaf, darkCanopies);
addObjectInstances(unitSphere, mats.leafLight, lightCanopies);
const lampMaterial = new THREE.MeshStandardMaterial({ color: '#ffd78a', emissive: '#ff9a43', emissiveIntensity: 3.5 });
const haloMaterial = new THREE.MeshBasicMaterial({ color: '#ffb261', transparent: true, opacity: 0.12, depthWrite: false });
const lampPositions = [[-4.8, -10.8], [4.8, -6.5], [-4.8, 7.5]] as const;
const lampPoles: THREE.Object3D[] = [];
const lampGlobes: THREE.Object3D[] = [];
const lampHalos: THREE.Object3D[] = [];
for (const [x, z] of lampPositions) {
  const pole = new THREE.Object3D(); pole.position.set(x, 3.35, z); pole.scale.set(0.07, 6.7, 0.07); lampPoles.push(pole);
  const globe = new THREE.Object3D(); globe.position.set(x, 6.75, z); globe.scale.setScalar(0.19); lampGlobes.push(globe);
  const halo = new THREE.Object3D(); halo.position.set(x, 6.75, z); halo.scale.setScalar(0.55); lampHalos.push(halo);
}
addObjectInstances(unitCylinder, mats.balcony, lampPoles);
addObjectInstances(unitSphere, lampMaterial, lampGlobes);
addObjectInstances(new THREE.SphereGeometry(0.55, 10, 8), haloMaterial, lampHalos);
const wireMaterial = new THREE.LineBasicMaterial({ color: '#172430', transparent: true, opacity: 0.78 });
const wireCoordinates: number[] = [];
for (let wire = 0; wire < 3; wire += 1) {
  const points = [[-10, 10.7 + wire * 0.34, -8], [0, 10.35 + wire * 0.34, -2], [11, 10.9 + wire * 0.34, 4]];
  wireCoordinates.push(...points[0]!, ...points[1]!, ...points[1]!, ...points[2]!);
}
const wireGeometry = new THREE.BufferGeometry();
wireGeometry.setAttribute('position', new THREE.Float32BufferAttribute(wireCoordinates, 3));
scene.add(new THREE.LineSegments(wireGeometry, wireMaterial));
const goalStones: THREE.Object3D[] = [];
const chalkLines: BoxInstance[] = [];
for (const z of [-11.1, 11.1]) {
  for (const x of [-2.25, 2.25]) {
    const stone = new THREE.Object3D();
    stone.position.set(x, 0.08, z); stone.scale.set(1.18, 0.72, 0.9); goalStones.push(stone);
  }
  chalkLines.push({ x: 0, y: -0.055, z, sx: 4.5, sy: 0.012, sz: 0.04 });
}
addObjectInstances(new THREE.DodecahedronGeometry(0.23, 0), mats.stone, goalStones);
addBoxInstances(new THREE.MeshBasicMaterial({ color: '#e5d5b2', transparent: true, opacity: 0.4 }), chalkLines);

const player = new THREE.Group();
const body = new THREE.Mesh(new THREE.CapsuleGeometry(0.32, 0.7, 3, 7), mats.player);
body.position.y = 0.83; player.add(body);
const shorts = new THREE.Mesh(new THREE.CylinderGeometry(0.28, 0.32, 0.35, 8), mats.playerShort); shorts.position.y = 0.31; player.add(shorts);
const head = new THREE.Mesh(new THREE.SphereGeometry(0.24, 10, 8), mats.skin); head.position.y = 1.47; player.add(head);
const hair = new THREE.Mesh(new THREE.SphereGeometry(0.245, 8, 6, 0, Math.PI * 2, 0, Math.PI * 0.45), new THREE.MeshStandardMaterial({ color: '#231d1b', roughness: 1 })); hair.position.y = 1.56; player.add(hair);
const playerShadow = new THREE.Mesh(new THREE.CircleGeometry(0.46, 12), new THREE.MeshBasicMaterial({ color: '#0e1114', transparent: true, opacity: 0.32, depthWrite: false }));
playerShadow.rotation.x = -Math.PI / 2; playerShadow.position.y = -0.065; player.add(playerShadow);
scene.add(player);
const opponent = new THREE.Group();
const opponentBody = new THREE.Mesh(new THREE.CapsuleGeometry(0.31, 0.65, 3, 7), new THREE.MeshStandardMaterial({ color: '#c15c47', roughness: 0.86 })); opponentBody.position.y = 0.8; opponent.add(opponentBody);
const opponentHead = new THREE.Mesh(new THREE.SphereGeometry(0.23, 8, 7), mats.skin); opponentHead.position.y = 1.43; opponent.add(opponentHead); opponent.position.set(2.25, 0, -4.7); scene.add(opponent);
const ball = new THREE.Mesh(new THREE.SphereGeometry(0.19, 12, 10), mats.ball); scene.add(ball);
const ballLines = new THREE.Mesh(new THREE.TorusGeometry(0.115, 0.012, 4, 10), new THREE.MeshStandardMaterial({ color: '#252a2a', roughness: 0.85 })); ballLines.rotation.x = Math.PI / 2; ball.add(ballLines);
const marker = new THREE.Mesh(new THREE.RingGeometry(0.39, 0.47, 18), new THREE.MeshBasicMaterial({ color: '#9adcab', transparent: true, opacity: 0.84, side: THREE.DoubleSide })); marker.rotation.x = -Math.PI / 2; marker.position.y = -0.035; player.add(marker);

const state: SimState = createInitialState();
const stepper = new FixedStepper();
let wasmBackend: WasmBackend | null = null;
let sprintTouch = false;
let benchmarkElapsed = 0;
let overBudgetTime = 0;
let belowBudgetTime = 0;
let autoDprScale = 1;
const controls: InputFrame = { x: 0, y: 0, sprint: false };
const keys = new Set<string>();
const pointers = new Map<number, string>();
let joystickPointer: number | null = null;
let joystickOrigin = { x: 0, y: 0 };
let paused = false;
let chargeStarted = 0;
let score = 0;
let fpsSamples = 0;
let fpsElapsed = 0;
let latestFps = 60;
let currentTier = 'medium';
let selectedTier = localStorage.getItem('homti-quality') ?? 'auto';
let boostUntil = 0;
let lastTime = performance.now();
let frameTime = 16.7;
let eventClock = 0;
let ambienceTime = 0;

function applyRenderScale(): void {
  const tierCap = currentTier === 'low' ? 1 : currentTier === 'medium' ? 1.3 : 1.7;
  renderer.setPixelRatio(Math.max(0.65, Math.min(window.devicePixelRatio || 1, tierCap) * autoDprScale));
  renderer.setSize(window.innerWidth, window.innerHeight, false);
}
function setTier(tier: string): void {
  selectedTier = tier;
  localStorage.setItem('homti-quality', tier);
  currentTier = tier === 'auto' ? (window.innerWidth < 680 ? 'low' : 'medium') : tier;
  autoDprScale = 1;
  qualityPicker.value = tier;
  applyRenderScale();
  qualityLabel.textContent = `${tier.toUpperCase()} · ${currentTier.toUpperCase()}`;
}
setTier(selectedTier);

function toggleDebug(force?: boolean): void {
  debugPanel.classList.toggle('visible', force ?? !debugPanel.classList.contains('visible'));
}
function pauseMatch(force?: boolean): void {
  paused = force ?? !paused;
  pauseShade.hidden = !paused;
  if (paused) { controls.x = 0; controls.y = 0; controls.sprint = false; }
}
function doKick(kind: 'shot' | 'pass', charge = 0.48): void {
  const dx = state.ballX - state.playerX;
  const dz = state.ballZ - state.playerZ;
  if (Math.hypot(dx, dz) > 1.65) {
    eventLabel.textContent = 'GET TO THE BALL FIRST!';
    return;
  }
  if (wasmBackend) wasmBackend.kick(kind === 'shot', charge);
  else kickBall(state, kind, charge);
  eventLabel.textContent = kind === 'shot' ? 'TAKE YOUR CHANCE!' : 'PLAY IT THROUGH!';
  window.setTimeout(() => { eventLabel.textContent = 'GOLDEN HOUR · FIRST TO 3'; }, 1500);
}
function joystickMove(clientX: number, clientY: number): void {
  const rect = stickZone.getBoundingClientRect();
  const centerX = joystickOrigin.x;
  const centerY = joystickOrigin.y;
  const radius = Math.max(37, Math.min(62, rect.width * 0.46));
  const dx = clientX - centerX;
  const dy = clientY - centerY;
  const distance = Math.hypot(dx, dy);
  const amount = Math.min(1, distance / radius);
  const angleScale = distance > 0 ? amount / distance : 0;
  const nx = dx * angleScale;
  const ny = dy * angleScale;
  const dead = 0.08;
  const curve = amount <= dead ? 0 : ((amount - dead) / (1 - dead)) ** 1.2;
  const norm = amount > 0 ? curve / amount : 0;
  controls.x = nx * norm;
  controls.y = ny * norm;
  stickKnob.style.transform = `translate(${dx * angleScale * radius}px, ${dy * angleScale * radius}px)`;
}
stickZone.addEventListener('pointerdown', (event) => {
  if (paused || joystickPointer !== null) return;
  joystickPointer = event.pointerId;
  pointers.set(event.pointerId, 'stick');
  stickZone.setPointerCapture(event.pointerId);
  const rect = stickZone.getBoundingClientRect();
  joystickOrigin = {
    x: Math.max(rect.left + 62, Math.min(rect.right - 62, event.clientX)),
    y: Math.max(rect.top + 62, Math.min(rect.bottom - 62, event.clientY)),
  };
  stickZone.style.setProperty('--stick-left', `${joystickOrigin.x - rect.left}px`);
  stickZone.style.setProperty('--stick-top', `${joystickOrigin.y - rect.top}px`);
  joystickMove(event.clientX, event.clientY);
  event.preventDefault();
});
stickZone.addEventListener('pointermove', (event) => { if (event.pointerId === joystickPointer) joystickMove(event.clientX, event.clientY); });
function releaseStick(event: PointerEvent): void {
  if (event.pointerId !== joystickPointer) return;
  joystickPointer = null;
  pointers.delete(event.pointerId);
  controls.x = 0; controls.y = 0;
  stickKnob.style.transform = 'translate(0,0)';
  stickZone.style.setProperty('--stick-left', '50%');
  stickZone.style.setProperty('--stick-top', '50%');
}
stickZone.addEventListener('pointerup', releaseStick);
stickZone.addEventListener('pointercancel', releaseStick);

for (const button of document.querySelectorAll<HTMLButtonElement>('.action')) {
  const action = button.dataset.action;
  button.addEventListener('pointerdown', (event) => {
    if (paused) return;
    event.preventDefault();
    event.stopPropagation();
    button.setPointerCapture(event.pointerId);
    pointers.set(event.pointerId, action ?? '');
    button.classList.add('pressed');
    if (action === 'sprint') { sprintTouch = true; controls.sprint = true; }
    if (action === 'shoot') { chargeStarted = performance.now(); button.classList.add('charging'); }
    if (action === 'pass') doKick('pass');
    if (action === 'skill') { boostUntil = performance.now() + 350; player.rotation.y += 0.7; eventLabel.textContent = 'NICE FEET, YA KHOUYA!'; }
  });
  const release = (event: PointerEvent): void => {
    if (!pointers.has(event.pointerId)) return;
    pointers.delete(event.pointerId);
    button.classList.remove('pressed');
    if (action === 'sprint') { sprintTouch = false; controls.sprint = keys.has('shift'); }
    if (action === 'shoot') {
      const charge = Math.min(1, 0.25 + (performance.now() - chargeStarted) / 1250);
      button.classList.remove('charging');
      doKick('shot', charge);
    }
  };
  button.addEventListener('pointerup', release);
  button.addEventListener('pointercancel', release);
}

document.addEventListener('keydown', (event) => {
  if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', ' '].includes(event.key)) event.preventDefault();
  keys.add(event.key.toLowerCase());
  if (event.repeat) return;
  if (event.key === 'Escape') pauseMatch();
  if (event.key.toLowerCase() === 'f') toggleDebug();
  if (event.key.toLowerCase() === 'e') doKick('pass');
  if (event.key === ' ') chargeStarted = performance.now();
  if (event.key.toLowerCase() === 'q') { boostUntil = performance.now() + 350; }
});
document.addEventListener('keyup', (event) => {
  keys.delete(event.key.toLowerCase());
  if (event.key === ' ') doKick('shot', Math.min(1, 0.25 + (performance.now() - chargeStarted) / 1250));
});
document.addEventListener('touchmove', (event) => { if (event.target instanceof Element && event.target.closest('#controls')) event.preventDefault(); }, { passive: false });
must<HTMLButtonElement>('#pause').addEventListener('click', () => pauseMatch());
must<HTMLButtonElement>('#resume').addEventListener('click', () => pauseMatch(false));
must<HTMLButtonElement>('#toast-dismiss').addEventListener('click', () => toast.classList.add('dismissed'));
qualityPicker.value = selectedTier;
qualityPicker.addEventListener('change', () => setTier(qualityPicker.value));
must<HTMLButtonElement>('#debug-toggle').addEventListener('click', () => toggleDebug());
must<HTMLButtonElement>('#debug-close').addEventListener('click', () => toggleDebug(false));
must<HTMLButtonElement>('#settings-debug').addEventListener('click', () => { toggleDebug(true); pauseMatch(false); });

function resetBall(): void {
  state.ballX = 0; state.ballZ = 0.3; state.ballVx = 0; state.ballVz = 0;
  state.playerX = -1; state.playerZ = 3.4;
  state.velocityX = 0; state.velocityZ = 0;
  wasmBackend?.reset();
}
function renderFrame(now: number): void {
  requestAnimationFrame(renderFrame);
  const delta = Math.min(0.1, Math.max(0, (now - lastTime) / 1000));
  lastTime = now;
  frameTime += (delta * 1000 - frameTime) * 0.08;
  fpsSamples += 1;
  fpsElapsed += delta;
  ambienceTime += delta;
  if (fpsElapsed >= 0.5) {
    latestFps = fpsSamples / Math.max(0.001, fpsElapsed);
    fpsLabel.textContent = `${latestFps.toFixed(0)} fps · ${frameTime.toFixed(1)} ms`;
    const info = renderer.info;
    renderLabel.textContent = `${info.render.calls} calls · ${info.render.triangles.toLocaleString()} tris`;
    fpsSamples = 0; fpsElapsed = 0;
  }
  if (!paused) {
    if (keys.has('arrowleft') || keys.has('a')) controls.x = -1;
    else if (keys.has('arrowright') || keys.has('d')) controls.x = 1;
    else if (joystickPointer === null) controls.x = 0;
    if (keys.has('arrowup') || keys.has('w')) controls.y = -1;
    else if (keys.has('arrowdown') || keys.has('s')) controls.y = 1;
    else if (joystickPointer === null) controls.y = 0;
    controls.sprint = sprintTouch || keys.has('shift');
    if (wasmBackend) wasmBackend.update(delta, controls.x, controls.y, controls.sprint, state);
    else stepper.advance(delta, (dt) => stepSimulation(state, controls, dt));
    benchmarkElapsed += delta;
    if (selectedTier === 'auto' && benchmarkElapsed >= 3) {
      benchmarkElapsed = -1000;
      currentTier = latestFps < 36 ? 'low' : latestFps < 52 ? 'medium' : 'high';
      applyRenderScale();
      qualityLabel.textContent = `AUTO · ${currentTier.toUpperCase()}`;
    }
    const targetFrameMs = currentTier === 'low' ? 33.3 : 16.7;
    if (selectedTier === 'auto' && frameTime > targetFrameMs * 1.12) {
      overBudgetTime += delta;
      belowBudgetTime = 0;
      if (overBudgetTime > 1.5 && autoDprScale > 0.7) {
        autoDprScale = Math.max(0.7, autoDprScale - 0.1);
        overBudgetTime = 0;
        applyRenderScale();
      }
    } else if (selectedTier === 'auto' && frameTime < targetFrameMs * 0.68) {
      belowBudgetTime += delta;
      overBudgetTime = 0;
      if (belowBudgetTime > 10 && autoDprScale < 1) {
        autoDprScale = Math.min(1, autoDprScale + 0.1);
        belowBudgetTime = 0;
        applyRenderScale();
      }
    } else {
      overBudgetTime = 0;
      belowBudgetTime = 0;
    }
    player.position.set(state.playerX, 0, state.playerZ);
    const speed = Math.hypot(state.velocityX, state.velocityZ);
    if (speed > 0.12) player.rotation.y = Math.atan2(state.velocityX, state.velocityZ);
    body.position.y = 0.83 + Math.sin(ambienceTime * 10) * Math.min(0.035, speed * 0.007);
    if (now < boostUntil) player.rotation.y += Math.sin(now * 0.05) * 0.03;
    ball.position.set(state.ballX, 0.19 + Math.abs(Math.sin(ambienceTime * 9)) * Math.min(0.11, speed * 0.012), state.ballZ);
    ball.rotation.x += state.ballVz * delta * 1.8;
    ball.rotation.z -= state.ballVx * delta * 1.8;
    camera.position.x += (state.playerX * 0.2 - camera.position.x) * Math.min(1, delta * 1.6);
    camera.position.z += (17 + state.playerZ * 0.18 - camera.position.z) * Math.min(1, delta * 1.2);
    camera.lookAt(state.playerX * 0.13, 0.25, state.playerZ - 4.5);
    warmFill.intensity = 22 + Math.sin(ambienceTime * 2.1) * 1.1;
    if (state.ballZ < -10.65 && Math.abs(state.ballX) < 2.25) {
      score += 1;
      scoreHome.textContent = String(score);
      eventLabel.textContent = 'GOOOOL! HADI HIYA!';
      toast.querySelector('b')!.textContent = 'GOOOOL!';
      toast.querySelector('span')!.textContent = 'A goal between two stones. Beautiful.';
      toast.querySelector('button')!.innerHTML = 'KEEP IT GOING <span>→</span>';
      toast.classList.remove('dismissed');
      window.setTimeout(() => { if (score < 3) toast.classList.add('dismissed'); }, 1900);
      if (score >= 3) {
        eventLabel.textContent = 'MATCH WON · LES VOISINS';
        score = 0;
        window.setTimeout(() => { scoreHome.textContent = '0'; scoreAway.textContent = '0'; resetBall(); }, 1800);
      } else window.setTimeout(resetBall, 900);
    }
    if (Math.hypot(state.ballX - state.playerX, state.ballZ - state.playerZ) > 1.65 && speed < 0.08 && Math.hypot(state.ballVx, state.ballVz) < 0.3) {
      eventClock += delta;
      if (eventClock > 4) { state.ballX += (state.playerX - state.ballX) * Math.min(0.02, delta * 0.15); state.ballZ += (state.playerZ - 0.5 - state.ballZ) * Math.min(0.02, delta * 0.15); }
    } else eventClock = 0;
  }
  renderer.render(scene, camera);
}

function resize(): void {
  const width = window.innerWidth;
  const height = window.innerHeight;
  camera.aspect = width / Math.max(1, height);
  camera.fov = width < height ? 58 : 52;
  camera.updateProjectionMatrix();
  applyRenderScale();
}
window.addEventListener('resize', resize, { passive: true });
window.addEventListener('orientationchange', () => window.setTimeout(resize, 120), { passive: true });
document.addEventListener('visibilitychange', () => { if (document.hidden) { controls.sprint = false; } });
resize();
coreLabel.textContent = 'LOADING OPTIONAL WASM…';
void loadWasmBackend().then((backend) => {
  wasmBackend = backend;
  coreLabel.textContent = backend?.name ?? 'JS FALLBACK · C++ SOURCE READY';
}).catch(() => {
  wasmBackend = null;
  coreLabel.textContent = 'JS FALLBACK · C++ SOURCE READY';
});
requestAnimationFrame(renderFrame);

if ('serviceWorker' in navigator && import.meta.env.PROD) {
  window.addEventListener('load', () => { void navigator.serviceWorker.register('/sw.js').catch((error: unknown) => console.warn('Offline cache registration was skipped.', error)); }, { once: true });
}
window.addEventListener('error', (event) => { eventLabel.textContent = `GAME ERROR · ${event.message.slice(0, 48)}`; });
