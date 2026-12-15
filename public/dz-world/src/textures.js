/* DZ World — textures.js
 * Every texture in the world is painted at runtime on a <canvas> (no image files, works offline).
 * Each generator returns { map, bump, rough? } as THREE textures. Patterns are tileable.
 */
import * as THREE from "three";
import { canvas2d, makeTexture, mulberry32 } from "./utils.js";

const cache = new Map();

/* ───────────────────────── helpers ───────────────────────── */

/** create a normal map from a luminance canvas (Sobel) */
export function normalFromCanvas(src, strength = 2.2) {
  const w = src.width, h = src.height;
  const sctx = src.getContext("2d");
  const srcData = sctx.getImageData(0, 0, w, h).data;
  const lum = new Float32Array(w * h);
  for (let i = 0, p = 0; i < lum.length; i++, p += 4) lum[i] = (srcData[p] * 0.299 + srcData[p + 1] * 0.587 + srcData[p + 2] * 0.114) / 255;
  const out = canvas2d(w, h);
  const img = out.ctx.createImageData(w, h);
  const at = (x, y) => lum[((y + h) % h) * w + ((x + w) % w)];
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      const dx = (at(x + 1, y) - at(x - 1, y)) * strength;
      const dy = (at(x, y + 1) - at(x, y - 1)) * strength;
      const len = Math.hypot(dx, dy, 1);
      const nx = -dx / len, ny = -dy / len, nz = 1 / len;
      const p = (y * w + x) * 4;
      img.data[p] = (nx * 0.5 + 0.5) * 255;
      img.data[p + 1] = (ny * 0.5 + 0.5) * 255;
      img.data[p + 2] = (nz * 0.5 + 0.5) * 255;
      img.data[p + 3] = 255;
    }
  }
  out.ctx.putImageData(img, 0, 0);
  return out.c;
}

function addGrain(ctx, w, h, seed, amount = 14, alpha = 0.5) {
  const r = mulberry32(seed);
  const img = ctx.getImageData(0, 0, w, h);
  const d = img.data;
  for (let i = 0; i < d.length; i += 4) {
    const n = (r() - 0.5) * amount * 2;
    d[i] = Math.max(0, Math.min(255, d[i] + n));
    d[i + 1] = Math.max(0, Math.min(255, d[i + 1] + n));
    d[i + 2] = Math.max(0, Math.min(255, d[i + 2] + n));
  }
  ctx.putImageData(img, 0, 0);
  if (alpha <= 0) return;
}

function blotches(ctx, w, h, seed, n, color = "0,0,0", aMax = 0.08, rMin = 10, rMax = 60) {
  const r = mulberry32(seed);
  for (let i = 0; i < n; i++) {
    const x = r() * w, y = r() * h, rad = rMin + r() * (rMax - rMin);
    const g = ctx.createRadialGradient(x, y, 0, x, y, rad);
    g.addColorStop(0, `rgba(${color},${(r() * aMax).toFixed(3)})`);
    g.addColorStop(1, `rgba(${color},0)`);
    ctx.fillStyle = g;
    for (const ox of [-w, 0, w]) for (const oy of [-h, 0, h]) {
      if (x + ox + rad < 0 || x + ox - rad > w || y + oy + rad < 0 || y + oy - rad > h) continue;
      ctx.fillRect(x + ox - rad, y + oy - rad, rad * 2, rad * 2);
    }
  }
}

/** soft ambient-occlusion-ish edge darkening on a rect */
function innerShade(ctx, x, y, w, h, depth = 6, alpha = 0.25) {
  let g = ctx.createLinearGradient(x, y, x, y + depth);
  g.addColorStop(0, `rgba(0,0,0,${alpha})`); g.addColorStop(1, "rgba(0,0,0,0)");
  ctx.fillStyle = g; ctx.fillRect(x, y, w, depth);
  g = ctx.createLinearGradient(x, y + h, x, y + h - depth);
  g.addColorStop(0, `rgba(0,0,0,${alpha})`); g.addColorStop(1, "rgba(0,0,0,0)");
  ctx.fillStyle = g; ctx.fillRect(x, y + h - depth, w, depth);
  g = ctx.createLinearGradient(x, y, x + depth, y);
  g.addColorStop(0, `rgba(0,0,0,${alpha})`); g.addColorStop(1, "rgba(0,0,0,0)");
  ctx.fillStyle = g; ctx.fillRect(x, y, depth, h);
  g = ctx.createLinearGradient(x + w, y, x + w - depth, y);
  g.addColorStop(0, `rgba(0,0,0,${alpha})`); g.addColorStop(1, "rgba(0,0,0,0)");
  ctx.fillStyle = g; ctx.fillRect(x + w - depth, y, depth, h);
}

function rr(ctx, x, y, w, h, r) {
  ctx.beginPath();
  ctx.moveTo(x + r, y); ctx.lineTo(x + w - r, y); ctx.quadraticCurveTo(x + w, y, x + w, y + r);
  ctx.lineTo(x + w, y + h - r); ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h);
  ctx.lineTo(x + r, y + h); ctx.quadraticCurveTo(x, y + h, x, y + h - r);
  ctx.lineTo(x, y + r); ctx.quadraticCurveTo(x, y, x + r, y); ctx.closePath();
}

