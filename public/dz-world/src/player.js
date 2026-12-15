/* DZ World — player.js
 * A fully articulated 3D character (procedural walk / run / jump animation) with
 * real physics: gravity, jumping, slope handling, collisions against the city,
 * third-person spring camera with collision, and full car driving mode
 * (enter a parked or moving Algerian car with E, drive it with arcade physics:
 * acceleration, braking, steering, drift, terrain pitch/roll, headlights at night).
 */
import * as THREE from "three";
import { clamp, lerp, damp, dampAngle, TAU } from "./utils.js";
import * as TEX from "./textures.js";

const _v = new THREE.Vector3();

/* ═════════════════════ model ═════════════════════ */
function mat(color, rough = 0.8, metal = 0.05) { return new THREE.MeshStandardMaterial({ color, roughness: rough, metalness: metal }); }

function buildCharacter() {
  const C = {
    skin: mat(0xc98a5a, 0.75), hoodie: mat(0x1e4d6b, 0.85), hoodieDark: mat(0x173c54, 0.85),
    pants: mat(0xb9a582, 0.9), shoe: mat(0xf2f2ee, 0.6), sole: mat(0x2a2d32, 0.7),
    hair: mat(0x1b1410, 0.85), eye: mat(0x141414, 0.4), pack: mat(0x8a3a2a, 0.85), packStrap: mat(0x2a2d32, 0.8),
  };
  const root = new THREE.Group(); root.name = "player";
  const body = new THREE.Group(); root.add(body);            // handles lean/bob
  const hips = new THREE.Group(); hips.position.y = 0.96; body.add(hips);

  const pelvis = new THREE.Mesh(new THREE.BoxGeometry(0.36, 0.2, 0.24), C.pants); pelvis.position.y = 0.02; hips.add(pelvis);

  /* torso */
  const torso = new THREE.Group(); torso.position.y = 0.12; hips.add(torso);
  const chest = new THREE.Mesh(new THREE.CylinderGeometry(0.23, 0.19, 0.52, 10), C.hoodie);
  chest.scale.set(1.15, 1, 0.72); chest.position.y = 0.26; torso.add(chest);
  // hood / collar + pocket line
  const hood = new THREE.Mesh(new THREE.TorusGeometry(0.15, 0.055, 8, 14), C.hoodieDark);
  hood.rotation.x = Math.PI / 2; hood.position.set(0, 0.52, -0.02); hood.scale.set(1.15, 0.8, 1); torso.add(hood);
  const zip = new THREE.Mesh(new THREE.BoxGeometry(0.035, 0.42, 0.02), C.hoodieDark); zip.position.set(0, 0.25, 0.165); torso.add(zip);
  // chest stripe (Algerian green accent)
  const stripe = new THREE.Mesh(new THREE.BoxGeometry(0.4, 0.09, 0.02), mat(0x0a6b3d, 0.7)); stripe.position.set(0, 0.33, 0.172); torso.add(stripe);
  // backpack
  const pack = new THREE.Mesh(new THREE.BoxGeometry(0.32, 0.4, 0.16), C.pack); pack.position.set(0, 0.28, -0.2); torso.add(pack);
  const packPocket = new THREE.Mesh(new THREE.BoxGeometry(0.24, 0.16, 0.04), mat(0x6e2c20, 0.85)); packPocket.position.set(0, 0.2, -0.29); torso.add(packPocket);
  for (const s of [-1, 1]) { const st = new THREE.Mesh(new THREE.BoxGeometry(0.05, 0.44, 0.035), C.packStrap); st.position.set(s * 0.13, 0.28, 0.17); torso.add(st); }

  /* neck + head */
  const neck = new THREE.Mesh(new THREE.CylinderGeometry(0.06, 0.07, 0.09, 8), C.skin); neck.position.y = 0.56; torso.add(neck);
  const head = new THREE.Group(); head.position.y = 0.7; torso.add(head);
  const skull = new THREE.Mesh(new THREE.SphereGeometry(0.155, 18, 14), C.skin); skull.scale.set(0.94, 1.06, 1.0); head.add(skull);
  const jaw = new THREE.Mesh(new THREE.SphereGeometry(0.11, 12, 10), C.skin); jaw.position.set(0, -0.07, 0.045); jaw.scale.set(1, 0.8, 0.9); head.add(jaw);
  const hair = new THREE.Mesh(new THREE.SphereGeometry(0.162, 18, 12, 0, TAU, 0, Math.PI * 0.55), C.hair);
  hair.scale.set(0.97, 1.04, 1.02); hair.position.y = 0.02; hair.rotation.x = -0.12; head.add(hair);
  const nose = new THREE.Mesh(new THREE.BoxGeometry(0.035, 0.055, 0.05), C.skin); nose.position.set(0, -0.01, 0.155); head.add(nose);
  for (const s of [-1, 1]) {
    const eye = new THREE.Mesh(new THREE.SphereGeometry(0.022, 8, 8), C.eye); eye.position.set(s * 0.058, 0.02, 0.135); head.add(eye);
    const brow = new THREE.Mesh(new THREE.BoxGeometry(0.06, 0.014, 0.02), C.hair); brow.position.set(s * 0.058, 0.058, 0.142); brow.rotation.z = s * -0.12; head.add(brow);
    const ear = new THREE.Mesh(new THREE.SphereGeometry(0.032, 8, 8), C.skin); ear.position.set(s * 0.148, 0.0, 0.0); ear.scale.set(0.5, 1, 0.8); head.add(ear);
  }

  /* arms */
  function makeArm(side) {
    const shoulder = new THREE.Group(); shoulder.position.set(side * 0.27, 0.47, 0); torso.add(shoulder);
    const upper = new THREE.Mesh(new THREE.CylinderGeometry(0.068, 0.06, 0.3, 9), C.hoodie); upper.position.y = -0.15; shoulder.add(upper);
    const elbow = new THREE.Group(); elbow.position.y = -0.3; shoulder.add(elbow);
    const lower = new THREE.Mesh(new THREE.CylinderGeometry(0.056, 0.05, 0.27, 9), C.hoodieDark); lower.position.y = -0.135; elbow.add(lower);
    const hand = new THREE.Mesh(new THREE.SphereGeometry(0.052, 10, 8), C.skin); hand.position.y = -0.3; hand.scale.set(0.9, 1.15, 0.7); elbow.add(hand);
    return { shoulder, elbow };
  }
  const armL = makeArm(-1), armR = makeArm(1);

  /* legs */
  function makeLeg(side) {
    const hip = new THREE.Group(); hip.position.set(side * 0.115, -0.08, 0); hips.add(hip);
    const thigh = new THREE.Mesh(new THREE.CylinderGeometry(0.092, 0.078, 0.44, 9), C.pants); thigh.position.y = -0.22; hip.add(thigh);
    const knee = new THREE.Group(); knee.position.y = -0.44; hip.add(knee);
    const shin = new THREE.Mesh(new THREE.CylinderGeometry(0.07, 0.058, 0.42, 9), C.pants); shin.position.y = -0.21; knee.add(shin);
    const ankle = new THREE.Group(); ankle.position.y = -0.43; knee.add(ankle);
    const shoe = new THREE.Mesh(new THREE.BoxGeometry(0.115, 0.085, 0.27), C.shoe); shoe.position.set(0, 0.0, 0.055); ankle.add(shoe);
    const toe = new THREE.Mesh(new THREE.SphereGeometry(0.06, 10, 8), C.shoe); toe.position.set(0, -0.005, 0.17); toe.scale.set(0.95, 0.75, 1); ankle.add(toe);
    const sole = new THREE.Mesh(new THREE.BoxGeometry(0.12, 0.03, 0.3), C.sole); sole.position.set(0, -0.048, 0.065); ankle.add(sole);
    return { hip, knee, ankle };
  }
  const legL = makeLeg(-1), legR = makeLeg(1);

  root.traverse((o) => { if (o.isMesh) { o.castShadow = true; o.receiveShadow = false; } });
  return { root, body, hips, torso, head, armL, armR, legL, legR };
}

