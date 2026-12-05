/**
 * ALGER HOMTI — procedural model foundry.
 *
 * Every actor in the game is modelled here out of primitives: the hero in his
 * Lacoste polo, TMAX scooters, the yellow Algiers taxi, the Renault-ish sedan,
 * palm trees, ficus, street furniture and the Casbah crowd.
 *
 * The hero is built as a small joint hierarchy so animation is pure procedural
 * math (no skinned-mesh assets, no external downloads).
 */

import * as THREE from 'three';
import { box, cyl, sphere, plane, M, add, mergeParts } from '../world/kit.js';

/* ===================================================================== HERO */

const LACOSTE_GREEN = 0x14915a;

function poloTexture() {
  const c = document.createElement('canvas');
  c.width = 256;
  c.height = 256;
  const x = c.getContext('2d');
  // piqué knit
  x.fillStyle = '#14915a';
  x.fillRect(0, 0, 256, 256);
  for (let i = 0; i < 5000; i++) {
    const v = Math.random() * 40 - 20;
    x.fillStyle = `rgba(${18 + v},${150 + v},${96 + v},0.35)`;
    x.fillRect(Math.random() * 256, Math.random() * 256, 2, 2);
  }
  // placket
  x.fillStyle = 'rgba(255,255,255,0.9)';
  x.fillRect(120, 0, 16, 60);
  // buttons
  for (let i = 0; i < 2; i++) {
    x.fillStyle = '#f0f0e8';
    x.beginPath();
    x.arc(128, 20 + i * 22, 4, 0, 6.28);
    x.fill();
  }
  // collar
  x.fillStyle = '#f5f3ea';
  x.fillRect(0, 0, 256, 14);
  // crocodile mark (right chest, as worn)
  x.save();
  x.translate(190, 52);
  x.fillStyle = '#f4f2e8';
  x.beginPath();
  x.ellipse(0, 0, 17, 9, -0.25, 0, 6.28);
  x.fill();
  x.beginPath();
  x.ellipse(20, -1, 7, 4.5, -0.45, 0, 6.28);
  x.fill();
  // open jaw
  x.beginPath();
  x.moveTo(24, -3);
  x.lineTo(34, -8);
  x.lineTo(27, 0);
  x.closePath();
  x.fill();
  // legs
  for (let i = 0; i < 2; i++) {
    x.beginPath();
    x.ellipse(-8 + i * 9, 10, 4, 6, 0.3, 0, 6.28);
    x.fill();
  }
  x.restore();
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  return t;
}

function jeansTexture() {
  const c = document.createElement('canvas');
  c.width = 128;
  c.height = 128;
  const x = c.getContext('2d');
  x.fillStyle = '#2d3f5c';
  x.fillRect(0, 0, 128, 128);
  for (let i = 0; i < 2600; i++) {
    const v = Math.random() * 30;
    x.fillStyle = `rgba(${40 + v},${58 + v},${88 + v},0.42)`;
    x.fillRect(Math.random() * 128, Math.random() * 128, 1, 3);
  }
  x.strokeStyle = 'rgba(240,240,230,0.5)';
  x.setLineDash([4, 4]);
  x.beginPath();
  x.moveTo(10, 0);
  x.lineTo(10, 128);
  x.moveTo(118, 0);
  x.lineTo(118, 128);
  x.stroke();
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  return t;
}

/**
 * The hero — "Hammou", a Bab El Oued kid in a Lacoste polo.
 * Returns { root, parts, mats } where parts are the joint pivots used by the
 * animation system in player.js.
 */
