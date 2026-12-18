import { clamp } from './utils.js';

const COMMENTARY = {
  dz: {
    locale: 'ar-DZ', rate: 1.08, pitch: 1.02,
    kickoff: ['يلا بسم الله، الماتش بدا!', 'الكورة وسط الشارع، شوفو هاد اللعيبة!'],
    goal: ['GOOOOL! هدف في الحومة!', 'هدف! الدار كاملة تسمع هاد الصياح!'],
    save: ['آه! الحارس طيّرها بأطراف صباطو!', 'تصدي كبير، والكورة بقيت حية!'],
    post: ['القائم! يا حسرة، قريبة برك!', 'الخشبة قالت لا اليوم!'],
    foul: ['خطأ! الحكم صافر، شويا من الضغط!', 'تدخل قوي، لازم يتحسب هاد الشي!'],
    fulltime: ['صافرة النهاية! ماتش كبير في الحومة!', 'انتهى الماتش، والتعب يستاهل!'],
  },
  ar: {
    locale: 'ar-SA', rate: 1.0, pitch: 0.96,
    kickoff: ['بدأت المباراة، والكرة في وسط الملعب.', 'انطلقت المواجهة، فلنتابع هذه الهجمة.'],
    goal: ['هدف! هدف رائع في دقيقة ممتعة!', 'دخلت الكرة الشباك، يا لها من لحظة!'],
    save: ['تصدى الحارس ببراعة!', 'حارس المرمى يبعد الخطر!'],
    post: ['قريبة جدًا! الكرة تصطدم بالقائم!', 'العارضة تحرم صاحب التسديدة!'],
    foul: ['احتسب الحكم خطأً على التدخل.', 'تدخل قوي ويوقف الحكم اللعب.'],
    fulltime: ['أطلق الحكم صافرة نهاية المباراة.', 'انتهت المباراة، أحسنت أيها اللاعبين.'],
  },
  fr: {
    locale: 'fr-FR', rate: 1.04, pitch: 0.98,
    kickoff: ['Le match commence, le ballon est au centre.', 'C’est parti pour cette rencontre de quartier!'],
    goal: ['But! Quel moment pour le quartier!', 'Le ballon au fond des filets, quel but!'],
    save: ['Quel arrêt du gardien!', 'Le gardien repousse le danger!'],
    post: ['Le poteau! Si proche!', 'La transversale refuse le but!'],
    foul: ['Faute sifflée par l’arbitre.', 'Tacle appuyé, le jeu est arrêté.'],
    fulltime: ['Coup de sifflet final!', 'Le match est terminé, bien joué!'],
  },
  en: {
    locale: 'en-US', rate: 1.03, pitch: 0.96,
    kickoff: ['We are underway in the neighbourhood!', 'The match is on, ball at the centre.'],
    goal: ['GOOOL! The street erupts!', 'It is in! What a street-football moment!'],
    save: ['Superb save by the keeper!', 'The goalkeeper keeps it out!'],
    post: ['Off the post! Inches away!', 'The crossbar says no!'],
    foul: ['The referee awards a free kick.', 'A strong tackle and the whistle goes.'],
    fulltime: ['The final whistle!', 'Full time, well played everyone.'],
  },
  es: {
    locale: 'es-ES', rate: 1.04, pitch: 1.0,
    kickoff: ['¡Comienza el partido en el barrio!', 'Balón en el centro, vamos a jugar.'],
    goal: ['¡GOOOL! ¡Se arma la fiesta en la calle!', '¡Dentro! ¡Qué golazo del barrio!'],
    save: ['¡Gran parada del portero!', '¡El guardameta evita el gol!'],
    post: ['¡Al poste! ¡Por muy poco!', '¡El larguero lo evita!'],
    foul: ['Falta pitada por el árbitro.', 'Entrada fuerte y se detiene el juego.'],
    fulltime: ['¡Suena el silbato final!', 'Termina el partido, bien jugado.'],
  },
};

