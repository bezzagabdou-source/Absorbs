/**
 * NEXUS ATELIER · قوالب ألعاب جاهزة (تُنتج ملف HTML واحد يعمل فورًا)
 * ---------------------------------------------------------------------------
 * كل قالب: canvas 2D، يدعم اللمس + الكيبورد، حفظ أفضل نتيجة، HUD عربي RTL،
 * بلا أي CDN — يعمل أوفلاين. القوالب ليست «ديمو» بل نقاط انطلاق قابلة للتوسيع.
 */

export type GameTemplateId = "neon-runner" | "sky-shooter" | "pixel-merge";

const CSS = `
  :root { --ink:#0b0e14; --panel:rgba(255,255,255,.06); --gold:#fbbf24; --brand:#d97757; --aqua:#22d3ee; }
  * { box-sizing:border-box; -webkit-tap-highlight-color:transparent; }
  html,body { margin:0; height:100%; background:var(--ink); color:#f3f3ee; font-family:system-ui,"Segoe UI",Tahoma,sans-serif; overflow:hidden; }
  #wrap { position:fixed; inset:0; display:flex; align-items:center; justify-content:center; }
  canvas { display:block; max-width:100vw; max-height:100vh; touch-action:none; }
  .hud { position:fixed; inset:0; pointer-events:none; display:flex; flex-direction:column; justify-content:space-between; }
  .top { display:flex; justify-content:space-between; align-items:flex-start; padding:calc(env(safe-area-inset-top,0px) + 10px) 14px 0; }
  .badge { background:var(--panel); backdrop-filter:blur(8px); border:1px solid rgba(255,255,255,.12); border-radius:12px; padding:6px 12px; font-weight:700; font-size:14px; letter-spacing:.5px; }
  .badge b { color:var(--gold); }
  .center { position:fixed; inset:0; display:flex; flex-direction:column; gap:14px; align-items:center; justify-content:center; background:radial-gradient(ellipse at center,rgba(11,14,20,.55),rgba(11,14,20,.92)); text-align:center; padding:24px; }
  .center h1 { margin:0; font-size:clamp(26px,6vw,44px); letter-spacing:2px; text-shadow:0 0 24px rgba(217,119,87,.55); }
  .center p { margin:0; color:#b0ad9e; max-width:420px; line-height:1.7; }
  button.play { pointer-events:auto; cursor:pointer; border:0; border-radius:999px; padding:14px 42px; font-size:18px; font-weight:800; letter-spacing:1px; color:#181816; background:linear-gradient(135deg,var(--gold),#f59e0b); box-shadow:0 8px 30px -8px rgba(251,191,36,.7); }
  button.play:active { transform:scale(.97); }
  .hide { display:none !important; }
  .touch { position:fixed; bottom:calc(env(safe-area-inset-bottom,0px) + 16px); left:0; right:0; display:flex; justify-content:space-between; padding:0 18px; pointer-events:none; }
  .touch .side { display:flex; gap:12px; }
  .touch button { pointer-events:auto; width:64px; height:64px; border-radius:50%; border:1px solid rgba(255,255,255,.18); background:rgba(255,255,255,.08); color:#fff; font-size:24px; }
  @media (hover:hover) and (pointer:fine) { .touch { display:none; } }
`;

const BASE_JS = `
  const CV = document.getElementById('c'), X = CV.getContext('2d');
  const BADGE = document.getElementById('score'), BEST = document.getElementById('best');
  const OVER = document.getElementById('over'), FINAL = document.getElementById('final'), AGAIN = document.getElementById('again');
  const DPR = Math.min(window.devicePixelRatio || 1, 2);
  let W = 0, H = 0, best = +(localStorage.getItem(KEY_BEST) || 0), running = false, score = 0;
  BEST.textContent = best;
  function resize() { W = CV.clientWidth; H = CV.clientHeight; CV.width = Math.round(W * DPR); CV.height = Math.round(H * DPR); }
  function fit() { CV.style.width = '100vw'; CV.style.height = '100vh'; resize(); }
  window.addEventListener('resize', fit);
  function saveBest() { if (score > best) { best = Math.round(score); localStorage.setItem(KEY_BEST, String(best)); BEST.textContent = best; } }
  function gameOver() { running = false; saveBest(); FINAL.textContent = Math.round(score); OVER.classList.remove('hide'); }
  function restart() { OVER.classList.add('hide'); score = 0; reset(); running = true; }
`;