export function buildHero() {
  const root = new THREE.Group();
  root.name = 'hero';

  const skin = new THREE.MeshStandardMaterial({ color: 0x9a6642, roughness: 0.72 });
  const skinDark = new THREE.MeshStandardMaterial({ color: 0x82533a, roughness: 0.75 });
  const polo = new THREE.MeshStandardMaterial({ map: poloTexture(), roughness: 0.86 });
  const jeans = new THREE.MeshStandardMaterial({ map: jeansTexture(), roughness: 0.9 });
  const shoe = new THREE.MeshStandardMaterial({ color: 0xf2f2ee, roughness: 0.6 });
  const sole = new THREE.MeshStandardMaterial({ color: 0x1c1c1e, roughness: 0.9 });
  const hair = new THREE.MeshStandardMaterial({ color: 0x1a1310, roughness: 0.85 });
  const chain = new THREE.MeshStandardMaterial({ color: 0xe8c65a, roughness: 0.25, metalness: 1.0 });

  // hips
  const hips = new THREE.Object3D();
  hips.position.y = 0.92;
  root.add(hips);

  const pelvis = new THREE.Mesh(cyl(0.19, 0.17, 0.24, 10), jeans);
  pelvis.position.y = 0.02;
  add(hips, pelvis);

  // torso
  const torso = new THREE.Object3D();
  torso.position.y = 0.12;
  hips.add(torso);
  const chest = new THREE.Mesh(new THREE.CapsuleGeometry(0.21, 0.34, 6, 12), polo);
  chest.position.y = 0.24;
  chest.scale.set(1.12, 1, 0.78);
  add(torso, chest);
  // shoulders
  const shoulders = new THREE.Mesh(new THREE.CapsuleGeometry(0.1, 0.34, 4, 10), polo);
  shoulders.rotation.z = Math.PI / 2;
  shoulders.position.y = 0.44;
  shoulders.scale.set(1, 1, 0.85);
  add(torso, shoulders);
  // collar
  const collar = new THREE.Mesh(cyl(0.14, 0.11, 0.07, 12), new THREE.MeshStandardMaterial({ color: 0xf5f3ea, roughness: 0.8 }));
  collar.position.y = 0.55;
  add(torso, collar);
  // gold chain
  const chainMesh = new THREE.Mesh(new THREE.TorusGeometry(0.115, 0.012, 4, 16, Math.PI), chain);
  chainMesh.position.set(0, 0.5, 0.035);
  chainMesh.rotation.x = 0.3;
  add(torso, chainMesh, { cast: false });

  // neck + head
  const neck = new THREE.Mesh(cyl(0.07, 0.08, 0.1, 8), skin);
  neck.position.y = 0.6;
  add(torso, neck);

  const headPivot = new THREE.Object3D();
  headPivot.position.y = 0.66;
  torso.add(headPivot);
  const head = new THREE.Mesh(new THREE.SphereGeometry(0.145, 18, 16), skin);
  head.scale.set(0.92, 1.06, 0.98);
  head.position.y = 0.11;
  add(headPivot, head);
  // jaw
  const jaw = new THREE.Mesh(new THREE.SphereGeometry(0.105, 12, 10), skinDark);
  jaw.position.set(0, 0.045, 0.03);
  jaw.scale.set(0.92, 0.72, 0.9);
  add(headPivot, jaw, { cast: false });
  // hair: short fade with a slight quiff
  const hairMesh = new THREE.Mesh(new THREE.SphereGeometry(0.152, 16, 14, 0, Math.PI * 2, 0, Math.PI * 0.62), hair);
  hairMesh.position.set(0, 0.135, -0.005);
  hairMesh.scale.set(0.98, 1, 1);
  add(headPivot, hairMesh, { cast: false });
  // brows + eyes
  const eyeWhite = new THREE.MeshStandardMaterial({ color: 0xf7f4ee, roughness: 0.35 });
  const eyeIris = new THREE.MeshStandardMaterial({ color: 0x3a2416, roughness: 0.3 });
  [-1, 1].forEach((s) => {
    const e = new THREE.Mesh(new THREE.SphereGeometry(0.026, 10, 8), eyeWhite);
    e.position.set(0.052 * s, 0.118, 0.118);
    add(headPivot, e, { cast: false });
    const ir = new THREE.Mesh(new THREE.SphereGeometry(0.013, 8, 6), eyeIris);
    ir.position.set(0.052 * s, 0.118, 0.137);
    add(headPivot, ir, { cast: false });
    const brow = new THREE.Mesh(box(0.06, 0.012, 0.02), hair);
    brow.position.set(0.052 * s, 0.152, 0.128);
    brow.rotation.z = -0.08 * s;
    add(headPivot, brow, { cast: false });
  });
  // nose
  const nose = new THREE.Mesh(new THREE.ConeGeometry(0.026, 0.07, 8), skin);
  nose.rotation.x = Math.PI / 2.1;
  nose.position.set(0, 0.105, 0.145);
  add(headPivot, nose, { cast: false });
  // mouth
  const mouth = new THREE.Mesh(box(0.05, 0.012, 0.012), skinDark);
  mouth.position.set(0, 0.055, 0.132);
  add(headPivot, mouth, { cast: false });
  // ear + earring
  [-1, 1].forEach((s) => {
    const ear = new THREE.Mesh(sphere(0.032, 8, 6), skin);
    ear.scale.set(0.5, 1, 0.7);
    ear.position.set(0.132 * s, 0.105, 0.01);
    add(headPivot, ear, { cast: false });
  });
  const earring = new THREE.Mesh(new THREE.TorusGeometry(0.018, 0.005, 4, 10), chain);
  earring.position.set(0.138, 0.075, 0.01);
  add(headPivot, earring, { cast: false });

  // ---- arms
  const makeArm = (side) => {
    const shoulderPivot = new THREE.Object3D();
    shoulderPivot.position.set(0.235 * side, 0.44, 0);
    torso.add(shoulderPivot);
    // short sleeve
    const sleeve = new THREE.Mesh(new THREE.CapsuleGeometry(0.082, 0.14, 4, 10), polo);
    sleeve.position.y = -0.09;
    add(shoulderPivot, sleeve);
    const bicep = new THREE.Mesh(new THREE.CapsuleGeometry(0.062, 0.16, 4, 10), skin);
    bicep.position.y = -0.26;
    add(shoulderPivot, bicep);
    const elbow = new THREE.Object3D();
    elbow.position.y = -0.38;
    shoulderPivot.add(elbow);
    const forearm = new THREE.Mesh(new THREE.CapsuleGeometry(0.054, 0.2, 4, 10), skin);
    forearm.position.y = -0.13;
    add(elbow, forearm);
    // watch
    const watch = new THREE.Mesh(cyl(0.058, 0.058, 0.03, 10), new THREE.MeshStandardMaterial({ color: 0x20232a, metalness: 0.8, roughness: 0.3 }));
    watch.position.y = -0.04;
    add(elbow, watch, { cast: false });
    const hand = new THREE.Object3D();
    hand.position.y = -0.26;
    elbow.add(hand);
    const palm = new THREE.Mesh(box(0.075, 0.1, 0.045), skin);
    palm.position.y = -0.045;
    add(hand, palm);
    for (let i = 0; i < 4; i++) {
      const finger = new THREE.Mesh(box(0.016, 0.055, 0.016), skin);
      finger.position.set(-0.026 + i * 0.017, -0.118, 0.004);
      add(hand, finger, { cast: false });
    }
    const thumb = new THREE.Mesh(box(0.017, 0.045, 0.017), skin);
    thumb.position.set(0.04 * side, -0.075, 0.02);
    thumb.rotation.z = -0.7 * side;
    add(hand, thumb, { cast: false });
    return { shoulderPivot, elbow, hand };
  };
  const armL = makeArm(-1);
  const armR = makeArm(1);

  // ---- legs
  const makeLeg = (side) => {
    const hipPivot = new THREE.Object3D();
    hipPivot.position.set(0.1 * side, -0.04, 0);
    hips.add(hipPivot);
    const thigh = new THREE.Mesh(new THREE.CapsuleGeometry(0.083, 0.34, 4, 10), jeans);
    thigh.position.y = -0.21;
    add(hipPivot, thigh);
    const knee = new THREE.Object3D();
    knee.position.y = -0.42;
    hipPivot.add(knee);
    const shin = new THREE.Mesh(new THREE.CapsuleGeometry(0.068, 0.34, 4, 10), jeans);
    shin.position.y = -0.2;
    add(knee, shin);
    const ankle = new THREE.Object3D();
    ankle.position.y = -0.4;
    knee.add(ankle);
    const shoeMesh = new THREE.Mesh(box(0.11, 0.075, 0.25), shoe);
    shoeMesh.position.set(0, 0.015, 0.05);
    add(ankle, shoeMesh);
    const soleMesh = new THREE.Mesh(box(0.115, 0.03, 0.26), sole);
    soleMesh.position.set(0, -0.03, 0.05);
    add(ankle, soleMesh);
    return { hipPivot, knee, ankle };
  };
  const legL = makeLeg(-1);
  const legR = makeLeg(1);

  // ---- props: cigarette, knife, pistol
  const cig = new THREE.Group();
  const cigBody = new THREE.Mesh(cyl(0.008, 0.008, 0.07, 6), new THREE.MeshStandardMaterial({ color: 0xf7f4ec, roughness: 0.8 }));
  cigBody.rotation.x = Math.PI / 2;
  cig.add(cigBody);
  const ember = new THREE.Mesh(sphere(0.01, 6, 5), new THREE.MeshStandardMaterial({ color: 0xff5a1e, emissive: 0xff3c00, emissiveIntensity: 4 }));
  ember.position.z = 0.04;
  cig.add(ember);
  cig.position.set(0.0, -0.06, 0.06);
  cig.rotation.set(-0.2, 0, 0.25);
  armR.hand.add(cig);
  cig.visible = false;

  const knife = new THREE.Group();
  const grip = new THREE.Mesh(cyl(0.016, 0.018, 0.11, 8), new THREE.MeshStandardMaterial({ color: 0x2a1a12, roughness: 0.7 }));
  knife.add(grip);
  const guard = new THREE.Mesh(box(0.055, 0.012, 0.02), M.gold());
  guard.position.y = 0.06;
  knife.add(guard);
  // curved kroun d'ari blade
  const bladeShape = new THREE.Shape();
  bladeShape.moveTo(0, 0);
  bladeShape.quadraticCurveTo(0.018, 0.14, 0.075, 0.26);
  bladeShape.quadraticCurveTo(0.03, 0.2, -0.004, 0.13);
  bladeShape.lineTo(0, 0);
  const bladeGeo = new THREE.ExtrudeGeometry(bladeShape, { depth: 0.008, bevelEnabled: false });
  const bladeMesh = new THREE.Mesh(
    bladeGeo,
    new THREE.MeshStandardMaterial({ color: 0xd9dde2, metalness: 0.95, roughness: 0.22, emissive: 0x1a2a2a, emissiveIntensity: 0.3 })
  );
  bladeMesh.position.set(0, 0.06, -0.004);
  knife.add(bladeMesh);
  knife.position.set(0, -0.04, 0.02);
  knife.rotation.set(-0.35, 0, 0.2);
  knife.scale.setScalar(0.9);
  armR.hand.add(knife);
  knife.visible = false;

  const pistol = new THREE.Group();
  const slide = new THREE.Mesh(box(0.04, 0.055, 0.2), new THREE.MeshStandardMaterial({ color: 0x2b2d31, metalness: 0.85, roughness: 0.35 }));
  slide.position.set(0, 0.02, 0.06);
  pistol.add(slide);
  const gripP = new THREE.Mesh(box(0.036, 0.11, 0.06), new THREE.MeshStandardMaterial({ color: 0x1a1c1f, roughness: 0.8 }));
  gripP.position.set(0, -0.05, -0.005);
  gripP.rotation.x = 0.24;
  pistol.add(gripP);
  const barrel = new THREE.Mesh(cyl(0.009, 0.009, 0.09, 8), M.steel());
  barrel.rotation.x = Math.PI / 2;
  barrel.position.set(0, 0.02, 0.2);
  pistol.add(barrel);
  pistol.position.set(0, -0.06, 0.04);
  pistol.rotation.set(-0.1, 0, 0);
  armR.hand.add(pistol);
  pistol.visible = false;

  // backpack? no — mobile phone in pocket, plus a shoulder bag for flavour
  const bag = new THREE.Mesh(box(0.19, 0.22, 0.07), new THREE.MeshStandardMaterial({ color: 0x30302e, roughness: 0.8 }));
  bag.position.set(-0.16, 0.22, -0.15);
  bag.rotation.y = 0.2;
  add(torso, bag, { cast: false });

  root.scale.setScalar(0.965);
  root.traverse((o) => {
    if (o.isMesh) {
      o.castShadow = true;
      o.receiveShadow = true;
    }
  });

  return {
    root,
    parts: {
      hips,
      torso,
      head: headPivot,
      armL,
      armR,
      legL,
      legR,
    },
    props: { cig, knife, pistol, ember },
    height: 1.82,
  };
}

