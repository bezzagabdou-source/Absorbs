import * as THREE from 'three';
import type { BallVariant, KitColors, MapDefinition } from '../core/types.ts';
import { BALL_VARIANTS } from '../core/constants.ts';
import { SeededRng } from '../core/math.ts';

function makeCanvas(w: number, h: number): [HTMLCanvasElement, CanvasRenderingContext2D] {
  const canvas = document.createElement('canvas');
  canvas.width = w;
  canvas.height = h;
  const ctx = canvas.getContext('2d')!;
  return [canvas, ctx];
}

function finalizeTexture(
  canvas: HTMLCanvasElement,
  repeatX = 1,
  repeatY = 1,
  srgb = true,
  anisotropy = 2
): THREE.CanvasTexture {
  const tex = new THREE.CanvasTexture(canvas);
  tex.wrapS = repeatX > 1 ? THREE.RepeatWrapping : THREE.ClampToEdgeWrapping;
  tex.wrapT = repeatY > 1 ? THREE.RepeatWrapping : THREE.ClampToEdgeWrapping;
  tex.repeat.set(repeatX, repeatY);
  tex.colorSpace = srgb ? THREE.SRGBColorSpace : THREE.NoColorSpace;
  tex.anisotropy = anisotropy;
  tex.needsUpdate = true;
  return tex;
}

/**
 * Generates weathered Algerian street asphalt/cobble/concrete/dirt texture with
 * cracks, patched squares, oil stains, subtle gutter grit, and optional chalk pitch lines.
 */