export type GameTemplate = {
  id: GameTemplateId;
  name: string;
  emoji: string;
  desc: string;
  build: (title: string, accent: string) => string;
};

/* ─────────────────────────── 1 · Neon Runner ─────────────────────────── */

const runner: GameTemplate = {
  id: "neon-runner",
  name: "Neon Runner",
  emoji: "🏃",
  desc: "عدّاء لا نهائي: اقفز فوق العوائق واجمع النجوم — لمس أو مسافة.",
  build: (title, accent) => `<!doctype html>
<html lang="ar" dir="rtl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover,user-scalable=no">
<title>${title}</title><style>${CSS.replace(/--brand/g, accent)}</style></head>
<body>
<div id="wrap"><canvas id="c"></canvas></div>
<div class="hud"><div class="top"><div class="badge">النقاط <b id="score">0</b></div><div class="badge">الأفضل <b id="best">0</b></div></div></div>
<div class="touch"><div class="side"></div><div class="side"><button id="jump">⤒</button></div></div>
<div class="center" id="over"><h1>${title}</h1><p>اقفز فوق العوائق واجمع النجوم.<br>المسافة / اللمس / زر القفز.</p>
<button class="play" id="again">ابدأ اللعب</button><div class="badge hide" id="finalw">أفضل جولة: <b id="final">0</b></div></div>
<script>
(() => {
  const KEY_BEST = 'nx-runner-best';
  ${BASE_JS}
  const G = 2400, JUMP = -820, SPEED0 = 360;
  let p, obs, stars, t, speed, spawn, starT;
  function reset() {
    p = { x: W * 0.18, y: 0, vy: 0, w: 34, h: 46, on: true };
    obs = []; stars = []; t = 0; speed = SPEED0; spawn = 1.2; starT = 0.4; score = 0;
  }
  function ground() { return H - 64; }
  function jump() { if (running && p.on) { p.vy = JUMP; p.on = false; } }
  addEventListener('keydown', e => { if (e.code === 'Space' || e.code === 'ArrowUp') { e.preventDefault(); jump(); } });
  CV.addEventListener('pointerdown', e => { e.preventDefault(); jump(); });
  document.getElementById('jump').addEventListener('pointerdown', e => { e.preventDefault(); jump(); });
  let last = performance.now();
  function step(now) {
    const dt = Math.min(0.033, (now - last) / 1000); last = now;
    if (running) update(dt);
    draw();
    requestAnimationFrame(step);
  }
  function update(dt) {
    t += dt; speed += dt * 16;
    score += dt * speed * 0.02;
    BADGE.textContent = Math.round(score);
    p.vy += G * dt; p.y += p.vy * dt;
    if (p.y > 0) { p.y = 0; p.vy = 0; p.on = true; }
    spawn -= dt;
    if (spawn <= 0) {
      spawn = Math.max(0.55, 1.15 - t * 0.012);
      const big = Math.random() < 0.25;
      obs.push({ x: W + 40, w: big ? 46 : 30, h: big ? 58 : 40 });
    }
    starT -= dt;
    if (starT <= 0) { starT = 0.9; stars.push({ x: W + 30, y: -180 - Math.random() * 140 }); }
    for (const o of obs) o.x -= speed * dt;
    for (const s of stars) s.x -= speed * dt;
    obs = obs.filter(o => o.x > -80);
    stars = stars.filter(s => s.x > -40);
    for (const o of obs) {
      const oy = -o.h;
      if (p.x + p.w > o.x && p.x < o.x + o.w && p.y + p.h > oy && p.y < 0) { gameOver(); return; }
    }
    for (const s of stars) {
      if (Math.abs(s.x - (p.x + p.w / 2)) < 26 && Math.abs(s.y - (p.y + p.h / 2)) < 30) { s.dead = true; score += 25; }
    }
    stars = stars.filter(s => !s.dead);
  }
  function draw() {
    X.setTransform(DPR, 0, 0, DPR, 0, 0);
    const g = X.createLinearGradient(0, 0, 0, H);
    g.addColorStop(0, '#0b0e14'); g.addColorStop(1, '#141926');
    X.fillStyle = g; X.fillRect(0, 0, W, H);
    // نجوم خلفية
    X.fillStyle = 'rgba(255,255,255,.18)';
    for (let i = 0; i < 40; i++) {
      const sx = (i * 97 + (t * 30) % (W + 100)) % W;
      X.fillRect(sx, (i * 53) % (H * .6), 2, 2);
    }
    const gy = ground();
    X.fillStyle = '#1c2333'; X.fillRect(0, gy, W, H - gy);
    X.fillStyle = ${JSON.stringify(accent)}; X.fillRect(0, gy, W, 3);
    // اللاعب
    X.fillStyle = '#fbbf24';
    roundRect(p.x, gy + p.y - p.h, p.w, p.h, 8);
    X.fillStyle = '#181816';
    X.fillRect(p.x + p.w - 12, gy + p.y - p.h + 9, 4, 4);
    // عوائق
    for (const o of obs) {
      X.fillStyle = '#ef4444';
      roundRect(o.x, gy - o.h, o.w, o.h, 4);
      X.fillStyle = 'rgba(255,255,255,.25)';
      X.fillRect(o.x + 6, gy - o.h + 8, o.w - 12, 3);
    }
    // نجوم
    for (const s of stars) drawStar(s.x, s.y, 9, '#fde68a');
  }
  function drawStar(cx, cy, r, color) {
    X.save(); X.translate(cx, cy); X.fillStyle = color; X.beginPath();
    for (let i = 0; i < 10; i++) { const a = (i * Math.PI) / 5 - Math.PI / 2; const rr = i % 2 ? r * .45 : r; X.lineTo(Math.cos(a) * rr, Math.sin(a) * rr); }
    X.closePath(); X.fill(); X.restore();
  }
  function roundRect(x, y, w, h, r) {
    X.beginPath(); X.moveTo(x + r, y);
    X.arcTo(x + w, y, x + w, y + h, r); X.arcTo(x + w, y + h, x, y + h, r);
    X.arcTo(x, y + h, x, y, r); X.arcTo(x, y, x + w, y, r); X.closePath(); X.fill();
  }
  AGAIN.addEventListener('click', () => { document.getElementById('finalw').classList.remove('hide'); restart(); });
  fit(); reset(); requestAnimationFrame(step);
})();
</script></body></html>`,
};

