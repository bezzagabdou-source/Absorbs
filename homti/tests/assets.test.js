import test from 'node:test';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { readFile, readdir, stat } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const assets = path.join(root, 'assets');

async function filesBelow(directory) {
  const output = [];
  for (const entry of await readdir(directory, { withFileTypes: true })) {
    const file = path.join(directory, entry.name);
    if (entry.isDirectory()) output.push(...await filesBelow(file));
    else output.push(file);
  }
  return output;
}

test('original Kenney CC0 license and third-party licenses are bundled', async () => {
  const kenney = await readFile(path.join(root, 'LICENSES', 'Kenney-Animated-Characters-CC0.txt'), 'utf8');
  assert.match(kenney, /Creative Commons Zero, CC0/i);
  assert.match(kenney, /commercial purposes/i);
  assert.match(await readFile(path.join(root, 'LICENSES', 'Three-MIT.txt'), 'utf8'), /MIT License/i);
  assert.match(await readFile(path.join(root, 'LICENSES', 'Cairo-OFL.txt'), 'utf8'), /SIL OPEN FONT LICENSE/i);
  assert.match(await readFile(path.join(root, 'LICENSES', 'Rocketbox-MIT.txt'), 'utf8'), /MIT License/i);
  assert.match(await readFile(path.join(root, 'LICENSES', 'Quaternius-CC0.txt'), 'utf8'), /CC0 1\.0 Universal/i);
});

test('asset provenance manifest and runtime/tool licence notices are bundled', async () => {
  const manifest = await readFile(path.join(root, 'ASSET_SHA256SUMS.txt'), 'utf8');
  const entries = manifest.trim().split(String.fromCharCode(10));
  assert.equal(entries.length, 63);
  assert.equal(new Set(entries.map((entry) => entry.slice(66))).size, entries.length);
  assert.ok(manifest.includes('models/characters/characterMedium.fbx'));
  assert.ok(manifest.includes('models/characters/rocketboxHybrid.glb'));
  assert.ok(manifest.includes('models/characters/rocketboxJumpExperimental.glb'));
  assert.match(manifest, /ea48c597851c4d8efd1c029ad9e1697365b019fcb8636ca629c3e6ba03e9cc9f {2}models\/props\/football\/soccer-ball\.glb/);
  const environment = await readFile(path.join(root, 'LICENSES', 'Kenney-Environment-CC0.txt'), 'utf8');
  assert.match(environment, /Retro Urban Kit/);
  assert.match(environment, /CC0 1.0/);
  for (const notice of ['esbuild-MIT.txt', 'Playwright-Apache-2.0.txt', 'Chromium-MIT.txt']) {
    assert.ok((await readFile(path.join(root, 'LICENSES', notice), 'utf8')).length > 500);
  }
  assert.ok((await readFile(path.join(root, 'ASSETS_REPORT.md'), 'utf8')).includes('58/58 mirrored files matched'));
  assert.match(await readFile(path.join(root, 'LICENSES', 'Zoto-Viz-MIT.txt'), 'utf8'), /MIT License/i);
  assert.match(await readFile(path.join(root, 'LICENSES', 'Poly-Haven-Leather-White-CC0.txt'), 'utf8'), /CC0/i);
  assert.match(await readFile(path.join(root, 'LICENSES', 'Meshopt-MIT.txt'), 'utf8'), /MIT License/i);
});

test('the licensed football is the reviewed Meshopt GLB with embedded PBR textures', async () => {
  const model = await readFile(path.join(assets, 'models', 'props', 'football', 'soccer-ball.glb'));
  assert.equal(model.length, 76124);
  assert.equal(model.subarray(0, 4).toString(), 'glTF');
  const jsonLength = model.readUInt32LE(12);
  const document = JSON.parse(model.subarray(20, 20 + jsonLength).toString());
  assert.ok(document.extensionsRequired.includes('EXT_meshopt_compression'));
  assert.equal(document.meshes.flatMap((mesh) => mesh.primitives).length, 2,
    'one authored mesh has two material primitives; GLTFLoader splits them into two runtime meshes');
  assert.ok(document.materials.length >= 2);
  assert.ok(document.images.length >= 2);
  assert.ok(document.images.every((image) => Number.isInteger(image.bufferView) && !image.uri));
  const provenance = await readFile(path.join(assets, 'docs', 'Football-Source.txt'), 'utf8');
  assert.match(provenance, /cca3418db74edfde04de99a808eaf5dd1b52443d/);
  assert.match(provenance, /9b56a69692cade168810a9fcd0d957d4f5212d48/);
});

