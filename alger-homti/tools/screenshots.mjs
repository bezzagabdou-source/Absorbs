#!/usr/bin/env node
/**
 * Captures the title screen and several gameplay views with real WebGL.
 * Runs in CI (and locally when Chromium's NSS deps are present).
 */
import { launch } from './browser.mjs';
import { mkdir, writeFile } from 'node:fs/promises';
import { createServer } from 'node:http';
import { readFile, stat } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
const dist = path.resolve(here, '..', 'dist');
const shots = path.resolve(here, '..', 'build', 'shots');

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

// Stand in the middle of the cross streets (never inside a block) so every
// shot looks down an avenue instead of through a wall.
const CAMS = [
  { name: '01-title', kind: 'menu' },
  { name: '02-street', kind: 'play', x: -96, z: -8, yaw: Math.PI * 1.5, pitch: 0.13 },
  { name: '03-casbah', kind: 'play', x: 88, z: -2, yaw: -Math.PI * 0.5, pitch: 0.16 },
  { name: '04-maqam', kind: 'play', x: -176, z: 120, yaw: Math.PI, pitch: 0.14,
    abs: true, eye: [-176, 86, 310], look: [-176, 84, 182], fov: 42 },
  { name: '05-cafe', kind: 'play', x: -118, z: 42, yaw: -0.72, pitch: 0.16,
    abs: true, eye: [-122, 20, 52], look: [-104, 12, 22], fov: 60 },
  { name: '06-souk', kind: 'play', x: -26, z: 54, yaw: 0.0, pitch: 0.19,
    abs: true, eye: [-26, 20, 40], look: [-26, 13.5, 14], fov: 62 },
  { name: '07-drive', kind: 'drive', x: -64, z: 40 },
  { name: '08-settings', kind: 'settings' },
];

async function main() {
  await mkdir(shots, { recursive: true });
  const server = await serve();
  const port = server.address().port;
  const browser = await launch();
  const page = await browser.newPage();
  page.on('console', (m) => console.log('[page]', m.text()));
  page.on('pageerror', (e) => console.log('[pageerror]', e.message));
  await page.goto(`http://127.0.0.1:${port}/index.html?q=low`, { waitUntil: 'load' });
  await page.evaluateOnNewDocument(() => {});

  // wait for boot
  await page.waitForFunction('window.__ALGER_READY === true || window.__ALGER_ERROR', { timeout: 240000 });
  const err = await page.evaluate(() => window.__ALGER_ERROR || null);
  if (err) {
    console.log('BOOT ERROR:\n', err);
    await page.screenshot({ path: path.join(shots, '00-error.png') });
    await browser.close();
    server.close();
    process.exit(1);
  }
  const info = await page.evaluate(() => ({
    calls: window.__ALGER.engine.renderer.info.render.calls,
    tris: window.__ALGER.engine.renderer.info.render.triangles,
    preset: window.__ALGER.preset.tier,
    gl: (() => {
      const gl = window.__ALGER.engine.renderer.getContext();
      const ext = gl.getExtension('WEBGL_debug_renderer_info');
      return ext ? gl.getParameter(ext.UNMASKED_RENDERER_WEBGL) : gl.getParameter(gl.RENDERER);
    })(),
  }));
  console.log('boot ok:', info);

  for (const cam of CAMS) {
    await page.evaluate((c) => {
      const g = window.__ALGER;
      if (c.kind === 'menu') {
        g.state = 'menu';
        g.hud.showMenu();
        return;
      }
      if (c.kind === 'orbit') {
        // cinematic menu camera, framed on the memorial
        g.hud.showHUD();
        g.state = 'menu';
        g.menuCam.t = c.t ?? 0.6;
        return;
      }
      g.hud.showHUD();
      g.state = 'playing';
      g.paused = true;
      g.hud.setPaused(false);
      if (c.kind === 'drive') {
        const v = g.vehicles.find((x) => x.type === 'tmax');
        if (v) {
          v.position.set(c.x, g.player.position.y, c.z);
          g.player.mount(v);
          v.speed = 8;
          g.player.cameraYaw = 2.9;
        }
      } else if (g.player.vehicle) {
        g.player.dismount();
      }
      if (c.x !== undefined) g.player.teleport(c.x, c.z, c.yaw ?? 0);
      g.player.cameraYaw = c.yaw ?? 2.4;
      g.player.cameraPitch = c.pitch ?? 0.12;
      // snap the follow-cam (otherwise the lerp leaves it at the old spot)
      if (!c.eye) for (let i = 0; i < 6; i++) g.player.applyCamera(g.camera, 1);
    }, cam);
    await new Promise((r) => setTimeout(r, 2600));
    // optional free camera for landmark shots (the follow cam can't frame a
    // 46 m monument from street level)
    if (cam.eye) {
      await page.evaluate((c) => {
        const g = window.__ALGER;
        // eye height is given as "metres above the terrain at that spot"
        g.player.teleport(c.eye[0], c.eye[2], g.player.heading);
        // eye[1] is metres above the terrain unless the shot asks for an
        // absolute altitude (c.abs)
        const ey = c.abs ? c.eye[1] : g.player.position.y + c.eye[1];
        g.camera.position.set(c.eye[0], ey, c.eye[2]);
        g.camera.lookAt(c.look[0], c.look[1], c.look[2]);
        g.camera.fov = c.fov || 60;
        g.camera.updateProjectionMatrix();
        g.paused = true;
      }, cam);
    }
    await page.evaluate((c) => {
      const g = window.__ALGER;
      if (c.kind === 'settings') g.hud.openSettings();
      if (c.kind === 'menu' && g.hud.logo) g.hud.logo.render(0.016, 1);
    }, cam);
    await new Promise((r) => setTimeout(r, 1400));
    await page.screenshot({ path: path.join(shots, `${cam.name}.png`) });
    console.log('shot', cam.name);
    await page.evaluate(() => window.__ALGER.hud.settingsEl.classList.add('hidden'));
  }

  // runtime error report
  const errors = await page.evaluate(() => window.__ALGER_ERRORS || []);
  if (errors.length) console.log('runtime errors:', errors);
  await browser.close();
  server.close();
  console.log('screenshots →', shots);
}

main().catch(async (e) => {
  console.error(e);
  process.exit(1);
});
