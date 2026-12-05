#!/usr/bin/env node
import { readdirSync, existsSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import path from 'node:path';
const dir = path.resolve(process.cwd(), 'build/shots');
if (!existsSync(dir)) {
  console.log('no screenshots');
  process.exit(0);
}
const files = readdirSync(dir).filter((f) => f.endsWith('.png')).sort().map((f) => path.join('build/shots', f));
const CHUNK = 2;
for (let i = 0; i < files.length; i += CHUNK) {
  try {
    process.stdout.write(execFileSync('node', ['tools/thumb.mjs', ...files.slice(i, i + CHUNK)], { encoding: 'utf8' }));
  } catch (e) {
    console.log('thumb error', e.message);
  }
}
