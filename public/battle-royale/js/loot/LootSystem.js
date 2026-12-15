import * as THREE from 'three';
import { RARITY_LIST } from '../core/Constants.js';
import { SeededRNG } from '../core/MathUtils.js';
import { ITEMS, AMMO_ITEM_BY_TYPE, TIER_RARITY_WEIGHTS } from '../data/ItemsData.js';
import { FIREARM_LIST, ATTACHMENT_LIST, WEAPONS } from '../data/WeaponsData.js';
import { SpatialHash } from '../physics/SpatialHash.js';

/**
 * Seeded weighted loot spawner across all 14 POIs:
 * - Floor pickups with subtle rotating glow rings colored by Rarity Tier
 * - Interactive Supply Crates / Lockers that burst open into loot on E
 * - Cargo plane Supply Drop crates with descending parachute & blue smoke beacon
 */
export class LootSystem {
  constructor(scene, mats, audio) {
    this.scene = scene;
    this.mats = mats;
    this.audio = audio;
    this.group = new THREE.Group();
    this.group.name = 'WorldLoot';
    this.scene.add(this.group);

    this.hash = new SpatialHash(20);
    this.items = []; // Ground pickup items
    this.containers = []; // Crates / lockers
    this.supplyDrops = []; // Active descending/landed supply drops
    this.nextId = 1;
    this.rng = new SeededRNG(0x1007BEEF);

    this._boxGeo = new THREE.BoxGeometry(0.45, 0.25, 0.45);
    this._crateGeo = new THREE.BoxGeometry(1.15, 0.72, 0.78);
    this._ringGeo = new THREE.RingGeometry(0.32, 0.42, 16);
    this._ringGeo.rotateX(-Math.PI / 2);
  }

  _rollRarity(tierKey) {
    const weights = TIER_RARITY_WEIGHTS[tierKey] || TIER_RARITY_WEIGHTS[1];
    let r = this.rng.next();
    for (let i = 0; i < weights.length; i++) {
      r -= weights[i];
      if (r <= 0) return i;
    }
    return 0;
  }

  _rollLootEntry(tierKey) {
    const roll = this.rng.next();
    const rarity = this._rollRarity(tierKey);
    if (roll < 0.34) {
      const w = this.rng.pick(FIREARM_LIST);
      const attachments = { ...(w.defaultAttachments || {}) };
      if (rarity >= 2 && w.compatibleSlots?.includes('optic') && !attachments.optic) {
        attachments.optic = this.rng.pick(['optic_reddot', 'optic_holo', 'optic_4x']);
      }
      if (rarity >= 3 && w.compatibleSlots?.includes('muzzle')) {
        attachments.muzzle = this.rng.pick(['muzzle_suppressor', 'muzzle_compensator']);
      }
      return { itemId: `wpn_${w.id}`, weaponId: w.id, count: 1, rarity, attachments, mag: w.magSize };
    }
    if (roll < 0.56) {
      const w = this.rng.pick(FIREARM_LIST);
      const ammoItem = ITEMS[AMMO_ITEM_BY_TYPE[w.ammo] || 'ammo_556'];
      return { itemId: ammoItem.id, count: ammoItem.count, rarity: 0 };
    }
    if (roll < 0.68) {
      const att = this.rng.pick(ATTACHMENT_LIST);
      return { itemId: `att_${att.id}`, count: 1, rarity: Math.max(rarity, att.rarity || 1) };
    }
    if (roll < 0.79) {
      return this.rng.pick([
        { itemId: 'armor_plate', count: this.rng.int(1, 2), rarity: 1 },
        { itemId: this.rng.pick(['helmet_1', 'helmet_2', 'helmet_3']), count: 1, rarity },
        { itemId: this.rng.pick(['backpack_1', 'backpack_2', 'backpack_3']), count: 1, rarity },
      ]);
    }
    if (roll < 0.9) {
      return this.rng.pick([
        { itemId: 'bandage', count: 2, rarity: 0 },
        { itemId: 'medkit', count: 1, rarity: 2 },
        { itemId: 'adrenaline', count: 1, rarity: 3 },
        { itemId: 'gas_mask', count: 1, rarity: 2 },
      ]);
    }
    return this.rng.pick([
      { itemId: 'frag', count: 1, rarity: 1 },
      { itemId: 'smoke', count: 1, rarity: 1 },
      { itemId: 'flashbang', count: 1, rarity: 1 },
      { itemId: 'molotov', count: 1, rarity: 2 },
      { itemId: 'cash_stack', count: 1, rarity: 1 },
      { itemId: 'cash_gold', count: 1, rarity: 3 },
    ]);
  }

