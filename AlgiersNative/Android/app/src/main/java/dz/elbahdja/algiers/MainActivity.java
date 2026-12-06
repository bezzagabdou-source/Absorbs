package dz.elbahdja.algiers;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.content.res.AssetFileDescriptor;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.SurfaceTexture;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.media.MediaPlayer;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.Surface;
import android.view.TextureView;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.InputStream;
import java.util.Locale;

/**
 * Main fullscreen native Android Activity for ALGER HOMTI v4.0.0 ULTRA (الجزائر حومتي 16).
 * Pure Native C++20 NDK + OpenGL ES 3.0 + Java/JNI — zero WebView, zero JavaScript!
 *
 * Launch flow:
 *  - Fullscreen 1080p MP4 intro video (assets/video/intro_alger_homti.mp4) behind the
 *    legendary alpha-keyed ALGER HOMTI logo (fallback: ElBahdja_Splash.jpg).
 *  - Live 72-GLB progressive streaming progress bar right on the intro screen.
 *  - Huge transparent glassmorphic 6-tab Settings & 26-Vehicle Garage menu over the live 3D city!
 */
public final class MainActivity extends Activity {

    private AlgiersGLSurfaceView glView;
    private FrameLayout rootFrame;
    private AlgiersHudOverlay hudView;
    private AlgiersContextPanels contextPanels;
    private AlgiersAudioManager audio;
    private AlgiersAiBrain aiBrain;
    private AlgiersSettingsOverlay settingsOverlay;
    private AlgiersShowroomDialogs.Host showroomHost;
    private AlgiersLobbyView lobbyView;
    private AlgiersStoryIntroOverlay storyOverlay;
    private FrameLayout splashOverlay;
    private TextureView introVideoView;
    private MediaPlayer introMediaPlayer;
    private Surface introVideoSurface;
    private View memeDrawer;

    private static final String SAVE_PREFS = "alger_homti_v6_save";
    private static final String KEY_STORY_SEEN = "story_intro_v10_seen";
    private final Handler uiHandler = new Handler(Looper.getMainLooper());
    private final float[] hudTelemetry = new float[NativeBridge.HUD_TELEMETRY_SIZE];
    private final int[] audioEventBuf = new int[32];
    private boolean started = false;
    private boolean saveRestored = false;
    private int lastSavedDirtyCounter = -1;
    private boolean phoneCallActive = false;

    private float keyFwd, keyBack, keyLeft, keyRight;
    private boolean keySprint;

