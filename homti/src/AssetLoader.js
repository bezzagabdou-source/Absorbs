import * as THREE from 'three';
import { FBXLoader } from 'three/addons/loaders/FBXLoader.js';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { clone as cloneSkeleton } from 'three/addons/utils/SkeletonUtils.js';

const PROP_FILES = [
  'retro-urban/road-dirt-straight.glb', 'retro-urban/road-dirt-damaged.glb', 'retro-urban/road-dirt-pavement.glb',
  'retro-urban/wall-a.glb', 'retro-urban/wall-a-window.glb', 'retro-urban/wall-a-door.glb',
  'retro-urban/wall-a-flat-garage.glb', 'retro-urban/wall-a-roof.glb', 'retro-urban/balcony-type-a.glb',
  'retro-urban/detail-light-single.glb', 'retro-urban/detail-bench.glb',
  'retro-urban/wall-broken-type-a.glb', 'retro-urban/wall-broken-type-b.glb',
  'retro-urban/tree-large.glb', 'retro-urban/truck-grey.glb',
  'car/sedan.glb', 'car/cone.glb', 'city-roads/light-square.glb',
  'minigolf/ball-red.glb', 'space/satelliteDish.glb', 'modular-buildings/building-window-balcony.glb',
];

function longestClip(fbx, name) {
  // Kenney includes a one-frame bind pose alongside the actual animation.
  const clip = [...fbx.animations].sort((a, b) => b.duration - a.duration)[0];
  if (!clip) throw new Error(`Missing animation: ${name}`);
  const result = clip.clone();
  result.name = name;
  return result;
}

function rgb(hex) {
  const value = hex.replace('#', '');
  return [parseInt(value.slice(0, 2), 16), parseInt(value.slice(2, 4), 16), parseInt(value.slice(4, 6), 16)];
}

/** Loads real, licensed Kenney assets once and shares geometry between clones. */
export class AssetLibrary {
  constructor(basePath = './assets/') {
    this.basePath = basePath;
    this.props = new Map();
    this.kitTextures = new Map();
    this.clips = [];
    this.character = null;
    this.report = { props: 0, bones: 0, skinnedMeshes: 0, clips: [] };
  }

  async load(onProgress = () => {}) {
    const fbx = new FBXLoader();
    const gltf = new GLTFLoader();
    const textures = new THREE.TextureLoader();
    const jobs = [
      ['character', () => fbx.loadAsync(`${this.basePath}models/characters/characterMedium.fbx`)],
      ['idle', () => fbx.loadAsync(`${this.basePath}animations/kenney/idle.fbx`)],
      ['run', () => fbx.loadAsync(`${this.basePath}animations/kenney/run.fbx`)],
      ['jump', () => fbx.loadAsync(`${this.basePath}animations/kenney/jump.fbx`)],
      ['skin', () => textures.loadAsync(`${this.basePath}textures/characters/skaterMaleA.png`)],
      ...PROP_FILES.map((path) => [path, () => gltf.loadAsync(`${this.basePath}models/props/${path}`)]),
    ];
    let completed = 0;
    const results = await Promise.all(jobs.map(async ([key, job]) => {
      try {
        const value = await job();
        completed += 1;
        onProgress(completed / jobs.length, key);
        return [key, value];
      } catch (error) {
        throw new Error(`Could not load licensed asset ${key}: ${error.message}`, { cause: error });
      }
    }));
    const map = new Map(results);
    const model = map.get('character');
    const skin = map.get('skin');
    skin.colorSpace = THREE.SRGBColorSpace;
    skin.magFilter = THREE.NearestFilter;
    skin.minFilter = THREE.LinearMipmapLinearFilter;
    this.skinImage = skin.image;

    model.traverse((object) => {
      if (object.isBone) this.report.bones += 1;
      if (object.isSkinnedMesh) this.report.skinnedMeshes += 1;
      if (object.isMesh) {
        object.material = new THREE.MeshStandardMaterial({ map: skin, roughness: 0.88, metalness: 0 });
        object.castShadow = true;
        object.receiveShadow = true;
        // Animated bounds are conservative; skinned vertices can leave the bind box.
        object.frustumCulled = false;
      }
    });
    model.updateMatrixWorld(true);
    const bounds = new THREE.Box3().setFromObject(model);
    const size = bounds.getSize(new THREE.Vector3());
    const normalization = 1.75 / Math.max(0.001, size.y);
    model.scale.setScalar(normalization);
    model.position.y = -bounds.min.y * normalization;
    model.updateMatrixWorld(true);
    this.character = model;
    this.clips = [
      longestClip(map.get('idle'), 'Idle'),
      longestClip(map.get('run'), 'Run'),
      longestClip(map.get('jump'), 'Jump'),
    ];
    this.report.clips = this.clips.map((clip) => ({ name: clip.name, duration: clip.duration, tracks: clip.tracks.length }));

    for (const path of PROP_FILES) {
      const scene = map.get(path).scene;
      scene.traverse((object) => {
        if (!object.isMesh) return;
        object.castShadow = true;
        object.receiveShadow = true;
        const materials = Array.isArray(object.material) ? object.material : [object.material];
        for (const material of materials) {
          if (material.map) material.map.colorSpace = THREE.SRGBColorSpace;
          material.roughness = Math.max(0.72, material.roughness ?? 0.8);
        }
      });
      this.props.set(path, scene);
    }
    this.report.props = this.props.size;
    onProgress(1, 'ready');
    return this;
  }

