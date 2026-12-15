import { AMMO_TYPE, ARMOR_PER_PLATE, MAX_ARMOR_PLATES } from '../core/Constants.js';
import { ITEMS, AMMO_ITEM_BY_TYPE } from '../data/ItemsData.js';
import { WEAPONS } from '../data/WeaponsData.js';

/**
 * Player & actor inventory with backpack capacity/weight, weapon slots (primary 1/2, melee 3),
 * ammo reserves per caliber, armor plates, helmet mitigation, gas mask durability,
 * healing/plating channel timers (interrupted on taking damage!), and attachment equipping.
 */
export class InventorySystem {
  constructor() {
    this.slots = [null, null, { weaponId: 'knife', mag: 0, rarity: 0, attachments: {}, fireMode: 'semi' }];
    this.activeSlot = 0;
    this.ammo = {
      [AMMO_TYPE.AR_556]: 90,
      [AMMO_TYPE.AR_762]: 60,
      [AMMO_TYPE.SMG_9MM]: 90,
      [AMMO_TYPE.SMG_45]: 45,
      [AMMO_TYPE.SNIPER_338]: 15,
      [AMMO_TYPE.SHOTGUN_12G]: 18,
      [AMMO_TYPE.ROCKET]: 0,
    };
    this.throwables = { frag: 2, smoke: 1, flashbang: 1, stun: 0, molotov: 0 };
    this.activeThrowable = 'frag';
    this.backpack = []; // Array of { itemId, count, rarity }
    this.maxSlots = 12;
    this.maxWeight = 32;
    this.backpackLevel = 1;
    this.helmetLevel = 0;
    this.helmetReduction = 0;
    this.gasMaskDurability = 0;
    this.cash = 500;
    this.armorPlatesSpare = 2;

    // Active use channel (bandage / medkit / adrenaline / armor plate)
    this.channel = null; // { kind: 'med'|'plate', itemId?, timeLeft, duration, heal? }
  }

  getActiveWeapon() {
    return this.slots[this.activeSlot] || null;
  }

  getAmmo(ammoType) {
    return this.ammo[ammoType] || 0;
  }

  consumeAmmo(ammoType, amount) {
    const have = this.ammo[ammoType] || 0;
    const take = Math.min(have, amount);
    this.ammo[ammoType] = have - take;
    return take;
  }

  getTotalWeight() {
    let w = 0;
    for (const s of this.slots) {
      if (s && WEAPONS[s.weaponId]) w += WEAPONS[s.weaponId].weight || 0;
    }
    for (const b of this.backpack) {
      const def = ITEMS[b.itemId];
      if (def) w += (def.weight || 0) * b.count;
    }
    return Math.round(w * 10) / 10;
  }

  countItem(itemId) {
    let total = 0;
    for (const b of this.backpack) {
      if (b.itemId === itemId) total += b.count;
    }
    return total;
  }

  removeItem(itemId, count = 1) {
    let left = count;
    for (let i = this.backpack.length - 1; i >= 0 && left > 0; i--) {
      if (this.backpack[i].itemId !== itemId) continue;
      const take = Math.min(left, this.backpack[i].count);
      this.backpack[i].count -= take;
      left -= take;
      if (this.backpack[i].count <= 0) this.backpack.splice(i, 1);
    }
    return count - left;
  }

  addToBackpack(itemId, count = 1, rarity = 0) {
    const def = ITEMS[itemId];
    if (!def) return false;
    // Try stacking
    for (const b of this.backpack) {
      if (b.itemId === itemId && b.count < (def.maxStack || 1)) {
        const space = (def.maxStack || 1) - b.count;
        const add = Math.min(space, count);
        b.count += add;
        count -= add;
        if (count <= 0) return true;
      }
    }
    if (this.backpack.length >= this.maxSlots) return false;
    this.backpack.push({ itemId, count, rarity });
    return true;
  }