function drawWindow(ctx, x, y, w, h, opt = {}) {
  const { frame = "#e8e4da", glass = "#16212f", glassTop = "#3c5b7a", arch = false, sill = true, shutters = null } = opt;
  // frame
  ctx.fillStyle = frame;
  if (arch) {
    ctx.beginPath();
    ctx.moveTo(x - 4, y + h + 4); ctx.lineTo(x - 4, y + w / 2);
    ctx.arc(x + w / 2, y + w / 2, w / 2 + 4, Math.PI, 0);
    ctx.lineTo(x + w + 4, y + h + 4); ctx.closePath(); ctx.fill();
  } else {
    rr(ctx, x - 4, y - 4, w + 8, h + 8, 4); ctx.fill();
  }
  // glass
  const g = ctx.createLinearGradient(x, y, x + w * 0.4, y + h);
  g.addColorStop(0, glassTop); g.addColorStop(0.45, glass); g.addColorStop(1, "#0a1018");
  ctx.fillStyle = g;
  if (arch) {
    ctx.beginPath();
    ctx.moveTo(x, y + h); ctx.lineTo(x, y + w / 2);
    ctx.arc(x + w / 2, y + w / 2, w / 2, Math.PI, 0);
    ctx.lineTo(x + w, y + h); ctx.closePath(); ctx.fill();
  } else { ctx.fillRect(x, y, w, h); }
  // mullions
  ctx.strokeStyle = opt.mullion ?? frame; ctx.lineWidth = Math.max(2, w * 0.06);
  ctx.beginPath(); ctx.moveTo(x + w / 2, y + (arch ? w * 0.06 : 0)); ctx.lineTo(x + w / 2, y + h); ctx.stroke();
  if (h > w * 1.1) { ctx.beginPath(); ctx.moveTo(x, y + h * 0.48); ctx.lineTo(x + w, y + h * 0.48); ctx.stroke(); }
  // reflection streak
  ctx.save(); ctx.globalAlpha = 0.18; ctx.fillStyle = "#bfe3ff";
  ctx.beginPath(); ctx.moveTo(x + w * 0.1, y + h); ctx.lineTo(x + w * 0.38, y); ctx.lineTo(x + w * 0.58, y); ctx.lineTo(x + w * 0.3, y + h); ctx.closePath(); ctx.fill();
  ctx.restore();
  if (sill) { ctx.fillStyle = "rgba(0,0,0,.25)"; ctx.fillRect(x - 8, y + h + 4, w + 16, 4); ctx.fillStyle = "rgba(255,255,255,.35)"; ctx.fillRect(x - 8, y + h + 2, w + 16, 2); }
  if (shutters) {
    ctx.fillStyle = shutters;
    ctx.fillRect(x - 4 - w * 0.32, y - 4, w * 0.3, h + 8);
    ctx.fillRect(x + w + 4 + w * 0.02, y - 4, w * 0.3, h + 8);
    ctx.strokeStyle = "rgba(0,0,0,.28)"; ctx.lineWidth = 1.5;
    for (let i = 1; i < 6; i++) {
      const yy = y + (h * i) / 6;
      ctx.beginPath(); ctx.moveTo(x - 4 - w * 0.32, yy); ctx.lineTo(x - 4 - w * 0.02, yy); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(x + w + 4 + w * 0.02, yy); ctx.lineTo(x + w + 4 + w * 0.32, yy); ctx.stroke();
    }
  }
}

function finish(name, canvas, opts = {}) {
  const map = makeTexture(canvas, { repeat: opts.repeat, aniso: opts.aniso ?? 8 });
  let bump = null;
  if (opts.bump !== false) {
    bump = makeTexture(normalFromCanvas(canvas, opts.bumpStrength ?? 1.6), { srgb: false, repeat: opts.repeat, aniso: 4 });
    bump.wrapS = bump.wrapT = THREE.RepeatWrapping;
  }
  const res = { map, bump, rough: null };
  cache.set(name, res);
  return res;
}

/* ───────────────────────── facades ───────────────────────── */

/** Generic Algerian facade: plaster + rows of windows. Grayscale base so instanceColor can tint it. */
export function facadePlaster(variant = 0) {
  const key = "facadePlaster" + variant;
  if (cache.has(key)) return cache.get(key);
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#f2efe8"; ctx.fillRect(0, 0, S, S);
  // plaster tone variation + stains + streaks
  blotches(ctx, S, S, 10 + variant, 26, "120,100,70", 0.08, 20, 90);
  blotches(ctx, S, S, 30 + variant, 14, "60,60,60", 0.06, 16, 70);
  const r = mulberry32(100 + variant);
  for (let i = 0; i < 9; i++) {
    const x = r() * S, y = r() * S * 0.6, len = 40 + r() * 140;
    const g = ctx.createLinearGradient(x, y, x, y + len);
    g.addColorStop(0, "rgba(90,80,60,.10)"); g.addColorStop(1, "rgba(90,80,60,0)");
    ctx.fillStyle = g; ctx.fillRect(x, y, 3 + r() * 6, len);
  }
  // horizontal storey bands: 3 rows × 4 windows
  const rows = 3, cols = 4;
  const cellW = S / cols, cellH = S / rows;
  for (let ry = 0; ry < rows; ry++) {
    // string course between floors
    ctx.fillStyle = "rgba(0,0,0,.10)"; ctx.fillRect(0, ry * cellH - 2, S, 4);
    ctx.fillStyle = "rgba(255,255,255,.25)"; ctx.fillRect(0, ry * cellH + 2, S, 2);
    for (let cx = 0; cx < cols; cx++) {
      const ww = cellW * 0.34, wh = cellH * 0.5;
      const x = cx * cellW + (cellW - ww) / 2, y = ry * cellH + cellH * 0.22;
      const gy = ry * cellH + cellH * 0.25;
      // balcony slab for variant 1
      if (variant === 1 && (ry === 0 || ry === 1)) {
        ctx.fillStyle = "rgba(255,255,255,.55)"; ctx.fillRect(cx * cellW + cellW * 0.08, y + wh + 14, cellW * 0.84, 6);
        ctx.fillStyle = "rgba(0,0,0,.18)"; ctx.fillRect(cx * cellW + cellW * 0.08, y + wh + 20, cellW * 0.84, 5);
        ctx.strokeStyle = "rgba(40,48,60,.75)"; ctx.lineWidth = 2;
        for (let b = 0; b <= 8; b++) {
          const bx = cx * cellW + cellW * 0.08 + (cellW * 0.84 * b) / 8;
          ctx.beginPath(); ctx.moveTo(bx, y + wh + 20); ctx.lineTo(bx, y + wh - 4); ctx.stroke();
        }
        ctx.beginPath(); ctx.moveTo(cx * cellW + cellW * 0.08, y + wh - 4); ctx.lineTo(cx * cellW + cellW * 0.92, y + wh - 4); ctx.stroke();
      }
      drawWindow(ctx, x, y, ww, wh, {
        frame: variant === 2 ? "#d9d2c3" : "#e9e5dc",
        glass: "#17222f", glassTop: "#40607f",
        arch: variant === 3 && ry === 0,
        shutters: variant === 2 ? (cx % 2 ? "#4a7a5a" : "#35597a") : variant === 4 ? "#7a5a3a" : null,
      });
      // AC unit on some
      if ((cx + ry + variant) % 5 === 0) {
        ctx.fillStyle = "#cfd4d9"; ctx.fillRect(x + ww * 0.55, y + wh + 8, 20, 14);
        ctx.fillStyle = "rgba(0,0,0,.25)"; ctx.fillRect(x + ww * 0.55 + 2, y + wh + 12, 16, 2);
        ctx.fillStyle = "rgba(0,0,0,.22)"; ctx.fillRect(x + ww * 0.55, y + wh + 22, 20, 3);
      }
    }
  }
  // ground grime band (tileable vertically too — keep subtle)
  const gg = ctx.createLinearGradient(0, S, 0, S - 40);
  gg.addColorStop(0, "rgba(70,60,45,.22)"); gg.addColorStop(1, "rgba(70,60,45,0)");
  ctx.fillStyle = gg; ctx.fillRect(0, S - 40, S, 40);
  addGrain(ctx, S, S, 7 + variant, 6);
  return finish(key, c, { bumpStrength: 1.8 });
}

