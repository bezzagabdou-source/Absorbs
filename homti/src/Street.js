import * as THREE from 'three';
import { DUST, FIELD, QUALITY, RENDER } from './config.js';
import { clamp, seededRandom } from './utils.js';
import { FOOTBALL_PROP } from './AssetLoader.js';

const PROP = (name) => `retro-urban/${name}.glb`;
const STREET_SEGMENT_COUNT = Math.max(11, Math.ceil((FIELD.halfLength * 2 + 4) / 5.5));
const STREET_FIRST_Z = -(STREET_SEGMENT_COUNT - 1) * 2.75;
const streetZ = (segment) => STREET_FIRST_Z + segment * 5.5;
const STREET_SIDE_X = FIELD.halfWidth + 6.7;
const GROUND_Y = -0.035;
const PITCH_SURFACE_Y = -0.018;
const ROAD_TOP_Y = -0.024;
const _axis = new THREE.Vector3();

function canvasTexture(canvas, repeat = false, color = false) {
  const texture = new THREE.CanvasTexture(canvas);
  if (repeat) {
    texture.wrapS = texture.wrapT = THREE.RepeatWrapping;
    texture.repeat.set(5, 8);
  }
  if (color) texture.colorSpace = THREE.SRGBColorSpace;
  texture.anisotropy = 16;
  return texture;
}

function makeGroundMaps(size = 512) {
  const random = seededRandom(0xA16E21);
  const make = () => {
    const canvas = document.createElement('canvas');
    canvas.width = canvas.height = size;
    return [canvas, canvas.getContext('2d')];
  };
  const [albedo, ctx] = make();
  const [height, hx] = make();
  const [rough, rx] = make();
  const [ao, ax] = make();
  ctx.fillStyle = '#817663';
  ctx.fillRect(0, 0, size, size);
  hx.fillStyle = '#777777';
  hx.fillRect(0, 0, size, size);
  rx.fillStyle = '#d0d0d0';
  rx.fillRect(0, 0, size, size);
  ax.fillStyle = '#eeeeee';
  ax.fillRect(0, 0, size, size);

  // Aggregate, dust and small stones.
  for (let i = 0; i < size * 24; i += 1) {
    const x = random() * size, y = random() * size;
    const radius = 0.25 + random() * 1.5;
    const tone = Math.floor(75 + random() * 95);
    ctx.fillStyle = `rgba(${tone + 12},${tone + 5},${tone - 5},${0.18 + random() * 0.35})`;
    ctx.beginPath(); ctx.arc(x, y, radius, 0, Math.PI * 2); ctx.fill();
    hx.fillStyle = tone > 125 ? '#a0a0a0' : '#555555';
    hx.beginPath(); hx.arc(x, y, radius, 0, Math.PI * 2); hx.fill();
  }

  // Old cement, wet spots and oil have different roughness values.
  for (let i = 0; i < 34; i += 1) {
    const x = random() * size, y = random() * size, radius = size * (0.025 + random() * 0.11);
    const gradient = ctx.createRadialGradient(x, y, 0, x, y, radius);
    const wet = i % 5 === 0;
    gradient.addColorStop(0, wet ? 'rgba(38,45,42,.40)' : 'rgba(80,67,49,.20)');
    gradient.addColorStop(1, 'rgba(70,60,45,0)');
    ctx.fillStyle = gradient; ctx.fillRect(x - radius, y - radius, radius * 2, radius * 2);
    if (wet) {
      const rg = rx.createRadialGradient(x, y, 0, x, y, radius);
      rg.addColorStop(0, 'rgba(35,35,35,.85)'); rg.addColorStop(1, 'rgba(35,35,35,0)');
      rx.fillStyle = rg; rx.fillRect(x - radius, y - radius, radius * 2, radius * 2);
    }
  }

  // Broken red brick fragments, intentionally irregular rather than a tiled pattern.
  for (let i = 0; i < 42; i += 1) {
    const x = random() * size, y = random() * size;
    const w = 3 + random() * 15, h = 2 + random() * 8;
    ctx.save(); ctx.translate(x, y); ctx.rotate(random() * Math.PI);
    ctx.fillStyle = `rgba(${125 + random() * 55},${55 + random() * 35},${38 + random() * 25},.82)`;
    ctx.beginPath(); ctx.moveTo(-w / 2, -h / 2); ctx.lineTo(w * 0.35, -h * 0.6); ctx.lineTo(w / 2, h * 0.25); ctx.lineTo(-w * 0.2, h / 2); ctx.closePath(); ctx.fill();
    ctx.restore();
    hx.fillStyle = '#b5b5b5'; hx.fillRect(x - w / 2, y - h / 2, w, h);
  }

  // Branching cracks and dark ambient-occlusion interiors.
  for (let i = 0; i < 20; i += 1) {
    let x = random() * size, y = random() * size;
    ctx.strokeStyle = 'rgba(43,39,33,.58)'; ctx.lineWidth = 0.6 + random() * 1.4;
    hx.strokeStyle = '#343434'; hx.lineWidth = 1 + random() * 2;
    ax.strokeStyle = 'rgba(40,40,40,.55)'; ax.lineWidth = 2 + random() * 3;
    ctx.beginPath(); hx.beginPath(); ax.beginPath();
    ctx.moveTo(x, y); hx.moveTo(x, y); ax.moveTo(x, y);
    for (let j = 0; j < 7; j += 1) {
      x += (random() - 0.5) * size * 0.09; y += random() * size * 0.055;
      ctx.lineTo(x, y); hx.lineTo(x, y); ax.lineTo(x, y);
    }
    ctx.stroke(); hx.stroke(); ax.stroke();
  }

  // Faded tyre tracks.
  ctx.strokeStyle = 'rgba(45,42,37,.18)'; ctx.lineWidth = size * 0.018;
  for (const offset of [-0.035, 0.035]) {
    ctx.beginPath();
    ctx.moveTo(size * (0.25 + offset), 0);
    ctx.bezierCurveTo(size * (0.1 + offset), size * 0.35, size * (0.8 + offset), size * 0.65, size * (0.65 + offset), size);
    ctx.stroke();
  }

  return {
    map: canvasTexture(albedo, true, true),
    bumpMap: canvasTexture(height, true),
    roughnessMap: canvasTexture(rough, true),
    aoMap: canvasTexture(ao, true),
  };
}

function makeTurfTexture() {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = 512;
  const ctx = canvas.getContext('2d');
  const random = seededRandom(0x51A7);
  // Mowing bands and fine deterministic grass variation are generated locally;
  // the licensed football remains a separate, unmodified PBR asset.
  for (let y = 0; y < 512; y += 64) {
    ctx.fillStyle = (y / 64) % 2 ? '#2f7848' : '#358351';
    ctx.fillRect(0, y, 512, 64);
  }
  for (let i = 0; i < 24000; i += 1) {
    const light = random() > 0.48;
    ctx.fillStyle = light ? `rgba(150,190,115,${0.025 + random() * 0.07})` : `rgba(5,45,25,${0.025 + random() * 0.08})`;
    const x = random() * 512; const y = random() * 512;
    ctx.fillRect(x, y, 0.6 + random() * 1.4, 1 + random() * 3);
  }
  const texture = canvasTexture(canvas, true, true);
  texture.repeat.set(5, 8);
  return texture;
}

