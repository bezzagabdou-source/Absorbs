/* DZ World — main.js
 * Boots the whole experience: renderer, quality tiers, world assembly (terrain →
 * environment → cities → landmarks → vehicles → player), HUD (compass, district
 * discovery, minimap, big map, clock), audio, adaptive quality, and the main loop.
 */
import * as THREE from "three";
import { WORLD, DISTRICTS, ROADS, districtById } from "./layout.js";
import { createTerrain } from "./terrain.js";
import { SkySystem } from "./sky.js";
import { createEnvironment } from "./environment.js";
import { createCities } from "./cities.js";
import { createLandmarks } from "./landmarks.js";
import { createVehicles } from "./vehicles.js";
import { createPlayer } from "./player.js";
import { Input } from "./input.js";
import { AudioEngine } from "./audio.js";
import { clamp, lerp, damp, TAU } from "./utils.js";

const $ = (id) => document.getElementById(id);
const TIPS = [
  "مقام الشهيد: ثلاث أوراق نخيل خرسانية ترمز للثورة، وفي قمتها شعلة لا تنطفئ.",
  "القصبة: أزقة ضيقة وبيوت بيضاء — جرّب التجوّل فيها سيرًا على الأقدام.",
  "اضغط T لتغيير الوقت: نهار، غروب، ليل بأضواء الشوارع والمصابيح المضاءة.",
  "اضغط E بجانب أي سيارة لتركبها وتقودها حول المدينة — وعصا التحكم تعمل باللمس.",
  "جرّب الركض بـ Shift: السرعة 8 م/ث مع غبار خلفك.",
  "الترامواي يمرّ في شارعين رئيسيين — انتظره عند التقاطع.",
  "كل مديرية لها طابعها: وهران، تلمسان، قسنطينة، غرداية، تمنراست، عنابة، بجاية، تيزي وزو.",
  "جسور قسنطينة المعلّقة وجسرها الحجري يقطعان الوادي — اصعد إليها بالسيارة.",
  "واجهة بحرية في الشمال وبوابة صحراء في الجنوب: كثبان رملية حقيقية بتضاريس.",
  "إذا كانت الألعاب بطيئة على جهازك جرّب «جودة متوسطة» من القائمة.",
];
const LOAD_MSGS = ["رسم خريطة الجزائر…", "بناء التضاريس والمدن…", "نحت مقام الشهيد…", "طلاء خامات الجدران والزليج…", "تجميع السيارات الجزائرية…", "تجهيز الشخصية ثلاثية الأبعاد…", "إضاءة السماء والشمس…"];

function nextFrame() { return new Promise((r) => requestAnimationFrame(() => r())); }

