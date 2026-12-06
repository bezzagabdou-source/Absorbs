package dz.elbahdja.algiers;

import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.content.res.AssetManager;
import android.media.AudioAttributes;
import android.media.MediaPlayer;
import android.media.SoundPool;
import android.util.Log;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

/**
 * El Bahdja v3.0.0 Native Android Complete Real Human Audio Engine.
 *
 * STRICTLY ZERO Google TTS — 100% real recorded human Algerian voices,
 * real Algerian meme clips, real human Algerian Adhan (manual + smooth mosque proximity),
 * real coastal city street ambience, real internet gunshot/drift/horn SFX, and
 * continuous RPM-modulated SoundPool engine loops.
 */
public final class AlgiersAudioManager {
    private static final String TAG = "ElBahdjaAudio";

    public interface SubtitleListener {
        void onSubtitle(String arabic, String latin, boolean isMeme, long durationMs);
    }

    public static final class MemeItem {
        public final String labelAr;
        public final String latin;
        public final String assetFile; // inside assets/audio/human/

        public MemeItem(String labelAr, String latin, String assetFile) {
            this.labelAr = labelAr;
            this.latin = latin;
            this.assetFile = assetFile;
        }
    }

    // 18 Curated Clean Real Human Algerian Voice & Meme Clips (downloaded from internet during APK build)
    public static final MemeItem[] ALGERIAN_MEMES = new MemeItem[]{
        new MemeItem("👋 السلام عليكم بعدا هي لولة",     "Salam alikoum baada hiya loula!",   "voice_greet.ogg"),
        new MemeItem("🇩🇿 مرحبا بيك في البهجة!",         "Marhba bik fi El Bahdja 16!",       "voice_marhba.ogg"),
        new MemeItem("🏃 أهرب أطاهر أهرب!",              "Ahrab a Tahar ahrab!",              "voice_ahrab.ogg"),
        new MemeItem("🚗 يا سامير يهديك ربي!",           "Ya Samir yahdik Rabbi!",            "voice_samir.ogg"),
        new MemeItem("😱 ياهااااه!",                      "Yahaaaah!",                         "voice_yahah.ogg"),
        new MemeItem("🤨 شاكدير شاكدير؟",                "Chakedir chakedir?",                "voice_chakedir.ogg"),
        new MemeItem("🚪 اخرج اخرج!",                    "Okhroj okhroj!",                    "voice_okhroj.ogg"),
        new MemeItem("⚡ قيو 9iw!",                       "9iw! Algiers classic!",             "voice_qiw.ogg"),
        new MemeItem("👟 ستينقو الريبوك!",               "Stingo el Reebok!",                 "voice_reebok.ogg"),
        new MemeItem("🤷 هذا مالو هذا؟",                 "Hada malou hada?",                  "voice_malo.ogg"),
        new MemeItem("📱 تا شكون دخلني لهاد لقروب؟",     "Chkoune dakhalni l had el group?",  "voice_group.ogg"),
        new MemeItem("🤲 لا إله إلا الله!",              "La ilaha illa Allah!",              "voice_lailaha.ogg"),
        new MemeItem("🔥 الضربة المغمسة في الزيت!",      "Ed-darba el mghamsa fi ez-zit!",    "voice_darba.ogg"),
        new MemeItem("💥 أياياي!",                        "Ayayay!",                           "voice_ayayay.ogg"),
        new MemeItem("📚 علاش ماقريتيش؟",                "Alach ma qritich?",                 "voice_maqritich.ogg"),
        new MemeItem("🤥 Arrête mentir!",                 "Arrete mentir ya kho!",             "voice_mentir.ogg"),
        new MemeItem("🎮 العب لي بيه!",                  "L3ab li bih!",                      "voice_l3ab.ogg"),
        new MemeItem("🚬 500 Cigarettes!",                "500 cigarettes!",                   "voice_cigs.ogg"),
        new MemeItem("🏎️ سامير كسّرت الطوموبيل!",         "Samir you're breaking the car!",    "voice_samir_car.ogg"),
        new MemeItem("🎤 ديدين!",                         "Didine Canon 16!",                  "voice_didine.ogg"),
    };

