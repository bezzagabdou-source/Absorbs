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
    env: { ...process.env, PORT: process.env.HOMTI_JUMP_TEST_PORT || '4175' },
    stdio: ['ignore', 'pipe', 'pipe'],
  });
  await new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(new Error('HOMTI Jump test server did not start')), 10000);
    server.stdout.on('data', (data) => {
      if (String(data).includes('playable')) { clearTimeout(timer); resolve(); }
    });
    server.stderr.on('data', (data) => process.stderr.write(data));
    server.once('error', reject);
    server.once('exit', (code) => { clearTimeout(timer); reject(new Error(`Test server exited: ${code}`)); });
  });
}
const baseURL = suppliedUrl || `http://127.0.0.1:${process.env.HOMTI_JUMP_TEST_PORT || '4175'}`;
const report = { baseURL, checks: [], consoleErrors: [], pageErrors: [], failedRequests: [], defaultRequests: [], enabledResponses: [] };
const check = (name, condition, details) => {
  assert.ok(condition, `${name}${details ? `: ${JSON.stringify(details)}` : ''}`);
  report.checks.push({ name, passed: true, details });
  console.log(`PASS ${name}${details ? ` — ${JSON.stringify(details)}` : ''}`);
};
const urlFor = (jump) => {
  const url = new URL(baseURL);
  url.searchParams.set('test', '1');
  url.searchParams.set('jump', jump ? '1' : '0');
  return url.href;
};
let browser;
try {
  chromiumPack.setGraphicsMode = true;
  const { inflate } = await import(pathToFileURL(path.join(root, 'node_modules', '@sparticuz', 'chromium', 'build', 'lambdafs.js')).href);
  const compatibility = await inflate(path.join(root, 'node_modules', '@sparticuz', 'chromium', 'bin', 'al2023.tar.br'));
  process.env.LD_LIBRARY_PATH = [path.join(compatibility, 'lib'), process.env.LD_LIBRARY_PATH].filter(Boolean).join(':');
  process.env.FONTCONFIG_PATH ||= '/tmp/fonts';
  const args = chromiumPack.args.filter((arg) => ![
    '--disable-web-security', '--allow-running-insecure-content', '--disable-site-isolation-trials',
  ].includes(arg));
  browser = await playwright.launch({ executablePath: await chromiumPack.executablePath(), args, headless: true, timeout: 120000 });
  const context = await browser.newContext({
    viewport: { width: 844, height: 390 }, deviceScaleFactor: 1,
    hasTouch: true, isMobile: true, locale: 'en-DZ',
  });
  const watch = (page, requests = null) => {
    page.on('console', (message) => { if (message.type() === 'error') report.consoleErrors.push(message.text()); });
    page.on('pageerror', (error) => report.pageErrors.push(error.message));
    page.on('requestfailed', (request) => report.failedRequests.push({ url: request.url(), error: request.failure()?.errorText }));
    page.on('response', (response) => {
      if (response.status() >= 400) report.failedRequests.push({ url: response.url(), status: response.status() });
      if (response.url().includes('rocketboxJumpExperimental.glb')) report.enabledResponses.push({ url: response.url(), status: response.status() });
    });
    if (requests) page.on('request', (request) => requests.push(request.url()));
  };
  const boot = async (page, url) => {
    await page.goto(url, { waitUntil: 'domcontentloaded', timeout: 120000 });
    await page.waitForFunction(() => window.__HOMTI_READY__ === true || window.__HOMTI_ERROR__, null, { timeout: 120000 });
    const error = await page.evaluate(() => window.__HOMTI_ERROR__);
    check('application boots without asset or module error', !error, error);
    if (await page.locator('#tutorial').evaluate((element) => element.classList.contains('active'))) {
      await page.locator('#tutorial [data-action="skip-tutorial"]').click();
    }
  };

  const defaultPage = await context.newPage();
  watch(defaultPage, report.defaultRequests);
  await boot(defaultPage, urlFor(false));
  const defaultDiagnostics = await defaultPage.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('default Rocketbox loads only Idle/Walk/Run with Jump disabled',
    defaultDiagnostics.assets.characterProfile === 'rocketbox'
      && JSON.stringify(defaultDiagnostics.clips.map((clip) => clip.name)) === JSON.stringify(['Idle', 'Walk', 'Run'])
      && defaultDiagnostics.experimentalJump.enabled === false
      && defaultDiagnostics.assets.experimentalJump.loaded === false,
    { clips: defaultDiagnostics.clips, jump: defaultDiagnostics.experimentalJump });
  check('default path never requests the experimental asset and hides its button',
    !report.defaultRequests.some((url) => url.includes('rocketboxJumpExperimental.glb'))
      && await defaultPage.locator('#experimental-jump').evaluate((element) => element.hidden));
  const defaultWeights = await defaultPage.evaluate(() => {
    const game = window.__HOMTI_GAME__, view = game.views[0], player = view.player;
    const original = player.velocity.clone();
    const rows = [];
    for (const speed of [0, 1, 2.6]) {
      player.velocity.set(speed, 0, 0);
      view.locomotion.update(1 / 60, player, game.match.ball, false);
      rows.push({ speed, ...view.locomotion.diagnostics() });
    }
    player.velocity.copy(original);
    return rows;
  });
  check('flag-off browser weights preserve Idle, Walk and Run',
    Math.abs(defaultWeights[0].weights.Idle - 1) < 1e-6
      && Math.abs(defaultWeights[1].weights.Walk - 1) < 1e-6
      && Math.abs(defaultWeights[2].weights.Run - 1) < 1e-6
      && defaultWeights.every((row) => !row.weights.Jump), defaultWeights);
  await defaultPage.close();

  const fallbackRequests = [];
  const fallbackPage = await context.newPage();
  watch(fallbackPage, fallbackRequests);
  const fallbackURL = new URL(urlFor(true));
  fallbackURL.searchParams.set('character', 'kenney');
  await boot(fallbackPage, fallbackURL.href);
  const fallback = await fallbackPage.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('Kenney fallback ignores the Rocketbox-only Jump flag and keeps its reviewed clips',
    fallback.assets.characterProfile === 'kenney' && fallback.experimentalJump.enabled === false
      && fallback.assets.experimentalJump.loaded === false
      && JSON.stringify(fallback.clips.map((clip) => clip.name)) === JSON.stringify(['Idle', 'Run', 'Jump'])
      && !fallbackRequests.some((url) => url.includes('rocketboxJumpExperimental.glb'))
      && await fallbackPage.locator('#experimental-jump').evaluate((element) => element.hidden),
    { clips: fallback.clips, jump: fallback.experimentalJump });
  await fallbackPage.close();

  const page = await context.newPage();
  watch(page);
  await boot(page, urlFor(true));
  const enabled = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  const jumpClip = enabled.clips.find((clip) => clip.name === 'Jump');
  check('opt-in flag loads the separate 249-track Jump beside Idle/Walk/Run',
    enabled.experimentalJump.enabled === true && enabled.assets.experimentalJump.loaded === true
      && JSON.stringify(enabled.clips.map((clip) => clip.name)) === JSON.stringify(['Idle', 'Walk', 'Run', 'Jump'])
      && jumpClip?.tracks === 249 && Math.abs(jumpClip.duration - 3.950000047683716) < 1e-6,
    { clips: enabled.clips, jump: enabled.experimentalJump });
  check('experimental GLB request succeeds', report.enabledResponses.some((response) => response.status === 200), report.enabledResponses);
  const button = await page.locator('#experimental-jump').boundingBox();
  check('iPhone landscape layout exposes a visible touch-sized Jump button',
    button && button.width >= 44 && button.height >= 44 && button.x >= 0 && button.y >= 0 && button.x + button.width <= 844 && button.y + button.height <= 390,
    button);

  const triggered = await page.evaluate(() => {
    const game = window.__HOMTI_GAME__;
    const before = JSON.stringify(game.match.snapshot());
    document.querySelector('#experimental-jump').click();
    const after = JSON.stringify(game.match.snapshot());
    const active = game.views.map((view, index) => ({ index, ...view.locomotion.diagnostics() })).filter((view) => view.active);
    if (active.length === 1) window.__EXPERIMENTAL_JUMP_VIEW__ = active[0].index;
    return { matchUnchanged: before === after, active, toast: document.querySelector('#toast').textContent };
  });
  check('touch-button handler starts one visual Jump without changing match state',
    triggered.matchUnchanged && triggered.active.length === 1 && triggered.active[0].weight === 0 && triggered.active[0].time === 0,
    triggered);
  check('experiment UI discloses contact, acceleration and no-physics/scoring limits',
    triggered.toast.includes('2.18 mm') && triggered.toast.includes('35.90 m/s²') && triggered.toast.includes('no physics/scoring'), triggered.toast);
  await page.waitForFunction(() => window.__HOMTI_DIAGNOSTICS__().experimentalJump.players
    .some((player) => player.weight >= 0.99 && player.time > 0.2), null, { timeout: 60000 });
  const active = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__().experimentalJump.players[0]);
  check('Jump reaches full weight while base locomotion fades out',
    active.weight >= 0.99 && ['Idle', 'Walk', 'Run'].every((name) => Math.abs(active.weights[name] || 0) < 0.01), active);
  await page.waitForFunction(() => getComputedStyle(document.querySelector('#menu')).opacity === '0', null, { timeout: 5000 });
  const presentation = await page.evaluate(() => ({
    preview: window.__HOMTI_DIAGNOSTICS__().experimentalJump.preview,
    camera: window.__HOMTI_DIAGNOSTICS__().camera,
    menuOpacity: getComputedStyle(document.querySelector('#menu')).opacity,
    menuPointerEvents: getComputedStyle(document.querySelector('#menu')).pointerEvents,
  }));
  check('demo preview hides the menu and frames the jumper without changing control state',
    presentation.preview?.playerId === active.playerId && presentation.camera.experimentalJumpPreview === true
      && presentation.camera.targetDistance === 4.8 && Number(presentation.menuOpacity) === 0 && presentation.menuPointerEvents === 'none',
    presentation);
  await page.waitForFunction(() => window.__HOMTI_DIAGNOSTICS__().experimentalJump.players
    .some((player) => player.active && player.time >= 1.2), null, { timeout: 60000 });
  await page.screenshot({ path: path.join(output, 'experimental-jump-active.png') });
  await page.waitForFunction(() => {
    const game = window.__HOMTI_GAME__, view = game.views[window.__EXPERIMENTAL_JUMP_VIEW__];
    return view && !view.locomotion.jumpActive && view.locomotion.jumpWeight === 0 && view.locomotion.jumpTime >= view.locomotion.actions.Jump.getClip().duration;
  }, null, { timeout: 120000 });
  const recovered = await page.evaluate(() => {
    const view = window.__HOMTI_GAME__.views[window.__EXPERIMENTAL_JUMP_VIEW__];
    return view.locomotion.diagnostics();
  });
  check('completed Jump fades back to a single locomotion weight',
    recovered.weight === 0 && recovered.time === recovered.duration && ['Idle', 'Walk', 'Run'].includes(recovered.currentClip)
      && Math.abs(Object.values(recovered.weights).reduce((sum, weight) => sum + weight, 0) - 1) < 1e-6,
    recovered);
  await page.waitForFunction(() => getComputedStyle(document.querySelector('#menu')).opacity === '1', null, { timeout: 15000 });
  const restored = await page.evaluate(() => ({
    preview: window.__HOMTI_DIAGNOSTICS__().experimentalJump.preview,
    bodyClass: document.body.classList.contains('experimental-jump-preview'),
    menuOpacity: getComputedStyle(document.querySelector('#menu')).opacity,
  }));
  check('menu and camera preview clean up after the fade', restored.preview === null && !restored.bodyClass && Number(restored.menuOpacity) > 0.99, restored);
  await page.screenshot({ path: path.join(output, 'experimental-jump-recovered.png') });

  const tap = await page.locator('#experimental-jump').boundingBox();
  await page.touchscreen.tap(tap.x + tap.width / 2, tap.y + tap.height / 2);
  await page.waitForFunction(() => window.__HOMTI_DIAGNOSTICS__().experimentalJump.players.some((player) => player.active), null, { timeout: 10000 });
  check('real touchscreen tap retriggers the experimental Jump', true);
  check('experimental browser run has no page, console or request errors',
    report.pageErrors.length === 0 && report.consoleErrors.length === 0 && report.failedRequests.length === 0,
    { pageErrors: report.pageErrors, consoleErrors: report.consoleErrors, failedRequests: report.failedRequests });
  report.passed = true;
} catch (error) {
  report.passed = false;
  report.error = error.stack || error.message;
  console.error(error);
  process.exitCode = 1;
} finally {
  await writeFile(path.join(output, 'experimental-jump-report.json'), JSON.stringify(report, null, 2));
  if (browser) await browser.close();
  if (server) server.kill('SIGTERM');
  console.log(`Experimental Jump report: ${path.relative(root, path.join(output, 'experimental-jump-report.json'))}`);
}
