/**
 * ALGER HOMTI — Maqam Echahid (مقام الشهيد), the Martyrs' Memorial.
 *
 * The real monument (Mariani, 1982) is three concrete palm fronds rising 92 m
 * from a circular esplanade, with the eternal flame (الشعلة) beneath them.
 * Built here as a proper 3D landmark: lofted tapered fronds with a ribbed
 * underside, a lit plaza, the flame with live fire particles, a reflecting
 * pool, and the memorial garden on the hill above Algiers.
 */

import * as THREE from 'three';
import { heightAt } from './terrain.js';
import { box, cyl, sphere, M, add, mat, mergeParts } from './kit.js';
import { buildPalm, buildBush } from '../entities/models.js';

/* ------------------------------------------------------------------ fronds */

/**
 * One concrete frond: a swept, tapered, slightly curved shape.
 * We build it from stacked rings so it reads as an organic blade, not a fin.
 */
function buildFrond(length = 62, width = 7, tilt = 0.30) {
  const SEG = 26;
  const RING = 8;
  const positions = [];
  const indices = [];
  const uvs = [];
  for (let i = 0; i <= SEG; i++) {
    const t = i / SEG;
    // thickness profile: fat at the base, needle at the tip
    const profile = Math.sin(Math.pow(t, 0.72) * Math.PI) * 0.85 + 0.06;
    const w = width * profile;
    const th = w * 0.24;
    // curvature: leans away from the axis then hooks over
    const bend = Math.pow(t, 1.9) * length * 0.20;
    const y = t * length * Math.cos(tilt) - Math.pow(t, 2.4) * length * 0.06;
    const z = t * length * Math.sin(tilt) + bend * 0.55;
    for (let j = 0; j < RING; j++) {
      const a = (j / RING) * Math.PI * 2;
      const rx = Math.cos(a) * w;
      const rz = Math.sin(a) * th;
      positions.push(rx, y, z + rz);
      uvs.push(j / RING, t);
    }
  }
  for (let i = 0; i < SEG; i++) {
    for (let j = 0; j < RING; j++) {
      const a = i * RING + j;
      const b = i * RING + ((j + 1) % RING);
      const c = (i + 1) * RING + j;
      const d = (i + 1) * RING + ((j + 1) % RING);
      indices.push(a, c, b, b, c, d);
    }
  }
  const geo = new THREE.BufferGeometry();
  geo.setAttribute('position', new THREE.Float32BufferAttribute(positions, 3));
  geo.setAttribute('uv', new THREE.Float32BufferAttribute(uvs, 2));
  geo.setIndex(indices);
  geo.computeVertexNormals();
  return geo;
}

function concreteMaterial() {
  return mat('maqamConcrete', () => {
    const c = document.createElement('canvas');
    c.width = 256;
    c.height = 256;
    const x = c.getContext('2d');
    x.fillStyle = '#dcd8ce';
    x.fillRect(0, 0, 256, 256);
    for (let i = 0; i < 4200; i++) {
      const v = 200 + Math.random() * 40;
      x.fillStyle = `rgba(${v},${v - 4},${v - 12},0.35)`;
      x.fillRect(Math.random() * 256, Math.random() * 256, 1.6, 1.6);
    }
    for (let i = 0; i < 18; i++) {
      x.strokeStyle = 'rgba(150,146,136,0.3)';
      x.lineWidth = 1 + Math.random();
      x.beginPath();
      x.moveTo(Math.random() * 256, 0);
      x.lineTo(Math.random() * 256, 256);
      x.stroke();
    }
    const t = new THREE.CanvasTexture(c);
    t.wrapS = t.wrapT = THREE.RepeatWrapping;
    t.colorSpace = THREE.SRGBColorSpace;
    return new THREE.MeshStandardMaterial({ map: t, roughness: 0.78, metalness: 0.05 });
  });
}

/* --------------------------------------------------------------- particles */

