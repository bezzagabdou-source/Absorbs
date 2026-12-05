package dz.elbahdja.algiers;

import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.media.AudioAttributes;
import android.media.SoundPool;
import android.speech.tts.TextToSpeech;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Random;

public final class AlgiersAudioManager implements TextToSpeech.OnInitListener {

    public interface SubtitleListener {
        void onSubtitle(String ar, String lat, boolean isMeme, long durationMs);
    }

    public static final class VoiceLine {
        public final String ar;
        public final String lat;
        public VoiceLine(String ar, String lat) {
            this.ar = ar;
            this.lat = lat;
        }
    }

    public static final class MemeItem {
        public final String id;
        public final String labelAr;
        public final String speakText;
        public final String lat;
        public final float pitch;
        public final float rate;
        public MemeItem(String id, String labelAr, String speakText, String lat, float pitch, float rate) {
            this.id = id;
            this.labelAr = labelAr;
            this.speakText = speakText;
            this.lat = lat;
            this.pitch = pitch;
            this.rate = rate;
        }
    }

    public static final MemeItem[] ALGERIAN_MEMES = new MemeItem[] {
        new MemeItem("salam", "السلام عليكم بعدا هي لولة 😂", "السلام عليكم بعدا هي لولة!", "Assalamou alaykoum baada hiya lowla!", 1.08f, 1.05f),
        new MemeItem("tahar", "أهرب أطاهر! 🏃‍♂️", "أهرب أطاهر! أهرب!", "Ohrob a Tahar!", 1.18f, 1.18f),
        new MemeItem("samir", "يا سامير يهديك ربي 🚗", "يا سامير يهديك ربي، شوف الطريق!", "Ya Samir yahdik Rabbi!", 1.05f, 1.08f),
        new MemeItem("chakdir", "شاكدير شاكدير؟ 🤔", "شاكدير؟ شاكدير يا صاحبي؟", "Chakdir chakdir ya sahbi?", 1.12f, 1.12f),
        new MemeItem("stingo", "ستينقو الريبوك! 👟", "ستينقو الريبوك يا خويا!", "Stingo Reebok!", 1.15f, 1.10f),
        new MemeItem("mentir", "Arrête de mentir! 🛑", "أحبس الكذب! أريتي دو مونتير!", "Arrete de mentir!", 1.10f, 1.12f),
        new MemeItem("brahim", "ابراهيم ارحمني! 😅", "ابراهيم ارحمني يعيشك!", "Brahim erhamni!", 1.16f, 1.14f),
        new MemeItem("9iw", "قيو 9iw! 💥", "قيو! ما كانش منها!", "9iw! Makanch menha!", 1.24f, 1.20f),
        new MemeItem("marhba", "مرحبا بيك في دزاير 16 🇩🇿", "مرحبا بيك في الجزائر العاصمة ولاية سطاش!", "Marhba bik fel Assima 16!", 1.00f, 1.02f),
        new MemeItem("okhroj", "اخرج اخرج! 🚪", "اخرج اخرج من الطريق!", "Okhroj okhroj!", 1.14f, 1.18f),
        new MemeItem("chbik", "شبيك يا خويا؟ 😤", "شبيك يا خويا، راك هابل؟", "Chbik ya khouya?", 1.06f, 1.10f)
    };

    private final Context ctx;
    private final SubtitleListener listener;
    private final SoundPool pool;
    private final Random rng = new Random();
    private final Map<String, List<VoiceLine>> linesByEvent = new HashMap<>();

    private TextToSpeech tts;
    private boolean ttsReady = false;
    private boolean muted = false;
    private int memeCursor = 0;

    // SoundPool sample IDs
    private int sTmaxIdle, sTmaxRev, sCarSedan, sCarGti, sTireScreech;
    private int sHornDz, sTmaxBeep, sLighter, sInhale, sExhale;
    private int sKrondariClick, sKrondariSlash, sPistolShot, sPistolReload, sCasingClink;
    private int sAmbCity, sVoiceStinger, sMemeStinger;

    // Active looping stream IDs
    private int streamAmb = 0;
    private int streamEngine = 0;
    private int streamScreech = 0;
    private int activeEngineMode = -1; // -1 none, 0 tmax, 1 sedan, 2 gti
    private boolean loadedAmb = false;