/* ─────────────────────────── 2 · Sky Shooter ─────────────────────────── */

const shooter: GameTemplate = {
  id: "sky-shooter",
  name: "Sky Shooter",
  emoji: "🚀",
  desc: "دفاع عن السماء: حرّك المركبة وأسقط الأعداء — أسهم أو لمس.",
  build: (title, accent) => `<!doctype html>
<html lang="ar" dir="rtl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover,user-scalable=no">
<title>${title}</title><style>${CSS.replace(/--brand/g, accent)}</style></head>
<body>
<div id="wrap"><canvas id="c"></canvas></div>
<div class="hud"><div class="top"><div class="badge">النقاط <b id="score">0</b></div><div class="badge">الأفضل <b id="best">0</b></div></div></div>
<div class="center" id="over"><h1>${title}</h1><p>حرّك سفينتك وأطلق النار على الأعداء.<br>لا تدعهم يعبرون! اللمس للتحريك + إطلاق تلقائي.</p>
<button class="play" id="again">ابدأ اللعب</button><div class="badge hide" id="finalw">أفضل جولة: <b id="final">0</b></div></div>
<script>
(() => {
  const KEY_BEST = 'nx-shooter-best';
  ${BASE_JS}
  let ship, bullets, foes, t, fireT, spawnT, lives;
  function reset() {
    ship = { x: W / 2, y: H - 90, r: 20, cd: 0 };
    bullets = []; foes = []; t = 0; fireT = 0; spawnT = 1; lives = 3; score = 0;
  }
  const keys = new Set();
  addEventListener('keydown', e => keys.add(e.key));
  addEventListener('keyup', e => keys.delete(e.key));
  CV.addEventListener('pointermove', e => { const r = CV.getBoundingClientRect(); ship.x = e.clientX - r.left; });
  let last = performance.now();
  function step(now) {
    const dt = Math.min(0.033, (now - last) / 1000); last = now;
    if (running) update(dt);
    draw();
    requestAnimationFrame(step);
  }
  function update(dt) {
    t += dt;
    if (keys.has('ArrowLeft') || keys.has('a')) ship.x -= 420 * dt;
    if (keys.has('ArrowRight') || keys.has('d')) ship.x += 420 * dt;
    ship.x = Math.max(24, Math.min(W - 24, ship.x));
    ship.cd -= dt;
    fireT -= dt;
    if (fireT <= 0 && ship.cd <= 0) { bullets.push({ x: ship.x, y: ship.y - 22 }); ship.cd = 0.16; fireT = 0; }
    spawnT -= dt;
    if (spawnT <= 0) { spawnT = Math.max(0.24, 0.9 - t * 0.02); foes.push({ x: 30 + Math.random() * (W - 60), y: -30, vy: 90 + Math.random() * 90 + t * 6, r: 16 }); }
    for (const b of bullets) b.y -= 620 * dt;
    for (const f of foes) f.y += f.vy * dt;
    bullets = bullets.filter(b => b.y > -20);
    for (const f of foes) {
      for (const b of bullets) {
        if (!f.dead && Math.hypot(b.x - f.x, b.y - f.y) < f.r + 5) { f.dead = true; b.dead = true; score += 10; }
      }
      if (!f.dead && f.y > H + 20) { f.dead = true; lives--; if (lives <= 0) { gameOver(); return; } }
      if (!f.dead && Math.hypot(f.x - ship.x, f.y - ship.y) < f.r + ship.r) { f.dead = true; lives--; if (lives <= 0) { gameOver(); return; } }
    }
    bullets = bullets.filter(b => !b.dead);
    foes = foes.filter(f => !f.dead);
    BADGE.textContent = Math.round(score);
  }
  function draw() {
    X.setTransform(DPR, 0, 0, DPR, 0, 0);
    const g = X.createLinearGradient(0, 0, 0, H);
    g.addColorStop(0, '#0b0e14'); g.addColorStop(.7, '#101726'); g.addColorStop(1, '#1a2233');
    X.fillStyle = g; X.fillRect(0, 0, W, H);
    for (let i = 0; i < 60; i++) {
      const sy = (i * 73 + t * 60) % H;
      X.fillStyle = 'rgba(255,255,255,.22)'; X.fillRect((i * 137) % W, sy, 1.6, 1.6);
    }
    // سفينة
    X.fillStyle = ${JSON.stringify(accent)};
    X.beginPath(); X.moveTo(ship.x, ship.y - 22); X.lineTo(ship.x - 18, ship.y + 16); X.lineTo(ship.x + 18, ship.y + 16); X.closePath(); X.fill();
    X.fillStyle = 'rgba(34,211,238,.85)'; X.fillRect(ship.x - 4, ship.y + 14, 8, 14);
    // رصاص
    X.fillStyle = '#fde68a';
    for (const b of bullets) X.fillRect(b.x - 2, b.y - 8, 4, 12);
    // أعداء
    for (const f of foes) {
      X.fillStyle = '#ef4444';
      X.beginPath(); X.arc(f.x, f.y, f.r, 0, Math.PI * 2); X.fill();
      X.fillStyle = 'rgba(0,0,0,.4)'; X.beginPath(); X.arc(f.x, f.y, f.r * .55, 0, Math.PI * 2); X.fill();
    }
    // أرواح
    for (let i = 0; i < lives; i++) {
      X.fillStyle = '#f43f5e'; X.beginPath(); X.arc(20 + i * 26, 84, 8, 0, Math.PI * 2); X.fill();
    }
  }
  AGAIN.addEventListener('click', () => { document.getElementById('finalw').classList.remove('hide'); restart(); });
  fit(); reset(); requestAnimationFrame(step);
})();
</script></body></html>`,
};

