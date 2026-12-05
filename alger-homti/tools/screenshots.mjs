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
  { name: '04-maqam', kind: 'play', x: -150, z: 150, yaw: 2.2, pitch: 0.05 },
  { name: '05-cafe', kind: 'play', x: -112, z: 15, yaw: 0.35, pitch: 0.2 },
  { name: '06-souk', kind: 'play', x: -30, z: 15, yaw: Math.PI * 0.72, pitch: 0.16 },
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
      for (let i = 0; i < 6; i++) g.player.applyCamera(g.camera, 1);
    }, cam);
    await new Promise((r) => setTimeout(r, 2600));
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