    public AlgiersAudioManager(Context context, SubtitleListener subtitleListener) {
        this.ctx = context.getApplicationContext();
        this.listener = subtitleListener;

        AudioAttributes attrs = new AudioAttributes.Builder()
                .setUsage(AudioAttributes.USAGE_GAME)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                .build();
        this.pool = new SoundPool.Builder()
                .setMaxStreams(12)
                .setAudioAttributes(attrs)
                .build();

        this.pool.setOnLoadCompleteListener((sp, sampleId, status) -> {
            if (status == 0 && sampleId == sAmbCity && !loadedAmb) {
                loadedAmb = true;
                startAmbience();
            }
        });

        loadAllWavs();
        loadVoiceLinesJson();
        try {
            tts = new TextToSpeech(this.ctx, this);
        } catch (Throwable ignored) {
            ttsReady = false;
        }
    }

    private int loadWav(String name) {
        try {
            AssetFileDescriptor afd = ctx.getAssets().openFd("audio/" + name);
            int id = pool.load(afd, 1);
            afd.close();
            return id;
        } catch (Throwable ignored) {
            return 0;
        }
    }

    private void loadAllWavs() {
        sTmaxIdle      = loadWav("sfx_tmax_idle.wav");
        sTmaxRev       = loadWav("sfx_tmax_rev.wav");
        sCarSedan      = loadWav("sfx_car_sedan.wav");
        sCarGti        = loadWav("sfx_car_gti.wav");
        sTireScreech   = loadWav("sfx_tire_screech.wav");
        sHornDz        = loadWav("sfx_horn_dz.wav");
        sTmaxBeep      = loadWav("sfx_tmax_beep.wav");
        sLighter       = loadWav("sfx_lighter_flick.wav");
        sInhale        = loadWav("sfx_smoke_inhale.wav");
        sExhale        = loadWav("sfx_smoke_exhale.wav");
        sKrondariClick = loadWav("sfx_krondari_ratchet.wav");
        sKrondariSlash = loadWav("sfx_krondari_slash.wav");
        sPistolShot    = loadWav("sfx_pistol_shot.wav");
        sPistolReload  = loadWav("sfx_pistol_reload.wav");
        sCasingClink   = loadWav("sfx_casing_clink.wav");
        sAmbCity       = loadWav("amb_algiers_city.wav");
        sVoiceStinger  = loadWav("voice_stinger_dz.wav");
        sMemeStinger   = loadWav("meme_stinger_dz.wav");
    }

    private void loadVoiceLinesJson() {
        try (InputStream is = ctx.getAssets().open("data/algerian_voice_lines.json")) {
            ByteArrayOutputStream bos = new ByteArrayOutputStream();
            byte[] buf = new byte[4096];
            int n;
            while ((n = is.read(buf)) != -1) {
                bos.write(buf, 0, n);
            }
            JSONObject root = new JSONObject(bos.toString(StandardCharsets.UTF_8.name()));
            JSONArray arr = root.getJSONArray("lines");
            for (int i = 0; i < arr.length(); i++) {
                JSONObject o = arr.getJSONObject(i);
                String ev = o.optString("event", "PlayerGreeting");
                String ar = o.optString("ar", "");
                String lat = o.optString("lat", "");
                linesByEvent.computeIfAbsent(ev, k -> new ArrayList<>()).add(new VoiceLine(ar, lat));
            }
        } catch (Throwable ignored) {
            // Minimal built-in fallback if asset missing
            List<VoiceLine> fb = new ArrayList<>();
            fb.add(new VoiceLine("السلام عليكم! مرحبا بيك في الجزائر العاصمة ولاية 16!", "Assalamou alaykoum f El Assima 16!"));
            linesByEvent.put("GameStart_ElMadania", fb);
        }
    }

    @Override
    public void onInit(int status) {
        if (status != TextToSpeech.SUCCESS || tts == null) return;
        Locale[] prefs = new Locale[] {
            new Locale("ar", "DZ"),
            new Locale("ar", "MA"),
            new Locale("ar", "TN"),
            new Locale("ar", "EG"),
            new Locale("ar", "SA"),
            new Locale("ar")
        };
        for (Locale loc : prefs) {
            int res = tts.isLanguageAvailable(loc);
            if (res >= TextToSpeech.LANG_AVAILABLE) {
                tts.setLanguage(loc);
                tts.setSpeechRate(1.02f);
                tts.setPitch(0.98f);
                ttsReady = true;
                return;
            }
        }
        // Even if Arabic voice pack isn't downloaded yet, try generic Arabic cleanly
        try {
            tts.setLanguage(new Locale("ar"));
            ttsReady = true;
        } catch (Throwable ignored) {
            ttsReady = false;
        }
    }

    public boolean isMuted() {
        return muted;
    }