/** Original Web Audio effects + optional on-device speech, never recorded pundits. */
export class AudioManager {
  constructor(settings, onCaption = () => {}) {
    this.settings = settings;
    this.onCaption = onCaption;
    this.context = null;
    this.master = null;
    this.effects = null;
    this.crowdGain = null;
    this.crowdSource = null;
    this.lastCommentary = 0;
    this.lastPhrase = '';
    this.voice = null;
  }

  async unlock() {
    if (!this.context) {
      const AudioContext = window.AudioContext || window.webkitAudioContext;
      if (!AudioContext) return;
      this.context = new AudioContext();
      this.master = this.context.createGain();
      this.effects = this.context.createGain();
      this.crowdGain = this.context.createGain();
      this.master.gain.value = this.settings.sound;
      this.effects.gain.value = 0.85;
      this.crowdGain.gain.value = this.settings.crowd * 0.055;
      this.effects.connect(this.master);
      this.crowdGain.connect(this.master);
      this.master.connect(this.context.destination);
      this._startCrowd();
    }
    if (this.context.state === 'suspended') await this.context.resume();
  }

  setSettings(settings) {
    this.settings = settings;
    if (!this.context) return;
    this.master.gain.setTargetAtTime(settings.sound, this.context.currentTime, 0.03);
    this.crowdGain.gain.setTargetAtTime(settings.crowd * 0.055, this.context.currentTime, 0.08);
  }

  _startCrowd() {
    const length = this.context.sampleRate * 3;
    const buffer = this.context.createBuffer(2, length, this.context.sampleRate);
    for (let channel = 0; channel < 2; channel += 1) {
      const data = buffer.getChannelData(channel);
      let smooth = 0;
      for (let i = 0; i < length; i += 1) {
        smooth = smooth * 0.86 + (Math.random() * 2 - 1) * 0.14;
        data[i] = smooth * (0.65 + Math.sin(i / this.context.sampleRate * 2.1) * 0.18);
      }
    }
    const source = this.context.createBufferSource();
    source.buffer = buffer; source.loop = true;
    const filter = this.context.createBiquadFilter();
    filter.type = 'bandpass'; filter.frequency.value = 520; filter.Q.value = 0.42;
    source.connect(filter); filter.connect(this.crowdGain); source.start();
    this.crowdSource = source;
  }

  _tone(frequency, duration, gain = 0.15, type = 'sine', endFrequency = null, delay = 0) {
    if (!this.context || this.settings.sound <= 0) return;
    const now = this.context.currentTime + delay;
    const oscillator = this.context.createOscillator();
    const envelope = this.context.createGain();
    oscillator.type = type;
    oscillator.frequency.setValueAtTime(frequency, now);
    if (endFrequency) oscillator.frequency.exponentialRampToValueAtTime(Math.max(20, endFrequency), now + duration);
    envelope.gain.setValueAtTime(0.0001, now);
    envelope.gain.exponentialRampToValueAtTime(gain, now + Math.min(0.015, duration * 0.2));
    envelope.gain.exponentialRampToValueAtTime(0.0001, now + duration);
    oscillator.connect(envelope); envelope.connect(this.effects);
    oscillator.start(now); oscillator.stop(now + duration + 0.02);
  }

  _noise(duration = 0.12, gain = 0.14, frequency = 900) {
    if (!this.context || this.settings.sound <= 0) return;
    const length = Math.ceil(this.context.sampleRate * duration);
    const buffer = this.context.createBuffer(1, length, this.context.sampleRate);
    const data = buffer.getChannelData(0);
    for (let i = 0; i < length; i += 1) data[i] = (Math.random() * 2 - 1) * (1 - i / length);
    const source = this.context.createBufferSource(); source.buffer = buffer;
    const filter = this.context.createBiquadFilter(); filter.type = 'lowpass'; filter.frequency.value = frequency;
    const envelope = this.context.createGain(); envelope.gain.value = gain;
    source.connect(filter); filter.connect(envelope); envelope.connect(this.effects); source.start();
  }