/* ─────────────────────────── 3 · Pixel Merge ─────────────────────────── */

const merge: GameTemplate = {
  id: "pixel-merge",
  name: "Pixel Merge",
  emoji: "🧩",
  desc: "ألغاز الدمج: حرّك البلاطات بأسهم/سحب وأدمج المتشابه — هدف 2048+.",
  build: (title, accent) => `<!doctype html>
<html lang="ar" dir="rtl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover,user-scalable=no">
<title>${title}</title><style>${CSS.replace(/--brand/g, accent)}
.board { position:fixed; inset:0; display:grid; place-items:center; padding:70px 14px 90px; }
.tiles { position:relative; width:min(92vw,420px); aspect-ratio:1; background:#141a26; border-radius:18px; padding:10px; display:grid; grid-template-columns:repeat(4,1fr); gap:10px; }
.cell { background:rgba(255,255,255,.05); border-radius:12px; display:grid; place-items:center; font-weight:800; font-size:clamp(18px,5vw,30px); color:#fff; transition:transform .08s; }
.v2{background:#3b4256}.v4{background:#4a5169}.v8{background:#d97757}.v16{background:#c4623f}
.v32{background:#f59e0b}.v64{background:#fbbf24;color:#181816}.v128{background:#fde68a;color:#181816}
.v256{background:#8b5cf6}.v512{background:#7c3aed}.v1024{background:#22d3ee;color:#0b0e14}.v2048{background:#f43f5e;box-shadow:0 0 32px #f43f5e88}
.controls{position:fixed;bottom:calc(env(safe-area-inset-bottom,0px) + 14px);left:0;right:0;display:flex;justify-content:center;gap:10px}
.controls button{pointer-events:auto;width:52px;height:52px;border-radius:14px;border:1px solid rgba(255,255,255,.15);background:rgba(255,255,255,.07);color:#fff;font-size:20px}
</style></head>
<body>
<div class="hud"><div class="top"><div class="badge">النقاط <b id="score">0</b></div><div class="badge">الأفضل <b id="best">0</b></div></div></div>
<canvas id="c" style="display:none"></canvas>
<div class="board"><div class="tiles" id="board"></div></div>
<div class="controls"><button data-d="right">→</button><button data-d="down">↓</button><button data-d="up">↑</button><button data-d="left">←</button></div>
<div class="center" id="over"><h1>${title}</h1><p>اسحب أو استخدم الأسهم لدمج الأرقام المتشابهة.<br>اجمع 2048 وواصل التقدم!</p>
<button class="play" id="again">ابدأ اللعب</button></div>
<script>
(() => {
  const KEY_BEST = 'nx-merge-best';
  const BADGE = document.getElementById('score'), BEST = document.getElementById('best');
  const OVER = document.getElementById('over'), AGAIN = document.getElementById('again');
  const BOARD = document.getElementById('board');
  let best = +(localStorage.getItem(KEY_BEST) || 0), running = false, score = 0, grid;
  BEST.textContent = best;
  const N = 4;
  function reset() { grid = Array.from({ length: N }, () => Array(N).fill(0)); add(); add(); score = 0; render(); }
  function add() {
    const free = []; grid.forEach((row, r) => row.forEach((v, c) => { if (!v) free.push([r, c]); }));
    if (!free.length) return;
    const [r, c] = free[Math.floor(Math.random() * free.length)];
    grid[r][c] = Math.random() < 0.9 ? 2 : 4;
  }
  function render() {
    BOARD.innerHTML = '';
    grid.flat().forEach(v => {
      const d = document.createElement('div');
      d.className = 'cell ' + (v ? 'v' + v : '');
      d.textContent = v || '';
      BOARD.appendChild(d);
    });
    BADGE.textContent = score;
  }
  function slide(row) {
    const v = row.filter(Boolean);
    for (let i = 0; i < v.length - 1; i++) if (v[i] === v[i + 1]) { v[i] *= 2; score += v[i]; v.splice(i + 1, 1); }
    while (v.length < N) v.push(0);
    return v;
  }
  function move(dir) {
    if (!running) return;
    const before = JSON.stringify(grid);
    for (let i = 0; i < N; i++) {
      let line;
      if (dir === 'left') line = grid[i].slice();
      else if (dir === 'right') line = grid[i].slice().reverse();
      else if (dir === 'up') line = [grid[0][i], grid[1][i], grid[2][i], grid[3][i]];
      else line = [grid[3][i], grid[2][i], grid[1][i], grid[0][i]];
      line = slide(line);
      if (dir === 'left') grid[i] = line;
      else if (dir === 'right') grid[i] = line.reverse();
      else if (dir === 'up') line.forEach((v, r) => grid[r][i] = v);
      else line.forEach((v, r) => grid[3 - r][i] = v);
    }
    if (JSON.stringify(grid) !== before) { add(); render(); }
    if (grid.flat().includes(2048)) { gameOver(true); }
    else if (isDead()) gameOver(false);
  }
  function isDead() {
    for (let r = 0; r < N; r++) for (let c = 0; c < N; c++) {
      if (!grid[r][c]) return false;
      if (c < N - 1 && grid[r][c] === grid[r][c + 1]) return false;
      if (r < N - 1 && grid[r][c] === grid[r + 1][c]) return false;
    }
    return true;
  }
  function gameOver(win) {
    running = false;
    if (score > best) { best = score; localStorage.setItem(KEY_BEST, String(best)); BEST.textContent = best; }
    OVER.classList.remove('hide');
    OVER.querySelector('h1').textContent = win ? '🎉 فزت!' : 'انتهت اللعبة';
  }
  addEventListener('keydown', e => {
    const m = { ArrowLeft: 'left', ArrowRight: 'right', ArrowUp: 'up', ArrowDown: 'down' }[e.key];
    if (m) { e.preventDefault(); move(m); }
  });
  document.querySelectorAll('.controls button').forEach(b => b.addEventListener('click', () => move(b.dataset.d)));
  let sx = 0, sy = 0;
  addEventListener('pointerdown', e => { sx = e.clientX; sy = e.clientY; });
  addEventListener('pointerup', e => {
    const dx = e.clientX - sx, dy = e.clientY - sy;
    if (Math.hypot(dx, dy) < 24) return;
    move(Math.abs(dx) > Math.abs(dy) ? (dx > 0 ? 'right' : 'left') : (dy > 0 ? 'down' : 'up'));
  });
  AGAIN.addEventListener('click', () => { OVER.classList.add('hide'); running = true; reset(); });
  reset();
})();
</script></body></html>`,
};

