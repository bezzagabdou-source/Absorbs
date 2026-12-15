import * as THREE from 'three';
import { RARITY_LIST } from '../core/Constants.js';
import { ATTACHMENTS } from '../data/WeaponsData.js';

/**
 * Procedural 3D weapon builders for ALL 26+ distinct weapons (receiver, barrel, stock,
 * magazine, rail, iron sights, grip) PLUS visual attachment meshes (optics, suppressor,
 * compensator, flash hider, grips, extended/drum mags, long/short barrels, stocks, lasers),
 * rarity glow accent, and first-person arms viewmodel.
 */
const _box = new THREE.BoxGeometry(1, 1, 1);
const _cyl = new THREE.CylinderGeometry(0.5, 0.5, 1, 10);
_cyl.rotateX(Math.PI / 2);

function part(parent, mat, x, y, z, sx, sy, sz, isCyl = false) {
  const m = new THREE.Mesh(isCyl ? _cyl : _box, mat);
  m.position.set(x, y, z);
  m.scale.set(sx, sy, sz);
  m.castShadow = true;
  parent.add(m);
  return m;
}

export function buildWeaponMesh(weaponDef, attachments = {}, rarity = 0, includeHands = false) {
  const group = new THREE.Group();
  const bodyMat = new THREE.MeshStandardMaterial({ color: weaponDef.color ?? 0x26292e, metalness: 0.78, roughness: 0.34 });
  const accentMat = new THREE.MeshStandardMaterial({
    color: weaponDef.accent ?? 0x4b5158,
    metalness: weaponDef.hasWood ? 0.05 : 0.6,
    roughness: weaponDef.hasWood ? 0.72 : 0.42,
  });
  const rareInfo = RARITY_LIST[Math.min(4, Math.max(0, rarity))];
  const railMat = new THREE.MeshStandardMaterial({ color: 0x16181c, metalness: 0.85, roughness: 0.28 });

  const shape = weaponDef.shape || 'm4';
  const barrelLen = weaponDef.barrelLen ?? 0.48;
  const bodyLen = weaponDef.bodyLen ?? 0.38;

  if (shape === 'knife') {
    part(group, accentMat, 0, -0.01, 0.04, 0.025, 0.032, 0.13);
    part(group, railMat, 0, 0, -0.03, 0.055, 0.042, 0.012);
    const blade = new THREE.Mesh(new THREE.BoxGeometry(0.008, 0.032, 0.19), new THREE.MeshStandardMaterial({ color: 0xc2cbd4, metalness: 0.95, roughness: 0.16 }));
    blade.position.set(0, 0.004, -0.13);
    group.add(blade);
    return attachArmsAndRarity(group, rareInfo, includeHands, rarity);
  }

  if (shape === 'rpg') {
    part(group, bodyMat, 0, 0, 0, 0.068, 0.068, 0.95, true);
    part(group, accentMat, 0, 0, 0.12, 0.088, 0.088, 0.24, true); // Heat shield wood
    const warhead = new THREE.Mesh(new THREE.ConeGeometry(0.068, 0.24, 10), new THREE.MeshStandardMaterial({ color: 0x455939, roughness: 0.6 }));
    warhead.rotation.x = -Math.PI / 2;
    warhead.position.set(0, 0, -0.58);
    group.add(warhead);
    part(group, railMat, 0, -0.065, -0.12, 0.03, 0.11, 0.05);
    return attachArmsAndRarity(group, rareInfo, includeHands, rarity);
  }

  if (shape === 'pistol' || shape === 'revolver' || shape === 'deagle') {
    const h = shape === 'deagle' ? 0.056 : 0.042;
    part(group, bodyMat, 0, 0.022, -0.04, 0.034, h, bodyLen);
    part(group, accentMat, 0, -0.055, 0.04, 0.032, 0.11, 0.052);
    if (shape === 'revolver') {
      part(group, railMat, 0, 0.015, -0.01, 0.052, 0.052, 0.06, true);
      part(group, bodyMat, 0, 0.03, -0.16, 0.022, 0.022, barrelLen, true);
    } else {
      part(group, railMat, 0, 0.022, -0.08 - barrelLen * 0.45, 0.02, 0.02, barrelLen * 0.65, true);
    }
    group.userData.muzzleOffset = new THREE.Vector3(0, 0.025, -0.09 - barrelLen * 0.8);
    applyAttachments(group, weaponDef, attachments, bodyMat, railMat, 0, 0.05, -0.04, -0.09 - barrelLen * 0.8);
    return attachArmsAndRarity(group, rareInfo, includeHands, rarity);
  }

  // Standard long guns (AR / SMG / LMG / DMR / Sniper / Shotgun)
  const recH = shape === 'vector' || shape === 'p90' ? 0.082 : 0.068;
  const recW = shape === 'lmg' || shape === 'amr' ? 0.068 : 0.052;
  part(group, bodyMat, 0, 0, 0, recW, recH, bodyLen);
  // Top picatinny rail
  part(group, railMat, 0, recH * 0.5 + 0.008, 0, 0.03, 0.015, bodyLen * 0.86);
  // Pistol grip
  const grip = part(group, accentMat, 0, -0.075, bodyLen * 0.25, 0.03, 0.11, 0.044);
  grip.rotation.x = 0.28;

  // Handguard / forend
  const fgZ = -bodyLen * 0.5 - 0.1;
  part(group, shape === 'ak' || shape === 'shotgun' || shape === 'shotgun_db' ? accentMat : bodyMat, 0, -0.005, fgZ, recW * 0.86, recH * 0.72, 0.24);

  // Barrel(s)
  let actualBarrelLen = barrelLen;
  if (attachments.barrel === 'barrel_long') actualBarrelLen *= 1.24;
  if (attachments.barrel === 'barrel_short') actualBarrelLen *= 0.76;
  const barrelZ = -bodyLen * 0.5 - actualBarrelLen * 0.5;
  if (shape === 'shotgun_db') {
    part(group, railMat, -0.016, 0.012, barrelZ, 0.025, 0.025, actualBarrelLen, true);
    part(group, railMat, 0.016, 0.012, barrelZ, 0.025, 0.025, actualBarrelLen, true);
  } else {
    const bThick = shape === 'amr' ? 0.038 : shape === 'sniper' ? 0.024 : 0.02;
    part(group, railMat, 0, 0.012, barrelZ, bThick, bThick, actualBarrelLen, true);
  }
  const muzzleZ = -bodyLen * 0.5 - actualBarrelLen;
  group.userData.muzzleOffset = new THREE.Vector3(0, 0.012, muzzleZ);

  // Stock
  if (shape !== 'bullpup' && shape !== 'p90') {
    const stockLen = attachments.stock === 'stock_heavy' ? 0.28 : attachments.stock === 'stock_tactical' ? 0.22 : 0.25;
    const stockZ = bodyLen * 0.5 + stockLen * 0.5;
    part(group, accentMat, 0, -0.008, stockZ, 0.038, 0.064, stockLen);
    part(group, railMat, 0, -0.015, stockZ + stockLen * 0.48, 0.044, 0.115, 0.028);
  }

  // Magazine
  const magAtt = attachments.mag;
  const magZ = shape === 'bullpup' ? bodyLen * 0.28 : shape === 'p90' ? -0.04 : -0.08;
  const magH = magAtt === 'mag_extended' ? 0.21 : shape === 'sniper' ? 0.09 : 0.15;
  if (magAtt === 'mag_drum' || shape === 'lmg') {
    const drum = part(group, railMat, 0, -0.095, magZ, 0.125, 0.125, 0.085, true);
    drum.name = 'magazine';
  } else if (shape === 'p90') {
    const topMag = part(group, accentMat, 0, recH * 0.5 + 0.026, -0.03, 0.048, 0.024, 0.28);
    topMag.name = 'magazine';
  } else if (shape === 'shotgun' || shape === 'shotgun_db') {
    part(group, railMat, 0, -0.018, -bodyLen * 0.5 - 0.18, 0.022, 0.022, 0.36, true);
  } else {
    const mag = part(group, shape === 'ak' ? railMat : accentMat, 0, -0.07 - magH * 0.35, magZ, 0.032, magH, 0.062);
    mag.rotation.x = shape === 'ak' ? -0.22 : -0.08;
    mag.name = 'magazine';
  }

  // Iron sights default
  part(group, railMat, 0, recH * 0.5 + 0.028, bodyLen * 0.35, 0.022, 0.022, 0.02);
  part(group, railMat, 0, recH * 0.5 + 0.03, muzzleZ + 0.08, 0.014, 0.032, 0.018);

  applyAttachments(group, weaponDef, attachments, bodyMat, railMat, 0, recH * 0.5 + 0.018, 0.02, muzzleZ);
  return attachArmsAndRarity(group, rareInfo, includeHands, rarity);
}

