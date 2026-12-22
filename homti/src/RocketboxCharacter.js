import * as THREE from 'three';

/**
 * Logical HOMTI joints mapped to the licensed Rocketbox Biped hierarchy.
 * Spine1 keeps additive torso poses from moving the thighs (which attach to
 * Bip01_Spine). Rocketbox clavicles attach to Bip01_Neck, so a logical neck
 * look must use Bip01_Head rather than rotating the arms with the neck.
 *
 * Rocketbox has no independent native joints equivalent to HOMTI's Neck and
 * UpperChest without also moving the clavicles. They are deliberately listed
 * as unsupported instead of silently aliasing two logical joints to one bone.
 */
export const ROCKETBOX_LOGICAL_BONES = Object.freeze({
  Hips: 'Bip01_Pelvis',
  Spine: 'Bip01_Spine1', Chest: 'Bip01_Spine2', Head: 'Bip01_Head',
  LeftUpLeg: 'Bip01_L_Thigh', LeftLeg: 'Bip01_L_Calf', LeftFoot: 'Bip01_L_Foot', LeftToes: 'Bip01_L_Toe0',
  RightUpLeg: 'Bip01_R_Thigh', RightLeg: 'Bip01_R_Calf', RightFoot: 'Bip01_R_Foot', RightToes: 'Bip01_R_Toe0',
  LeftShoulder: 'Bip01_L_Clavicle', LeftArm: 'Bip01_L_UpperArm', LeftForeArm: 'Bip01_L_Forearm', LeftHand: 'Bip01_L_Hand',
  RightShoulder: 'Bip01_R_Clavicle', RightArm: 'Bip01_R_UpperArm', RightForeArm: 'Bip01_R_Forearm', RightHand: 'Bip01_R_Hand',
});

export const ROCKETBOX_UNSUPPORTED_LOGICAL_BONES = Object.freeze({
  Neck: 'Bip01_Neck parents both clavicles; ball-look poses use Bip01_Head',
  UpperChest: 'No independent native upper-chest joint without moving the clavicles',
});

// Rest-world alignment to the logical Kenney axes, measured on the reviewed
// hybrid GLB. additivity is axis * localEuler * axis^-1, not a naive local Euler.
export const ROCKETBOX_LOGICAL_AXES = Object.freeze({
  Hips: [-0.500001153614148, -0.5000002246462546, -0.4999997753486289, 0.49999884638820624],
  Spine: [-0.5124124675750316, -0.48727082018146267, -0.512412447033033, 0.4872720954445998],
  Chest: [-0.5141968553156678, -0.48538743203817, -0.514196825880104, 0.48538877104615363],
  Head: [-0.5353201308397902, -0.46198665245209475, -0.5353200387026514, 0.46198825378700814],
  LeftUpLeg: [0.6483625907864881, 0.6033883788647009, -0.32476031397549304, 0.33178178609773146],
  LeftLeg: [0.6960978726702889, 0.5706770526906133, -0.35260215593058675, 0.2558264506053965],
  LeftFoot: [0.25771226145417947, 0.7247567074670973, -0.19585417574089437, 0.6082378211871404],
  LeftToes: [0.48000193305957783, 0.5165116363952874, 0.5460844760263143, -0.452333526029629],
  RightUpLeg: [-0.28976831522201285, -0.2988201139492623, 0.6647298452893464, -0.6203830234414444],
  RightLeg: [0.34788537393705304, 0.24922902181389855, -0.697860865098729, 0.574326452681763],
  RightFoot: [-0.20429695424795818, -0.6319299735359007, 0.2510710196147335, -0.7041950057629929],
  RightToes: [0.5483903971537448, 0.454820417659645, 0.47736583135787114, -0.5143230726318551],
  LeftShoulder: [0.016831607817859515, -0.03218398544668466, 0.6901036520095607, -0.7227986147898323],
  LeftArm: [0.5781465281184515, 0.29537954826969126, -0.31501324553605164, 0.6922890795219993],
  LeftForeArm: [0.5541285825335224, 0.391628972629297, -0.19340922773751026, 0.7086332848820258],
  LeftHand: [-0.5240246271132812, -0.3496535479790169, -0.7544746722599172, 0.18414275843150293],
  RightShoulder: [-0.12708349615533612, -0.18183045951434862, -0.6785078948120093, 0.7002960128941993],
  RightArm: [0.6394883944407721, 0.6846600197651815, -0.15665178822600984, -0.31265870842869203],
  RightForeArm: [-0.5416035762017654, -0.7647493348216852, 0.22611810964905485, 0.2658846020814041],
  RightHand: [-0.5828436949456656, -0.3632971844742968, 0.7100181890223278, -0.15550740906010416],
});