/** GPU-friendly fire plume: additive points with a custom shader. */
export function createFlame({ width = 2.4, height = 5.5, count = 320 } = {}) {
  const geo = new THREE.BufferGeometry();
  const pos = new Float32Array(count * 3);
  const seed = new Float32Array(count);
  const life = new Float32Array(count);
  for (let i = 0; i < count; i++) {
    const a = Math.random() * Math.PI * 2;
    const r = Math.random() * width * 0.5;
    pos[i * 3] = Math.cos(a) * r;
    pos[i * 3 + 1] = Math.random() * height;
    pos[i * 3 + 2] = Math.sin(a) * r;
    seed[i] = Math.random();
    life[i] = Math.random();
  }
  geo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  geo.setAttribute('aSeed', new THREE.BufferAttribute(seed, 1));
  geo.setAttribute('aLife', new THREE.BufferAttribute(life, 1));

  const mat = new THREE.ShaderMaterial({
    transparent: true,
    depthWrite: false,
    blending: THREE.AdditiveBlending,
    uniforms: {
      uTime: { value: 0 },
      uSize: { value: 42 },
      uHeight: { value: height },
      uWidth: { value: width },
    },
    vertexShader: /* glsl */ `
      attribute float aSeed;
      attribute float aLife;
      uniform float uTime;
      uniform float uSize;
      uniform float uHeight;
      uniform float uWidth;
      varying float vLife;
      varying float vSeed;
      void main() {
        vSeed = aSeed;
        float t = fract(aLife + uTime * (0.22 + aSeed * 0.18));
        vLife = t;
        vec3 p = position;
        float swell = smoothstep(0.0, 0.35, t) * (1.0 - smoothstep(0.55, 1.0, t));
        p.y = t * uHeight + position.y * 0.25;
        float spread = 0.35 + t * 1.1;
        p.x *= spread + sin(uTime * 2.2 + aSeed * 12.0) * 0.12;
        p.z *= spread + cos(uTime * 1.9 + aSeed * 9.0) * 0.12;
        p.x += sin(uTime * 3.0 + aSeed * 20.0) * 0.14 * t;
        vec4 mv = modelViewMatrix * vec4(p, 1.0);
        gl_Position = projectionMatrix * mv;
        gl_PointSize = uSize * (0.35 + swell) * (300.0 / -mv.z);
      }
    `,
    fragmentShader: /* glsl */ `
      varying float vLife;
      varying float vSeed;
      void main() {
        vec2 uv = gl_PointCoord - 0.5;
        float d = length(uv);
        if (d > 0.5) discard;
        float a = smoothstep(0.5, 0.0, d);
        // orange core -> yellow -> ember
        vec3 hot = vec3(1.0, 0.96, 0.72);
        vec3 mid = vec3(1.0, 0.52, 0.12);
        vec3 cool = vec3(0.55, 0.10, 0.02);
        vec3 col = mix(hot, mid, smoothstep(0.0, 0.35, vLife));
        col = mix(col, cool, smoothstep(0.4, 1.0, vLife));
        float fade = smoothstep(1.0, 0.55, vLife) * 0.62;
        gl_FragColor = vec4(col, a * fade);
      }
    `,
  });
  const points = new THREE.Points(geo, mat);
  points.frustumCulled = false;
  points.userData.update = (t) => {
    mat.uniforms.uTime.value = t;
  };
  return points;
}

/** Rising smoke plume (grey, soft, drifts with the wind). */
export function createSmokePlume({ count = 140, height = 8, width = 3 } = {}) {
  const geo = new THREE.BufferGeometry();
  const pos = new Float32Array(count * 3);
  const seed = new Float32Array(count);
  for (let i = 0; i < count; i++) {
    pos[i * 3] = (Math.random() - 0.5) * width;
    pos[i * 3 + 1] = Math.random() * height;
    pos[i * 3 + 2] = (Math.random() - 0.5) * width;
    seed[i] = Math.random();
  }
  geo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  geo.setAttribute('aSeed', new THREE.BufferAttribute(seed, 1));
  const mat = new THREE.ShaderMaterial({
    transparent: true,
    depthWrite: false,
    uniforms: {
      uTime: { value: 0 },
      uSize: { value: 90 },
      uHeight: { value: height },
      uTex: { value: null },
    },
    vertexShader: /* glsl */ `
      attribute float aSeed;
      uniform float uTime; uniform float uSize; uniform float uHeight;
      varying float vL; varying float vS;
      void main() {
        float t = fract(aSeed + uTime * 0.07);
        vL = t; vS = aSeed;
        vec3 p = position;
        p.y = t * uHeight;
        p.x += sin(uTime * 0.4 + aSeed * 6.28) * t * 2.4;
        p.z += cos(uTime * 0.33 + aSeed * 6.28) * t * 1.6;
        vec4 mv = modelViewMatrix * vec4(p, 1.0);
        gl_Position = projectionMatrix * mv;
        gl_PointSize = uSize * (0.4 + t) * (300.0 / -mv.z);
      }
    `,
    fragmentShader: /* glsl */ `
      varying float vL; varying float vS;
      void main() {
        vec2 uv = gl_PointCoord - 0.5;
        float d = length(uv);
        if (d > 0.5) discard;
        float a = smoothstep(0.5, 0.05, d) * (1.0 - vL) * 0.30;
        gl_FragColor = vec4(vec3(0.72, 0.72, 0.74), a);
      }
    `,
  });
  const pts = new THREE.Points(geo, mat);
  pts.frustumCulled = false;
  pts.userData.update = (t) => {
    mat.uniforms.uTime.value = t;
  };
  return pts;
}

