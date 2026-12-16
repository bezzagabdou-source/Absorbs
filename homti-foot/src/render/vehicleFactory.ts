import * as THREE from 'three';
import type { VehicleModelSpec } from '../core/types.ts';
import { createPlateTexture, createRadialGlowTexture } from './textureAtlas.ts';

export interface VehicleMeshHandle {
  group: THREE.Group;
  wheels: THREE.Mesh[];
  motionStreak?: THREE.Mesh;
  dispose: () => void;
}

/**
 * Kitbashed stylized PBR Algerian vehicle factory:
 * Dacia Sandero Stepway, Peugeot 206 hatchback, white Renault Master van,
 * moving dark Fiat 500 with headlights & motion blur streaks, Renault 4,
 * Peugeot 403 classic, Renault Symbol, utility pickup, and street moped.
 */
export function buildVehicleMesh(spec: VehicleModelSpec, seed = 16, moving = false): VehicleMeshHandle {
  const group = new THREE.Group();
  const wheels: THREE.Mesh[] = [];
  const disposables: Array<{ dispose: () => void }> = [];

  const paintMat = new THREE.MeshStandardMaterial({
    color: spec.color,
    roughness: 0.34,
    metalness: 0.45,
  });
  const trimMat = new THREE.MeshStandardMaterial({ color: 0x1e2126, roughness: 0.85, metalness: 0.1 });
  const glassMat = new THREE.MeshStandardMaterial({
    color: 0x1a2638,
    roughness: 0.12,
    metalness: 0.72,
    emissive: 0x101c2d,
    emissiveIntensity: 0.25,
  });
  const tireMat = new THREE.MeshStandardMaterial({ color: 0x18181b, roughness: 0.92 });
  const rimMat = new THREE.MeshStandardMaterial({ color: 0xc8ccd2, roughness: 0.32, metalness: 0.75 });
  const headlightMat = new THREE.MeshBasicMaterial({ color: moving ? 0xfff5d6 : 0xe9e4d5 });
  const taillightMat = new THREE.MeshBasicMaterial({ color: moving ? 0xff2f20 : 0x7d1d18 });

  disposables.push(paintMat, trimMat, glassMat, tireMat, rimMat, headlightMat, taillightMat);

  if (spec.kind === 'moped') {
    const bodyGeo = new THREE.BoxGeometry(0.45, 0.55, 1.4);
    const body = new THREE.Mesh(bodyGeo, paintMat);
    body.position.set(0, 0.52, 0);
    group.add(body);
    const seatGeo = new THREE.BoxGeometry(0.38, 0.14, 0.65);
    const seat = new THREE.Mesh(seatGeo, trimMat);
    seat.position.set(0, 0.84, -0.1);
    group.add(seat);
    const colGeo = new THREE.CylinderGeometry(0.04, 0.05, 0.65, 6);
    const col = new THREE.Mesh(colGeo, trimMat);
    col.position.set(0, 0.82, 0.55);
    col.rotation.x = -0.22;
    group.add(col);
    const wGeo = new THREE.CylinderGeometry(0.24, 0.24, 0.12, 10);
    wGeo.rotateZ(Math.PI / 2);
    for (const wz of [-0.58, 0.58]) {
      const w = new THREE.Mesh(wGeo, tireMat);
      w.position.set(0, 0.24, wz);
      group.add(w);
      wheels.push(w);
    }
    disposables.push(bodyGeo, seatGeo, colGeo, wGeo);
    return {
      group,
      wheels,
      dispose: () => disposables.forEach((d) => d.dispose()),
    };
  }

  const L = spec.length;
  const W = spec.width;
  const H = spec.height;
  const wheelR = spec.kind === 'van' || spec.kind === 'pickup' ? 0.36 : 0.31;
  const clearance = wheelR * 0.85;

  // Lower body chassis
  const lowerH = spec.kind === 'van' ? H * 0.82 : H * 0.44;
  const lowerGeo = new THREE.BoxGeometry(W, lowerH, L);
  const lower = new THREE.Mesh(lowerGeo, paintMat);
  lower.position.set(0, clearance + lowerH * 0.5, 0);
  lower.castShadow = true;
  lower.receiveShadow = true;
  group.add(lower);
  disposables.push(lowerGeo);

  // Dacia Sandero Stepway dark plastic cladding & roof rails
  if (spec.kind === 'stepway') {
    const cladGeo = new THREE.BoxGeometry(W + 0.05, 0.18, L + 0.04);
    const clad = new THREE.Mesh(cladGeo, trimMat);
    clad.position.set(0, clearance + 0.12, 0);
    group.add(clad);
    const railGeo = new THREE.BoxGeometry(0.06, 0.07, L * 0.48);
    for (const sx of [-W * 0.36, W * 0.36]) {
      const rail = new THREE.Mesh(railGeo, rimMat);
      rail.position.set(sx, clearance + H * 0.90, -0.15);
      group.add(rail);
    }
    disposables.push(cladGeo, railGeo);
  }

  // Cabin upper greenhouse
  if (spec.kind !== 'van') {
    const cabL =
      spec.kind === 'fiat500'
        ? L * 0.62
        : spec.kind === 'pickup'
        ? L * 0.36
        : spec.kind === 'r4'
        ? L * 0.68
        : spec.kind === 'hatchback' || spec.kind === 'stepway'
        ? L * 0.58
        : L * 0.50;
    const cabH = H * 0.43;
    const cabZ = spec.kind === 'pickup' ? L * 0.14 : -L * 0.07;

    const cabGeo = new THREE.BoxGeometry(W * 0.88, cabH, cabL);
    const cab = new THREE.Mesh(cabGeo, paintMat);
    cab.position.set(0, clearance + lowerH + cabH * 0.46, cabZ);
    cab.castShadow = true;
    group.add(cab);

    const glassGeo = new THREE.BoxGeometry(W * 0.91, cabH * 0.72, cabL * 0.88);
    const glass = new THREE.Mesh(glassGeo, glassMat);
    glass.position.set(0, clearance + lowerH + cabH * 0.48, cabZ);
    group.add(glass);

    disposables.push(cabGeo, glassGeo);

    // Pickup bed rear sides
    if (spec.kind === 'pickup') {
      const bedMat = new THREE.MeshStandardMaterial({ color: 0x3b424c, roughness: 0.78 });
      const bedGeo = new THREE.BoxGeometry(W * 0.94, 0.42, L * 0.44);
      const bed = new THREE.Mesh(bedGeo, bedMat);
      bed.position.set(0, clearance + lowerH + 0.16, -L * 0.27);
      group.add(bed);
      disposables.push(bedMat, bedGeo);
    }
  } else {
    // Renault Master van front windshield band & side dark stripe
    const wsGeo = new THREE.BoxGeometry(W * 0.92, H * 0.28, L * 0.18);
    const ws = new THREE.Mesh(wsGeo, glassMat);
    ws.position.set(0, clearance + lowerH * 0.74, L * 0.39);
    group.add(ws);
    const trimBandGeo = new THREE.BoxGeometry(W + 0.04, 0.14, L * 0.98);
    const band = new THREE.Mesh(trimBandGeo, trimMat);
    band.position.set(0, clearance + 0.32, 0);
    group.add(band);
    disposables.push(wsGeo, trimBandGeo);
  }

  // Bumpers
  const bumpGeo = new THREE.BoxGeometry(W * 0.98, 0.20, 0.14);
  const fBump = new THREE.Mesh(bumpGeo, trimMat);
  fBump.position.set(0, clearance + 0.12, L * 0.5 + 0.02);
  const rBump = new THREE.Mesh(bumpGeo, trimMat);
  rBump.position.set(0, clearance + 0.12, -L * 0.5 - 0.02);
  group.add(fBump, rBump);
  disposables.push(bumpGeo);

  // Wheels (4)
  const tireGeo = new THREE.CylinderGeometry(wheelR, wheelR, 0.24, 10);
  tireGeo.rotateZ(Math.PI / 2);
  const hubGeo = new THREE.CylinderGeometry(wheelR * 0.58, wheelR * 0.58, 0.26, 8);
  hubGeo.rotateZ(Math.PI / 2);
  const wx = W * 0.48;
  const wzs = [L * 0.31, -L * 0.31];
  for (const sx of [-wx, wx]) {
    for (const wz of wzs) {
      const tire = new THREE.Mesh(tireGeo, tireMat);
      tire.position.set(sx, wheelR, wz);
      const hub = new THREE.Mesh(hubGeo, rimMat);
      tire.add(hub);
      group.add(tire);
      wheels.push(tire);
    }
  }
  disposables.push(tireGeo, hubGeo);

  // Headlights & taillights
  const lampGeo = new THREE.BoxGeometry(0.32, 0.15, 0.06);
  for (const sx of [-W * 0.34, W * 0.34]) {
    const hl = new THREE.Mesh(lampGeo, headlightMat);
    hl.position.set(sx, clearance + lowerH * 0.55, L * 0.5 + 0.01);
    const tl = new THREE.Mesh(lampGeo, taillightMat);
    tl.position.set(sx, clearance + lowerH * 0.55, -L * 0.5 - 0.01);
    group.add(hl, tl);
  }
  disposables.push(lampGeo);

  // Generated Algerian Wilaya License Plates (white front, yellow rear)
  const frontPlateTex = createPlateTexture(spec.wilayaCode, false, seed * 31 + 7);
  const rearPlateTex = createPlateTexture(spec.wilayaCode, spec.plateRearYellow ?? true, seed * 31 + 7);
  const fpMat = new THREE.MeshBasicMaterial({ map: frontPlateTex });
  const rpMat = new THREE.MeshBasicMaterial({ map: rearPlateTex });
  const plateGeo = new THREE.PlaneGeometry(0.56, 0.14);
  const fp = new THREE.Mesh(plateGeo, fpMat);
  fp.position.set(0, clearance + 0.16, L * 0.5 + 0.10);
  const rp = new THREE.Mesh(plateGeo, rpMat);
  rp.position.set(0, clearance + 0.16, -L * 0.5 - 0.10);
  rp.rotation.y = Math.PI;
  group.add(fp, rp);
  disposables.push(frontPlateTex, rearPlateTex, fpMat, rpMat, plateGeo);

  // Headlight glow cones & motion-blur speed streak on moving hero Fiat 500
  let motionStreak: THREE.Mesh | undefined;
  if (moving) {
    const glowTex = createRadialGlowTexture('rgba(255,235,175,0.9)', 'rgba(255,210,120,0.0)');
    const glowMat = new THREE.MeshBasicMaterial({
      map: glowTex,
      transparent: true,
      opacity: 0.72,
      blending: THREE.AdditiveBlending,
      depthWrite: false,
      side: THREE.DoubleSide,
    });
    const coneGeo = new THREE.PlaneGeometry(2.4, 4.6);
    const beam = new THREE.Mesh(coneGeo, glowMat);
    beam.rotation.x = -Math.PI * 0.5;
    beam.position.set(0, 0.08, L * 0.5 + 2.3);
    group.add(beam);

    // Subtle directional motion-blur streaks trailing behind moving Fiat 500
    const streakGeo = new THREE.PlaneGeometry(W * 0.9, 2.2);
    const streakMat = new THREE.MeshBasicMaterial({
      color: 0xffd088,
      transparent: true,
      opacity: 0.18,
      blending: THREE.AdditiveBlending,
      depthWrite: false,
      side: THREE.DoubleSide,
    });
    motionStreak = new THREE.Mesh(streakGeo, streakMat);
    motionStreak.rotation.x = -Math.PI * 0.5;
    motionStreak.position.set(0, 0.55, -L * 0.5 - 0.85);
    group.add(motionStreak);
    disposables.push(glowTex, glowMat, coneGeo, streakGeo, streakMat);
  }

  return {
    group,
    wheels,
    motionStreak,
    dispose: () => disposables.forEach((d) => d.dispose()),
  };
}