/* ================================================================== MOBILE PHONE */
export function buildPhone() {
  const g = new THREE.Group();
  const body = new THREE.Mesh(box(0.075, 0.15, 0.01), new THREE.MeshStandardMaterial({ color: 0x14161a, roughness: 0.4, metalness: 0.6 }));
  g.add(body);
  const screen = new THREE.Mesh(plane(0.066, 0.135), new THREE.MeshStandardMaterial({ color: 0x6ff5b0, emissive: 0x40ffa0, emissiveIntensity: 2.4 }));
  screen.position.z = 0.006;
  g.add(screen);
  return g;
}

/* ===================================================================== TMAX */

/**
 * Yamaha TMAX-style maxi-scooter: bulbous fairing, twin headlights, stepped
 * seat, big wheels, exhaust. ~90 primitives, merged by hand into a group.
 */
export function buildTMAX(color = 0x1b2a4a) {
  const g = new THREE.Group();
  const paint = new THREE.MeshStandardMaterial({ color, metalness: 0.62, roughness: 0.28 });
  const trim = new THREE.MeshStandardMaterial({ color: 0x15171b, roughness: 0.55, metalness: 0.35 });
  const chrome = new THREE.MeshStandardMaterial({ color: 0xc9ced4, metalness: 1, roughness: 0.16 });
  const seatMat = new THREE.MeshStandardMaterial({ color: 0x24242a, roughness: 0.85 });
  const rubber = M.rubber();
  const lightMat = new THREE.MeshStandardMaterial({ color: 0xfff6dc, emissive: 0xfff0c0, emissiveIntensity: 3.2 });
  const tailMat = new THREE.MeshStandardMaterial({ color: 0xff2b2b, emissive: 0xff1010, emissiveIntensity: 2.8 });

  // chassis
  const floor = new THREE.Mesh(box(0.4, 0.1, 1.35), trim);
  floor.position.set(0, 0.34, 0);
  add(g, floor);

  // front fairing (rounded body)
  const fairing = new THREE.Mesh(new THREE.CapsuleGeometry(0.24, 0.34, 8, 16), paint);
  fairing.rotation.x = Math.PI / 2.15;
  fairing.position.set(0, 0.64, 0.56);
  fairing.scale.set(1.05, 1, 0.82);
  add(g, fairing);

  const frontPanel = new THREE.Mesh(box(0.42, 0.34, 0.26), paint);
  frontPanel.position.set(0, 0.6, 0.78);
  frontPanel.rotation.x = -0.28;
  add(g, frontPanel);

  // windscreen
  const screen = new THREE.Mesh(plane(0.45, 0.42), new THREE.MeshPhysicalMaterial({ color: 0x9fc5d8, transparent: true, opacity: 0.35, roughness: 0.06, metalness: 0.2, side: THREE.DoubleSide }));
  screen.position.set(0, 0.95, 0.78);
  screen.rotation.x = -0.42;
  add(g, screen, { cast: false });

  // headlights (twin boomerangs)
  [-1, 1].forEach((s) => {
    const hl = new THREE.Mesh(box(0.14, 0.05, 0.04), lightMat);
    hl.position.set(0.13 * s, 0.72, 0.9);
    hl.rotation.z = -0.2 * s;
    add(g, hl, { cast: false });
    const tb = new THREE.Mesh(box(0.03, 0.02, 0.02), new THREE.MeshStandardMaterial({ color: 0xffa030, emissive: 0xff8000, emissiveIntensity: 2 }));
    tb.position.set(0.2 * s, 0.62, 0.86);
    add(g, tb, { cast: false });
  });

  // handlebar + mirrors
  const bar = new THREE.Mesh(cyl(0.022, 0.022, 0.62, 8), chrome);
  bar.rotation.z = Math.PI / 2;
  bar.position.set(0, 0.98, 0.6);
  add(g, bar);
  [-1, 1].forEach((s) => {
    const mirrorStem = new THREE.Mesh(cyl(0.012, 0.012, 0.2, 6), trim);
    mirrorStem.position.set(0.28 * s, 1.06, 0.6);
    mirrorStem.rotation.z = -0.35 * s;
    add(g, mirrorStem, { cast: false });
    const mirror = new THREE.Mesh(new THREE.SphereGeometry(0.06, 10, 8, 0, 6.28, 0, 1.57), chrome);
    mirror.scale.set(1, 0.5, 1.4);
    mirror.position.set(0.34 * s, 1.14, 0.58);
    mirror.rotation.x = 0.5;
    add(g, mirror, { cast: false });
    // grip
    const grip = new THREE.Mesh(cyl(0.026, 0.026, 0.12, 8), rubber);
    grip.rotation.z = Math.PI / 2;
    grip.position.set(0.29 * s, 0.98, 0.6);
    add(g, grip, { cast: false });
  });

  // body / tunnel
  const body = new THREE.Mesh(new THREE.CapsuleGeometry(0.22, 0.5, 8, 14), paint);
  body.position.set(0, 0.52, -0.05);
  body.scale.set(1.1, 1, 1.35);
  add(g, body);

  // seat: stepped, sculpted
  const seatBack = new THREE.Mesh(box(0.42, 0.14, 0.44), seatMat);
  seatBack.position.set(0, 0.79, -0.32);
  add(g, seatBack);
  const seatFront = new THREE.Mesh(box(0.36, 0.1, 0.34), seatMat);
  seatFront.position.set(0, 0.74, 0.06);
  add(g, seatFront);
  const backrest = new THREE.Mesh(box(0.4, 0.2, 0.12), seatMat);
  backrest.position.set(0, 0.9, -0.5);
  backrest.rotation.x = -0.2;
  add(g, backrest);

  // rear body + taillight
  const rear = new THREE.Mesh(box(0.36, 0.28, 0.4), paint);
  rear.position.set(0, 0.6, -0.58);
  rear.rotation.x = 0.12;
  add(g, rear);
  const tail = new THREE.Mesh(box(0.26, 0.06, 0.04), tailMat);
  tail.position.set(0, 0.72, -0.76);
  add(g, tail, { cast: false });
  const plate = new THREE.Mesh(plane(0.16, 0.1), new THREE.MeshStandardMaterial({ color: 0xf0d040, emissive: 0x504010, emissiveIntensity: 0.4 }));
  plate.position.set(0, 0.52, -0.79);
  plate.rotation.x = -0.2;
  add(g, plate, { cast: false });

  // exhaust
  const exhaust = new THREE.Mesh(cyl(0.045, 0.055, 0.5, 10), chrome);
  exhaust.rotation.x = Math.PI / 2.1;
  exhaust.position.set(0.16, 0.36, -0.6);
  add(g, exhaust);

  // wheels
  const makeWheel = (z, r = 0.31) => {
    const wg = new THREE.Group();
    const tyre = new THREE.Mesh(new THREE.TorusGeometry(r, 0.075, 10, 22), rubber);
    wg.add(tyre);
    const rim = new THREE.Mesh(new THREE.CylinderGeometry(r * 0.62, r * 0.62, 0.1, 14), chrome);
    rim.rotation.x = Math.PI / 2;
    wg.add(rim);
    for (let i = 0; i < 5; i++) {
      const spoke = new THREE.Mesh(box(0.035, r * 1.2, 0.03), trim);
      spoke.rotation.z = (i / 5) * Math.PI;
      wg.add(spoke);
    }
    const disc = new THREE.Mesh(cyl(r * 0.4, r * 0.4, 0.02, 12), M.steel());
    disc.rotation.x = Math.PI / 2;
    wg.add(disc);
    wg.position.set(0, r, z);
    wg.traverse((o) => {
      if (o.isMesh) {
        o.castShadow = true;
        o.receiveShadow = true;
      }
    });
    g.add(wg);
    return wg;
  };
  const wheelF = makeWheel(0.78, 0.3);
  const wheelR = makeWheel(-0.72, 0.31);

  // forks
  [-1, 1].forEach((s) => {
    const fork = new THREE.Mesh(cyl(0.022, 0.026, 0.55, 8), chrome);
    fork.position.set(0.1 * s, 0.6, 0.76);
    fork.rotation.x = -0.2;
    add(g, fork);
  });

  // front fender
  const fender = new THREE.Mesh(new THREE.CylinderGeometry(0.36, 0.36, 0.18, 14, 1, true, -0.6, 1.9), paint);
  fender.rotation.z = Math.PI / 2;
  fender.position.set(0, 0.34, 0.78);
  fender.material = paint;
  add(g, fender);

  // mirrors stand + top case rack
  const rack = new THREE.Mesh(box(0.3, 0.03, 0.22), trim);
  rack.position.set(0, 0.94, -0.62);
  add(g, rack);

  // key ring detail
  const key = new THREE.Mesh(box(0.02, 0.06, 0.01), M.gold());
  key.position.set(0, 0.92, 0.5);
  add(g, key, { cast: false });

  g.userData.wheels = [wheelF, wheelR];
  return squashVehicle(g);
}