  spawnAllFromMarkers(markers) {
    for (const m of markers) {
      if (m.kind === 'crate' || m.kind === 'locker') {
        this._spawnContainer(m.x, m.y, m.z, m.tier, m.kind);
      } else {
        const entry = this._rollLootEntry(m.tier);
        this.spawnGroundItem(entry, m.x, m.y, m.z);
        // Spawn matching ammo next to floor firearms for crisp early-game gunplay!
        if (entry.weaponId) {
          const w = WEAPONS[entry.weaponId];
          const ammoId = AMMO_ITEM_BY_TYPE[w?.ammo];
          if (ammoId && ITEMS[ammoId]) {
            this.spawnGroundItem({ itemId: ammoId, count: ITEMS[ammoId].count, rarity: 0 }, m.x + 0.55, m.y, m.z + 0.25);
          }
        }
      }
    }
  }

  _spawnContainer(x, y, z, tier, kind) {
    const col = kind === 'crate' ? (tier >= 3 ? 0x3a6fb5 : 0x5c6942) : 0x4b5563;
    const mat = new THREE.MeshStandardMaterial({ color: col, roughness: 0.55, metalness: 0.45, emissive: tier >= 3 ? 0x102d54 : 0x000000 });
    const mesh = new THREE.Mesh(this._crateGeo, mat);
    mesh.position.set(x, y + 0.36, z);
    mesh.castShadow = true;
    if (kind === 'locker') mesh.scale.set(0.68, 2.2, 0.72);
    this.group.add(mesh);

    const rec = { id: this.nextId++, x, y, z, tier, kind, opened: false, mesh };
    this.containers.push(rec);
    this.hash.insert(rec, x - 1, z - 1, x + 1, z + 1);
  }

  openContainer(c) {
    if (!c || c.opened) return;
    c.opened = true;
    c.mesh.visible = false;
    this.hash.remove(c);
    if (this.audio) this.audio.playUI('crate');

    const drops = c.tier === 'supply' ? 5 : 3;
    for (let i = 0; i < drops; i++) {
      const entry = this._rollLootEntry(c.tier);
      const ang = (i / drops) * Math.PI * 2;
      this.spawnGroundItem(entry, c.x + Math.cos(ang) * 1.15, c.y + 0.15, c.z + Math.sin(ang) * 1.15);
      if (entry.weaponId) {
        const w = WEAPONS[entry.weaponId];
        const aid = AMMO_ITEM_BY_TYPE[w?.ammo];
        if (aid && ITEMS[aid]) {
          this.spawnGroundItem({ itemId: aid, count: ITEMS[aid].count * 2, rarity: 0 }, c.x + Math.cos(ang) * 1.65, c.y + 0.15, c.z + Math.sin(ang) * 1.65);
        }
      }
    }
  }