/** Modern glass/concrete tower facade — dark glass curtain wall on light concrete frame. */
export function facadeModern() {
  if (cache.has("facadeModern")) return cache.get("facadeModern");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#e6e3dc"; ctx.fillRect(0, 0, S, S);
  const cols = 4, rows = 3, cw = S / cols, ch = S / rows;
  blotches(ctx, S, S, 41, 18, "90,95,100", 0.07, 20, 80);
  for (let ry = 0; ry < rows; ry++) {
    for (let cx = 0; cx < cols; cx++) {
      const x = cx * cw + 10, y = ry * ch + 12, w = cw - 20, h = ch - 26;
      // concrete frame shadow
      ctx.fillStyle = "rgba(0,0,0,.22)"; ctx.fillRect(x - 3, y - 3, w + 6, h + 6);
      const g = ctx.createLinearGradient(x, y, x + w * 0.5, y + h);
      g.addColorStop(0, "#5d87b0"); g.addColorStop(0.35, "#20364d"); g.addColorStop(0.7, "#152538"); g.addColorStop(1, "#0c1724");
      ctx.fillStyle = g; ctx.fillRect(x, y, w, h);
      // sky reflection streaks
      ctx.strokeStyle = "rgba(190,225,255,.25)"; ctx.lineWidth = 3;
      for (let i = 0; i < 3; i++) {
        const xx = x + w * (0.15 + i * 0.25);
        ctx.beginPath(); ctx.moveTo(xx, y + h); ctx.lineTo(xx + w * 0.22, y); ctx.stroke();
      }
      // mullions
      ctx.strokeStyle = "#0b111a"; ctx.lineWidth = 4;
      ctx.strokeRect(x, y, w, h);
      ctx.beginPath(); ctx.moveTo(x + w / 2, y); ctx.lineTo(x + w / 2, y + h); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(x, y + h * 0.5); ctx.lineTo(x + w, y + h * 0.5); ctx.stroke();
      // slab band
      ctx.fillStyle = "rgba(255,255,255,.5)"; ctx.fillRect(cx * cw, ry * ch + ch - 10, cw, 4);
      ctx.fillStyle = "rgba(0,0,0,.18)"; ctx.fillRect(cx * cw, ry * ch + ch - 6, cw, 4);
    }
  }
  addGrain(ctx, S, S, 3, 5);
  return finish("facadeModern", c, { bumpStrength: 2.2 });
}

/** Casbah / medina whitewash: white walls + small deep-set windows + painted blue door trims. */
export function facadeCasbah() {
  if (cache.has("facadeCasbah")) return cache.get("facadeCasbah");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#f6f3ec"; ctx.fillRect(0, 0, S, S);
  blotches(ctx, S, S, 51, 30, "70,90,140", 0.05, 20, 90);
  blotches(ctx, S, S, 52, 26, "120,100,70", 0.08, 16, 70);
  const r = mulberry32(53);
  // irregular small windows (set back = tiny + dark + thick white reveal)
  const rows = [0.16, 0.5, 0.82];
  const cols = [0.2, 0.5, 0.8];
  for (let ri = 0; ri < rows.length; ri++) {
    for (let ci = 0; ci < cols.length; ci++) {
      if ((ri + ci) % 2 === 1 && r() < 0.35) continue;
      const ww = 46 + r() * 10, wh = 64 + r() * 12;
      const x = cols[ci] * S - ww / 2 + (r() - 0.5) * 16, y = rows[ri] * S - wh / 2 + (r() - 0.5) * 10;
      ctx.fillStyle = "rgba(0,0,0,.16)"; rr(ctx, x - 8, y - 8, ww + 16, wh + 16, 6); ctx.fill();
      drawWindow(ctx, x, y, ww, wh, { frame: ci === 1 ? "#2f6db0" : "#e9e4d8", glass: "#1a1a22", glassTop: "#38445c", sill: true });
    }
  }
  // blue-painted dado band (zellige-ish blue) at the bottom
  const g = ctx.createLinearGradient(0, S - 70, 0, S);
  g.addColorStop(0, "rgba(47,110,176,0)"); g.addColorStop(0.3, "rgba(47,110,176,.75)"); g.addColorStop(1, "rgba(35,85,140,.9)");
  ctx.fillStyle = g; ctx.fillRect(0, S - 70, S, 70);
  ctx.strokeStyle = "rgba(255,255,255,.4)"; ctx.lineWidth = 2;
  for (let i = 0; i < 16; i++) {
    ctx.beginPath(); ctx.arc(i * 32 + 16, S - 28, 9, 0, Math.PI * 2); ctx.stroke();
  }
  addGrain(ctx, S, S, 5, 6);
  return finish("facadeCasbah", c, { bumpStrength: 1.9 });
}

