#!/usr/bin/env node
/**
 * Headless smoke test: boots the game for real in Chromium, exercises the
 * render path, walks the hero, drives the TMAX, toggles quality, and fails the
 * build on any uncaught error.
 */
import { launch } from './browser.mjs';
import { createServer } from 'node:http';
import { readFile, stat } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { mkdir } from 'node:fs/promises';

const here = path.dirname(fileURLToPath(import.meta.url));
const dist = path.resolve(here, '..', 'dist');
const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.woff2': 'font/woff2',
  '.png': 'image/png',
  '.webmanifest': 'application/manifest+json',
};

function serve() {
  const server = createServer(async (req, res) => {
    try {
      let p = decodeURIComponent((req.url || '/').split('?')[0]);
      if (p === '/') p = '/index.html';
      const file = path.join(dist, p);
      await stat(file);
      res.writeHead(200, { 'Content-Type': MIME[path.extname(file)] || 'application/octet-stream' });
      res.end(await readFile(file));
    } catch {
      res.writeHead(404);
      res.end('nope');
    }
  });
  return new Promise((resolve) => server.listen(0, '127.0.0.1', () => resolve(server)));
}

const fail = (msg) => {
  console.error('❌ SMOKE FAIL:', msg);
  process.exit(1);
};

async function main() {
  const server = await serve();
  const port = server.address().port;
  const browser = await launch();
  const page = await browser.newPage();
  const errors = [];
  page.on('pageerror', (e) => errors.push(String(e.message || e)));
  page.on('console', (m) => {
    console.log('[page]', m.text());
    if (m.type() === 'error') errors.push(m.text());
  });

  await page.goto(`http://127.0.0.1:${port}/index.html?q=low`, { waitUntil: 'load' });
  await page.waitForFunction('window.__ALGER_READY === true || window.__ALGER_ERROR', { timeout: 300000 });

  const bootError = await page.evaluate(() => window.__ALGER_ERROR || null);
  if (bootError) return fail('boot error: ' + bootError);

  // 1. renderer sanity
  const info = await page.evaluate(() => {
    const g = window.__ALGER;
    return {
      calls: g.engine.renderer.info.render.calls,
      tris: g.engine.renderer.info.render.triangles,
      colliders: g.world.colliders.length,
      crowd: g.crowd.people.length,
      traffic: g.traffic.vehicles.length,
      preset: g.preset.tier,
      hasBloom: !!g.engine.composer,
      gl: (() => {
        const gl = g.engine.renderer.getContext();
        const ext = gl.getExtension('WEBGL_debug_renderer_info');
        return ext ? gl.getParameter(ext.UNMASKED_RENDERER_WEBGL) : 'n/a';
      })(),
    };
  });
  console.log('renderer:', info);
  if (!info.calls || info.calls < 5) return fail('nothing was drawn');
  if (info.calls > 900) return fail('draw calls too high for mobile: ' + info.calls);
  if (info.tris > 3_500_000) return fail('triangle budget blown: ' + info.tris);

  // 2. gameplay: start, settle, then walk
  await page.evaluate(() => window.__ALGER.startGame(false));
  await page.waitForFunction('window.__ALGER.state === "playing"', { timeout: 20000 });
  // software GL runs at a few fps: let the simulation settle before measuring
  await new Promise((r) => setTimeout(r, 4000));
  // walk from a known-clear spot on the avenue (spawn is covered by their own
  // assertions, the walk test should not depend on where the player starts)
  await page.evaluate(() => {
    const g = window.__ALGER;
    g.player.teleport(-96, -8, Math.PI * 0.5);
    g.player.cameraYaw = Math.PI * 1.5;
  });
  const start = await page.evaluate(() => ({ x: window.__ALGER.player.position.x, z: window.__ALGER.player.position.z }));
  await page.evaluate(() => {
    const g = window.__ALGER;
    g.input.keys.add('w');
    g.input.keys.add('shift');
  });
  await new Promise((r) => setTimeout(r, 6000));
  const moved = await page.evaluate(() => ({ x: window.__ALGER.player.position.x, z: window.__ALGER.player.position.z }));
  const dist = Math.hypot(moved.x - start.x, moved.z - start.z);
  console.log('walked', dist.toFixed(2), 'm');
  if (dist < 1.5) return fail('player did not move');

  // 3. cigarette + knife
  const smoke = await page.evaluate(() => {
    const g = window.__ALGER;
    g.input.keys.clear();
    g.doSmoke();
    return { cigarette: g.player.cigarette, visible: g.player.props.cig.visible };
  });
  if (!smoke.cigarette || !smoke.visible) return fail('cigarette did not activate');
  const knife = await page.evaluate(() => {
    const g = window.__ALGER;
    g.doWeapon('knife');
    g.player.attack();
    return { weapon: g.player.weapon, visible: g.player.props.knife.visible };
  });
  if (knife.weapon !== 'knife') return fail('knife did not equip');

  // 4. vehicles: mount + drive
  const drive = await page.evaluate(async () => {
    const g = window.__ALGER;
    const v = g.vehicles.find((x) => x.type === 'tmax');
    g.player.teleport(v.position.x + 1.5, v.position.z, v.heading);
    g.nearby = { kind: 'vehicle', v };
    g.doAction();
    const mounted = !!g.player.vehicle;
    const before = { x: v.position.x, z: v.position.z };
    g.input.stickVec.y = -1;
    g.input.stickVec.x = 0.35;
    // a couple of real seconds is only ~2 frames on SwiftShader
    await new Promise((r) => setTimeout(r, 6000));
    g.input.stickVec.y = 0;
    return { mounted, moved: Math.hypot(v.position.x - before.x, v.position.z - before.z), speed: v.speed };
  });
  console.log('vehicle:', drive);
  if (!drive.mounted) return fail('could not mount vehicle');
  if (drive.moved < 1.5) return fail('vehicle did not move');

  // 5. quality switching rebuilds the renderer
  for (const q of ['low', 'medium', 'high', 'ultra']) {
    const ok = await page.evaluate((q) => {
      const g = window.__ALGER;
      g.setQuality(q);
      return g.preset.tier === q && !!g.engine.renderer;
    }, q);
    if (!ok) return fail('quality switch failed for ' + q);
    await new Promise((r) => setTimeout(r, 350));
  }
  console.log('quality tiers ok');

  // 6. frames actually advance
  const fps = await page.evaluate(async () => {
    const g = window.__ALGER;
    let frames = 0;
    const start = performance.now();
    await new Promise((resolve) => {
      const tick = () => {
        frames++;
        if (performance.now() - start > 3000) resolve();
        else requestAnimationFrame(tick);
      };
      requestAnimationFrame(tick);
    });
    return (frames / (performance.now() - start)) * 1000;
  });
  console.log('loop fps (software GL):', fps.toFixed(1));
  // SwiftShader lands anywhere between 0.5 and 3 fps depending on CI load, so
  // only assert that the loop is alive at all (a real stall gives 0 frames).
  if (!(fps > 0.15)) return fail('render loop stalled');

  // 7. screenshots for the release notes
  const shotDir = path.resolve(here, '..', 'build', 'shots');
  await mkdir(shotDir, { recursive: true });
  await page.setViewport({ width: 960, height: 540 });
  await page.evaluate(() => {
    const g = window.__ALGER;
    g.player.dismount();
    g.setQuality('high');
    g.player.teleport(-96, -8, Math.PI * 0.5);
    g.player.cameraYaw = Math.PI * 1.5;
    g.player.cameraPitch = 0.14;
    for (let i = 0; i < 6; i++) g.player.applyCamera(g.camera, 1);
    g.hud.showHUD();
  });
  await new Promise((r) => setTimeout(r, 1800));
  await page.screenshot({ path: path.join(shotDir, 'gameplay-street.png') });

  if (errors.length) {
    console.log('runtime console errors:', errors.slice(0, 10));
    return fail(errors[0]);
  }
  console.log('✅ SMOKE PASS');
  await browser.close();
  server.close();
  process.exit(0);
}

main().catch((e) => fail(e?.message || String(e)));