    private static final class VoiceEntry {
        final String ar;
        final String lat;
        final String[] preferredFiles; // tried in order inside assets/audio/human/
        VoiceEntry(String ar, String lat, String... files) {
            this.ar = ar;
            this.lat = lat;
            this.preferredFiles = files;
        }
    }

    private final Context ctx;
    private final AssetManager assets;
    private final SubtitleListener subListener;
    private final SoundPool soundPool;
    private final Object playerLock = new Object();

    // Inventory of verified bundled human clips inside assets/audio/human/
    private final Set<String> availableHuman = new HashSet<>();
    private final List<String> availableHumanList = new ArrayList<>();
    private final Set<String> availableRealSfx = new HashSet<>();
    private final Map<Integer, VoiceEntry> voiceMap = new HashMap<>();

    // SoundPool sample IDs
    private int sfxLighter, sfxInhale, sfxExhale, sfxKrondariClick, sfxKrondariSlash;
    private int sfxPistolShot, sfxPistolReload, sfxCasing, sfxHorn, sfxTmaxBeep;
    private int sfxTmaxIdle, sfxCarSedan, sfxCarGti, sfxTireScreech, sfxVoicePing, sfxMemePing;

    // Active continuous SoundPool engine & tire streams
    private int tmaxStreamId = 0;
    private int carStreamId = 0;
    private int gtiStreamId = 0;
    private int tireStreamId = 0;
    private boolean loopsStarted = false;

    // Real recorded streaming MediaPlayers (city ambience, real human Algerian Adhan, active voice/meme)
    private MediaPlayer ambPlayer;
    private MediaPlayer adhanPlayer;
    private MediaPlayer voicePlayer;

    private volatile boolean muted = false;
    private volatile boolean adhanPlayingCall = false;
    private volatile float volMaster   = 1.0f;
    private volatile float volEngine   = 0.85f;
    private volatile float volVoice    = 0.95f;
    private volatile float volAdhan    = 0.92f;
    private volatile float volAmbience = 0.70f;

    public void setMasterVolume(float v)   { volMaster   = Math.max(0f, Math.min(1f, v)); }
    public void setEngineVolume(float v)   { volEngine   = Math.max(0f, Math.min(1f, v)); }
    public void setVoiceVolume(float v)    { volVoice    = Math.max(0f, Math.min(1f, v)); }
    public void setAdhanVolume(float v)    { volAdhan    = Math.max(0f, Math.min(1f, v)); }
    public void setAmbienceVolume(float v) { volAmbience = Math.max(0f, Math.min(1f, v)); }
    public boolean isAdhanPlaying()        { return adhanPlayingCall; }

    /** Strict religious respect: immediately silence ALL voices, memes, singing & city ambience while Adhan plays! */
    private void enforceHardAdhanSilence() {
        synchronized (playerLock) {
            releaseVoicePlayerLocked();
        }
        if (ambPlayer != null) {
            try {
                ambPlayer.setVolume(0f, 0f);
                if (ambPlayer.isPlaying()) ambPlayer.pause();
            } catch (Throwable ignored) {}
        }
    }
    private volatile long adhanLastFinishedMs = 0L;
    private static final long ADHAN_PAUSE_BETWEEN_CALLS_MS = 28_000L;
    private volatile boolean paused = false;
    private volatile boolean manualAdhanActive = false;
    private int nextMemeIdx = 0;
    private int fallbackCycle = 0;
    private long lastVoiceMs = 0L;

    public AlgiersAudioManager(Context context, SubtitleListener listener) {
        this.ctx = context.getApplicationContext();
        this.assets = this.ctx.getAssets();
        this.subListener = listener;

        AudioAttributes attrs = new AudioAttributes.Builder()
                .setUsage(AudioAttributes.USAGE_GAME)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                .build();
        this.soundPool = new SoundPool.Builder()
                .setMaxStreams(14)
                .setAudioAttributes(attrs)
                .build();

        scanBundledRealAudio();
        initVoiceMappings();
        loadSfxBank();
        initAmbientAndAdhanPlayers();
    }