/** Brick building (school/YeMa pattern: red-white bands for iconic buildings, plain brick otherwise). */
export function facadeBrick(banded = false) {
  const key = "facadeBrick" + (banded ? "B" : "P");
  if (cache.has(key)) return cache.get(key);
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = banded ? "#efe9dc" : "#b65a3c"; ctx.fillRect(0, 0, S, S);
  const bh = 16, bw = 46;
  if (!banded) {
    const r = mulberry32(71);
    for (let y = 0; y < S; y += bh) {
      const off = (y / bh) % 2 ? bw / 2 : 0;
      for (let x = -bw; x < S + bw; x += bw) {
        const shade = 0.82 + r() * 0.3;
        ctx.fillStyle = `rgb(${Math.floor(182 * shade)},${Math.floor(90 * shade)},${Math.floor(60 * shade)})`;
        ctx.fillRect(x + off + 1, y + 1, bw - 2, bh - 2);
      }
    }
    ctx.strokeStyle = "rgba(230,220,205,.55)"; ctx.lineWidth = 1.4;
    for (let y = 0; y <= S; y += bh) { ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(S, y); ctx.stroke(); }
  } else {
    // red/white banded (like a famous Constantine school) — horizontal white bands with red brick between
    for (let y = 0; y < S; y += 86) {
      ctx.fillStyle = "#b8492f"; ctx.fillRect(0, y, S, 58);
      ctx.fillStyle = "rgba(255,255,255,.14)"; ctx.fillRect(0, y, S, 3);
      ctx.fillStyle = "rgba(0,0,0,.18)"; ctx.fillRect(0, y + 56, S, 3);
      // brick joints in red bands
      ctx.strokeStyle = "rgba(60,20,10,.28)"; ctx.lineWidth = 1;
      for (let by = y + 12; by < y + 58; by += 14) { ctx.beginPath(); ctx.moveTo(0, by); ctx.lineTo(S, by); ctx.stroke(); }
    }
  }
  // windows in 3 rows × 3 cols
  for (let ry = 0; ry < 3; ry++) for (let cx = 0; cx < 3; cx++) {
    const x = (S / 3) * cx + S / 12 - 22, y = (S / 3) * ry + 28;
    drawWindow(ctx, x, y, 48, 84, { frame: "#efe9dc", glass: "#121b28", glassTop: "#3a5878", arch: ry === 0 });
  }
  addGrain(ctx, S, S, 9, 6);
  return finish(key, c, { bumpStrength: 2.1 });
}

/** M'zab (Ghardaia) facade: whitewashed with small deep niches and a pointed-arch door. */
export function facadeMzab() {
  if (cache.has("facadeMzab")) return cache.get("facadeMzab");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#f1e7dc"; ctx.fillRect(0, 0, S, S);
  blotches(ctx, S, S, 61, 24, "180,120,100", 0.08, 20, 80);
  blotches(ctx, S, S, 62, 20, "255,255,255", 0.12, 20, 60);
  for (let ry = 0; ry < 4; ry++) for (let cx = 0; cx < 4; cx++) {
    if ((rx(ry, cx) % 3) === 0) continue;
    const x = cx * 128 + 42, y = ry * 128 + 34;
    drawWindow(ctx, x, y, 44, 56, { frame: "#d9c9b4", glass: "#1b1410", glassTop: "#3a2a20", arch: true, sill: false });
  }
  // ochre base band
  ctx.fillStyle = "rgba(196,140,84,.55)"; ctx.fillRect(0, S - 46, S, 46);
  ctx.fillStyle = "rgba(0,0,0,.18)"; ctx.fillRect(0, S - 48, S, 3);
  addGrain(ctx, S, S, 11, 5);
  return finish("facadeMzab", c, { bumpStrength: 1.7 });
  function rx(a, b) { return (a * 7 + b * 13) % 8; }
}

/** Andalusian (Tlemcen): horseshoe arches, zellige band, whitewash. */
export function facadeAndalus() {
  if (cache.has("facadeAndalus")) return cache.get("facadeAndalus");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#f4efe4"; ctx.fillRect(0, 0, S, S);
  blotches(ctx, S, S, 81, 18, "60,90,140", 0.05, 20, 70);
  // zellige frieze across the middle
  drawZelligeBand(ctx, 0, S * 0.46, S, 34);
  for (let cx = 0; cx < 3; cx++) {
    const cx0 = cx * (S / 3) + S / 6;
    // horseshoe arch outline
    ctx.strokeStyle = "#c9a25c"; ctx.lineWidth = 10;
    ctx.beginPath(); ctx.arc(cx0, 150, 46, Math.PI * 1.12, Math.PI * 1.88); ctx.stroke();
    drawWindow(ctx, cx0 - 30, 120, 60, 110, { frame: "#e8dcc4", glass: "#20140e", glassTop: "#4a3020", arch: true, sill: false });
  }
  // lower row: small arched windows
  for (let cx = 0; cx < 4; cx++) {
    const x = cx * 128 + 44, y = 350;
    drawWindow(ctx, x, y, 40, 64, { frame: "#c9a25c", glass: "#1a120c", glassTop: "#3c2a1c", arch: true, sill: false });
  }
  addGrain(ctx, S, S, 13, 5);
  return finish("facadeAndalus", c, { bumpStrength: 2.0 });
}

/* ───────────────────────── decorative ───────────────────────── */

/** classic Algerian zellige tile: 8-point star + cross in green / white / gold / blue */
export function zellige() {
  if (cache.has("zellige")) return cache.get("zellige");
  const S = 256; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#f7f2e6"; ctx.fillRect(0, 0, S, S);
  const n = 4, cell = S / n;
  const cols = ["#0a6b3d", "#f7f2e6", "#1d4e89", "#c9a25c", "#0a6b3d", "#f7f2e6", "#b8862b", "#1d4e89"];
  let k = 0;
  for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) {
    const cx = i * cell + cell / 2, cy = j * cell + cell / 2;
    ctx.fillStyle = "#e9dfc8"; ctx.fillRect(i * cell, j * cell, cell, cell);
    // 8-point star
    ctx.save(); ctx.translate(cx, cy); ctx.rotate(Math.PI / 4);
    ctx.fillStyle = cols[(k * 3 + 0) % cols.length];
    ctx.beginPath();
    for (let p = 0; p < 8; p++) {
      const a = (p / 8) * Math.PI * 2;
      const rad = p % 2 ? cell * 0.2 : cell * 0.44;
      ctx.lineTo(Math.cos(a) * rad, Math.sin(a) * rad);
    }
    ctx.closePath(); ctx.fill();
    ctx.strokeStyle = "rgba(20,30,40,.55)"; ctx.lineWidth = 2; ctx.stroke();
    ctx.rotate(-Math.PI / 4);
    ctx.fillStyle = cols[(k * 5 + 2) % cols.length];
    ctx.beginPath(); ctx.arc(0, 0, cell * 0.14, 0, Math.PI * 2); ctx.fill();
    ctx.restore();
    // corner triangles (cross arms)
    ctx.fillStyle = cols[(k + 4) % cols.length];
    for (const [dx, dy] of [[0, 0], [1, 0], [0, 1], [1, 1]]) {
      ctx.beginPath();
      ctx.moveTo(i * cell + dx * cell, j * cell + dy * cell);
      ctx.lineTo(i * cell + dx * cell + (dx ? -cell * 0.24 : cell * 0.24), j * cell + dy * cell);
      ctx.lineTo(i * cell + dx * cell, j * cell + dy * cell + (dy ? -cell * 0.24 : cell * 0.24));
      ctx.closePath(); ctx.fill();
    }
    k++;
  }
  // grout lines
  ctx.strokeStyle = "rgba(60,50,35,.35)"; ctx.lineWidth = 1.5;
  for (let i = 0; i <= n; i++) {
    ctx.beginPath(); ctx.moveTo(i * cell, 0); ctx.lineTo(i * cell, S); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(0, i * cell); ctx.lineTo(S, i * cell); ctx.stroke();
  }
  addGrain(ctx, S, S, 17, 5);
  return finish("zellige", c, { bumpStrength: 2.4 });
}