test('real FBX character and animations are present with actual humanoid bone names', async () => {
  const model = await readFile(path.join(assets, 'models', 'characters', 'characterMedium.fbx'));
  assert.ok(model.length > 100000 && model.length < 2000000);
  assert.equal(model.subarray(0, 18).toString(), 'Kaydara FBX Binary');
  for (const bone of ['Hips', 'Spine', 'Head', 'LeftArm', 'RightArm', 'LeftUpLeg', 'RightUpLeg', 'LeftFoot', 'RightFoot']) {
    assert.ok(model.includes(Buffer.from(bone)), `Missing bone ${bone}`);
  }
  for (const name of ['idle', 'run', 'jump']) {
    const animation = await readFile(path.join(assets, 'animations', 'kenney', `${name}.fbx`));
    assert.ok(animation.length > 100000);
    assert.ok(animation.includes(Buffer.from('Hips')));
  }
});

test('Rocketbox base bytes are unchanged and the experimental Jump is an isolated animation-only GLB', async () => {
  const base = await readFile(path.join(assets, 'models', 'characters', 'rocketboxHybrid.glb'));
  const jump = await readFile(path.join(assets, 'models', 'characters', 'rocketboxJumpExperimental.glb'));
  const sha256 = (data) => createHash('sha256').update(data).digest('hex');
  assert.equal(sha256(base), '4a7f200fbf965feab6900aec2f2e1e7670b8c2abdd06c2aef80ce39020cd56fc');
  assert.equal(sha256(jump), 'a81dc0677e1d4f54f96b1f92736599a8eaa90df8398cc2263fcf387c2b8fd161');
  const parse = (data) => JSON.parse(data.subarray(20, 20 + data.readUInt32LE(12)).toString());
  const baseDocument = parse(base), jumpDocument = parse(jump);
  assert.deepEqual(baseDocument.animations.map((animation) => [animation.name, animation.channels.length]),
    [['Idle', 246], ['Walk', 246], ['Run', 246], ['Jump', 23]]);
  assert.equal(jumpDocument.meshes?.length || 0, 0);
  assert.equal(jumpDocument.images?.length || 0, 0);
  assert.equal(jumpDocument.animations.length, 1);
  assert.equal(jumpDocument.animations[0].name, 'Jump');
  assert.equal(jumpDocument.animations[0].channels.length, 249);
  assert.equal(jumpDocument.asset.extras.homti.enabledByDefault, false);
  assert.equal(jumpDocument.asset.extras.homti.runtimeFlag, '?jump=1');
  const baseNodes = new Set(baseDocument.nodes.map((node) => node.name).filter(Boolean));
  for (const channel of jumpDocument.animations[0].channels) {
    assert.ok(baseNodes.has(jumpDocument.nodes[channel.target.node].name), 'every Jump track binds to a base-character node');
  }
  const durationAccessor = jumpDocument.accessors[jumpDocument.animations[0].samplers[0].input];
  assert.ok(Math.abs(durationAccessor.max[0] - 3.950000047683716) < 1e-9);
  const provenance = await readFile(path.join(assets, 'docs', 'Rocketbox-Jump-Experimental.txt'), 'utf8');
  assert.match(provenance, /e24c23cf2a1323488a3faa226ea7ea21f644b73e/);
  assert.match(provenance, /-0\.0021772802654684816/);
  assert.match(provenance, /35\.90454985417801/);
});

test('every GLB is valid glTF 2 and every external image URI resolves locally', async () => {
  const models = [
    ...(await filesBelow(path.join(assets, 'models', 'props'))),
    ...(await filesBelow(path.join(assets, 'models', 'characters'))),
  ].filter((file) => file.endsWith('.glb'));
  assert.ok(models.length >= 15);
  for (const model of models) {
    const data = await readFile(model);
    assert.equal(data.subarray(0, 4).toString(), 'glTF', model);
    assert.equal(data.readUInt32LE(4), 2, model);
    const jsonLength = data.readUInt32LE(12);
    const document = JSON.parse(data.subarray(20, 20 + jsonLength).toString());
    for (const image of document.images || []) {
      if (!image.uri) continue;
      assert.ok(!/^https?:/.test(image.uri), `Remote dependency in ${model}: ${image.uri}`);
      const texture = path.resolve(path.dirname(model), image.uri);
      assert.ok(texture.startsWith(assets), `Texture escapes assets: ${image.uri}`);
      assert.ok((await stat(texture)).size > 0, `Missing texture ${texture}`);
    }
  }
});

test('asset pack stays within the mobile prototype budget', async () => {
  const files = await filesBelow(assets);
  let total = 0;
  for (const file of files) {
    const info = await stat(file);
    total += info.size;
    assert.ok(info.size < 2_000_000, `Unexpectedly large asset: ${file}`);
  }
  assert.ok(total < 5_000_000, `Asset total too large: ${total}`);
});

test('no executable or unknown binary payloads were downloaded', async () => {
  const files = await filesBelow(assets);
  const allowed = new Set(['.fbx', '.glb', '.png', '.txt', '.md']);
  for (const file of files) assert.ok(allowed.has(path.extname(file)), `Unexpected asset type: ${file}`);
});