export function createGroundTextures(
  map: MapDefinition,
  size: 512 | 1024,
  chalkLines: boolean,
  anisotropy = 2
): { map: THREE.CanvasTexture; roughnessMap: THREE.CanvasTexture; bumpMap: THREE.CanvasTexture } {
  const [c, ctx] = makeCanvas(size, size);
  const [rc, rctx] = makeCanvas(size, size);
  const [bc, bctx] = makeCanvas(size, size);
  const rng = new SeededRng(map.id.length * 1337 + 42);

  // Base fill
  ctx.fillStyle = map.palette.groundBase;
  ctx.fillRect(0, 0, size, size);
  rctx.fillStyle = map.baseSurface === 'dirt' ? '#e8e8e8' : '#b8b8b8';
  rctx.fillRect(0, 0, size, size);
  bctx.fillStyle = '#808080';
  bctx.fillRect(0, 0, size, size);

  const count = Math.round(size * 3.8);

  if (map.baseSurface === 'cobble') {
    // Casbah cobblestone pattern
    const rows = 26;
    const cols = 16;
    const cw = size / cols;
    const ch = size / rows;
    for (let r = 0; r < rows; r++) {
      const off = (r % 2) * (cw * 0.5);
      for (let col = -1; col <= cols; col++) {
        const shade = Math.round(108 + rng.range(-24, 24));
        ctx.fillStyle = `rgb(${shade + 6},${shade + 2},${shade - 6})`;
        ctx.fillRect(col * cw + off + 2, r * ch + 2, cw - 4, ch - 4);
        bctx.fillStyle = `rgb(${180 + Math.round(rng.range(-20, 30))},${180},${180})`;
        bctx.fillRect(col * cw + off + 2, r * ch + 2, cw - 4, ch - 4);
        rctx.fillStyle = `rgb(${155 + Math.round(rng.range(-20, 20))},${155},${155})`;
        rctx.fillRect(col * cw + off + 2, r * ch + 2, cw - 4, ch - 4);
      }
    }
  } else {
    // Aggregate grain
    for (let i = 0; i < count; i++) {
      const x = rng.next() * size;
      const y = rng.next() * size;
      const rad = 1 + rng.next() * (map.baseSurface === 'dirt' ? 3.5 : 2.1);
      const v = rng.next() > 0.5 ? 'rgba(255,245,230,0.06)' : 'rgba(10,12,18,0.14)';
      ctx.fillStyle = v;
      ctx.fillRect(x, y, rad, rad);
      bctx.fillStyle = rng.next() > 0.5 ? 'rgba(210,210,210,0.18)' : 'rgba(60,60,60,0.18)';
      bctx.fillRect(x, y, rad, rad);
    }
  }

  // Asphalt patches (iconic patched Algerian street look!)
  if (map.baseSurface === 'asphalt' || map.baseSurface === 'concrete') {
    const patches = map.id === 'cite' ? 9 : 4;
    for (let i = 0; i < patches; i++) {
      const px = rng.range(size * 0.08, size * 0.78);
      const py = rng.range(size * 0.14, size * 0.78);
      const pw = rng.range(size * 0.06, size * 0.18);
      const ph = rng.range(size * 0.08, size * 0.22);
      ctx.fillStyle = i % 2 === 0 ? 'rgba(26,28,34,0.42)' : 'rgba(68,69,72,0.28)';
      ctx.fillRect(px, py, pw, ph);
      ctx.strokeStyle = 'rgba(15,16,20,0.5)';
      ctx.lineWidth = Math.max(1, size / 320);
      ctx.strokeRect(px, py, pw, ph);
      rctx.fillStyle = i % 2 === 0 ? 'rgba(130,130,130,0.45)' : 'rgba(185,185,185,0.3)';
      rctx.fillRect(px, py, pw, ph);
    }

    // Tire tracks along driving lane
    ctx.fillStyle = 'rgba(12,14,18,0.22)';
    ctx.fillRect(0, size * 0.36, size, size * 0.055);
    ctx.fillRect(0, size * 0.58, size, size * 0.055);
    rctx.fillStyle = 'rgba(95,95,95,0.35)';
    rctx.fillRect(0, size * 0.36, size, size * 0.055);
    rctx.fillRect(0, size * 0.58, size, size * 0.055);

    // Tar cracks
    ctx.strokeStyle = 'rgba(12,13,17,0.72)';
    ctx.lineWidth = Math.max(1.2, size / 380);
    bctx.strokeStyle = 'rgba(30,30,30,0.85)';
    bctx.lineWidth = ctx.lineWidth;
    for (let i = 0; i < 16; i++) {
      let cx = rng.range(0, size);
      let cy = rng.range(0, size);
      ctx.beginPath();
      bctx.beginPath();
      ctx.moveTo(cx, cy);
      bctx.moveTo(cx, cy);
      const segs = rng.int(4, 9);
      for (let s = 0; s < segs; s++) {
        cx += rng.range(-size * 0.04, size * 0.04);
        cy += rng.range(-size * 0.035, size * 0.035);
        ctx.lineTo(cx, cy);
        bctx.lineTo(cx, cy);
      }
      ctx.stroke();
      bctx.stroke();
    }

    // Oil stains
    for (let i = 0; i < 6; i++) {
      const ox = rng.range(size * 0.1, size * 0.9);
      const oy = rng.range(size * 0.08, size * 0.92);
      const or = rng.range(size * 0.015, size * 0.045);
      const g = ctx.createRadialGradient(ox, oy, 1, ox, oy, or);
      g.addColorStop(0, 'rgba(14,14,18,0.42)');
      g.addColorStop(1, 'rgba(14,14,18,0)');
      ctx.fillStyle = g;
      ctx.beginPath();
      ctx.arc(ox, oy, or, 0, Math.PI * 2);
      ctx.fill();
      rctx.fillStyle = 'rgba(40,40,40,0.45)';
      rctx.beginPath();
      rctx.arc(ox, oy, or * 0.7, 0, Math.PI * 2);
      rctx.fill();
    }

    // Dirt accumulation along both curbs
    const gTop = ctx.createLinearGradient(0, 0, 0, size * 0.12);
    gTop.addColorStop(0, 'rgba(122,97,68,0.65)');
    gTop.addColorStop(1, 'rgba(122,97,68,0)');
    ctx.fillStyle = gTop;
    ctx.fillRect(0, 0, size, size * 0.12);

    const gBot = ctx.createLinearGradient(0, size * 0.88, 0, size);
    gBot.addColorStop(0, 'rgba(122,97,68,0)');
    gBot.addColorStop(1, 'rgba(122,97,68,0.62)');
    ctx.fillStyle = gBot;
    ctx.fillRect(0, size * 0.88, size, size * 0.12);
  }

  // Glossy puddles drawn directly onto roughness map for cheap mobile reflections
  for (const zone of map.surfaceZones) {
    if (zone.type !== 'puddle' && zone.type !== 'dirt' && zone.type !== 'grass') continue;
    const u0 = ((zone.minX + map.streetHalfX) / (map.streetHalfX * 2)) * size;
    const u1 = ((zone.maxX + map.streetHalfX) / (map.streetHalfX * 2)) * size;
    const v0 = ((zone.minZ + map.streetHalfZ) / (map.streetHalfZ * 2)) * size;
    const v1 = ((zone.maxZ + map.streetHalfZ) / (map.streetHalfZ * 2)) * size;
    const cx = (u0 + u1) * 0.5;
    const cy = (v0 + v1) * 0.5;
    const rx = Math.max(8, (u1 - u0) * 0.52);
    const ry = Math.max(8, (v1 - v0) * 0.52);

    if (zone.type === 'puddle') {
      const grad = ctx.createRadialGradient(cx, cy, 2, cx, cy, Math.max(rx, ry));
      grad.addColorStop(0, 'rgba(30,42,60,0.62)');
      grad.addColorStop(0.7, 'rgba(20,28,40,0.42)');
      grad.addColorStop(1, 'rgba(20,28,40,0)');
      ctx.fillStyle = grad;
      ctx.beginPath();
      ctx.ellipse(cx, cy, rx, ry, 0, 0, Math.PI * 2);
      ctx.fill();

      rctx.fillStyle = 'rgb(20,20,20)'; // Mirror-smooth puddle!
      rctx.beginPath();
      rctx.ellipse(cx, cy, rx * 0.88, ry * 0.88, 0, 0, Math.PI * 2);
      rctx.fill();
    } else if (zone.type === 'dirt') {
      const grad = ctx.createRadialGradient(cx, cy, 2, cx, cy, Math.max(rx, ry));
      grad.addColorStop(0, 'rgba(138,105,69,0.55)');
      grad.addColorStop(1, 'rgba(138,105,69,0)');
      ctx.fillStyle = grad;
      ctx.beginPath();
      ctx.ellipse(cx, cy, rx, ry, 0, 0, Math.PI * 2);
      ctx.fill();
    } else if (zone.type === 'grass') {
      ctx.fillStyle = 'rgba(72,102,48,0.62)';
      ctx.beginPath();
      ctx.ellipse(cx, cy, rx, ry, 0, 0, Math.PI * 2);
      ctx.fill();
    }
  }

  // Hand-drawn chalk pitch lines (optional authentic street touch)
  if (chalkLines) {
    ctx.save();
    ctx.strokeStyle = 'rgba(244,239,230,0.48)';
    ctx.lineWidth = Math.max(2, size / 190);
    ctx.setLineDash([size / 42, size / 85]);

    const xToU = (x: number) => ((x + map.streetHalfX) / (map.streetHalfX * 2)) * size;
    const zToV = (z: number) => ((z + map.streetHalfZ) / (map.streetHalfZ * 2)) * size;

    const uLeft = xToU(-map.pitchHalfX);
    const uRight = xToU(map.pitchHalfX);
    const uMid = xToU(0);
    const vTop = zToV(-map.pitchHalfZ);
    const vBot = zToV(map.pitchHalfZ);
    const vMid = zToV(0);

    // Outer chalk boundary
    ctx.strokeRect(uLeft, vTop, uRight - uLeft, vBot - vTop);
    // Halfway line
    ctx.beginPath();
    ctx.moveTo(uMid, vTop);
    ctx.lineTo(uMid, vBot);
    ctx.stroke();
    // Center circle
    ctx.setLineDash([size / 50, size / 110]);
    ctx.beginPath();
    ctx.ellipse(uMid, vMid, (2.2 / (map.streetHalfX * 2)) * size, (2.2 / (map.streetHalfZ * 2)) * size, 0, 0, Math.PI * 2);
    ctx.stroke();
    // Goal boxes
    ctx.strokeRect(uLeft, zToV(-map.goalHalfW - 0.8), (3.0 / (map.streetHalfX * 2)) * size, ((map.goalHalfW + 0.8) * 2 / (map.streetHalfZ * 2)) * size);
    ctx.strokeRect(uRight - (3.0 / (map.streetHalfX * 2)) * size, zToV(-map.goalHalfW - 0.8), (3.0 / (map.streetHalfX * 2)) * size, ((map.goalHalfW + 0.8) * 2 / (map.streetHalfZ * 2)) * size);
    // Center dot
    ctx.fillStyle = 'rgba(244,239,230,0.65)';
    ctx.beginPath();
    ctx.arc(uMid, vMid, Math.max(3, size / 140), 0, Math.PI * 2);
    ctx.fill();
    ctx.restore();
  }

  return {
    map: finalizeTexture(c, 1, 1, true, anisotropy),
    roughnessMap: finalizeTexture(rc, 1, 1, false, anisotropy),
    bumpMap: finalizeTexture(bc, 1, 1, false, anisotropy),
  };
}

