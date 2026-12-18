import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { readFile, readdir, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const assets = path.join(root, 'homti', 'assets');
const manifest = path.join(root, 'homti', 'ASSET_SHA256SUMS.txt');
const write = process.argv.includes('--write');
const mirrors = process.argv.includes('--mirrors');

async function filesBelow(directory, base = directory) {
  const output = [];
  for (const entry of await readdir(directory, { withFileTypes: true })) {
    const file = path.join(directory, entry.name);
    if (entry.isDirectory()) output.push(...await filesBelow(file, base));
    else output.push(path.relative(base, file).replaceAll(path.sep, '/'));
  }
  return output.sort();
}

function sha256(data) {
  return createHash('sha256').update(data).digest('hex');
}

function gitBlobSha(data) {
  return createHash('sha1').update(`blob ${data.length}\0`).update(data).digest('hex');
}

function mirrorPath(relative) {
  if (relative.startsWith('models/props/')) return `3d/${relative.slice('models/props/'.length)}`;
  if (relative === 'models/characters/characterMedium.fbx') return 'public/world-assets/kenney/Model/characterMedium.fbx';
  if (relative.startsWith('animations/kenney/')) return `public/world-assets/kenney/Animations/${path.posix.basename(relative)}`;
  if (relative.startsWith('textures/characters/')) return `public/world-assets/kenney/Skins/${path.posix.basename(relative)}`;
  if (relative === 'docs/Kenney-Animated-Characters-License.txt') return 'public/world-assets/kenney/License.txt';
  if (relative === 'docs/Kenney-Animated-Characters-Preview.png') return 'public/world-assets/kenney/Preview.png';
  return null;
}

function mirrorTree(repository) {
  const raw = execFileSync('gh', ['api', `repos/${repository}/git/trees/main?recursive=1`], {
    encoding: 'utf8', maxBuffer: 64 * 1024 * 1024,
  });
  return JSON.parse(raw).tree.filter((entry) => entry.type === 'blob');
}

const files = await filesBelow(assets);
const rows = [];
for (const relative of files) {
  const data = await readFile(path.join(assets, relative));
  rows.push({ relative, data, sha256: sha256(data) });
}
const expected = `${rows.map((row) => `${row.sha256}  ${row.relative}`).join('\n')}\n`;
if (write) await writeFile(manifest, expected);
else {
  const actual = await readFile(manifest, 'utf8');
  if (actual !== expected) throw new Error('Asset SHA-256 manifest is stale; run npm run homti:verify-assets -- --write after an intentional asset change.');
}

let mirrorResult = 'not requested (local SHA-256 manifest verified)';
if (mirrors) {
  const trees = [...mirrorTree('Harik35/Harik35.github.io'), ...mirrorTree('shorepine/kenney')];
  const byPath = new Map(trees.map((entry) => [entry.path, entry]));
  const problems = [];
  for (const row of rows) {
    const remote = mirrorPath(row.relative);
    const entry = remote ? byPath.get(remote) : null;
    if (!entry) problems.push(`${row.relative}: missing ${remote}`);
    else if (entry.size !== row.data.length || entry.sha !== gitBlobSha(row.data)) problems.push(`${row.relative}: differs from ${remote}`);
  }
  if (problems.length) throw new Error(`Mirror verification failed:\n${problems.join('\n')}`);
  mirrorResult = `${rows.length}/${rows.length} files match Harik35/Harik35.github.io and shorepine/kenney Git blobs`;
}
console.log(`HOMTI assets: ${rows.length} files; SHA-256 manifest ${write ? 'written' : 'verified'}.`);
console.log(`Mirror check: ${mirrorResult}.`);
