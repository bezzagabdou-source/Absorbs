import * as esbuild from 'esbuild';
import sharp from 'sharp';
import { createHash } from 'node:crypto';
import { cp, mkdir, readFile, readdir, rm, stat, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const source = path.join(root, 'homti');
const web = path.join(root, 'public', 'homti');
const android = path.join(source, 'app', 'src', 'main', 'assets', 'www');

async function exists(file) {
  try { await stat(file); return true; } catch { return false; }
}

async function copyAssets(destination) {
  const from = path.join(source, 'assets');
  const to = path.join(destination, 'assets');
  await cp(from, to, {
    recursive: true,
    filter: (file) => {
      const relative = path.relative(from, file).replaceAll(path.sep, '/');
      if (relative.startsWith('textures/characters/') && !relative.endsWith('skaterMaleA.png')) return false;
      if (relative.endsWith('Preview.png')) return false;
      return true;
    },
  });
  if (await exists(path.join(source, 'LICENSES'))) await cp(path.join(source, 'LICENSES'), path.join(to, 'licenses'), { recursive: true });
  for (const document of ['CREDITS.md', 'ASSETS_REPORT.md', 'ASSET_SHA256SUMS.txt', 'README.md', 'TUNING.md']) {
    const file = path.join(source, document);
    if (await exists(file)) await cp(file, path.join(to, document));
  }
}

async function copyImages(destination) {
  const from = path.join(source, 'static', 'images');
  if (await exists(from)) await cp(from, path.join(destination, 'images'), { recursive: true });
}

async function copyFonts(destination) {
  const output = path.join(destination, 'fonts');
  await mkdir(output, { recursive: true });
  for (const weight of [400, 600, 700, 800]) {
    for (const subset of ['arabic', 'latin']) {
      const suffix = subset === 'arabic' ? '' : 'latin-';
      const input = path.join(root, 'node_modules', '@fontsource', 'cairo', 'files', `cairo-${subset}-${weight}-normal.woff2`);
      await cp(input, path.join(output, `cairo-${suffix}${weight}.woff2`));
    }
  }
  await cp(path.join(root, 'node_modules', '@fontsource', 'cairo', 'LICENSE'), path.join(output, 'OFL.txt'));
}

async function generateIcons() {
  const svg = await readFile(path.join(source, 'static', 'icon.svg'));
  const output = path.join(web, 'icons');
  await mkdir(output, { recursive: true });
  const icons = [
    ['icon-192.png', 192, svg], ['icon-512.png', 512, svg],
    ['maskable-512.png', 512, Buffer.from(svg.toString().replace('rx="112"', 'rx="0"'))],
    ['apple-touch-icon.png', 180, svg], ['favicon-32.png', 32, svg],
  ];
  for (const [name, size, input] of icons) await sharp(input).resize(size, size).png({ compressionLevel: 9 }).toFile(path.join(output, name));

  const densities = { 'mdpi': 48, 'hdpi': 72, 'xhdpi': 96, 'xxhdpi': 144, 'xxxhdpi': 192 };
  const foreground = await readFile(path.join(source, 'static', 'adaptive-foreground.svg'));
  const foregroundSizes = { 'mdpi': 108, 'hdpi': 162, 'xhdpi': 216, 'xxhdpi': 324, 'xxxhdpi': 432 };
  for (const [density, size] of Object.entries(densities)) {
    const directory = path.join(source, 'app', 'src', 'main', 'res', `mipmap-${density}`);
    await mkdir(directory, { recursive: true });
    const png = await sharp(svg).resize(size, size).png().toBuffer();
    await writeFile(path.join(directory, 'ic_launcher.png'), png);
    await writeFile(path.join(directory, 'ic_launcher_round.png'), png);
    const foregroundPng = await sharp(foreground).resize(foregroundSizes[density], foregroundSizes[density]).png().toBuffer();
    await writeFile(path.join(directory, 'ic_launcher_foreground.png'), foregroundPng);
  }

  const res = path.join(source, 'app', 'src', 'main', 'res');
  const adaptiveDirectory = path.join(res, 'mipmap-anydpi-v26');
  const drawableDirectory = path.join(res, 'drawable');
  await mkdir(adaptiveDirectory, { recursive: true });
  await mkdir(drawableDirectory, { recursive: true });
  const adaptive = `<?xml version="1.0" encoding="utf-8"?>\n<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">\n    <background android:drawable="@drawable/ic_launcher_background" />\n    <foreground android:drawable="@mipmap/ic_launcher_foreground" />\n</adaptive-icon>\n`;
  await writeFile(path.join(adaptiveDirectory, 'ic_launcher.xml'), adaptive);
  await writeFile(path.join(adaptiveDirectory, 'ic_launcher_round.xml'), adaptive);
  await writeFile(path.join(drawableDirectory, 'ic_launcher_background.xml'), `<?xml version="1.0" encoding="utf-8"?>\n<shape xmlns:android="http://schemas.android.com/apk/res/android" android:shape="rectangle">\n    <gradient android:angle="135" android:startColor="#123F2C" android:centerColor="#071C15" android:endColor="#020906" android:type="linear" />\n</shape>\n`);
}

async function filesBelow(directory, base = directory) {
  const result = [];
  for (const entry of await readdir(directory, { withFileTypes: true })) {
    const file = path.join(directory, entry.name);
    if (entry.isDirectory()) result.push(...await filesBelow(file, base));
    else result.push(path.relative(base, file).replaceAll(path.sep, '/'));
  }
  return result.sort();
}

async function generateOfflineBundle() {
  const jumpBundlePath = 'assets/models/characters/rocketboxJumpExperimental.glb';
  const jumpPath = path.join(web, jumpBundlePath);
  const jumpData = await exists(jumpPath) ? await readFile(jumpPath) : null;
  const info = {
    name: 'HOMTI Street Football', version: '0.3.0', fixedHz: 120,
    engine: 'Three.js r187 + original fixed-step game modules',
    controlModel: 'manual-only · direct squad selection · fixed-order cycling · no follow-pass switching',
    directionModel: 'screen-relative-v1',
    pitch: { width: 50, length: 80, units: 'm' },
    football: {
      asset: 'football/soccer-ball.glb',
      sha256: 'ea48c597851c4d8efd1c029ad9e1697365b019fcb8636ca629c3e6ba03e9cc9f',
      physicsDiameter: 0.22,
      visualScale: 1.18,
    },
    characterLicense: 'Microsoft Rocketbox MIT (default) · Kenney Animated Characters CC0 (fallback) · Quaternius CC0 (experimental Jump)',
    characterProfile: { default: 'rocketbox', fallbackFlag: '?character=kenney' },
    experimentalJump: jumpData ? {
      enabledByDefault: false, flag: '?jump=1', asset: 'models/characters/rocketboxJumpExperimental.glb',
      bytes: jumpData.length, sha256: createHash('sha256').update(jumpData).digest('hex'), precached: false,
      status: 'experimental visual-only overlay; known contact/acceleration limitations',
    } : null,
    offline: true,
  };
  const nativeInfoPath = path.join(source, 'native', 'build-info.json');
  if (await exists(nativeInfoPath)) {
    const native = JSON.parse(await readFile(nativeInfoPath, 'utf8'));
    info.physics = {
      backend: 'C++17 / WebAssembly', version: 20261218, bytes: native.bytes,
      sha256: native.wasmSha256, sourceSha256: native.sourceSha256,
    };
  }
  const files = (await filesBelow(web)).filter((file) => !['sw.js', 'build-info.json'].includes(file));
  const precacheFiles = files.filter((file) => file !== jumpBundlePath);
  let bytes = 0;
  let precacheBytes = 0;
  const hash = createHash('sha256');
  for (const file of files) {
    const content = await readFile(path.join(web, file));
    bytes += content.length;
    if (file !== jumpBundlePath) precacheBytes += content.length;
    hash.update(file); hash.update(content);
  }
  info.files = files.length + 2;
  info.bytes = bytes;
  info.precacheFiles = precacheFiles.length + 2;
  info.precacheBytes = precacheBytes;
  await writeFile(path.join(web, 'build-info.json'), JSON.stringify(info, null, 2));
  const cache = `homti-${hash.digest('hex').slice(0, 16)}`;
  const precache = [...precacheFiles, 'build-info.json'].map((file) => `./${file}`);
  const sw = `/* HOMTI offline cache — generated by scripts/build-homti.mjs. */
const CACHE = ${JSON.stringify(cache)};
const PRECACHE = ${JSON.stringify(precache, null, 2)};
self.addEventListener('install', (event) => {
  event.waitUntil(caches.open(CACHE).then((cache) => cache.addAll(PRECACHE)).then(() => self.skipWaiting()));
});
self.addEventListener('activate', (event) => {
  event.waitUntil(caches.keys().then((keys) => Promise.all(keys.filter((key) => key.startsWith('homti-') && key !== CACHE).map((key) => caches.delete(key)))).then(() => self.clients.claim()));
});
self.addEventListener('fetch', (event) => {
  const request = event.request;
  if (request.method !== 'GET') return;
  const url = new URL(request.url);
  if (url.origin !== self.location.origin || !url.pathname.startsWith(new URL(self.registration.scope).pathname)) return;
  event.respondWith(caches.match(request, { ignoreSearch: true }).then((cached) => cached || fetch(request).then(async (response) => {
    // Finish an on-demand write before releasing the response. In particular,
    // the opt-in Jump GLB must be reloadable offline immediately after its
    // first enabled online visit; it is deliberately absent from PRECACHE.
    if (response.ok) {
      const cache = await caches.open(CACHE);
      await cache.put(request, response.clone());
    }
    return response;
  }).catch(() => request.mode === 'navigate' ? caches.match('./index.html') : Response.error())));
});
`;
  await writeFile(path.join(web, 'sw.js'), sw);
  return info;
}

await rm(web, { recursive: true, force: true });
await mkdir(web, { recursive: true });
await esbuild.build({
  entryPoints: [path.join(source, 'src', 'main.js')],
  outfile: path.join(web, 'game.js'),
  bundle: true,
  minify: true,
  format: 'iife',
  platform: 'browser',
  target: ['es2020'],
  legalComments: 'inline',
  charset: 'utf8',
  logLevel: 'info',
});
for (const file of ['index.html', 'styles.css', 'manifest.webmanifest', 'icon.svg']) {
  await cp(path.join(source, 'static', file), path.join(web, file));
}
await copyAssets(web);
await copyImages(web);
await copyFonts(web);
await generateIcons();
const info = await generateOfflineBundle();

await rm(android, { recursive: true, force: true });
await mkdir(path.dirname(android), { recursive: true });
await cp(web, android, { recursive: true });
console.log(`HOMTI built: ${info.files} files, ${(info.bytes / 1024 / 1024).toFixed(2)} MiB before service worker.`);
console.log(`Web: ${path.relative(root, web)}`);
console.log(`Android assets: ${path.relative(root, android)}`);