/* ═════════════════════ dust puffs ═════════════════════ */
function buildDust(scene) {
  const tex = TEX.smokeSprite().map;
  const pool = [];
  for (let i = 0; i < 14; i++) {
    const m = new THREE.SpriteMaterial({ map: tex, transparent: true, opacity: 0, depthWrite: false, color: 0xd8c9a8 });
    const s = new THREE.Sprite(m); s.visible = false; scene.add(s);
    pool.push({ sprite: s, life: 0, max: 0.6, vx: 0, vy: 0, vz: 0, size: 1 });
  }
  let idx = 0;
  return {
    spawn(x, y, z, vx, vy, vz, size = 0.9, tint = 0xd8c9a8) {
      const p = pool[idx++ % pool.length];
      p.sprite.visible = true; p.sprite.position.set(x, y, z);
      p.life = 0; p.max = 0.5 + Math.random() * 0.25; p.size = size;
      p.vx = vx; p.vy = vy; p.vz = vz;
      p.sprite.material.color.setHex(tint);
    },
    update(dt) {
      for (const p of pool) {
        if (!p.sprite.visible) continue;
        p.life += dt;
        if (p.life >= p.max) { p.sprite.visible = false; continue; }
        const k = p.life / p.max;
        p.sprite.position.x += p.vx * dt; p.sprite.position.y += p.vy * dt; p.sprite.position.z += p.vz * dt;
        p.vy += 0.5 * dt;
        p.sprite.scale.setScalar(p.size * (0.6 + k * 1.8));
        p.sprite.material.opacity = (1 - k) * 0.42;
      }
    },
  };
}

