#!/usr/bin/env node
/**
 * ALGER HOMTI — APK build (no Gradle required).
 *
 * Pipeline:
 *   1. npm run build            -> web assets in dist/
 *   2. generate launcher icons  -> res/mipmap/ic_launcher*.png
 *   3. aapt2 compile + link     -> resources + AndroidManifest + R.java
 *   4. d8                       -> classes.dex
 *   5. zip assembler            -> unsigned APK (assets + classes.dex)
 *   6. apksigner sign           -> installable release APK
 *   7. zipalign verification
 *
 * Requires $ANDROID_HOME (or $ANDROID_SDK_ROOT) with build-tools + platforms.
 */

import { execFileSync, spawnSync } from 'node:child_process';
import { mkdir, rm, cp, readdir, stat, writeFile, readFile } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import zlib from 'node:zlib';
import { readdirSync } from 'node:fs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const androidDir = path.join(root, 'android');
const distWeb = path.join(root, 'dist');
const outApk = path.join(root, 'build', 'ALGER-HOMTI.apk');
const work = path.join(root, 'build', 'apk-work');

const SDK = process.env.ANDROID_HOME || process.env.ANDROID_SDK_ROOT;
if (!SDK) {
  console.error('ANDROID_HOME / ANDROID_SDK_ROOT is not set');
  process.exit(2);
}
const BT = process.env.BUILD_TOOLS_VERSION || pickBuildTools();
const PLATFORM = process.env.ANDROID_PLATFORM || pickPlatform();
const buildTools = path.join(SDK, 'build-tools', BT);
const androidJar = path.join(SDK, 'platforms', PLATFORM, 'android.jar');

const MIN_BT = 34;
function pickBuildTools() {
  const dir = path.join(SDK, 'build-tools');
  const v = readdirSafe(dir)
    .filter((d) => parseInt(d, 10) >= MIN_BT)
    .sort((a, b) => cmpVer(a, b)); // lowest supported, newest minor
  return v[0] || readdirSafe(dir).sort((a, b) => cmpVer(b, a))[0];
}
function pickPlatform() {
  const dir = path.join(SDK, 'platforms');
  const v = readdirSafe(dir)
    .filter((d) => /^android-\d+$/.test(d))
    .map((d) => ({ d, n: parseInt(d.replace('android-', ''), 10) }))
    .filter((x) => x.n >= 34)
    .sort((a, b) => a.n - b.n)
    .map((x) => x.d);
  return v[0] || readdirSafe(dir)[0];
}
function readdirSafe(dir) {
  try {
    return readdirSync(dir);
  } catch {
    return [];
  }
}
function cmpVer(a, b) {
  const pa = a.split('.').map(Number);
  const pb = b.split('.').map(Number);
  for (let i = 0; i < Math.max(pa.length, pb.length); i++) {
    const d = (pa[i] || 0) - (pb[i] || 0);
    if (d) return d;
  }
  return 0;
}

function run(cmd, args, opts = {}) {
  const res = spawnSync(cmd, args, { stdio: 'inherit', ...opts });
  if (res.status !== 0) throw new Error(`${cmd} ${args.join(' ')} failed (${res.status})`);
}

