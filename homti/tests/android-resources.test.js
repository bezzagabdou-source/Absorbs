import test from 'node:test';
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const res = path.join(root, 'app', 'src', 'main', 'res');

test('the close-control APK has a new installable Android version identity', async () => {
  const gradle = await readFile(path.join(root, 'app', 'build.gradle'), 'utf8');
  assert.match(gradle, /versionCode\s+4\b/);
  assert.match(gradle, /versionName\s+'0\.3\.0'/);
  assert.match(gradle, /applicationIdSuffix\s+'\.debug'/, 'keep the prior package identity for updates');
  assert.doesNotMatch(gradle, /versionNameSuffix/, 'the installed version must be exactly 0.3.0, not 0.3.0-debug');
  const packageJson = JSON.parse(await readFile(path.join(root, 'package.json'), 'utf8'));
  assert.equal(packageJson.version, '0.3.0');
  assert.match(await readFile(path.join(root, 'static', 'index.html'), 'utf8'), /HOMTI 0\.3\.0 · CLOSE CONTROL/);
  const buildScript = await readFile(path.join(root, '..', 'scripts', 'build-homti.mjs'), 'utf8');
  assert.match(buildScript, /version: '0\.3\.0'/);
});

test('Android adaptive launcher resources are present for API 26+ and legacy densities', async () => {
  for (const name of ['ic_launcher.xml', 'ic_launcher_round.xml']) {
    const xml = await readFile(path.join(res, 'mipmap-anydpi-v26', name), 'utf8');
    assert.match(xml, /<adaptive-icon/);
    assert.match(xml, /@drawable\/ic_launcher_background/);
    assert.match(xml, /@mipmap\/ic_launcher_foreground/);
  }
  assert.match(await readFile(path.join(res, 'drawable', 'ic_launcher_background.xml'), 'utf8'), /<gradient/);
  const sizes = { mdpi: 108, hdpi: 162, xhdpi: 216, xxhdpi: 324, xxxhdpi: 432 };
  for (const [density, size] of Object.entries(sizes)) {
    const png = await readFile(path.join(res, `mipmap-${density}`, 'ic_launcher_foreground.png'));
    assert.equal(png.subarray(1, 4).toString(), 'PNG');
    assert.equal(png.readUInt32BE(16), size);
    assert.equal(png.readUInt32BE(20), size);
  }
});