export function rocketboxBodyImage(model) {
  let image = null;
  model.traverse((object) => {
    if (image || !object.isMesh) return;
    for (const material of Array.isArray(object.material) ? object.material : [object.material]) {
      if (material?.name === 'm002_body' && material.map?.image) { image = material.map.image; break; }
    }
  });
  if (!image) throw new Error('Rocketbox body atlas is missing');
  return image;
}

const clamp01 = (value, min, max) => Math.max(min, Math.min(max, value));
const rgb = (hex) => [1, 3, 5].map((offset) => parseInt(hex.slice(offset, offset + 2), 16));
const rocketboxMaskCache = new WeakMap();

// Semantic UV islands reviewed against Male_Adult_01's authored atlas. These
// are connectivity islands, not bind-space rectangles: mesh_0 is the shirt and
// shorts surface, while mesh_0_6 contains the shorts' stitched panels. The
// signatures make an changed asset fail closed instead of silently painting
// skin or shoes. UV bounds are only identity checks; triangle membership comes
// from shared-UV connectivity below.
const ROCKETBOX_KIT_ISLANDS = Object.freeze({
  mesh_0: [
    { id: 'shirt-torso', kind: 'shirt', triangles: 473, uv: [[0.35647, 0.64276], [0.15083, 0.94385]] },
    { id: 'shorts-right', kind: 'shorts', triangles: 164, uv: [[0.73023, 0.99329], [0.75234, 0.97403]] },
    { id: 'shorts-left', kind: 'shorts', triangles: 159, uv: [[0.00772, 0.27079], [0.75234, 0.97403]] },
    { id: 'shirt-sleeve-left', kind: 'shirt', triangles: 80, uv: [[0.00896, 0.27666], [0.39534, 0.55819]] },
    { id: 'shirt-sleeve-right', kind: 'shirt', triangles: 80, uv: [[0.72278, 0.99048], [0.39482, 0.55683]] },
    { id: 'shirt-collar', kind: 'shirt', triangles: 38, uv: [[0.35911, 0.65070], [0.11284, 0.13945]] },
    { id: 'shirt-hem-left', kind: 'shirt', triangles: 19, uv: [[0.35969, 0.38168], [0.45025, 0.65366]] },
    { id: 'shirt-hem-right', kind: 'shirt', triangles: 16, uv: [[0.62083, 0.63833], [0.45173, 0.65334]] },
  ],
  mesh_0_2: [
    { id: 'shirt-collar-detail', kind: 'shirt', triangles: 1, uv: [[0.62903, 0.64384], [0.11668, 0.13234]] },
  ],
  mesh_0_6: [
    { id: 'shorts-panel-0', kind: 'shorts', triangles: 34, uv: [[0.00772, 0.17847], [0.77079, 0.90876]] },
    { id: 'shorts-panel-1', kind: 'shorts', triangles: 12, uv: [[0.89474, 0.99329], [0.85343, 0.90437]] },
    { id: 'shorts-panel-2', kind: 'shorts', triangles: 11, uv: [[0.82369, 0.96544], [0.78727, 0.90397]] },
    { id: 'shorts-panel-3', kind: 'shorts', triangles: 5, uv: [[0.89251, 0.99329], [0.77079, 0.79472]] },
    { id: 'shorts-panel-4', kind: 'shorts', triangles: 3, uv: [[0.73023, 0.79370], [0.84979, 0.86484]] },
    { id: 'shorts-panel-5', kind: 'shorts', triangles: 3, uv: [[0.20732, 0.27079], [0.84979, 0.86631]] },
    { id: 'shorts-panel-6', kind: 'shorts', triangles: 2, uv: [[0.23263, 0.27079], [0.78994, 0.82092]] },
    { id: 'shorts-panel-7', kind: 'shorts', triangles: 2, uv: [[0.73023, 0.76839], [0.77121, 0.79082]] },
  ],
  mesh_0_8: [
    { id: 'shorts-detail-0', kind: 'shorts', triangles: 3, uv: [[0.20597, 0.23874], [0.79159, 0.85365]] },
    { id: 'shirt-hem-detail', kind: 'shirt', triangles: 3, uv: [[0.36233, 0.41433], [0.17221, 0.21257]] },
    { id: 'shorts-detail-2', kind: 'shorts', triangles: 2, uv: [[0.10545, 0.17847], [0.80755, 0.90876]] },
    { id: 'shirt-detail-3', kind: 'shirt', triangles: 2, uv: [[0.42083, 0.45797], [0.47603, 0.51599]] },
    { id: 'shirt-detail-4', kind: 'shirt', triangles: 2, uv: [[0.49264, 0.50278], [0.47404, 0.48356]] },
    { id: 'shirt-detail-5', kind: 'shirt', triangles: 2, uv: [[0.47881, 0.50123], [0.49364, 0.50856]] },
    { id: 'shirt-collar-detail-6', kind: 'shirt', triangles: 2, uv: [[0.35911, 0.38180], [0.12631, 0.13603]] },
    { id: 'shorts-detail-7', kind: 'shorts', triangles: 1, uv: [[0.25085, 0.27079], [0.80604, 0.85343]] },
    { id: 'shorts-detail-8', kind: 'shorts', triangles: 1, uv: [[0.85507, 0.89556], [0.80755, 0.84925]] },
    { id: 'shirt-detail-9', kind: 'shirt', triangles: 1, uv: [[0.50628, 0.51330], [0.48934, 0.49414]] },
  ],
});
const ROCKETBOX_KIT_MESHES = new Set(Object.keys(ROCKETBOX_KIT_ISLANDS));
const UV_IDENTITY_TOLERANCE = 0.0002;