async function main() {
  console.log('SDK:', SDK, '| build-tools:', BT, '| platform:', PLATFORM);
  if (!existsSync(distWeb)) throw new Error('dist/ missing — run npm run build first');
  if (!existsSync(androidJar)) throw new Error('android.jar not found at ' + androidJar);

  await rm(work, { recursive: true, force: true });
  await mkdir(work, { recursive: true });
  await mkdir(path.dirname(outApk), { recursive: true });

  /* ---------------------------------------------------- 1. Launcher icons */
  await makeIcons();

  /* ------------------------------------------------- 2. aapt2 compile/link */
  const resDir = path.join(androidDir, 'app/src/main/res');
  const genDir = path.join(work, 'gen');
  await mkdir(genDir, { recursive: true });

  // compile the whole res tree at once (per-file compiles of values/*.xml would
  // overwrite each other's values.arsc.flat)
  const resZip = path.join(work, 'res.zip');
  run(path.join(buildTools, 'aapt2'), ['compile', '--dir', resDir, '-o', resZip]);
  run(path.join(buildTools, 'aapt2'), [
    'link',
    '-o', path.join(work, 'base.apk'),
    '-I', androidJar,
    '--manifest', path.join(androidDir, 'app/src/main/AndroidManifest.xml'),
    '--java', genDir,
    '--min-sdk-version', '26',
    '--target-sdk-version', '34',
    '--version-code', '1',
    '--version-name', '1.0.0',
    '--auto-add-overlay',
    resZip,
  ]);

  /* ------------------------------------------------------ 3. dex the classes */
  const javaFiles = [];
  const walkJava = async (d) => {
    for (const e of await readdir(d, { withFileTypes: true })) {
      const p = path.join(d, e.name);
      if (e.isDirectory()) await walkJava(p);
      else if (e.name.endsWith('.java')) javaFiles.push(p);
    }
  };
  await walkJava(genDir);
  await walkJava(path.join(androidDir, 'app/src/main/java'));

  const classesDir = path.join(work, 'classes');
  await mkdir(classesDir, { recursive: true });
  const javac = process.env.JAVAC || 'javac';
  run(javac, ['--release', '11', '-classpath', androidJar, '-encoding', 'UTF-8', '-d', classesDir, ...javaFiles]);
  run(path.join(buildTools, 'd8'), [
    '--min-api', '26',
    '--lib', androidJar,
    '--output', work,
    ...(await walkClassFiles(classesDir)),
  ]);
  const dex = path.join(work, 'classes.dex');
  if (!existsSync(dex)) throw new Error('d8 produced no classes.dex');

  /* ------------------------------------------------- 4. assemble + sign */
  // base.apk from aapt2 already has resources.arsc + manifest. Add dex + assets.
  const apkPath = path.join(work, 'unsigned.apk');
  await cp(path.join(work, 'base.apk'), apkPath);
  run('zip', ['-j', apkPath, dex]);
  // assets: the whole game
  run('zip', ['-r', '-X', apkPath, 'assets'], { cwd: distWeb });

  const aligned = path.join(work, 'aligned.apk');
  run(path.join(buildTools, 'zipalign'), ['-f', '-p', '4', apkPath, aligned]);

  const keystore = path.join(androidDir, 'alger-homti.keystore');
  if (!existsSync(keystore)) {
    run('keytool', ['-genkeypair', '-keystore', keystore, '-alias', 'algerhomti', '-keyalg', 'RSA', '-keysize', '2048', '-validity', '10000', '-storepass', 'algerhomti', '-keypass', 'algerhomti', '-dname', 'CN=ALGER HOMTI, OU=Absorbs Studio, O=Absorbs, L=Algiers, C=DZ']);
  }
  run(path.join(buildTools, 'apksigner'), ['sign', '--ks', keystore, '--ks-pass', 'pass:algerhomti', '--key-pass', 'pass:algerhomti', '--ks-key-alias', 'algerhomti', '--out', outApk, aligned]);
  run(path.join(buildTools, 'apksigner'), ['verify', '--print-certs', outApk]);
  run(path.join(buildTools, 'zipalign'), ['-c', '-v', '4', outApk]);

  const s = await stat(outApk);
  console.log(`\n✅ APK ready: ${outApk} (${(s.size / 1024 / 1024).toFixed(2)} MB)`);
}

async function walkClassFiles(dir) {
  const out = [];
  for (const e of await readdir(dir, { withFileTypes: true })) {
    const p = path.join(dir, e.name);
    if (e.isDirectory()) out.push(...(await walkClassFiles(p)));
    else if (e.name.endsWith('.class')) out.push(p);
  }
  return out;
}

/* ---------------------------------------------------------------- icons --- */

