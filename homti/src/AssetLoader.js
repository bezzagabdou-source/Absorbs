import * as THREE from 'three';
import { FBXLoader } from 'three/addons/loaders/FBXLoader.js';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { clone as cloneSkeleton } from 'three/addons/utils/SkeletonUtils.js';
import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js';
import { rocketboxBodyImage, createRocketboxKitTexture, createRocketboxPlayerMaterial } from './RocketboxCharacter.js';

export const FOOTBALL_PROP = 'football/soccer-ball.glb';

const PROP_FILES = [
  'retro-urban/road-dirt-straight.glb', 'retro-urban/road-dirt-damaged.glb', 'retro-urban/road-dirt-pavement.glb',
  'retro-urban/wall-a.glb', 'retro-urban/wall-a-window.glb', 'retro-urban/wall-a-door.glb',
  'retro-urban/wall-a-flat-garage.glb', 'retro-urban/wall-a-roof.glb', 'retro-urban/balcony-type-a.glb',
  'retro-urban/detail-light-single.glb', 'retro-urban/detail-bench.glb',
  'retro-urban/wall-broken-type-a.glb', 'retro-urban/wall-broken-type-b.glb',
  'retro-urban/tree-large.glb', 'retro-urban/truck-grey.glb',
  'car/sedan.glb', 'car/cone.glb', 'city-roads/light-square.glb',
  FOOTBALL_PROP, 'space/satelliteDish.glb', 'modular-buildings/building-window-balcony.glb',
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

const CHARACTER_MATERIAL = Object.freeze({ SKIN: 0, KIT: 1, HAIR: 2, BOOTS: 3 });

function characterCategory(r, g, b, u, v) {
  // CanvasTexture flipY: v=1 is the top of the supplied 1024px atlas.
  const upperLeft = u < 0.63 && v > 0.50;
  if (upperLeft && r > 35 && r < 130 && g < 75 && b < 65 && r > g * 1.35) return CHARACTER_MATERIAL.HAIR;
  const dark = r < 75 && g < 75 && b < 75;
  if (u > 0.60 && dark) return CHARACTER_MATERIAL.BOOTS;
  if ((u < 0.63 && v < 0.50) || (u > 0.60 && v < 0.27)) return CHARACTER_MATERIAL.KIT;
  if (g > r * 1.15 && g > b * 1.05 && g > 70) return CHARACTER_MATERIAL.BOOTS;
  if (dark && v < 0.50) return CHARACTER_MATERIAL.BOOTS;
  return CHARACTER_MATERIAL.SKIN;
}

/** Loads real, licensed Kenney assets once and shares geometry between clones. */
export class AssetLibrary {
  constructor(basePath = './assets/') {
    this.basePath = basePath;
    const params = typeof location === 'undefined' ? new URLSearchParams() : new URLSearchParams(location.search);
    this.characterProfile = params.get('character') === 'kenney' ? 'kenney' : 'rocketbox';
    this.characterAsset = this.characterProfile === 'rocketbox' ? 'models/characters/rocketboxHybrid.glb' : 'models/characters/characterMedium.fbx';
    // Experimental Jump is opt-in and isolated from the reviewed base character.
    // ?jump=1 enables it; ?jump=0 (or omitting the flag) keeps the default path.
    this.experimentalJump = this.characterProfile === 'rocketbox' && params.get('jump') === '1';
    this.experimentalJumpAsset = 'models/characters/rocketboxJumpExperimental.glb';
    this.locomotion = this.characterProfile === 'rocketbox'
      ? { walkSpeed: 1.4, runSpeed: 2.6, jumpEnabled: this.experimentalJump }
      : { walkSpeed: 0, runSpeed: 4.1, jumpEnabled: false };
    this.props = new Map();
    this.kitTextures = new Map();
    this.clips = [];
    this.character = null;
    this.rocketboxImage = null;
    this.report = { props: 0, bones: 0, skinnedMeshes: 0, clips: [], materialGroups: 0, materialTriangles: [0, 0, 0, 0], kitTextures: 0,
      characterProfile: this.characterProfile, characterAsset: this.characterAsset,
      experimentalJump: { enabled: this.experimentalJump, loaded: false, asset: this.experimentalJump ? this.experimentalJumpAsset : null } };
  }

  _prepareCharacterMaterials(mesh) {
    const geometry = mesh.geometry;
    const uv = geometry?.attributes?.uv;
    if (!geometry || !uv || !this.skinImage) return;
    const width = this.skinImage.width || 1024;
    const height = this.skinImage.height || 1024;
    const canvas = document.createElement('canvas');
    canvas.width = width; canvas.height = height;
    const context = canvas.getContext('2d', { willReadFrequently: true });
    context.drawImage(this.skinImage, 0, 0, width, height);
    const pixels = context.getImageData(0, 0, width, height).data;
    // Kenney's FBX is non-indexed. Add an index over the existing vertices so
    // material ranges can be sorted without duplicating or altering a vertex.
    const source = geometry.index?.array
      || Array.from({ length: geometry.attributes.position.count }, (_, index) => index);
    const buckets = [[], [], [], []];
    for (let offset = 0; offset < source.length; offset += 3) {
      const a = source[offset], b = source[offset + 1], c = source[offset + 2];
      const u = (uv.getX(a) + uv.getX(b) + uv.getX(c)) / 3;
      const v = (uv.getY(a) + uv.getY(b) + uv.getY(c)) / 3;
      const x = Math.max(0, Math.min(width - 1, Math.floor(u * width)));
      const y = Math.max(0, Math.min(height - 1, Math.floor((1 - v) * height)));
      const pixel = (y * width + x) * 4;
      const category = characterCategory(pixels[pixel], pixels[pixel + 1], pixels[pixel + 2], u, v);
      buckets[category].push(a, b, c);
    }
    const sorted = [];
    geometry.clearGroups();
    let start = 0;
    buckets.forEach((bucket, category) => {
      if (!bucket.length) return;
      sorted.push(...bucket);
      geometry.addGroup(start, bucket.length, category);
      start += bucket.length;
      this.report.materialGroups += 1;
      this.report.materialTriangles[category] += bucket.length / 3;
    });
    // Only triangle order changes. Positions, UVs, bones and skin weights remain
    // the exact licensed FBX data; four material ranges share those vertices.
    geometry.setIndex(sorted);
    mesh.userData.characterMaterialGroups = buckets.map((bucket) => bucket.length / 3);
  }

  async load(onProgress = () => {}) {
    const fbx = new FBXLoader();
    const gltf = new GLTFLoader();
    // The licensed football uses EXT_meshopt_compression. The decoder is
    // bundled by esbuild, so this never becomes a runtime network dependency.
    gltf.setMeshoptDecoder(MeshoptDecoder);
    await MeshoptDecoder.ready;
    const textures = new THREE.TextureLoader();
    const characterJobs = this.characterProfile === 'rocketbox'
      ? [
        ['character', () => gltf.loadAsync(`${this.basePath}${this.characterAsset}`)],
        ...(this.experimentalJump ? [['experimentalJump', () => gltf.loadAsync(`${this.basePath}${this.experimentalJumpAsset}`)]] : []),
      ]
      : [
        ['character', () => fbx.loadAsync(`${this.basePath}${this.characterAsset}`)],
        ['idle', () => fbx.loadAsync(`${this.basePath}animations/kenney/idle.fbx`)],
        ['run', () => fbx.loadAsync(`${this.basePath}animations/kenney/run.fbx`)],
        ['jump', () => fbx.loadAsync(`${this.basePath}animations/kenney/jump.fbx`)],
        ['skin', () => textures.loadAsync(`${this.basePath}textures/characters/skaterMaleA.png`)],
      ];
    const jobs = [
      ...characterJobs,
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
    const rocketbox = this.characterProfile === 'rocketbox';
    const model = rocketbox ? map.get('character').scene : map.get('character');
    model.userData.characterProfile = this.characterProfile;
    if (rocketbox) {
      this.rocketboxImage = rocketboxBodyImage(model);
      // The base GLB's legacy 0.5 s Jump is deliberately not exposed. The
      // reviewed Idle/Walk/Run clips remain unchanged in both flag states.
      this.clips = ['Idle', 'Walk', 'Run'].map((name) => {
        const clip = map.get('character').animations.find((item) => item.name === name);
        if (!clip) throw new Error(`Missing Rocketbox animation: ${name}`);
        return clip;
      });
      if (this.experimentalJump) {
        const jumpAsset = map.get('experimentalJump');
        const clip = jumpAsset?.animations.find((item) => item.name === 'Jump');
        if (!clip) throw new Error('Missing experimental Rocketbox animation: Jump');
        this.clips.push(clip);
        this.report.experimentalJump = {
          ...this.report.experimentalJump, loaded: true,
          duration: clip.duration, tracks: clip.tracks.length,
        };
      }
    } else {
      const skin = map.get('skin');
      skin.colorSpace = THREE.SRGBColorSpace;
      skin.magFilter = THREE.NearestFilter;
      skin.minFilter = THREE.LinearMipmapLinearFilter;
      this.skinImage = skin.image;
      this.clips = [
        longestClip(map.get('idle'), 'Idle'),
        longestClip(map.get('run'), 'Run'),
        longestClip(map.get('jump'), 'Jump'),
      ];
    }

    model.traverse((object) => {
      if (object.isBone) this.report.bones += 1;
      if (object.isSkinnedMesh) this.report.skinnedMeshes += 1;
      if (object.isMesh) {
        if (!rocketbox) {
          object.material = new THREE.MeshStandardMaterial({ map: map.get('skin'), roughness: 0.88, metalness: 0 });
          this._prepareCharacterMaterials(object);
        }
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
          // Keep the football's authored leather normal/ORM and clearcoat.
          // The old environment-prop roughness floor made its panels look flat.
          if (path !== FOOTBALL_PROP) material.roughness = Math.max(0.72, material.roughness ?? 0.8);
        }
      });
      this.props.set(path, scene);
    }
    this.report.props = this.props.size;
    onProgress(1, 'ready');
    return this;
  }

  createKitTexture(team, role = 'OUT', number = 0) {
    if (this.characterProfile === 'rocketbox') {
      const key = `rocketbox-${team}-${role}-${number}`;
      if (this.kitTextures.has(key)) return this.kitTextures.get(key);
      const texture = createRocketboxKitTexture(this.rocketboxImage, team, role, number, this.character);
      this.kitTextures.set(key, texture);
      this.report.kitTextures = this.kitTextures.size;
      return texture;
    }
    const primary = role === 'GK' ? '#f4c542' : (team === 0 ? '#00a651' : '#d71920');
    const secondary = role === 'GK' ? '#20262b' : (team === 0 ? '#123d2c' : '#f1eee5');
    const key = `${team}-${role}-${number}`;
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
    const setColor = (index, color, shade) => {
      data[index] = Math.min(255, color[0] * shade);
      data[index + 1] = Math.min(255, color[1] * shade);
      data[index + 2] = Math.min(255, color[2] * shade);
    };
    for (let y = 0; y < canvas.height; y += 1) {
      for (let x = 0; x < canvas.width; x += 1) {
        const index = (y * canvas.width + x) * 4;
        const r = data[index], g = data[index + 1], b = data[index + 2];
        const u = x / sx, v = y / sy;
        // These are atlas regions, not a full-image hue rotation: the licensed
        // face, ears, hair and hands keep their original pixels and expression.
        const shirt = u >= 145 && u <= 490 && v >= 490 && v <= 1000;
        const sidePanel = ((u >= 0 && u < 145) || (u > 490 && u <= 620)) && v >= 475 && v <= 1000
          && r > 180 && g > 180 && b > 180;
        const pantsBlue = u > 600 && v > 735 && b > r * 1.12 && b > g * 0.72 && g > 45;
        const bootGreen = u > 640 && u < 800 && v > 130 && v < 475 && g > r * 1.15 && g > b * 1.05;
        if (shirt) {
          const weave = (x % 4 === 0 ? 0.97 : 1) * (y % 4 === 0 ? 0.98 : 1);
          const fold = 0.88 + 0.07 * Math.sin((u - 145) * 0.035) + 0.05 * Math.sin(v * 0.025);
          setColor(index, main, fold * weave);
        } else if (sidePanel) {
          setColor(index, second, 0.92 + 0.06 * Math.sin(v * 0.04));
        } else if (pantsBlue) {
          const shade = 0.72 + (r + g + b) / 765 * 0.36;
          setColor(index, second, shade);
        } else if (bootGreen) {
          setColor(index, main, 0.48 + (r + g + b) / 765 * 0.20);
        }
      }
    }
    context.putImageData(image, 0, 0);
    const line = (x1, y1, x2, y2, color, width = 2) => {
      context.beginPath(); context.moveTo(x1 * sx, y1 * sy); context.lineTo(x2 * sx, y2 * sy);
      context.strokeStyle = color; context.lineWidth = width * sx; context.stroke();
    };
    // Tailoring, ventilation and stitching are texture detail, not extra meshes.
    line(158, 500, 158, 985, 'rgba(255,255,255,.28)', 2);
    line(477, 500, 477, 985, 'rgba(0,0,0,.25)', 2);
    for (let y = 520; y < 970; y += 22) {
      line(151, y, 158, y + 5, 'rgba(255,255,255,.38)', 1);
      line(477, y, 484, y + 5, 'rgba(255,255,255,.25)', 1);
    }
    for (let x = 205; x <= 435; x += 46) line(x, 510, x + 8, 590, 'rgba(0,0,0,.10)', 3);
    for (let x = 650; x < 1000; x += 54) line(x, 760, x + 12, 1000, 'rgba(255,255,255,.10)', 2);
    context.textAlign = 'center'; context.textBaseline = 'middle';
    // The licensed atlas has a front island near the original skull and a
    // separate, 180-degree-rotated back island. Keep the face/hair pixels
    // untouched, put a small crest on the front, and orient the back number
    // for the camera rather than mirroring it on the shirt.
    context.save();
    context.translate(318 * sx, 842 * sy);
    context.scale(sx, sy);
    context.beginPath();
    context.moveTo(-38, -42); context.lineTo(38, -42); context.lineTo(32, 20);
    context.quadraticCurveTo(0, 58, -32, 20); context.closePath();
    context.fillStyle = '#f4c542'; context.fill();
    context.beginPath();
    context.moveTo(-30, -34); context.lineTo(30, -34); context.lineTo(25, 16);
    context.quadraticCurveTo(0, 46, -25, 16); context.closePath();
    context.fillStyle = primary; context.fill();
    context.beginPath(); context.arc(0, -2, 17, 0, Math.PI * 2);
    context.fillStyle = '#f7f3e8'; context.fill();
    context.strokeStyle = '#20262b'; context.lineWidth = 2; context.stroke();
    context.beginPath(); context.moveTo(-8, -10); context.lineTo(8, -10); context.lineTo(12, 3);
    context.lineTo(0, 13); context.lineTo(-12, 3); context.closePath(); context.stroke();
    context.font = '800 17px Arial, sans-serif'; context.fillStyle = '#f7f3e8';
    context.fillText('HOMTI', 0, 37);
    context.restore();
    const backText = (text, y, font, fill, stroke = null) => {
      context.save();
      context.translate(318 * sx, y * sy);
      context.rotate(Math.PI);
      context.font = font;
      context.textAlign = 'center'; context.textBaseline = 'middle';
      if (stroke) { context.lineWidth = 5 * sx; context.strokeStyle = stroke; context.strokeText(text, 0, 0); }
      context.fillStyle = fill; context.fillText(text, 0, 0);
      context.restore();
    };
    backText('HOMTI', 555, `700 ${34 * sx}px Arial, sans-serif`, 'rgba(255,255,255,.82)');
    backText(String(number || 0), 690, `900 ${106 * sx}px Arial, sans-serif`,
      secondary === '#f1eee5' ? '#d71920' : '#f7f3e8', 'rgba(0,0,0,.28)');
    const texture = new THREE.CanvasTexture(canvas);
    texture.colorSpace = THREE.SRGBColorSpace;
    texture.magFilter = THREE.LinearFilter;
    texture.minFilter = THREE.LinearMipmapLinearFilter;
    texture.anisotropy = 16;
    texture.needsUpdate = true;
    this.kitTextures.set(key, texture);
    this.report.kitTextures = this.kitTextures.size;
    return texture;
  }

  createPlayerModel(team, role, number = 0) {
    if (!this.character) throw new Error('Character asset is not loaded');
    const model = cloneSkeleton(this.character);
    const texture = this.createKitTexture(team, role, number);
    if (this.characterProfile === 'rocketbox') {
      model.traverse((object) => {
        if (!object.isMesh) return;
        object.material = Array.isArray(object.material)
          ? object.material.map((material) => createRocketboxPlayerMaterial(material, texture, object.name))
          : createRocketboxPlayerMaterial(object.material, texture, object.name);
        object.castShadow = true;
        object.receiveShadow = true;
        object.frustumCulled = false;
      });
      return model;
    }
    const materials = [
      new THREE.MeshStandardMaterial({ map: texture, roughness: 0.88, metalness: 0 }),
      new THREE.MeshStandardMaterial({ map: texture, roughness: 0.88, metalness: 0 }),
      new THREE.MeshStandardMaterial({ map: texture, roughness: 0.88, metalness: 0 }),
      new THREE.MeshStandardMaterial({ map: texture, roughness: 0.64, metalness: 0 }),
    ];
    model.traverse((object) => {
      if (!object.isMesh) return;
      object.material = object.geometry?.groups?.length ? materials : materials[0];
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