function uvIslands(mesh) {
  const geometry = mesh.geometry, uv = geometry?.attributes?.uv, index = geometry?.index;
  const vertexCount = geometry?.attributes?.position?.count || 0;
  if (!uv || !vertexCount) return [];
  const parents = new Int32Array(vertexCount);
  for (let i = 0; i < vertexCount; i += 1) parents[i] = i;
  const find = (value) => {
    let root = value;
    while (parents[root] !== root) root = parents[root];
    while (parents[value] !== value) { const next = parents[value]; parents[value] = root; value = next; }
    return root;
  };
  const union = (a, b) => { const ra = find(a), rb = find(b); if (ra !== rb) parents[rb] = ra; };
  const count = index ? index.count : vertexCount;
  const triangles = [];
  const uvOwners = new Map();
  for (let offset = 0; offset < count; offset += 3) {
    const ids = [index ? index.getX(offset) : offset, index ? index.getX(offset + 1) : offset + 1, index ? index.getX(offset + 2) : offset + 2];
    const triangle = { ids, offset: offset / 3 };
    triangles.push(triangle);
    union(ids[0], ids[1]); union(ids[1], ids[2]);
    for (const id of ids) {
      // Five decimal places matches the authored Float32 UV seams while
      // keeping distinct islands separate.
      const key = `${Math.round(uv.getX(id) * 100000)},${Math.round(uv.getY(id) * 100000)}`;
      if (uvOwners.has(key)) union(id, uvOwners.get(key)); else uvOwners.set(key, id);
    }
  }
  const groups = new Map();
  for (const triangle of triangles) {
    const root = find(triangle.ids[0]);
    if (!groups.has(root)) groups.set(root, []);
    groups.get(root).push(triangle);
  }
  return [...groups.values()].map((items) => {
    const bounds = [[Infinity, -Infinity], [Infinity, -Infinity]];
    for (const triangle of items) for (const id of triangle.ids) {
      const values = [uv.getX(id), uv.getY(id)];
      for (let axis = 0; axis < 2; axis += 1) {
        bounds[axis][0] = Math.min(bounds[axis][0], values[axis]);
        bounds[axis][1] = Math.max(bounds[axis][1], values[axis]);
      }
    }
    return { triangles: items, count: items.length, first: items[0].offset, uv: bounds };
  }).sort((a, b) => b.count - a.count || a.first - b.first);
}

function matchIsland(component, signatures, used) {
  let best = null, bestError = Infinity;
  for (const signature of signatures) {
    if (used.has(signature.id) || signature.triangles !== component.count) continue;
    const error = Math.max(...signature.uv.flatMap((axis, a) => axis.map((value, b) => Math.abs(value - component.uv[a][b]))));
    if (error < bestError) { best = signature; bestError = error; }
  }
  if (!best || bestError > UV_IDENTITY_TOLERANCE) {
    throw new Error(`Unrecognized Rocketbox UV island on ${meshNameForError(component)}: ${component.count} triangles, UV ${JSON.stringify(component.uv)}`);
  }
  used.add(best.id);
  return best;
}
function meshNameForError() { return 'rocketboxHybrid.glb'; }