    private final Runnable telemetryTick = new Runnable() {
        @Override
        public void run() {
            if (glView != null && hudView != null) {
                NativeBridge.nativeCopyHudTelemetry(hudTelemetry);
                if (started) {
                    String plate = NativeBridge.nativeGetActivePlate();
                    String vehName = NativeBridge.nativeGetActiveVehicleNameAr();
                    boolean mutedNow = (audio != null && audio.isMuted());
                    hudView.updateTelemetry(hudTelemetry, plate, vehName, mutedNow);
                    if (contextPanels != null) {
                        contextPanels.updateState(hudTelemetry, audio);
                    }
                    int nEv = NativeBridge.nativeDrainAudioEvents(audioEventBuf);
                    for (int i = 0; i < nEv; i++) {
                        if (audio != null) audio.handleEvent(audioEventBuf[i]);
                    }
                    if (audio != null) {
                        int mode = Math.round(hudTelemetry[8]);
                        int vehIdx = Math.round(hudTelemetry[9]);
                        audio.updateEngineAudio(mode, vehIdx,
                                hudTelemetry[4], hudTelemetry[5], hudTelemetry[25], hudTelemetry[31]);
                        audio.updateCafeChaabiAudio(hudTelemetry[112]);
                    }
                    if (settingsOverlay != null && settingsOverlay.getVisibility() == View.VISIBLE) {
                        settingsOverlay.refreshDiagnostics();
                    }
                    // Auto-save progress cleanly whenever mission / dinar / upgrade changes!
                    if (hudTelemetry.length > 148) {
                        int dc = Math.round(hudTelemetry[147]);
                        if (lastSavedDirtyCounter >= 0 && dc != lastSavedDirtyCounter) {
                            persistProgress(false);
                        }
                        lastSavedDirtyCounter = dc;
                    }
                } else if (lobbyView != null) {
                    int loaded = glView.getLoadedGlbCount();
                    int total = Math.max(glView.getTotalGlbCount(), NativeBridge.EXT_GLB_COUNT);
                    lobbyView.updateLoadProgress(loaded, total);
                }
            }
            uiHandler.postDelayed(this, started ? 25L : 180L);
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xFF040E18);

        // 1. Real Human Algerian Voice, Meme & Complete Untruncated Adhan Engine (strict silence during Adhan!)
        audio = new AlgiersAudioManager(this, (ar, lat, isMeme, durMs) ->
                uiHandler.post(() -> { if (hudView != null) hudView.showSubtitle(ar, lat, isMeme, durMs); }));

        // 2. Native C++20 / OpenGL ES 3.0 3D Algiers World Surface + 72-GLB Streamer
        glView = new AlgiersGLSurfaceView(this, new AlgiersGLSurfaceView.FrameCallback() {
            @Override public void onFrameTick() {}
            @Override public void onInitFailed(String reason) {
                uiHandler.post(() -> {
                    if (lobbyView != null) lobbyView.setLoadError("GLES 3.0 Error: " + reason);
                });
            }
        });
        rootFrame = root;
        root.addView(glView, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        showroomHost = new AlgiersShowroomDialogs.Host() {
            @Override public float[] getTelemetry() { return hudTelemetry; }
            @Override public void applySetting(int key, float value) {
                if (glView != null) glView.applySetting(key, value);
            }
            @Override public AlgiersAudioManager getAudio() { return audio; }
            @Override public void showSubtitle(String ar, String en, boolean highlight, long durationMs) {
                if (hudView != null) hudView.showSubtitle(ar, en, highlight, durationMs);
            }
        };

        // 3. 60 FPS Native Canvas RTL Arabic HUD & Multi-Touch Controls
        hudView = new AlgiersHudOverlay(this, new AlgiersHudOverlay.HudActionListener() {
            @Override public void onOpenMemeDrawer() {
                if (memeDrawer != null) {
                    memeDrawer.setVisibility(memeDrawer.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE);
                }
            }
            @Override public void onQuickMeme() {
                if (audio != null) audio.playNextMeme();
            }
            @Override public void onToggleMute() {
                if (audio != null) audio.toggleMute();
            }
            @Override public void onCycleQuality(int nextQuality) {
                glView.applyQuality(nextQuality);
                String[] qAr = {"منخفض", "متوسط", "عالي HD", "4K فائق"};
                int qi = Math.max(0, Math.min(3, nextQuality));
                hudView.showSubtitle("🎨 جودة الرسوم: " + qAr[qi], "Graphics preset: " + qAr[qi], false, 2000L);
            }
            @Override public void onOpenSettings() {
                openSettingsPanel(0);
            }
            @Override public void onTogglePhoneCall() {
                toggleHeroPhoneCall();
            }
            @Override public void onOpenHanoutOmar() {
                AlgiersShowroomDialogs.openHanoutAmmiOmar(MainActivity.this, showroomHost);
            }
            @Override public void onOpenVehicleShowroom() {
                AlgiersShowroomDialogs.openVehicleShowroom(MainActivity.this, showroomHost);
            }
            @Override public void onOpenWeaponArmory() {
                AlgiersShowroomDialogs.openWeaponArmory(MainActivity.this, showroomHost);
            }
        });
        aiBrain = new AlgiersAiBrain(this);
        hudView.setVisibility(View.GONE);
        root.addView(hudView, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 4. Slide-over Algerian Meme & Voice Soundboard Drawer
        memeDrawer = buildMemeDrawer();
        memeDrawer.setVisibility(View.GONE);
        root.addView(memeDrawer);

        // 5. Massive Modern Transparent Glassmorphic 6-Tab Settings & 26-Vehicle Garage Overlay
        settingsOverlay = new AlgiersSettingsOverlay(this, new AlgiersSettingsOverlay.Callback() {
            @Override public void onSettingChanged(int key, float value) {
                glView.applySetting(key, value);
            }
            @Override public void onQualityPresetChanged(int qualityLevel) {
                glView.applyQuality(qualityLevel);
            }
            @Override public void onCloseSettings() {
                settingsOverlay.setVisibility(View.GONE);
                if (!started) enterGame(false, 0);
            }
            @Override public void onReplayIntroVideo() {
                settingsOverlay.setVisibility(View.GONE);
                launchStoryIntro(false);
            }
            @Override public void onMasterVol(float v)   { if (audio != null) audio.setMasterVolume(v); }
            @Override public void onEngineVol(float v)   { if (audio != null) audio.setEngineVolume(v); }
            @Override public void onVoiceVol(float v)    { if (audio != null) audio.setVoiceVolume(v); }
            @Override public void onAdhanVol(float v)    { if (audio != null) audio.setAdhanVolume(v); }
            @Override public void onAmbienceVol(float v) { if (audio != null) audio.setAmbienceVolume(v); }
            @Override public void onToggleAdhan() {
                if (audio != null) audio.toggleAdhanNow();
            }
            @Override public void onToggleMute() {
                if (audio != null) audio.toggleMute();
            }
            @Override public boolean isMuted()         { return audio != null && audio.isMuted(); }
            @Override public boolean isAdhanPlaying()  { return audio != null && audio.isAdhanPlaying(); }
            @Override public int getLoadedGlbCount()   { return glView != null ? glView.getLoadedGlbCount() : 0; }
            @Override public int getTotalGlbCount()    { return glView != null ? glView.getTotalGlbCount() : NativeBridge.EXT_GLB_COUNT; }
            @Override public float getFps()            { return hudTelemetry[26]; }
            @Override public long getCurrentDinar()    { return hudTelemetry.length > 105 ? Math.round(hudTelemetry[105]) : 3000L; }
            @Override public int getTurboLevel()       { return hudTelemetry.length > 138 ? Math.round(hudTelemetry[138]) : 0; }
            @Override public int getTmaxTuneLevel()    { return hudTelemetry.length > 139 ? Math.round(hudTelemetry[139]) : 0; }
            @Override public void onSaveProgressNow()  { persistProgress(true); }
            @Override public String getOptionalAiKey() { return aiBrain != null ? aiBrain.getSavedUserKey() : ""; }
            @Override public void onSaveOptionalAiKey(String key) {
                if (aiBrain != null) {
                    aiBrain.setSavedUserKey(key);
                    boolean has = aiBrain.hasUserKey();
                    if (hudView != null) {
                        hudView.showSubtitle(
                                has ? "✅ تم حفظ مفتاح AI الاختياري محليًا على جهازك فقط."
                                    : "📴 تم تفعيل الوضع المحلي الكامل بدون إنترنت (100% Offline).",
                                has ? "Optional AI key saved locally" : "Offline local Darija mode active",
                                false, 3200L);
                    }
                }
            }
        });
        settingsOverlay.setVisibility(View.GONE);

        // 5b. Context-Aware Mosque Auto-Qamis + Ordered Salat Guidance + Grand Chaabi Cafe Panels (zero overlap!)
        contextPanels = new AlgiersContextPanels(this, new AlgiersContextPanels.Callbacks() {
            @Override public void onSelectPrayer(int prayerIdx) {
                if (glView != null) glView.applySetting(NativeBridge.SET_SALAT_SELECT, prayerIdx);
            }
            @Override public void onStartPrayer() {
                if (glView != null) glView.applySetting(NativeBridge.SET_SALAT_ACTION, 1f);
            }
            @Override public void onNextSalatRukn() {
                if (glView != null) glView.applySetting(NativeBridge.SET_SALAT_ACTION, 2f);
            }
            @Override public void onCancelPrayer() {
                if (glView != null) glView.applySetting(NativeBridge.SET_SALAT_ACTION, 3f);
            }
            @Override public void onToggleSalatAuto(boolean auto) {
                if (glView != null) glView.applySetting(NativeBridge.SET_SALAT_AUTO, auto ? 1f : 0f);
            }
            @Override public void onCafePlayPause() {
                if (audio != null) audio.toggleCafePlayPause();
            }
            @Override public void onCafePrev() {
                if (audio != null) audio.prevCafeTrack();
            }
            @Override public void onCafeNext() {
                if (audio != null) audio.nextCafeTrack();
            }
            @Override public void onCafeVolume(float vol01) {
                if (audio != null) audio.setCafeVolume(vol01);
            }
            @Override public void onCafeToggleSit() {
                if (glView != null) glView.applySetting(NativeBridge.SET_CAFE_SIT, -1f);
            }
        });
        contextPanels.setVisibility(View.GONE);
        root.addView(contextPanels, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        root.addView(settingsOverlay, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 6. Fullscreen Cinematic MP4 Intro Video + Legendary ALGER HOMTI Logo Launch Screen
        splashOverlay = buildLaunchOverlay();
        root.addView(splashOverlay, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        setContentView(root);
        applyImmersiveFullscreen();
        NativeBridge.nativeSetPaused(true);
        uiHandler.post(telemetryTick);
    }

    private FrameLayout buildLaunchOverlay() {
        SharedPreferences sp = getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE);
        boolean storyPending = !sp.getBoolean(KEY_STORY_SEEN, false);
        long savedDinar = sp.getBoolean("has_save", false) ? sp.getInt("dinar", 3000) : 3000L;
        int savedDone = sp.getBoolean("has_save", false) ? sp.getInt("completed", 0) : 0;

        lobbyView = new AlgiersLobbyView(this, new AlgiersLobbyView.Callbacks() {
            @Override public void onPlayPressed() {
                SharedPreferences p = getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE);
                if (!p.getBoolean(KEY_STORY_SEEN, false)) {
                    launchStoryIntro(true);
                } else {
                    enterGame(false, 0);
                }
            }
            @Override public void onWatchStoryPressed() {
                launchStoryIntro(false);
            }
            @Override public void onOpenGaragePressed() {
                enterGame(false, 0);
                uiHandler.postDelayed(() ->
                        AlgiersShowroomDialogs.openVehicleShowroom(MainActivity.this, showroomHost), 120L);
            }
            @Override public void onOpenHanoutPressed() {
                enterGame(false, 0);
                uiHandler.postDelayed(() ->
                        AlgiersShowroomDialogs.openHanoutAmmiOmar(MainActivity.this, showroomHost), 160L);
            }
            @Override public void onOpenCafePressed() {
                enterGame(false, 0);
                if (glView != null) glView.applySetting(NativeBridge.SET_TELEPORT_SPOT, 2f);
            }
            @Override public void onOpenSettingsPressed() {
                enterGame(true, 0);
            }
            @Override public void onToggleMutePressed() {
                if (audio != null) audio.toggleMute();
            }
            @Override public boolean isAudioMuted() {
                return audio != null && audio.isMuted();
            }
            @Override public void onVideoSurfaceAvailable(SurfaceTexture st, int w, int h) {
                startIntroVideo(st, w, h);
            }
            @Override public void onVideoSurfaceSizeChanged(SurfaceTexture st, int w, int h) {
                updateIntroVideoCrop(w, h);
            }
            @Override public void onVideoSurfaceDestroyed() {
                releaseIntroVideo();
            }
        }, storyPending, savedDinar, savedDone);

        introVideoView = lobbyView.getBackgroundVideoView();
        return lobbyView;
    }

    /** Launches the fullscreen 62-second 1080p Algerian Darija story intro film (LAMA vs AMMAR). */
    private void launchStoryIntro(boolean markFirstSeen) {
        if (rootFrame == null) {
            enterGame(false, 0);
            return;
        }
        if (markFirstSeen) {
            getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE)
                    .edit().putBoolean(KEY_STORY_SEEN, true).apply();
            if (lobbyView != null) lobbyView.setFirstLaunchBadge(false);
        }
        if (storyOverlay != null) {
            storyOverlay.releasePlayer();
            rootFrame.removeView(storyOverlay);
            storyOverlay = null;
        }
        started = false;
        releaseIntroVideo();
        NativeBridge.nativeSetPaused(true);
        if (audio != null) audio.onPause();
        if (lobbyView != null) {
            lobbyView.pauseAnimations();
            lobbyView.setVisibility(View.GONE);
        }
        if (hudView != null) hudView.setVisibility(View.GONE);
        if (contextPanels != null) contextPanels.setVisibility(View.GONE);
        if (memeDrawer != null) memeDrawer.setVisibility(View.GONE);

        boolean mutedNow = (audio != null && audio.isMuted());
        storyOverlay = new AlgiersStoryIntroOverlay(this, mutedNow, skipped -> {
            storyOverlay = null;
            if (audio != null) audio.onResume();
            enterGame(false, 0);
            if (hudView != null) {
                hudView.showSubtitle(
                        "🔥 الفصل الأول: نهضت من الغدرة يا لاما! انتقم من عصابة عمّار وسيطر على العاصمة 16!",
                        "CHAPTER I: You rose from Ammar's ambush — reclaim Algiers 16!",
                        true, 6200L);
            }
        });
        rootFrame.addView(storyOverlay, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        applyImmersiveFullscreen();
    }

    private void startIntroVideo(SurfaceTexture st, int viewW, int viewH) {
        releaseIntroVideo();
        try {
            AssetFileDescriptor afd = getAssets().openFd("video/intro_alger_homti.mp4");
            MediaPlayer mp = new MediaPlayer();
            mp.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
            afd.close();
            introVideoSurface = new Surface(st);
            mp.setSurface(introVideoSurface);
            mp.setLooping(true);
            mp.setVolume(0f, 0f); // Pure cinematic visuals — zero music conflict with Adhan!
            mp.setOnPreparedListener(player -> {
                updateIntroVideoCrop(viewW, viewH);
                try { player.start(); } catch (Throwable ignored) {}
            });
            mp.setOnErrorListener((p, what, extra) -> true);
            mp.prepareAsync();
            introMediaPlayer = mp;
        } catch (Throwable ignored) {
            // Fallback splash image underneath stays crisp & visible
        }
    }

    private void updateIntroVideoCrop(int viewW, int viewH) {
        if (introMediaPlayer == null || introVideoView == null || viewW <= 0 || viewH <= 0) return;
        try {
            int vw = introMediaPlayer.getVideoWidth();
            int vh = introMediaPlayer.getVideoHeight();
            if (vw <= 0 || vh <= 0) return;
            float sx = (float) viewW / vw;
            float sy = (float) viewH / vh;
            float maxS = Math.max(sx, sy);
            Matrix m = new Matrix();
            m.setScale(maxS / sx, maxS / sy, viewW * 0.5f, viewH * 0.5f);
            introVideoView.setTransform(m);
        } catch (Throwable ignored) {}
    }

    private void releaseIntroVideo() {
        if (introMediaPlayer != null) {
            try { introMediaPlayer.stop(); } catch (Throwable ignored) {}
            try { introMediaPlayer.release(); } catch (Throwable ignored) {}
            introMediaPlayer = null;
        }
        if (introVideoSurface != null) {
            try { introVideoSurface.release(); } catch (Throwable ignored) {}
            introVideoSurface = null;
        }
    }

    private void showIntroOverlay() {
        started = false;
        NativeBridge.nativeSetPaused(true);
        hudView.setVisibility(View.GONE);
        if (contextPanels != null) contextPanels.setVisibility(View.GONE);
        if (memeDrawer != null) memeDrawer.setVisibility(View.GONE);
        splashOverlay.setVisibility(View.VISIBLE);
        if (lobbyView != null) {
            SharedPreferences sp = getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE);
            lobbyView.setFirstLaunchBadge(!sp.getBoolean(KEY_STORY_SEEN, false));
            if (sp.getBoolean("has_save", false)) {
                lobbyView.updateSavedStats(sp.getInt("dinar", 3000), sp.getInt("completed", 0));
            }
            lobbyView.refreshMuteIcon();
            lobbyView.resumeAnimations();
        }
        if (introVideoView != null && introVideoView.isAvailable()) {
            startIntroVideo(introVideoView.getSurfaceTexture(), introVideoView.getWidth(), introVideoView.getHeight());
        }
    }

    private void enterGame(boolean openSettings, int initialTab) {
        started = true;
        releaseIntroVideo();
        if (lobbyView != null) lobbyView.pauseAnimations();
        splashOverlay.setVisibility(View.GONE);
        hudView.setVisibility(View.VISIBLE);
        if (contextPanels != null) contextPanels.setVisibility(View.VISIBLE);
        if (!saveRestored) {
            saveRestored = true;
            restoreProgress();
        }
        NativeBridge.nativeSetPaused(false);
        if (openSettings) {
            openSettingsPanel(initialTab);
        } else {
            hudView.showSubtitle(
                    "🇩🇿 أهلاً LAMA في ALGER HOMTI v7.0.0 ULTRA — 24 حيًا · 24 مهمة عصابات بصوت AI عربي!",
                    "Welcome LAMA · ALGER HOMTI v7.0.0 ULTRA · 24 Districts · 24 Gang Missions",
                    false, 5200L);
        }
    }

    private void restoreProgress() {
        if (glView == null) return;
        try {
            SharedPreferences sp = getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE);
            if (!sp.getBoolean("has_save", false)) return;
            int dinar = sp.getInt("dinar", 3000);
            int mId = sp.getInt("mission_id", 0);
            int completed = sp.getInt("completed", 0);
            int upgrades = sp.getInt("upgrades", 0);
            int respect = sp.getInt("respect_xp", 0);
            glView.applySetting(NativeBridge.SET_SAVE_DINAR, dinar);
            glView.applySetting(NativeBridge.SET_SAVE_MISSION_ID, mId);
            glView.applySetting(NativeBridge.SET_SAVE_COMPLETED, completed);
            glView.applySetting(NativeBridge.SET_SAVE_UPGRADES, upgrades);
            glView.applySetting(NativeBridge.SET_SAVE_RESPECT, respect);
        } catch (Throwable ignored) {}
    }

    private void persistProgress(boolean notifyUser) {
        if (!started || hudTelemetry.length <= 154) return;
        try {
            int dinar = Math.max(0, Math.round(hudTelemetry[105]));
            int mId = Math.max(0, Math.round(hudTelemetry[128]));
            int completed = Math.max(0, Math.round(hudTelemetry[134]));
            int upgrades = Math.max(0, Math.round(hudTelemetry[148]));
            int respect = Math.max(0, Math.round(hudTelemetry[154]));
            SharedPreferences sp = getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE);
            sp.edit()
                    .putBoolean("has_save", true)
                    .putInt("dinar", dinar)
                    .putInt("mission_id", mId)
                    .putInt("completed", completed)
                    .putInt("upgrades", upgrades)
                    .putInt("respect_xp", respect)
                    .apply();
            if (notifyUser && hudView != null) {
                hudView.showSubtitle(
                        String.format(Locale.US, "💾 تم حفظ تقدم LAMA تلقائيًا (%,d دج · XP %d · المهمة #%d)", dinar, respect, mId + 1),
                        "LAMA progress saved locally", false, 2800L);
            }
        } catch (Throwable ignored) {}
    }