/**
 * Generates weathered Algerian HLM apartment block facade texture with
 * warm yellow lit windows, flickering blue TV glow rooms, shutters, and concrete streaks.
 */
export function createFacadeTextures(
  baseColor: string,
  accentColor: string,
  floors: number,
  cols: number,
  litChance: number,
  seed: number,
  size: 512 | 1024 = 512
): { map: THREE.CanvasTexture; emissiveMap: THREE.CanvasTexture } {
  const [c, ctx] = makeCanvas(size, size);
  const [ec, ectx] = makeCanvas(size, size);
  const rng = new SeededRng(seed);

  ctx.fillStyle = baseColor;
  ctx.fillRect(0, 0, size, size);
  ectx.fillStyle = '#000000';
  ectx.fillRect(0, 0, size, size);

  // Subtle plaster weathering & rain drip streaks
  for (let i = 0; i < 65; i++) {
    const x = rng.next() * size;
    const w = rng.range(4, 22);
    ctx.fillStyle = rng.next() > 0.5 ? 'rgba(60,48,36,0.08)' : 'rgba(255,244,226,0.06)';
    ctx.fillRect(x, rng.next() * size * 0.6, w, rng.range(size * 0.1, size * 0.5));
  }

  const fh = size / floors;
  const cw = size / cols;

  for (let f = 0; f < floors; f++) {
    const fy = f * fh;
    // Floor concrete seam band
    ctx.fillStyle = 'rgba(42,38,34,0.22)';
    ctx.fillRect(0, fy, size, Math.max(2, fh * 0.08));
    ctx.fillStyle = 'rgba(255,244,226,0.12)';
    ctx.fillRect(0, fy + fh * 0.08, size, 2);

    for (let col = 0; col < cols; col++) {
      const wx = col * cw + cw * 0.2;
      const wy = fy + fh * 0.24;
      const ww = cw * 0.6;
      const wh = fh * 0.54;

      // Ground floor shop shutters / dark arcade
      if (f === floors - 1) {
        ctx.fillStyle = col % 2 === 0 ? '#2b313a' : '#3a424d';
        ctx.fillRect(col * cw + cw * 0.1, fy + fh * 0.14, cw * 0.8, fh * 0.86);
        // Corrugated shutter horizontal lines
        ctx.strokeStyle = 'rgba(0,0,0,0.28)';
        for (let sy = fy + fh * 0.2; sy < fy + fh; sy += 5) {
          ctx.beginPath();
          ctx.moveTo(col * cw + cw * 0.1, sy);
          ctx.lineTo(col * cw + cw * 0.9, sy);
          ctx.stroke();
        }
        if (col === 2 || col === 5) {
          // Open warm hanout grocery!
          ctx.fillStyle = '#ffe1a1';
          ctx.fillRect(col * cw + cw * 0.14, fy + fh * 0.22, cw * 0.72, fh * 0.74);
          ectx.fillStyle = '#ffc766';
          ectx.fillRect(col * cw + cw * 0.14, fy + fh * 0.22, cw * 0.72, fh * 0.74);
          // Colorful awning stripe
          ctx.fillStyle = accentColor;
          ctx.fillRect(col * cw + cw * 0.08, fy + fh * 0.08, cw * 0.84, fh * 0.15);
        }
        continue;
      }

      // Recessed dark frame
      ctx.fillStyle = '#25282f';
      ctx.fillRect(wx - 2, wy - 2, ww + 4, wh + 4);

      const roll = rng.next();
      if (roll < litChance) {
        const isTv = rng.chance(0.18);
        const warm = isTv ? '#78b8ff' : rng.chance(0.55) ? '#ffd074' : '#ffae4f';
        ctx.fillStyle = warm;
        ctx.fillRect(wx, wy, ww, wh);
        ectx.fillStyle = warm;
        ectx.fillRect(wx, wy, ww, wh);
        // Curtain / silhouette hint inside room
        ctx.fillStyle = 'rgba(40,28,18,0.26)';
        ctx.fillRect(wx, wy, ww * 0.22, wh);
        ctx.fillRect(wx + ww * 0.78, wy, ww * 0.22, wh);
        ectx.fillStyle = 'rgba(0,0,0,0.22)';
        ectx.fillRect(wx, wy, ww * 0.22, wh);
      } else {
        // Dark reflective window glass with subtle sky hint
        const g = ctx.createLinearGradient(wx, wy, wx, wy + wh);
        g.addColorStop(0, '#2a3548');
        g.addColorStop(1, '#151922');
        ctx.fillStyle = g;
        ctx.fillRect(wx, wy, ww, wh);
      }

      // Cross mullion
      ctx.fillStyle = '#2b2f38';
      ctx.fillRect(wx + ww * 0.48, wy, 2, wh);
      ctx.fillRect(wx, wy + wh * 0.55, ww, 2);

      // Slatted shutter/persienne top
      if (rng.chance(0.45)) {
        ctx.fillStyle = '#4f5d66';
        ctx.fillRect(wx, wy, ww, wh * 0.25);
        ectx.fillStyle = '#000000';
        ectx.fillRect(wx, wy, ww, wh * 0.25);
      }
    }
  }

  return {
    map: finalizeTexture(c, 1, 1, true, 2),
    emissiveMap: finalizeTexture(ec, 1, 1, true, 1),
  };
}