    private void scanBundledRealAudio() {
        try {
            String[] hFiles = assets.list("audio/human");
            if (hFiles != null) {
                for (String f : hFiles) {
                    if (f.endsWith(".ogg") || f.endsWith(".mp3") || f.endsWith(".wav")) {
                        availableHuman.add(f);
                        if (f.startsWith("voice_")) {
                            availableHumanList.add(f);
                        }
                    }
                }
            }
        } catch (Throwable ignored) {}

        try {
            String[] rFiles = assets.list("audio/sfx_real");
            if (rFiles != null) {
                for (String f : rFiles) {
                    availableRealSfx.add(f);
                }
            }
        } catch (Throwable ignored) {}

        Log.i(TAG, "Real human audio inventory: " + availableHuman.size()
                + " human clips (" + availableHumanList.size() + " voices/memes), "
                + availableRealSfx.size() + " real SFX — ZERO Google TTS!");
    }

    private void initVoiceMappings() {
        voiceMap.put(NativeBridge.AE_VOICE_START, new VoiceEntry(
                "السلام عليكم! مرحبا بيك في البهجة 16 · الجزائر العاصمة",
                "Salam alikoum! Marhba bik fi El Bahdja 16!",
                "voice_greet.ogg", "voice_marhba.ogg", "voice_salam.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_MAQAM, new VoiceEntry(
                "مرحبا بيك في رياض الفتح ومقام الشهيد!",
                "Marhba bik fi Riadh El Feth & Maqam Echahid!",
                "voice_marhba.ogg", "voice_yahah.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_MOSQUE, new VoiceEntry(
                "لا إله إلا الله — مسجد البهجة والأذان الجزائري",
                "La ilaha illa Allah — Algiers Mosque serenity",
                "voice_lailaha.ogg", "voice_salam.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_CASBAH, new VoiceEntry(
                "ياهاه! مرحبا بيك في القصبة العتيقة وجامع كتشاوة",
                "Yahah! Historic Casbah & Ketchaoua 23 steps!",
                "voice_yahah.ogg", "voice_marhba.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_CAFE, new VoiceEntry(
                "سلام عليكم! قهوة البهجة في بلكور وحومة بلوزداد",
                "Salam! Cafe El Bahdja in Belcourt / Belouizdad",
                "voice_salam.ogg", "voice_greet.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_MOUNT_TMAX, new VoiceEntry(
                "العب لي بيه! TMAX 560 جاهز للطريق",
                "L3ab li bih! Yamaha TMAX 560 ready!",
                "voice_l3ab.ogg", "voice_reebok.ogg", "voice_didine.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_WHEELIE, new VoiceEntry(
                "أهرب أطاهر! كابراج نقي بالـ TMAX!",
                "Ahrab a Tahar! Clean TMAX wheelie!",
                "voice_ahrab.ogg", "voice_yahah.ogg", "voice_qiw.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_FAST_TMAX, new VoiceEntry(
                "قيو 9iw! السرعة القصوى في شوارع العاصمة!",
                "9iw! Full throttle on Algiers boulevard!",
                "voice_qiw.ogg", "voice_ahrab.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_ENTER_CAR, new VoiceEntry(
                "ستينقو! ركبت في السيارة · لوحة ولاية 16",
                "Stingo! Driving Wilaya 16 Algiers car!",
                "voice_reebok.ogg", "voice_l3ab.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_CRASH, new VoiceEntry(
                "يا سامير يهديك ربي! ضربت الحاجز!",
                "Ya Samir yahdik Rabbi! Barrier impact!",
                "voice_samir.ogg", "voice_samir_car.ogg", "voice_ayayay.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_SMOKE, new VoiceEntry(
                "500 Cigarettes — شعلت قارو، دخان 3D حيّ!",
                "500 Cigarettes — lit up with live 3D smoke!",
                "voice_cigs.ogg", "voice_yahah.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_EXHALE, new VoiceEntry(
                "تريّح في البهجة مع نسمة البحر...",
                "Relaxing with the Algiers Bay breeze...",
                "voice_yahah.ogg", "voice_lailaha.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_KRONDARI, new VoiceEntry(
                "الضربة المغمسة في الزيت! كرونداري مفتوح (3 تكات)",
                "Krondari ratchet folder locked open (3 clicks)!",
                "voice_darba.ogg", "voice_chakedir.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_PISTOL, new VoiceEntry(
                "شاكدير شاكدير! مسدس 9mm جاهز",
                "Chakedir! 9mm tactical sidearm ready!",
                "voice_chakedir.ogg", "voice_okhroj.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_RELOAD, new VoiceEntry(
                "اخرج اخرج! إعادة التعمير 15/15",
                "Okhroj! Magazine reloaded 15/15!",
                "voice_okhroj.ogg", "voice_l3ab.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_HONK_REACT, new VoiceEntry(
                "هذا مالو هذا؟ افتح الطريق خو!",
                "Hada malou hada? Make way brother!",
                "voice_malo.ogg", "voice_samir.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_GREET, new VoiceEntry(
                "السلام عليكم خو! واش راك لباس؟",
                "Salam alikoum kho! Wach rak labas?",
                "voice_greet.ogg", "voice_salam.ogg", "voice_marhba.ogg"));
        voiceMap.put(NativeBridge.AE_VOICE_HAMMA, new VoiceEntry(
                "مرحبا بيك في حديقة التجارب بالحامة وخليج الجزائر!",
                "Welcome to Jardin d'Essai El Hamma & Algiers Bay!",
                "voice_marhba.ogg", "voice_lailaha.ogg"));
    }

