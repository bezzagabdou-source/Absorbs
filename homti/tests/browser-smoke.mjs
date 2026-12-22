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
    env: { ...process.env, PORT: process.env.HOMTI_TEST_PORT || '4173' },
    stdio: ['ignore', 'pipe', 'pipe'],
  });
  await new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(new Error('HOMTI test server did not start')), 10000);
    server.stdout.on('data', (data) => {
      if (String(data).includes('playable')) { clearTimeout(timer); resolve(); }
    });
    server.stderr.on('data', (data) => process.stderr.write(data));
    server.once('error', reject);
    server.once('exit', (code) => { clearTimeout(timer); reject(new Error(`Test server exited: ${code}`)); });
  });
}
const baseURL = suppliedUrl || `http://127.0.0.1:${process.env.HOMTI_TEST_PORT || '4173'}`;
let browser;
const report = { baseURL, checks: [], consoleErrors: [], pageErrors: [], failedRequests: [], diagnostics: null };
const check = (name, condition, details) => {
  assert.ok(condition, `${name}${details ? `: ${JSON.stringify(details)}` : ''}`);
  report.checks.push({ name, passed: true, details });
  console.log(`PASS ${name}${details ? ` — ${JSON.stringify(details)}` : ''}`);
};

try {
  // Sparticuz supplies a local Chromium binary through npm. Keep normal web
  // security enabled; its serverless defaults include flags unsuitable for QA.
  chromiumPack.setGraphicsMode = true;
  // Debian sandbox lacks NSS/NSPR. Use the Chromium package's own bundled
  // compatibility libraries; no apt download and no disabled web security.
  const { inflate } = await import(pathToFileURL(path.join(root, 'node_modules', '@sparticuz', 'chromium', 'build', 'lambdafs.js')).href);
  const compatibility = await inflate(path.join(root, 'node_modules', '@sparticuz', 'chromium', 'bin', 'al2023.tar.br'));
  process.env.LD_LIBRARY_PATH = [path.join(compatibility, 'lib'), process.env.LD_LIBRARY_PATH].filter(Boolean).join(':');
  process.env.FONTCONFIG_PATH ||= '/tmp/fonts';
  const args = chromiumPack.args.filter((arg) => ![
    '--disable-web-security', '--allow-running-insecure-content', '--disable-site-isolation-trials',
  ].includes(arg));
  browser = await playwright.launch({
    executablePath: await chromiumPack.executablePath(),
    args,
    headless: true,
    timeout: 120000,
  });
  const context = await browser.newContext({
    viewport: { width: 1280, height: 720 },
    deviceScaleFactor: 1,
    hasTouch: true,
    isMobile: true,
    locale: 'ar-DZ',
  });
  const page = await context.newPage();
  page.on('console', (message) => {
    if (message.type() === 'error') report.consoleErrors.push(message.text());
  });
  page.on('pageerror', (error) => report.pageErrors.push(error.message));
  page.on('requestfailed', (request) => report.failedRequests.push({ url: request.url(), error: request.failure()?.errorText }));
  page.on('response', (response) => {
    if (response.status() >= 400) report.failedRequests.push({ url: response.url(), status: response.status() });
  });
  const testURL = new URL(baseURL);
  testURL.searchParams.set('test', '1');
  testURL.searchParams.set('jump', '0');
  await page.goto(testURL.href, { waitUntil: 'domcontentloaded', timeout: 120000 });
  await page.waitForFunction(() => window.__HOMTI_READY__ === true || window.__HOMTI_ERROR__, null, { timeout: 120000 });
  const bootError = await page.evaluate(() => window.__HOMTI_ERROR__);
  check('application boots without asset or module error', !bootError, bootError);
  await page.waitForTimeout(1500);
  let diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  report.diagnostics = diagnostics;
  check('menu opens with live 3D demo', diagnostics.ready && diagnostics.mode === 'demo');
  check('exactly 5v5 players exist', diagnostics.players === 10 && diagnostics.teamCounts.every((count) => count === 5), diagnostics.teamCounts);
  check('fixed simulation is 120 Hz', diagnostics.fixedHz === 120);
  check('real skinned character is loaded for the selected profile', diagnostics.skinnedMeshes > 0 && diagnostics.bones > 0
    && ['rocketbox', 'kenney'].includes(diagnostics.assets.characterProfile), { bones: diagnostics.bones, skinnedMeshes: diagnostics.skinnedMeshes, profile: diagnostics.assets.characterProfile });
  const expectedClips = diagnostics.assets.characterProfile === 'rocketbox' ? ['Idle', 'Walk', 'Run'] : ['Idle', 'Run', 'Jump'];
  check('selected profile loads its reviewed clips with experimental Jump off',
    JSON.stringify(diagnostics.clips.map((clip) => clip.name)) === JSON.stringify(expectedClips)
      && diagnostics.clips.every((clip) => clip.tracks > 0 && clip.duration > 0)
      && diagnostics.experimentalJump.enabled === false && diagnostics.assets.experimentalJump.loaded === false,
  { clips: diagnostics.clips, experimentalJump: diagnostics.experimentalJump });
  check('experimental Jump touch control is hidden by default', await page.locator('#experimental-jump').evaluate((element) => element.hidden));
  check('all licensed environment GLBs are loaded', diagnostics.assets.props === 21, diagnostics.assets.props);
  const pitch = diagnostics.street?.pitch;
  check('the rendered pitch matches the 50 × 80 m physics boundaries', pitch?.width === 50 && pitch?.length === 80 && pitch?.turf, pitch);
  check('no road-tile footprint or top surface intrudes into the turf', pitch?.roadTiles?.count > 0
    && pitch.roadTiles.intersectingPitch === 0 && pitch.roadTiles.highestTopY < pitch.surfaceY, pitch?.roadTiles);
  const football = diagnostics.street?.ball;
  check('the licensed PBR football is loaded at its reviewed normalized size', football?.asset === 'football/soccer-ball.glb'
    && football?.sha256 === 'ea48c597851c4d8efd1c029ad9e1697365b019fcb8636ca629c3e6ba03e9cc9f'
    && football?.meshes === 2 && football?.triangles === 7920
    && Math.abs(football?.visualDiameter - football?.physicsDiameter * football?.visualScale) < 0.00001,
  football);
  check('football leather normal/roughness maps and clearcoat survive instantiation', football?.materials?.length === 2
    && football.materials.every((material) => material.hasNormalMap && material.hasRoughnessMap && material.clearcoat > 0.3),
  football?.materials);
  check('renderer draws real scene geometry', diagnostics.render.calls > 20 && diagnostics.render.triangles > 1000, diagnostics.render);
  check('real GLB props are instanced for mobile', diagnostics.batching.batches > 0 && diagnostics.batching.visibleInstances > 50, diagnostics.batching);
  const webgl = await page.evaluate(() => {
    const gl = document.querySelector('#game-canvas').getContext('webgl2');
    const extension = gl.getExtension('WEBGL_debug_renderer_info');
    return { version: gl.getParameter(gl.VERSION), renderer: extension ? gl.getParameter(extension.UNMASKED_RENDERER_WEBGL) : gl.getParameter(gl.RENDERER) };
  });
  report.webgl = webgl;
  check('WebGL 2 context is active', webgl.version.includes('WebGL 2'), webgl);
  const iconsResolve = await page.evaluate(() => [...document.querySelectorAll('use')].every((use) => {
    const href = use.getAttribute('href') || '';
    return href.startsWith('#i-') && !!document.querySelector(href);
  }));
  check('every inline SVG icon resolves locally', iconsResolve);
  if (await page.locator('#tutorial').evaluate((element) => element.classList.contains('active'))) {
    await page.locator('#tutorial [data-action="skip-tutorial"]').click();
    await page.waitForTimeout(400);
  }
  await page.screenshot({ path: path.join(output, '01-menu.png') });

  await page.locator('#menu [data-action="store"]').click();
  await page.waitForTimeout(350);
  check('store renders all fifteen celebration products', await page.locator('#info-content .info-card').count() === 15);
  check('dynamic celebration icons resolve', await page.evaluate(() => [...document.querySelectorAll('#info-content use')].every((use) => !!document.querySelector(use.getAttribute('href')))));
  await page.locator('#info-content [data-action="buy"][data-id="corner"]').click();
  check('shop purchase unlocks and persists a celebration', await page.evaluate(() => window.__HOMTI_GAME__.settings.unlocked.includes('corner') && window.__HOMTI_GAME__.settings.coins === 20));
  await page.locator('#info [data-action="close-info"]').click();

  // Exercise the actual UI buttons and match loop, not only test internals.
  await page.locator('#menu [data-action="quick"]').click();
  await page.waitForTimeout(400);
  await page.screenshot({ path: path.join(output, '02-setup.png') });
  check('team setup screen opens', await page.locator('#setup').evaluate((element) => element.classList.contains('active')));
  await page.locator('#setup [data-action="duration"][data-minutes="3"]').click();
  await page.locator('#setup [data-action="start-match"]').click();
  await page.waitForTimeout(1200);
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('start button enters live match', ['countdown', 'playing'].includes(diagnostics.state) && diagnostics.mode === 'match', diagnostics.state);
  await page.evaluate(() => window.__HOMTI_TEST__.skipCountdown());
  await page.waitForTimeout(500);
  await page.screenshot({ path: path.join(output, '03-match.png') });

  await page.locator('#hud-debug').click();
  await page.waitForFunction(() => window.__HOMTI_DIAGNOSTICS__().debug?.vertices > 0, null, { timeout: 8000 });
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('tactical debug overlay exposes live control and reachability geometry', diagnostics.debug?.enabled && diagnostics.debug.vertices > 0 && diagnostics.debug.keepers?.length === 2, diagnostics.debug);
  check('render interpolation stays inside the fixed-step remainder', Number.isFinite(diagnostics.interpolation?.alpha) && diagnostics.interpolation.alpha >= 0 && diagnostics.interpolation.alpha <= 1 && diagnostics.interpolation.maxStepsPerFrame === 10, diagnostics.interpolation);
  await page.locator('#hud-debug').click();

  // Pointer/touch joystick moves the controlled player through real DOM events.
  const beforeMove = await page.evaluate(() => window.__HOMTI_TEST__.snapshot());
  const controlledBefore = beforeMove.players.find((player) => player.id === beforeMove.controlledId);
  const stick = await page.locator('#joystick').boundingBox();
  await page.mouse.move(stick.x + stick.width / 2, stick.y + stick.height / 2);
  await page.mouse.down();
  await page.mouse.move(stick.x + stick.width / 2, stick.y + 5, { steps: 5 });
  await page.waitForTimeout(650);
  await page.mouse.up();
  const afterMove = await page.evaluate(() => window.__HOMTI_TEST__.snapshot());
  const controlledAfter = afterMove.players.find((player) => player.id === afterMove.controlledId);
  const moved = Math.hypot(controlledAfter.x - controlledBefore.x, controlledAfter.z - controlledBefore.z);
  check('touch joystick moves the controlled footballer', moved > 0.05, { moved });

  // Force a legal goal-line crossing through the same BallPhysics event path.
  const goal = await page.evaluate(() => window.__HOMTI_TEST__.goal(0));
  await page.waitForTimeout(250);
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('goal-line crossing updates score and opens celebration', goal && diagnostics.score[0] >= 1 && diagnostics.state === 'goal', { goal, score: diagnostics.score, state: diagnostics.state });
  check('celebration selector has real choices', await page.locator('#celebration-options button').count() >= 5);
  // Click before taking a slow software-rendered screenshot: the selector is
  // intentionally limited to five real-time seconds. Skip only Playwright's
  // animation-stability wait; the next assertions verify the real UI handler.
  await page.locator('#celebration-options button').nth(1).click({ force: true });
  check('celebration can be selected during five-second window', await page.locator('#goal-overlay').evaluate((element) => element.classList.contains('active')));
  check('selected celebration reaches the simulation', (await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__())).celebration.selected === 'slide');
  await page.screenshot({ path: path.join(output, '04-goal.png') });

  // Goal state is intentionally not pausable; wait for automatic restart.
  await page.waitForFunction(() => window.__HOMTI_DIAGNOSTICS__().state !== 'goal', null, { timeout: 12000 });
  await page.locator('#hud-pause').click();
  await page.waitForTimeout(350);
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('pause screen freezes match', diagnostics.paused && await page.locator('#pause').evaluate((element) => element.classList.contains('active')));
  await page.screenshot({ path: path.join(output, '05-pause.png') });
  await page.locator('#pause [data-action="settings"]').click();
  await page.locator('#setting-language').selectOption('fr');
  await page.locator('#setting-quality').selectOption('low');
  await page.locator('#setting-camera-zoom').evaluate((element) => {
    element.value = '1.35';
    element.dispatchEvent(new Event('input', { bubbles: true }));
    element.dispatchEvent(new Event('change', { bubbles: true }));
  });
  await page.locator('#settings [data-action="close-settings"]').first().click();
  await page.waitForTimeout(400);
  check('language switching updates document to French LTR', await page.locator('html').getAttribute('lang') === 'fr' && await page.locator('html').getAttribute('dir') === 'ltr');
  check('low quality persists and renderer remains alive', (await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__())).quality === 'low');
  check('camera zoom setting reaches the live camera director', Math.abs((await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__())).camera.zoom - 1.35) < 0.001);
  await page.locator('#pause [data-action="resume"]').click();
  await page.waitForTimeout(250);
  check('resume returns to play', !(await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__())).paused);

  await page.evaluate(() => window.__HOMTI_TEST__.endMatch());
  await page.waitForTimeout(350);
  check('fulltime opens results and statistics', (await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__())).state === 'fulltime' && await page.locator('#fulltime').evaluate((element) => element.classList.contains('active')));
  check('results contain five statistical rows', await page.locator('#match-stats .stat-row').count() === 5);
  check('match goals are recorded exactly once', await page.evaluate(() => window.__HOMTI_GAME__.profile.goals === 1 && window.__HOMTI_GAME__.profile.matches === 1));
  await page.screenshot({ path: path.join(output, '06-fulltime.png') });
  await page.locator('#fulltime [data-action="rematch"]').click();
  await page.waitForTimeout(300);
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('rematch resets score and starts a new countdown', diagnostics.mode === 'match' && diagnostics.score.every((score) => score === 0) && ['countdown', 'playing'].includes(diagnostics.state));
  await page.evaluate(() => window.__HOMTI_TEST__.skipCountdown());
  await page.locator('#hud-pause').click();
  await page.locator('#pause [data-action="quit"]').click();
  await page.waitForTimeout(400);
  check('quit returns to live menu', (await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__())).mode === 'demo');

  await page.evaluate(() => { window.__HOMTI_OLD_VIEWS__ = window.__HOMTI_GAME__.views; });
  await page.locator('#menu [data-action="quick"]').click();
  await page.locator('#setup-formation').selectOption('4-3-3');
  await page.locator('#setup [data-action="start-match"]').click();
  await page.waitForFunction(() => window.__HOMTI_DIAGNOSTICS__().players === 22, null, { timeout: 8000 });
  diagnostics = await page.evaluate(() => window.__HOMTI_DIAGNOSTICS__());
  check('formation selector rebuilds real mirrored 11-a-side views', diagnostics.players === 22 && diagnostics.teamCounts.every((count) => count === 11) && diagnostics.simulation.formation === '4-3-3' && await page.evaluate(() => window.__HOMTI_GAME__.views.length === 22 && window.__HOMTI_OLD_VIEWS__.every((view) => view.root.parent === null) && window.__HOMTI_GAME__.views.every((view) => !window.__HOMTI_OLD_VIEWS__.includes(view))), { players: diagnostics.players, teamCounts: diagnostics.teamCounts, formation: diagnostics.simulation.formation });
  await page.evaluate(() => { window.__HOMTI_GAME__.updateSettings({ formation: '5v5' }); window.__HOMTI_GAME__.quitToMenu(); });
  await page.waitForTimeout(300);

  // Real DOM input regression: an isolated passing lane isolates the control
  // path without replacing the button/keyboard events under test.
  await page.locator('#menu [data-action="quick"]').click();
  await page.locator('#setup [data-action="start-match"]').click();
  await page.waitForFunction(() => window.__HOMTI_DIAGNOSTICS__().players === 10, null, { timeout: 8000 });
  await page.evaluate(() => window.__HOMTI_TEST__.skipCountdown());
  await page.evaluate(() => {
    const game = window.__HOMTI_GAME__;
    const match = game.match;
    const passer = match.players.find((player) => player.team === match.userTeam && player.role === 'MID');
    const receiver = match.players.find((player) => player.team === match.userTeam && player.role === 'FWD');
    const switchMate = match.players.find((player) => player.team === match.userTeam && player.role === 'DEF');
    const squad = match.players.filter((player) => player.team === match.userTeam).sort((a, b) => a.index - b.index);
    window.__HOMTI_CONTROL_IDS__ = { passer: passer.id, receiver: receiver.id, switchMate: switchMate.id,
      goalkeeper: squad[0].id, squad: squad.map((player) => player.id) };
    // Freeze only AI decisions. The real AI.update still routes the selected
    // player through _controlled and the real movement/contact/ball pipeline.
    match.ai._decide = () => {};
    match.controlHistory = [];
    for (const player of match.players) {
      if ([passer, receiver, switchMate].includes(player)) continue;
      player.fall = 1; player.recovering = Infinity; player.position.set(15, 0, 20);
      player.desired.set(0, 0, 0); player.velocity.set(0, 0, 0);
    }
    passer.position.set(0, 0, 0); passer.velocity.set(0, 0, 0); passer.desired.set(0, 0, 0); passer.facing = 0; passer.action = null; passer.fall = 0; passer.recovering = 0;
    receiver.position.set(0, 0, 8); receiver.velocity.set(0, 0, 0); receiver.desired.set(0, 0, 0); receiver.fall = 0; receiver.recovering = 0;
    switchMate.position.set(0, 0, 13); switchMate.velocity.set(0, 0, 0); switchMate.desired.set(0, 0, 0); switchMate.fall = 0; switchMate.recovering = 0;
    match.controlledId = passer.id;
    match.ball.reset(0, 0.45); match.ballOwner = passer; match.possessionTeam = match.userTeam;
    game.input.clear();
  });

  // Real Chromium touch events: movement and sprint must work simultaneously
  // through independent pointers, as they do with two thumbs on a phone.
  const cdp = await context.newCDPSession(page);
  const touchStick = await page.locator('#joystick').boundingBox();
  const touchSprint = await page.locator('[data-control="sprint"]').boundingBox();
  const stickCenter = { x: touchStick.x + touchStick.width / 2, y: touchStick.y + touchStick.height / 2, id: 11 };
  const sprintCenter = { x: touchSprint.x + touchSprint.width / 2, y: touchSprint.y + touchSprint.height / 2, id: 12 };
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [stickCenter, sprintCenter] });
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [
    { ...stickCenter, y: touchStick.y + 6 }, sprintCenter,
  ] });
  await page.waitForTimeout(450);
  const multiTouch = await page.evaluate(() => {
    const game = window.__HOMTI_GAME__;
    return { moveX: game.match.input.moveX, moveZ: game.match.input.moveZ,
      sprint: game.match.input.sprint, controlledId: game.match.controlledId,
      joystickId: game.input.joystick.id, sprintPointer: document.querySelector('[data-control="sprint"]')._activePointer };
  });
  check('two real touch pointers move and sprint at the same time', multiTouch.moveZ > 0.25 && multiTouch.sprint
    && multiTouch.controlledId === await page.evaluate(() => window.__HOMTI_CONTROL_IDS__.passer)
    && multiTouch.joystickId !== null && multiTouch.sprintPointer != null, multiTouch);
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
  await page.waitForTimeout(180);
  const touchReleased = await page.evaluate(() => {
    const game = window.__HOMTI_GAME__;
    return { moveX: game.input.touch.moveX, moveZ: game.input.touch.moveZ,
      sprint: game.input.touch.sprint, joystickId: game.input.joystick.id,
      sprintPointer: document.querySelector('[data-control="sprint"]')._activePointer };
  });
  check('touch release clears movement and held buttons without sticking', touchReleased.moveX === 0 && touchReleased.moveZ === 0
    && !touchReleased.sprint && touchReleased.joystickId === null && touchReleased.sprintPointer == null, touchReleased);

  // Restore the isolated passing lane after the real multi-touch exercise.
  await page.evaluate(() => {
    const game = window.__HOMTI_GAME__;
    const match = game.match;
    const passer = match.players.find((player) => player.id === window.__HOMTI_CONTROL_IDS__.passer);
    const receiver = match.players.find((player) => player.id === window.__HOMTI_CONTROL_IDS__.receiver);
    passer.position.set(0, 0, 0); passer.velocity.set(0, 0, 0); passer.desired.set(0, 0, 0); passer.action = null; passer.charge = null;
    receiver.position.set(0, 0, 8); receiver.velocity.set(0, 0, 0); receiver.desired.set(0, 0, 0);
    match.controlledId = passer.id; match.controlHistory = [];
    match.ball.reset(0, 0.45); match.ballOwner = passer; match.possessionTeam = match.userTeam;
    game.input.clear();
  });
  await page.locator('[data-control="pass"]').click();
  await page.waitForFunction(() => {
    const match = window.__HOMTI_GAME__.match;
    return match.stats[match.userTeam].passes >= 1;
  }, null, { timeout: 6000 });
  const passControl = await page.evaluate(() => {
    const match = window.__HOMTI_GAME__.match;
    return { controlledId: match.controlledId, expected: window.__HOMTI_CONTROL_IDS__.passer,
      passes: match.stats[match.userTeam].passes, history: match.controlHistory };
  });
  check('real pass button never switches control without a switch press', passControl.controlledId === passControl.expected
    && passControl.passes >= 1 && passControl.history.length === 0, passControl);
  await page.evaluate(() => {
    const match = window.__HOMTI_GAME__.match;
    const passer = match.players.find((player) => player.id === window.__HOMTI_CONTROL_IDS__.passer);
    match.ball.reset(passer.position.x, passer.position.z + 0.45); match.ballOwner = passer;
  });
  await page.waitForTimeout(700);
  check('possession cannot steal a manual selection in the live browser loop', await page.evaluate(() => window.__HOMTI_GAME__.match.controlledId === window.__HOMTI_CONTROL_IDS__.passer));

  await page.locator('[data-control="switch"]').click();
  await page.waitForFunction(() => window.__HOMTI_GAME__.match.controlledId === window.__HOMTI_CONTROL_IDS__.receiver, null, { timeout: 4000 });
  check('real switch button cycles in fixed squad order', await page.evaluate(() => {
    const match = window.__HOMTI_GAME__.match;
    return match.controlledId === window.__HOMTI_CONTROL_IDS__.receiver
      && match.controlHistory.at(-1)?.reason === 'cycle';
  }));

  check('squad bar exposes all five user players', await page.locator('#squad-buttons [data-action="select-player"]').count() === 5);
  check('large squad labels match number keys while small labels retain shirt numbers', await page.evaluate(() => {
    const buttons = [...document.querySelectorAll('#squad-buttons [data-action="select-player"]')];
    return buttons.every((button, index) => button.querySelector('b')?.textContent === String(index + 1)
      && button.querySelector('small')?.textContent.includes('·')
      && button.dataset.playerId === String(window.__HOMTI_CONTROL_IDS__.squad[index]));
  }));
  await page.locator('#squad-buttons [data-player-index="0"]').click();
  await page.waitForFunction(() => window.__HOMTI_GAME__.match.controlledId === window.__HOMTI_CONTROL_IDS__.goalkeeper, null, { timeout: 4000 });
  await page.waitForFunction(() => {
    const match = window.__HOMTI_GAME__.match;
    return document.querySelector('#squad-buttons .squad-player.selected')?.dataset.playerId === String(match.controlledId);
  }, null, { timeout: 4000 });
  const directDebug = await page.evaluate(() => {
    const match = window.__HOMTI_GAME__.match;
    const selected = document.querySelector('#squad-buttons .squad-player.selected');
    return { controlledId: match.controlledId, expected: window.__HOMTI_CONTROL_IDS__.goalkeeper,
      history: match.controlHistory, selectedId: selected?.dataset.playerId,
      pressed: selected?.getAttribute('aria-pressed') };
  });
  check('direct squad button selects the goalkeeper explicitly', directDebug.controlledId === directDebug.expected
    && directDebug.history.at(-1)?.reason === 'direct'
    && directDebug.selectedId === String(directDebug.controlledId) && directDebug.pressed === 'true', directDebug);
  await page.locator('[data-control="switch"]').click();
  await page.waitForFunction(() => window.__HOMTI_GAME__.match.controlledId === window.__HOMTI_CONTROL_IDS__.switchMate, null, { timeout: 4000 });
  check('cycling from GK continues to the next fixed-order player', await page.evaluate(() => window.__HOMTI_GAME__.match.controlledId === window.__HOMTI_CONTROL_IDS__.switchMate));
  await page.keyboard.press('Digit4');
  await page.waitForFunction(() => window.__HOMTI_GAME__.match.controlledId === window.__HOMTI_CONTROL_IDS__.passer, null, { timeout: 4000 });
  check('number key directly selects the corresponding squad player', await page.evaluate(() => window.__HOMTI_GAME__.match.controlHistory.at(-1)?.reason === 'keyboard'));

  // Verify movement after a direct change, not only for the initial player.
  await page.locator('#squad-buttons [data-player-index="4"]').click();
  await page.waitForFunction(() => window.__HOMTI_GAME__.match.controlledId === window.__HOMTI_CONTROL_IDS__.receiver, null, { timeout: 4000 });
  await page.evaluate(() => {
    const game = window.__HOMTI_GAME__;
    const match = game.match;
    const receiver = match.players.find((player) => player.id === window.__HOMTI_CONTROL_IDS__.receiver);
    receiver.position.set(0, 0, 8); receiver.velocity.set(0, 0, 0); receiver.desired.set(0, 0, 0);
    match.ball.reset(10, 10); match.ballOwner = null; match.possessionTeam = null;
    game.input.clear();
  });
  const beforeSelectedMove = await page.evaluate(() => window.__HOMTI_TEST__.snapshot());
  const selectedStick = await page.locator('#joystick').boundingBox();
  await page.mouse.move(selectedStick.x + selectedStick.width / 2, selectedStick.y + selectedStick.height / 2);
  await page.mouse.down();
  await page.mouse.move(selectedStick.x + selectedStick.width / 2, selectedStick.y + 5, { steps: 5 });
  await page.waitForTimeout(550);
  await page.mouse.up();
  const afterSelectedMove = await page.evaluate(() => window.__HOMTI_TEST__.snapshot());
  const selectedBefore = beforeSelectedMove.players.find((player) => player.id === beforeSelectedMove.controlledId);
  const selectedAfter = afterSelectedMove.players.find((player) => player.id === afterSelectedMove.controlledId);
  const selectedMoved = Math.hypot(selectedAfter.x - selectedBefore.x, selectedAfter.z - selectedBefore.z);
  check('a directly selected player responds to the real joystick immediately', afterSelectedMove.controlledId === beforeSelectedMove.controlledId && selectedMoved > 0.05, { selectedMoved });

  // Phone-sized landscape: every direct-selection target must be visible and
  // actually hit-testable, not merely present in the DOM underneath another HUD.
  await page.setViewportSize({ width: 667, height: 375 });
  await page.waitForTimeout(350);
  await page.screenshot({ path: path.join(output, '08-mobile-match-controls.png') });
  const mobileLayout = await page.evaluate(() => {
    const rect = (element) => {
      const box = element.getBoundingClientRect();
      return { left: box.left, top: box.top, right: box.right, bottom: box.bottom, width: box.width, height: box.height,
        hit: document.elementFromPoint(box.left + box.width / 2, box.top + box.height / 2)?.closest('[data-action="select-player"],[data-control],#joystick') === element };
    };
    return {
      viewport: [innerWidth, innerHeight],
      squad: [...document.querySelectorAll('#squad-buttons [data-action="select-player"]')].map(rect),
      controls: ['#joystick', '[data-control="pass"]', '[data-control="switch"]', '[data-control="shoot"]']
        .map((selector) => ({ selector, ...rect(document.querySelector(selector)) })),
    };
  });
  const inside = (box) => box.left >= 0 && box.top >= 0 && box.right <= mobileLayout.viewport[0] && box.bottom <= mobileLayout.viewport[1];
  check('phone landscape exposes five hit-testable 44px squad buttons', mobileLayout.squad.length === 5
    && mobileLayout.squad.every((box) => inside(box) && box.width >= 44 && box.height >= 44 && box.hit), mobileLayout.squad);
  check('phone landscape movement and action controls are visible and hit-testable', mobileLayout.controls.every((box) => inside(box) && box.hit), mobileLayout.controls);

  const mobileMate = await page.locator('#squad-buttons [data-player-index="1"]').boundingBox();
  const mobileTouch = { x: mobileMate.x + mobileMate.width / 2, y: mobileMate.y + mobileMate.height / 2, id: 21 };
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [mobileTouch] });
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
  await page.waitForFunction(() => window.__HOMTI_GAME__.match.controlledId === window.__HOMTI_CONTROL_IDS__.switchMate, null, { timeout: 4000 });
  check('a real phone-sized touch directly selects the requested teammate', await page.evaluate(() => {
    const match = window.__HOMTI_GAME__.match;
    return match.controlledId === window.__HOMTI_CONTROL_IDS__.switchMate && match.controlHistory.at(-1)?.reason === 'direct';
  }));
  await page.evaluate(() => {
    const game = window.__HOMTI_GAME__;
    const mate = game.match.controlledPlayer;
    mate.position.set(0, 0, 13); mate.velocity.set(0, 0, 0); mate.desired.set(0, 0, 0);
    game.match.ball.reset(10, 10); game.match.ballOwner = null; game.match.possessionTeam = null;
    game.input.clear();
    window.__HOMTI_MOBILE_MOVE_FROM__ = { x: mate.position.x, z: mate.position.z, id: mate.id };
  });
  const mobileStick = await page.locator('#joystick').boundingBox();
  const mobileStickCenter = { x: mobileStick.x + mobileStick.width / 2, y: mobileStick.y + mobileStick.height / 2, id: 22 };
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [mobileStickCenter] });
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ ...mobileStickCenter, y: mobileStick.y + 5 }] });
  await page.waitForFunction(() => {
    const game = window.__HOMTI_GAME__;
    const from = window.__HOMTI_MOBILE_MOVE_FROM__;
    const player = game.match.players.find((entry) => entry.id === from.id);
    return game.match.controlledId === from.id && Math.hypot(player.position.x - from.x, player.position.z - from.z) > 0.05;
  }, null, { timeout: 5000 });
  await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
  check('the phone-sized touch-selected teammate moves under the real joystick', await page.evaluate(() => {
    const game = window.__HOMTI_GAME__;
    const from = window.__HOMTI_MOBILE_MOVE_FROM__;
    const player = game.match.players.find((entry) => entry.id === from.id);
    return game.match.controlledId === from.id && Math.hypot(player.position.x - from.x, player.position.z - from.z) > 0.05;
  }));

  await page.setViewportSize({ width: 390, height: 844 });
  await page.waitForTimeout(250);
  check('portrait in-match rotate notice is visible', await page.locator('#rotate-notice').isVisible());
  await page.locator('#rotate-notice [data-action="dismiss-rotate"]').click();
  check('rotate notice dismiss button works through UI delegation', await page.evaluate(() => document.body.classList.contains('rotate-dismissed')) && !(await page.locator('#rotate-notice').isVisible()));
  await page.setViewportSize({ width: 844, height: 390 });

  // Real pointer input must agree with the rendered camera, not merely move
  // some distance in an arbitrary world direction. Isolate only AI decisions;
  // the selected player still goes through InputController and Match.fixedUpdate.
  for (const team of [0, 1]) {
    await page.evaluate((userTeam) => {
      window.__HOMTI_TEST__.start('training', userTeam);
      window.__HOMTI_TEST__.skipCountdown();
      const game = window.__HOMTI_GAME__;
      const match = game.match;
      match.ai._decide = () => {};
      match.goalkeeper.update = () => {};
      game.cameraDirector.mode = 'close';
      for (const player of match.players) {
        if (player.id === match.controlledId) continue;
        player.position.set(20, 0, 20); player.velocity.set(0, 0, 0); player.desired.set(0, 0, 0);
        player.fall = 1; player.recovering = Infinity; player.action = null;
      }
    }, team);
    for (const direction of [-1, 1]) {
      await page.evaluate(() => {
        const game = window.__HOMTI_GAME__;
        const match = game.match;
        const player = match.controlledPlayer;
        player.position.set(0, 0, 0); player.velocity.set(0, 0, 0); player.desired.set(0, 0, 0);
        player.action = null; player.charge = null; player.fall = 0; player.recovering = 0;
        match.ball.reset(10, 10); match.ballOwner = null; match.possessionTeam = null;
        game.input.clear(); game.cameraDirector.prepareForMatch();
      });
      // Software rendering can exceed a fixed wall-clock wait. Sample the
      // camera basis only after this team's requested cut has really rendered.
      await page.waitForFunction(() => !window.__HOMTI_GAME__.cameraDirector.snapNext, null, { timeout: 8000 });
      await page.evaluate(() => {
        const game = window.__HOMTI_GAME__;
        const player = game.match.controlledPlayer;
        game.camera.updateMatrixWorld();
        const elements = game.camera.matrixWorld.elements;
        const length = Math.hypot(elements[0], elements[2]) || 1;
        window.__HOMTI_DIRECTION_FROM__ = {
          id: player.id, x: player.position.x, z: player.position.z,
          rightX: elements[0] / length, rightZ: elements[2] / length,
        };
      });
      const directionStick = await page.locator('#joystick').boundingBox();
      const centerX = directionStick.x + directionStick.width / 2;
      const centerY = directionStick.y + directionStick.height / 2;
      await page.mouse.move(centerX, centerY);
      await page.mouse.down();
      await page.mouse.move(centerX + direction * directionStick.width * 0.3, centerY, { steps: 4 });
      await page.waitForTimeout(450);
      const directionResult = await page.evaluate(() => {
        const game = window.__HOMTI_GAME__;
        const from = window.__HOMTI_DIRECTION_FROM__;
        const player = game.match.players.find((entry) => entry.id === from.id);
        const dx = player.position.x - from.x;
        const dz = player.position.z - from.z;
        return {
          selectedId: from.id,
          controlledId: game.match.controlledId,
          inputX: game.match.input.moveX,
          desired: player.desired.x * from.rightX + player.desired.z * from.rightZ,
          displacement: dx * from.rightX + dz * from.rightZ,
        };
      });
      await page.mouse.up();
      const name = direction < 0 ? 'left' : 'right';
      check(`real joystick screen-${name} is correct for team ${team}`, directionResult.controlledId === directionResult.selectedId
        && directionResult.inputX * direction > 0.2 && directionResult.desired * direction > 0
        && directionResult.displacement * direction > 0.03, { team, direction: name, ...directionResult });
    }
  }

  // Verify the rendered model as well as authoritative facing. A reversal may
  // turn through 180 degrees once, but must never accumulate continuous spin.
  for (const team of [0, 1]) {
    await page.evaluate((userTeam) => {
      window.__HOMTI_TEST__.start('training', userTeam);
      window.__HOMTI_TEST__.skipCountdown();
      const game = window.__HOMTI_GAME__;
      const match = game.match;
      const player = match.controlledPlayer;
      match.ai._decide = () => {};
      match.goalkeeper.update = () => {};
      for (const other of match.players) {
        if (other === player) continue;
        other.position.set(20, 0, 20); other.velocity.set(0, 0, 0); other.desired.set(0, 0, 0);
        other.fall = 1; other.recovering = Infinity; other.action = null;
      }
      player.position.set(0, 0, 0); player.velocity.set(0, 0, 0); player.desired.set(0, 0, 0);
      player.facing = userTeam === 0 ? 0 : Math.PI; player.action = null; player.charge = null;
      player.fall = 0; player.recovering = 0;
      const forwardZ = userTeam === 0 ? 0.45 : -0.45;
      match.ball.reset(0, forwardZ); match.ballOwner = player; match.possessionTeam = userTeam;
      game.input.clear(); game.renderInterpolator.sync(match); game.cameraDirector.prepareForMatch();
      window.__HOMTI_REVERSAL__ = { id: player.id, target: userTeam === 0 ? Math.PI : 0 };
    }, team);
    const reversalStick = await page.locator('#joystick').boundingBox();
    const reversalX = reversalStick.x + reversalStick.width / 2;
    const reversalCenterY = reversalStick.y + reversalStick.height / 2;
    await page.mouse.move(reversalX, reversalCenterY);
    await page.mouse.down();
    await page.mouse.move(reversalX, reversalStick.y + 5, { steps: 4 });
    await page.waitForTimeout(450);
    await page.evaluate(() => {
      const game = window.__HOMTI_GAME__;
      const match = game.match;
      const from = window.__HOMTI_REVERSAL__;
      const player = match.players.find((entry) => entry.id === from.id);
      const view = game.views[match.players.indexOf(player)];
      const probe = { rootTravel: 0, visualTravel: 0, lastRoot: view.root.rotation.y, lastVisual: view.visual.rotation.y, timer: null };
      const delta = (fromAngle, toAngle) => Math.atan2(Math.sin(toAngle - fromAngle), Math.cos(toAngle - fromAngle));
      probe.timer = setInterval(() => {
        const root = view.root.rotation.y;
        const visual = view.visual.rotation.y;
        probe.rootTravel += Math.abs(delta(probe.lastRoot, root));
        probe.visualTravel += Math.abs(delta(probe.lastVisual, visual));
        probe.lastRoot = root; probe.lastVisual = visual;
      }, 8);
      window.__HOMTI_YAW_PROBE__ = probe;
    });
    await page.mouse.move(reversalX, reversalStick.y + reversalStick.height - 5, { steps: 4 });
    await page.waitForFunction(() => {
      const game = window.__HOMTI_GAME__;
      const from = window.__HOMTI_REVERSAL__;
      const player = game.match.players.find((entry) => entry.id === from.id);
      return Math.abs(Math.atan2(Math.sin(player.facing - from.target), Math.cos(player.facing - from.target))) < 0.06;
    }, null, { timeout: 8000 });
    await page.waitForTimeout(100);
    const yaw = await page.evaluate(() => {
      const probe = window.__HOMTI_YAW_PROBE__;
      clearInterval(probe.timer);
      const game = window.__HOMTI_GAME__;
      return { rootTravel: probe.rootTravel, visualTravel: probe.visualTravel, controlledId: game.match.controlledId, selectedId: window.__HOMTI_REVERSAL__.id };
    });
    await page.mouse.up();
    check(`rendered model makes one bounded 180-degree reversal for team ${team}`, yaw.controlledId === yaw.selectedId
      && yaw.rootTravel >= Math.PI - 0.25 && yaw.rootTravel <= Math.PI + 0.20 && yaw.visualTravel < 0.02,
    { team, ...yaw, rootDegrees: yaw.rootTravel * 180 / Math.PI, visualDegrees: yaw.visualTravel * 180 / Math.PI });
  }

  await page.evaluate(() => window.__HOMTI_GAME__.quitToMenu());
  await page.waitForTimeout(300);

  // Mobile viewport verifies responsive layout and minimum control hit boxes.
  await page.setViewportSize({ width: 844, height: 390 });
  await page.waitForTimeout(400);
  await page.screenshot({ path: path.join(output, '07-mobile-menu.png') });
  const canvasSize = await page.locator('#game-canvas').boundingBox();
  check('landscape mobile canvas fills viewport', Math.abs(canvasSize.width - 844) < 2 && Math.abs(canvasSize.height - 390) < 2, canvasSize);
  const smallTargets = await page.evaluate(() => [...document.querySelectorAll('#menu button')].filter((button) => {
    const rect = button.getBoundingClientRect();
    return rect.width > 0 && rect.height > 0 && (rect.width < 44 || rect.height < 44);
  }).map((button) => ({ action: button.dataset.action, width: button.getBoundingClientRect().width, height: button.getBoundingClientRect().height })));
  check('visible menu touch targets are at least 44px', smallTargets.length === 0, smallTargets);

  const relevantErrors = report.consoleErrors.filter((message) => !message.includes('speechSynthesis') && !message.includes('AudioContext'));
  check('no browser runtime errors', report.pageErrors.length === 0, report.pageErrors);
  check('no failed local asset requests', report.failedRequests.length === 0, report.failedRequests);
  check('no WebGL/shader/loader console errors', relevantErrors.length === 0, relevantErrors);
  report.passed = true;
} catch (error) {
  report.passed = false;
  report.error = error.stack || error.message;
  console.error(error);
  process.exitCode = 1;
} finally {
  await writeFile(path.join(output, 'browser-report.json'), JSON.stringify(report, null, 2));
  if (browser) await browser.close();
  if (server) server.kill('SIGTERM');
  console.log(`Browser report: ${path.relative(root, path.join(output, 'browser-report.json'))}`);
}