/** Minimal PNG encoder (RGBA, deflate via zlib) so no image libs are needed. */
function encodePNG(width, height, rgba) {
  const raw = Buffer.alloc((width * 4 + 1) * height);
  for (let y = 0; y < height; y++) {
    raw[y * (width * 4 + 1)] = 0;
    rgba.copy(raw, y * (width * 4 + 1) + 1, y * width * 4, (y + 1) * width * 4);
  }
  const idat = zlib.deflateSync(raw, { level: 9 });
  const chunks = [];
  const sig = Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]);
  chunks.push(sig);
  const chunk = (type, data) => {
    const len = Buffer.alloc(4);
    len.writeUInt32BE(data.length);
    const t = Buffer.from(type, 'ascii');
    const body = Buffer.concat([t, data]);
    const crc = Buffer.alloc(4);
    crc.writeUInt32BE(crc32(body) >>> 0);
    return Buffer.concat([len, body, crc]);
  };
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8;
  ihdr[9] = 6;
  chunks.push(chunk('IHDR', ihdr));
  chunks.push(chunk('IDAT', idat));
  chunks.push(chunk('IEND', Buffer.alloc(0)));
  return Buffer.concat(chunks);
}

let CRC_TABLE = null;
function crc32(buf) {
  if (!CRC_TABLE) {
    CRC_TABLE = new Int32Array(256);
    for (let n = 0; n < 256; n++) {
      let c = n;
      for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
      CRC_TABLE[n] = c;
    }
  }
  let c = -1;
  for (let i = 0; i < buf.length; i++) c = CRC_TABLE[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
  return c ^ -1;
}

/**
 * Draws the ALGER HOMTI launcher icon in pure JS (no canvas in Node):
 * dark emerald gradient, the three memorial fronds, gold crescent.
 */
function drawIcon(size) {
  const buf = Buffer.alloc(size * size * 4);
  const set = (x, y, r, g, b, a = 255) => {
    if (x < 0 || y < 0 || x >= size || y >= size) return;
    const i = (y * size + x) * 4;
    const sa = a / 255;
    buf[i] = Math.round(buf[i] * (1 - sa) + r * sa);
    buf[i + 1] = Math.round(buf[i + 1] * (1 - sa) + g * sa);
    buf[i + 2] = Math.round(buf[i + 2] * (1 - sa) + b * sa);
    buf[i + 3] = Math.max(buf[i + 3], a);
  };
  const cx = size / 2;
  // radial gradient background
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const d = Math.hypot(x - cx, y - cx * 1.02) / (size * 0.72);
      const t = Math.min(1, d);
      const r = Math.round(15 * (1 - t) + 2 * t);
      const g = Math.round(59 * (1 - t) + 10 * t);
      const b = Math.round(38 * (1 - t) + 7 * t);
      set(x, y, r, g, b, 255);
    }
  }
  // emerald halo
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const d = Math.hypot(x - cx, y - cx) / (size * 0.46);
      if (d < 1) {
        const a = (1 - d) * 0.38;
        set(x, y, 0, 220, 130, Math.round(a * 255));
      }
    }
  }
  // three fronds (simple swept triangles with soft edges), pale concrete
  const baseY = size * 0.80;
  for (const lean of [-1, 0, 1]) {
    for (let i = 0; i < 400; i++) {
      const t = i / 400;
      const px = cx + lean * t * t * size * 0.26 + Math.sin(t * 3) * lean * 2;
      const py = baseY - t * size * 0.58;
      const w = (1 - t) * size * 0.045 + 1;
      for (let dx = -w; dx <= w; dx++) {
        for (let dy = -1; dy <= 1; dy++) {
          set(Math.round(px + dx), Math.round(py + dy), 226, 222, 210, 42);
        }
      }
    }
  }
  // crescent + star, gold
  const mx = cx + size * 0.31;
  const my = size * 0.19;
  const R = size * 0.075;
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const d1 = Math.hypot(x - mx, y - my);
      const d2 = Math.hypot(x - (mx + R * 0.42), y - my);
      if (d1 < R && d2 > R * 0.86) {
        const t = (y - my + R) / (2 * R);
        set(x, y, Math.round(255 - t * 56), Math.round(233 - t * 96), Math.round(168 - t * 150), 255);
      }
    }
  }
  // subtle vignette
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const d = Math.hypot(x - cx, y - cx) / (size * 0.7);
      if (d > 0.7) {
        const a = Math.min(1, (d - 0.7) / 0.5) * 0.6;
        set(x, y, 0, 4, 3, Math.round(a * 255));
      }
    }
  }
  return buf;
}