function applyAttachments(group, weaponDef, attachments, bodyMat, railMat, ox, oy, oz, muzzleZ) {
  if (!attachments) return;

  // Optics
  const opt = attachments.optic;
  if (opt) {
    const def = ATTACHMENTS[opt];
    if (def?.type === 'reddot') {
      part(group, railMat, ox, oy + 0.02, oz, 0.038, 0.036, 0.055);
      const dot = new THREE.Mesh(new THREE.SphereGeometry(0.004, 6, 6), new THREE.MeshBasicMaterial({ color: 0xff2b2b }));
      dot.position.set(ox, oy + 0.026, oz);
      group.add(dot);
    } else if (def?.type === 'holo') {
      part(group, bodyMat, ox, oy + 0.026, oz, 0.048, 0.048, 0.072);
      const ring = new THREE.Mesh(new THREE.RingGeometry(0.008, 0.012, 12), new THREE.MeshBasicMaterial({ color: 0x35ff6b, side: THREE.DoubleSide }));
      ring.position.set(ox, oy + 0.028, oz);
      group.add(ring);
    } else if (def?.type === 'acog') {
      part(group, railMat, ox, oy + 0.034, oz - 0.01, 0.042, 0.042, 0.14, true);
      part(group, railMat, ox, oy + 0.034, oz - 0.075, 0.05, 0.05, 0.03, true);
    } else if (def?.type === 'sniper') {
      part(group, railMat, ox, oy + 0.042, oz - 0.03, 0.038, 0.038, 0.28, true);
      part(group, railMat, ox, oy + 0.042, oz - 0.16, 0.056, 0.056, 0.06, true);
      const lens = new THREE.Mesh(new THREE.CircleGeometry(0.023, 14), new THREE.MeshBasicMaterial({ color: 0x162b3d }));
      lens.position.set(ox, oy + 0.042, oz + 0.112);
      lens.name = 'scopeLens';
      group.add(lens);
      group.userData.hasRTTScope = true;
    }
  }

  // Muzzle
  if (attachments.muzzle === 'muzzle_suppressor') {
    part(group, railMat, 0, 0.012, muzzleZ - 0.095, 0.038, 0.038, 0.2, true);
    group.userData.muzzleOffset = new THREE.Vector3(0, 0.012, muzzleZ - 0.2);
  } else if (attachments.muzzle === 'muzzle_compensator') {
    part(group, railMat, 0, 0.012, muzzleZ - 0.03, 0.032, 0.034, 0.065);
  } else if (attachments.muzzle === 'muzzle_flashhider') {
    part(group, railMat, 0, 0.012, muzzleZ - 0.025, 0.026, 0.026, 0.055, true);
  }

  // Underbarrel Grip
  if (attachments.grip === 'grip_vertical') {
    part(group, railMat, 0, -0.078, -0.26, 0.028, 0.11, 0.032);
  } else if (attachments.grip === 'grip_angled') {
    const ag = part(group, railMat, 0, -0.05, -0.26, 0.03, 0.05, 0.085);
    ag.rotation.x = 0.52;
  }

  // Laser sight
  if (attachments.laser) {
    const lDef = ATTACHMENTS[attachments.laser];
    part(group, railMat, 0.034, 0.008, -0.24, 0.02, 0.024, 0.06);
    const beamMat = new THREE.MeshBasicMaterial({ color: lDef?.color || 0x3dff74, transparent: true, opacity: 0.28 });
    const beam = new THREE.Mesh(new THREE.CylinderGeometry(0.002, 0.002, 6, 4).rotateX(Math.PI / 2), beamMat);
    beam.position.set(0.034, 0.008, -3.28);
    group.add(beam);
  }
}