    private int loadSoundPreferred(String realName, String fallbackName) {
        if (realName != null && availableRealSfx.contains(realName)) {
            int id = loadAssetSound("audio/sfx_real/" + realName);
            if (id != 0) return id;
        }
        return loadAssetSound("audio/" + fallbackName);
    }

    private int loadAssetSound(String path) {
        try (AssetFileDescriptor afd = assets.openFd(path)) {
            return soundPool.load(afd, 1);
        } catch (Throwable t) {
            return 0;
        }
    }

    private void loadSfxBank() {
        sfxLighter       = loadAssetSound("audio/sfx_lighter_flick.wav");
        sfxInhale        = loadAssetSound("audio/sfx_smoke_inhale.wav");
        sfxExhale        = loadAssetSound("audio/sfx_smoke_exhale.wav");
        sfxKrondariClick = loadAssetSound("audio/sfx_krondari_ratchet.wav");
        sfxKrondariSlash = loadAssetSound("audio/sfx_krondari_slash.wav");
        // Prefer REAL internet-recorded gunshot, horn, and tire drift whenever bundled!
        sfxPistolShot    = loadSoundPreferred("pistol_shot_real.wav", "sfx_pistol_shot.wav");
        sfxPistolReload  = loadAssetSound("audio/sfx_pistol_reload.wav");
        sfxCasing        = loadAssetSound("audio/sfx_casing_clink.wav");
        sfxHorn          = loadSoundPreferred("horn_dz_real.wav", "sfx_horn_dz.wav");
        sfxTmaxBeep      = loadAssetSound("audio/sfx_tmax_beep.wav");
        sfxTmaxIdle      = loadAssetSound("audio/sfx_tmax_idle.wav");
        sfxCarSedan      = loadAssetSound("audio/sfx_car_sedan.wav");
        sfxCarGti        = loadAssetSound("audio/sfx_car_gti.wav");
        sfxTireScreech   = loadSoundPreferred("tire_drift_real.wav", "sfx_tire_screech.wav");
        sfxVoicePing     = loadAssetSound("audio/voice_stinger_dz.wav");
        sfxMemePing      = loadAssetSound("audio/meme_stinger_dz.wav");

        soundPool.setOnLoadCompleteListener((pool, sampleId, status) -> {
            if (status == 0 && !loopsStarted && sampleId == sfxTmaxIdle) {
                ensureEngineLoopsStarted();
            }
        });
    }

    private void initAmbientAndAdhanPlayers() {
        // 1. REAL recorded coastal Mediterranean city street ambience (cars, mopeds, seagulls, voices!)
        String ambPath = availableHuman.contains("amb_city_real.ogg")
                ? "audio/human/amb_city_real.ogg"
                : "audio/amb_algiers_city.wav";
        ambPlayer = createLoopingPlayer(ambPath, 0.24f);

        // 2. COMPLETE UNTRUNCATED human Algerian Adhan — always begins cleanly at 00:00 ("Allahu Akbar")
        //    and finishes completely through closing "La ilaha illa Allah" with a respectful pause before replay!
        String adhanPath = availableHuman.contains("adhan_algiers.ogg")
                ? "audio/human/adhan_algiers.ogg"
                : "audio/amb_mosque_serenity.wav";
        adhanPlayer = createAdhanPlayer(adhanPath);
    }