export const GAME_TEMPLATES: GameTemplate[] = [runner, shooter, merge];

export function gameTemplateById(id: GameTemplateId): GameTemplate {
  return GAME_TEMPLATES.find((g) => g.id === id) ?? runner;
}

export function pickGameTemplate(text: string): GameTemplate {
  if (/shot|شوتر|space|فضاء|طلاق|defend|دفاع/i.test(text)) return shooter;
  if (/merge|دمج|2048|puzzle|لغز|ألغاز/i.test(text)) return merge;
  return runner;
}

/** صفحة فهرس تعرض كل الألعاب المبنية (بديل عن خادم). */
export function arcadeIndex(title: string, games: { name: string; file: string; desc: string }[]): string {
  return `<!doctype html><html lang="ar" dir="rtl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>${title}</title>
<style>
 body{margin:0;min-height:100vh;background:#0b0e14;color:#f3f3ee;font-family:system-ui,Tahoma,sans-serif;display:grid;place-items:center;padding:40px 16px}
 h1{letter-spacing:2px;margin:0 0 6px}p{color:#b0ad9e;margin:0 0 28px}
 .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:14px;max-width:860px;width:100%}
 a{display:block;text-decoration:none;color:inherit;background:rgba(255,255,255,.05);border:1px solid rgba(255,255,255,.1);border-radius:16px;padding:20px;transition:.2s}
 a:hover{transform:translateY(-3px);border-color:#d97757}
 a b{display:block;font-size:18px;margin-bottom:6px}a span{color:#b0ad9e;font-size:13px;line-height:1.6}
</style></head><body><div style="text-align:center">
<h1>🕹️ ${title}</h1><p>${games.length} لعبة جاهزة — افتح أي واحدة والعب فورًا</p></div>
<div class="grid">${games.map((g) => `<a href="${g.file}"><b>${g.name}</b><span>${g.desc}</span></a>`).join("")}</div>
</body></html>`;
}
