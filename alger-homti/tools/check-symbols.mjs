#!/usr/bin/env node
/**
 * Static guard: verifies that every `M.<name>()` / `textures.<name>()` call in
 * the source tree refers to something that actually exists. Catches the
 * "object vs function" mistakes that only surface at runtime in the browser.
 */
import { readdir, readFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', 'src');
const files = [];
const walk = async (d) => {
  for (const e of await readdir(d, { withFileTypes: true })) {
    const p = path.join(d, e.name);
    if (e.isDirectory()) await walk(p);
    else if (e.name.endsWith('.js')) files.push(p);
  }
};
await walk(root);

const kit = await readFile(path.join(root, 'world/kit.js'), 'utf8');
const tex = await readFile(path.join(root, 'world/textures.js'), 'utf8');
const kitBlock = kit.slice(kit.indexOf('export const M = {'), kit.indexOf('// small indirection'));
const kitKeys = new Set([...kitBlock.matchAll(/^\s{2}(\w+):/gm)].map((m) => m[1]));
// every top-level exported function of textures.js is reachable through the
// `textures` namespace once late-bound
const exportedFns = [...tex.matchAll(/^export function (\w+)\(/gm)].map((m) => m[1]);
const texKeys = new Set(exportedFns.filter((n) => !['disposeTextures', 'setAnisotropy', 'shopSign'].includes(n)));
const legacy = new Set([
  ...[...tex.matchAll(/^\s{2}(\w+)\(seed|^\s{2}(\w+)\(\)|^\s{2}(\w+)\(kind/gm)].map((m) => m[1] || m[2] || m[3]),
  ...[...tex.matchAll(/^export function (\w+)\(/gm)].map((m) => m[1]),
]);
legacy.forEach((k) => texKeys.add(k));
const lateBound = [...tex.matchAll(/Object\.assign\(textures, \{([^}]+)\}\)/g)].flatMap((m) =>
  m[1].split(',').map((s) => s.trim())
);
lateBound.forEach((k) => texKeys.add(k));
// every textures.* call must ALSO be in the late-bound list (that is what makes
// it reachable at runtime)
const usedViaNamespace = new Set();
for (const f of files) {
  const src = await readFile(f, 'utf8');
  for (const m of src.matchAll(/\btextures\.(\w+)\s*\(/g)) usedViaNamespace.add(m[1]);
}
const declared = new Set([
  ...[...tex.slice(0, tex.indexOf('/* =================================================================== signs */')).matchAll(/^\s{2}(\w+)\(/gm)].map((m) => m[1]),
  ...lateBound,
]);
for (const k of usedViaNamespace) {
  if (!declared.has(k)) {
    console.log(`✗ textures.${k}() exists but is NOT late-bound into the textures object`);
    process.exitCode = 1;
  }
}

let problems = 0;
for (const f of files) {
  const src = await readFile(f, 'utf8');
  for (const m of src.matchAll(/\bM\.(\w+)\s*\(/g)) {
    if (!kitKeys.has(m[1])) {
      console.log(`✗ ${path.relative(root, f)}: M.${m[1]}() is not defined in kit.js`);
      problems++;
    }
  }
  for (const m of src.matchAll(/\btextures\.(\w+)\s*\(/g)) {
    if (!texKeys.has(m[1])) {
      console.log(`✗ ${path.relative(root, f)}: textures.${m[1]}() is not defined in textures.js`);
      problems++;
    }
  }
}
if (problems) {
  console.log(`\n${problems} unresolved symbol(s)`);
  process.exit(1);
}
console.log(`✅ symbol check passed (${kitKeys.size} materials, ${texKeys.size} textures)`);
