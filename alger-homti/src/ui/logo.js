/**
 * ALGER HOMTI — hand-built animated title mark.
 *
 * No text pasted on a background: the logo is painted per frame on Canvas2D
 * with a chiselled bevel, molten gold edge, chromatic bloom passes, drifting
 * sand/hema grain, an animated light sweep and a crescent-star crest — the
 * GTA-meets-Amazon-Prime look the brief asked for, but unmistakably Algerian.
 */

const FONT_STACK = '"Anton", "PlexArabic", Impact, sans-serif';

export class LogoRenderer {
  constructor(canvas) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d');
    this.w = canvas.width;
    this.h = canvas.height;
    this.t = 0;
    this.letters = 'ALGER'.split('');
    this.accent = 'HOMTI';
    this.particles = Array.from({ length: 90 }, () => ({
      x: Math.random() * this.w,
      y: Math.random() * this.h,
      vx: -12 - Math.random() * 30,
      vy: -4 - Math.random() * 16,
      r: 0.6 + Math.random() * 2.2,
      a: 0.1 + Math.random() * 0.5,
      ph: Math.random() * 6.28,
    }));
    this._cache = null;
    this._buildStatic();
  }

  /** Pre-render the beveled wordmark once — it only changes with DPR. */
  _buildStatic() {
    const { w, h } = this;
    const c = document.createElement('canvas');
    c.width = w;
    c.height = h;
    const x = c.getContext('2d');

    // fit "ALGER" + "HOMTI" into 84% of the canvas width whatever the aspect
    let mainSize = h * 0.46;
    let accentSize = mainSize * 0.97;
    let gap = mainSize * 0.06;
    const measure = () => {
      x.font = `400 ${mainSize}px ${FONT_STACK}`;
      const a = x.measureText(this.letters.join('')).width;
      x.font = `400 ${accentSize}px ${FONT_STACK}`;
      const b = x.measureText(this.accent).width;
      return a + gap + b;
    };
    for (let i = 0; i < 24 && measure() > w * 0.84; i++) {
      mainSize *= 0.93;
      accentSize = mainSize * 0.97;
      gap = mainSize * 0.06;
    }
    const centerY = h * 0.42;

    x.textAlign = 'center';
    x.textBaseline = 'middle';

    // measure for the kerning layout
    x.font = `400 ${mainSize}px ${FONT_STACK}`;
    const mainW = x.measureText(this.letters.join('')).width;
    x.font = `400 ${accentSize}px ${FONT_STACK}`;
    const accentW = x.measureText(this.accent).width;
    let cx = (w - (mainW + gap + accentW)) / 2;
    x.textAlign = 'left';

    // --- ALGER: warm limestone white with a gold underside
    this._shoutText(x, this.letters.join(''), cx, centerY, mainSize, {
      face: '#f8f3e6',
      faceLow: '#d9c9a6',
      edge: 'rgba(84,62,30,0.9)',
      glow: 'rgba(255,214,140,0.55)',
    });
    cx += mainW + gap;

    // --- HOMTI: emerald flag green swept into gold
    this._shoutText(x, this.accent, cx, centerY, accentSize, {
      face: '#2ef08a',
      faceLow: '#0f7a4a',
      edge: 'rgba(6,52,32,0.95)',
      glow: 'rgba(60,255,160,0.65)',
      grad: ['#8affc2', '#22d97a', '#0c7f49'],
    });

    // --- star + crescent crest over the H of HOMTI
    const crestX = cx + accentW * 0.09;
    const crestY = centerY - accentSize * 0.52;
    this._crest(x, crestX, crestY, accentSize * 0.19);

    // --- Arabic line beneath
    x.textAlign = 'center';
    x.direction = 'rtl';
    x.font = `700 ${Math.round(h * 0.135)}px "PlexArabic", sans-serif`;
    x.fillStyle = 'rgba(255,246,225,0.94)';
    x.shadowColor = 'rgba(0,0,0,0.65)';
    x.shadowBlur = 14;
    x.fillText('الجزائر  •  همتي', w / 2, h * 0.86);
    x.shadowBlur = 0;

    // --- subtitle rule
    const ruleY = h * 0.965;
    const ruleW = w * 0.36;
    const g = x.createLinearGradient(w / 2 - ruleW / 2, 0, w / 2 + ruleW / 2, 0);
    g.addColorStop(0, 'rgba(255,200,87,0)');
    g.addColorStop(0.5, 'rgba(255,200,87,0.9)');
    g.addColorStop(1, 'rgba(255,200,87,0)');
    x.fillStyle = g;
    x.fillRect(w / 2 - ruleW / 2, ruleY, ruleW, 2);

    this._cache = c;
  }

  _shoutText(ctx, text, x, y, size, style) {
    ctx.save();
    ctx.font = `400 ${size}px ${FONT_STACK}`;
    ctx.lineJoin = 'round';
    ctx.miterLimit = 2;

    // outer bloom
    ctx.shadowColor = style.glow;
    ctx.shadowBlur = size * 0.32;
    ctx.fillStyle = 'rgba(255,255,255,0.001)';
    ctx.fillText(text, x, y);
    ctx.shadowBlur = 0;

    // soft slab extrusion (kept inside the glyph silhouette)
    for (let i = 7; i > 0; i--) {
      ctx.fillStyle = `rgba(6,32,20,${0.10 * (1 - i / 9)})`;
      ctx.fillText(text, x + i * 0.35, y + i * 1.05);
    }
    // contact shadow
    ctx.save();
    ctx.shadowColor = 'rgba(0,0,0,0.6)';
    ctx.shadowBlur = size * 0.12;
    ctx.shadowOffsetY = size * 0.05;
    ctx.fillStyle = 'rgba(0,0,0,0.35)';
    ctx.fillText(text, x, y);
    ctx.restore();

    // stroke
    ctx.lineWidth = size * 0.052;
    ctx.strokeStyle = style.edge;
    ctx.strokeText(text, x, y);

    // face gradient
    const grd = ctx.createLinearGradient(0, y - size * 0.5, 0, y + size * 0.52);
    if (style.grad) {
      style.grad.forEach((c, i) => grd.addColorStop(i / (style.grad.length - 1), c));
    } else {
      grd.addColorStop(0, '#ffffff');
      grd.addColorStop(0.42, style.face);
      grd.addColorStop(1, style.faceLow);
    }
    ctx.fillStyle = grd;
    ctx.fillText(text, x, y);

    // specular top bevel
    ctx.save();
    ctx.beginPath();
    ctx.rect(x, y - size * 0.62, ctx.measureText(text).width, size * 0.34);
    ctx.clip();
    ctx.fillStyle = 'rgba(255,255,255,0.5)';
    ctx.fillText(text, x - 1.5, y - 2.5);
    ctx.restore();

    // bottom rim light
    ctx.save();
    ctx.beginPath();
    ctx.rect(x, y + size * 0.24, ctx.measureText(text).width, size * 0.3);
    ctx.clip();
    ctx.fillStyle = style.grad ? 'rgba(255,220,140,0.28)' : 'rgba(255,215,150,0.4)';
    ctx.fillText(text, x + 1.5, y + 2.5);
    ctx.restore();

    ctx.restore();
  }

  _crest(ctx, x, y, r) {
    ctx.save();
    // crescent
    ctx.beginPath();
    ctx.arc(x, y, r, 0.5, Math.PI * 2 - 0.5);
    ctx.arc(x + r * 0.42, y, r * 0.86, Math.PI * 2 - 0.85, 0.85, true);
    ctx.closePath();
    const g = ctx.createLinearGradient(x - r, y - r, x + r, y + r);
    g.addColorStop(0, '#ffe9a8');
    g.addColorStop(0.5, '#ffc857');
    g.addColorStop(1, '#c98a12');
    ctx.fillStyle = g;
    ctx.shadowColor = 'rgba(255,200,87,0.85)';
    ctx.shadowBlur = r * 1.1;
    ctx.fill();
    // star
    ctx.beginPath();
    const sx = x + r * 0.72;
    const sy = y - r * 0.42;
    for (let i = 0; i < 10; i++) {
      const a = (i / 10) * Math.PI * 2 - Math.PI / 2;
      const rad = i % 2 ? r * 0.2 : r * 0.46;
      ctx.lineTo(sx + Math.cos(a) * rad, sy + Math.sin(a) * rad);
    }
    ctx.closePath();
    ctx.fillStyle = '#ffe9a8';
    ctx.fill();
    ctx.restore();
  }

  /** Per-frame: sweep, grain, sparks, camera shake on entrance. */
  render(dt, entrance = 1) {
    this.t += dt;
    const { ctx, w, h } = this;
    ctx.clearRect(0, 0, w, h);
    const ease = entrance < 1 ? 1 - Math.pow(1 - entrance, 3) : 1;
    const s = 0.92 + ease * 0.08;
    ctx.save();
    ctx.globalAlpha = ease;
    ctx.translate(w / 2, h * 0.5);
    ctx.scale(s, s);
    ctx.rotate((1 - ease) * -0.045);
    ctx.translate(-w / 2, -h * 0.5);
    ctx.drawImage(this._cache, 0, 0);

    // animated light sweep across the letters
    const sweep = ((this.t * 0.22) % 1.6) - 0.3;
    const sx = sweep * w;
    ctx.globalCompositeOperation = 'lighter';
    const g = ctx.createLinearGradient(sx - w * 0.16, 0, sx + w * 0.16, h * 0.5);
    g.addColorStop(0, 'rgba(255,255,255,0)');
    g.addColorStop(0.45, 'rgba(255,255,255,0.20)');
    g.addColorStop(0.5, 'rgba(255,255,255,0.34)');
    g.addColorStop(0.55, 'rgba(255,255,255,0.20)');
    g.addColorStop(1, 'rgba(255,255,255,0)');
    ctx.fillStyle = g;
    ctx.globalCompositeOperation = 'source-atop';
    ctx.fillRect(0, 0, w, h);

    // drifting hema / sand motes (they pick up the logo's colours)
    ctx.globalCompositeOperation = 'lighter';
    for (const p of this.particles) {
      p.x += p.vx * dt;
      p.y += p.vy * dt + Math.sin(this.t * 1.4 + p.ph) * 0.2;
      if (p.x < -10) {
        p.x = w + 10;
        p.y = Math.random() * h;
      }
      if (p.y < -10) p.y = h + 10;
      const a = p.a * (0.5 + 0.5 * Math.sin(this.t * 2.2 + p.ph));
      ctx.fillStyle = `rgba(255,215,150,${a * 0.55})`;
      ctx.beginPath();
      ctx.arc(p.x, p.y, p.r, 0, 6.28);
      ctx.fill();
    }
    ctx.restore();
    ctx.globalCompositeOperation = 'source-over';
  }
}