/* ===================================================================== CARS */

/** Algerian yellow taxi: boxy 90s sedan with the classic roof sign. */
export function buildTaxi(color = 0xf2c400) {
  return buildSedan(color, { taxi: true });
}

export function buildSedan(color = 0x8a1f2b, opts = {}) {
  const g = new THREE.Group();
  const paint = new THREE.MeshStandardMaterial({ color, metalness: 0.55, roughness: 0.32 });
  const glass = new THREE.MeshPhysicalMaterial({ color: 0x2a3f4a, metalness: 0.4, roughness: 0.08, transparent: true, opacity: 0.55 });
  const trim = new THREE.MeshStandardMaterial({ color: 0x1a1c20, roughness: 0.6, metalness: 0.4 });
  const rubber = M.rubber();
  const chrome = new THREE.MeshStandardMaterial({ color: 0xd0d4d8, metalness: 1, roughness: 0.18 });

  const bodyLen = 4.3;
  const bodyW = 1.78;

  // lower body
  const hull = new THREE.Mesh(box(bodyW, 0.62, bodyLen), paint);
  hull.position.y = 0.68;
  add(g, hull);
  // bevel shoulders
  const shoulder = new THREE.Mesh(box(bodyW * 0.97, 0.18, bodyLen * 0.96), paint);
  shoulder.position.y = 0.98;
  add(g, shoulder);
  // hood slope
  const hood = new THREE.Mesh(box(bodyW * 0.92, 0.12, 1.2), paint);
  hood.position.set(0, 0.99, 1.42);
  hood.rotation.x = -0.045;
  add(g, hood);
  // boot
  const boot = new THREE.Mesh(box(bodyW * 0.92, 0.16, 1.0), paint);
  boot.position.set(0, 1.0, -1.5);
  add(g, boot);

  // cabin
  const cabin = new THREE.Mesh(box(bodyW * 0.9, 0.62, 2.0), paint);
  cabin.position.set(0, 1.34, -0.15);
  add(g, cabin);
  // greenhouse glass
  const wind = new THREE.Mesh(plane(bodyW * 0.82, 0.62), glass);
  wind.position.set(0, 1.36, 0.86);
  wind.rotation.x = -0.52;
  add(g, wind, { cast: false });
  const rearGlass = new THREE.Mesh(plane(bodyW * 0.8, 0.5), glass);
  rearGlass.position.set(0, 1.36, -1.16);
  rearGlass.rotation.x = 0.56;
  add(g, rearGlass, { cast: false });
  [-1, 1].forEach((s) => {
    const side = new THREE.Mesh(plane(1.9, 0.5), glass);
    side.position.set((bodyW / 2) * 0.905 * s, 1.38, -0.15);
    side.rotation.y = (Math.PI / 2) * s;
    add(g, side, { cast: false });
    // door line
    const door = new THREE.Mesh(box(0.01, 0.5, 0.02), trim);
    door.position.set((bodyW / 2) * 0.9 * s, 0.75, -0.1);
    add(g, door, { cast: false });
    // mirrors
    const mir = new THREE.Mesh(box(0.16, 0.1, 0.08), paint);
    mir.position.set((bodyW / 2 + 0.1) * s, 1.28, 0.72);
    add(g, mir, { cast: false });
  });

  // bumpers
  const bumperF = new THREE.Mesh(box(bodyW * 1.0, 0.26, 0.22), trim);
  bumperF.position.set(0, 0.52, bodyLen / 2 + 0.04);
  add(g, bumperF);
  const bumperR = new THREE.Mesh(box(bodyW * 1.0, 0.26, 0.22), trim);
  bumperR.position.set(0, 0.52, -bodyLen / 2 - 0.04);
  add(g, bumperR);

  // grille + lights
  const grille = new THREE.Mesh(box(bodyW * 0.5, 0.2, 0.05), chrome);
  grille.position.set(0, 0.78, bodyLen / 2 + 0.06);
  add(g, grille, { cast: false });
  [-1, 1].forEach((s) => {
    const hl = new THREE.Mesh(box(0.34, 0.16, 0.06), new THREE.MeshStandardMaterial({ color: 0xfff8e0, emissive: 0xfff2c0, emissiveIntensity: 2.4 }));
    hl.position.set(0.6 * s, 0.82, bodyLen / 2 + 0.07);
    add(g, hl, { cast: false });
    const tl = new THREE.Mesh(box(0.3, 0.18, 0.05), new THREE.MeshStandardMaterial({ color: 0xff2020, emissive: 0xff0808, emissiveIntensity: 2 }));
    tl.position.set(0.62 * s, 0.86, -bodyLen / 2 - 0.06);
    add(g, tl, { cast: false });
  });

  // wheels
  const wheels = [];
  const mkWheel = (x, z) => {
    const wg = new THREE.Group();
    const tyre = new THREE.Mesh(cyl(0.34, 0.34, 0.24, 16), rubber);
    tyre.rotation.z = Math.PI / 2;
    wg.add(tyre);
    const hub = new THREE.Mesh(cyl(0.2, 0.2, 0.26, 12), chrome);
    hub.rotation.z = Math.PI / 2;
    wg.add(hub);
    wg.position.set(x, 0.34, z);
    wg.traverse((o) => {
      if (o.isMesh) {
        o.castShadow = true;
        o.receiveShadow = true;
      }
    });
    g.add(wg);
    wheels.push(wg);
    return wg;
  };
  mkWheel(bodyW / 2 - 0.02, 1.42);
  mkWheel(-bodyW / 2 + 0.02, 1.42);
  mkWheel(bodyW / 2 - 0.02, -1.42);
  mkWheel(-bodyW / 2 + 0.02, -1.42);

  // taxi roof sign + checker stripe
  if (opts.taxi) {
    const signBox = new THREE.Mesh(box(0.7, 0.22, 0.34), new THREE.MeshStandardMaterial({ color: 0x151517, roughness: 0.6 }));
    signBox.position.set(0, 1.78, -0.1);
    add(g, signBox);
    const glow = new THREE.Mesh(plane(0.62, 0.16), new THREE.MeshStandardMaterial({ color: 0xffe9a0, emissive: 0xffd060, emissiveIntensity: 3 }));
    glow.position.set(0, 1.78, 0.075);
    add(g, glow, { cast: false });
    // checker band
    const c = document.createElement('canvas');
    c.width = 64;
    c.height = 8;
    const cx = c.getContext('2d');
    for (let i = 0; i < 8; i++) {
      cx.fillStyle = i % 2 ? '#111' : '#f4f4f4';
      cx.fillRect(i * 8, 0, 8, 8);
    }
    const tex = new THREE.CanvasTexture(c);
    tex.wrapS = THREE.RepeatWrapping;
    tex.repeat.set(8, 1);
    const bandMat = new THREE.MeshStandardMaterial({ map: tex, roughness: 0.6 });
    [-1, 1].forEach((s) => {
      const band = new THREE.Mesh(plane(3.4, 0.16), bandMat);
      band.position.set((bodyW / 2 + 0.005) * s, 0.88, 0);
      band.rotation.y = (Math.PI / 2) * s;
      add(g, band, { cast: false });
    });
  }

  g.userData.wheels = wheels;
  return squashVehicle(g);
}