function attachArmsAndRarity(group, rareInfo, includeHands, rarity) {
  // Subtle rarity trim strip for Rare+ weapons
  if (rarity >= 2) {
    const strip = new THREE.Mesh(
      new THREE.BoxGeometry(0.058, 0.006, 0.14),
      new THREE.MeshBasicMaterial({ color: rareInfo.hex })
    );
    strip.position.set(0, 0.018, -0.02);
    group.add(strip);
  }

  if (includeHands) {
    const sleeveMat = new THREE.MeshStandardMaterial({ color: 0x3b4932, roughness: 0.9 });
    const gloveMat = new THREE.MeshStandardMaterial({ color: 0x202226, roughness: 0.72 });
    const skinMat = new THREE.MeshStandardMaterial({ color: 0xc99c7b, roughness: 0.78 });

    // Right hand & forearm on pistol grip
    const rArm = part(group, sleeveMat, 0.11, -0.14, 0.34, 0.075, 0.075, 0.36);
    rArm.rotation.y = 0.32;
    rArm.rotation.x = 0.22;
    part(group, gloveMat, 0.012, -0.068, 0.1, 0.058, 0.068, 0.08);

    // Left support hand & forearm on handguard
    const lArm = part(group, sleeveMat, -0.12, -0.13, 0.06, 0.072, 0.072, 0.42);
    lArm.rotation.y = -0.34;
    lArm.rotation.x = 0.2;
    part(group, gloveMat, -0.006, -0.045, -0.19, 0.056, 0.058, 0.085);
    part(group, skinMat, -0.006, -0.036, -0.15, 0.044, 0.032, 0.04);
  }

  return group;
}