function makeGraffiti(text, color) {
  const canvas = document.createElement('canvas');
  canvas.width = 512; canvas.height = 256;
  const ctx = canvas.getContext('2d');
  ctx.clearRect(0, 0, 512, 256);
  ctx.translate(256, 128); ctx.rotate(-0.07);
  ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
  ctx.font = '900 92px Cairo, Arial Black, sans-serif';
  ctx.lineWidth = 9; ctx.strokeStyle = 'rgba(30,25,22,.65)'; ctx.strokeText(text, 0, 0);
  ctx.fillStyle = color; ctx.fillText(text, 0, 0);
  const random = seededRandom(text.length * 991);
  ctx.fillStyle = color;
  for (let i = 0; i < 18; i += 1) ctx.fillRect(-210 + random() * 420, 45, 2 + random() * 4, 15 + random() * 65);
  const texture = canvasTexture(canvas, false, true);
  return texture;
}

function makeShopSign(arabic, french, accent = '#00a651') {
  const canvas = document.createElement('canvas');
  canvas.width = 512; canvas.height = 128;
  const ctx = canvas.getContext('2d');
  ctx.fillStyle = '#eee7d5'; ctx.fillRect(0, 0, 512, 128);
  ctx.fillStyle = accent; ctx.fillRect(0, 0, 512, 13); ctx.fillRect(0, 115, 512, 13);
  ctx.fillStyle = '#d71920'; ctx.fillRect(0, 13, 12, 102);
  ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
  ctx.fillStyle = '#243b35'; ctx.font = '700 46px Cairo, Arial, sans-serif';
  ctx.fillText(arabic, 256, 49);
  ctx.fillStyle = '#6b3c32'; ctx.font = '700 25px Arial, sans-serif';
  ctx.fillText(french, 256, 91);
  return canvasTexture(canvas, false, true);
}

function cloneMaterials(object, tint = null) {
  object.traverse((child) => {
    if (!child.isMesh) return;
    const clone = (material) => {
      const result = material.clone();
      if (tint) result.color?.multiply(new THREE.Color(tint));
      result.roughness = 0.93;
      return result;
    };
    child.material = Array.isArray(child.material) ? child.material.map(clone) : clone(child.material);
  });
}

function materialBatchKey(material, mesh) {
  // cloneMaterials() creates per-prop materials. Batch by their actual render
  // state rather than UUID so identical tinted Kenney materials still share.
  return [
    material.type, material.color?.getHexString() || '', material.emissive?.getHexString() || '',
    material.map?.uuid || '', material.normalMap?.uuid || '', material.roughnessMap?.uuid || '',
    material.roughness ?? '', material.metalness ?? '', material.opacity ?? 1,
    material.transparent ? 1 : 0, material.side ?? 0, material.alphaTest ?? 0,
    mesh.castShadow ? 1 : 0, mesh.receiveShadow ? 1 : 0,
  ].join('|');
}

function boundsOf(object) {
    object.updateMatrixWorld(true);
    const box = new THREE.Box3().setFromObject(object);
    return { box, size: box.getSize(new THREE.Vector3()), center: box.getCenter(new THREE.Vector3()) };
}

/** Places a real GLB in a wrapper, normalized without changing shared source geometry. */
function placeProp(library, path, options = {}) {
  const object = library.instantiate(path);
  const { box, size, center } = boundsOf(object);
  const width = options.width ?? null;
  const height = options.height ?? null;
  const uniform = options.scale ?? null;
  const sx = uniform ?? (width ? width / Math.max(0.0001, size.x) : (height ? height / Math.max(0.0001, size.y) : 1));
  const sy = uniform ?? (height ? height / Math.max(0.0001, size.y) : sx);
  const sz = uniform ?? (options.depth ? options.depth / Math.max(0.0001, size.z) : (width && !height ? sx : sy));
  object.scale.set(sx, sy, sz);
  object.position.set(-center.x * sx, -box.min.y * sy, -center.z * sz);
  if (options.tint) cloneMaterials(object, options.tint);
  const wrapper = new THREE.Group();
  wrapper.add(object);
  wrapper.position.set(options.x || 0, options.y || 0, options.z || 0);
  wrapper.rotation.y = options.rotationY || 0;
  wrapper.userData.propPath = path;
  return wrapper;
}

function placeFlatProp(library, path, options = {}) {
  const object = library.instantiate(path);
  const { box, size, center } = boundsOf(object);
  const sx = (options.width || 4) / Math.max(0.001, size.x);
  const sz = (options.depth || options.width || 4) / Math.max(0.001, size.z);
  object.scale.set(sx, 1, sz);
  const baseOffset = -box.min.y + 0.002;
  object.position.set(-center.x * sx, baseOffset, -center.z * sz);
  const wrapper = new THREE.Group();
  wrapper.add(object);
  // Authored road tiles have real thickness. Position by their actual top,
  // rather than assuming a zero-height plane and letting them pierce turf.
  const wrapperY = options.topY == null
    ? (options.y ?? 0.006)
    : options.topY - (box.max.y + baseOffset);
  wrapper.position.set(options.x || 0, wrapperY, options.z || 0);
  wrapper.rotation.y = options.rotationY || 0;
  return wrapper;
}

export class Street {
  constructor(scene, renderer, library, qualityName = 'medium') {
    this.scene = scene;
    this.renderer = renderer;
    this.library = library;
    this.qualityName = qualityName;
    this.quality = QUALITY[qualityName];
    this.random = seededRandom(0xD251A);
    this.root = new THREE.Group();
    this.root.name = 'Algerian-street';
    this.scene.add(this.root);
    this.buildingFloors = [];
    this.propInstances = [];
    this.nets = [];
    this.particles = null;
    this.staticBatches = [];
    this.time = 0;
    this.dustEmission = 0;
    this.renderSettings = null;
    this.roadTileBounds = [];
    this._buildLighting();
    this._buildGround();
    this._buildPitchSurface();
    this._buildMarkings();
    this._buildGoals();
    this._buildBuildings();
    this._buildAlgerianDetails();
    this._buildProps();
    this._batchStaticProps();
    this._buildBall();
    this._buildAtmosphere();
    this.setQuality(qualityName);
  }