    private void toggleHeroPhoneCall() {
        phoneCallActive = !phoneCallActive;
        if (glView != null) {
            glView.applySetting(NativeBridge.SET_HERO_PHONE_CALL, phoneCallActive ? 1f : 0f);
        }
        if (phoneCallActive && aiBrain != null && hudView != null) {
            int dIdx = Math.max(0, Math.round(hudTelemetry[18]));
            long dzd = hudTelemetry.length > 105 ? Math.round(hudTelemetry[105]) : 3000L;
            int mId = hudTelemetry.length > 128 ? Math.round(hudTelemetry[128]) : 0;
            aiBrain.requestPhoneCallLine(dIdx, dzd, mId, (ar, lat) -> {
                if (hudView != null) hudView.showSubtitle(ar, lat, false, 5400L);
            });
            uiHandler.postDelayed(() -> {
                if (phoneCallActive) {
                    phoneCallActive = false;
                    if (glView != null) glView.applySetting(NativeBridge.SET_HERO_PHONE_CALL, 0f);
                }
            }, 6200L);
        } else if (hudView != null) {
            hudView.showSubtitle("📵 تم إنهاء المكالمة.", "Call ended", false, 1600L);
        }
    }

    private void openSettingsPanel(int tabIdx) {
        if (memeDrawer != null) memeDrawer.setVisibility(View.GONE);
        settingsOverlay.openTab(tabIdx);
        settingsOverlay.setVisibility(View.VISIBLE);
    }