/** Small Algerian hatchback / delivery van. */
export function buildVan(color = 0xe8e6de) {
  const g = new THREE.Group();
  const paint = new THREE.MeshStandardMaterial({ color, metalness: 0.35, roughness: 0.5 });
  const glass = new THREE.MeshPhysicalMaterial({ color: 0x334a55, metalness: 0.4, roughness: 0.1, transparent: true, opacity: 0.5 });
  const hull = new THREE.Mesh(box(1.9, 1.5, 4.0), paint);
  hull.position.y = 1.05;
  add(g, hull);
  const cabin = new THREE.Mesh(box(1.86, 0.7, 1.4), paint);
  cabin.position.set(0, 1.9, 1.0);
  add(g, cabin);
  const w = new THREE.Mesh(plane(1.7, 0.6), glass);
  w.position.set(0, 1.92, 1.7);
  w.rotation.x = -0.25;
  add(g, w, { cast: false });
  [-1, 1].forEach((s) => {
    const side = new THREE.Mesh(plane(1.2, 0.55), glass);
    side.position.set(0.955 * s, 1.92, 1.0);
    side.rotation.y = (Math.PI / 2) * s;
    add(g, side, { cast: false });
  });
  const wheels = [];
  const mkWheel = (x, z) => {
    const wg = new THREE.Group();
    const tyre = new THREE.Mesh(cyl(0.4, 0.4, 0.26, 14), M.rubber());
    tyre.rotation.z = Math.PI / 2;
    wg.add(tyre);
    wg.position.set(x, 0.4, z);
    wg.traverse((o) => {
      if (o.isMesh) o.castShadow = true;
    });
    g.add(wg);
    wheels.push(wg);
  };
  mkWheel(0.9, 1.35);
  mkWheel(-0.9, 1.35);
  mkWheel(0.9, -1.35);
  mkWheel(-0.9, -1.35);
  g.userData.wheels = wheels;
  return squashVehicle(g);
}

/* ================================================================ VEGETATION */

/** Washingtonia-style palm: segmented trunk + arcing fronds. */
export function buildPalm(height = 8, seed = 1) {
  const g = new THREE.Group();
  const trunkMat = new THREE.MeshStandardMaterial({ color: 0x8a7355, roughness: 0.95 });
  const segs = Math.max(6, Math.floor(height / 1.1));
  for (let i = 0; i < segs; i++) {
    const t = i / segs;
    const r = 0.32 * (1 - t * 0.42);
    const seg = new THREE.Mesh(cyl(r * 0.92, r, height / segs, 8), trunkMat);
    seg.position.y = (i + 0.5) * (height / segs);
    seg.rotation.y = i * 0.4;
    seg.position.x = Math.sin(i * 0.6) * 0.06;
    add(g, seg);
  }
  const crown = new THREE.Group();
  crown.position.y = height;
  g.add(crown);
  const frondMat = M.frond();
  const n = 12;
  for (let i = 0; i < n; i++) {
    const a = (i / n) * Math.PI * 2 + seed;
    const droop = 0.5 + Math.random() * 0.5;
    const frond = new THREE.Mesh(plane(0.9, 2.6, 1, 3), frondMat);
    frond.position.set(0, 0, 0);
    frond.rotation.set(0, a, 0);
    const pivot = new THREE.Object3D();
    pivot.rotation.y = a;
    pivot.rotation.x = -0.55 - droop * 0.5;
    frond.position.x = 0;
    frond.position.z = 1.2;
    frond.castShadow = true;
    pivot.add(frond);
    crown.add(pivot);
  }
  // date clusters
  const dates = new THREE.Mesh(new THREE.SphereGeometry(0.28, 8, 6), new THREE.MeshStandardMaterial({ color: 0xb8861f, roughness: 0.8 }));
  dates.position.y = -0.2;
  crown.add(dates);
  g.userData.crown = crown;
  return g;
}