  /**
   * Picks up a world loot item directly into weapon slot, ammo pool, gear, or backpack.
   */
  pickupLoot(entry, autoEquip = true) {
    const def = ITEMS[entry.itemId];
    if (!def) return { ok: false };

    if (def.category === 'cash') {
      this.cash += (def.value || 500) * (entry.count || 1);
      return { ok: true, msg: `+$${(def.value || 500) * (entry.count || 1)}` };
    }
    if (def.category === 'ammo') {
      this.ammo[def.ammoType] = (this.ammo[def.ammoType] || 0) + (entry.count || def.count || 30);
      return { ok: true, msg: `+${entry.count || def.count} ${def.ammoType}` };
    }
    if (def.category === 'throwable') {
      this.throwables[entry.itemId] = Math.min(4, (this.throwables[entry.itemId] || 0) + (entry.count || 1));
      return { ok: true, msg: `+${entry.count || 1} ${def.name}` };
    }
    if (entry.itemId === 'armor_plate') {
      this.armorPlatesSpare = Math.min(8, this.armorPlatesSpare + (entry.count || 1));
      return { ok: true, msg: `+${entry.count || 1} Armor Plate` };
    }
    if (def.category === 'helmet') {
      if (def.level > this.helmetLevel) {
        this.helmetLevel = def.level;
        this.helmetReduction = def.hsReduction;
        return { ok: true, msg: def.name };
      }
      return { ok: false, msg: 'Better helmet equipped' };
    }
    if (def.category === 'backpack') {
      if (def.level > this.backpackLevel) {
        this.backpackLevel = def.level;
        this.maxSlots = def.slots;
        this.maxWeight = def.maxWeight;
        return { ok: true, msg: def.name };
      }
      return { ok: false, msg: 'Better pack equipped' };
    }
    if (entry.itemId === 'gas_mask') {
      this.gasMaskDurability = def.durability || 18;
      return { ok: true, msg: 'Gas Mask Equipped' };
    }
    if (def.category === 'weapon') {
      const wDef = WEAPONS[entry.weaponId || def.weaponId];
      if (!wDef) return { ok: false };
      const wObj = {
        weaponId: wDef.id,
        mag: entry.mag ?? wDef.magSize,
        rarity: entry.rarity ?? 0,
        attachments: { ...(wDef.defaultAttachments || {}), ...(entry.attachments || {}) },
        fireMode: wDef.fireModes ? wDef.fireModes[0] : 'semi',
      };
      if (!this.slots[0]) {
        this.slots[0] = wObj;
        if (autoEquip) this.activeSlot = 0;
        return { ok: true, msg: wDef.name, weaponChanged: true };
      }
      if (!this.slots[1]) {
        this.slots[1] = wObj;
        if (autoEquip && this.activeSlot === 2) this.activeSlot = 1;
        return { ok: true, msg: wDef.name, weaponChanged: true };
      }
      // Replace currently held firearm
      const repSlot = this.activeSlot < 2 ? this.activeSlot : 0;
      const dropped = this.slots[repSlot];
      this.slots[repSlot] = wObj;
      return { ok: true, msg: wDef.name, weaponChanged: true, dropped };
    }
    if (def.category === 'attachment') {
      // Auto-attach if compatible with held firearm
      const held = this.getActiveWeapon();
      const wDef = held ? WEAPONS[held.weaponId] : null;
      if (held && wDef && wDef.compatibleSlots?.includes(def.slot)) {
        held.attachments = held.attachments || {};
        held.attachments[def.slot] = def.attachmentId;
        return { ok: true, msg: `Attached ${def.name}`, weaponChanged: true };
      }
      const added = this.addToBackpack(entry.itemId, 1, entry.rarity || 0);
      return { ok: added, msg: def.name };
    }

    const ok = this.addToBackpack(entry.itemId, entry.count || 1, entry.rarity || 0);
    return { ok, msg: ok ? def.name : 'Backpack full' };
  }

  /**
   * Equips an attachment from the backpack onto the active weapon.
   */
  attachFromBackpack(itemId) {
    const def = ITEMS[itemId];
    const held = this.getActiveWeapon();
    if (!def || def.category !== 'attachment' || !held) return false;
    const wDef = WEAPONS[held.weaponId];
    if (!wDef || !wDef.compatibleSlots?.includes(def.slot)) return false;
    if (this.removeItem(itemId, 1) > 0) {
      held.attachments = held.attachments || {};
      held.attachments[def.slot] = def.attachmentId;
      return true;
    }
    return false;
  }

  startArmorPlate(actor) {
    if (this.channel || this.armorPlatesSpare <= 0) return false;
    if (actor.armor >= MAX_ARMOR_PLATES * ARMOR_PER_PLATE) return false;
    this.channel = { kind: 'plate', timeLeft: 1.6, duration: 1.6 };
    return true;
  }

  startHeal(actor, preferredId = null) {
    if (this.channel || actor.hp >= actor.maxHp) return false;
    const order = preferredId ? [preferredId] : ['medkit', 'adrenaline', 'bandage'];
    for (const id of order) {
      if (this.countItem(id) > 0) {
        const def = ITEMS[id];
        this.channel = { kind: 'med', itemId: id, timeLeft: def.useTime || 2.5, duration: def.useTime || 2.5, heal: def.heal || 30 };
        return true;
      }
    }
    return false;
  }

  interruptChannel() {
    this.channel = null;
  }

  updateChannel(dt, actor) {
    if (!this.channel) return null;
    this.channel.timeLeft -= dt;
    if (this.channel.timeLeft <= 0) {
      const done = this.channel;
      this.channel = null;
      if (done.kind === 'plate') {
        this.armorPlatesSpare = Math.max(0, this.armorPlatesSpare - 1);
        actor.armor = Math.min(MAX_ARMOR_PLATES * ARMOR_PER_PLATE, actor.armor + ARMOR_PER_PLATE);
        return 'plate_done';
      }
      if (done.kind === 'med' && this.removeItem(done.itemId, 1) > 0) {
        actor.hp = Math.min(actor.maxHp, actor.hp + done.heal);
        return 'heal_done';
      }
    }
    return null;
  }

  refillAllAmmo() {
    this.ammo[AMMO_TYPE.AR_556] = 240;
    this.ammo[AMMO_TYPE.AR_762] = 210;
    this.ammo[AMMO_TYPE.SMG_9MM] = 280;
    this.ammo[AMMO_TYPE.SMG_45] = 180;
    this.ammo[AMMO_TYPE.SNIPER_338] = 50;
    this.ammo[AMMO_TYPE.SHOTGUN_12G] = 64;
    this.ammo[AMMO_TYPE.ROCKET] = 4;
  }

  getAmmoItemIdFor(weaponId) {
    const w = WEAPONS[weaponId];
    return w ? AMMO_ITEM_BY_TYPE[w.ammo] : null;
  }
}