  _buildLighting() {
    this.scene.background = new THREE.Color(0x83a9bd);
    this.scene.fog = new THREE.Fog(0xb7ad97, FIELD.halfLength + 20, FIELD.halfLength * 4 + 20);
    const hemi = new THREE.HemisphereLight(0xffe2b5, 0x4b4438, RENDER.hemisphereIntensity);
    this.hemi = hemi;
    this.scene.add(hemi);
    this.sun = new THREE.DirectionalLight(0xffd09a, RENDER.sunIntensity);
    this.sun.position.set(-32, 42, -24);
    this.sun.castShadow = true;
    this.sun.shadow.camera.left = -(FIELD.halfWidth + 18);
    this.sun.shadow.camera.right = FIELD.halfWidth + 18;
    this.sun.shadow.camera.top = FIELD.halfLength + 14;
    this.sun.shadow.camera.bottom = -(FIELD.halfLength + 14);
    this.sun.shadow.camera.near = 1;
    this.sun.shadow.camera.far = FIELD.halfLength * 3 + 50;
    this.sun.shadow.bias = -0.00035;
    this.sun.shadow.normalBias = 0.035;
    this.scene.add(this.sun);
    const fill = new THREE.DirectionalLight(0x9fc5dd, RENDER.fillIntensity);
    this.fill = fill;
    fill.position.set(20, 12, 24);
    this.scene.add(fill);
  }

  _buildGround() {
    const size = this.qualityName === 'high' ? 1024 : 512;
    const maps = makeGroundMaps(size);
    const geometry = new THREE.PlaneGeometry(FIELD.halfWidth * 2 + 38, FIELD.halfLength * 2 + 46, 36, 48);
    geometry.rotateX(-Math.PI / 2);
    geometry.setAttribute('uv1', geometry.attributes.uv.clone());
    const material = new THREE.MeshStandardMaterial({
      ...maps, color: 0xffffff, roughness: 0.96, metalness: 0,
      bumpScale: 0.11, aoMapIntensity: RENDER.aoIntensity,
    });
    this.ground = new THREE.Mesh(geometry, material);
    this.ground.position.y = GROUND_Y;
    this.ground.receiveShadow = true;
    this.root.add(this.ground);

    this.roadTiles = new THREE.Group();
    const count = this.qualityName === 'low' ? 12 : 30;
    for (let i = 0; i < count; i += 1) {
      const path = i % 4 === 0 ? PROP('road-dirt-damaged') : PROP('road-dirt-straight');
      const width = 3.5 + this.random() * 3.5;
      const depth = 3.5 + this.random() * 4;
      const quarterTurn = this.random() > 0.5;
      const extentX = (quarterTurn ? depth : width) / 2;
      const extentZ = (quarterTurn ? width : depth) / 2;
      let x = (this.random() - 0.5) * (FIELD.halfWidth * 2 + 7);
      let z = (this.random() - 0.5) * (FIELD.halfLength * 2 + 19);
      const intersectsPitch = Math.abs(x) - extentX < FIELD.halfWidth + 0.35
        && Math.abs(z) - extentZ < FIELD.halfLength + 0.35;
      if (intersectsPitch) {
        // Road dressing belongs to the surrounding street, never the playable
        // turf. Move the whole footprint (including rotation) beyond an edge.
        if (this.random() > 0.5) x = (x < 0 ? -1 : 1) * (FIELD.halfWidth + extentX + 0.45 + this.random() * 2.5);
        else z = (z < 0 ? -1 : 1) * (FIELD.halfLength + extentZ + 0.45 + this.random() * 2.5);
      }
      const tile = placeFlatProp(this.library, path, {
        x, z, width, depth,
        rotationY: quarterTurn ? Math.PI / 2 : 0,
        topY: ROAD_TOP_Y + i * 0.00002,
      });
      const bounds = boundsOf(tile).box;
      this.roadTileBounds.push({ min: bounds.min.clone(), max: bounds.max.clone() });
      this.roadTiles.add(tile);
    }
    this.root.add(this.roadTiles);
  }

  _buildPitchSurface() {
    const geometry = new THREE.PlaneGeometry(FIELD.halfWidth * 2, FIELD.halfLength * 2);
    geometry.rotateX(-Math.PI / 2);
    const material = new THREE.MeshStandardMaterial({
      map: makeTurfTexture(), color: 0xffffff, roughness: 0.94, metalness: 0,
    });
    this.pitchSurface = new THREE.Mesh(geometry, material);
    this.pitchSurface.name = 'regulation-turf-pitch';
    this.pitchSurface.position.y = PITCH_SURFACE_Y;
    this.pitchSurface.receiveShadow = true;
    this.root.add(this.pitchSurface);
  }

