package dz.elbahdja.algiers;

import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.content.res.AssetManager;
import android.media.AudioAttributes;
import android.media.MediaPlayer;
import android.media.SoundPool;
import android.util.Log;

import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

import org.json.JSONArray;
import org.json.JSONObject;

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
    // v9.0.0: 10 new crisp physical street, Hanout Ammi Omar, dodane, scooter & weapon SFX
    private int sfxShopBell, sfxCashRegister, sfxSodaOpen, sfxFoodCrunch, sfxDodaneThump;
    private int sfxScooterRev, sfxFlagFlap, sfxFootstepConcrete, sfxWeaponEquip, sfxCarDoorSlam;

    /** Optional live listener for active Hanout Ammi Omar dialogue bubble inside the modal UI. */
    public interface HanoutVoiceListener {
        void onHanoutVoice(int eventCode, String speaker, String textAr, String textEn);
    }
    private volatile HanoutVoiceListener hanoutVoiceListener;
    public void setHanoutVoiceListener(HanoutVoiceListener l) { this.hanoutVoiceListener = l; }

    // Active continuous SoundPool engine & tire streams
    private int tmaxStreamId = 0;
    private int carStreamId = 0;
    private int gtiStreamId = 0;
    private int tireStreamId = 0;
    private boolean loopsStarted = false;

    // Real recorded streaming MediaPlayers (city ambience, real human Algerian Adhan, active voice/meme)
    private MediaPlayer ambPlayer;
    private MediaPlayer introMusicPlayer;
    private volatile boolean gameplayActive = false; // v16.0.0: Street chatter/city noise strictly ONLY inside gameplay!
    private MediaPlayer adhanPlayer;
    private MediaPlayer voicePlayer;

    private volatile boolean muted = false;
    private volatile boolean adhanPlayingCall = false;
    private final long sessionStartMs = System.currentTimeMillis();
    private volatile float volMaster   = 1.0f;
    private volatile float volEngine   = 0.85f;
    private volatile float volVoice    = 0.95f;
    private volatile float volAdhan    = 0.92f;
    private volatile float volAmbience = 0.70f;
    private volatile float volCafeChaabi = 0.78f;

    // ---- Real CC0/PD Algerian Chaabi Cafe Radio Player (Grand Cafe El Bahdja) ----
    private static final class ChaabiTrack {
        final String assetPath;
        final String titleAr;
        final String artistAr;
        ChaabiTrack(String p, String t, String a) { this.assetPath = p; this.titleAr = t; this.artistAr = a; }
    }
    private final List<ChaabiTrack> chaabiTracks = new ArrayList<>();
    private MediaPlayer chaabiPlayer;
    private int chaabiIndex = 0;
    private volatile boolean chaabiUserPaused = false;
    private volatile boolean chaabiPlayingNow = false;
    private volatile float lastCafeProx01 = 0f;

    public void setMasterVolume(float v)   { volMaster     = Math.max(0f, Math.min(1f, v)); }
    public void setEngineVolume(float v)   { volEngine     = Math.max(0f, Math.min(1f, v)); }
    public void setVoiceVolume(float v)    { volVoice      = Math.max(0f, Math.min(1f, v)); }
    public void setAdhanVolume(float v)    { volAdhan      = Math.max(0f, Math.min(1f, v)); }
    public void setAmbienceVolume(float v) { volAmbience   = Math.max(0f, Math.min(1f, v)); }
    public void setCafeVolume(float v)     { volCafeChaabi = Math.max(0f, Math.min(1f, v)); }
    public float getCafeVolume()           { return volCafeChaabi; }
    public boolean isCafePlaying()         { return chaabiPlayingNow && !chaabiUserPaused && !adhanPlayingCall; }
    public int getCafeTrackCount()         { return chaabiTracks.size(); }
    public String getCafeTrackTitleAr() {
        if (chaabiTracks.isEmpty()) return "مقهى البهجة الشعبي (جاري التحضير)";
        return chaabiTracks.get(chaabiIndex % chaabiTracks.size()).titleAr
                + "  (" + ((chaabiIndex % chaabiTracks.size()) + 1) + "/" + chaabiTracks.size() + ")";
    }
    public String getCafeTrackArtistAr() {
        if (chaabiTracks.isEmpty()) return "التراث الشعبي الجزائري الأصيل";
        return chaabiTracks.get(chaabiIndex % chaabiTracks.size()).artistAr;
    }
    public boolean isAdhanPlaying()        { return adhanPlayingCall; }

    /** Strict religious respect: immediately silence ALL voices, memes, Chaabi singing & city ambience while Adhan plays! */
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
        if (chaabiPlayer != null) {
            try {
                chaabiPlayer.setVolume(0f, 0f);
                if (chaabiPlayer.isPlaying()) chaabiPlayer.pause();
                chaabiPlayingNow = false;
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
        loadChaabiPlaylist();
        loadLamaMissionManifest();
        initVoiceMappings();
        loadSfxBank();
        initAmbientAndAdhanPlayers();
    }

    public static final class LamaMissionSub {
        public final int id;
        public final String speaker;
        public final String titleAr, titleEn;
        public final String subMeetAr, subMeetEn;
        public final String subDoneAr, subDoneEn;
        public final String audioMeet, audioDone;

        LamaMissionSub(int id, String speaker, String titleAr, String titleEn,
                       String subMeetAr, String subMeetEn, String subDoneAr, String subDoneEn,
                       String audioMeet, String audioDone) {
            this.id = id;
            this.speaker = speaker;
            this.titleAr = titleAr;
            this.titleEn = titleEn;
            this.subMeetAr = subMeetAr;
            this.subMeetEn = subMeetEn;
            this.subDoneAr = subDoneAr;
            this.subDoneEn = subDoneEn;
            this.audioMeet = audioMeet;
            this.audioDone = audioDone;
        }
    }

    private final Map<Integer, LamaMissionSub> missionSubs = new HashMap<>();

    private void loadLamaMissionManifest() {
        missionSubs.clear();
        try (InputStream is = assets.open("data/lama_missions_manifest.json")) {
            byte[] buf = new byte[Math.max(4096, is.available())];
            int n = 0, r;
            while ((r = is.read(buf, n, buf.length - n)) > 0) {
                n += r;
                if (n == buf.length) {
                    byte[] nb = new byte[buf.length * 2];
                    System.arraycopy(buf, 0, nb, 0, n);
                    buf = nb;
                }
            }
            JSONObject root = new JSONObject(new String(buf, 0, n, StandardCharsets.UTF_8));
            JSONArray arr = root.optJSONArray("missions");
            if (arr != null) {
                for (int i = 0; i < arr.length(); i++) {
                    JSONObject o = arr.optJSONObject(i);
                    if (o == null) continue;
                    int id = o.optInt("id", i);
                    missionSubs.put(id, new LamaMissionSub(
                            id,
                            o.optString("speaker", "زعيم العصابة"),
                            o.optString("titleAr", "مهمة LAMA #" + (id + 1)),
                            o.optString("titleEn", "LAMA Mission #" + (id + 1)),
                            o.optString("subMeetAr", ""),
                            o.optString("subMeetEn", ""),
                            o.optString("subDoneAr", ""),
                            o.optString("subDoneEn", ""),
                            o.optString("audioMeet", String.format(java.util.Locale.US, "audio/missions/m%02d_meet.ogg", id)),
                            o.optString("audioDone", String.format(java.util.Locale.US, "audio/missions/m%02d_done.ogg", id))
                    ));
                }
            }
            Log.i(TAG, "Loaded LAMA 24-mission voice manifest: " + missionSubs.size() + " chapters");
        } catch (Throwable t) {
            Log.w(TAG, "LAMA manifest load note: " + t.getMessage());
        }
    }

    private boolean playFullAssetFluent(String assetPath, float vol) {
        if (muted || paused || assetPath == null || assetPath.isEmpty()) return false;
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
                final float safeVol = Math.max(0f, Math.min(1f, vol));
                mp.setVolume(safeVol, safeVol);
                mp.setOnPreparedListener(p -> {
                    synchronized (playerLock) {
                        if (voicePlayer == p && !muted && !paused) {
                            try { p.start(); } catch (Throwable ignored) {}
                        }
                    }
                });
                mp.setOnCompletionListener(p -> {
                    synchronized (playerLock) {
                        if (voicePlayer == p) releaseVoicePlayerLocked();
                        else { try { p.release(); } catch (Throwable ignored) {} }
                    }
                });
                mp.setOnErrorListener((p, what, extra) -> {
                    synchronized (playerLock) {
                        if (voicePlayer == p) releaseVoicePlayerLocked();
                        else { try { p.release(); } catch (Throwable ignored) {} }
                    }
                    return true;
                });
                voicePlayer = mp;
                mp.prepareAsync(); // Non-blocking smooth streaming — zero frame stutter, zero chopping!
                return true;
            } catch (Throwable t) {
                return false;
            }
        }
    }

    private void playLamaMissionLine(int missionId, boolean isDone) {
        if (adhanPlayingCall) return;
        LamaMissionSub ms = missionSubs.get(missionId);
        String clipPath = (ms != null)
                ? (isDone ? ms.audioDone : ms.audioMeet)
                : String.format(java.util.Locale.US, "audio/missions/m%02d_%s.ogg", missionId, isDone ? "done" : "meet");
        float v = Math.min(1.0f, 1.0f * volVoice * volMaster);
        if (!playFullAssetFluent(clipPath, v)) {
            playHumanAsset("voice_greet.ogg", v);
        }
        if (subListener != null && ms != null) {
            String ar = isDone ? ("🏆 " + ms.subDoneAr) : ("🎙 " + ms.speaker + ": " + ms.subMeetAr);
            String en = isDone ? ms.subDoneEn : ms.subMeetEn;
            subListener.onSubtitle(ar, en, isDone, isDone ? 7200L : 8600L);
        }
    }

    /** v9.0.0: Plays bundled offline human-voice Arabic/Darija OGG clips for حانوت عمي عمر (136..147). */
    public void playHanoutVoiceClip(int code) {
        String file;
        String speaker;
        String ar;
        String en;
        long durMs = 5600L;
        switch (code) {
            case NativeBridge.AE_HANOUT_LAMA_GREET:
                file = "hanout_greet_lama.ogg"; speaker = "لاما · LAMA";
                ar = "السلام عليكم عمي عمر، واش راك لاباس؟ جيت نقضي شوية صوالح من الحانوت.";
                en = "Salam Ammi Omar, how are you? Came to grab a few things from the shop.";
                durMs = 4600L; break;
            case NativeBridge.AE_HANOUT_OMAR_GREET:
                file = "hanout_greet_omar.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "وعليكم السلام وليدي لاما، مرحبا بيك في حانوت عمي عمر! اليوم كاين سيلكتو، حمود البيضاء، رامي، كانديا، بيمو، المرجان، والكارانطيطا والمحاجب سخونين!";
                en = "Wa alaykum salam LAMA, welcome to Hanout Ammi Omar! Fresh Selecto, Hamoud, Ramy, Candia, Bimo, El Mordjene, hot Garantita & Mhajeb!";
                durMs = 8200L; break;
            case NativeBridge.AE_HANOUT_BUY_DRINK:
                file = "hanout_buy_drink.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "هاك وليدي، باردة كي الثلج من الفريجيدار! بصحتك، تروي العطش في هاد السخانة.";
                en = "Ice-cold right from the fridge, son! Enjoy it in this Algiers heat.";
                durMs = 4800L; break;
            case NativeBridge.AE_HANOUT_BUY_FOOD:
                file = "hanout_buy_food.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "بصحتك وراحتك! راهي سخونة مزالها تفور بالكمون والهريسة، ترجعلك القوة تم تم.";
                en = "Bon appetit! Still steaming hot with cumin & harissa — full energy right away.";
                durMs = 5200L; break;
            case NativeBridge.AE_HANOUT_BUY_SNACK:
                file = "hanout_buy_snack.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "يعطيك الصحة، هادي سلعة بلادنا مية بالمية! صومام وبيمو والمرجان ما يتبدلوش.";
                en = "100% Algerian local goods! Soummam, Bimo & El Mordjene can't be beaten!";
                durMs = 5000L; break;
            case NativeBridge.AE_HANOUT_BUY_CIG:
                file = "hanout_buy_cig.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "هاك الباكي تاع الريم، بصح ما تكثرش من الدخان يا وليدي، تهلا في صحتك.";
                en = "Here's the Rym pack, go easy on the smoking son — take care of your health!";
                durMs = 5000L; break;
            case NativeBridge.AE_HANOUT_NO_MONEY:
                file = "hanout_no_money.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "آه يا لاما، الصرف راه ناقصك شوية! اخدم مهمة ولا زوج وارواح عند عمي عمر.";
                en = "Short on dinars LAMA! Finish a quick mission and come right back to Ammi Omar.";
                durMs = 5200L; break;
            case NativeBridge.AE_HANOUT_OMAR_BYE:
                file = "hanout_bye_omar.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "بسلامة وليدي لاما، طريق السلامة! رد بالك من الدودانة والزحمة تاع الحومة.";
                en = "Safe ride LAMA! Watch out for the speedbumps and neighborhood traffic.";
                durMs = 4800L; break;
            case NativeBridge.AE_HANOUT_LAMA_THANKS:
                file = "hanout_thanks_lama.ogg"; speaker = "لاما · LAMA";
                ar = "يعطيك الصحة عمي عمر، ربي يباركلك في الحانوت! نتلاقاو غدوة إن شاء الله.";
                en = "Thanks Ammi Omar, may your shop prosper! See you tomorrow inshallah.";
                durMs = 4400L; break;
            case NativeBridge.AE_VENDOR_GARANTITA:
                file = "vendor_garantita.ogg"; speaker = "بائع الحومة · VENDOR";
                ar = "كارانطيطا سخونة! محاجب حارين! أرواح عند حانوت عمي عمر!";
                en = "Hot Garantita! Spicy Mhajeb! Stop by Hanout Ammi Omar!";
                durMs = 4600L; break;
            case NativeBridge.AE_HANOUT_BUY_CAFE:
                file = "hanout_buy_cafe.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "هاك كاس أتاي بالنعناع وقهوة البهجة مضبوطة! تولي طاير في شوارع العاصمة.";
                en = "Mint tea & a proper El Bahdja espresso! You'll fly through Algiers streets.";
                durMs = 4800L; break;
            case NativeBridge.AE_HANOUT_OMAR_GREET2:
                file = "hanout_greet_omar_2.ogg"; speaker = "عمي عمر · AMMI OMAR";
                ar = "أهلا بوليد الحومة! الحانوت حانوتك، الفريجيدار راه معمر سيلكتو وحمود وإيفري.";
                en = "Welcome neighborhood legend! Fridge is stacked with Selecto, Hamoud & Ifri.";
                durMs = 5000L; break;
            default:
                return;
        }
        float v = Math.min(1.0f, (code == NativeBridge.AE_VENDOR_GARANTITA ? 0.62f : 1.0f) * volVoice * volMaster);
        if (!playFullAssetFluent("audio/hanout/" + file, v)) {
            playHumanAsset("voice_greet.ogg", v * 0.8f);
        }
        HanoutVoiceListener hl = hanoutVoiceListener;
        if (hl != null && code != NativeBridge.AE_VENDOR_GARANTITA) {
            hl.onHanoutVoice(code, speaker, ar, en);
        }
        if (subListener != null) {
            subListener.onSubtitle("🏪 " + speaker + ": " + ar, en, false, durMs);
        }
    }

    private void loadChaabiPlaylist() {
        chaabiTracks.clear();
        try (InputStream is = assets.open("audio/human/chaabi_playlist.json")) {
            byte[] buf = new byte[Math.max(1024, is.available())];
            int n = 0, r;
            while ((r = is.read(buf, n, buf.length - n)) > 0) {
                n += r;
                if (n == buf.length) {
                    byte[] nb = new byte[buf.length * 2];
                    System.arraycopy(buf, 0, nb, 0, n);
                    buf = nb;
                }
            }
            String rawJson = new String(buf, 0, n, StandardCharsets.UTF_8).trim();
            JSONArray arr = rawJson.startsWith("[")
                    ? new JSONArray(rawJson)
                    : new JSONObject(rawJson).optJSONArray("tracks");
            if (arr != null) {
                for (int i = 0; i < arr.length(); i++) {
                    JSONObject o = arr.optJSONObject(i);
                    if (o == null) continue;
                    String file = o.optString("file", "");
                    if (file.isEmpty()) continue;
                    String p = file.startsWith("audio/") ? file : ("audio/human/" + file);
                    String tAr = o.optString("title_ar", o.optString("titleAr", o.optString("title", "أغنية شعبية جزائرية")));
                    String aAr = o.optString("artist_ar", o.optString("artistAr", o.optString("artist", "التراث الشعبي الجزائري · BnF 1929")));
                    chaabiTracks.add(new ChaabiTrack(p, tAr, aAr));
                }
            }
        } catch (Throwable ignored) {}
        // Fallback scan for chaabi_01..05.ogg directly if playlist JSON absent
        if (chaabiTracks.isEmpty()) {
            String[] fallbacks = {"chaabi_01.ogg", "chaabi_02.ogg", "chaabi_03.ogg", "chaabi_04.ogg", "chaabi_05.ogg"};
            String[] titles = {"سلّي همومك", "نيران شاعلة في كناني", "راني بين أفراح", "هاجو الأفكار", "حوزي تلمساني"};
            for (int i = 0; i < fallbacks.length; i++) {
                if (availableHuman.contains(fallbacks[i])) {
                    chaabiTracks.add(new ChaabiTrack("audio/human/" + fallbacks[i], titles[i], "التراث الجزائري الأصيل 1929 · CC0"));
                }
            }
        }
        Log.i(TAG, "Chaabi Cafe playlist ready: " + chaabiTracks.size() + " real CC0/PD tracks");
    }

    private void releaseChaabiPlayer() {
        chaabiPlayingNow = false;
        if (chaabiPlayer != null) {
            try { chaabiPlayer.stop(); } catch (Throwable ignored) {}
            try { chaabiPlayer.release(); } catch (Throwable ignored) {}
            chaabiPlayer = null;
        }
    }

    private void startChaabiTrack(int index) {
        if (chaabiTracks.isEmpty() || adhanPlayingCall || muted || paused) return;
        chaabiIndex = ((index % chaabiTracks.size()) + chaabiTracks.size()) % chaabiTracks.size();
        releaseChaabiPlayer();
        ChaabiTrack tr = chaabiTracks.get(chaabiIndex);
        try (AssetFileDescriptor afd = assets.openFd(tr.assetPath)) {
            MediaPlayer mp = new MediaPlayer();
            mp.setAudioAttributes(new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_MEDIA)
                    .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                    .build());
            mp.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
            mp.setLooping(chaabiTracks.size() == 1);
            mp.setOnCompletionListener(m -> {
                if (!chaabiUserPaused && !adhanPlayingCall && lastCafeProx01 > 0.05f) {
                    startChaabiTrack(chaabiIndex + 1);
                } else {
                    chaabiPlayingNow = false;
                }
            });
            mp.prepare();
            float v = Math.max(0f, Math.min(1f, lastCafeProx01 * 0.88f * volCafeChaabi * volMaster));
            mp.setVolume(v, v);
            mp.start();
            chaabiPlayer = mp;
            chaabiPlayingNow = true;
        } catch (Throwable t) {
            Log.w(TAG, "Chaabi track failed (" + tr.assetPath + "): " + t.getMessage());
            releaseChaabiPlayer();
        }
    }

    public void toggleCafePlayPause() {
        if (adhanPlayingCall) return;
        if (chaabiUserPaused) {
            chaabiUserPaused = false;
            if (chaabiPlayer != null) {
                try { chaabiPlayer.start(); chaabiPlayingNow = true; } catch (Throwable e) { startChaabiTrack(chaabiIndex); }
            } else {
                startChaabiTrack(chaabiIndex);
            }
        } else {
            chaabiUserPaused = true;
            if (chaabiPlayer != null) {
                try { if (chaabiPlayer.isPlaying()) chaabiPlayer.pause(); } catch (Throwable ignored) {}
            }
            chaabiPlayingNow = false;
        }
    }

    public void nextCafeTrack() {
        if (chaabiTracks.isEmpty() || adhanPlayingCall) return;
        chaabiUserPaused = false;
        lastCafeProx01 = Math.max(lastCafeProx01, 0.85f);
        startChaabiTrack(chaabiIndex + 1);
    }

    public void prevCafeTrack() {
        if (chaabiTracks.isEmpty() || adhanPlayingCall) return;
        chaabiUserPaused = false;
        lastCafeProx01 = Math.max(lastCafeProx01, 0.85f);
        startChaabiTrack(chaabiIndex - 1);
    }

    /** Smooth spatial distance attenuation around Grand Walkable Chaabi Cafe (-54, y, 52), auto-muted during Adhan! */
    public void updateCafeChaabiAudio(float cafeProx01) {
        lastCafeProx01 = Math.max(0f, Math.min(1f, cafeProx01));
        if (chaabiTracks.isEmpty()) return;
        if (!gameplayActive || muted || paused || adhanPlayingCall || chaabiUserPaused || lastCafeProx01 < 0.04f) {
            if (chaabiPlayer != null) {
                try {
                    chaabiPlayer.setVolume(0f, 0f);
                    if (chaabiPlayer.isPlaying()) chaabiPlayer.pause();
                } catch (Throwable ignored) {}
            }
            chaabiPlayingNow = false;
            return;
        }
        if (chaabiPlayer == null) {
            startChaabiTrack(chaabiIndex);
            return;
        }
        try {
            if (!chaabiPlayer.isPlaying()) chaabiPlayer.start();
            // Smooth quadratic falloff outside, rich warm acoustics inside!
            float gain = lastCafeProx01 * (0.45f + 0.55f * lastCafeProx01);
            float v = Math.max(0f, Math.min(1f, gain * 0.86f * volCafeChaabi * volMaster));
            chaabiPlayer.setVolume(v, v);
            chaabiPlayingNow = true;
        } catch (Throwable ignored) {
            releaseChaabiPlayer();
        }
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

    /**
     * Loads a SoundPool sample by path, trying .ogg first and .wav second.
     *
     * <p>The build pipeline re-encodes every WAV to OGG (≈80 % smaller with no
     * audible difference at these lengths). SoundPool wants an AssetFileDescriptor
     * — i.e. an uncompressed, stored ZIP entry — so the caller cannot "sniff"
     * the real extension; trying both here is what lets the assets shrink
     * without touching every call site.
     */
    private int loadAssetSound(String path) {
        String base = path;
        int dot = path.lastIndexOf('.');
        if (dot > 0) base = path.substring(0, dot);
        for (String ext : new String[]{".ogg", ".wav", ".mp3"}) {
            try (AssetFileDescriptor afd = assets.openFd(base + ext)) {
                int id = soundPool.load(afd, 1);
                if (id != 0) return id;
            } catch (Throwable ignored) {}
        }
        return 0;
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
        // v9.0.0: Physical Algerian street, Hanout Ammi Omar, dodane, scooter & weapon SFX
        sfxShopBell         = loadAssetSound("audio/sfx_shop_bell.wav");
        sfxCashRegister     = loadAssetSound("audio/sfx_cash_register.wav");
        sfxSodaOpen         = loadAssetSound("audio/sfx_soda_open.wav");
        sfxFoodCrunch       = loadAssetSound("audio/sfx_food_crunch.wav");
        sfxDodaneThump      = loadAssetSound("audio/sfx_dodane_thump.wav");
        sfxScooterRev       = loadAssetSound("audio/sfx_scooter_rev.wav");
        sfxFlagFlap         = loadAssetSound("audio/sfx_flag_flap.wav");
        sfxFootstepConcrete = loadAssetSound("audio/sfx_footstep_concrete.wav");
        sfxWeaponEquip      = loadAssetSound("audio/sfx_weapon_equip.wav");
        sfxCarDoorSlam      = loadAssetSound("audio/sfx_car_door_slam.wav");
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
        //    v16.0.0: Prepared PAUSED & SILENT (autoStart=false) — starts ONLY after user enters gameplay!
        String ambPath = availableHuman.contains("amb_city_real.ogg")
                ? "audio/human/amb_city_real.ogg"
                : "audio/amb_algiers_city.ogg";
        ambPlayer = createLoopingPlayer(ambPath, 0f, false);
        if (ambPlayer == null) {
            ambPlayer = createLoopingPlayer("audio/amb_algiers_city.wav", 0f, false);
        }

        // 2. COMPLETE UNTRUNCATED human Algerian Adhan — always begins cleanly at 00:00 ("Allahu Akbar")
        //    and finishes completely through closing "La ilaha illa Allah" with a respectful pause before replay!
        String adhanPath = availableHuman.contains("adhan_algiers.ogg")
                ? "audio/human/adhan_algiers.ogg"
                : "audio/amb_mosque_serenity.ogg";
        adhanPlayer = createAdhanPlayer(adhanPath);
        if (adhanPlayer == null) {
            adhanPlayer = createAdhanPlayer("audio/amb_mosque_serenity.wav");
        }
    }

    /** v16.0.0: Plays original cinematic Andalusi-Orchestral theme strictly during Intro & Lobby screens! */
    public void startIntroMusic() {
        if (gameplayActive) return;
        if (introMusicPlayer == null) {
            introMusicPlayer = createLoopingPlayer("audio/intro_theme.ogg", muted ? 0f : 0.42f * volMaster, !muted && !paused);
            if (introMusicPlayer == null) {
                introMusicPlayer = createLoopingPlayer("audio/intro_theme.wav", muted ? 0f : 0.42f * volMaster, !muted && !paused);
            }
        } else if (!muted && !paused) {
            try {
                float v = 0.42f * volMaster;
                introMusicPlayer.setVolume(v, v);
                if (!introMusicPlayer.isPlaying()) introMusicPlayer.start();
            } catch (Throwable ignored) {}
        }
    }

    /** v16.0.0: Releases intro/lobby music completely (0 RAM!) when entering live Algiers streets. */
    public void stopAndReleaseIntroMusic() {
        if (introMusicPlayer != null) {
            try { if (introMusicPlayer.isPlaying()) introMusicPlayer.stop(); } catch (Throwable ignored) {}
            try { introMusicPlayer.release(); } catch (Throwable ignored) {}
            introMusicPlayer = null;
        }
    }

    /** v16.0.0: Gates ALL Algerian street chatter, city noise, engine loops, radio & voices strictly to gameplay! */
    public void setGameplayActive(boolean active) {
        this.gameplayActive = active;
        if (active) {
            stopAndReleaseIntroMusic();
            if (ambPlayer != null && !muted && !paused) {
                try {
                    float v = 0.24f * volMaster * volAmbience;
                    ambPlayer.setVolume(v, v);
                    if (!ambPlayer.isPlaying()) ambPlayer.start();
                } catch (Throwable ignored) {}
            }
        } else {
            if (ambPlayer != null) try { ambPlayer.setVolume(0f, 0f); if (ambPlayer.isPlaying()) ambPlayer.pause(); } catch (Throwable ignored) {}
            if (adhanPlayer != null) try { adhanPlayer.setVolume(0f, 0f); if (adhanPlayer.isPlaying()) adhanPlayer.pause(); } catch (Throwable ignored) {}
            if (chaabiPlayer != null) try { chaabiPlayer.setVolume(0f, 0f); if (chaabiPlayer.isPlaying()) chaabiPlayer.pause(); chaabiPlayingNow = false; } catch (Throwable ignored) {}
            synchronized (playerLock) { releaseVoicePlayerLocked(); }
            startIntroMusic();
        }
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

    private MediaPlayer createLoopingPlayer(String assetPath, float initVol, boolean autoStart) {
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
            if (autoStart) mp.start();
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
        if (!gameplayActive) return; // v16.0.0: Zero street chatter/SFX while on Intro or Lobby!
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
            case NativeBridge.AE_POLICE_ALERT:
                if (!adhanPlayingCall) {
                    playOneShot(sfxTmaxBeep, 0.90f * volMaster, 1.48f);
                    if (subListener != null) {
                        subListener.onSubtitle(
                                "🚓 تنبيه أمني! الشرطة المسلّحة تطاردك الآن — اهرب عبر الأزقة!",
                                "WANTED! Armed DGSN police pursuit initiated — lose them in the alleys!",
                                true, 4200L);
                    }
                }
                break;
            case NativeBridge.AE_POLICE_BUSTED:
                if (!adhanPlayingCall) {
                    playOneShot(sfxHorn, 0.85f * volMaster, 0.65f);
                    if (subListener != null) {
                        subListener.onSubtitle(
                                "🚨 تم القبض عليك! أُطلق سراحك أمام مقر أمن الولاية 1548 بعد دفع غرامة.",
                                "BUSTED! Released outside DGSN 1548 HQ after paying a fine.",
                                true, 4600L);
                    }
                }
                break;
            case NativeBridge.AE_POLICE_ESCAPED:
                if (!adhanPlayingCall) {
                    playOneShot(sfxVoicePing, 0.85f * volMaster, 1.25f);
                    if (subListener != null) {
                        subListener.onSubtitle(
                                "✅ أفلتّ من مطاردة الشرطة بنجاح! (+200 دج)",
                                "ESCAPED! Police pursuit cleared (+200 DZD).",
                                false, 3800L);
                    }
                }
                break;
            case NativeBridge.AE_PED_PANIC:
                if (!adhanPlayingCall) {
                    // Subtle startled crowd gasp/commotion ping + crisp panic warning subtitle
                    playOneShot(sfxHorn, 0.28f * volMaster, 1.42f);
                    if (subListener != null) {
                        subListener.onSubtitle(
                                "😱 حالة ذعر في الشارع! السكان يركضون وينبطحون أرضاً!",
                                "STREET PANIC! Pedestrians are fleeing and dropping prone for cover!",
                                false, 2400L);
                    }
                }
                break;
            case NativeBridge.AE_HIT_CONFIRM:
                playOneShot(sfxCasing, 0.72f * volMaster, 1.72f);
                break;
            case NativeBridge.AE_KILL_CONFIRM:
                playOneShot(sfxKrondariClick, 0.92f * volMaster, 0.78f);
                break;
            // ---- v9.0.0 Physical Street, Hanout Ammi Omar, Speedbump, Scooter & Weapon SFX ----
            case NativeBridge.AE_SHOP_BELL:
                playOneShot(sfxShopBell, 0.85f * volMaster, 1.0f);
                break;
            case NativeBridge.AE_CASH_REGISTER:
                playOneShot(sfxCashRegister, 0.88f * volMaster, 1.0f);
                break;
            case NativeBridge.AE_SODA_OPEN:
                playOneShot(sfxSodaOpen, 0.86f * volMaster, 1.0f);
                break;
            case NativeBridge.AE_FOOD_CRUNCH:
                playOneShot(sfxFoodCrunch, 0.82f * volMaster, 1.0f);
                break;
            case NativeBridge.AE_DODANE_THUMP:
                playOneShot(sfxDodaneThump, 0.92f * volMaster, 0.96f + (float)(Math.random() * 0.08));
                break;
            case NativeBridge.AE_SCOOTER_REV:
                playOneShot(sfxScooterRev, 0.84f * volEngine * volMaster, 0.95f + (float)(Math.random() * 0.12));
                break;
            case NativeBridge.AE_FLAG_FLAP:
                playOneShot(sfxFlagFlap, 0.34f * volAmbience * volMaster, 0.92f + (float)(Math.random() * 0.16));
                break;
            case NativeBridge.AE_FOOTSTEP_CONCRETE:
                playOneShot(sfxFootstepConcrete, 0.36f * volMaster, 0.90f + (float)(Math.random() * 0.20));
                break;
            case NativeBridge.AE_WEAPON_EQUIP:
                playOneShot(sfxWeaponEquip, 0.82f * volMaster, 1.0f);
                break;
            case NativeBridge.AE_CAR_DOOR_SLAM:
                playOneShot(sfxCarDoorSlam, 0.88f * volMaster, 0.98f);
                break;
            case NativeBridge.AE_STREET_CROWD:
                playOneShot(sfxFlagFlap, 0.18f * volAmbience * volMaster, 0.76f);
                break;
            // ---- v9.0.0 Offline Human-Voice Hanout Ammi Omar Dialogue (zero Google TTS!) ----
            case NativeBridge.AE_HANOUT_LAMA_GREET:
            case NativeBridge.AE_HANOUT_OMAR_GREET:
            case NativeBridge.AE_HANOUT_BUY_DRINK:
            case NativeBridge.AE_HANOUT_BUY_FOOD:
            case NativeBridge.AE_HANOUT_BUY_SNACK:
            case NativeBridge.AE_HANOUT_BUY_CIG:
            case NativeBridge.AE_HANOUT_NO_MONEY:
            case NativeBridge.AE_HANOUT_OMAR_BYE:
            case NativeBridge.AE_HANOUT_LAMA_THANKS:
            case NativeBridge.AE_VENDOR_GARANTITA:
            case NativeBridge.AE_HANOUT_BUY_CAFE:
            case NativeBridge.AE_HANOUT_OMAR_GREET2:
                if (!adhanPlayingCall) playHanoutVoiceClip(code);
                break;
            default:
                // ZERO singing, music, memes or voices while the Adhan is being called!
                if (adhanPlayingCall) return;
                // v7.0.0: 24-Mission LAMA Fluent Neural AI Arabic/Algerian Voices (zero stuttering!)
                if (code >= NativeBridge.AE_MISSION_DONE_BASE && code < NativeBridge.AE_MISSION_DONE_BASE + 24) {
                    playLamaMissionLine(code - NativeBridge.AE_MISSION_DONE_BASE, true);
                    return;
                }
                if (code >= NativeBridge.AE_MISSION_MEET_BASE && code < NativeBridge.AE_MISSION_MEET_BASE + 24) {
                    playLamaMissionLine(code - NativeBridge.AE_MISSION_MEET_BASE, false);
                    return;
                }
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
        if (!gameplayActive) return; // v16.0.0: Never play city/engine/street ambience before entering game!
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

        // v13.0.0: Complete untruncated real human Algerian Adhan — AUTOMATIC near any mosque AND
        //          gentle periodic city-wide afternoon/sunset prayer call (always silences music/voices out of respect!)
        if (adhanPlayer != null) {
            try {
                long now = System.currentTimeMillis();
                boolean nearMosque = (mosqueProx01 > 0.14f);
                boolean scheduledCityCall = (adhanLastFinishedMs == 0L && (now - sessionStartMs) >= 48_000L)
                        || (adhanLastFinishedMs > 0L && (now - adhanLastFinishedMs) >= 360_000L);
                if (!adhanPlayingCall && (manualAdhanActive || nearMosque || scheduledCityCall)) {
                    if (manualAdhanActive || adhanLastFinishedMs == 0L || (now - adhanLastFinishedMs) >= ADHAN_PAUSE_BETWEEN_CALLS_MS) {
                        adhanPlayer.seekTo(0);
                        adhanPlayer.start();
                        adhanPlayingCall = true;
                        enforceHardAdhanSilence();
                        if (subListener != null) {
                            subListener.onSubtitle(
                                    "🕌 حيّ على الصلاة — أذان جامع الجزائر الأعظم (تلقائي · تم كتم الأصوات احتراماً)",
                                    "Complete Algerian Adhan — All voices/music muted out of respect",
                                    false, 5200L);
                        }
                    }
                }
                if (adhanPlayingCall) {
                    // Guarantee ZERO music/voice/ambience slips in while Adhan plays!
                    enforceHardAdhanSilence();
                    float base = manualAdhanActive ? 0.92f : Math.max(0.36f, Math.min(0.90f, mosqueProx01 * 0.92f));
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
            if (introMusicPlayer != null) try { introMusicPlayer.setVolume(0f, 0f); } catch (Throwable ignored) {}
            if (ambPlayer != null) try { ambPlayer.setVolume(0f, 0f); } catch (Throwable ignored) {}
            if (adhanPlayer != null) try { adhanPlayer.setVolume(0f, 0f); } catch (Throwable ignored) {}
            if (chaabiPlayer != null) try { chaabiPlayer.setVolume(0f, 0f); if (chaabiPlayer.isPlaying()) chaabiPlayer.pause(); chaabiPlayingNow = false; } catch (Throwable ignored) {}
        } else if (!gameplayActive && !paused) {
            startIntroMusic();
        } else if (gameplayActive && !paused && ambPlayer != null) {
            try {
                float v = 0.24f * volMaster * volAmbience;
                ambPlayer.setVolume(v, v);
                if (!ambPlayer.isPlaying()) ambPlayer.start();
            } catch (Throwable ignored) {}
        }
        return muted;
    }

    public boolean isMuted() {
        return muted;
    }

    public void onPause() {
        paused = true;
        soundPool.autoPause();
        if (introMusicPlayer != null) try { if (introMusicPlayer.isPlaying()) introMusicPlayer.pause(); } catch (Throwable ignored) {}
        if (ambPlayer != null) try { if (ambPlayer.isPlaying()) ambPlayer.pause(); } catch (Throwable ignored) {}
        if (adhanPlayer != null) try { if (adhanPlayer.isPlaying()) adhanPlayer.pause(); } catch (Throwable ignored) {}
        if (chaabiPlayer != null) try { if (chaabiPlayer.isPlaying()) chaabiPlayer.pause(); chaabiPlayingNow = false; } catch (Throwable ignored) {}
        synchronized (playerLock) {
            if (voicePlayer != null) try { if (voicePlayer.isPlaying()) voicePlayer.pause(); } catch (Throwable ignored) {}
        }
    }

    public void onResume() {
        paused = false;
        soundPool.autoResume();
        if (!gameplayActive) {
            // v16.0.0: Only intro/lobby music resumes on menus — NEVER Algerian street chatter!
            if (introMusicPlayer != null && !muted) try { introMusicPlayer.start(); } catch (Throwable ignored) {}
            return;
        }
        if (ambPlayer != null && !muted) try { ambPlayer.start(); } catch (Throwable ignored) {}
        if (adhanPlayer != null && !muted && adhanPlayingCall) try { adhanPlayer.start(); } catch (Throwable ignored) {}
        synchronized (playerLock) {
            if (voicePlayer != null && !muted) try { voicePlayer.start(); } catch (Throwable ignored) {}
        }
    }

    public void release() {
        stopAndReleaseIntroMusic();
        synchronized (playerLock) { releaseVoicePlayerLocked(); }
        releaseChaabiPlayer();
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