  play(name, strength = 1) {
    const value = clamp(strength, 0.1, 2);
    if (name === 'click') { this._tone(620, 0.055, 0.07, 'sine', 840); return; }
    if (name === 'kick' || name === 'touch') { this._noise(name === 'touch' ? 0.045 : 0.09, 0.11 * value, 620); this._tone(115, 0.08, 0.12 * value, 'sine', 62); return; }
    if (name === 'post') { this._tone(780, 0.42, 0.2, 'triangle', 410); this._tone(1240, 0.24, 0.08, 'sine', 690); return; }
    if (name === 'whistle' || name === 'foul' || name === 'fulltime') {
      this._tone(2100, name === 'fulltime' ? 0.65 : 0.28, 0.09, 'sine', 2500);
      this._tone(2650, name === 'fulltime' ? 0.62 : 0.25, 0.045, 'sine', 2300, 0.025); return;
    }
    if (name === 'save' || name === 'tackle') { this._noise(0.14, 0.16 * value, 1100); this._tone(150, 0.1, 0.08, 'triangle', 90); return; }
    if (name === 'goal') {
      this._noise(1.5, 0.22, 1500);
      [392, 523, 659, 784].forEach((frequency, index) => this._tone(frequency, 0.5, 0.10, 'triangle', frequency * 1.01, index * 0.09));
      if (this.crowdGain && this.context) {
        const now = this.context.currentTime;
        this.crowdGain.gain.cancelScheduledValues(now);
        this.crowdGain.gain.setValueAtTime(this.settings.crowd * 0.055, now);
        this.crowdGain.gain.linearRampToValueAtTime(this.settings.crowd * 0.22, now + 0.35);
        this.crowdGain.gain.setTargetAtTime(this.settings.crowd * 0.055, now + 2.4, 0.8);
      }
    }
  }

  commentary(kind, language = 'dz', variables = {}) {
    if (!this.settings.commentary || !('speechSynthesis' in window)) return;
    const now = performance.now();
    const priority = kind === 'goal' || kind === 'fulltime';
    if (!priority && now - this.lastCommentary < 4200) return;
    const pack = COMMENTARY[language] || COMMENTARY.dz;
    const phrases = pack[kind];
    if (!phrases?.length) return;
    let phrase = phrases[Math.floor(Math.random() * phrases.length)];
    if (phrase === this.lastPhrase && phrases.length > 1) phrase = phrases[(phrases.indexOf(phrase) + 1) % phrases.length];
    for (const [key, value] of Object.entries(variables)) phrase = phrase.replaceAll(`{${key}}`, String(value));
    if (kind === 'goal' && variables.name && !phrase.includes(variables.name)) phrase += ` — ${variables.name}`;
    this.lastPhrase = phrase;
    this.lastCommentary = now;
    window.speechSynthesis.cancel();
    const utterance = new SpeechSynthesisUtterance(phrase);
    utterance.lang = pack.locale;
    utterance.rate = pack.rate;
    utterance.pitch = pack.pitch;
    utterance.volume = clamp(this.settings.sound, 0, 1);
    const voices = window.speechSynthesis.getVoices();
    const exact = voices.find((voice) => voice.lang.replace('_', '-').toLowerCase() === pack.locale.toLowerCase());
    const fallback = voices.find((voice) => voice.lang.toLowerCase().startsWith(pack.locale.slice(0, 2).toLowerCase()));
    if (exact || fallback) utterance.voice = exact || fallback;
    utterance.onstart = () => {
      this.onCaption(phrase);
      if (this.crowdGain && this.context) this.crowdGain.gain.setTargetAtTime(this.settings.crowd * 0.018, this.context.currentTime, 0.08);
    };
    utterance.onend = () => {
      if (this.crowdGain && this.context) this.crowdGain.gain.setTargetAtTime(this.settings.crowd * 0.055, this.context.currentTime, 0.25);
    };
    window.speechSynthesis.speak(utterance);
  }

  haptic(pattern = 18) {
    if (this.settings.haptics && navigator.vibrate) navigator.vibrate(pattern);
  }
}