/* ═════════════════════ Player ═════════════════════ */
export function createPlayer(scene, terrain, colliders, vehicles, camera) {
  const char = buildCharacter();
  scene.add(char.root);
  const dust = buildDust(scene);

  // light at the player (subtle, for night visibility)
  const torch = new THREE.SpotLight(0xffe9c0, 0, 34, 0.55, 0.6, 1.4);
  torch.position.set(0, 1.4, 0); torch.target.position.set(0, 0.6, 6);
  scene.add(torch);

  const S = {
    x: 0, z: 14, y: 0, vy: 0, vx: 0, vz: 0,
    heading: Math.PI, grounded: true, groundY: 0,
    speed: 0, phase: 0, airTime: 0, moveAmt: 0,
    mode: "foot",                 // foot | car
    car: null, carSpeed: 0, carSteer: 0, carYaw: 0, carPitch: 0, carRoll: 0, carWheelSpin: 0,
    dashCooldown: 0, stepDust: 0, jumpHeld: false,
  };
  S.y = S.groundY = terrain.heightAt(S.x, S.z);

  /* ── camera state ── */
  const cam = {
    yaw: Math.PI, pitch: 0.3, dist: 7.2, distTarget: 7.2,
    lookIdle: 0, mode: 0, // 0 = follow, 1 = far
    pos: new THREE.Vector3(), target: new THREE.Vector3(), carDist: 10.5,
  };
  const camTarget = new THREE.Vector3(S.x, S.y + 1.65, S.z);
  camera.position.set(S.x, S.y + 3, S.z + 8);
  camera.lookAt(camTarget);

  /* ═════════ helpers ═════════ */
  function collideFoot(nx, nz) {
    const r = 0.42;
    let p = colliders.resolveCircle(nx, nz, r, S.y, 1.6);
    // dynamic car boxes (traffic)
    for (const b of vehicles.carBoxes()) {
      if (S.y + 1.6 < b.y0 || S.y > b.y1) continue;
      const cx = clamp(p.x, b.x0, b.x1), cz = clamp(p.z, b.z0, b.z1);
      let dx = p.x - cx, dz = p.z - cz;
      const d2 = dx * dx + dz * dz;
      if (d2 < r * r) {
        if (d2 > 1e-8) { const d = Math.sqrt(d2); p.x += (dx / d) * (r - d); p.z += (dz / d) * (r - d); }
        else {
          const pl = p.x - b.x0, pr = b.x1 - p.x, pt = p.z - b.z0, pb = b.z1 - p.z;
          const m = Math.min(pl, pr, pt, pb);
          if (m === pl) p.x = b.x0 - r; else if (m === pr) p.x = b.x1 + r;
          else if (m === pt) p.z = b.z0 - r; else p.z = b.z1 + r;
        }
      }
    }
    return p;
  }

  /** walking on foot */
  function updateFoot(dt, input, sky) {
    const mv = input.moveVector();
    const running = input.running() && mv.y > 0.1;
    const maxSpeed = running ? 8.4 : 4.3;

    // camera-relative move direction
    const f = { x: -Math.sin(cam.yaw), z: -Math.cos(cam.yaw) };
    const r = { x: Math.cos(cam.yaw), z: -Math.sin(cam.yaw) };
    let dx = r.x * mv.x + f.x * mv.y;
    let dz = r.z * mv.x + f.z * mv.y;
    const dlen = Math.hypot(dx, dz);
    const moving = dlen > 0.05;

    // target velocity + slope slowdown
    let tvx = 0, tvz = 0;
    if (moving) {
      dx /= dlen; dz /= dlen;
      const groundN = terrain.normalAt(S.x, S.z, _v);
      const slope = 1 - groundN.y;                    // 0 flat, grows on hills
      const uphill = -(dx * groundN.x + dz * groundN.z); // >0 going up
      const slow = clamp(1 - slope * 2.6 - Math.max(0, uphill) * 2.2, 0.35, 1);
      tvx = dx * maxSpeed * slow; tvz = dz * maxSpeed * slow;
      S.heading = dampAngle(S.heading, Math.atan2(dx, dz), 12, dt);
    }
    const accel = S.grounded ? 14 : 4.5;
    S.vx = damp(S.vx, tvx, accel, dt);
    S.vz = damp(S.vz, tvz, accel, dt);
    S.speed = Math.hypot(S.vx, S.vz);

    // jump (physics: v0, gravity)
    const wantJump = input.takeAction("jump");
    if (wantJump && S.grounded) {
      S.vy = 8.2; S.grounded = false; S.airTime = 0;
      dust.spawn(S.x, S.y + 0.15, S.z, 0, 0.6, 0, 1.0, 0xd8c9a8);
    }

    // integrate horizontal + collisions
    let nx = S.x + S.vx * dt, nz = S.z + S.vz * dt;
    // world edge
    nx = clamp(nx, -490, 490); nz = clamp(nz, -490, 490);
    const res = collideFoot(nx, nz);
    // bumping walls kills the velocity into the wall
    if (Math.abs(res.x - nx) > 0.001) S.vx *= 0.2;
    if (Math.abs(res.z - nz) > 0.001) S.vz *= 0.2;
    nx = res.x; nz = res.z;
    // no swimming: stop at deep water
    const groundH = terrain.heightAt(nx, nz);
    if (groundH < terrain.waterY - 0.35) {
      // step back (try sliding on one axis)
      const tryX = terrain.heightAt(nx, S.z), tryZ = terrain.heightAt(S.x, nz);
      if (tryX > terrain.waterY - 0.35) { nz = S.z; S.vz = 0; }
      else if (tryZ > terrain.waterY - 0.35) { nx = S.x; S.vx = 0; }
      else { nx = S.x; nz = S.z; S.vx = 0; S.vz = 0; }
    }
    S.x = nx; S.z = nz;
    const gy = terrain.heightAt(S.x, S.z);

    // vertical physics
    if (S.grounded) {
      S.y = gy; S.vy = 0;
      if (S.airTime > 0.25) { // landing dust
        dust.spawn(S.x, S.y + 0.1, S.z, 0, 0.4, 0, 1.2, 0xd8c9a8);
        dust.spawn(S.x + 0.3, S.y + 0.1, S.z - 0.2, 0.4, 0.3, 0.2, 0.9, 0xd8c9a8);
      }
      S.airTime = 0;
    } else {
      S.airTime += dt;
      S.vy -= 22 * dt;
      S.y += S.vy * dt;
      if (S.y <= gy) {
        // landing
        const impact = Math.abs(S.vy);
        S.y = gy; S.vy = 0; S.grounded = true;
        if (impact > 5) dust.spawn(S.x, S.y + 0.1, S.z, 0, 0.5, 0, 1.4, 0xd8c9a8);
      } else if (S.y - gy < 0.25 && S.vy <= 0.5) {
        // stick to downward slopes
        S.y = gy; S.vy = 0; S.grounded = true;
      }
    }

    // dust while running
    if (S.grounded && S.speed > 6.2) {
      S.stepDust -= dt * S.speed;
      if (S.stepDust <= 0) { S.stepDust = 2.6; dust.spawn(S.x - Math.sin(S.heading) * 0.3, S.y + 0.08, S.z - Math.cos(S.heading) * 0.3, -S.vx * 0.08, 0.5, -S.vz * 0.08, 0.7, 0xd8c9a8); }
    }
  }

  /** procedural character animation */
  function animateChar(dt, running) {
    const moveAmt = clamp(S.speed / 8.4, 0, 1);
    S.moveAmt = damp(S.moveAmt, S.grounded ? moveAmt : 0.2, 10, dt);
    const stride = running ? 2.7 : 1.5;
    if (S.grounded) S.phase += (S.speed / stride) * Math.PI * 2 * dt;
    const ph = S.phase;
    const walking = S.moveAmt > 0.03;

    // root placement
    char.root.position.set(S.x, S.y, S.z);
    char.root.rotation.y = S.heading;

    // body lean + bob
    const bob = walking && S.grounded ? Math.abs(Math.sin(ph)) * (0.035 + S.moveAmt * 0.05) : 0;
    char.hips.position.y = 0.96 + bob - (S.grounded ? 0 : 0.06);
    const leanAmt = S.grounded ? S.moveAmt * (running ? 0.26 : 0.1) : 0.12;
    char.body.rotation.x = damp(char.body.rotation.x, leanAmt, 8, dt);
    char.hips.rotation.y = damp(char.hips.rotation.y, walking ? Math.sin(ph) * 0.09 * (1 + S.moveAmt) : 0, 10, dt);
    char.hips.rotation.z = damp(char.hips.rotation.z, walking ? Math.cos(ph) * 0.03 : 0, 8, dt);

    // legs
    const amp = (running ? 0.95 : 0.55) * Math.min(1, S.moveAmt * 1.6);
    if (!S.grounded) {
      // jump / fall pose
      const tuck = clamp(0.5 - S.vy * 0.04, 0.1, 0.9);
      char.legL.hip.rotation.x = damp(char.legL.hip.rotation.x, 0.55 * tuck, 12, dt);
      char.legR.hip.rotation.x = damp(char.legR.hip.rotation.x, -0.25 * tuck + 0.15, 12, dt);
      char.legL.knee.rotation.x = damp(char.legL.knee.rotation.x, -0.9 * tuck, 12, dt);
      char.legR.knee.rotation.x = damp(char.legR.knee.rotation.x, -0.5 * tuck, 12, dt);
      char.legL.ankle.rotation.x = damp(char.legL.ankle.rotation.x, 0.25, 10, dt);
      char.legR.ankle.rotation.x = damp(char.legR.ankle.rotation.x, 0.2, 10, dt);
    } else if (walking) {
      const sl = Math.sin(ph), sr = Math.sin(ph + Math.PI);
      char.legL.hip.rotation.x = -sl * amp;
      char.legR.hip.rotation.x = -sr * amp;
      // knees bend while the leg swings forward (and on push-off)
      char.legL.knee.rotation.x = Math.max(0, Math.sin(ph + Math.PI * 0.55)) * amp * 1.5 + (running ? 0.15 : 0);
      char.legR.knee.rotation.x = Math.max(0, Math.sin(ph + 1.55)) * amp * 1.5 + (running ? 0.15 : 0);
      char.legL.ankle.rotation.x = Math.sin(ph + 0.6) * 0.22 * amp;
      char.legR.ankle.rotation.x = Math.sin(ph + Math.PI + 0.6) * 0.22 * amp;
    } else {
      // idle breathing
      const br = Math.sin(performance.now() * 0.0016);
      const k = 1 - Math.exp(-8 * dt);
      char.legL.hip.rotation.x = lerp(char.legL.hip.rotation.x, 0.02, k);
      char.legR.hip.rotation.x = lerp(char.legR.hip.rotation.x, -0.02, k);
      char.legL.knee.rotation.x = lerp(char.legL.knee.rotation.x, 0.03, k);
      char.legR.knee.rotation.x = lerp(char.legR.knee.rotation.x, 0.03, k);
      char.legL.ankle.rotation.x = lerp(char.legL.ankle.rotation.x, 0, k);
      char.legR.ankle.rotation.x = lerp(char.legR.ankle.rotation.x, 0, k);
      char.torso.position.y = 0.12 + br * 0.004;
    }
    if (walking) char.torso.position.y = 0.12;

    // arms (opposite the legs)
    if (!S.grounded) {
      const up = clamp(0.6 - S.vy * 0.05, 0, 1);
      char.armL.shoulder.rotation.x = damp(char.armL.shoulder.rotation.x, -0.9 * up, 10, dt);
      char.armR.shoulder.rotation.x = damp(char.armR.shoulder.rotation.x, -0.9 * up, 10, dt);
      char.armL.shoulder.rotation.z = damp(char.armL.shoulder.rotation.z, -0.55 * up, 10, dt);
      char.armR.shoulder.rotation.z = damp(char.armR.shoulder.rotation.z, 0.55 * up, 10, dt);
      char.armL.elbow.rotation.x = damp(char.armL.elbow.rotation.x, -0.4, 10, dt);
      char.armR.elbow.rotation.x = damp(char.armR.elbow.rotation.x, -0.4, 10, dt);
    } else if (walking) {
      const aa = (running ? 0.9 : 0.5) * Math.min(1, S.moveAmt * 1.6);
      char.armL.shoulder.rotation.x = Math.sin(ph) * aa;
      char.armR.shoulder.rotation.x = Math.sin(ph + Math.PI) * aa;
      char.armL.shoulder.rotation.z = -0.09;
      char.armR.shoulder.rotation.z = 0.09;
      const bend = running ? -1.35 : -0.35;
      char.armL.elbow.rotation.x = bend;
      char.armR.elbow.rotation.x = bend;
    } else {
      const k = 1 - Math.exp(-6 * dt);
      const br = Math.sin(performance.now() * 0.0014) * 0.03;
      char.armL.shoulder.rotation.x = lerp(char.armL.shoulder.rotation.x, 0.02, k);
      char.armR.shoulder.rotation.x = lerp(char.armR.shoulder.rotation.x, 0.02, k);
      char.armL.shoulder.rotation.z = lerp(char.armL.shoulder.rotation.z, -0.1 - br, k);
      char.armR.shoulder.rotation.z = lerp(char.armR.shoulder.rotation.z, 0.1 + br, k);
      char.armL.elbow.rotation.x = lerp(char.armL.elbow.rotation.x, -0.14, k);
      char.armR.elbow.rotation.x = lerp(char.armR.elbow.rotation.x, -0.14, k);
    }
    // head looks slightly into the turn / camera
    char.head.rotation.y = damp(char.head.rotation.y, clamp((cam.yaw - S.heading - Math.PI) * 0.25, -0.5, 0.5), 5, dt);
  }

  /* ═════════ driving ═════════ */
  function enterCar(car) {
    if (!car) return;
    S.mode = "car"; S.car = car; car.driven = true;
    S.carSpeed = Math.abs(car.v) * (car.v >= 0 ? 1 : -1) * 0.5;
    S.carYaw = car.heading;
    S.carSteer = 0;
    char.root.visible = false;
    // camera snaps behind the car
    cam.yaw = car.heading + Math.PI; cam.lookIdle = 99;
    cam.distTarget = car.kind === "higer" || car.kind === "fuso" ? 15 : 10.5;
    // headlights
    if (!car.headlights) {
      const hl = new THREE.SpotLight(0xfff3d0, 0, 55, 0.5, 0.55, 1.2);
      hl.position.set(car.bounds.len / 2 + 0.2, 0.85, 0);
      hl.target.position.set(car.bounds.len / 2 + 16, 0.2, 0);
      car.group.add(hl); car.group.add(hl.target);
      car.headlights = hl;
    }
    dust.spawn(car.x, car.group.position.y + 0.4, car.z, 0, 0.6, 0, 1.2, 0xcccccc);
  }

  function exitCar() {
    const car = S.car; if (!car) return;
    car.driven = false; car.v = 0; car.v = 0; car.speed = 0;
    car.braking = true;
    // step out on the left side of the car
    const lx = Math.cos(car.heading), lz = -Math.sin(car.heading);
    let px = car.x + lx * (car.bounds.wid / 2 + 1.1), pz = car.z + lz * (car.bounds.wid / 2 + 1.1);
    const half = car.bounds.len / 2 + 0.6;
    // re-register on whichever road route is nearest so traffic logic resumes
    const route = nearestRoute(car.x, car.z);
    if (route) {
      const rel = clamp((car.x - route.x0) * route.ux + (car.z - route.z0) * route.uz, 0, route.len);
      car.route = route; car.s = rel;
      car.dir = ((car.x - route.x0) * route.ux + (car.z - route.z0) * route.uz) >= 0 ? 1 : 1;
      const lane = car.lane;
      // decide direction that puts the lane offset closest to the car's current side
      const lxr = -route.uz, lzr = route.ux;
      const side = (car.x - route.x0 - route.ux * rel) * lxr + (car.z - route.z0 - route.uz * rel) * lzr;
      car.dir = side >= 0 ? 1 : -1;
      car.lane = Math.abs(side) > 0.5 ? clamp(Math.abs(side), 1, route.w * 0.5 - 1.4) : lane;
    }
    const res = colliders.resolveCircle(px, pz, 0.42, terrain.heightAt(px, pz), 1.6);
    S.x = res.x; S.z = res.z; S.y = terrain.heightAt(S.x, S.z); S.vx = 0; S.vz = 0; S.vy = 0; S.grounded = true;
    S.heading = car.heading + Math.PI / 2;
    S.mode = "foot"; S.car = null;
    char.root.visible = true;
    if (car.headlights) car.headlights.intensity = 0;
    cam.distTarget = 7.2;
    cam.yaw = S.heading + Math.PI;
  }

  function nearestRoute(x, z) {
    let best = null, bd = 1e9;
    for (const r of vehicles.cars) {
      // route objects live on each car; use unique cache instead
    }
    const seen = new Set();
    for (const c of vehicles.cars) {
      const r = c.route; if (!r || seen.has(r)) continue; seen.add(r);
      const dx = r.x1 - r.x0, dz = r.z1 - r.z0, len = r.len;
      const t = clamp(((x - r.x0) * dx + (z - r.z0) * dz) / (len * len), 0, 1);
      const cx = r.x0 + dx * t, cz = r.z0 + dz * t;
      const d = Math.hypot(x - cx, z - cz);
      if (d < bd) { bd = d; best = r; }
    }
    return best;
  }

  function updateCar(dt, input, sky) {
    const car = S.car;
    const mv = input.moveVector();
    const throttle = mv.y;      // forward +1 / reverse -1
    const steerIn = mv.x;       // right +1 / left -1
    const handbrake = input.keys.has(" ");
    const len = car.bounds.len, wid = car.bounds.wid;

    // ── longitudinal physics ──
    const MAXF = car.kind === "higer" ? 21 : car.kind === "fuso" ? 18 : car.kind === "duster" ? 23 : 25;
    const MAXR = 8;
    const ACC = car.kind === "higer" ? 5.5 : car.kind === "fuso" ? 6 : car.kind === "duster" ? 8.5 : 10.5;
    let v = S.carSpeed;
    if (throttle > 0.1) {
      v += ACC * throttle * dt * (v < 0 ? 2.2 : 1);            // throttle (stronger when braking out of reverse)
    } else if (throttle < -0.1) {
      v += (v > 0.4 ? -ACC * 1.9 : -ACC * 0.65) * -throttle * dt; // brake first, then reverse
    } else {
      // engine braking / rolling resistance
      v = damp(v, 0, 0.9, dt);
    }
    if (handbrake) v = damp(v, 0, 4.5, dt);
    // drag + slope gravity
    v -= v * Math.abs(v) * 0.0012 * dt * 10;
    const fwd = { x: Math.sin(S.carYaw), z: Math.cos(S.carYaw) };
    const n = terrain.normalAt(car.x, car.z, _v);
    const uphill = -(fwd.x * n.x + fwd.z * n.z);
    v -= uphill * 9.5 * dt;
    v = clamp(v, -MAXR, MAXF);
    if (throttle === 0 && Math.abs(v) < 0.25) v = 0;

    // ── steering ──
    const steerMax = 0.62;
    S.carSteer = damp(S.carSteer, steerIn * steerMax, 7, dt);
    const spdF = clamp(Math.abs(v) / 9, 0, 1);
    const dirSign = v >= 0 ? 1 : -1;
    S.carYaw -= S.carSteer * (1.85 / (1 + Math.abs(v) / 17)) * dirSign * dt;
    // handbrake drift: extra yaw + lateral slide
    if (handbrake && Math.abs(v) > 5) S.carYaw -= S.carSteer * 1.4 * dirSign * dt;

    // ── integrate + collision ──
    const nf = { x: Math.sin(S.carYaw), z: Math.cos(S.carYaw) };
    let nx = car.x + fwd.x * v * dt, nz = car.z + fwd.z * v * dt;
    nx = clamp(nx, -495, 495); nz = clamp(nz, -495, 495);
    const radius = wid / 2 + 0.12;
    // test front & rear reference points against the static colliders
    let hit = false;
    const pts = [[-len / 2 + radius, 0], [len / 2 - radius, 0]];
    for (const [off, side] of pts) {
      const px = nx + nf.x * off, pz = nz + nf.z * off;
      if (!colliders.isFree(px, pz, radius)) { hit = true; break; }
    }
    // water check
    const gy2 = terrain.heightAt(nx, nz);
    if (gy2 < terrain.waterY - 0.25) hit = true;
    // traffic cars
    if (!hit) {
      for (const b of vehicles.carBoxes()) {
        if (b.car === car) continue;
        if (nx > b.x0 - wid / 2 && nx < b.x1 + wid / 2 && nz > b.z0 - wid / 2 && nz < b.z1 + wid / 2) { hit = true; break; }
      }
    }
    if (hit) {
      // bump: kill most of the speed and bounce back a little
      const impact = Math.abs(v);
      v = -v * 0.22;
      S.carYaw += (Math.random() - 0.5) * 0.04;
      if (impact > 3) {
        for (let i = 0; i < 3; i++) dust.spawn(car.x + nf.x * len * 0.45, car.group.position.y + 0.6, car.z + nf.z * len * 0.45, (Math.random() - 0.5) * 3, 1 + Math.random(), (Math.random() - 0.5) * 3, 1.3, 0xcccccc);
      }
    } else {
      car.x = nx; car.z = nz;
    }
    S.carSpeed = v;
    car.v = v;
    car.braking = throttle < -0.1 || handbrake;

    // ── place on terrain with pitch/roll ──
    const gy = terrain.heightAt(car.x, car.z);
    const hF = terrain.heightAt(car.x + nf.x * len * 0.4, car.z + nf.z * len * 0.4);
    const hB = terrain.heightAt(car.x - nf.x * len * 0.4, car.z - nf.z * len * 0.4);
    const rxv = Math.cos(S.carYaw), rzv = -Math.sin(S.carYaw); // right vector
    const hR = terrain.heightAt(car.x + rxv * wid * 0.45, car.z + rzv * wid * 0.45);
    const hL = terrain.heightAt(car.x - rxv * wid * 0.45, car.z - rzv * wid * 0.45);
    const pitchT = Math.atan2(hB - hF, len * 0.8);
    const rollT = Math.atan2(hR - hL, wid * 0.9);
    S.carPitch = damp(S.carPitch, pitchT, 8, dt);
    S.carRoll = damp(S.carRoll, rollT - S.carSteer * Math.abs(v) * 0.006, 8, dt);
    car.group.position.set(car.x, gy, car.z);
    car.group.rotation.set(0, -S.carYaw, 0);
    car.group.rotateZ(S.carPitch);
    car.group.rotateX(S.carRoll);
    car.heading = S.carYaw;
    // wheels
    S.carWheelSpin += v * dt / car.wheelR;
    for (const w of car.wheels) {
      w.mesh.rotation.z = -S.carWheelSpin;
      if (w.front) w.mesh.rotation.y = damp(w.mesh.rotation.y, S.carSteer * 0.8, 8, dt);
    }
    car.wheelSpin = S.carWheelSpin;
    // headlights at night
    if (car.headlights) car.headlights.intensity = sky.nightFactor * 260 + 12;
    // skid dust when drifting / handbrake at speed
    if (handbrake && Math.abs(v) > 6) {
      dust.spawn(car.x - nf.x * len * 0.35, gy + 0.3, car.z - nf.z * len * 0.35, (Math.random() - 0.5) * 2, 0.8, (Math.random() - 0.5) * 2, 1.4, 0xcfcfcf);
    }
    // ambient dust while driving fast
    if (Math.abs(v) > 12 && Math.random() < dt * 6) {
      dust.spawn(car.x - nf.x * len * 0.5, gy + 0.25, car.z - nf.z * len * 0.5, -nf.x * 2, 0.5, -nf.z * 2, 0.8, 0xd8c9a8);
    }
    // car audio implied by main; expose speed for engine sound pitch
    return Math.abs(v);
  }

  /* ═════════ camera ═════════ */
  function updateCamera(dt, input, opts = {}) {
    const look = input.takeLook();
    const target = cam.target;
    const cinema = opts.cinema || 0;
    if (S.mode === "foot") target.set(S.x, S.y + 1.55 + cinema * 0.9, S.z);
    else { const c = S.car; target.set(c.x, c.group.position.y + (c.kind === "higer" ? 2.6 : 1.7), c.z); }

    // look input
    if (look.dx || look.dy) {
      cam.yaw -= look.dx * 0.0052;
      cam.pitch = clamp(cam.pitch + look.dy * 0.0042, S.mode === "car" ? 0.06 : -0.25, 1.15);
      cam.lookIdle = 0;
    }
    cam.lookIdle += dt;
    if (look.zoom) { cam.distTarget = clamp(cam.distTarget + look.zoom * 0.7, 3.6, 18); }

    // auto-follow behind the character when moving (only if the player isn't looking around)
    if (cam.lookIdle > 1.6) {
      if (S.mode === "foot" && S.speed > 1.2) {
        cam.yaw = dampAngle(cam.yaw, S.heading + Math.PI, 1.6, dt);
        cam.pitch = damp(cam.pitch, 0.3, 1.0, dt);
      } else if (S.mode === "car" && Math.abs(S.carSpeed) > 2) {
        cam.yaw = dampAngle(cam.yaw, S.carYaw + Math.PI + (S.carSpeed < 0 ? 0 : 0), 2.1, dt);
        cam.pitch = damp(cam.pitch, 0.26, 1.4, dt);
      }
    }
    // spherical offset
    if (cinema > 0.2) { cam.distTarget = 7.2; cam.dist = lerp(cam.dist, 30 * cinema + 7.2 * (1 - cinema), Math.min(1, dt * 6)); cam.pitch = lerp(cam.pitch, 0.46 * cinema + 0.3 * (1 - cinema), Math.min(1, dt * 4)); }
    else if (!opts || !opts.cinema) { cam.dist = damp(cam.dist, cam.distTarget, 5, dt); }
    const cp = Math.cos(cam.pitch), sp = Math.sin(cam.pitch);
    const dirX = Math.sin(cam.yaw) * cp, dirY = sp, dirZ = Math.cos(cam.yaw) * cp;

    // camera occlusion: pull in if a building is between target & camera
    let dist = cam.dist;
    for (let d = 0.8; d < dist; d += 0.5) {
      const px = target.x + dirX * d, pz = target.z + dirZ * d, py = target.y + dirY * d;
      let blocked = false;
      for (const b of colliders.boxes) {
        if (py < b.y0 || py > b.y1 + 1.0) continue;
        if (px > b.x0 - 0.25 && px < b.x1 + 0.25 && pz > b.z0 - 0.25 && pz < b.z1 + 0.25) { blocked = true; break; }
      }
      if (blocked) { dist = Math.max(1.6, d - 0.4); break; }
    }
    const desired = _v.set(target.x + dirX * dist, target.y + dirY * dist, target.z + dirZ * dist);
    const groundAtCam = terrain.heightAt(desired.x, desired.z);
    if (desired.y < groundAtCam + 0.45) desired.y = groundAtCam + 0.45;
    // spring smoothing (frame-rate independent)
    const k = 1 - Math.exp(-(S.mode === "car" ? 7.5 : 11) * dt);
    camera.position.x = lerp(camera.position.x, desired.x, k);
    camera.position.y = lerp(camera.position.y, desired.y, k);
    camera.position.z = lerp(camera.position.z, desired.z, k);
    // look-at smoothing
    camTarget.x = lerp(camTarget.x, target.x, 1 - Math.exp(-16 * dt));
    camTarget.y = lerp(camTarget.y, target.y, 1 - Math.exp(-12 * dt));
    camTarget.z = lerp(camTarget.z, target.z, 1 - Math.exp(-16 * dt));
    camera.lookAt(camTarget);
    // subtle FOV kick when running fast / driving fast
    const speedK = S.mode === "car" ? clamp(Math.abs(S.carSpeed) / 25, 0, 1) : 0;
    const targetFov = 62 + speedK * 9;
    camera.fov = lerp(camera.fov, targetFov, 1 - Math.exp(-3 * dt));
    camera.updateProjectionMatrix();
  }

  /* ═════════ main update ═════════ */
  function update(dt, input, sky, audio, opts = {}) {
    // enter/exit car
    if (input.takeAction("car")) {
      if (S.mode === "foot") {
        const near = vehicles.nearestCar(S.x, S.z, 4.6);
        if (near) { enterCar(near); audio?.play("door"); }
      } else {
        exitCar(); audio?.play("door");
      }
    }
    if (S.mode === "foot") {
      updateFoot(dt, input, sky);
      animateChar(dt, input.running());
      torch.intensity = sky.nightFactor * 26;
      torch.position.set(S.x + Math.sin(S.heading) * 0.5, S.y + 1.3, S.z + Math.cos(S.heading) * 0.5);
      torch.target.position.set(S.x + Math.sin(cam.yaw) * -6, S.y, S.z + Math.cos(cam.yaw) * -6);
      torch.target.updateMatrixWorld();
    } else {
      updateCar(dt, input, sky);
      char.root.visible = false;
      torch.intensity = 0;
    }
    dust.update(dt);
    updateCamera(dt, input, opts);
  }

  /** what text should the interaction prompt show? */
  function promptText() {
    if (S.mode === "car") return "E — النزول من السيارة";
    const near = vehicles.nearestCar(S.x, S.z, 4.6);
    return near ? `E — اركب ${carName(near.kind)}` : "";
  }

  function carName(kind) {
    return { symbol: "رينو سيمبول", clio: "كليو", swift: "سويفت", golf: "غولف", duster: "داسيا دوستر", higer: "حافلة هيجر", fuso: "شاحنة فوسو" }[kind] || "سيارة";
  }

  return { state: S, update, promptText, enterCar, exitCar, camera: cam, carName };
}