function drawZelligeBand(ctx, x, y, w, h) {
  const cols = ["#0a6b3d", "#1d4e89", "#c9a25c", "#f7f2e6", "#b23a2a"];
  const cell = h;
  for (let i = 0; i < w / cell; i++) {
    const cx = x + i * cell + cell / 2, cy = y + cell / 2;
    ctx.fillStyle = "#f3ecdc"; ctx.fillRect(x + i * cell, y, cell, cell);
    ctx.save(); ctx.translate(cx, cy); ctx.rotate(Math.PI / 4);
    ctx.fillStyle = cols[(i * 2) % cols.length];
    ctx.beginPath();
    for (let p = 0; p < 8; p++) { const a = (p / 8) * Math.PI * 2, rad = p % 2 ? cell * 0.2 : cell * 0.46; ctx.lineTo(Math.cos(a) * rad, Math.sin(a) * rad); }
    ctx.closePath(); ctx.fill(); ctx.restore();
    ctx.fillStyle = cols[(i * 3 + 1) % cols.length];
    ctx.beginPath(); ctx.arc(cx, cy, cell * 0.12, 0, Math.PI * 2); ctx.fill();
  }
  ctx.strokeStyle = "rgba(30,25,15,.5)"; ctx.lineWidth = 2; ctx.strokeRect(x, y, w, h);
}

/** geometric tile floor / medina paving (terracotta + cream + blue) */
export function mosaicFloor() {
  if (cache.has("mosaicFloor")) return cache.get("mosaicFloor");
  const S = 256; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#d8c4a4"; ctx.fillRect(0, 0, S, S);
  const n = 4, cell = S / n;
  for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) {
    const cx = i * cell + cell / 2, cy = j * cell + cell / 2;
    ctx.fillStyle = (i + j) % 2 ? "#b8673f" : "#e7d7bb"; ctx.fillRect(i * cell, j * cell, cell, cell);
    ctx.save(); ctx.translate(cx, cy); ctx.rotate(Math.PI / 4);
    ctx.fillStyle = (i + j) % 2 ? "#2f5f8f" : "#8a4a2c";
    ctx.fillRect(-cell * 0.26, -cell * 0.26, cell * 0.52, cell * 0.52);
    ctx.restore();
  }
  ctx.strokeStyle = "rgba(70,50,30,.45)"; ctx.lineWidth = 1.6;
  for (let i = 0; i <= n; i++) {
    ctx.beginPath(); ctx.moveTo(i * cell, 0); ctx.lineTo(i * cell, S); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(0, i * cell); ctx.lineTo(S, i * cell); ctx.stroke();
  }
  addGrain(ctx, S, S, 21, 6);
  return finish("mosaicFloor", c, { bumpStrength: 2.0 });
}

/** terracotta barrel roof tiles */
export function roofTile() {
  if (cache.has("roofTile")) return cache.get("roofTile");
  const S = 256; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#a24a2a"; ctx.fillRect(0, 0, S, S);
  const r = mulberry32(23);
  const rowH = 32, colW = 26;
  for (let y = 0; y < S; y += rowH) {
    for (let x = -colW; x < S + colW; x += colW) {
      const shade = 0.82 + r() * 0.32;
      const g = ctx.createLinearGradient(x, 0, x + colW, 0);
      g.addColorStop(0, `rgba(60,20,8,.45)`);
      g.addColorStop(0.35, `rgb(${Math.floor(190 * shade)},${Math.floor(95 * shade)},${Math.floor(55 * shade)})`);
      g.addColorStop(0.7, `rgb(${Math.floor(205 * shade)},${Math.floor(105 * shade)},${Math.floor(62 * shade)})`);
      g.addColorStop(1, `rgba(60,20,8,.5)`);
      ctx.fillStyle = g; ctx.fillRect(x + 1, y, colW - 2, rowH - 2);
    }
    ctx.fillStyle = "rgba(40,12,4,.5)"; ctx.fillRect(0, y + rowH - 3, S, 3);
  }
  addGrain(ctx, S, S, 25, 7);
  return finish("roofTile", c, { bumpStrength: 3.0 });
}

/** asphalt with fine aggregate + cracks. tintable (near-white gray? no — keep dark asphalt) */
export function asphalt() {
  if (cache.has("asphalt")) return cache.get("asphalt");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#2b2f36"; ctx.fillRect(0, 0, S, S);
  blotches(ctx, S, S, 91, 30, "120,130,145", 0.08, 20, 90);
  blotches(ctx, S, S, 92, 30, "0,0,0", 0.2, 20, 90);
  const r = mulberry32(93);
  for (let i = 0; i < 2200; i++) {
    ctx.fillStyle = `rgba(${160 + r() * 70},${160 + r() * 70},${165 + r() * 70},${0.1 + r() * 0.2})`;
    ctx.fillRect(r() * S, r() * S, 1.6, 1.6);
  }
  // cracks
  ctx.strokeStyle = "rgba(8,10,12,.6)"; ctx.lineWidth = 1.4;
  for (let i = 0; i < 5; i++) {
    let x = r() * S, y = r() * S; ctx.beginPath(); ctx.moveTo(x, y);
    for (let s = 0; s < 14; s++) { x += (r() - 0.5) * 34; y += r() * 22; ctx.lineTo(x, y); }
    ctx.stroke();
  }
  return finish("asphalt", c, { bumpStrength: 1.5 });
}