/* ================================================================= MONUMENT */

export function buildMaqam(parent, preset) {
  const centre = { x: -176, z: 182 };
  const baseY = heightAt(centre.x, centre.z);
  const g = new THREE.Group();
  g.name = 'maqam';
  g.position.set(centre.x, baseY, centre.z);
  parent.add(g);

  const conc = concreteMaterial();
  const goldMat = M.gold();

  /* ---- circular esplanade ---- */
  const plaza = new THREE.Mesh(new THREE.CylinderGeometry(58, 60, 1.1, 64), M.plaza());
  plaza.position.y = 0.55;
  plaza.receiveShadow = true;
  plaza.castShadow = false;
  g.add(plaza);

  // ring of steps
  for (let i = 0; i < 3; i++) {
    const step = new THREE.Mesh(new THREE.CylinderGeometry(60 + i * 2.2, 61 + i * 2.2, 0.42, 64), M.limestone());
    step.position.y = 0.55 - (i + 1) * 0.42;
    step.receiveShadow = true;
    g.add(step);
  }

  // radial paving inlay lines
  const inlayMat = new THREE.MeshStandardMaterial({ color: 0x0f6d63, roughness: 0.6 });
  for (let i = 0; i < 16; i++) {
    const a = (i / 16) * Math.PI * 2;
    const bar = new THREE.Mesh(box(0.7, 0.06, 56), inlayMat);
    bar.position.set(Math.cos(a) * 28, 1.12, Math.sin(a) * 28);
    bar.rotation.y = a + Math.PI / 2;
    g.add(bar);
  }
  const innerRing = new THREE.Mesh(new THREE.RingGeometry(9.6, 10.4, 64), inlayMat);
  innerRing.rotation.x = -Math.PI / 2;
  innerRing.position.y = 1.13;
  g.add(innerRing);

  /* ---- the monument plinth ---- */
  const plinth = new THREE.Mesh(new THREE.CylinderGeometry(11.5, 12.5, 3.4, 48), conc);
  plinth.position.y = 2.8;
  add(g, plinth);
  const collar = new THREE.Mesh(new THREE.CylinderGeometry(10.2, 11.4, 1.6, 48), M.limestone());
  collar.position.y = 5.2;
  add(g, collar);

  // engraved calligraphy band around the plinth
  const bandCanvas = document.createElement('canvas');
  bandCanvas.width = 2048;
  bandCanvas.height = 128;
  const bx = bandCanvas.getContext('2d');
  bx.clearRect(0, 0, 2048, 128);
  bx.fillStyle = 'rgba(196,158,74,0.92)';
  bx.direction = 'rtl';
  bx.textAlign = 'center';
  bx.font = '700 74px "PlexArabic", sans-serif';
  bx.fillText('مقام الشهيد — الجزائر  ١٩٥٤ · ١٩٦٢', 1024, 92);
  const bandTex = new THREE.CanvasTexture(bandCanvas);
  bandTex.colorSpace = THREE.SRGBColorSpace;
  const band = new THREE.Mesh(
    new THREE.CylinderGeometry(11.55, 11.55, 1.1, 64, 1, true),
    new THREE.MeshStandardMaterial({ map: bandTex, transparent: true, roughness: 0.5, side: THREE.DoubleSide, emissive: 0x6a4a10, emissiveIntensity: 0.4 })
  );
  band.position.y = 3.6;
  g.add(band);

  /* ---- the three fronds ---- */
  const fronds = [];
  const frondAngles = [0, (Math.PI * 2) / 3, (Math.PI * 4) / 3];
  const frondData = [
    { len: 74, w: 7.6, tilt: 0.30 },
    { len: 70, w: 7.0, tilt: 0.34 },
    { len: 70, w: 7.0, tilt: 0.34 },
  ];
  fronds.forEach((f) => g.remove(f));
  frondData.forEach((fd, i) => {
    const pivot = new THREE.Group();
    pivot.position.y = 5.6;
    pivot.rotation.y = frondAngles[i];
    const geo = buildFrond(fd.len, fd.w, fd.tilt);
    const m = new THREE.Mesh(geo, conc);
    m.castShadow = true;
    m.receiveShadow = true;
    pivot.add(m);

    // ribbed underside detail: thin ribs merged into one mesh
    const ribs = [];
    for (let k = 1; k < 10; k++) {
      const t = k / 10;
      const y = t * fd.len * Math.cos(fd.tilt);
      const z = t * fd.len * Math.sin(fd.tilt) + Math.pow(t, 1.9) * fd.len * 0.2 * 0.55;
      ribs.push({ geometry: box(fd.w * 1.25, 0.08, 0.28), matrix: new THREE.Matrix4().makeTranslation(0, y - 0.55, z) });
    }
    const ribGeo = mergeParts(ribs);
    const ribMesh = new THREE.Mesh(ribGeo, new THREE.MeshStandardMaterial({ color: 0xb9b3a4, roughness: 0.6 }));
    ribMesh.castShadow = true;
    pivot.add(ribMesh);
    // gold tip band
    const tip = new THREE.Mesh(box(fd.w * 0.35, 1.2, 0.4), goldMat);
    tip.position.set(0, Math.cos(fd.tilt) * fd.len - 0.6, Math.sin(fd.tilt) * fd.len + Math.pow(1, 1.9) * fd.len * 0.11);
    pivot.add(tip);

    g.add(pivot);
    fronds.push(pivot);
  });

  /* ---- eternal flame ---- */
  const flameBase = new THREE.Mesh(new THREE.CylinderGeometry(4.4, 5.2, 1.6, 32), M.limestone());
  flameBase.position.set(0, 1.6, 16);
  add(g, flameBase);
  const bowl = new THREE.Mesh(new THREE.CylinderGeometry(3.6, 2.6, 1.2, 32, 1, true), new THREE.MeshStandardMaterial({ color: 0x3a3a3a, metalness: 0.8, roughness: 0.35, side: THREE.DoubleSide }));
  bowl.position.set(0, 2.9, 16);
  g.add(bowl);
  const ember = new THREE.Mesh(new THREE.CircleGeometry(3.2, 24), new THREE.MeshStandardMaterial({ color: 0xff5a10, emissive: 0xff3c00, emissiveIntensity: 3.2 }));
  ember.rotation.x = -Math.PI / 2;
  ember.position.set(0, 3.3, 16);
  g.add(ember);

  const flame = createFlame({ count: preset.particles > 0.5 ? 340 : 140, height: 6.5, width: 4.6 });
  flame.position.set(0, 3.3, 16);
  g.add(flame);
  const smoke = createSmokePlume({ count: preset.particles > 0.5 ? 90 : 40, height: 26, width: 5 });
  smoke.position.set(0, 8, 16);
  g.add(smoke);
  const flameLight = new THREE.PointLight(0xff7a22, 45, 55, 2);
  flameLight.position.set(0, 6, 16);
  g.add(flameLight);
  const flameLight2 = new THREE.PointLight(0xffb760, 18, 30, 2);
  flameLight2.position.set(0, 3.5, 16);
  g.add(flameLight2);

  /* ---- reflecting pool + gardens ---- */
  const pool = new THREE.Mesh(
    new THREE.CircleGeometry(17, 48),
    new THREE.MeshStandardMaterial({ color: 0x2b6d7a, roughness: 0.08, metalness: 0.85, transparent: true, opacity: 0.9 })
  );
  pool.rotation.x = -Math.PI / 2;
  pool.position.set(0, 1.2, -34);
  g.add(pool);
  const poolRim = new THREE.Mesh(new THREE.TorusGeometry(17.2, 0.5, 6, 48), M.limestone());
  poolRim.rotation.x = Math.PI / 2;
  poolRim.position.set(0, 1.25, -34);
  g.add(poolRim);

  // flag plinths around the esplanade
  for (let i = 0; i < 4; i++) {
    const a = (i / 4) * Math.PI * 2 + 0.39;
    const fx = Math.cos(a) * 48;
    const fz = Math.sin(a) * 48;
    const post = new THREE.Mesh(cyl(0.13, 0.15, 12, 8), M.steel());
    post.position.set(fx, 7.1, fz);
    g.add(post);
    const flag = new THREE.Mesh(plane2(3.2, 2.0), new THREE.MeshStandardMaterial({ color: i % 2 ? 0x0f6b3a : 0xf4f4f0, roughness: 0.9, side: THREE.DoubleSide }));
    flag.position.set(fx + 1.6, 11.6, fz);
    flag.rotation.y = a;
    flag.userData.flag = true;
    g.add(flag);
  }

  // gardens: palms and hedges around the plaza edge
  const gr = Math.random;
  for (let i = 0; i < 8; i++) {
    const a = (i / 8) * Math.PI * 2;
    const r = 66 + gr() * 10;
    const px = Math.cos(a) * r;
    const pz = Math.sin(a) * r;
    const palm = buildPalm(9 + gr() * 5, i);
    palm.position.set(px, 0, pz);
    g.add(palm);
  }
  for (let i = 0; i < 10; i++) {
    const a = gr() * Math.PI * 2;
    const r = 60 + gr() * 14;
    const b = buildBush(i, 0x2b6b3a);
    b.position.set(Math.cos(a) * r, 0, Math.sin(a) * r);
    b.scale.setScalar(1.1);
    g.add(b);
  }

  /* ---- accessibility ramp + info kiosks ---- */
  const ramp = new THREE.Mesh(box(14, 0.4, 22), M.limestone());
  ramp.position.set(0, 0.2, 74);
  ramp.rotation.x = -0.05;
  ramp.receiveShadow = true;
  g.add(ramp);
  for (const s of [-1, 1]) {
    const kiosk = new THREE.Mesh(box(5, 3, 4), M.plaster('#ece3cd'));
    kiosk.position.set(s * 30, 1.6, 62);
    add(g, kiosk);
    const roofK = new THREE.Mesh(box(5.8, 0.3, 4.8), M.zellige());
    roofK.position.set(s * 30, 3.3, 62);
    g.add(roofK);
  }

  const flags = [];
  g.traverse((o) => {
    if (o.userData.flag) flags.push(o);
  });

  const update = (t, dt) => {
    flame.userData.update(t);
    smoke.userData.update(t);
    // flicker
    const f = 0.82 + Math.sin(t * 11.3) * 0.1 + Math.sin(t * 23.7) * 0.06;
    flameLight.intensity = 45 * f;
    flameLight2.intensity = 18 * (1.6 - f);
    // cloth flags
    flags.forEach((fl, i) => {
      fl.rotation.z = Math.sin(t * 1.4 + i) * 0.07;
      fl.rotation.x = Math.sin(t * 1.1 + i * 2) * 0.05;
    });
  };

  return {
    group: g,
    update,
    centre,
    baseY,
    interactables: [
      { kind: 'maqam', x: centre.x, z: centre.z + 22, radius: 26, label: 'الشعلة الأبدية', prompt: 'أشعل الشعلة' },
      { kind: 'memorial', x: centre.x, z: centre.z + 6, radius: 14, label: 'مقام الشهيد', prompt: 'اقرأ النقش' },
    ],
    colliders: [
      { type: 'CYL', x: centre.x, z: centre.z, radius: 12.6, height: baseY + 8 },
      { type: 'CYL', x: centre.x, z: centre.z + 16, radius: 5.2, height: baseY + 4 },
    ],
    viewTarget: new THREE.Vector3(centre.x, baseY + 46, centre.z),
  };
}

/* tiny local helper so this module doesn't import kit.plane twice */
function plane2(w, h) {
  return new THREE.PlaneGeometry(w, h, 4, 3);
}