/** Ficus / plane tree: instanced leaf cards around a branching trunk. */
export function buildTree(height = 6, seed = 3) {
  const g = new THREE.Group();
  const barkMat = new THREE.MeshStandardMaterial({ color: 0x5a4a38, roughness: 0.95 });
  const trunk = new THREE.Mesh(cyl(0.16, 0.28, height * 0.55, 8), barkMat);
  trunk.position.y = height * 0.27;
  add(g, trunk);
  const rnd = (s) => {
    let x = Math.sin(s * 12.9898) * 43758.5453;
    return x - Math.floor(x);
  };
  const branches = 5;
  for (let i = 0; i < branches; i++) {
    const a = (i / branches) * Math.PI * 2;
    const len = height * (0.32 + rnd(seed + i) * 0.18);
    const br = new THREE.Mesh(cyl(0.05, 0.12, len, 6), barkMat);
    br.position.set(Math.cos(a) * 0.2, height * 0.55 + len * 0.42, Math.sin(a) * 0.2);
    br.rotation.z = Math.cos(a) * 0.5;
    br.rotation.x = -Math.sin(a) * 0.5;
    add(g, br);
  }
  const leafMat = M.leaf();
  const clumps = 9;
  for (let i = 0; i < clumps; i++) {
    const a = rnd(seed * 7 + i) * Math.PI * 2;
    const r = 0.4 + rnd(seed * 3 + i) * 1.5;
    const card = new THREE.Mesh(plane(2.2, 2.2), leafMat);
    card.position.set(Math.cos(a) * r, height * (0.62 + rnd(seed + i * 2) * 0.34), Math.sin(a) * r);
    card.rotation.set(rnd(i) * 0.5, a, rnd(i * 3) * 0.4);
    card.castShadow = true;
    g.add(card);
    // cross card for volume
    const card2 = card.clone();
    card2.rotation.y += Math.PI / 2;
    g.add(card2);
  }
  return g;
}

/** Mediterranean shrub / bougainvillea bush. */
export function buildBush(seed = 1, col = 0x2f6b3a) {
  const g = new THREE.Group();
  const m = new THREE.MeshStandardMaterial({ color: col, roughness: 0.95 });
  for (let i = 0; i < 6; i++) {
    const s = 0.35 + Math.random() * 0.35;
    const b = new THREE.Mesh(new THREE.IcosahedronGeometry(s, 1), m);
    b.position.set((Math.random() - 0.5) * 0.9, s * 0.8 + Math.random() * 0.2, (Math.random() - 0.5) * 0.9);
    b.scale.y = 0.85;
    add(g, b);
  }
  return g;
}

/* ============================================================== STREET PROPS */

export function buildStreetLamp(color = 0xfff0c8) {
  const g = new THREE.Group();
  const poleMat = new THREE.MeshStandardMaterial({ color: 0x2b3238, metalness: 0.7, roughness: 0.45 });
  const pole = new THREE.Mesh(cyl(0.055, 0.085, 5.4, 8), poleMat);
  pole.position.y = 2.7;
  add(g, pole);
  const arm = new THREE.Mesh(cyl(0.04, 0.04, 1.5, 6), poleMat);
  arm.rotation.z = Math.PI / 2.2;
  arm.position.set(0.55, 5.3, 0);
  add(g, arm);
  const head = new THREE.Mesh(new THREE.SphereGeometry(0.22, 10, 8, 0, 6.28, 0, Math.PI / 1.6), new THREE.MeshStandardMaterial({ color, emissive: color, emissiveIntensity: 2.6 }));
  head.rotation.x = Math.PI;
  head.position.set(1.15, 5.2, 0);
  add(g, head, { cast: false });
  const base = new THREE.Mesh(cyl(0.16, 0.22, 0.4, 8), poleMat);
  base.position.y = 0.2;
  add(g, base);
  return g;
}

export function buildTrafficLight() {
  const g = new THREE.Group();
  const mat = new THREE.MeshStandardMaterial({ color: 0x23272b, metalness: 0.5, roughness: 0.5 });
  const pole = new THREE.Mesh(cyl(0.06, 0.08, 4.2, 8), mat);
  pole.position.y = 2.1;
  add(g, pole);
  const head = new THREE.Mesh(box(0.28, 0.8, 0.24), mat);
  head.position.set(0, 4.0, 0.1);
  add(g, head);
  const cols = [0xff2b2b, 0xffc23c, 0x38e06a];
  cols.forEach((c, i) => {
    const l = new THREE.Mesh(new THREE.CircleGeometry(0.09, 10), new THREE.MeshStandardMaterial({ color: c, emissive: c, emissiveIntensity: i === 2 ? 3 : 0.2 }));
    l.position.set(0, 4.26 - i * 0.24, 0.23);
    add(g, l, { cast: false });
  });
  return g;
}

export function buildBench() {
  const g = new THREE.Group();
  const wood = M.wood(0x6b4a2a);
  const iron = new THREE.MeshStandardMaterial({ color: 0x1e2226, metalness: 0.6, roughness: 0.5 });
  for (let i = 0; i < 3; i++) {
    const slat = new THREE.Mesh(box(1.8, 0.05, 0.14), wood);
    slat.position.set(0, 0.45, -0.12 + i * 0.15);
    add(g, slat);
  }
  for (let i = 0; i < 3; i++) {
    const slat = new THREE.Mesh(box(1.8, 0.12, 0.04), wood);
    slat.position.set(0, 0.6 + i * 0.14, -0.24);
    add(g, slat);
  }
  [-0.75, 0.75].forEach((x) => {
    const leg = new THREE.Mesh(box(0.06, 0.45, 0.4), iron);
    leg.position.set(x, 0.22, 0);
    add(g, leg);
    const back = new THREE.Mesh(box(0.06, 0.5, 0.06), iron);
    back.position.set(x, 0.65, -0.26);
    add(g, back);
  });
  return g;
}

export function buildCafeTable(variant = 0) {
  const g = new THREE.Group();
  const top = new THREE.Mesh(cyl(0.42, 0.42, 0.05, 14), variant % 2 ? M.wood(0x2f6b3f) : M.wood(0x7a5a34));
  top.position.y = 0.74;
  add(g, top);
  const stem = new THREE.Mesh(cyl(0.045, 0.06, 0.72, 8), M.darkMetal());
  stem.position.y = 0.37;
  add(g, stem);
  const foot = new THREE.Mesh(cyl(0.26, 0.28, 0.04, 12), M.darkMetal());
  foot.position.y = 0.02;
  add(g, foot);
  // small tea glass + ashtray
  const glass = new THREE.Mesh(cyl(0.028, 0.022, 0.075, 8), new THREE.MeshPhysicalMaterial({ color: 0xffe9b0, transparent: true, opacity: 0.72, roughness: 0.1 }));
  glass.position.set(0.13, 0.795, 0.1);
  add(g, glass, { cast: false });
  const tea = new THREE.Mesh(cyl(0.024, 0.02, 0.03, 8), new THREE.MeshStandardMaterial({ color: 0x8a4a12, roughness: 0.4 }));
  tea.position.set(0.13, 0.79, 0.1);
  add(g, tea, { cast: false });
  const ashtray = new THREE.Mesh(cyl(0.07, 0.075, 0.02, 12), M.steel());
  ashtray.position.set(-0.12, 0.765, -0.06);
  add(g, ashtray, { cast: false });
  return g;
}

export function buildCafeChair(rot = 0) {
  const g = new THREE.Group();
  const frame = new THREE.MeshStandardMaterial({ color: 0x2a4f38, metalness: 0.4, roughness: 0.6 });
  const seat = new THREE.Mesh(cyl(0.22, 0.22, 0.04, 12), frame);
  seat.position.y = 0.45;
  add(g, seat);
  const backrest = new THREE.Mesh(box(0.4, 0.42, 0.03), frame);
  backrest.position.set(0, 0.7, -0.2);
  add(g, backrest);
  for (let i = 0; i < 4; i++) {
    const a = (i / 4) * Math.PI * 2 + 0.78;
    const leg = new THREE.Mesh(cyl(0.016, 0.016, 0.45, 6), frame);
    leg.position.set(Math.cos(a) * 0.16, 0.22, Math.sin(a) * 0.16);
    leg.rotation.z = Math.cos(a) * 0.09;
    leg.rotation.x = -Math.sin(a) * 0.09;
    add(g, leg, { cast: false });
  }
  g.rotation.y = rot;
  return g;
}