    public void toggleMute() {
        muted = !muted;
        if (muted) {
            if (streamAmb != 0) pool.setVolume(streamAmb, 0f, 0f);
            if (streamEngine != 0) pool.setVolume(streamEngine, 0f, 0f);
            if (streamScreech != 0) pool.setVolume(streamScreech, 0f, 0f);
            if (tts != null) tts.stop();
        } else {
            if (streamAmb != 0) pool.setVolume(streamAmb, 0.24f, 0.24f);
            else startAmbience();
        }
    }

    private void startAmbience() {
        if (muted || sAmbCity == 0 || streamAmb != 0) return;
        streamAmb = pool.play(sAmbCity, 0.24f, 0.24f, 0, -1, 1.0f);
    }

    private void playOnce(int sampleId, float vol, float rate) {
        if (muted || sampleId == 0) return;
        pool.play(sampleId, vol, vol, 1, 0, Math.max(0.5f, Math.min(2.0f, rate)));
    }

    public void updateEngineAudio(int mode, int activeVehIdx, float speedKmh, float rpm, float tireSqueal) {
        if (muted) return;
        int wantMode = -1;
        if (mode == 1) wantMode = 0; // Yamaha TMAX 560
        else if (mode == 2) wantMode = (activeVehIdx == 3) ? 2 : 1; // Golf 7 GTI vs Sedan

        if (wantMode != activeEngineMode) {
            if (streamEngine != 0) {
                pool.stop(streamEngine);
                streamEngine = 0;
            }
            activeEngineMode = wantMode;
            int sid = (wantMode == 0) ? (sTmaxRev != 0 ? sTmaxRev : sTmaxIdle)
                    : (wantMode == 2) ? sCarGti
                    : (wantMode == 1) ? sCarSedan : 0;
            if (sid != 0) {
                streamEngine = pool.play(sid, 0.22f, 0.22f, 2, -1, 0.72f);
            }
        }

        if (streamEngine != 0 && wantMode >= 0) {
            float normRpm = (wantMode == 0)
                    ? Math.max(0f, Math.min(1f, (rpm - 1200f) / 6800f))
                    : Math.max(0f, Math.min(1f, (rpm - 800f) / 5600f));
            float rate = 0.65f + normRpm * 1.15f + Math.min(0.18f, speedKmh / 650f);
            float vol = (wantMode == 0 ? 0.30f : 0.24f) + normRpm * 0.28f;
            pool.setRate(streamEngine, Math.max(0.55f, Math.min(1.95f, rate)));
            pool.setVolume(streamEngine, vol, vol);
        }

        // Dynamic tire drift screech loop
        if (tireSqueal > 0.22f && speedKmh > 12f && sTireScreech != 0) {
            float sv = Math.min(0.52f, tireSqueal * 0.45f);
            if (streamScreech == 0) {
                streamScreech = pool.play(sTireScreech, sv, sv, 1, -1, 0.95f + tireSqueal * 0.25f);
            } else {
                pool.setVolume(streamScreech, sv, sv);
            }
        } else if (streamScreech != 0) {
            pool.stop(streamScreech);
            streamScreech = 0;
        }
    }