/** Algerian Wilaya license plate canvas texture (yellow rear / white front). */
export function createPlateTexture(wilayaCode: string, yellow: boolean, serial: number): THREE.CanvasTexture {
  const [c, ctx] = makeCanvas(256, 64);
  ctx.fillStyle = yellow ? '#f2c335' : '#f4f4f0';
  ctx.fillRect(0, 0, 256, 64);
  ctx.strokeStyle = '#14171c';
  ctx.lineWidth = 6;
  ctx.strokeRect(3, 3, 250, 58);
  ctx.fillStyle = '#14171c';
  ctx.font = 'bold 34px monospace';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const s = String(10000 + (serial % 89999));
  ctx.fillText(`${s} 116 ${wilayaCode.padStart(2, '0')}`, 128, 34);
  return finalizeTexture(c, 1, 1, true, 1);
}

/** Generates jersey front/back texture with stripe pattern & crisp number. */
export function createJerseyTexture(kit: KitColors, number: number): THREE.CanvasTexture {
  const [c, ctx] = makeCanvas(256, 256);
  ctx.fillStyle = kit.shirt;
  ctx.fillRect(0, 0, 256, 256);

  ctx.fillStyle = kit.accent;
  if (kit.stripe === 'stripes') {
    for (let x = 16; x < 256; x += 48) {
      ctx.fillRect(x, 0, 20, 256);
    }
  } else if (kit.stripe === 'hoops') {
    for (let y = 24; y < 256; y += 52) {
      ctx.fillRect(0, y, 256, 22);
    }
  } else if (kit.stripe === 'sash') {
    ctx.save();
    ctx.translate(128, 128);
    ctx.rotate(-0.65);
    ctx.fillRect(-180, -24, 360, 48);
    ctx.restore();
  } else if (kit.stripe === 'chevron') {
    ctx.beginPath();
    ctx.moveTo(0, 60);
    ctx.lineTo(128, 145);
    ctx.lineTo(256, 60);
    ctx.lineTo(256, 102);
    ctx.lineTo(128, 188);
    ctx.lineTo(0, 102);
    ctx.closePath();
    ctx.fill();
  }

  // Collar trim
  ctx.fillStyle = kit.accent;
  ctx.fillRect(0, 0, 256, 14);

  // Back number (legible in broadcast camera!)
  ctx.fillStyle = kit.shirt === '#f4efe6' || kit.shirt === '#eab308' ? '#14171c' : '#ffffff';
  ctx.strokeStyle = 'rgba(0,0,0,0.45)';
  ctx.lineWidth = 6;
  ctx.font = '900 108px system-ui, sans-serif';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const txt = String(number);
  ctx.strokeText(txt, 128, 134);
  ctx.fillText(txt, 128, 134);

  return finalizeTexture(c, 1, 1, true, 1);
}