/** sidewalk pavers (light beige) */
export function sidewalk() {
  if (cache.has("sidewalk")) return cache.get("sidewalk");
  const S = 256; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#c9c2b2"; ctx.fillRect(0, 0, S, S);
  const n = 4, cell = S / n;
  const r = mulberry32(95);
  for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) {
    const sh = 0.9 + r() * 0.18;
    ctx.fillStyle = `rgb(${Math.floor(205 * sh)},${Math.floor(198 * sh)},${Math.floor(180 * sh)})`;
    ctx.fillRect(i * cell + 2, j * cell + 2, cell - 4, cell - 4);
    ctx.fillStyle = "rgba(255,255,255,.14)"; ctx.fillRect(i * cell + 2, j * cell + 2, cell - 4, 3);
  }
  ctx.strokeStyle = "rgba(90,82,66,.45)"; ctx.lineWidth = 2;
  for (let i = 0; i <= n; i++) {
    ctx.beginPath(); ctx.moveTo(i * cell, 0); ctx.lineTo(i * cell, S); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(0, i * cell); ctx.lineTo(S, i * cell); ctx.stroke();
  }
  blotches(ctx, S, S, 96, 12, "80,70,50", 0.1, 14, 50);
  addGrain(ctx, S, S, 97, 6);
  return finish("sidewalk", c, { bumpStrength: 1.8 });
}

/** steppe grass (olive / straw) — tileable ground detail */
export function grass() {
  if (cache.has("grass")) return cache.get("grass");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#7c8a4a"; ctx.fillRect(0, 0, S, S);
  blotches(ctx, S, S, 101, 40, "160,150,80", 0.22, 20, 90);
  blotches(ctx, S, S, 102, 40, "60,80,40", 0.22, 20, 90);
  blotches(ctx, S, S, 103, 20, "120,100,60", 0.16, 30, 90);
  const r = mulberry32(104);
  for (let i = 0; i < 5200; i++) {
    const x = r() * S, y = r() * S;
    const g = 90 + r() * 70;
    ctx.strokeStyle = `rgba(${Math.floor(g * 0.9)},${Math.floor(g * 1.05)},${Math.floor(g * 0.55)},${0.25 + r() * 0.35})`;
    ctx.lineWidth = 1.1;
    ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x + (r() - 0.5) * 5, y - 3 - r() * 5); ctx.stroke();
  }
  addGrain(ctx, S, S, 105, 8);
  return finish("grass", c, { bumpStrength: 1.4 });
}

/** desert sand with ripples */
export function sand() {
  if (cache.has("sand")) return cache.get("sand");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#cf9f5a"; ctx.fillRect(0, 0, S, S);
  blotches(ctx, S, S, 111, 30, "255,220,160", 0.25, 30, 100);
  blotches(ctx, S, S, 112, 30, "150,100,50", 0.2, 30, 100);
  // ripple bands
  for (let y = 0; y < S; y += 26) {
    ctx.strokeStyle = "rgba(120,80,35,.24)"; ctx.lineWidth = 5;
    ctx.beginPath();
    for (let x = 0; x <= S; x += 16) ctx.lineTo(x, y + Math.sin(x * 0.03 + y * 0.05) * 7);
    ctx.stroke();
    ctx.strokeStyle = "rgba(255,230,180,.28)"; ctx.lineWidth = 3;
    ctx.beginPath();
    for (let x = 0; x <= S; x += 16) ctx.lineTo(x, y + 6 + Math.sin(x * 0.03 + y * 0.05) * 7);
    ctx.stroke();
  }
  addGrain(ctx, S, S, 113, 9);
  return finish("sand", c, { bumpStrength: 2.0 });
}

/** rocky cliff / mountain rock */
export function rock() {
  if (cache.has("rock")) return cache.get("rock");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#8a7f6e"; ctx.fillRect(0, 0, S, S);
  const r = mulberry32(121);
  for (let i = 0; i < 60; i++) {
    const x = r() * S, y = r() * S, w = 30 + r() * 90, h = 14 + r() * 50;
    ctx.save(); ctx.translate(x, y); ctx.rotate((r() - 0.5) * 1);
    const sh = 0.7 + r() * 0.55;
    ctx.fillStyle = `rgb(${Math.floor(140 * sh)},${Math.floor(128 * sh)},${Math.floor(110 * sh)})`;
    ctx.beginPath(); ctx.moveTo(-w / 2, 0); ctx.lineTo(-w / 4, -h); ctx.lineTo(w / 3, -h * 0.8); ctx.lineTo(w / 2, 0); ctx.closePath(); ctx.fill();
    ctx.strokeStyle = "rgba(30,25,20,.45)"; ctx.lineWidth = 2; ctx.stroke();
    // highlight facet
    ctx.fillStyle = "rgba(255,240,210,.14)";
    ctx.beginPath(); ctx.moveTo(-w / 4, -h); ctx.lineTo(w / 3, -h * 0.8); ctx.lineTo(0, -h * 0.3); ctx.closePath(); ctx.fill();
    ctx.restore();
  }
  blotches(ctx, S, S, 122, 30, "40,35,28", 0.22, 20, 80);
  addGrain(ctx, S, S, 123, 10);
  return finish("rock", c, { bumpStrength: 3.0 });
}

/** wood planks */
export function wood() {
  if (cache.has("wood")) return cache.get("wood");
  const S = 256; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#8a5a32"; ctx.fillRect(0, 0, S, S);
  const r = mulberry32(131);
  const planks = 4, pw = S / planks;
  for (let p = 0; p < planks; p++) {
    const sh = 0.85 + r() * 0.3;
    ctx.fillStyle = `rgb(${Math.floor(138 * sh)},${Math.floor(90 * sh)},${Math.floor(50 * sh)})`;
    ctx.fillRect(p * pw + 1, 0, pw - 2, S);
    for (let i = 0; i < 22; i++) {
      const x = p * pw + 3 + r() * (pw - 6);
      ctx.strokeStyle = `rgba(50,28,10,${0.12 + r() * 0.2})`; ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x + (r() - 0.5) * 8, S); ctx.stroke();
    }
    ctx.fillStyle = "rgba(20,10,4,.55)"; ctx.fillRect(p * pw, 0, 2, S);
  }
  addGrain(ctx, S, S, 133, 6);
  return finish("wood", c, { bumpStrength: 2.0 });
}