  spawnGroundItem(entry, x, y, z) {
    const def = ITEMS[entry.itemId];
    if (!def) return null;
    const rarity = entry.rarity ?? def.rarity ?? 0;
    const rInfo = RARITY_LIST[Math.min(4, Math.max(0, rarity))];

    const g = new THREE.Group();
    g.position.set(x, y + 0.18, z);

    const mat = new THREE.MeshStandardMaterial({
      color: rInfo.hex,
      emissive: rInfo.hex,
      emissiveIntensity: 0.25 + rarity * 0.16,
      metalness: 0.55,
      roughness: 0.35,
    });
    const box = new THREE.Mesh(this._boxGeo, mat);
    if (def.category === 'weapon') box.scale.set(1.5, 0.45, 0.35);
    g.add(box);

    const ring = new THREE.Mesh(this._ringGeo, new THREE.MeshBasicMaterial({ color: rInfo.hex, transparent: true, opacity: 0.6, side: THREE.DoubleSide }));
    ring.position.y = -0.14;
    g.add(ring);

    this.group.add(g);

    const item = {
      id: this.nextId++,
      isLoot: true,
      itemId: entry.itemId,
      weaponId: entry.weaponId || null,
      count: entry.count || 1,
      rarity,
      attachments: entry.attachments || {},
      mag: entry.mag ?? null,
      x, y, z,
      name: def.name,
      category: def.category,
      mesh: g,
    };
    this.items.push(item);
    this.hash.insert(item, x - 0.8, z - 0.8, x + 0.8, z + 0.8);
    return item;
  }

  removeItem(item) {
    const idx = this.items.indexOf(item);
    if (idx !== -1) this.items.splice(idx, 1);
    this.hash.remove(item);
    if (item.mesh) this.group.remove(item.mesh);
  }

  spawnSupplyDrop(x, startY, z, groundY) {
    const g = new THREE.Group();
    g.position.set(x, startY, z);
    const crate = new THREE.Mesh(new THREE.BoxGeometry(2.0, 1.5, 2.0), new THREE.MeshStandardMaterial({ color: 0xb91c1c, emissive: 0x3b0808, roughness: 0.45 }));
    crate.castShadow = true;
    g.add(crate);
    const chute = new THREE.Mesh(new THREE.SphereGeometry(4.2, 12, 6, 0, Math.PI * 2, 0, Math.PI * 0.45), new THREE.MeshStandardMaterial({ color: 0x38bdf8, side: THREE.DoubleSide }));
    chute.position.y = 4.5;
    g.add(chute);
    this.group.add(g);

    const drop = { id: this.nextId++, x, y: startY, z, groundY, landed: false, opened: false, mesh: g, chute, tier: 'supply' };
    this.supplyDrops.push(drop);
    return drop;
  }

  getNearbyLoot(x, y, z, maxDist = 3.2) {
    const raw = this.hash.queryRadius(x, z, maxDist + 1, []);
    const items = [];
    const containers = [];
    for (const o of raw) {
      const d = Math.hypot(o.x - x, (o.y - y) * 0.65, o.z - z);
      if (d > maxDist) continue;
      if (o.isLoot) items.push({ ...o, ref: o, dist: d });
      else if (!o.opened) containers.push({ ...o, ref: o, dist: d });
    }
    items.sort((a, b) => a.dist - b.dist);
    containers.sort((a, b) => a.dist - b.dist);
    return { items, containers };
  }

  update(dt, time, vfx) {
    // Descend active supply drops with billowing blue flare smoke
    for (let i = 0; i < this.supplyDrops.length; i++) {
      const d = this.supplyDrops[i];
      if (!d.landed) {
        d.y -= 14 * dt;
        if (d.y <= d.groundY + 0.75) {
          d.y = d.groundY + 0.75;
          d.landed = true;
          d.chute.visible = false;
          const rec = { id: this.nextId++, x: d.x, y: d.groundY, z: d.z, tier: 'supply', kind: 'crate', opened: false, mesh: d.mesh };
          this.containers.push(rec);
          this.hash.insert(rec, d.x - 1.5, d.z - 1.5, d.x + 1.5, d.z + 1.5);
        }
        d.mesh.position.y = d.y;
      } else if (!d.opened && vfx && Math.random() < dt * 3.5) {
        vfx.spawnSmokePuff(d.x, d.y + 1.0, d.z, 1.4, 2.2, 0x38bdf8);
      }
    }

    // Subtle floating bob on ground pickups near camera
    for (let i = 0; i < Math.min(this.items.length, 400); i++) {
      const it = this.items[i];
      it.mesh.rotation.y = time * 1.1 + it.id;
    }
  }
}
