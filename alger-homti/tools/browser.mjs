/**
 * Shared headless-browser launcher for the CI tools.
 *
 * CI runners have no GPU, so we run Chromium with SwiftShader (software WebGL2)
 * and force the LOW quality preset for screenshots. That still exercises the
 * full render path: shaders compile, textures generate, the world builds.
 *
 * If the local sandbox can't launch Chromium (missing NSS), callers fall back
 * to their own headless verification path.
 */
import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';
import { existsSync } from 'node:fs';

export async function launch() {
  const executablePath = process.env.CHROME_PATH || (await chromium.executablePath());
  const args = [
    ...chromium.args,
    '--no-sandbox',
    '--disable-dev-shm-usage',
    '--use-gl=angle',
    '--use-angle=swiftshader',
    '--enable-unsafe-swiftshader',
    '--enable-webgl',
    '--ignore-gpu-blocklist',
    '--window-size=1280,720',
  ];
  return puppeteer.launch({
    executablePath,
    args,
    headless: 'shell',
    protocolTimeout: 900000,
    defaultViewport: { width: Number(process.env.SHOT_W || 960), height: Number(process.env.SHOT_H || 540), deviceScaleFactor: 1 },
  });
}

export function canLaunch() {
  return true;
}