  _buildMarkings() {
    const group = new THREE.Group();
    group.name = 'pitch-markings';
    const material = new THREE.MeshStandardMaterial({ color: 0xf4f0df, roughness: 1, transparent: true, opacity: 0.72, depthWrite: false });
    const line = (width, depth, x, z) => {
      const mesh = new THREE.Mesh(new THREE.PlaneGeometry(width, depth), material);
      mesh.rotation.x = -Math.PI / 2;
      mesh.position.set(x, 0.026, z);
      group.add(mesh);
    };
    const ring = (radius, thickness, x, z) => {
      const mesh = new THREE.Mesh(new THREE.RingGeometry(radius - thickness / 2, radius + thickness / 2, 64), material);
      mesh.rotation.x = -Math.PI / 2;
      mesh.position.set(x, 0.027, z);
      group.add(mesh);
    };
    line(FIELD.halfWidth * 2, 0.08, 0, -FIELD.halfLength);
    line(FIELD.halfWidth * 2, 0.08, 0, FIELD.halfLength);
    line(0.08, FIELD.halfLength * 2, -FIELD.halfWidth, 0);
    line(0.08, FIELD.halfLength * 2, FIELD.halfWidth, 0);
    line(FIELD.halfWidth * 2, 0.065, 0, 0);
    ring(FIELD.centerCircleRadius, 0.08, 0, 0);
    ring(0.13, 0.08, 0, 0);
    for (const side of [-1, 1]) {
      const boxWidth = Math.min(FIELD.penaltyBoxWidth, FIELD.halfWidth * 1.5);
      const boxDepth = FIELD.penaltyBoxDepth;
      line(boxWidth, 0.07, 0, side * (FIELD.halfLength - boxDepth));
      line(0.07, boxDepth, -boxWidth / 2, side * (FIELD.halfLength - boxDepth / 2));
      line(0.07, boxDepth, boxWidth / 2, side * (FIELD.halfLength - boxDepth / 2));
      const areaWidth = Math.min(FIELD.goalAreaWidth, boxWidth * 0.65);
      const areaDepth = FIELD.goalAreaDepth;
      line(areaWidth, 0.065, 0, side * (FIELD.halfLength - areaDepth));
      line(0.065, areaDepth, -areaWidth / 2, side * (FIELD.halfLength - areaDepth / 2));
      line(0.065, areaDepth, areaWidth / 2, side * (FIELD.halfLength - areaDepth / 2));
      ring(0.13, 0.08, 0, side * (FIELD.halfLength - FIELD.penaltySpotDistance));
    }
    // Four real corner flags make the enlarged boundaries and corner restarts
    // readable instead of ending in an anonymous strip of asphalt.
    const poleMaterial = new THREE.MeshStandardMaterial({ color: 0xe8e4d7, roughness: 0.7 });
    for (const sideX of [-1, 1]) for (const sideZ of [-1, 1]) {
      const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.025, 0.025, 1.15, 8), poleMaterial);
      pole.position.set(sideX * FIELD.halfWidth, 0.575, sideZ * FIELD.halfLength);
      group.add(pole);
      const flag = new THREE.Mesh(new THREE.PlaneGeometry(0.42, 0.25), new THREE.MeshStandardMaterial({
        color: sideX === sideZ ? 0x00a651 : 0xd71920, side: THREE.DoubleSide, roughness: 0.9,
      }));
      flag.position.set(sideX * (FIELD.halfWidth - 0.20), 0.98, sideZ * FIELD.halfLength);
      flag.rotation.y = sideZ > 0 ? 0 : Math.PI;
      group.add(flag);
    }
    this.root.add(group);
  }

  _buildGoals() {
    const frameMaterial = new THREE.MeshStandardMaterial({ color: 0xe8e4d7, roughness: 0.58, metalness: 0.42 });
    const netMaterial = new THREE.LineBasicMaterial({ color: 0xe5e1d5, transparent: true, opacity: 0.32 });
    for (const side of [-1, 1]) {
      const z = side * FIELD.halfLength;
      const group = new THREE.Group();
      const postGeometry = new THREE.CylinderGeometry(FIELD.postRadius, FIELD.postRadius, FIELD.goalHeight, 10);
      for (const postSide of [-1, 1]) {
        const post = new THREE.Mesh(postGeometry, frameMaterial);
        post.position.set(postSide * FIELD.goalWidth / 2, FIELD.goalHeight / 2, z);
        post.castShadow = true; group.add(post);
      }
      const bar = new THREE.Mesh(new THREE.CylinderGeometry(FIELD.postRadius, FIELD.postRadius, FIELD.goalWidth + 0.13, 10), frameMaterial);
      bar.rotation.z = Math.PI / 2; bar.position.set(0, FIELD.goalHeight, z); bar.castShadow = true; group.add(bar);
      // Rear supports give the net a real pocket shape.
      for (const postSide of [-1, 1]) {
        const back = new THREE.Mesh(new THREE.CylinderGeometry(0.035, 0.035, 1.25, 8), frameMaterial);
        back.position.set(postSide * FIELD.goalWidth / 2, 0.625, z + side * 1.05); group.add(back);
      }
      this.root.add(group);
      this.nets.push(this._makeNet(side, netMaterial));
    }
  }

  _makeNet(side, material) {
    const positions = [];
    const z = side * (FIELD.halfLength + 1.04);
    const columns = 14, rows = 9;
    for (let column = 0; column <= columns; column += 1) {
      const x = -FIELD.goalWidth / 2 + column / columns * FIELD.goalWidth;
      for (let row = 0; row < rows; row += 1) {
        const y1 = row / rows * FIELD.goalHeight;
        const y2 = (row + 1) / rows * FIELD.goalHeight;
        positions.push(x, y1, z, x, y2, z);
      }
    }
    for (let row = 0; row <= rows; row += 1) {
      const y = row / rows * FIELD.goalHeight;
      for (let column = 0; column < columns; column += 1) {
        const x1 = -FIELD.goalWidth / 2 + column / columns * FIELD.goalWidth;
        const x2 = -FIELD.goalWidth / 2 + (column + 1) / columns * FIELD.goalWidth;
        positions.push(x1, y, z, x2, y, z);
      }
    }
    // Side net panels.
    for (const x of [-FIELD.goalWidth / 2, FIELD.goalWidth / 2]) {
      for (let row = 0; row < rows; row += 1) {
        const y1 = row / rows * FIELD.goalHeight, y2 = (row + 1) / rows * FIELD.goalHeight;
        positions.push(x, y1, side * FIELD.halfLength, x, y2, z);
      }
    }
    const geometry = new THREE.BufferGeometry();
    geometry.setAttribute('position', new THREE.Float32BufferAttribute(positions, 3));
    const line = new THREE.LineSegments(geometry, material);
    this.root.add(line);
    return { line, side, base: new Float32Array(positions), velocity: new Float32Array(positions.length), geometry };
  }

  _buildBuildings() {
    const tints = [0xd8c39c, 0xa8b6b2, 0xc47b5e, 0xd8d0bb, 0xb89a78];
    const wallTypes = [PROP('wall-a'), PROP('wall-a-window'), PROP('wall-a-window'), PROP('building-placeholder')];
    wallTypes[3] = PROP('wall-a');
    for (const side of [-1, 1]) {
      for (let segment = 0; segment < STREET_SEGMENT_COUNT; segment += 1) {
        const z = streetZ(segment);
        for (let floor = 0; floor < 4; floor += 1) {
          let path = wallTypes[(segment + floor * 2 + (side > 0 ? 1 : 0)) % wallTypes.length];
          if (floor === 0 && segment % 3 === 0) path = PROP(segment % 2 ? 'wall-a-door' : 'wall-a-flat-garage');
          if (floor === 3) path = PROP('wall-a-roof');
          const rotationY = side < 0 ? Math.PI / 2 : -Math.PI / 2;
          const wall = placeProp(this.library, path, {
            x: side * STREET_SIDE_X, y: floor * 3.15, z,
            width: 5.52, height: 3.16, rotationY,
            tint: tints[(segment + floor + (side > 0 ? 2 : 0)) % tints.length],
          });
          wall.userData.floor = floor;
          this.root.add(wall);
          this.buildingFloors.push(wall);
          if (floor > 0 && (segment + floor) % 3 === 0) {
            const balconyPath = (segment + floor) % 2 ? 'modular-buildings/building-window-balcony.glb' : PROP('balcony-type-a');
            const balcony = placeProp(this.library, balconyPath, {
              x: side * (STREET_SIDE_X - 0.55), y: floor * 3.15 + 0.25, z: z + (this.random() - 0.5) * 2,
              width: 2.1, height: 1.25, rotationY, tint: 0xb7b0a1,
            });
            balcony.userData.floor = floor;
            this.root.add(balcony); this.buildingFloors.push(balcony);
          }
        }
        if (segment % 2 === 0) {
          const dish = placeProp(this.library, 'space/satelliteDish.glb', {
            x: side * (STREET_SIDE_X - 0.75), y: 7.2 + (segment % 3) * 1.1, z: z + 1.2,
            height: 0.85, rotationY: side < 0 ? Math.PI / 2 : -Math.PI / 2,
            tint: 0xb8b7ae,
          });
          dish.userData.floor = 2;
          this.root.add(dish); this.buildingFloors.push(dish);
        }
      }
    }

    // Sagging wires between the real street-light poles.
    const wireMaterial = new THREE.LineBasicMaterial({ color: 0x272825, transparent: true, opacity: 0.82 });
    for (const z of [-FIELD.halfLength * 0.64, FIELD.halfLength * 0.14, FIELD.halfLength * 0.72]) {
      for (const offset of [0, 0.28]) {
        const curve = new THREE.CatmullRomCurve3([
          new THREE.Vector3(-(STREET_SIDE_X - 0.9), 7.4 + offset, z),
          new THREE.Vector3(-FIELD.halfWidth * 0.55, 6.65 + offset, z + 0.3),
          new THREE.Vector3(0, 6.35 + offset, z),
          new THREE.Vector3(FIELD.halfWidth * 0.55, 6.7 + offset, z - 0.25),
          new THREE.Vector3(STREET_SIDE_X - 0.9, 7.5 + offset, z),
        ]);
        this.root.add(new THREE.Line(new THREE.BufferGeometry().setFromPoints(curve.getPoints(32)), wireMaterial));
      }
    }

    for (const side of [-1, 1]) {
      const material = new THREE.MeshBasicMaterial({ map: makeGraffiti(side < 0 ? 'الحومة' : 'DZ  Street', side < 0 ? '#e7b83f' : '#b83232'), transparent: true, side: THREE.DoubleSide, depthWrite: false });
      const graffiti = new THREE.Mesh(new THREE.PlaneGeometry(4.8, 2.4), material);
      graffiti.position.set(side * (STREET_SIDE_X - 0.58), 1.65, side < 0 ? 1.5 : -2.5);
      graffiti.rotation.y = side < 0 ? Math.PI / 2 : -Math.PI / 2;
      this.root.add(graffiti);
    }
  }

  _buildAlgerianDetails() {
    const group = new THREE.Group();
    group.name = 'Algerian-home-details';
    this.root.add(group);
    this.algerianDetails = group;

    // Painted timber shutters, roof water tanks and shop signs are characteristic
    // details of an Algiers neighbourhood; all are deterministic and instanced.
    const shutterGeometry = new THREE.BoxGeometry(0.10, 1.15, 0.38);
    const shutterMaterial = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: 0.88 });
    const shutterCount = 2 * STREET_SEGMENT_COUNT * 3 * 2 * 2;
    const shutters = new THREE.InstancedMesh(shutterGeometry, shutterMaterial, shutterCount);
    const matrix = new THREE.Matrix4();
    const shutterColors = [0x3f7f7b, 0x527d92, 0x76936d, 0x8a6a4f].map((color) => new THREE.Color(color));
    let shutterIndex = 0;
    for (const side of [-1, 1]) {
      for (let segment = 0; segment < STREET_SEGMENT_COUNT; segment += 1) {
        const z = streetZ(segment);
        for (let floor = 1; floor < 4; floor += 1) {
          for (const windowOffset of [-1.25, 1.25]) {
            for (const leaf of [-1, 1]) {
              matrix.makeTranslation(side * (STREET_SIDE_X - 0.50), floor * 3.15 + 1.55, z + windowOffset + leaf * 0.43);
              shutters.setMatrixAt(shutterIndex, matrix);
              shutters.setColorAt(shutterIndex, shutterColors[(segment + floor + (leaf > 0 ? 1 : 0)) % shutterColors.length]);
              shutterIndex += 1;
            }
          }
        }
      }
    }
    shutters.instanceMatrix.needsUpdate = true;
    if (shutters.instanceColor) shutters.instanceColor.needsUpdate = true;
    shutters.receiveShadow = true;
    group.add(shutters);

    const tankGeometry = new THREE.CylinderGeometry(0.42, 0.42, 0.78, 12);
    const tankMaterial = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: 0.72 });
    const tanks = new THREE.InstancedMesh(tankGeometry, tankMaterial, 2 * STREET_SEGMENT_COUNT);
    let tankIndex = 0;
    for (const side of [-1, 1]) for (let segment = 0; segment < STREET_SEGMENT_COUNT; segment += 1) {
      matrix.makeTranslation(side * (STREET_SIDE_X - 0.05), 13.02, streetZ(segment) + 1.45);
      tanks.setMatrixAt(tankIndex, matrix);
      tanks.setColorAt(tankIndex, new THREE.Color(segment % 3 === 0 ? 0x252a29 : 0xe5e2d7));
      tankIndex += 1;
    }
    tanks.instanceMatrix.needsUpdate = true;
    if (tanks.instanceColor) tanks.instanceColor.needsUpdate = true;
    tanks.castShadow = true;
    group.add(tanks);

    const signs = [
      ['باب الواد', 'BAB EL OUED', '#00a651'],
      ['قهوة الوطن', 'CAFÉ EL WATAN', '#d71920'],
      ['الحومة', 'CHEZ LES AMIS', '#00a651'],
      ['الجزائر', 'ALGERIE', '#d71920'],
      ['بيت الجيران', 'CHEZ LES VOISINS', '#00a651'],
      ['رياض الشارع', 'RIADH EL RUE', '#d71920'],
    ];
    let signIndex = 0;
    for (const side of [-1, 1]) for (const z of [-FIELD.halfLength * 0.75, 0, FIELD.halfLength * 0.60]) {
      const [arabic, french, accent] = signs[signIndex++ % signs.length];
      const material = new THREE.MeshStandardMaterial({ map: makeShopSign(arabic, french, accent), roughness: 0.82, side: THREE.DoubleSide });
      const sign = new THREE.Mesh(new THREE.PlaneGeometry(4.2, 1.05), material);
      sign.position.set(side * (STREET_SIDE_X - 0.62), 2.30, z);
      sign.rotation.y = side < 0 ? Math.PI / 2 : -Math.PI / 2;
      group.add(sign);
      const awning = new THREE.Mesh(new THREE.BoxGeometry(0.82, 0.12, 4.5), new THREE.MeshStandardMaterial({ color: accent, roughness: 0.9 }));
      awning.position.set(side * (STREET_SIDE_X - 0.88), 2.98, z);
      awning.castShadow = true;
      group.add(awning);
    }

    // Laundry above the street adds life without putting anything on the pitch.
    const laundryLineMaterial = new THREE.LineBasicMaterial({ color: 0x3d3a34, transparent: true, opacity: 0.75 });
    const clothGeometry = new THREE.PlaneGeometry(0.55, 0.72);
    const clothMaterial = new THREE.MeshStandardMaterial({ color: 0xffffff, side: THREE.DoubleSide, roughness: 1 });
    const cloths = new THREE.InstancedMesh(clothGeometry, clothMaterial, 10);
    const clothColors = [0xf1eee4, 0x00a651, 0xd71920, 0x5c88a4].map((color) => new THREE.Color(color));
    let clothIndex = 0;
    for (const z of [-FIELD.halfLength * 0.32, FIELD.halfLength * 0.46]) {
      const points = [];
      for (let index = 0; index <= 24; index += 1) {
        const x = -(STREET_SIDE_X - 0.9) + index / 24 * ((STREET_SIDE_X - 0.9) * 2);
        points.push(new THREE.Vector3(x, 6.35 - Math.cos(x / (STREET_SIDE_X - 0.9) * Math.PI / 2) * 0.42, z));
      }
      group.add(new THREE.Line(new THREE.BufferGeometry().setFromPoints(points), laundryLineMaterial));
      for (const x of [-0.56, -0.32, -0.04, 0.28, 0.56].map((lane) => lane * FIELD.halfWidth)) {
        matrix.makeTranslation(x, 5.55, z);
        cloths.setMatrixAt(clothIndex, matrix);
        cloths.setColorAt(clothIndex, clothColors[clothIndex % clothColors.length]);
        clothIndex += 1;
      }
    }
    cloths.instanceMatrix.needsUpdate = true;
    if (cloths.instanceColor) cloths.instanceColor.needsUpdate = true;
    group.add(cloths);
  }

  _buildProps() {
    const add = (object, detailed = true) => {
      this.root.add(object);
      this.propInstances.push({ object, detailed });
      return object;
    };
    add(placeProp(this.library, 'car/sedan.glb', { x: -(FIELD.halfWidth + 4.4), z: -FIELD.halfLength * 0.45, height: 1.35, rotationY: 0.08, tint: 0xb8b2a4 }));
    add(placeProp(this.library, 'car/sedan.glb', { x: FIELD.halfWidth + 4.4, z: FIELD.halfLength * 0.49, height: 1.4, rotationY: Math.PI - 0.06, tint: 0x8f9da0 }));
    add(placeProp(this.library, PROP('truck-grey'), { x: -(FIELD.halfWidth + 4.5), z: FIELD.halfLength * 0.38, height: 2.15, rotationY: 0.03, tint: 0xb7a98d }));
    for (const side of [-1, 1]) {
      for (const z of [-FIELD.halfLength + 4, FIELD.halfLength - 5]) {
        add(placeProp(this.library, 'city-roads/light-square.glb', { x: side * (FIELD.halfWidth + 5.3), z, height: 7.2, rotationY: side < 0 ? Math.PI / 2 : -Math.PI / 2, tint: 0x8d9189 }));
      }
      for (const end of [-1, 1]) {
        for (const x of [3.8, 5.1]) add(placeProp(this.library, 'car/cone.glb', { x: side * x, z: end * (FIELD.halfLength - 1.5), height: 0.52, tint: 0xd98245 }), false);
      }
      add(placeProp(this.library, PROP('detail-bench'), { x: side * (FIELD.halfWidth + 3.2), z: 0, height: 0.85, rotationY: side < 0 ? Math.PI / 2 : -Math.PI / 2, tint: 0x9b8264 }), false);
      add(placeProp(this.library, PROP('tree-large'), { x: side * (FIELD.halfWidth + 3.8), z: side * FIELD.halfLength * 0.32, height: 4.8, tint: 0x8c9b72 }), false);
      add(placeProp(this.library, PROP(side < 0 ? 'wall-broken-type-a' : 'wall-broken-type-b'), { x: side * (FIELD.halfWidth + 2.5), z: side * -(FIELD.halfLength - 1.5), width: 2.4, height: 1.1, rotationY: side * 0.4, tint: 0xb77b60 }), false);
    }
  }

  /**
   * Instance the real imported GLB meshes in place. No substitute geometry is
   * created: each instance references the exact Kenney BufferGeometry/material.
   * Visibility metadata is retained so quality changes only compact matrices.
   */
  _batchStaticProps() {
    this.root.updateMatrixWorld(true);
    const inverseRoot = this.root.matrixWorld.clone().invert();
    const roadObjects = new Set(this.roadTiles.children);
    const propMetadata = new Map(this.propInstances.map((entry, index) => [entry.object, {
      propIndex: index, propCount: this.propInstances.length, detailed: entry.detailed,
    }]));
    const tops = [...new Set([...this.buildingFloors, ...propMetadata.keys(), ...roadObjects])];
    const groups = new Map();
    const entries = [];

    for (const top of tops) {
      const metadata = roadObjects.has(top)
        ? { road: true }
        : (propMetadata.get(top) || { floor: top.userData.floor });
      top.traverse((mesh) => {
        // GLTFLoader splits multi-primitive glTF meshes into single-material
        // children. Keep any unusual material-array mesh unbatched and visible.
        if (!mesh.isMesh || Array.isArray(mesh.material)) return;
        const key = `${mesh.geometry.uuid}|${materialBatchKey(mesh.material, mesh)}`;
        if (!groups.has(key)) groups.set(key, {
          geometry: mesh.geometry, material: mesh.material,
          castShadow: mesh.castShadow, receiveShadow: mesh.receiveShadow, entries: [],
        });
        const entry = {
          ...metadata,
          matrix: inverseRoot.clone().multiply(mesh.matrixWorld),
          mesh,
        };
        groups.get(key).entries.push(entry);
        entries.push(entry);
      });
    }

    // Detach only the meshes that were successfully instanced. Empty wrappers
    // are removed; any unbatchable material-array mesh stays in its original GLB.
    for (const entry of entries) entry.mesh.parent?.remove(entry.mesh);
    for (const top of tops) {
      let renderable = false;
      top.traverse((object) => { if (object.isMesh || object.isLine || object.isPoints) renderable = true; });
      if (!renderable) top.parent?.remove(top);
    }

    for (const group of groups.values()) {
      const mesh = new THREE.InstancedMesh(group.geometry, group.material, group.entries.length);
      mesh.name = `kenney-static-batch-${this.staticBatches.length}`;
      mesh.castShadow = group.castShadow;
      mesh.receiveShadow = group.receiveShadow;
      mesh.frustumCulled = false; // The whole compact street is a small world.
      mesh.instanceMatrix.setUsage(THREE.DynamicDrawUsage);
      group.entries.forEach((entry, index) => mesh.setMatrixAt(index, entry.matrix));
      mesh.instanceMatrix.needsUpdate = true;
      mesh.userData.isHomtiStaticBatch = true;
      this.root.add(mesh);
      this.staticBatches.push({ mesh, entries: group.entries });
    }
  }

  _updateStaticBatchVisibility() {
    for (const batch of this.staticBatches) {
      let count = 0;
      for (const entry of batch.entries) {
        let visible = true;
        if (entry.road) visible = this.qualityName !== 'low';
        else if (Number.isInteger(entry.floor)) visible = entry.floor < this.quality.buildings;
        else if (Number.isInteger(entry.propIndex)) {
          visible = !entry.detailed || entry.propIndex / entry.propCount < this.quality.props + 0.25;
        }
        if (visible) batch.mesh.setMatrixAt(count++, entry.matrix);
      }
      batch.mesh.count = count;
      batch.mesh.visible = count > 0;
      batch.mesh.instanceMatrix.needsUpdate = true;
    }
  }

  _buildBall() {
    const model = this.library.instantiate(FOOTBALL_PROP);
    const { size, center } = boundsOf(model);
    const visualRadius = FIELD.ballRadius * RENDER.ballVisualScale;
    const scale = (visualRadius * 2) / Math.max(size.x, size.y, size.z);
    model.scale.setScalar(scale);
    model.position.set(-center.x * scale, -center.y * scale, -center.z * scale);
    model.updateMatrixWorld(true);
    // Measure before the render root starts rolling. A world-axis AABB of a
    // rotating quantized mesh overestimates its diameter and is not a valid
    // asset-size check.
    this.ballNormalizedDiameter = Math.max(...boundsOf(model).size.toArray());
    model.name = 'licensed-32-panel-football';
    model.userData.asset = FOOTBALL_PROP;
    model.userData.sha256 = 'ea48c597851c4d8efd1c029ad9e1697365b019fcb8636ca629c3e6ba03e9cc9f';
    model.traverse((object) => {
      if (!object.isMesh) return;
      object.castShadow = true;
      object.receiveShadow = true;
      // The normalized dynamic ball is tiny; avoiding a stale source bounds
      // cull is safer on mobile when it spins near the screen edge.
      object.frustumCulled = false;
      const materials = Array.isArray(object.material) ? object.material : [object.material];
      for (const material of materials) {
        // Preserve the authored leather normal/ORM, panel colours and coat.
        material.envMapIntensity = 1.15;
        material.needsUpdate = true;
      }
    });
    this.ballModel = model;
    this.ballMesh = new THREE.Group();
    this.ballMesh.name = 'football-render-root';
    this.ballMesh.add(model);
    this.root.add(this.ballMesh);

    // A soft contact shadow and a speed/height marker improve readability
    // without changing the regulation physics sphere or drawing a giant arrow.
    const shadowMaterial = new THREE.MeshBasicMaterial({ color: 0x101812, transparent: true, opacity: 0.24, depthWrite: false });
    this.ballShadow = new THREE.Mesh(new THREE.CircleGeometry(visualRadius * 1.22, 24), shadowMaterial);
    this.ballShadow.rotation.x = -Math.PI / 2;
    this.ballShadow.position.y = 0.012;
    this.root.add(this.ballShadow);
    const markerMaterial = new THREE.MeshBasicMaterial({ color: 0xfff3c4, transparent: true, opacity: 0, depthWrite: false, side: THREE.DoubleSide });
    this.ballMarker = new THREE.Mesh(new THREE.RingGeometry(visualRadius * 1.42, visualRadius * 1.55, 32), markerMaterial);
    this.ballMarker.rotation.x = -Math.PI / 2;
    this.ballMarker.position.y = 0.034;
    this.ballMarker.visible = false;
    this.root.add(this.ballMarker);
  }

  _buildAtmosphere() {
    const count = Math.max(1, Math.floor(DUST.maxParticles * DUST.density));
    const positions = new Float32Array(count * 3);
    for (let i = 0; i < count; i += 1) {
      positions[i * 3] = (this.random() - 0.5) * (FIELD.halfWidth * 2 + 34);
      positions[i * 3 + 1] = 0.3 + this.random() * 10;
      positions[i * 3 + 2] = (this.random() - 0.5) * (FIELD.halfLength * 2 + 38);
    }
    const geometry = new THREE.BufferGeometry();
    geometry.setAttribute('position', new THREE.BufferAttribute(positions, 3));
    this.dust = new THREE.Points(geometry, new THREE.PointsMaterial({ color: 0xffdfaa, size: 0.045, transparent: true, opacity: 0.32 * DUST.density, depthWrite: false }));
    this.root.add(this.dust);

    const max = Math.max(QUALITY.high.particles, DUST.maxParticles);
    this.particlePositions = new Float32Array(max * 3);
    this.particleVelocities = new Float32Array(max * 3);
    this.particleLife = new Float32Array(max);
    this.particleGravity = new Float32Array(max);
    this.particleColors = new Float32Array(max * 3);
    const particleGeometry = new THREE.BufferGeometry();
    particleGeometry.setAttribute('position', new THREE.BufferAttribute(this.particlePositions, 3));
    particleGeometry.setAttribute('color', new THREE.BufferAttribute(this.particleColors, 3));
    this.particles = new THREE.Points(particleGeometry, new THREE.PointsMaterial({ size: 0.09, vertexColors: true, transparent: true, opacity: 0.9, depthWrite: false }));
    this.particles.frustumCulled = false;
    this.root.add(this.particles);
    for (let i = 0; i < max; i += 1) this.particlePositions[i * 3 + 1] = -100;
    this.particles.geometry.attributes.position.needsUpdate = true;
    this.particleCursor = 0;
  }

  burst(position, type = 'dust', amount = 40) {
    const count = Math.min(amount, Math.floor(QUALITY[this.qualityName].particles), this.particleLife.length);
    const golden = type === 'confetti';
    for (let i = 0; i < count; i += 1) {
      const index = this.particleCursor++ % this.particleLife.length;
      this.particleLife[index] = golden
        ? 0.7 + this.random() * 1.25
        : DUST.lifetime * (1 + (this.random() - 0.5) * DUST.lifetimeVariation);
      const spread = golden ? 0.4 : DUST.spread;
      this.particlePositions[index * 3] = position.x + (this.random() - 0.5) * spread;
      this.particlePositions[index * 3 + 1] = position.y + this.random() * (golden ? 0.35 : 0.12);
      this.particlePositions[index * 3 + 2] = position.z + (this.random() - 0.5) * spread;
      this.particleVelocities[index * 3] = (this.random() - 0.5) * (golden ? 4 : DUST.spread * 2);
      this.particleVelocities[index * 3 + 1] = golden ? 1.5 + this.random() * 5 : DUST.riseSpeed * (0.6 + this.random());
      this.particleVelocities[index * 3 + 2] = (this.random() - 0.5) * (golden ? 4 : DUST.spread * 2);
      this.particleGravity[index] = golden ? 5.5 : 0.08;
      const color = new THREE.Color(golden ? (i % 3 === 0 ? 0xd71920 : (i % 3 === 1 ? 0xf4c542 : 0x00a651)) : 0x9a8264);
      this.particleColors[index * 3] = color.r;
      this.particleColors[index * 3 + 1] = color.g;
      this.particleColors[index * 3 + 2] = color.b;
    }
    this.particles.geometry.attributes.position.needsUpdate = true;
    this.particles.geometry.attributes.color.needsUpdate = true;
  }

  disturbNet(position, strength = 5) {
    for (const net of this.nets) {
      if (Math.sign(position.z) !== net.side) continue;
      const array = net.geometry.attributes.position.array;
      for (let i = 0; i < array.length; i += 3) {
        const distance = Math.hypot(array[i] - position.x, array[i + 1] - position.y);
        if (distance < 1.7) net.velocity[i + 2] += net.side * strength * (1 - distance / 1.7) * 0.12;
      }
    }
  }

  update(dt, ball, renderPosition = null) {
    this.time += dt;
    const renderBall = renderPosition || ball.position;
    this.ballMesh.position.copy(renderBall);
    const speed = Math.hypot(ball.velocity.x, ball.velocity.z);
    if (speed > 0.02) {
      _axis.set(ball.velocity.z, 0, -ball.velocity.x).normalize();
      this.ballMesh.rotateOnWorldAxis(_axis, speed * dt / (FIELD.ballRadius * RENDER.ballVisualScale));
    }
    const height = Math.max(0, renderBall.y - FIELD.ballRadius);
    this.ballShadow.position.set(renderBall.x, 0.012, renderBall.z);
    this.ballShadow.scale.setScalar(clamp(1 + height * 0.18, 1, 1.8));
    this.ballShadow.material.opacity = 0.24 * clamp(1 - height * 0.22, 0.25, 1);
    this.ballMarker.position.set(renderBall.x, 0.034, renderBall.z);
    this.ballMarker.visible = speed > RENDER.ballMarkerDistance || height > 0.35;
    this.ballMarker.material.opacity = this.ballMarker.visible ? 0.42 : 0;
    for (const net of this.nets) {
      const array = net.geometry.attributes.position.array;
      for (let i = 0; i < array.length; i += 3) {
        const spring = (net.base[i + 2] - array[i + 2]) * 38;
        net.velocity[i + 2] += spring * dt;
        net.velocity[i + 2] *= Math.max(0, 1 - 5.2 * dt);
        array[i + 2] += net.velocity[i + 2] * dt;
        array[i] = net.base[i] + Math.sin(this.time * 2 + i) * Math.min(0.015, Math.abs(net.velocity[i + 2]) * 0.01);
      }
      net.geometry.attributes.position.needsUpdate = true;
    }
    this.dust.rotation.y += dt * 0.003;
    this.dust.position.x = Math.sin(this.time * 0.08) * 1.5;
    if (speed > DUST.speedThreshold && ball.position.y < 0.35 && this.dust.visible) {
      this.dustEmission += dt * DUST.emissionRate * Math.min(2, speed / DUST.speedThreshold);
      while (this.dustEmission >= 1) {
        this.burst(ball.position, 'dust', 1);
        this.dustEmission -= 1;
      }
    } else this.dustEmission = 0;
    for (let i = 0; i < this.particleLife.length; i += 1) {
      if (this.particleLife[i] <= 0) continue;
      this.particleLife[i] -= dt;
      this.particleVelocities[i * 3 + 1] -= this.particleGravity[i] * dt;
      this.particlePositions[i * 3] += this.particleVelocities[i * 3] * dt;
      this.particlePositions[i * 3 + 1] += this.particleVelocities[i * 3 + 1] * dt;
      this.particlePositions[i * 3 + 2] += this.particleVelocities[i * 3 + 2] * dt;
      if (this.particlePositions[i * 3 + 1] < 0.03 || this.particleLife[i] <= 0) {
        this.particleLife[i] = 0;
        this.particlePositions[i * 3 + 1] = -100;
      }
    }
    this.particles.geometry.attributes.position.needsUpdate = true;
  }

  diagnostics() {
    const intersectingRoadTiles = this.roadTileBounds.filter((bounds) => (
      bounds.max.x > -FIELD.halfWidth && bounds.min.x < FIELD.halfWidth
      && bounds.max.z > -FIELD.halfLength && bounds.min.z < FIELD.halfLength
    )).length;
    const highestRoadTileY = this.roadTileBounds.length
      ? Math.max(...this.roadTileBounds.map((bounds) => bounds.max.y))
      : null;
    let meshes = 0;
    let triangles = 0;
    const materials = new Set();
    this.ballModel?.traverse((object) => {
      if (!object.isMesh) return;
      meshes += 1;
      const geometry = object.geometry;
      triangles += (geometry.index ? geometry.index.count : geometry.attributes.position.count) / 3;
      for (const material of Array.isArray(object.material) ? object.material : [object.material]) materials.add(material);
    });
    return {
      pitch: {
        width: FIELD.halfWidth * 2,
        length: FIELD.halfLength * 2,
        turf: Boolean(this.pitchSurface),
        surfaceY: this.pitchSurface?.position.y ?? null,
        roadTiles: {
          count: this.roadTileBounds.length,
          intersectingPitch: intersectingRoadTiles,
          highestTopY: highestRoadTileY,
        },
      },
      ball: {
        asset: FOOTBALL_PROP,
        sha256: this.ballModel?.userData.sha256 || null,
        meshes, triangles,
        materials: [...materials].map((material) => ({ name: material.name, roughness: material.roughness, hasNormalMap: Boolean(material.normalMap), hasRoughnessMap: Boolean(material.roughnessMap), clearcoat: material.clearcoat || 0 })),
        visualDiameter: this.ballNormalizedDiameter || 0,
        physicsDiameter: FIELD.ballRadius * 2,
        visualScale: RENDER.ballVisualScale,
      },
    };
  }

  applyRenderSettings(settings = {}) {
    this.renderSettings = { ...settings };
    const fogDensity = clamp(Number(settings.fogDensity ?? RENDER.fogDensity), 0, 0.04);
    if (this.scene.fog) {
      // Map the exposed density control onto the existing linear fog. This
      // keeps distant street geometry readable on small mobile screens.
      const amount = fogDensity / 0.04;
      this.scene.fog.near = FIELD.halfLength + 30 - amount * (FIELD.halfLength + 2);
      this.scene.fog.far = FIELD.halfLength * 4 + 20 - amount * (FIELD.halfLength * 2 + 10);
    }
    this.sun.intensity = RENDER.sunIntensity;
    this.hemi.intensity = RENDER.hemisphereIntensity;
    this.fill.intensity = RENDER.fillIntensity;
    if (this.ground?.material) this.ground.material.aoMapIntensity = RENDER.aoIntensity;
    this.dust.material.opacity = 0.32 * DUST.density;
  }

  setQuality(name) {
    this.qualityName = name;
    this.quality = QUALITY[name];
    this.sun.castShadow = this.quality.shadows;
    this.sun.shadow.mapSize.set(this.quality.shadowSize, this.quality.shadowSize);
    if (this.sun.shadow.map) { this.sun.shadow.map.dispose(); this.sun.shadow.map = null; }
    for (const object of this.buildingFloors) object.visible = object.userData.floor < this.quality.buildings;
    this.propInstances.forEach(({ object, detailed }, index) => { object.visible = !detailed || index / this.propInstances.length < this.quality.props + 0.25; });
    this.roadTiles.visible = name !== 'low';
    this.dust.visible = name !== 'low';
    this._updateStaticBatchVisibility();
  }
}