/** Generates soccer ball panel texture per variant. */
export function createBallTexture(variant: BallVariant): THREE.CanvasTexture {
  const spec = BALL_VARIANTS[variant];
  const [c, ctx] = makeCanvas(256, 128);
  ctx.fillStyle = spec.color;
  ctx.fillRect(0, 0, 256, 128);

  // Classic hexagonal/pentagonal street ball pattern
  ctx.fillStyle = spec.patch;
  const pts = [
    [32, 32], [96, 32], [160, 32], [224, 32],
    [0, 96], [64, 96], [128, 96], [192, 96], [256, 96],
  ];
  for (const [x, y] of pts) {
    ctx.beginPath();
    for (let i = 0; i < 5; i++) {
      const a = (i / 5) * Math.PI * 2 - Math.PI / 2;
      const px = x + Math.cos(a) * 16;
      const py = y + Math.sin(a) * 16;
      if (i === 0) ctx.moveTo(px, py);
      else ctx.lineTo(px, py);
    }
    ctx.closePath();
    ctx.fill();
  }

  // Light street wear scuffs
  ctx.strokeStyle = 'rgba(30,24,18,0.28)';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.moveTo(0, 64);
  ctx.lineTo(256, 64);
  ctx.stroke();

  return finalizeTexture(c, 1, 1, true, 2);
}

