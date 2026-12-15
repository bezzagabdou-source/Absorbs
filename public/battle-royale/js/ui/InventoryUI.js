import { ITEMS } from '../data/ItemsData.js';
import { WEAPONS, ATTACHMENTS } from '../data/WeaponsData.js';
import { RARITY_LIST } from '../core/Constants.js';

/**
 * Interactive Tab Inventory UI with drag-and-drop quick transfers,
 * weapon & attachment inspection, backpack weight/slots meter, and ground loot list.
 */
export class InventoryUI {
  constructor(callbacks) {
    this.cb = callbacks; // { onPickup, onUseItem, onAttach, onDropItem }
    this.modal = document.getElementById('inventory-modal');
    this.equipEl = document.getElementById('inv-equipment');
    this.packEl = document.getElementById('inv-backpack');
    this.groundEl = document.getElementById('inv-ground');
    this.metaEl = document.getElementById('inv-meta');
    this.inspectEl = document.getElementById('inv-inspect');
    this.open = false;

    const closeBtn = document.getElementById('btn-close-inv');
    if (closeBtn) closeBtn.addEventListener('click', () => this.toggle(false));

    // Allow dropping items from ground onto backpack via HTML5 Drag & Drop
    if (this.packEl) {
      this.packEl.addEventListener('dragover', (e) => e.preventDefault());
      this.packEl.addEventListener('drop', (e) => {
        e.preventDefault();
        const raw = e.dataTransfer?.getData('text/plain');
        if (raw && raw.startsWith('ground:')) {
          const id = Number(raw.slice(7));
          if (this._lastGround) {
            const found = this._lastGround.find((g) => g.id === id);
            if (found && this.cb.onPickup) this.cb.onPickup(found.ref);
          }
        }
      });
    }
    this._lastGround = [];
  }

  toggle(forceState) {
    if (!this.modal) return false;
    this.open = forceState !== undefined ? forceState : !this.open;
    this.modal.classList.toggle('hidden', !this.open);
    return this.open;
  }

  render(inv, groundItems = []) {
    if (!this.open) return;
    this._lastGround = groundItems;

    if (this.metaEl) {
      this.metaEl.textContent = `Slots ${inv.backpack.length}/${inv.maxSlots} · Weight ${inv.getTotalWeight()} / ${inv.maxWeight} kg · Helmet L${inv.helmetLevel} · Pack L${inv.backpackLevel}`;
    }

    // Equipped weapons & attachments
    if (this.equipEl) {
      this.equipEl.innerHTML = inv.slots.map((s, idx) => {
        if (!s) return `<div class="inv-slot empty">Slot ${idx + 1} — Empty</div>`;
        const w = WEAPONS[s.weaponId];
        const rInfo = RARITY_LIST[Math.min(4, s.rarity || 0)];
        const atts = Object.values(s.attachments || {}).map((id) => ATTACHMENTS[id]?.name || id).join(', ');
        return `<div class="inv-slot ${idx === inv.activeSlot ? 'active' : ''}" style="border-color:${rInfo.color}">
          <strong>[${idx + 1}] ${w ? w.name : s.weaponId}</strong>
          <small>${w && w.category !== 'MELEE' ? `Mag: ${s.mag} | ${w.ammo}` : 'Melee'}</small>
          ${atts ? `<div class="inv-atts">${atts}</div>` : ''}
        </div>`;
      }).join('');
    }

    // Backpack grid slots
    if (this.packEl) {
      this.packEl.innerHTML = '';
      for (const b of inv.backpack) {
        const def = ITEMS[b.itemId];
        if (!def) continue;
        const rInfo = RARITY_LIST[Math.min(4, b.rarity ?? def.rarity ?? 0)];
        const card = document.createElement('div');
        card.className = 'inv-item';
        card.style.borderColor = rInfo.color;
        card.innerHTML = `<span class="inv-icon">${def.icon || '▪'}</span><span class="inv-name">${def.name}</span><span class="inv-cnt">x${b.count}</span>`;
        card.addEventListener('mouseenter', () => {
          if (this.inspectEl) this.inspectEl.textContent = `${def.name} — ${def.category.toUpperCase()} · ${def.weight || 0} kg`;
        });
        card.addEventListener('click', () => {
          if (def.category === 'med') this.cb.onUseItem(b.itemId);
          else if (def.category === 'attachment') this.cb.onAttach(b.itemId);
        });
        card.addEventListener('contextmenu', (e) => {
          e.preventDefault();
          this.cb.onDropItem(b.itemId);
        });
        this.packEl.appendChild(card);
      }
      if (inv.backpack.length === 0) {
        this.packEl.innerHTML = '<div class="inv-empty">Backpack empty — click or drag nearby loot</div>';
      }
    }

    // Ground items list around player
    if (this.groundEl) {
      this.groundEl.innerHTML = '';
      for (const g of groundItems) {
        const def = ITEMS[g.itemId];
        if (!def) continue;
        const rInfo = RARITY_LIST[Math.min(4, g.rarity ?? 0)];
        const row = document.createElement('div');
        row.className = 'inv-ground-row';
        row.draggable = true;
        row.style.borderLeftColor = rInfo.color;
        row.innerHTML = `<span>${def.icon || '▪'} ${def.name} ${g.count > 1 ? `x${g.count}` : ''}</span><small>${g.dist.toFixed(1)}m</small>`;
        row.addEventListener('dragstart', (e) => {
          e.dataTransfer?.setData('text/plain', `ground:${g.id}`);
        });
        row.addEventListener('click', () => this.cb.onPickup(g.ref));
        this.groundEl.appendChild(row);
      }
      if (groundItems.length === 0) {
        this.groundEl.innerHTML = '<div class="inv-empty">No loose loot nearby</div>';
      }
    }
  }
}