    private Bitmap loadAssetBitmap(String path) {
        try (InputStream is = getAssets().open(path)) {
            return BitmapFactory.decodeStream(is);
        } catch (Throwable ignored) {
            return null;
        }
    }

    private Button makeIntroBtn(String text, int fill, int stroke, int textCol, float sp, float dp) {
        Button b = new Button(this);
        b.setText(text);
        b.setAllCaps(false);
        b.setTextColor(textCol);
        b.setTextSize(sp);
        b.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable g = new GradientDrawable();
        g.setColor(fill);
        g.setCornerRadius(16 * dp);
        g.setStroke((int)(1.8f * dp), stroke);
        b.setBackground(g);
        return b;
    }

    private View buildMemeDrawer() {
        float dp = getResources().getDisplayMetrics().density;
        FrameLayout.LayoutParams flp = new FrameLayout.LayoutParams((int)(260 * dp), ViewGroup.LayoutParams.MATCH_PARENT);
        flp.gravity = Gravity.END;

        LinearLayout panel = new LinearLayout(this);
        panel.setLayoutParams(flp);
        panel.setOrientation(LinearLayout.VERTICAL);
        GradientDrawable pbg = new GradientDrawable();
        pbg.setColor(0xCC061828);
        pbg.setStroke((int)(1.2f * dp), 0x99FACA16);
        panel.setBackground(pbg);
        panel.setPadding((int)(12 * dp), (int)(12 * dp), (int)(12 * dp), (int)(12 * dp));

        LinearLayout hdr = new LinearLayout(this);
        hdr.setOrientation(LinearLayout.HORIZONTAL);
        hdr.setGravity(Gravity.CENTER_VERTICAL);
        TextView tv = new TextView(this);
        tv.setText("🎙️ أصوات وميمز جزائرية حقيقية");
        tv.setTextColor(0xFFFACA16);
        tv.setTextSize(13f);
        tv.setTypeface(Typeface.DEFAULT_BOLD);
        hdr.addView(tv, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        Button close = new Button(this);
        close.setText("✕");
        close.setTextColor(Color.WHITE);
        close.setBackgroundColor(0x99B81D24);
        close.setOnClickListener(v -> memeDrawer.setVisibility(View.GONE));
        hdr.addView(close, new LinearLayout.LayoutParams((int)(38 * dp), (int)(36 * dp)));
        panel.addView(hdr);

        Button adhanBtn = new Button(this);
        adhanBtn.setText("🕌 تشغيل الأذان الكامل (صمت تلقائي)");
        adhanBtn.setAllCaps(false);
        adhanBtn.setTextColor(Color.WHITE);
        adhanBtn.setTextSize(12f);
        adhanBtn.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable aBg = new GradientDrawable();
        aBg.setColor(0xCC006B3B);
        aBg.setCornerRadius(10 * dp);
        aBg.setStroke((int)(1.4f * dp), 0xFFFACA16);
        adhanBtn.setBackground(aBg);
        adhanBtn.setOnClickListener(v -> {
            if (audio != null) {
                boolean on = audio.toggleAdhanNow();
                adhanBtn.setText(on ? "🕌 إيقاف الأذان الجزائري" : "🕌 تشغيل الأذان الكامل (صمت تلقائي)");
            }
        });
        LinearLayout.LayoutParams alp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, (int)(42 * dp));
        alp.setMargins(0, (int)(8 * dp), 0, (int)(4 * dp));
        panel.addView(adhanBtn, alp);

        ScrollView sv = new ScrollView(this);
        LinearLayout list = new LinearLayout(this);
        list.setOrientation(LinearLayout.VERTICAL);
        list.setPadding(0, (int)(8 * dp), 0, (int)(8 * dp));

        for (int i = 0; i < AlgiersAudioManager.ALGERIAN_MEMES.length; i++) {
            final int idx = i;
            AlgiersAudioManager.MemeItem m = AlgiersAudioManager.ALGERIAN_MEMES[i];
            Button mb = new Button(this);
            mb.setText(m.labelAr);
            mb.setAllCaps(false);
            mb.setTextColor(Color.WHITE);
            mb.setTextSize(12f);
            mb.setGravity(Gravity.CENTER);
            GradientDrawable bg = new GradientDrawable();
            bg.setColor(0xAA102A3E);
            bg.setCornerRadius(10 * dp);
            bg.setStroke((int)(1 * dp), 0x88FACA16);
            mb.setBackground(bg);
            mb.setOnClickListener(v -> {
                if (audio != null) audio.playMemeIndex(idx);
                memeDrawer.setVisibility(View.GONE);
            });
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, (int)(40 * dp));
            lp.setMargins(0, 0, 0, (int)(6 * dp));
            list.addView(mb, lp);
        }
        sv.addView(list);
        panel.addView(sv, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        return panel;
    }