/** white marble with green/red veins */
export function marble() {
  if (cache.has("marble")) return cache.get("marble");
  const S = 256; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#eeeae2"; ctx.fillRect(0, 0, S, S);
  const r = mulberry32(141);
  for (let i = 0; i < 9; i++) {
    const col = i % 3 === 0 ? "rgba(20,110,60,.35)" : i % 3 === 1 ? "rgba(170,40,35,.28)" : "rgba(120,120,125,.3)";
    ctx.strokeStyle = col; ctx.lineWidth = 1 + r() * 2.4;
    let x = r() * S, y = r() * S; ctx.beginPath(); ctx.moveTo(x, y);
    for (let s = 0; s < 8; s++) { x += (r() - 0.35) * 70; y += (r() - 0.4) * 60; ctx.lineTo(x, y); }
    ctx.stroke();
  }
  blotches(ctx, S, S, 142, 14, "255,255,255", 0.3, 20, 70);
  addGrain(ctx, S, S, 143, 3);
  return finish("marble", c, { bumpStrength: 0.6 });
}

/** brushed metal */
export function metal() {
  if (cache.has("metal")) return cache.get("metal");
  const S = 128; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#b8bec6"; ctx.fillRect(0, 0, S, S);
  const r = mulberry32(151);
  for (let i = 0; i < 140; i++) {
    ctx.strokeStyle = `rgba(${r() < 0.5 ? "255,255,255" : "40,44,50"},${0.05 + r() * 0.12})`;
    ctx.lineWidth = 1;
    const y = r() * S;
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(S, y + (r() - 0.5) * 3); ctx.stroke();
  }
  return finish("metal", c, { bumpStrength: 0.8 });
}

/** Berber rug / tent fabric — diamonds on red */
export function carpet() {
  if (cache.has("carpet")) return cache.get("carpet");
  const S = 256; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#8f1d1d"; ctx.fillRect(0, 0, S, S);
  // borders
  ctx.fillStyle = "#1b1410"; ctx.fillRect(0, 0, S, 22); ctx.fillRect(0, S - 22, S, 22);
  ctx.fillStyle = "#efe6d2"; ctx.fillRect(0, 22, S, 6); ctx.fillRect(0, S - 28, S, 6);
  for (let x = 0; x < S; x += 16) {
    ctx.fillStyle = x % 32 ? "#d9a441" : "#efe6d2";
    ctx.beginPath(); ctx.moveTo(x + 8, 3); ctx.lineTo(x + 14, 11); ctx.lineTo(x + 8, 19); ctx.lineTo(x + 2, 11); ctx.closePath(); ctx.fill();
    ctx.beginPath(); ctx.moveTo(x + 8, S - 19); ctx.lineTo(x + 14, S - 11); ctx.lineTo(x + 8, S - 3); ctx.lineTo(x + 2, S - 11); ctx.closePath(); ctx.fill();
  }
  // big diamonds centre
  for (let i = 0; i < 3; i++) {
    const cx = S * (0.2 + i * 0.3), cy = S / 2;
    for (let ring = 0; ring < 3; ring++) {
      ctx.strokeStyle = ring % 2 ? "#efe6d2" : "#1b1410"; ctx.lineWidth = 5;
      const s = 30 + ring * 22;
      ctx.beginPath(); ctx.moveTo(cx, cy - s * 1.5); ctx.lineTo(cx + s, cy); ctx.lineTo(cx, cy + s * 1.5); ctx.lineTo(cx - s, cy); ctx.closePath(); ctx.stroke();
    }
  }
  ctx.fillStyle = "rgba(255,255,255,.06)"; ctx.fillRect(0, 28, S, S - 56);
  addGrain(ctx, S, S, 161, 7);
  return finish("carpet", c, { bumpStrength: 1.5, repeat: [1, 1] });
}

/** carved stone panel for the Maqam — big geometric circle + Kufic-style strokes */
export function monumentPanel() {
  if (cache.has("monumentPanel")) return cache.get("monumentPanel");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.fillStyle = "#efe9db"; ctx.fillRect(0, 0, S, S);
  // stone ashlar joints
  ctx.strokeStyle = "rgba(120,110,90,.35)"; ctx.lineWidth = 2;
  for (let y = 0; y < S; y += 64) {
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(S, y); ctx.stroke();
    const off = (y / 64) % 2 ? 48 : 0;
    for (let x = off; x < S; x += 96) { ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x, y + 64); ctx.stroke(); }
  }
  blotches(ctx, S, S, 171, 22, "150,130,100", 0.1, 16, 70);
  // big geometric medallion
  const cx = S / 2, cy = S / 2;
  ctx.strokeStyle = "#b8923e"; ctx.lineWidth = 10;
  ctx.beginPath(); ctx.arc(cx, cy, 150, 0, Math.PI * 2); ctx.stroke();
  ctx.lineWidth = 4; ctx.beginPath(); ctx.arc(cx, cy, 124, 0, Math.PI * 2); ctx.stroke();
  ctx.strokeStyle = "rgba(184,146,62,.9)"; ctx.lineWidth = 5;
  for (let i = 0; i < 16; i++) {
    const a = (i / 16) * Math.PI * 2;
    ctx.save(); ctx.translate(cx, cy); ctx.rotate(a);
    ctx.beginPath(); ctx.moveTo(60, 0); ctx.lineTo(118, 0); ctx.lineTo(118, 20); ctx.lineTo(84, 20); ctx.closePath(); ctx.stroke();
    ctx.restore();
  }
  ctx.save(); ctx.translate(cx, cy);
  for (let k = 0; k < 2; k++) {
    ctx.save(); ctx.rotate((k * Math.PI) / 4);
    ctx.strokeRect(-84, -84, 168, 168);
    ctx.restore();
  }
  ctx.beginPath(); ctx.arc(0, 0, 40, 0, Math.PI * 2); ctx.fillStyle = "#b8923e"; ctx.fill();
  ctx.beginPath(); ctx.arc(0, 0, 26, 0, Math.PI * 2); ctx.fillStyle = "#efe9db"; ctx.fill();
  ctx.fillStyle = "#b8923e"; ctx.beginPath(); ctx.arc(0, 0, 10, 0, Math.PI * 2); ctx.fill();
  ctx.restore();
  // horizontal kufic-like band at bottom
  ctx.strokeStyle = "rgba(94,74,36,.8)"; ctx.lineWidth = 5; ctx.lineCap = "square";
  ctx.beginPath();
  let x = 40; ctx.moveTo(x, 444);
  const r = mulberry32(172);
  for (let i = 0; i < 16; i++) {
    const t = r();
    if (t < 0.3) { x += 22; ctx.lineTo(x, 444); ctx.lineTo(x, 418); x += 4; ctx.lineTo(x, 418); }
    else if (t < 0.6) { x += 12; ctx.lineTo(x, 444); ctx.lineTo(x, 466); x += 10; ctx.lineTo(x, 466); }
    else { x += 26; ctx.lineTo(x, 444); }
  }
  ctx.stroke();
  addGrain(ctx, S, S, 173, 6);
  return finish("monumentPanel", c, { bumpStrength: 2.6 });
}

