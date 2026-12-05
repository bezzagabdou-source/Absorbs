/**
 * ALGER HOMTI — mission chain.
 *
 * A short, replayable story that tours the whole city: wake up in Bab El Oued,
 * coffee at the popular café, deliver a package through the Casbah stairs,
 * light the eternal flame at Maqam Echahid, then a free-ride finale along the
 * Corniche. Each beat triggers darija voice lines, objectives and rewards.
 */

import { audio } from '../audio/audio.js';
import { heightAt } from '../world/terrain.js';

const CHAIN = [
  {
    id: 'wake',
    title: 'استيقظ حمّو في باب الوادي',
    text: 'توجّه إلى مقهى «الفلاح» في ساحة باب الوادي',
    target: 'cafe',
    radius: 15,
    reward: 0,
    lines: [['حمّو', 'صباح الخير يا الدزاير… قهوة قبل كلش.'], ['حمّو', 'راني رايح لمقهى الفلاح، تلقاني ثمة.']],
    voice: 'صباح الخير يا الدزاير قهوة قبل كلش',
    onDone: (game) => {
      game.hud.toast('☕ قهوة على حساب الدار');
    },
  },
  {
    id: 'market',
    title: 'خُذ الطلبية من سوق الفلاح',
    text: 'سوق الفلاح — خُذ الصندوق من عند الحاج عمر',
    target: 'market',
    radius: 16,
    reward: 1500,
    lines: [['الحاج عمر', 'هاذ الصندوق لازم يوصل للقصبة، ما تتأخرش.'], ['حمّو', 'ماشي مشكل، راني نمشي.']],
    voice: 'هذا الصندوق لازم يوصل للقصبة',
  },
  {
    id: 'casbah',
    title: 'اصعد درج القصبة',
    text: 'اصعد درج القصبة ووصّل الصندوق إلى جامع المرابطين',
    target: 'mosque',
    radius: 16,
    reward: 2500,
    lines: [['حمّو', 'الدرج هذا يقتل… بصح القصبة تستاهل.'], ['الشيخ', 'بارك الله فيك يا وليدي.']],
    voice: 'الدرج هذا يقتل بصح القصبة تستاهل',
  },
  {
    id: 'maqam',
    title: 'اذهب إلى مقام الشهيد',
    text: 'توجّه إلى مقام الشهيد وأشعل الشعلة الأبدية',
    target: 'maqam',
    radius: 28,
    reward: 5000,
    lines: [['حمّو', 'مقام الشهيد… هنا نقف ونقول: تحيا الجزائر.'], ['حمّو', 'الشعلة تولّع، والقلب يتحرك.']],
    voice: 'تحيا الجزائر',
    onDone: (game) => {
      game.hud.say('الراوي', 'الشعلة ما تنطفيش. مثل الذاكرة.', 5200);
    },
  },
  {
    id: 'corniche',
    title: 'حرّق الكورنيش',
    text: 'اركب TMAX وجُب الكورنيش بسرعة — العالم المفتوح لك',
    target: 'corniche',
    radius: 40,
    reward: 3000,
    lines: [['حمّو', 'يا TMAX، ورّيني شحال تقدر.'], ['حمّو', 'بحر الجزائر… ما أحلاه.']],
    voice: 'بحر الجزائر ما أحلاه',
  },
  {
    id: 'free',
    title: 'الجزائر لك',
    text: 'استكشف: القصبة، الكورنيش، المقام، والسوق — بلا حدود',
    target: null,
    radius: 0,
    reward: 0,
    lines: [['حمّو', 'الجزائر العاصمة… همتي.']],
    voice: 'الجزائر العاصمة همتي',
    final: true,
  },
];

export class Missions {
  constructor(game) {
    this.game = game;
    this.index = 0;
    this.completed = [];
    this.timer = 0;
  }

  init() {
    this.reset();
  }

  reset() {
    this.index = 0;
    this.completed = [];
    this._apply();
  }

  get current() {
    return CHAIN[Math.min(this.index, CHAIN.length - 1)];
  }

  _apply() {
    const c = this.current;
    this.game.hud.setObjective(c.text);
    this.game.hud.setPrompt(null);
    // voice line on entry, slightly delayed so it lands with the HUD
    clearTimeout(this._voiceT);
    this._voiceT = setTimeout(() => {
      c.lines.forEach(([who, line], i) => {
        setTimeout(() => this.game.hud.say(who, line, 4200), i * 3600);
      });
      if (this.game.settings.voice && c.voice) audio.speak(c.voice, { mood: c.id === 'maqam' ? 'calm' : 'happy' });
    }, 900);
  }

  serialize() {
    return { index: this.index, completed: this.completed };
  }

  update(dt) {
    const c = this.current;
    if (!c || !c.target) return;
    const p = this.game.player;
    const target = this._targetPos(c.target);
    if (!target) return;
    const d = Math.hypot(p.position.x - target.x, p.position.z - target.z);
    // live distance readout in the objective
    this.timer += dt;
    if (this.timer > 0.6) {
      this.timer = 0;
      if (d < 400) {
        this.game.hud.setObjective(`${c.text} · ${Math.round(d)}م`);
      }
    }
    if (d < c.radius) this.complete();
  }

  _targetPos(id) {
    const g = this.game;
    switch (id) {
      case 'cafe':
        return g.world.cafeSpot;
      case 'market':
        return g.world.marketSpot;
      case 'mosque':
        return { x: g.world.mosqueSpot.x, z: g.world.mosqueSpot.z + 10 };
      case 'maqam':
        return { x: g.maqam.centre.x, z: g.maqam.centre.z + 20 };
      case 'corniche':
        return { x: 0, z: -112 };
      default:
        return null;
    }
  }

  complete() {
    const c = this.current;
    if (!c) return;
    this.completed.push(c.id);
    if (c.reward) {
      this.game.player.money += c.reward;
      audio.coin();
      this.game.hud.toast(`+${c.reward.toLocaleString('fr-FR')} دج`);
    }
    c.onDone?.(this.game);
    if (c.final) {
      this.game.hud.setObjective('العالم المفتوح — استمتع بالجزائر');
      return;
    }
    this.index++;
    setTimeout(() => this._apply(), 1200);
  }

  touchInteractable(it) {
    const g = this.game;
    if (it.kind === 'cafe') {
      g.hud.say('القهواجي', 'قهوة ولا أتاي يا خويا؟', 4200);
      if (g.settings.voice) audio.speak('قهوة ولا أتاي يا خويا', { mood: 'happy' });
      g.player.money += 200;
      audio.coin();
      if (this.current.id === 'wake') this.complete();
    } else if (it.kind === 'market') {
      g.hud.say('الحاج عمر', 'مرحبا بيك، شوف واش يلزمك.', 4200);
      if (g.settings.voice) audio.speak('مرحبا بيك شوف واش يلزمك', { mood: 'happy' });
      if (this.current.id === 'market') this.complete();
    } else if (it.kind === 'mosque') {
      g.hud.say('الشيخ', 'السلام عليكم، مرحبا فيك في الجامع.', 4600);
      if (g.settings.voice) audio.speak('السلام عليكم مرحبا فيك', { mood: 'calm' });
      if (this.current.id === 'casbah') this.complete();
    } else if (it.kind === 'maqam' || it.kind === 'memorial') {
      if (this.current.id === 'maqam') this.complete();
      else g.hud.say('الراوي', 'مقام الشهيد — ثلاثة نخيل من الإسمنت تحرس الذاكرة.', 5200);
      audio.distantCall();
    } else {
      g.hud.toast(it.label || 'تم');
    }
  }
}