    private LinearLayout.LayoutParams wrapParams(int l, int t, int r, int b) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.setMargins(l, t, r, b);
        return lp;
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == KeyEvent.KEYCODE_ESCAPE || keyCode == KeyEvent.KEYCODE_BACK) {
            if (storyOverlay != null) {
                storyOverlay.finishWithCinematicTransition(true);
                return true;
            }
            if (settingsOverlay != null && settingsOverlay.getVisibility() == View.VISIBLE) {
                settingsOverlay.setVisibility(View.GONE);
                return true;
            }
            if (memeDrawer != null && memeDrawer.getVisibility() == View.VISIBLE) {
                memeDrawer.setVisibility(View.GONE);
                return true;
            }
            if (started) {
                openSettingsPanel(0);
                return true;
            }
        }
        if (!started) {
            if (storyOverlay == null && (keyCode == KeyEvent.KEYCODE_ENTER || keyCode == KeyEvent.KEYCODE_SPACE)) {
                SharedPreferences p = getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE);
                if (!p.getBoolean(KEY_STORY_SEEN, false)) launchStoryIntro(true);
                else enterGame(false, 0);
                return true;
            }
            return super.onKeyDown(keyCode, event);
        }
        switch (keyCode) {
            case KeyEvent.KEYCODE_W: case KeyEvent.KEYCODE_DPAD_UP:    keyFwd = 1f; pushKeys(); return true;
            case KeyEvent.KEYCODE_S: case KeyEvent.KEYCODE_DPAD_DOWN:  keyBack = 1f; pushKeys(); return true;
            case KeyEvent.KEYCODE_A: case KeyEvent.KEYCODE_DPAD_LEFT:  keyLeft = 1f; pushKeys(); return true;
            case KeyEvent.KEYCODE_D: case KeyEvent.KEYCODE_DPAD_RIGHT: keyRight = 1f; pushKeys(); return true;
            case KeyEvent.KEYCODE_SHIFT_LEFT: keySprint = true; pushKeys(); return true;
            case KeyEvent.KEYCODE_F: NativeBridge.nativeTriggerAction(NativeBridge.ACT_MOUNT_TOGGLE, 0); return true;
            case KeyEvent.KEYCODE_C: NativeBridge.nativeTriggerAction(NativeBridge.ACT_SMOKE_TOGGLE, 0); return true;
            case KeyEvent.KEYCODE_1: NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 0); return true;
            case KeyEvent.KEYCODE_2: NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 1); return true;
            case KeyEvent.KEYCODE_3: NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 2); return true;
            case KeyEvent.KEYCODE_R: NativeBridge.nativeTriggerAction(NativeBridge.ACT_RELOAD, 0); return true;
            case KeyEvent.KEYCODE_H: NativeBridge.nativeTriggerAction(NativeBridge.ACT_HORN, 0); return true;
            case KeyEvent.KEYCODE_G: NativeBridge.nativeTriggerAction(NativeBridge.ACT_GREET, 0); return true;
            case KeyEvent.KEYCODE_T: NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_TIME, 0); return true;
            case KeyEvent.KEYCODE_V: NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_VEHICLE, 0); return true;
            case KeyEvent.KEYCODE_L: NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_LACOSTE, 0); return true;
            case KeyEvent.KEYCODE_M: if (audio != null) audio.playNextMeme(); return true;
            default: return super.onKeyDown(keyCode, event);
        }
    }

    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        switch (keyCode) {
            case KeyEvent.KEYCODE_W: case KeyEvent.KEYCODE_DPAD_UP:    keyFwd = 0f; pushKeys(); return true;
            case KeyEvent.KEYCODE_S: case KeyEvent.KEYCODE_DPAD_DOWN:  keyBack = 0f; pushKeys(); return true;
            case KeyEvent.KEYCODE_A: case KeyEvent.KEYCODE_DPAD_LEFT:  keyLeft = 0f; pushKeys(); return true;
            case KeyEvent.KEYCODE_D: case KeyEvent.KEYCODE_DPAD_RIGHT: keyRight = 0f; pushKeys(); return true;
            case KeyEvent.KEYCODE_SHIFT_LEFT: keySprint = false; pushKeys(); return true;
            default: return super.onKeyUp(keyCode, event);
        }
    }

    private void pushKeys() {
        float mx = keyRight - keyLeft;
        float my = keyFwd - keyBack;
        NativeBridge.nativeSetMoveStick(mx, my);
        NativeBridge.nativeSetDrivingControls(keyFwd, keyBack, mx, false, false);
        NativeBridge.nativeSetHoldFlags(keySprint, false, false, false);
    }

    @SuppressWarnings("deprecation")
    private void applyImmersiveFullscreen() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController wic = getWindow().getInsetsController();
            if (wic != null) {
                wic.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                wic.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                            | View.SYSTEM_UI_FLAG_FULLSCREEN
                            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) applyImmersiveFullscreen();
    }

    @Override
    protected void onPause() {
        super.onPause();
        persistProgress(false);
        NativeBridge.nativeSetPaused(true);
        if (lobbyView != null) lobbyView.pauseAnimations();
        if (introMediaPlayer != null) try { if (introMediaPlayer.isPlaying()) introMediaPlayer.pause(); } catch (Throwable ignored) {}
        if (audio != null) audio.onPause();
        if (glView != null) glView.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        applyImmersiveFullscreen();
        if (glView != null) glView.onResume();
        if (storyOverlay == null && audio != null) audio.onResume();
        if (!started && storyOverlay == null && lobbyView != null && lobbyView.getVisibility() == View.VISIBLE) {
            lobbyView.resumeAnimations();
        }
        if (!started && storyOverlay == null && introMediaPlayer != null) {
            try { introMediaPlayer.start(); } catch (Throwable ignored) {}
        }
        if (started) NativeBridge.nativeSetPaused(false);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        uiHandler.removeCallbacks(telemetryTick);
        if (storyOverlay != null) {
            storyOverlay.releasePlayer();
            storyOverlay = null;
        }
        releaseIntroVideo();
        if (glView != null) glView.shutdownNative();
        if (audio != null) audio.release();
        if (aiBrain != null) aiBrain.shutdown();
    }
}