    private MediaPlayer createAdhanPlayer(String assetPath) {
        try {
            AssetFileDescriptor afd = assets.openFd(assetPath);
            MediaPlayer mp = new MediaPlayer();
            mp.setAudioAttributes(new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_GAME)
                    .setContentType(AudioAttributes.CONTENT_TYPE_SPEECH)
                    .build());
            mp.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
            afd.close();
            mp.setLooping(false); // Never abruptly loop mid-silence or back-to-back without pause!
            mp.setVolume(0f, 0f);
            mp.setOnCompletionListener(p -> {
                adhanPlayingCall = false;
                manualAdhanActive = false;
                adhanLastFinishedMs = System.currentTimeMillis();
                try { p.seekTo(0); } catch (Throwable ignored) {}
            });
            mp.prepare();
            return mp;
        } catch (Throwable t) {
            Log.w(TAG, "Adhan player init skipped (" + assetPath + "): " + t.getMessage());
            return null;
        }
    }

    private MediaPlayer createLoopingPlayer(String assetPath, float initVol) {
        try {
            AssetFileDescriptor afd = assets.openFd(assetPath);
            MediaPlayer mp = new MediaPlayer();
            mp.setAudioAttributes(new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_GAME)
                    .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                    .build());
            mp.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
            afd.close();
            mp.setLooping(true);
            mp.setVolume(muted ? 0f : initVol, muted ? 0f : initVol);
            mp.prepare();
            mp.start();
            return mp;
        } catch (Throwable t) {
            Log.w(TAG, "Looping asset skipped: " + assetPath + " (" + t.getMessage() + ")");
            return null;
        }
    }

    private void ensureEngineLoopsStarted() {
        if (loopsStarted) return;
        loopsStarted = true;
        if (sfxTmaxIdle != 0)    tmaxStreamId = soundPool.play(sfxTmaxIdle, 0f, 0f, 1, -1, 1.0f);
        if (sfxCarSedan != 0)    carStreamId  = soundPool.play(sfxCarSedan, 0f, 0f, 1, -1, 1.0f);
        if (sfxCarGti != 0)      gtiStreamId  = soundPool.play(sfxCarGti, 0f, 0f, 1, -1, 1.0f);
        if (sfxTireScreech != 0) tireStreamId = soundPool.play(sfxTireScreech, 0f, 0f, 1, -1, 1.0f);
    }

    private void playOneShot(int soundId, float vol, float rate) {
        if (muted || paused || soundId == 0) return;
        soundPool.play(soundId, vol, vol, 2, 0, rate);
    }

    /**
     * Plays a real recorded human voice/meme file from assets/audio/human/ via MediaPlayer.
     * ZERO Google TTS — strictly authentic human internet audio!
     */
    private boolean playHumanAsset(String fileName, float vol) {
        if (muted || paused || fileName == null) return false;
        String chosen = availableHuman.contains(fileName) ? fileName : null;
        if (chosen == null && !availableHumanList.isEmpty()) {
            chosen = availableHumanList.get((fallbackCycle++) % availableHumanList.size());
        }
        if (chosen == null) return false;

        final String assetPath = "audio/human/" + chosen;
        synchronized (playerLock) {
            releaseVoicePlayerLocked();
            try {
                AssetFileDescriptor afd = assets.openFd(assetPath);
                MediaPlayer mp = new MediaPlayer();
                mp.setAudioAttributes(new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_GAME)
                        .setContentType(AudioAttributes.CONTENT_TYPE_SPEECH)
                        .build());
                mp.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
                afd.close();
                mp.setVolume(vol, vol);
                mp.setOnCompletionListener(p -> {
                    synchronized (playerLock) {
                        if (voicePlayer == p) {
                            releaseVoicePlayerLocked();
                        } else {
                            try { p.release(); } catch (Throwable ignored) {}
                        }
                    }
                });
                mp.setOnErrorListener((p, w, e) -> {
                    synchronized (playerLock) {
                        if (voicePlayer == p) releaseVoicePlayerLocked();
                    }
                    return true;
                });
                mp.prepare();
                mp.start();
                voicePlayer = mp;
                return true;
            } catch (Throwable t) {
                Log.w(TAG, "Human clip error (" + assetPath + "): " + t.getMessage());
                return false;
            }
        }
    }

    private void releaseVoicePlayerLocked() {
        if (voicePlayer != null) {
            try { voicePlayer.stop(); } catch (Throwable ignored) {}
            try { voicePlayer.release(); } catch (Throwable ignored) {}
            voicePlayer = null;
        }
    }

    public int getLoadedHumanClipCount() {
        return availableHuman.size();
    }

    public boolean toggleAdhanNow() {
        manualAdhanActive = !manualAdhanActive;
        if (manualAdhanActive) {
            if (subListener != null) {
                subListener.onSubtitle(
                        "🕌 الله أكبر — الأذان الجزائري الكامل (صوت بشري حقيقي)",
                        "Allahu Akbar — Complete Authentic Algerian Adhan",
                        false, 5600L);
            }
            if (adhanPlayer != null && !muted && !paused) {
                try {
                    if (!adhanPlayer.isPlaying()) {
                        adhanPlayer.seekTo(0);
                        adhanPlayer.start();
                    }
                    adhanPlayingCall = true;
                    enforceHardAdhanSilence();
                    float av = volAdhan * volMaster;
                    adhanPlayer.setVolume(av, av);
                } catch (Throwable ignored) {}
            }
        } else {
            adhanPlayingCall = false;
            adhanLastFinishedMs = System.currentTimeMillis();
            if (adhanPlayer != null) {
                try {
                    if (adhanPlayer.isPlaying()) adhanPlayer.pause();
                    adhanPlayer.seekTo(0);
                    adhanPlayer.setVolume(0f, 0f);
                } catch (Throwable ignored) {}
            }
            if (ambPlayer != null && !muted && !paused) {
                try { if (!ambPlayer.isPlaying()) ambPlayer.start(); } catch (Throwable ignored) {}
            }
            if (subListener != null) {
                subListener.onSubtitle("🕌 تم إيقاف تشغيل الأذان", "Adhan stopped (auto-starts from beginning near mosques)", false, 2200L);
            }
        }
        return manualAdhanActive;
    }

    public void handleEvent(int code) {
        switch (code) {
            case NativeBridge.AE_LIGHTER_FLICK:  playOneShot(sfxLighter, 0.85f, 1.0f); break;
            case NativeBridge.AE_SMOKE_INHALE:   playOneShot(sfxInhale, 0.75f, 1.0f); break;
            case NativeBridge.AE_SMOKE_EXHALE:   playOneShot(sfxExhale, 0.78f, 1.0f); break;
            case NativeBridge.AE_KRONDARI_CLICK: playOneShot(sfxKrondariClick, 0.92f, 1.0f); break;
            case NativeBridge.AE_KRONDARI_SLASH: playOneShot(sfxKrondariSlash, 0.88f, 1.02f); break;
            case NativeBridge.AE_PISTOL_SHOT:    playOneShot(sfxPistolShot, 1.0f, 0.97f); break;
            case NativeBridge.AE_PISTOL_RELOAD:  playOneShot(sfxPistolReload, 0.90f, 1.0f); break;
            case NativeBridge.AE_CASING_CLINK:   playOneShot(sfxCasing, 0.55f, 1.08f); break;
            case NativeBridge.AE_HORN_DZ:
                if (!adhanPlayingCall) playOneShot(sfxHorn, 0.92f * volMaster, 1.0f);
                break;
            case NativeBridge.AE_TMAX_BEEP:
                if (!adhanPlayingCall) playOneShot(sfxTmaxBeep, 0.88f * volMaster, 1.0f);
                break;
            case NativeBridge.AE_CRASH:
                playOneShot(sfxPistolShot, (adhanPlayingCall ? 0.16f : 0.78f) * volMaster, 0.50f);
                break;
            case NativeBridge.AE_TRAFFIC_HONK:
                if (!adhanPlayingCall) playOneShot(sfxHorn, 0.30f * volMaster, 1.12f);
                break;
            default:
                // ZERO singing, music, memes or voices while the Adhan is being called!
                if (adhanPlayingCall) return;
                VoiceEntry ve = voiceMap.get(code);
                if (ve != null) {
                    long now = System.currentTimeMillis();
                    if (now - lastVoiceMs < 1400L && code != NativeBridge.AE_VOICE_GREET) return;
                    lastVoiceMs = now;
                    String pick = null;
                    for (String f : ve.preferredFiles) {
                        if (availableHuman.contains(f)) { pick = f; break; }
                    }
                    if (!playHumanAsset(pick, 0.95f * volVoice * volMaster)) {
                        playOneShot(sfxVoicePing, 0.45f * volVoice * volMaster, 1.0f);
                    }
                    if (subListener != null) {
                        subListener.onSubtitle(ve.ar, ve.lat, false, 3600L);
                    }
                }
                break;
        }
    }

    public void playMemeIndex(int index) {
        if (adhanPlayingCall) {
            // Respectful block: NO songs, music, or memes during Adhan!
            if (subListener != null) {
                subListener.onSubtitle(
                        "🕌 احتراماً للأذان، تم إيقاف الأصوات والمؤثرات مؤقتاً",
                        "Paused out of respect during the Adhan",
                        false, 2600L);
            }
            return;
        }
        if (ALGERIAN_MEMES.length == 0) return;
        int safe = ((index % ALGERIAN_MEMES.length) + ALGERIAN_MEMES.length) % ALGERIAN_MEMES.length;
        MemeItem item = ALGERIAN_MEMES[safe];
        if (!playHumanAsset(item.assetFile, 1.0f * volVoice * volMaster)) {
            playOneShot(sfxMemePing, 0.55f * volVoice * volMaster, 1.0f);
        }
        if (subListener != null) {
            subListener.onSubtitle(item.labelAr, item.latin, true, 3600L);
        }
    }

    public void playNextMeme() {
        playMemeIndex(nextMemeIdx);
        nextMemeIdx = (nextMemeIdx + 1) % ALGERIAN_MEMES.length;
    }

    public void updateEngineAudio(int mode, int vehIdx, float speedKmh, float rpm, float tireSqueal01, float mosqueProx01) {
        if (!loopsStarted) ensureEngineLoopsStarted();
        if (muted || paused) {
            setLoopVol(tmaxStreamId, 0f, 1f);
            setLoopVol(carStreamId, 0f, 1f);
            setLoopVol(gtiStreamId, 0f, 1f);
            setLoopVol(tireStreamId, 0f, 1f);
            if (ambPlayer != null) try { ambPlayer.setVolume(0f, 0f); } catch (Throwable ignored) {}
            if (adhanPlayer != null) try { adhanPlayer.setVolume(0f, 0f); } catch (Throwable ignored) {}
            return;
        }

        // Complete untruncated real human Algerian Adhan — ALWAYS starts from 00:00 and SILENCES ALL music/voices/ambience!
        if (adhanPlayer != null) {
            try {
                boolean nearMosque = (mosqueProx01 > 0.14f);
                if (!adhanPlayingCall && (manualAdhanActive || nearMosque)) {
                    long now = System.currentTimeMillis();
                    if (manualAdhanActive || adhanLastFinishedMs == 0L || (now - adhanLastFinishedMs) >= ADHAN_PAUSE_BETWEEN_CALLS_MS) {
                        adhanPlayer.seekTo(0);
                        adhanPlayer.start();
                        adhanPlayingCall = true;
                        enforceHardAdhanSilence();
                        if (subListener != null) {
                            subListener.onSubtitle(
                                    "🕌 حيّ على الصلاة — الأذان الجزائري الكامل (تم كتم الأصوات احتراماً للأذان)",
                                    "Complete Algerian Adhan — All voices/music muted out of respect",
                                    false, 5200L);
                        }
                    }
                }
                if (adhanPlayingCall) {
                    // Guarantee ZERO music/voice/ambience slips in while Adhan plays!
                    enforceHardAdhanSilence();
                    float base = manualAdhanActive ? 0.92f : Math.max(0.18f, Math.min(0.86f, mosqueProx01 * 0.88f));
                    float av = base * volAdhan * volMaster;
                    adhanPlayer.setVolume(av, av);
                } else {
                    adhanPlayer.setVolume(0f, 0f);
                }
            } catch (Throwable ignored) {}
        }

        boolean voiceSpeaking = (!adhanPlayingCall && voicePlayer != null);
        float ambVol = adhanPlayingCall ? 0f : ((mode == 0) ? 0.25f : 0.12f) * volAmbience * volMaster;
        if (voiceSpeaking) ambVol *= 0.5f;
        if (ambPlayer != null) {
            try {
                if (!adhanPlayingCall && !ambPlayer.isPlaying() && ambVol > 0.005f) ambPlayer.start();
                ambPlayer.setVolume(ambVol, ambVol);
            } catch (Throwable ignored) {}
        }

        // Softly duck engine loops to 0.15x during Adhan out of deep respect!
        float engScale = volEngine * volMaster * (adhanPlayingCall ? 0.15f : (voiceSpeaking ? 0.60f : 1.0f));
        if (mode == 1) {
            float rate = Math.max(0.68f, Math.min(2.0f, 0.72f + (rpm - 1200f) / 6200f));
            float vol  = Math.min(0.68f, 0.26f + speedKmh * 0.0032f) * engScale;
            setLoopVol(tmaxStreamId, vol, rate);
            setLoopVol(carStreamId, 0f, 1f);
            setLoopVol(gtiStreamId, 0f, 1f);
        } else if (mode == 2) {
            boolean sporty = (vehIdx == 3 || vehIdx == 4);
            float rate = Math.max(0.65f, Math.min(1.98f, 0.72f + (rpm - 800f) / 5600f));
            float vol  = Math.min(0.62f, 0.22f + speedKmh * 0.0028f) * engScale;
            setLoopVol(tmaxStreamId, 0f, 1f);
            setLoopVol(gtiStreamId, sporty ? vol : 0f, rate);
            setLoopVol(carStreamId, sporty ? 0f : vol, rate);
        } else {
            setLoopVol(tmaxStreamId, 0f, 1f);
            setLoopVol(carStreamId, 0f, 1f);
            setLoopVol(gtiStreamId, 0f, 1f);
        }

        float sqVol = (!adhanPlayingCall && tireSqueal01 > 0.18f && speedKmh > 10f)
                ? Math.min(0.62f, tireSqueal01 * 0.65f) * engScale : 0f;
        setLoopVol(tireStreamId, sqVol, 0.92f + tireSqueal01 * 0.28f);
    }

    private void setLoopVol(int streamId, float vol, float rate) {
        if (streamId == 0) return;
        soundPool.setVolume(streamId, vol, vol);
        if (vol > 0.01f) {
            soundPool.setRate(streamId, rate);
        }
    }

    public boolean toggleMute() {
        muted = !muted;
        if (muted) {
            synchronized (playerLock) { releaseVoicePlayerLocked(); }
            if (ambPlayer != null) try { ambPlayer.setVolume(0f, 0f); } catch (Throwable ignored) {}
            if (adhanPlayer != null) try { adhanPlayer.setVolume(0f, 0f); } catch (Throwable ignored) {}
        }
        return muted;
    }

    public boolean isMuted() {
        return muted;
    }

    public void onPause() {
        paused = true;
        soundPool.autoPause();
        if (ambPlayer != null) try { if (ambPlayer.isPlaying()) ambPlayer.pause(); } catch (Throwable ignored) {}
        if (adhanPlayer != null) try { if (adhanPlayer.isPlaying()) adhanPlayer.pause(); } catch (Throwable ignored) {}
        synchronized (playerLock) {
            if (voicePlayer != null) try { if (voicePlayer.isPlaying()) voicePlayer.pause(); } catch (Throwable ignored) {}
        }
    }

    public void onResume() {
        paused = false;
        soundPool.autoResume();
        if (ambPlayer != null && !muted) try { ambPlayer.start(); } catch (Throwable ignored) {}
        if (adhanPlayer != null && !muted && adhanPlayingCall) try { adhanPlayer.start(); } catch (Throwable ignored) {}
        synchronized (playerLock) {
            if (voicePlayer != null && !muted) try { voicePlayer.start(); } catch (Throwable ignored) {}
        }
    }

    public void release() {
        synchronized (playerLock) { releaseVoicePlayerLocked(); }
        if (ambPlayer != null) {
            try { ambPlayer.stop(); } catch (Throwable ignored) {}
            try { ambPlayer.release(); } catch (Throwable ignored) {}
            ambPlayer = null;
        }
        if (adhanPlayer != null) {
            try { adhanPlayer.stop(); } catch (Throwable ignored) {}
            try { adhanPlayer.release(); } catch (Throwable ignored) {}
            adhanPlayer = null;
        }
        try { soundPool.release(); } catch (Throwable ignored) {}
    }
}