/** abstract Arabic calligraphy strokes (alpha) — used as a dark relief decal */
export function calligraphy() {
  if (cache.has("calligraphy")) return cache.get("calligraphy");
  const S = 512; const { c, ctx } = canvas2d(S, S);
  ctx.clearRect(0, 0, S, S);
  const r = mulberry32(181);
  // stylised flowing strokes inspired by thuluth: verticals + bowls + dots
  const strokes = [
    [80, 300, 60, 90], [170, 300, 130, 320], [250, 310, 210, 330], [330, 290, 300, 340],
    [400, 300, 380, 330], [120, 200, 60, 160], [200, 220, 170, 150], [270, 200, 290, 150], [350, 230, 420, 150],
  ];
  ctx.lineCap = "round"; ctx.lineJoin = "round";
  for (const [x0, y0, cx, cy] of strokes) {
    ctx.strokeStyle = "rgba(24,32,44,.92)";
    ctx.lineWidth = 14 + r() * 10;
    ctx.beginPath(); ctx.moveTo(x0, y0);
    ctx.quadraticCurveTo((x0 + cx) / 2 + (r() - 0.5) * 60, Math.min(y0, cy) - 30, cx, cy);
    ctx.stroke();
  }
  for (let i = 0; i < 14; i++) {
    ctx.fillStyle = "rgba(24,32,44,.92)";
    ctx.beginPath(); ctx.arc(80 + r() * 380, 100 + r() * 280, 4 + r() * 7, 0, Math.PI * 2); ctx.fill();
  }
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.needsUpdate = true;
  const res = { map: t, bump: null, rough: null };
  cache.set("calligraphy", res);
  return res;
}

/** soft radial particles (smoke / steam) */
export function smokeSprite() {
  if (cache.has("smokeSprite")) return cache.get("smokeSprite");
  const S = 128; const { c, ctx } = canvas2d(S, S);
  const g = ctx.createRadialGradient(S / 2, S / 2, 4, S / 2, S / 2, S / 2);
  g.addColorStop(0, "rgba(255,255,255,.85)"); g.addColorStop(0.5, "rgba(255,255,255,.32)"); g.addColorStop(1, "rgba(255,255,255,0)");
  ctx.fillStyle = g; ctx.fillRect(0, 0, S, S);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace;
  const res = { map: t, bump: null, rough: null }; cache.set("smokeSprite", res); return res;
}

/** flame / ember sprite */
export function flameSprite() {
  if (cache.has("flameSprite")) return cache.get("flameSprite");
  const S = 128; const { c, ctx } = canvas2d(S, S);
  const g = ctx.createRadialGradient(S / 2, S / 2, 2, S / 2, S / 2, S / 2);
  g.addColorStop(0, "rgba(255,250,200,1)"); g.addColorStop(0.3, "rgba(255,190,60,.9)");
  g.addColorStop(0.65, "rgba(255,90,20,.55)"); g.addColorStop(1, "rgba(255,60,0,0)");
  ctx.fillStyle = g; ctx.fillRect(0, 0, S, S);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace;
  const res = { map: t, bump: null, rough: null }; cache.set("flameSprite", res); return res;
}

/** crosswalk stripes (alpha) — drawn across a road */
export function crosswalk() {
  if (cache.has("crosswalk")) return cache.get("crosswalk");
  const W = 256, H = 128; const { c, ctx } = canvas2d(W, H);
  ctx.clearRect(0, 0, W, H);
  ctx.fillStyle = "rgba(240,240,235,.92)";
  for (let i = 0; i < 8; i++) ctx.fillRect(6 + i * 32, 8, 18, H - 16);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace;
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  const res = { map: t, bump: null, rough: null }; cache.set("crosswalk", res); return res;
}

/** road centre dash line (alpha strip) */
export function roadDash() {
  if (cache.has("roadDash")) return cache.get("roadDash");
  const W = 256, H = 32; const { c, ctx } = canvas2d(W, H);
  ctx.clearRect(0, 0, W, H);
  ctx.fillStyle = "rgba(245,240,220,.92)";
  ctx.fillRect(8, 13, 120, 6);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace;
  t.wrapS = THREE.RepeatWrapping; t.wrapT = THREE.ClampToEdgeWrapping;
  const res = { map: t, bump: null, rough: null }; cache.set("roadDash", res); return res;
}

/** Algerian flag (green/white + red crescent & star) */
export function flagDZ() {
  if (cache.has("flagDZ")) return cache.get("flagDZ");
  const W = 256, H = 170; const { c, ctx } = canvas2d(W, H);
  const cx = W / 2, cy = H / 2;
  // green / white halves
  ctx.fillStyle = "#006233"; ctx.fillRect(0, 0, W / 2, H);
  ctx.fillStyle = "#ffffff"; ctx.fillRect(W / 2, 0, W / 2, H);
  // crescent = red disc with an offset disc "cut out" (filled with the flag colours underneath)
  ctx.save();
  ctx.beginPath(); ctx.arc(cx, cy, H * 0.34, 0, Math.PI * 2); ctx.fillStyle = "#d21034"; ctx.fill();
  ctx.beginPath(); ctx.arc(cx + H * 0.115, cy, H * 0.265, 0, Math.PI * 2); ctx.clip();
  ctx.fillStyle = "#006233"; ctx.fillRect(0, 0, W / 2, H);
  ctx.fillStyle = "#ffffff"; ctx.fillRect(W / 2, 0, W / 2, H);
  ctx.restore();
  // star opening to the right
  ctx.save(); ctx.translate(cx + H * 0.105, cy); ctx.fillStyle = "#d21034"; ctx.beginPath();
  for (let i = 0; i < 10; i++) { const a = -Math.PI / 2 + (i * Math.PI) / 5; const rad = i % 2 ? H * 0.07 : H * 0.175; ctx.lineTo(Math.cos(a) * rad, Math.sin(a) * rad); }
  ctx.closePath(); ctx.fill(); ctx.restore();
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace;
  const res = { map: t, bump: null, rough: null }; cache.set("flagDZ", res); return res;
}

/** drop everything (used when context restores) */
export function disposeAll() { cache.clear(); }
