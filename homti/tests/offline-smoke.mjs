import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { mkdir, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import chromiumPack from '@sparticuz/chromium';
import { chromium as playwright } from '@playwright/test';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const output = path.join(root, 'homti', 'test-results');
await mkdir(output, { recursive: true });
const suppliedUrl = process.env.HOMTI_URL;
let server;
if (!suppliedUrl) {
  server = spawn(process.execPath, [path.join(root, 'scripts', 'serve-homti.mjs')], {
    cwd: root,
    env: { ...process.env, PORT: process.env.HOMTI_OFFLINE_TEST_PORT || '4174' },
    stdio: ['ignore', 'pipe', 'pipe'],
  });
  await new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(new Error('HOMTI offline test server did not start')), 10000);
    server.stdout.on('data', (data) => {
      if (String(data).includes('playable')) { clearTimeout(timer); resolve(); }
    });
    server.stderr.on('data', (data) => process.stderr.write(data));
    server.once('error', reject);
    server.once('exit', (code) => { clearTimeout(timer); reject(new Error(`Test server exited: ${code}`)); });
  });
}
const baseURL = suppliedUrl || `http://127.0.0.1:${process.env.HOMTI_OFFLINE_TEST_PORT || '4174'}`;
const report = { baseURL, checks: [], pageErrors: [], consoleErrors: [], offlineResponses: [] };
const check = (name, condition, details) => {
  assert.ok(condition, `${name}${details ? `: ${JSON.stringify(details)}` : ''}`);
  report.checks.push({ name, passed: true, details });
  console.log(`PASS ${name}${details ? ` — ${JSON.stringify(details)}` : ''}`);
};
let browser;
let context;
try {
  chromiumPack.setGraphicsMode = true;
  const { inflate } = await import(pathToFileURL(path.join(root, 'node_modules', '@sparticuz', 'chromium', 'build', 'lambdafs.js')).href);
  const compatibility = await inflate(path.join(root, 'node_modules', '@sparticuz', 'chromium', 'bin', 'al2023.tar.br'));
  process.env.LD_LIBRARY_PATH = [path.join(compatibility, 'lib'), process.env.LD_LIBRARY_PATH].filter(Boolean).join(':');
  process.env.FONTCONFIG_PATH ||= '/tmp/fonts';
  const args = chromiumPack.args.filter((arg) => ![
    '--disable-web-security', '--allow-running-insecure-content', '--disable-site-isolation-trials',
  ].includes(arg));
  browser = await playwright.launch({
    executablePath: await chromiumPack.executablePath(), args, headless: true, timeout: 120000,
  });
  context = await browser.newContext({
    viewport: { width: 1280, height: 720 }, deviceScaleFactor: 1,
    hasTouch: true, isMobile: true, locale: 'ar-DZ',
  });
  const page = await context.newPage();
  page.on('pageerror', (error) => report.pageErrors.push(error.message));
  page.on('console', (message) => { if (message.type() === 'error') report.consoleErrors.push(message.text()); });
  const testURL = new URL(baseURL);
  testURL.searchParams.set('test', '1');
  testURL.searchParams.set('jump', '0');
  const boot = async (url = testURL) => {
    await page.goto(url.href, { waitUntil: 'domcontentloaded', timeout: 120000 });
    await page.waitForFunction(() => window.__HOMTI_READY__ === true || window.__HOMTI_ERROR__, null, { timeout: 120000 });
    const error = await page.evaluate(() => window.__HOMTI_ERROR__);
    check('application boots without asset or module error', !error, error);
  };

  await boot();
  if (await page.locator('#tutorial').evaluate((element) => element.classList.contains('active'))) {
    await page.locator('#tutorial [data-action="skip-tutorial"]').click();
    await page.waitForTimeout(200);
  }
  let diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('production physics uses the reproducible C++17 Wasm binary',
    diagnostics.physics.backend === 'C++17 / WebAssembly' && diagnostics.physics.continuousCollision && diagnostics.physics.bytes > 0,
    diagnostics.physics);
  const artworkPresent = await page.evaluate(() => [...document.images].filter((image) => image.src.includes('/images/')).every((image) => image.complete && image.naturalWidth > 0));
  const characterMaterialsPresent = diagnostics.assets.characterProfile === 'kenney'
    ? diagnostics.assets.materialGroups === 4 && diagnostics.assets.materialTriangles.every((count) => count > 0)
    : diagnostics.skinnedMeshes > 0 && diagnostics.assets.kitTextures > 0 && diagnostics.assets.materialGroups === 0;
  check('selected-profile character materials and local artwork are present', characterMaterialsPresent && artworkPresent, diagnostics.assets);

  await page.locator('#menu [data-action="settings"]').first().click();
  const smallRangeTargets = await page.locator('#settings input[type="range"]').evaluateAll((fields) => fields
    .filter((field) => field.getBoundingClientRect().height < 44)
    .map((field) => ({ id: field.id, height: field.getBoundingClientRect().height })));
  check('graphics sliders have mobile-sized touch targets', smallRangeTargets.length === 0, smallRangeTargets);
  await page.locator('#setting-camera').selectOption('broadcast');
  // Range controls commit on change (pointer/touch release), just as they do
  // for a real user. Dispatch both events to exercise that actual UI path.
  await page.evaluate(() => {
    for (const [id, value] of [['setting-exposure', '1.25'], ['setting-resolution', '0.8'], ['setting-fog', '0.02']]) {
      const field = document.getElementById(id);
      field.value = value;
      field.dispatchEvent(new Event('input', { bubbles: true }));
      field.dispatchEvent(new Event('change', { bubbles: true }));
    }
  });
  await page.waitForTimeout(250);
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  const settings = await page.evaluate(() => window.__HOMTI_GAME__.settings);
  check('camera, exposure, fog and resolution controls reach the live renderer',
    diagnostics.camera.mode === 'broadcast' && settings.exposure === 1.25 && settings.fogDensity === 0.02
      && settings.resolutionScale === 0.8 && Math.abs(diagnostics.render.exposure - 1.25) < 0.001
      && Math.abs(diagnostics.render.pixelRatio - 0.8) < 0.001,
    { camera: diagnostics.camera, render: diagnostics.render, settings });
  await page.screenshot({ path: path.join(output, '08-settings.png') });
  await page.setViewportSize({ width: 844, height: 390 });
  await page.waitForTimeout(150);
  const mobileSettings = await page.evaluate(() => {
    const panel = document.querySelector('#settings .settings-panel').getBoundingClientRect();
    const footer = document.querySelector('#settings .panel-footer').getBoundingClientRect();
    const scroll = document.querySelector('#settings .settings-scroll');
    return { panelTop: panel.top, panelBottom: panel.bottom, footerBottom: footer.bottom, height: innerHeight,
      scrollable: scroll.scrollHeight > scroll.clientHeight, overflowY: getComputedStyle(scroll).overflowY };
  });
  check('landscape settings keep save controls visible and content scrollable',
    mobileSettings.panelTop >= 0 && mobileSettings.panelBottom <= mobileSettings.height + 1
      && mobileSettings.footerBottom <= mobileSettings.height + 1 && mobileSettings.scrollable
      && ['auto', 'scroll'].includes(mobileSettings.overflowY), mobileSettings);
  await page.screenshot({ path: path.join(output, '09-mobile-settings.png') });
  await page.setViewportSize({ width: 1280, height: 720 });
  await page.reload({ waitUntil: 'domcontentloaded', timeout: 120000 });
  await page.waitForFunction(() => window.__HOMTI_READY__ === true, null, { timeout: 120000 });
  const persisted = await page.evaluate(() => window.__HOMTI_GAME__.settings);
  check('graphics settings survive a reload', persisted.exposure === 1.25 && persisted.fogDensity === 0.02 && persisted.resolutionScale === 0.8 && persisted.camera === 'broadcast', persisted);

  await page.evaluate(() => navigator.serviceWorker.ready);
  // A second navigation lets the active worker claim this page before the
  // network is disabled; no test-only cache or asset shortcut is installed.
  await page.reload({ waitUntil: 'domcontentloaded', timeout: 120000 });
  await page.waitForFunction(() => window.__HOMTI_READY__ === true, null, { timeout: 120000 });
  check('service worker controls the game origin', await page.evaluate(() => Boolean(navigator.serviceWorker.controller)));

  await context.setOffline(true);
  page.on('response', (response) => {
    report.offlineResponses.push({ url: response.url(), status: response.status(), fromServiceWorker: response.fromServiceWorker() });
  });
  await boot();
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('complete game boots offline from the service-worker cache',
    diagnostics.ready && diagnostics.players === 10 && diagnostics.assets.props === 21
      && diagnostics.assets.clips.length === 3 && diagnostics.physics.backend === 'C++17 / WebAssembly',
    { ready: diagnostics.ready, players: diagnostics.players, assets: diagnostics.assets, physics: diagnostics.physics });
  check('offline bundle and selected character model are served by the service worker',
    report.offlineResponses.some((response) => response.url.endsWith('/game.js') && response.fromServiceWorker && response.status === 200)
      && report.offlineResponses.some((response) => response.url.includes(`/assets/${diagnostics.assets.characterAsset}`) && response.fromServiceWorker && response.status === 200),
    report.offlineResponses);
  check('default offline run neither requests nor precaches experimental Jump',
    diagnostics.experimentalJump.enabled === false
      && !report.offlineResponses.some((response) => response.url.includes('rocketboxJumpExperimental.glb')), diagnostics.experimentalJump);
  if (await page.locator('#tutorial').evaluate((element) => element.classList.contains('active'))) {
    await page.locator('#tutorial [data-action="skip-tutorial"]').click();
  }
  await page.locator('#menu [data-action="quick"]').click();
  await page.locator('#setup [data-action="start-match"]').click();
  await page.evaluate(() => window.__HOMTI_TEST__.skipCountdown());
  await page.waitForTimeout(400);
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('a real match starts and simulates while offline', diagnostics.mode === 'match' && diagnostics.state === 'playing' && diagnostics.render.frame > 0,
    { mode: diagnostics.mode, state: diagnostics.state, frame: diagnostics.render.frame });

  // The optional clip is not precached. Visit it once online, verify the
  // runtime cache write, then reload the same enabled URL with network off.
  await context.setOffline(false);
  const jumpURL = new URL(testURL);
  jumpURL.searchParams.set('jump', '1');
  const onlineJumpResponses = [];
  const recordOnlineJump = (response) => {
    if (response.url().includes('rocketboxJumpExperimental.glb')) {
      onlineJumpResponses.push({ url: response.url(), status: response.status(), fromServiceWorker: response.fromServiceWorker() });
    }
  };
  page.on('response', recordOnlineJump);
  await boot(jumpURL);
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('first enabled online visit loads the separate Jump clip',
    diagnostics.experimentalJump.enabled && diagnostics.assets.experimentalJump.loaded
      && diagnostics.clips.find((clip) => clip.name === 'Jump')?.tracks === 249,
    { clips: diagnostics.clips, jump: diagnostics.experimentalJump });
  const cachedJump = await page.evaluate(async () => {
    const url = new URL('./assets/models/characters/rocketboxJumpExperimental.glb', location.href).href;
    const names = await caches.keys();
    const matches = await Promise.all(names.map(async (name) => Boolean(await (await caches.open(name)).match(url))));
    return matches.some(Boolean);
  });
  page.off('response', recordOnlineJump);
  check('enabled online visit caches Jump on demand after the default precache',
    cachedJump && onlineJumpResponses.some((response) => response.status === 200),
    { cachedJump, onlineJumpResponses });

  await context.setOffline(true);
  const offlineJumpResponseStart = report.offlineResponses.length;
  await boot(jumpURL);
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  const offlineJumpResponses = report.offlineResponses.slice(offlineJumpResponseStart);
  check('enabled Jump reloads offline from its on-demand service-worker cache',
    diagnostics.ready && diagnostics.experimentalJump.enabled && diagnostics.assets.experimentalJump.loaded
      && diagnostics.clips.find((clip) => clip.name === 'Jump')?.tracks === 249
      && offlineJumpResponses.some((response) => response.url.includes('rocketboxJumpExperimental.glb')
        && response.fromServiceWorker && response.status === 200),
    { jump: diagnostics.experimentalJump, offlineJumpResponses });
  check('offline play produces no browser runtime errors', report.pageErrors.length === 0, report.pageErrors);
  report.passed = true;
} catch (error) {
  report.passed = false;
  report.error = error.stack || error.message;
  console.error(error);
  process.exitCode = 1;
} finally {
  if (context) await context.setOffline(false).catch(() => {});
  await writeFile(path.join(output, 'offline-report.json'), JSON.stringify(report, null, 2));
  if (browser) await browser.close();
  if (server) server.kill('SIGTERM');
  console.log(`Offline report: ${path.relative(root, path.join(output, 'offline-report.json'))}`);
}
