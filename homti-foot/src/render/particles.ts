import * as THREE from 'three';

interface Particle {
  active: boolean;
  x: number;
  y: number;
  z: number;
  vx: number;
  vy: number;
  vz: number;
  life: number;
  maxLife: number;
  size: number;
  color: THREE.Color;
  gravity: number;
}

/**
 * Zero-allocation instanced particle pool for street dust puffs, puddle splashes,
 * metal/car sparks, drifting leaves, and goal confetti.
 */
export class ParticlePool {
  readonly mesh: THREE.InstancedMesh;
  private particles: Particle[] = [];
  private cursor = 0;
  private readonly capacity: number;
  private readonly dummy = new THREE.Object3D();
  private readonly geo: THREE.PlaneGeometry;
  private readonly mat: THREE.MeshBasicMaterial;
  activeCount = 0;

  constructor(capacity: number) {
    this.capacity = capacity;
    this.geo = new THREE.PlaneGeometry(1, 1);
    this.mat = new THREE.MeshBasicMaterial({
      color: 0xffffff,
      transparent: true,
      opacity: 0.78,
      side: THREE.DoubleSide,
      depthWrite: false,
    });
    this.mesh = new THREE.InstancedMesh(this.geo, this.mat, capacity);
    this.mesh.instanceMatrix.setUsage(THREE.DynamicDrawUsage);
    this.mesh.frustumCulled = false;

    const zero = new THREE.Matrix4().makeScale(0, 0, 0);
    for (let i = 0; i < capacity; i++) {
      this.particles.push({
        active: false,
        x: 0,
        y: -10,
        z: 0,
        vx: 0,
        vy: 0,
        vz: 0,
        life: 0,
        maxLife: 1,
        size: 0.2,
        color: new THREE.Color(0xffffff),
        gravity: 0,
      });
      this.mesh.setMatrixAt(i, zero);
      this.mesh.setColorAt(i, new THREE.Color(0xffffff));
    }
    this.mesh.instanceMatrix.needsUpdate = true;
    if (this.mesh.instanceColor) this.mesh.instanceColor.needsUpdate = true;
  }

  emit(
    x: number,
    y: number,
    z: number,
    vx: number,
    vy: number,
    vz: number,
    life: number,
    size: number,
    hex: number,
    gravity = 4.5
  ): void {
    const p = this.particles[this.cursor];
    this.cursor = (this.cursor + 1) % this.capacity;
    p.active = true;
    p.x = x;
    p.y = y;
    p.z = z;
    p.vx = vx;
    p.vy = vy;
    p.vz = vz;
    p.life = life;
    p.maxLife = life;
    p.size = size;
    p.color.setHex(hex);
    p.gravity = gravity;
    this.mesh.setColorAt(this.cursor === 0 ? this.capacity - 1 : this.cursor - 1, p.color);
    if (this.mesh.instanceColor) this.mesh.instanceColor.needsUpdate = true;
  }

  burstDust(x: number, y: number, z: number, count = 6, hex = 0xc5a882): void {
    for (let i = 0; i < count; i++) {
      const a = Math.random() * Math.PI * 2;
      const spd = 0.6 + Math.random() * 2.2;
      this.emit(x, y + 0.08, z, Math.cos(a) * spd, 0.8 + Math.random() * 1.4, Math.sin(a) * spd, 0.45 + Math.random() * 0.35, 0.22 + Math.random() * 0.16, hex, 1.5);
    }
  }

  burstSplash(x: number, z: number, count = 8): void {
    for (let i = 0; i < count; i++) {
      const a = Math.random() * Math.PI * 2;
      const spd = 1.2 + Math.random() * 2.8;
      this.emit(x, 0.1, z, Math.cos(a) * spd, 2.2 + Math.random() * 2.6, Math.sin(a) * spd, 0.38 + Math.random() * 0.25, 0.12 + Math.random() * 0.1, 0xa8d4ff, 12.0);
    }
  }

  burstSparks(x: number, y: number, z: number, count = 6): void {
    for (let i = 0; i < count; i++) {
      const a = Math.random() * Math.PI * 2;
      const spd = 2.0 + Math.random() * 4.0;
      this.emit(x, y, z, Math.cos(a) * spd, 1.5 + Math.random() * 2.5, Math.sin(a) * spd, 0.28 + Math.random() * 0.16, 0.09, 0xffd066, 10.0);
    }
  }

  burstConfetti(x: number, y: number, z: number, count = 28): void {
    const palette = [0x0e7a43, 0xf4efe6, 0xc8372d, 0xf5b85b, 0x38bdf8];
    for (let i = 0; i < count; i++) {
      const a = Math.random() * Math.PI * 2;
      const spd = 1.5 + Math.random() * 4.5;
      this.emit(
        x,
        y + 1.2,
        z,
        Math.cos(a) * spd,
        3.2 + Math.random() * 4.5,
        Math.sin(a) * spd,
        1.2 + Math.random() * 1.1,
        0.16 + Math.random() * 0.1,
        palette[i % palette.length],
        4.2
      );
    }
  }

  update(dt: number, camQuat: THREE.Quaternion): void {
    let active = 0;
    for (let i = 0; i < this.capacity; i++) {
      const p = this.particles[i];
      if (!p.active) continue;
      p.life -= dt;
      if (p.life <= 0) {
        p.active = false;
        this.dummy.scale.set(0, 0, 0);
        this.dummy.position.set(0, -10, 0);
        this.dummy.updateMatrix();
        this.mesh.setMatrixAt(i, this.dummy.matrix);
        continue;
      }
      active++;
      p.vy -= p.gravity * dt;
      p.x += p.vx * dt;
      p.y += p.vy * dt;
      p.z += p.vz * dt;
      if (p.y < 0.05) {
        p.y = 0.05;
        p.vy *= -0.25;
        p.vx *= 0.8;
        p.vz *= 0.8;
      }
      const k = Math.max(0.01, p.life / p.maxLife);
      const s = p.size * (0.65 + 0.5 * (1 - k)) * k;
      this.dummy.position.set(p.x, p.y, p.z);
      this.dummy.quaternion.copy(camQuat);
      this.dummy.scale.set(s, s, s);
      this.dummy.updateMatrix();
      this.mesh.setMatrixAt(i, this.dummy.matrix);
    }
    this.activeCount = active;
    this.mesh.instanceMatrix.needsUpdate = true;
  }

  dispose(): void {
    this.geo.dispose();
    this.mat.dispose();
  }
}