/** Soft radial blob texture for fake contact shadows & orange sodium light glows. */
export function createRadialGlowTexture(innerRgba: string, outerRgba: string): THREE.CanvasTexture {
  const [c, ctx] = makeCanvas(128, 128);
  const g = ctx.createRadialGradient(64, 64, 4, 64, 64, 62);
  g.addColorStop(0, innerRgba);
  g.addColorStop(0.45, innerRgba.replace(/[\d.]+\)$/, '0.35)'));
  g.addColorStop(1, outerRgba);
  ctx.fillStyle = g;
  ctx.fillRect(0, 0, 128, 128);
  return finalizeTexture(c, 1, 1, true, 1);
}

/** Yellow & white alternating curb texture (iconic Algerian street curb). */
export function createCurbTexture(colorA: string, colorB: string): THREE.CanvasTexture {
  const [c, ctx] = makeCanvas(256, 64);
  ctx.fillStyle = colorA;
  ctx.fillRect(0, 0, 128, 64);
  ctx.fillStyle = colorB;
  ctx.fillRect(128, 0, 128, 64);
  // Subtle paint chips & street dirt along base
  const rng = new SeededRng(909);
  for (let i = 0; i < 65; i++) {
    ctx.fillStyle = 'rgba(40,34,28,0.22)';
    ctx.fillRect(rng.next() * 256, rng.next() * 64, rng.range(3, 14), rng.range(2, 9));
  }
  const grad = ctx.createLinearGradient(0, 32, 0, 64);
  grad.addColorStop(0, 'rgba(30,26,22,0)');
  grad.addColorStop(1, 'rgba(30,26,22,0.52)');
  ctx.fillStyle = grad;
  ctx.fillRect(0, 32, 256, 32);
  return finalizeTexture(c, 14, 1, true, 2);
}

/** Hanging laundry colorful cloth strip texture. */
export function createLaundryTexture(seed: number): THREE.CanvasTexture {
  const [c, ctx] = makeCanvas(128, 128);
  const rng = new SeededRng(seed);
  const colors = ['#f4efe6', '#d83f31', '#0e7a43', '#2e72b8', '#f5b85b', '#e88b9c', '#98b4d4'];
  ctx.fillStyle = rng.pick(colors);
  ctx.fillRect(0, 0, 128, 128);
  // Subtle cloth weave
  ctx.fillStyle = 'rgba(255,255,255,0.08)';
  ctx.fillRect(0, 0, 128, 18);
  ctx.fillStyle = 'rgba(0,0,0,0.12)';
  ctx.fillRect(0, 112, 128, 16);
  return finalizeTexture(c, 1, 1, true, 1);
}