  createKitTexture(team, role = 'OUT') {
    const primary = role === 'GK' ? '#f4c542' : (team === 0 ? '#00a651' : '#d71920');
    const secondary = role === 'GK' ? '#20262b' : (team === 0 ? '#123d2c' : '#f1eee5');
    const key = `${team}-${role}`;
    if (this.kitTextures.has(key)) return this.kitTextures.get(key);
    const canvas = document.createElement('canvas');
    canvas.width = this.skinImage.width || 1024;
    canvas.height = this.skinImage.height || 1024;
    const context = canvas.getContext('2d', { willReadFrequently: true });
    context.drawImage(this.skinImage, 0, 0, canvas.width, canvas.height);
    const image = context.getImageData(0, 0, canvas.width, canvas.height);
    const data = image.data;
    const main = rgb(primary);
    const second = rgb(secondary);
    const sx = canvas.width / 1024;
    const sy = canvas.height / 1024;
    for (let y = 0; y < canvas.height; y += 1) {
      for (let x = 0; x < canvas.width; x += 1) {
        const index = (y * canvas.width + x) * 4;
        const r = data[index], g = data[index + 1], b = data[index + 2];
        const u = x / sx, v = y / sy;
        const shirtRed = u < 620 && v > 475 && r > 125 && r > g * 1.32 && r > b * 1.22;
        const shirtLogo = u > 145 && u < 490 && v > 490 && v < 1000 && r > 225 && g > 225 && b > 225;
        const pantsBlue = u > 600 && v > 735 && b > r * 1.12 && b > g * 0.72 && g > 45;
        if (shirtRed || shirtLogo) {
          const shade = 0.68 + (r + g + b) / 765 * 0.42;
          data[index] = Math.min(255, main[0] * shade);
          data[index + 1] = Math.min(255, main[1] * shade);
          data[index + 2] = Math.min(255, main[2] * shade);
        } else if (pantsBlue) {
          const shade = 0.72 + (r + g + b) / 765 * 0.36;
          data[index] = Math.min(255, second[0] * shade);
          data[index + 1] = Math.min(255, second[1] * shade);
          data[index + 2] = Math.min(255, second[2] * shade);
        }
      }
    }
    context.putImageData(image, 0, 0);
    const texture = new THREE.CanvasTexture(canvas);
    texture.colorSpace = THREE.SRGBColorSpace;
    texture.magFilter = THREE.NearestFilter;
    texture.minFilter = THREE.LinearMipmapLinearFilter;
    texture.anisotropy = 4;
    texture.needsUpdate = true;
    this.kitTextures.set(key, texture);
    return texture;
  }

  createPlayerModel(team, role) {
    if (!this.character) throw new Error('Character asset is not loaded');
    const model = cloneSkeleton(this.character);
    const texture = this.createKitTexture(team, role);
    model.traverse((object) => {
      if (!object.isMesh) return;
      object.material = new THREE.MeshStandardMaterial({ map: texture, roughness: 0.86, metalness: 0 });
      object.castShadow = true;
      object.receiveShadow = true;
      object.frustumCulled = false;
    });
    return model;
  }

  instantiate(path) {
    const source = this.props.get(path);
    if (!source) throw new Error(`Unknown prop: ${path}`);
    return source.clone(true);
  }
}
