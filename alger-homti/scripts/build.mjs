#!/usr/bin/env node
/**
 * ALGER HOMTI build pipeline.
 *
 * 1. bundles src/main.js -> web/app.js (esbuild, ES2020, minified)
 * 2. copies + subsets the fonts into web/assets/fonts
 * 3. generates the PWA manifest and the Android-ready icon set
 * 4. reports the payload size
 *
 * Output: alger-homti/dist/ (ready to be wrapped by the Android shell)
 */

import * as esbuild from 'esbuild';
import { mkdir, copyFile, writeFile, rm, readFile, stat, readdir } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const web = path.join(root, 'web');
const dist = path.join(root, 'dist');
const watch = process.argv.includes('--watch');

const banner = `/*! ALGER HOMTI v1.0.0 — original 3D open-world game (Algiers)
 *  (c) Absorbs Studio. Bundled with esbuild (MIT).
 *  Renderer: Three.js (MIT). Fonts: IBM Plex Sans Arabic, Anton (OFL-1.1).
 *  All art, audio, geometry and text in this bundle are generated at runtime.
 */`;

async function copyFonts() {
  const outDir = path.join(web, 'assets', 'fonts');
  await mkdir(outDir, { recursive: true });
  const plex = path.join(root, 'node_modules/@fontsource/ibm-plex-sans-arabic/files');
  const anton = path.join(root, 'node_modules/@fontsource/anton/files');
  const jobs = [
    [path.join(plex, 'ibm-plex-sans-arabic-arabic-400-normal.woff2'), 'plex-arabic-400.woff2'],
    [path.join(plex, 'ibm-plex-sans-arabic-arabic-600-normal.woff2'), 'plex-arabic-600.woff2'],
    [path.join(plex, 'ibm-plex-sans-arabic-arabic-700-normal.woff2'), 'plex-arabic-700.woff2'],
    [path.join(plex, 'ibm-plex-sans-arabic-latin-400-normal.woff2'), 'plex-latin-400.woff2'],
    [path.join(anton, 'anton-latin-400-normal.woff2'), 'anton.woff2'],
  ];
  for (const [src, name] of jobs) {
    if (existsSync(src)) await copyFile(src, path.join(outDir, name));
    else console.warn('missing font', src);
  }
  // copy licenses for the open-source attribution screen
  const licenses = path.join(web, 'assets', 'licenses');
  await mkdir(licenses, { recursive: true });
  const licFiles = [
    ['node_modules/three/LICENSE', 'THREE-MIT.txt'],
    ['node_modules/@fontsource/ibm-plex-sans-arabic/LICENSE', 'IBM-PLEX-OFL.txt'],
    ['node_modules/@fontsource/anton/LICENSE', 'ANTON-OFL.txt'],
  ];
  for (const [rel, name] of licFiles) {
    const p = path.join(root, rel);
    if (existsSync(p)) await copyFile(p, path.join(licenses, name));
  }
}

async function buildCode({ minify = true } = {}) {
  const opts = {
    entryPoints: [path.join(root, 'src/main.js')],
    outfile: path.join(web, 'app.js'),
    bundle: true,
    format: 'iife',
    target: ['es2020'],
    minify,
    sourcemap: false,
    legalComments: 'none',
    banner: { js: banner },
    define: { 'process.env.NODE_ENV': '"production"' },
    logLevel: 'info',
  };
  if (watch) {
    const ctx = await esbuild.context(opts);
    await ctx.watch();
    console.log('[watch] bundling…');
    return null;
  }
  const result = await esbuild.build({ ...opts, metafile: true });
  let total = 0;
  for (const [, o] of Object.entries(result.metafile.outputs)) total += o.bytes;
  console.log(`bundle: ${(total / 1024).toFixed(1)} kB`);
  return result;
}

async function copyWeb() {
  await rm(dist, { recursive: true, force: true });
  await mkdir(dist, { recursive: true });
  const files = ['index.html', 'styles.css', 'app.js', 'manifest.webmanifest'];
  for (const f of files) {
    const p = path.join(web, f);
    if (existsSync(p)) await copyFile(p, path.join(dist, f));
  }
  // assets tree
  const assetsSrc = path.join(web, 'assets');
  if (existsSync(assetsSrc)) await copyDir(assetsSrc, path.join(dist, 'assets'));
}

async function copyDir(src, dst) {
  await mkdir(dst, { recursive: true });
  for (const e of await readdir(src, { withFileTypes: true })) {
    const s = path.join(src, e.name);
    const d = path.join(dst, e.name);
    if (e.isDirectory()) await copyDir(s, d);
    else await copyFile(s, d);
  }
}

async function writeManifest() {
  const manifest = {
    name: 'ALGER HOMTI',
    short_name: 'ALGER HOMTI',
    description: 'لعبة ثلاثية الأبعاد في شوارع الجزائر العاصمة — Bab El Oued, Casbah, Maqam Echahid',
    lang: 'ar',
    dir: 'rtl',
    start_url: './index.html',
    scope: './',
    display: 'fullscreen',
    orientation: 'landscape',
    background_color: '#06120c',
    theme_color: '#0b1f14',
    categories: ['games', 'entertainment'],
    icons: [
      { src: 'assets/icons/icon-192.png', sizes: '192x192', type: 'image/png', purpose: 'any' },
      { src: 'assets/icons/icon-512.png', sizes: '512x512', type: 'image/png', purpose: 'any' },
      { src: 'assets/icons/icon-maskable-512.png', sizes: '512x512', type: 'image/png', purpose: 'maskable' },
    ],
  };
  await writeFile(path.join(web, 'manifest.webmanifest'), JSON.stringify(manifest, null, 2));
}

async function report() {
  if (!existsSync(dist)) return;
  let total = 0;
  let count = 0;
  const walk = async (dir) => {
    for (const e of await readdir(dir, { withFileTypes: true })) {
      const p = path.join(dir, e.name);
      if (e.isDirectory()) await walk(p);
      else {
        const s = await stat(p);
        total += s.size;
        count++;
      }
    }
  };
  await walk(dist);
  console.log(`dist: ${count} files, ${(total / 1024 / 1024).toFixed(2)} MB`);
}

async function main() {
  await writeManifest();
  await copyFonts();
  await buildCode();
  if (!watch) {
    await copyWeb();
    await report();
    console.log('build complete →', dist);
  }
}

main().catch((e) => {
  console.error(e);
  process.exit(1);
});
