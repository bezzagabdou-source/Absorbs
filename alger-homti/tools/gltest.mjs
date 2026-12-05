import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';
const exec = await chromium.executablePath();
const browser = await puppeteer.launch({ args: [...chromium.args, '--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--no-sandbox'], executablePath: exec, headless: 'shell' });
const page = await browser.newPage();
await page.setContent('<canvas id=c width=300 height=200></canvas>');
const info = await page.evaluate(() => {
  const c = document.getElementById('c');
  const gl = c.getContext('webgl2');
  if (!gl) return 'no webgl2';
  gl.clearColor(0.1,0.6,0.9,1); gl.clear(gl.COLOR_BUFFER_BIT);
  return { renderer: gl.getParameter(gl.RENDERER), ver: gl.getParameter(gl.VERSION) };
});
console.log(info);
await page.screenshot({ path: '/tmp/gl.png' });
await browser.close();