async function boot() {
  const fill = $("ld-fill"), ldText = $("ld-text"), ldTip = $("ld-tip");
  let tipI = 0;
  ldTip.textContent = TIPS[tipI];
  const tipTimer = setInterval(() => { tipI = (tipI + 1) % TIPS.length; ldTip.textContent = TIPS[tipI]; }, 2600);
  const progress = async (p, msg) => { fill.style.width = `${Math.round(p * 100)}%`; if (msg) ldText.textContent = msg; await nextFrame(); await nextFrame(); };

  try {
    const canvas = $("gl");
    const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: "high-performance", stencil: false });
    const isCoarse = matchMedia("(pointer: coarse)").matches;
    const lowMem = (navigator.deviceMemory || 8) <= 3 || (navigator.hardwareConcurrency || 8) <= 4;
    const quality = { tier: (isCoarse || lowMem) ? "mid" : "high", auto: true, dprCap: (isCoarse || lowMem) ? 1.25 : 1.75 };
    renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, quality.dprCap));
    renderer.setSize(window.innerWidth, window.innerHeight, false);
    renderer.shadowMap.enabled = quality.tier !== "low";
    renderer.shadowMap.type = THREE.PCFShadowMap;
    renderer.toneMapping = THREE.ACESFilmicToneMapping;
    renderer.toneMappingExposure = 1.0;
    renderer.outputColorSpace = THREE.SRGBColorSpace;

    const scene = new THREE.Scene();
    const camera = new THREE.PerspectiveCamera(62, window.innerWidth / window.innerHeight, 0.25, 1900);
    scene.add(camera);

    await progress(0.08, LOAD_MSGS[0]);

    /* terrain */
    const terrain = createTerrain();
    scene.add(terrain.mesh, terrain.water);
    await progress(0.3, LOAD_MSGS[1]);

    /* sky */
    const sky = new SkySystem(scene, renderer);
    await progress(0.4, LOAD_MSGS[2]);

    /* colliders + world */
    const colliders = new (await import("./layout.js")).Colliders();
    const env = createEnvironment(terrain, colliders, scene);
    await progress(0.58, LOAD_MSGS[3]);

    const cities = createCities(terrain, colliders, scene);
    await progress(0.7, LOAD_MSGS[3]);

    const landmarks = createLandmarks(terrain, colliders, scene);
    await progress(0.82, LOAD_MSGS[2]);

    const vehicles = createVehicles(terrain, scene);
    await progress(0.9, LOAD_MSGS[4]);

    const input = new Input(canvas);
    const player = createPlayer(scene, terrain, colliders, vehicles, camera);
    await progress(0.96, LOAD_MSGS[5]);

    /* ── environment lighting (PMREM from the sky shader) ── */
    try {
      const pmrem = new THREE.PMREMGenerator(renderer);
      const envScene = new THREE.Scene();
      const envSkyMat = sky.dome.material.clone();
      envSkyMat.uniforms.uSunSize.value = 0.01;
      envSkyMat.uniforms.uCloudCover.value = 0.3;
      const envDome = new THREE.Mesh(new THREE.SphereGeometry(50, 24, 16), envSkyMat);
      envScene.add(envDome);
      const envRT = pmrem.fromScene(envScene, 0.02);
      scene.environment = envRT.texture;
      scene.environmentIntensity = 0.55;
      pmrem.dispose();
    } catch { /* non fatal */ }
    // soft fill light (no shadows) so shaded walls stay readable
    const fillLight = new THREE.DirectionalLight(0x9fb7ff, 0.4);
    fillLight.position.set(-1, 0.7, -1); scene.add(fillLight);

    await progress(1, "جاهز! 🇩🇿");
    clearInterval(tipTimer);
    if (input.isTouch) document.body.classList.add("touch");
    $("loader").classList.add("out");
    setTimeout(() => $("loader").remove(), 700);
    $("hud").classList.remove("hidden");
    document.body.classList.add("ready");

    /* ═════════ HUD wiring ═════════ */
    const audio = new AudioEngine();
    const hud = {
      district: $("hud-district"), compassArrow: $("compass-arrow"), compassName: $("compass-name"), compassDist: $("compass-dist"),
      clock: $("clock-time"), clockIcon: $("clock-icon"), loc: $("location"), locAr: $("loc-ar"), locFr: $("loc-fr"), locTag: $("loc-tag"),
      hint: $("hint"), fps: $("fps"), fpsVal: $("fps-val"),
    };
    let started = false;
    let curDistrict = null;
    const visited = new Set();
    const locTimer = { t: 0 };
    function showLocation(d) {
      if (curDistrict && curDistrict.id === d.id) return;
      curDistrict = d; visited.add(d.id);
      hud.district.textContent = d.name;
      hud.locAr.textContent = d.name; hud.locFr.textContent = d.fr; hud.locTag.textContent = d.tag;
      hud.loc.classList.remove("hidden");
      // retrigger animation
      hud.loc.style.animation = "none"; void hud.loc.offsetWidth; hud.loc.style.animation = "";
      locTimer.t = 5.2;
      if (!document.getElementById("menu").classList.contains("hidden")) hud.loc.classList.add("hidden");
      audio.play("click");
    }

    /* time of day buttons */
    const todButtons = [...document.querySelectorAll("[data-tod]")];
    { const on = todButtons.find((b) => b.classList.contains("on")); if (on) sky.setTime(on.dataset.tod, true); }
    const setTod = (mode) => {
      sky.setTime(mode);
      todButtons.forEach((b) => b.classList.toggle("on", b.dataset.tod === mode));
    };
    todButtons.forEach((b) => b.addEventListener("click", () => { setTod(b.dataset.tod); audio.play("click"); }));

    /* quality buttons */
    const qButtons = [...document.querySelectorAll("[data-q]")];
    const applyQuality = (q) => {
      quality.auto = q === "auto";
      if (q === "high") { quality.tier = "high"; quality.dprCap = 1.75; }
      else if (q === "mid") { quality.tier = "mid"; quality.dprCap = 1.25; }
      else { quality.tier = (isCoarse || lowMem) ? "mid" : "high"; quality.dprCap = (isCoarse || lowMem) ? 1.25 : 1.75; }
      const high = quality.tier === "high";
      renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, quality.dprCap));
      renderer.shadowMap.enabled = quality.tier !== "low";
      sky.sun.castShadow = high;
      sky.sun.shadow.mapSize.set(high ? 2048 : 1024, high ? 2048 : 1024);
      if (sky.sun.shadow.map) { sky.sun.shadow.map.dispose(); sky.sun.shadow.map = null; }
      scene.traverse((o) => { if (o.isMesh) o.castShadow = o.castShadow; });
      qButtons.forEach((b) => b.classList.toggle("on", b.dataset.q === q));
    };
    qButtons.forEach((b) => b.addEventListener("click", () => { applyQuality(b.dataset.q); audio.play("click"); }));

    /* teleports */
    /* teleport targets: position + the point the camera looks at (yaw derived). */
    const GO = {
      maqam: { x: 150, z: 14, look: [150, -45], pitch: 0.16, label: "مقام الشهيد" },
      central: { x: -22, z: 40, look: [-22, 22], pitch: 0.2, label: "قلب العاصمة" },
      casbah: { x: -92, z: 74, look: [-77, 43], pitch: 0.22, label: "القصبة" },
      bab: { x: -160, z: -80, look: [-160, -100], pitch: 0.22, label: "باب الوادي" },
      oran: { x: 205, z: 148, look: [216, 129], pitch: 0.2, label: "وهران" },
      tlemcen: { x: -265, z: 192, look: [-271, 174], pitch: 0.18, label: "تلمسان" },
      constantine: { x: 165, z: -212, look: [165, -235], pitch: 0.14, label: "قسنطينة" },
      ghardaia: { x: -120, z: -246, look: [-116, -263], pitch: 0.2, label: "غرداية" },
      tam: { x: 305, z: 68, look: [305, 45], pitch: 0.2, label: "تمنراست" },
      annaba: { x: 95, z: 300, look: [95, 322], pitch: 0.16, label: "عنابة" },
      bejaia: { x: 150, z: 268, look: [190, 290], pitch: 0.2, label: "بجاية" },
      tizi: { x: -345, z: 6, look: [-345, -20], pitch: 0.16, label: "تيزي وزو" },
      tram: { x: -8, z: 12, look: [-12, -20], pitch: 0.26, label: "محطة الترامواي" },
    };
    function teleport(key) {
      const g = GO[key]; if (!g) return;
      if (player.state.mode === "car") player.exitCar();
      player.state.x = g.x; player.state.z = g.z;
      const res = colliders.resolveCircle(g.x, g.z, 0.5, terrain.heightAt(g.x, g.z), 1.6);
      player.state.x = res.x; player.state.z = res.z;
      player.state.y = terrain.heightAt(res.x, res.z);
      player.state.vx = 0; player.state.vz = 0; player.state.vy = 0; player.state.grounded = true;
      const yaw = lookYaw(g.x, g.z, g.look[0], g.look[1]);
      player.state.heading = yaw + Math.PI;
      player.camera.yaw = yaw; player.camera.pitch = g.pitch; player.camera.lookIdle = 99; player.camera.distTarget = 8.6;
      camera.position.set(res.x, player.state.y + 4, res.z + 8);
      showLocation(districtById(key === "tram" ? "central" : key) || districtById("central"));
      audio.play("click");
    }
    document.querySelectorAll("[data-go]").forEach((b) => b.addEventListener("click", () => {
      teleport(b.dataset.go);
      closeMenu();
    }));

    /* menu */
    const menu = $("menu"), menuStart = $("menu-start"), menuClose = $("menu-close");
    function openMenu() { menu.classList.remove("hidden"); $("bigmap").classList.add("hidden"); }
    function closeMenu() {
      menu.classList.add("hidden");
      if (curDistrict) { const d = curDistrict; curDistrict = null; showLocation(d); }
      if (!started) { started = true; menuClose.classList.remove("hidden"); menuStart.textContent = "ابدأ من جديد"; }
      audio.init(); audio.resume();
      if (sky.mode === "cycle") sky.setTime("cycle");
    }
    menuStart.addEventListener("click", () => { started = true; audio.init(); audio.resume(); audio.play("click"); closeMenu(); });
    menuClose.addEventListener("click", () => { closeMenu(); });

    /* HUD buttons */
    $("btn-menu").addEventListener("click", openMenu);
    $("btn-map").addEventListener("click", () => { $("bigmap").classList.remove("hidden"); });
    $("bigmap-close").addEventListener("click", () => $("bigmap").classList.add("hidden"));
    $("btn-sound").addEventListener("click", (e) => {
      audio.init(); audio.resume();
      const on = audio.toggle();
      e.currentTarget.textContent = on ? "🔊" : "🔇";
    });
    $("btn-shot").addEventListener("click", () => { input.triggerAction("shot"); });
    $("btn-full").addEventListener("click", () => {
      if (document.fullscreenElement) document.exitFullscreen?.().catch(() => {});
      else document.documentElement.requestFullscreen?.().catch(() => {});
    });
    /* touch action buttons */
    const bindHold = (el, down, up) => {
      el.addEventListener("pointerdown", (e) => { e.preventDefault(); down(); });
      if (up) { el.addEventListener("pointerup", up); el.addEventListener("pointercancel", up); el.addEventListener("pointerleave", up); }
    };
    bindHold($("act-jump"), () => input.triggerAction("jump"));
    bindHold($("act-run"), () => { input.runHeld = true; }, () => { input.runHeld = false; });
    bindHold($("act-car"), () => input.triggerAction("car"));

    /* ── minimap ── */
    const mini = document.createElement("canvas");
    mini.id = "minimap"; mini.width = 168; mini.height = 168;
    const miniWrap = document.createElement("div"); miniWrap.className = "minimap-wrap"; miniWrap.appendChild(mini);
    const miniLabel = document.createElement("div"); miniLabel.className = "minimap-n"; miniLabel.textContent = "N"; miniWrap.appendChild(miniLabel);
    $("hud").appendChild(miniWrap);
    const miniCtx = mini.getContext("2d");
    let miniT = 0;
    const bigCanvas = $("bigmap-canvas"), bigCtx = bigCanvas.getContext("2d");

    /* ── main loop ── */
    let _lastT = performance.now();
    let time = 0, fpsAcc = 0, fpsN = 0, fpsT = 0, shotRequested = false;
    let lowStreak = 0;
    let tramBellT = 6;

    function resize() {
      const w = window.innerWidth, h = window.innerHeight;
      renderer.setSize(w, h, false);
      camera.aspect = w / h; camera.updateProjectionMatrix();
    }
    window.addEventListener("resize", resize);

    // camera modes / time / map / hud keys (polled in the loop)
    const idleInput = { moveVector: () => ({ x: 0, y: 0 }), running: () => false, takeAction: () => false, takeLook: () => ({ dx: 0, dy: 0, zoom: 0 }), keys: new Set() };
    let idleT = 0;
    function simulate(dt, isStarted) {
      if (isStarted) {
        if (player.state.mode === "car" && input.keys.has("enter")) { if (!audio._hornLock) { audio.play("horn"); audio._hornLock = true; } } else audio._hornLock = false;
        player.update(dt, input, sky, audio);
      } else {
        idleT += dt;
        const cinema = clamp(idleT / 2.6, 0, 1);
        player.camera.yaw += dt * 0.05;
        player.update(dt, idleInput, sky, audio, { cinema });
      }
      sky.update(dt, camera.position, camera);
      const nightF = sky.nightFactor;
      terrain.update(time, camera.position);
      terrain.water.material.uniforms.uNight.value = sky.params.isNight ? 1 : 0;
      terrain.water.material.uniforms.uSun.value.copy(sky.params.isNight ? new THREE.Vector3(-0.4, 0.6, -0.4) : sky.params.sunDir);
      terrain.water.material.uniforms.uSky.value.copy(sky.params.hor);
      terrain.water.material.uniforms.uHorizon.value.copy(sky.params.fog);
      terrain.water.material.uniforms.uFogDensity.value = scene.fog.density;
      env.update(dt, time, nightF, sky.sun.intensity);
      cities.update(nightF);
      landmarks.update(dt, time, nightF, camera);
      vehicles.update(dt, time, nightF);
      fillLight.intensity = 0.12 + (1 - nightF) * 0.34;
      scene.environmentIntensity = 0.1 + (1 - nightF) * 0.5;
    }

    function loop() {
      requestAnimationFrame(loop);
      const _now = performance.now();
      const dt = Math.min((_now - _lastT) / 1000, 0.05);
      _lastT = _now;
      time += dt;

      /* keys → actions */
      if (input.takeAction("cam")) { input.look.zoom = 0; player.camera.distTarget = player.camera.distTarget > 9 ? 7.2 : 12.5; }
      if (input.takeAction("time")) {
        const order = ["day", "sunset", "night", "cycle"];
        const next = order[(order.indexOf(sky.mode) + 1) % order.length];
        setTod(next);
      }
      if (input.takeAction("map")) $("bigmap").classList.toggle("hidden");
      if (input.takeAction("hud")) $("hud").classList.toggle("hidden");
      if (input.takeAction("shot")) shotRequested = true;

      simulate(dt, started);

      /* render */
      renderer.render(scene, camera);

      /* player state → HUD */
      const S = player.state;
      const px = S.mode === "car" ? S.car.x : S.x, pz = S.mode === "car" ? S.car.z : S.z;

      // compass → Maqam
      const maq = districtById("maqam");
      const dxm = maq.x - px, dzm = maq.z - pz;
      const distM = Math.hypot(dxm, dzm);
      // bearing relative to camera: camera looks along yaw − 90°? compute view forward on XZ:
      const fx = -Math.sin(player.camera.yaw), fz = -Math.cos(player.camera.yaw);
      const rx = Math.cos(player.camera.yaw), rz = -Math.sin(player.camera.yaw);
      const angRel = Math.atan2(dxm * rx + dzm * rz, dxm * fx + dzm * fz);
      hud.compassArrow.style.transform = `rotate(${angRel}rad)`;
      hud.compassName.textContent = "مقام الشهيد";
      hud.compassDist.textContent = distM > 1000 ? `${(distM / 1000).toFixed(1)} كم` : `${Math.round(distM)} م`;

      // clock
      const ck = sky.clock();
      hud.clockIcon.textContent = ck.slice(0, 2); hud.clock.textContent = ck.slice(3);

      // district discovery
      let best = null, bd = 1e9;
      for (const d of DISTRICTS) { const dd = Math.hypot(px - d.x, pz - d.z); if (dd < bd) { bd = dd; best = d; } }
      if (bd < best.r * 1.05) showLocation(best);
      if (locTimer.t > 0) { locTimer.t -= dt; if (locTimer.t <= 0) hud.loc.classList.add("hidden"); }

      // location prompt (E to enter car)
      updatePrompt();

      // district badge
      if (!curDistrict) { hud.district.textContent = best.name; }

      /* minimap (throttled 12 fps) */
      miniT += dt;
      if (miniT > 0.08) {
        miniT = 0;
        const p = S.mode === "car" ? S.car : S;
        drawMini(miniCtx, 168, p, S);
        if (!$("bigmap").classList.contains("hidden")) drawBig();
      }

      /* audio */
      const seaN = terrain.seaAt(px, pz);
      audio.update(dt, time, S.mode === "car" ? Math.abs(S.carSpeed) : 0, clamp(1 - Math.abs(pz + 480) / 260, 0, 1) * 0.7 + seaN * 0.3);
      audio.setEngine(S.mode === "car" ? Math.abs(S.carSpeed) / 25 : 0, S.mode === "car");

      // footsteps
      if (started && S.mode === "foot" && S.grounded && S.speed > 1.2) {
        S.stepAcc = (S.stepAcc || 0) + dt * S.speed;
        const stride = S.speed > 6 ? 2.4 : 1.5;
        if (S.stepAcc > stride) { S.stepAcc = 0; audio.play(S.speed > 6 ? "stepRun" : "step"); }
      } else S.stepAcc = 0;
      if (started) {
        if (S.mode === "foot" && !S.grounded && S._wasGrounded !== false) { audio.play("jump"); }
        if (S.mode === "foot" && S.grounded && S._wasGrounded === false) { audio.play("land"); }
        S._wasGrounded = S.grounded;
      }
      // tram bell
      tramBellT -= dt;
      if (tramBellT <= 0) {
        tramBellT = 16 + Math.random() * 10;
        for (const tr of vehicles.trams) {
          const d = Math.hypot(tr.x - px, tr.z - pz);
          if (d < 55) { audio.play("tramBell"); break; }
        }
      }

      /* screenshot */
      if (shotRequested) {
        shotRequested = false;
        try {
          renderer.render(scene, camera);
          const url = renderer.domElement.toDataURL("image/png");
          const a = document.createElement("a"); a.href = url; a.download = `dz-world-${Date.now()}.png`; a.click();
        } catch { /* ignore */ }
      }

      /* fps + adaptive quality */
      fpsAcc += dt; fpsN++;
      fpsT += dt;
      if (fpsT > 0.5) {
        const fps = fpsN / fpsAcc;
        fpsAcc = 0; fpsN = 0; fpsT = 0;
        if (fps < 26) lowStreak++; else lowStreak = Math.max(0, lowStreak - 1);
        if (quality.auto && lowStreak >= 3) {
          lowStreak = 0;
          if (quality.dprCap > 0.85) { quality.dprCap = Math.max(0.8, quality.dprCap - 0.25); renderer.setPixelRatio(Math.min(window.devicePixelRatio, quality.dprCap)); }
          else if (sky.sun.castShadow) { sky.sun.castShadow = false; }
        }
        if (window.__dz && window.__dz.debug) hud.fps.textContent = `${Math.round(fps)} fps`;
      }
    }

    /* ── prompt ── */
    let promptEl = null;
    function updatePrompt() {
      if (!started) return;
      const txt = S.mode === "car" ? "" : player.promptText();
      if (txt) {
        if (!promptEl) {
          promptEl = document.createElement("div"); promptEl.className = "pill prompt"; $("hud").appendChild(promptEl);
        }
        promptEl.textContent = txt; promptEl.style.display = "block";
      } else if (promptEl) promptEl.style.display = "none";
    }
    const S = player.state;

    /* ── minimap draw ── */
    function drawMini(ctx, W, p, st) {
      const zoom = st.mode === "car" ? 0.62 : 1.15;
      const markers = [];
      for (const c of vehicles.cars) if (Math.hypot(c.x - p.x, c.z - p.z) < 140) markers.push({ x: c.x, z: c.z, type: c.driven ? "player-car" : "car" });
      for (const t of vehicles.trams) if (Math.hypot(t.x - p.x, t.z - p.z) < 200) markers.push({ x: t.x, z: t.z, type: "tram" });
      for (const d of DISTRICTS) if (Math.hypot(d.x - p.x, d.z - p.z) < 260) markers.push({ x: d.x, z: d.z, type: "landmark" });
      // reuse drawMap with a clip
      ctx.save();
      ctx.clearRect(0, 0, W, W);
      const scale = (W / (2 * 150)) * 1.15 * (zoom / 1.15) * 0.62;
      // draw simple local map: bg, roads, markers, player
      drawLocalMap(ctx, W, p, st, markers);
      ctx.restore();
    }

    function drawLocalMap(ctx, W, p, st, markers) {
      const range = st.mode === "car" ? 130 : 80; // metres visible radius from centre to edge
      const sc = (W / 2) / range;
      ctx.fillStyle = "rgba(8,16,30,.86)";
      ctx.beginPath(); ctx.roundRect ? ctx.roundRect(0, 0, W, W, 18) : ctx.rect(0, 0, W, W); ctx.fill();
      ctx.save();
      ctx.beginPath(); ctx.arc(W / 2, W / 2, W / 2 - 2, 0, TAU); ctx.clip();
      const tx = (x) => W / 2 + (x - p.x) * sc, tz = (z) => W / 2 - (z - p.z) * sc;
      // roads
      for (const r of ROADS) {
        ctx.strokeStyle = r.kind === "tram" ? "rgba(192,132,252,.8)" : "rgba(120,132,150,.9)";
        ctx.lineWidth = Math.max(2, r.w * sc * 0.9);
        ctx.lineCap = "round";
        ctx.beginPath(); ctx.moveTo(tx(r.x0), tz(r.z0)); ctx.lineTo(tx(r.x1), tz(r.z1)); ctx.stroke();
      }
      for (const d of DISTRICTS) {
        const dx = tx(d.x), dz = tz(d.z);
        ctx.fillStyle = "rgba(240,180,41,.18)"; ctx.beginPath(); ctx.arc(dx, dz, d.r * sc, 0, TAU); ctx.fill();
        ctx.strokeStyle = "rgba(240,180,41,.5)"; ctx.lineWidth = 1;
        ctx.beginPath(); ctx.arc(dx, dz, d.r * sc * 0.95, 0, TAU); ctx.stroke();
      }
      for (const m of markers) {
        const x = tx(m.x), z = tz(m.z);
        if (m.type === "car") { ctx.fillStyle = "#facc15"; ctx.beginPath(); ctx.arc(x, z, 2.6, 0, TAU); ctx.fill(); }
        else if (m.type === "tram") { ctx.fillStyle = "#c084fc"; ctx.fillRect(x - 5, z - 2, 10, 4); }
        else if (m.type === "landmark") { ctx.fillStyle = "#fb923c"; ctx.beginPath(); ctx.moveTo(x, z - 4.6); ctx.lineTo(x + 4.6, z); ctx.lineTo(x, z + 4.6); ctx.lineTo(x - 4.6, z); ctx.closePath(); ctx.fill(); }
      }
      // player arrow (rotates with heading; north is up)
      ctx.save(); ctx.translate(W / 2, W / 2);
      const head = st.mode === "car" ? st.carYaw : st.heading;
      ctx.rotate(Math.PI - head);
      ctx.fillStyle = "#4ade80"; ctx.beginPath(); ctx.moveTo(0, -8); ctx.lineTo(5.5, 6); ctx.lineTo(0, 3); ctx.lineTo(-5.5, 6); ctx.closePath(); ctx.fill();
      ctx.strokeStyle = "#fff"; ctx.lineWidth = 1; ctx.stroke();
      ctx.restore();
      ctx.restore();
      // north indicator "N" is in DOM
      ctx.strokeStyle = "rgba(240,180,41,.55)"; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(W / 2, W / 2, W / 2 - 2, 0, TAU); ctx.stroke();
    }

    function drawBig() {
      const W = bigCanvas.width, H = bigCanvas.height;
      const p = S.mode === "car" ? S.car : S;
      const ctx = bigCtx;
      ctx.clearRect(0, 0, W, H);
      // drawMap from layout.js
      const markers = [];
      for (const c of vehicles.cars) markers.push({ x: c.x, z: c.z, type: c.driven ? "player-car" : "car" });
      for (const t of vehicles.trams) markers.push({ x: t.x, z: t.z, type: "tram" });
      for (const d of DISTRICTS) markers.push({ x: d.x, z: d.z, type: "landmark" });
      import("./layout.js").then((m) => m.drawMap(ctx, W, H, { markers, player: { x: p.x, z: p.z, heading: Math.PI - (S.mode === "car" ? S.carYaw : S.heading) }, showLabels: true }));
    }

    /* debug hooks (also used by the smoke test) */
    window.__dz = {
      three: THREE, scene, camera, renderer, terrain, sky, env, cities, landmarks, vehicles, player, colliders, input,
      debug: false,
      simulate(dt, n = 1, onFoot = true) { for (let i = 0; i < n; i++) simulate(dt, onFoot); },
      teleport,
      setTod,
      enterNearestCar() { const c = vehicles.nearestCar(player.state.x, player.state.z, 60); if (c) player.enterCar(c); },
      stats() {
        let meshes = 0, inst = 0, instCount = 0, tris = 0;
        scene.traverse((o) => {
          if (o.isInstancedMesh) { inst++; instCount += o.count; }
          else if (o.isMesh) meshes++;
        });
        const info = renderer.info;
        return { meshes, inst, instCount, renderCalls: info.render.calls, triangles: info.render.triangles, geos: info.memory.geometries, tex: info.memory.textures, buildings: cities.counts };
      },
      collidersBoxes: () => colliders.boxes.length,
    };

    const lookYaw = (fx, fz, tx, tz) => Math.atan2(-(tx - fx), -(tz - fz));
    /* default view: stand south of the Plaza des Martyrs looking north at the fountain & towers */
    {
      const sp = { x: -22, z: 39, lookX: -22, lookZ: 22 };
      player.state.x = sp.x; player.state.z = sp.z; player.state.y = terrain.heightAt(sp.x, sp.z);
      player.state.heading = Math.PI; // facing −z
      player.camera.yaw = lookYaw(sp.x, sp.z, sp.lookX, sp.lookZ); player.camera.pitch = 0.2; player.camera.lookIdle = 99;
      camera.position.set(sp.x, player.state.y + 4, sp.z + 8);
    }

    /* expose game-ready signal */
    window.__dzReady = true;
    loop();

  } catch (err) {
    window.__dzFatal = err && err.stack ? err.stack : String(err);
    console.error(err);
    clearInterval(tipTimer);
    $("loader")?.classList.add("out");
    const f = $("fatal"); f.classList.remove("hidden");
    $("fatal-msg").textContent = String(err && err.message ? err.message : err);
  }
}

boot();