export function buildParasol(color = 0xf0e6cf) {
  const g = new THREE.Group();
  const pole = new THREE.Mesh(cyl(0.03, 0.03, 2.4, 6), M.steel());
  pole.position.y = 1.2;
  add(g, pole);
  const canopy = new THREE.Mesh(new THREE.ConeGeometry(1.5, 0.55, 12, 1, true), new THREE.MeshStandardMaterial({ color, roughness: 0.85, side: THREE.DoubleSide }));
  canopy.position.y = 2.35;
  add(g, canopy);
  const base = new THREE.Mesh(cyl(0.22, 0.26, 0.16, 10), M.concrete());
  base.position.y = 0.08;
  add(g, base);
  return g;
}

/** Market stall with striped awning + produce crates. */
export function buildMarketStall(colA = 0xc0392b, colB = 0xf5ead4) {
  const g = new THREE.Group();
  const frame = M.wood(0x4a3623);
  // posts
  [[-1, -1], [1, -1], [-1, 1], [1, 1]].forEach(([x, z]) => {
    const p = new THREE.Mesh(cyl(0.04, 0.04, 2.1, 6), frame);
    p.position.set(x * 0.95, 1.05, z * 0.65);
    add(g, p);
  });
  // counter
  const top = new THREE.Mesh(box(2.0, 0.08, 1.25), frame);
  top.position.y = 0.82;
  add(g, top);
  const front = new THREE.Mesh(box(2.0, 0.66, 0.06), new THREE.MeshStandardMaterial({ color: 0x5c4630, roughness: 0.9 }));
  front.position.set(0, 0.46, 0.62);
  add(g, front);
  // awning
  const c = document.createElement('canvas');
  c.width = 64;
  c.height = 64;
  const cx = c.getContext('2d');
  cx.fillStyle = colA;
  cx.fillRect(0, 0, 64, 64);
  cx.fillStyle = colB;
  for (let i = 0; i < 4; i++) cx.fillRect(i * 16, 0, 8, 64);
  const tex = new THREE.CanvasTexture(c);
  tex.colorSpace = THREE.SRGBColorSpace;
  tex.wrapS = tex.wrapT = THREE.RepeatWrapping;
  tex.repeat.set(3, 1);
  const awn = new THREE.Mesh(box(2.3, 0.05, 1.6), new THREE.MeshStandardMaterial({ map: tex, roughness: 0.85, side: THREE.DoubleSide }));
  awn.position.set(0, 2.08, -0.05);
  awn.rotation.x = -0.16;
  add(g, awn);
  // crates + fruit
  const fruitCols = [0xe86a1c, 0xd4c12a, 0xc0392b, 0x4caf50, 0x8e44ad];
  for (let i = 0; i < 4; i++) {
    const crate = new THREE.Mesh(box(0.42, 0.22, 0.32), new THREE.MeshStandardMaterial({ color: 0x8a6a44, roughness: 0.95 }));
    crate.position.set(-0.72 + i * 0.48, 0.94, 0.2);
    add(g, crate);
    const fm = new THREE.MeshStandardMaterial({ color: fruitCols[i % fruitCols.length], roughness: 0.55 });
    for (let k = 0; k < 6; k++) {
      const f = new THREE.Mesh(sphere(0.06, 8, 6), fm);
      f.position.set(-0.72 + i * 0.48 + (Math.random() - 0.5) * 0.26, 1.06 + Math.random() * 0.04, 0.2 + (Math.random() - 0.5) * 0.2);
      add(g, f, { cast: false });
    }
  }
  // hanging brass pots
  for (let i = 0; i < 3; i++) {
    const pot = new THREE.Mesh(new THREE.SphereGeometry(0.12, 10, 8), M.copper());
    pot.position.set(-0.6 + i * 0.6, 1.7, -0.5);
    pot.scale.y = 1.2;
    add(g, pot, { cast: false });
  }
  return g;
}

/** Air-conditioner box: everywhere on Algiers facades. */
export function buildAC() {
  const g = new THREE.Group();
  const body = new THREE.Mesh(box(0.85, 0.55, 0.32), new THREE.MeshStandardMaterial({ color: 0xe4e2da, roughness: 0.7 }));
  g.add(body);
  const vent = new THREE.Mesh(box(0.72, 0.34, 0.02), new THREE.MeshStandardMaterial({ color: 0x5a5f62, roughness: 0.6 }));
  vent.position.z = 0.17;
  g.add(vent);
  const fan = new THREE.Mesh(cyl(0.16, 0.16, 0.02, 12), new THREE.MeshStandardMaterial({ color: 0x33383a, metalness: 0.6, roughness: 0.4 }));
  fan.rotation.x = Math.PI / 2;
  fan.position.set(0.2, 0, 0.18);
  g.add(fan);
  const bracket = new THREE.Mesh(box(0.9, 0.05, 0.3), M.darkMetal());
  bracket.position.y = -0.32;
  g.add(bracket);
  return g;
}

/** Satellite dish — the true flag of every Algiers rooftop. */
export function buildDish() {
  const g = new THREE.Group();
  const dish = new THREE.Mesh(new THREE.SphereGeometry(0.42, 12, 8, 0, 6.28, 0, 1.1), new THREE.MeshStandardMaterial({ color: 0xdcdad2, roughness: 0.6, side: THREE.DoubleSide }));
  dish.rotation.x = -1.1;
  dish.position.y = 0.5;
  g.add(dish);
  const arm = new THREE.Mesh(cyl(0.02, 0.02, 0.5, 6), M.steel());
  arm.rotation.z = Math.PI / 2;
  arm.position.set(0.18, 0.62, 0.1);
  g.add(arm);
  const mount = new THREE.Mesh(cyl(0.03, 0.04, 0.5, 6), M.darkMetal());
  mount.position.y = 0.25;
  g.add(mount);
  return g;
}

/** Water tank on stilts (rooftops) — reads instantly as North Africa. */
export function buildWaterTank() {
  const g = new THREE.Group();
  const tank = new THREE.Mesh(cyl(0.6, 0.6, 1.1, 12), new THREE.MeshStandardMaterial({ color: 0x1e2a30, roughness: 0.6 }));
  tank.position.y = 1.7;
  g.add(tank);
  const lid = new THREE.Mesh(cyl(0.62, 0.62, 0.06, 12), M.darkMetal());
  lid.position.y = 2.28;
  g.add(lid);
  for (let i = 0; i < 3; i++) {
    const a = (i / 3) * Math.PI * 2;
    const leg = new THREE.Mesh(cyl(0.04, 0.04, 1.2, 6), M.darkMetal());
    leg.position.set(Math.cos(a) * 0.4, 0.6, Math.sin(a) * 0.4);
    g.add(leg);
  }
  g.traverse((o) => {
    if (o.isMesh) {
      o.castShadow = true;
      o.receiveShadow = true;
    }
  });
  return g;
}

export function buildTrashBin() {
  const g = new THREE.Group();
  const bin = new THREE.Mesh(cyl(0.28, 0.24, 0.75, 10), new THREE.MeshStandardMaterial({ color: 0x24603f, metalness: 0.35, roughness: 0.7 }));
  bin.position.y = 0.38;
  add(g, bin);
  const lid = new THREE.Mesh(cyl(0.3, 0.3, 0.06, 10), M.darkMetal());
  lid.position.y = 0.78;
  add(g, lid);
  return g;
}