    public void handleEvent(int code) {
        switch (code) {
            case NativeBridge.AE_LIGHTER_FLICK:  playOnce(sLighter, 0.75f, 1.0f); break;
            case NativeBridge.AE_SMOKE_INHALE:   playOnce(sInhale, 0.62f, 1.0f); break;
            case NativeBridge.AE_SMOKE_EXHALE:   playOnce(sExhale, 0.68f, 1.0f); break;
            case NativeBridge.AE_KRONDARI_CLICK: playOnce(sKrondariClick, 0.85f, 0.96f + rng.nextFloat() * 0.14f); break;
            case NativeBridge.AE_KRONDARI_SLASH: playOnce(sKrondariSlash, 0.80f, 0.95f + rng.nextFloat() * 0.12f); break;
            case NativeBridge.AE_PISTOL_SHOT:    playOnce(sPistolShot, 0.95f, 0.94f + rng.nextFloat() * 0.10f); break;
            case NativeBridge.AE_PISTOL_RELOAD:  playOnce(sPistolReload, 0.82f, 1.0f); break;
            case NativeBridge.AE_CASING_CLINK:   playOnce(sCasingClink, 0.45f, 0.92f + rng.nextFloat() * 0.20f); break;
            case NativeBridge.AE_HORN_DZ:        playOnce(sHornDz, 0.88f, 1.0f); break;
            case NativeBridge.AE_TMAX_BEEP:      playOnce(sTmaxBeep, 0.82f, 1.05f); break;
            case NativeBridge.AE_TRAFFIC_HONK:   playOnce(sHornDz, 0.34f, 0.88f + rng.nextFloat() * 0.22f); break;
            case NativeBridge.AE_CRASH:          playOnce(sMemeStinger, 0.75f, 0.72f); break;

            case NativeBridge.AE_VOICE_START:      speakEvent("GameStart_ElMadania"); break;
            case NativeBridge.AE_VOICE_MAQAM:      speakEvent("PassMaqamEchahid"); break;
            case NativeBridge.AE_VOICE_MOSQUE:     speakEvent("EnterMosqueZone"); break;
            case NativeBridge.AE_VOICE_CASBAH:     speakEvent("EnterCasbahAlley"); break;
            case NativeBridge.AE_VOICE_CAFE:       speakEvent("EnterCafeElBahdja"); break;
            case NativeBridge.AE_VOICE_MOUNT_TMAX: speakEvent("MountTMAX"); break;
            case NativeBridge.AE_VOICE_WHEELIE:    speakEvent("TMAXWheelie"); break;
            case NativeBridge.AE_VOICE_FAST_TMAX:  speakEvent("TMAXHighSpeed"); break;
            case NativeBridge.AE_VOICE_ENTER_CAR:  speakEvent("EnterTaxiOrCar"); break;
            case NativeBridge.AE_VOICE_CRASH:      speakEvent("VehicleCollision"); break;
            case NativeBridge.AE_VOICE_SMOKE:      speakEvent("LightCigarette"); break;
            case NativeBridge.AE_VOICE_EXHALE:     speakEvent("ExhaleSmokeRelax"); break;
            case NativeBridge.AE_VOICE_KRONDARI:   speakEvent("DeployKrondari"); break;
            case NativeBridge.AE_VOICE_PISTOL:     speakEvent("DrawPistol"); break;
            case NativeBridge.AE_VOICE_RELOAD:     speakEvent("PistolReload"); break;
            case NativeBridge.AE_VOICE_HONK_REACT: speakEvent("TrafficHonkReaction"); break;
            case NativeBridge.AE_VOICE_GREET:      speakEvent("PlayerGreeting"); break;
            case NativeBridge.AE_VOICE_HAMMA:
                speakCustom("هبطنا لحديقة التجارب بالحامة... النخيل العالي والبحر الأزرق يردّ الروح!",
                            "Hbatna l-Hadiqat Et-Tajarib bel Hamma!", false, 1.0f, 1.0f);
                break;
            default:
                break;
        }
    }

    public void speakEvent(String eventKey) {
        List<VoiceLine> list = linesByEvent.get(eventKey);
        if (list == null || list.isEmpty()) return;
        VoiceLine vl = list.get(rng.nextInt(list.size()));
        playOnce(sVoiceStinger, 0.32f, 1.0f);
        speakCustom(vl.ar, vl.lat, false, 0.98f, 1.02f);
    }

    public void playNextMeme() {
        playMemeIndex(memeCursor % ALGERIAN_MEMES.length);
        memeCursor++;
    }

    public void playMemeIndex(int index) {
        if (index < 0 || index >= ALGERIAN_MEMES.length) return;
        MemeItem m = ALGERIAN_MEMES[index];
        playOnce(sMemeStinger, 0.85f, 1.0f);
        speakCustom(m.labelAr, m.lat, true, m.pitch, m.rate, m.speakText);
    }

    private void speakCustom(String arDisplay, String lat, boolean isMeme, float pitch, float rate) {
        speakCustom(arDisplay, lat, isMeme, pitch, rate, arDisplay);
    }

    private void speakCustom(String arDisplay, String lat, boolean isMeme, float pitch, float rate, String speakText) {
        if (listener != null) {
            long dur = Math.max(2800L, Math.min(6000L, arDisplay.length() * 68L));
            listener.onSubtitle(arDisplay, lat, isMeme, dur);
        }
        if (!muted && ttsReady && tts != null) {
            try {
                tts.setPitch(pitch);
                tts.setSpeechRate(rate);
                tts.speak(speakText, TextToSpeech.QUEUE_FLUSH, null, "dz_" + System.nanoTime());
            } catch (Throwable ignored) {}
        }
    }

    public void onPause() {
        pool.autoPause();
        if (tts != null) tts.stop();
    }

    public void onResume() {
        if (!muted) pool.autoResume();
    }

    public void release() {
        try { pool.release(); } catch (Throwable ignored) {}
        if (tts != null) {
            try { tts.stop(); tts.shutdown(); } catch (Throwable ignored) {}
            tts = null;
        }
    }
}