async function makeIcons() {
  const res = path.join(androidDir, 'app/src/main/res');
  const targets = [
    ['mipmap-mdpi', 48],
    ['mipmap-hdpi', 72],
    ['mipmap-xhdpi', 96],
    ['mipmap-xxhdpi', 144],
    ['mipmap-xxxhdpi', 192],
  ];
  for (const [dir, size] of targets) {
    const outDir = path.join(res, dir);
    await mkdir(outDir, { recursive: true });
    const png = encodePNG(size, size, drawIcon(size));
    await writeFile(path.join(outDir, 'ic_launcher.png'), png);
    await writeFile(path.join(outDir, 'ic_launcher_round.png'), png);
    // adaptive foreground (transparent bg, art in the middle 66%)
    const fg = drawIconTransparent(size * 2);
    await writeFile(path.join(outDir, 'ic_launcher_foreground.png'), encodePNG(size * 2, size * 2, fg));
  }
  // web icons
  const webIcons = path.join(distWeb, 'assets', 'icons');
  await mkdir(webIcons, { recursive: true });
  await writeFile(path.join(webIcons, 'icon-192.png'), encodePNG(192, 192, drawIcon(192)));
  await writeFile(path.join(webIcons, 'icon-512.png'), encodePNG(512, 512, drawIcon(512)));
  await writeFile(path.join(webIcons, 'icon-maskable-512.png'), encodePNG(512, 512, drawIcon(512)));
  await writeFile(path.join(webIcons, 'favicon.png'), encodePNG(64, 64, drawIcon(64)));
  console.log('icons generated');
}

/** Foreground layer for the adaptive icon: fronds + crescent, transparent bg. */
function drawIconTransparent(size) {
  const buf = Buffer.alloc(size * size * 4);
  const set = (x, y, r, g, b, a) => {
    if (x < 0 || y < 0 || x >= size || y >= size) return;
    const i = (y * size + x) * 4;
    const sa = a / 255;
    buf[i] = Math.round(buf[i] * (1 - sa) + r * sa);
    buf[i + 1] = Math.round(buf[i + 1] * (1 - sa) + g * sa);
    buf[i + 2] = Math.round(buf[i + 2] * (1 - sa) + b * sa);
    buf[i + 3] = Math.max(buf[i + 3], a);
  };
  const cx = size / 2;
  const baseY = size * 0.72;
  for (const lean of [-1, 0, 1]) {
    for (let i = 0; i < 500; i++) {
      const t = i / 500;
      const px = cx + lean * t * t * size * 0.2;
      const py = baseY - t * size * 0.4;
      const w = (1 - t) * size * 0.032 + 1;
      for (let dx = -w; dx <= w; dx++) set(Math.round(px + dx), Math.round(py), 240, 236, 224, 255);
    }
  }
  const mx = cx + size * 0.22;
  const my = size * 0.34;
  const R = size * 0.055;
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const d1 = Math.hypot(x - mx, y - my);
      const d2 = Math.hypot(x - (mx + R * 0.42), y - my);
      if (d1 < R && d2 > R * 0.86) set(x, y, 255, 200, 87, 255);
    }
  }
  return buf;
}

main().catch((e) => {
  console.error('\nAPK build failed:', e.message);
  process.exit(1);
});