/** The classic Algiers blue-and-white street name plate. */
export function streetPlate(nameAr, nameFr) {
  const c = document.createElement('canvas');
  c.width = 512;
  c.height = 128;
  const x = c.getContext('2d');
  x.fillStyle = '#0d3b66';
  x.fillRect(0, 0, 512, 128);
  x.strokeStyle = '#f2f2ee';
  x.lineWidth = 6;
  x.strokeRect(8, 8, 496, 112);
  x.fillStyle = '#f7f7f2';
  x.textAlign = 'center';
  x.direction = 'rtl';
  x.font = '700 40px "PlexArabic", sans-serif';
  x.fillText(nameAr, 256, 58, 460);
  x.font = '400 22px "Anton", sans-serif';
  x.direction = 'ltr';
  x.fillText(nameFr, 256, 96, 460);
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  const m = new THREE.Mesh(
    plane(1.5, 0.38),
    new THREE.MeshStandardMaterial({ map: t, roughness: 0.5, emissive: 0xffffff, emissiveMap: t, emissiveIntensity: 0.12, side: THREE.DoubleSide })
  );
  m.castShadow = false;
  return m;
}

/* ====================================================== vehicle draw-call squash */

/**
 * Collapses every static mesh of a vehicle into one mesh per material.
 * Wheels (and their groups) are preserved so they can still spin and steer.
 * A taxi goes from ~30 meshes to ~6.
 */
export function squashVehicle(group) {
  const keep = new Set(group.userData.wheels || []);
  const byMat = new Map();
  const victims = [];
  const mat4 = new THREE.Matrix4();
  const walk = (obj, parentMatrix) => {
    obj.children.slice().forEach((child) => {
      if (keep.has(child)) return;
      const m = new THREE.Matrix4().multiplyMatrices(parentMatrix, new THREE.Matrix4().compose(
        child.position, child.quaternion, child.scale));
      if (child.isMesh && !child.isInstancedMesh) {
        const key = child.material.uuid;
        if (!byMat.has(key)) byMat.set(key, { material: child.material, parts: [] });
        byMat.get(key).parts.push({ geometry: child.geometry, matrix: m });
        victims.push(child);
      } else if (child.children.length) {
        walk(child, m);
      }
    });
  };
  walk(group, new THREE.Matrix4());
  for (const v of victims) v.parent && v.parent.remove(v);
  for (const [, b] of byMat) {
    const merged = mergeParts(b.parts);
    const mesh = new THREE.Mesh(merged, b.material);
    mesh.castShadow = true;
    mesh.receiveShadow = true;
    group.add(mesh);
  }
  return group;
}

/* ================================================================ CASBAH CROWD */

const PED_MATS = new Map();
function sharedPedMat(kind, color, roughness) {
  const key = `${kind}:${color}`;
  if (!PED_MATS.has(key)) {
    PED_MATS.set(key, new THREE.MeshStandardMaterial({ color, roughness }));
  }
  return PED_MATS.get(key);
}

/** Low-poly pedestrian used for the crowd, with swappable outfit colours. */
export function buildPedestrian(seed = 1) {
  const g = new THREE.Group();
  const palette = [0x2f4f6b, 0x6b2f2f, 0x3f5c3a, 0x4a4a52, 0x7a5c3a, 0x2b2b33, 0x8a8f96, 0xb0b6bd];
  const skinCols = [0x8a5a38, 0xa06a44, 0xb57a52, 0x6f4528];
  const pick = (arr, s) => arr[Math.floor((((Math.sin(seed * 7.3 + s) * 43758.5453) % 1) + 1) % 1 * arr.length)];
  const shirt = sharedPedMat('shirt', pick(palette, 1), 0.9);
  const pants = sharedPedMat('pants', pick(palette, 2), 0.92);
  const skin = sharedPedMat('skin', pick(skinCols, 3), 0.75);
  const hairM = sharedPedMat('hair', 0x18130f, 0.9);

  const torso = new THREE.Mesh(new THREE.CapsuleGeometry(0.16, 0.3, 4, 10), shirt);
  torso.position.y = 1.16;
  torso.scale.set(1.1, 1, 0.75);
  add(g, torso);
  const head = new THREE.Mesh(new THREE.SphereGeometry(0.115, 12, 10), skin);
  head.position.y = 1.52;
  add(g, head);
  const hairMesh = new THREE.Mesh(new THREE.SphereGeometry(0.12, 12, 10, 0, 6.28, 0, Math.PI * 0.55), hairM);
  hairMesh.position.y = 1.55;
  add(g, hairMesh, { cast: false });
  const legs = [];
  const arms = [];
  [-1, 1].forEach((s) => {
    const leg = new THREE.Object3D();
    leg.position.set(0.08 * s, 0.92, 0);
    g.add(leg);
    const thigh = new THREE.Mesh(new THREE.CapsuleGeometry(0.062, 0.34, 3, 8), pants);
    thigh.position.y = -0.2;
    add(leg, thigh);
    const knee = new THREE.Object3D();
    knee.position.y = -0.4;
    leg.add(knee);
    const shin = new THREE.Mesh(new THREE.CapsuleGeometry(0.052, 0.32, 3, 8), pants);
    shin.position.y = -0.18;
    add(knee, shin);
    const shoe = new THREE.Mesh(box(0.09, 0.06, 0.2), new THREE.MeshStandardMaterial({ color: 0x1a1a1e, roughness: 0.8 }));
    shoe.position.set(0, -0.38, 0.04);
    add(knee, shoe, { cast: false });
    legs.push({ hip: leg, knee });

    const arm = new THREE.Object3D();
    arm.position.set(0.2 * s, 1.36, 0);
    g.add(arm);
    const upper = new THREE.Mesh(new THREE.CapsuleGeometry(0.045, 0.24, 3, 8), shirt);
    upper.position.y = -0.14;
    add(arm, upper);
    const elbow = new THREE.Object3D();
    elbow.position.y = -0.28;
    arm.add(elbow);
    const fore = new THREE.Mesh(new THREE.CapsuleGeometry(0.04, 0.22, 3, 8), skin);
    fore.position.y = -0.12;
    add(elbow, fore);
    arms.push({ shoulder: arm, elbow });
  });
  g.traverse((o) => {
    if (o.isMesh) {
      o.castShadow = true;
      o.receiveShadow = true;
    }
  });
  g.userData.parts = { legs, arms, torso, head };
  return g;
}

/** Seagull silhouette for the sky over the bay. */
export function buildGull() {
  const g = new THREE.Group();
  const m = new THREE.MeshStandardMaterial({ color: 0xf4f4f2, roughness: 0.8, side: THREE.DoubleSide });
  const body = new THREE.Mesh(new THREE.CapsuleGeometry(0.1, 0.28, 3, 6), m);
  body.rotation.z = Math.PI / 2;
  g.add(body);
  const wingL = new THREE.Mesh(plane(0.7, 0.18), m);
  wingL.position.set(0, 0.02, 0.25);
  wingL.rotation.x = Math.PI / 2;
  g.add(wingL);
  const wingR = wingL.clone();
  wingR.position.z = -0.25;
  g.add(wingR);
  g.userData.wings = [wingL, wingR];
  g.scale.setScalar(1);
  return g;
}