// Rasterize only complete, identified UV islands. No world/bind-position or
// skin-color test participates in selection, so skin and shoes cannot be
// captured by an overlapping atlas rectangle.
function rocketboxKitMask(model, image) {
  if (rocketboxMaskCache.has(model)) return rocketboxMaskCache.get(model);
  const width = image.width || 1024, height = image.height || 1024;
  const shirtCanvas = document.createElement('canvas'), shortsCanvas = document.createElement('canvas');
  for (const canvas of [shirtCanvas, shortsCanvas]) { canvas.width = width; canvas.height = height; }
  const shirtContext = shirtCanvas.getContext('2d', { willReadFrequently: true });
  const shortsContext = shortsCanvas.getContext('2d', { willReadFrequently: true });
  shirtContext.fillStyle = '#fff'; shortsContext.fillStyle = '#fff';
  const counts = { shirt: 0, shorts: 0, islands: 0 };
  const diagnostics = [];
  model.traverse((mesh) => {
    if (!mesh.isMesh || !ROCKETBOX_KIT_MESHES.has(mesh.name)) return;
    const signatures = ROCKETBOX_KIT_ISLANDS[mesh.name], used = new Set();
    const components = uvIslands(mesh);
    if (components.length !== signatures.length) throw new Error(`Rocketbox UV island count changed on ${mesh.name}: ${components.length} instead of ${signatures.length}`);
    for (const component of components) {
      let signature;
      try { signature = matchIsland(component, signatures, used); }
      catch (error) { throw new Error(`${mesh.name}: ${error.message}`); }
      const context = signature.kind === 'shirt' ? shirtContext : shortsContext;
      counts[signature.kind] += component.count; counts.islands += 1;
      diagnostics.push({ mesh: mesh.name, island: signature.id, kind: signature.kind, triangles: component.count });
      const uv = mesh.geometry.attributes.uv;
      for (const triangle of component.triangles) {
        context.beginPath();
        triangle.ids.forEach((id, corner) => {
          const x = uv.getX(id) * width, y = uv.getY(id) * height;
          if (corner === 0) context.moveTo(x, y); else context.lineTo(x, y);
        });
        context.closePath(); context.fill();
      }
    }
  });
  const alpha = (context) => {
    const data = context.getImageData(0, 0, width, height).data;
    const result = new Uint8Array(width * height);
    for (let index = 0; index < result.length; index += 1) result[index] = data[index * 4 + 3];
    return result;
  };
  const mask = { shirt: alpha(shirtContext), shorts: alpha(shortsContext), width, height, counts, diagnostics };
  rocketboxMaskCache.set(model, mask);
  return mask;
}

/** Recolors masked shirt/short texels; face, hair, skin, collar and shoes stay untouched. */
export function createRocketboxKitTexture(image, team, role = 'OUT', number = 0, model = null) {
  if (!model) throw new Error('Rocketbox kit texture requires its source model for UV masking');
  const primary = role === 'GK' ? '#f4c542' : (team === 0 ? '#00a651' : '#d71920');
  const secondary = role === 'GK' ? '#20262b' : (team === 0 ? '#123d2c' : '#f1eee5');
  const mask = rocketboxKitMask(model, image);
  const canvas = document.createElement('canvas');
  canvas.width = mask.width; canvas.height = mask.height;
  const context = canvas.getContext('2d', { willReadFrequently: true });
  context.drawImage(image, 0, 0, canvas.width, canvas.height);
  const frame = context.getImageData(0, 0, canvas.width, canvas.height), data = frame.data;
  const main = rgb(primary), second = rgb(secondary);
  for (let pixel = 0; pixel < mask.width * mask.height; pixel += 1) {
    const shirtAlpha = mask.shirt[pixel], shortsAlpha = mask.shorts[pixel];
    if (!shirtAlpha && !shortsAlpha) continue;
    const index = pixel * 4;
    const r = data[index], g = data[index + 1], b = data[index + 2];
    if (data[index + 3] === 0 || Math.max(r, g, b) < 18) continue;
    const shirt = shirtAlpha >= shortsAlpha;
    const luminance = (0.2126 * r + 0.7152 * g + 0.0722 * b) / 255;
    const shade = clamp01(luminance / (shirt ? 0.78 : 0.55), 0.16, 1.18);
    const color = shirt ? main : second;
    data[index] = Math.min(255, color[0] * shade);
    data[index + 1] = Math.min(255, color[1] * shade);
    data[index + 2] = Math.min(255, color[2] * shade);
  }
  context.putImageData(frame, 0, 0);
  // Numbers stay on the existing player label. Painting them at guessed atlas
  // coordinates produced mirrored/misplaced glyphs on this authored UV layout.
  const texture = new THREE.CanvasTexture(canvas);
  texture.name = `rocketbox-kit-${team}-${role}-${number}`;
  texture.flipY = false; texture.colorSpace = THREE.SRGBColorSpace;
  texture.magFilter = THREE.LinearFilter; texture.minFilter = THREE.LinearMipmapLinearFilter;
  texture.anisotropy = 16; texture.needsUpdate = true;
  return texture;
}

export function createRocketboxPlayerMaterial(source, kitTexture, meshName = '') {
  const material = source.clone();
  // Only the identified cloth primitives receive the recolored atlas. The
  // body/skin/shoe primitive (mesh_0_4), head, hair and small detail primitives
  // retain their authored maps.
  if (source.name === 'm002_body' && ROCKETBOX_KIT_MESHES.has(meshName)) {
    material.map = kitTexture;
    material.needsUpdate = true;
  }
  return material;
}