/** Icon / splash painter — used for the Android launcher + PWA manifest. */
export function paintIcon(size = 512) {
  const c = document.createElement('canvas');
  c.width = c.height = size;
  const x = c.getContext('2d');
  const g = x.createRadialGradient(size * 0.5, size * 0.34, size * 0.05, size * 0.5, size * 0.6, size * 0.78);
  g.addColorStop(0, '#0f3b26');
  g.addColorStop(0.55, '#062015');
  g.addColorStop(1, '#020a07');
  x.fillStyle = g;
  x.fillRect(0, 0, size, size);

  // emerald halo
  const halo = x.createRadialGradient(size * 0.5, size * 0.48, 0, size * 0.5, size * 0.48, size * 0.44);
  halo.addColorStop(0, 'rgba(0,220,130,0.35)');
  halo.addColorStop(1, 'rgba(0,220,130,0)');
  x.fillStyle = halo;
  x.fillRect(0, 0, size, size);

  // monument silhouette (three fronds)
  x.save();
  x.translate(size * 0.5, size * 0.82);
  x.fillStyle = 'rgba(232,226,212,0.15)';
  [-1, 0, 1].forEach((s) => {
    x.beginPath();
    x.moveTo(-size * 0.045, 0);
    x.quadraticCurveTo(s * size * 0.2, -size * 0.36, s * size * 0.33, -size * 0.66);
    x.quadraticCurveTo(s * size * 0.12, -size * 0.3, size * 0.045, 0);
    x.fill();
  });
  x.restore();

  x.textAlign = 'center';
  x.textBaseline = 'middle';
  x.font = `400 ${size * 0.215}px ${FONT_STACK}`;
  x.fillStyle = '#f8f3e6';
  x.shadowColor = 'rgba(0,0,0,0.8)';
  x.shadowBlur = size * 0.03;
  x.fillText('ALGER', size * 0.5, size * 0.40);
  const gg = x.createLinearGradient(0, size * 0.46, 0, size * 0.62);
  gg.addColorStop(0, '#8affc2');
  gg.addColorStop(1, '#12a35e');
  x.fillStyle = gg;
  x.fillText('HOMTI', size * 0.5, size * 0.585);
  x.shadowBlur = 0;
  x.font = `600 ${size * 0.078}px "PlexArabic", sans-serif`;
  x.direction = 'rtl';
  x.fillStyle = 'rgba(255,201,87,0.95)';
  x.fillText('الجزائر العاصمة', size * 0.5, size * 0.73);

  // gold crescent
  x.save();
  x.translate(size * 0.81, size * 0.19);
  const r = size * 0.07;
  x.beginPath();
  x.arc(0, 0, r, 0.5, Math.PI * 2 - 0.5);
  x.arc(r * 0.42, 0, r * 0.86, Math.PI * 2 - 0.85, 0.85, true);
  x.closePath();
  const cg = x.createLinearGradient(-r, -r, r, r);
  cg.addColorStop(0, '#ffe9a8');
  cg.addColorStop(1, '#c98a12');
  x.fillStyle = cg;
  x.fill();
  x.restore();
  return c;
}
