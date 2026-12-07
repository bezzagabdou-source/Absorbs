package dz.elbahdja.algiers;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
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
 * Main fullscreen native Android Activity for ALGER HOMTI (الجزائر حومتي 16).
 * Pure Native C++20 NDK + OpenGL ES 3.0 + Java/JNI — zero WebView, zero JavaScript, zero intro video!
 */
public final class MainActivity extends Activity {

    private AlgiersGLSurfaceView glView;
    private AlgiersHudOverlay hudView;
    private AlgiersContextPanels contextPanels;
    private AlgiersAudioManager audio;
    private AlgiersAiBrain aiBrain;
    private AlgiersSecurityGuard securityGuard;
    private AlgiersSettingsOverlay settingsOverlay;
    private AlgiersShowroomDialogs.Host showroomHost;
    private FrameLayout rootLayout;
    private FrameLayout lockdownOverlay;
    private TextView lockdownDetailText;
    private boolean quarantineWarned = false;
    private boolean screenSecureEnabled = false;
    private FrameLayout splashOverlay;
    private TextView splashLoadText;
    private View splashProgressFill;
    private int splashProgressMaxPx = 1;
    private String glInitError = null;
    private View memeDrawer;

    private static final String SAVE_PREFS = "alger_homti_v6_save";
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
                    // DZAIR-SHIELD v14.0.0: Graduated runtime enforcement (Quarantine warning / Lockdown freeze)
                    if (hudTelemetry.length > 205) {
                        int sLvl = Math.round(hudTelemetry[202]);
                        if (sLvl == 2 && !quarantineWarned) {
                            quarantineWarned = true;
                            hudView.showSubtitle(
                                    "⚠️ DZAIR-SHIELD: تم رصد تلاعب — تمت استعادة القيم وإيقاف الحفظ مؤقتًا",
                                    "Tamper detected — values rolled back & save locked", true, 6500L);
                        } else if (sLvl >= 3) {
                            showSecurityLockdownOverlay();
                        }
                    }
                    // Auto-save progress cleanly whenever mission / dinar / upgrade changes!
                    if (hudTelemetry.length > 148) {
                        int dc = Math.round(hudTelemetry[147]);
                        if (lastSavedDirtyCounter >= 0 && dc != lastSavedDirtyCounter) {
                            persistProgress(false);
                        }
                        lastSavedDirtyCounter = dc;
                    }
                } else if (splashLoadText != null && glInitError == null) {
                    int loaded = glView.getLoadedGlbCount();
                    int total = Math.max(glView.getTotalGlbCount(), NativeBridge.EXT_GLB_COUNT);
                    float pct = Math.max(0.08f, Math.min(1f, loaded / (float) Math.max(1, total)));
                    if (splashProgressFill != null) {
                        ViewGroup.LayoutParams lp = splashProgressFill.getLayoutParams();
                        int wantW = Math.max(8, Math.round(splashProgressMaxPx * pct));
                        if (lp.width != wantW) { lp.width = wantW; splashProgressFill.setLayoutParams(lp); }
                    }
                    splashLoadText.setText(String.format(Locale.US,
                            loaded >= total && total > 0
                                    ? "✅  مقام الشهيد · الجزائر العاصمة جاهزة (%d / %d GLB)"
                                    : "🏛️  جارٍ تحميل الجزائر العاصمة (مقام الشهيد): %d / %d مجسم (%d%%)...",
                            loaded, total, Math.round(pct * 100f)));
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
        this.rootLayout = root;
        root.setBackgroundColor(0xFF040E18);

        // 0. DZAIR-SHIELD v14.0.0: Start 12-layer Java/Native anti-tamper, asset SHA-256 & challenge watchdog!
        securityGuard = new AlgiersSecurityGuard(this);
        securityGuard.start();

        // 1. Real Human Algerian Voice, Meme & Complete Untruncated Adhan Engine (strict silence during Adhan!)
        audio = new AlgiersAudioManager(this, (ar, lat, isMeme, durMs) ->
                uiHandler.post(() -> { if (hudView != null) hudView.showSubtitle(ar, lat, isMeme, durMs); }));

        // 2. Native C++20 / OpenGL ES 3.0 3D Algiers World Surface + 72-GLB Streamer
        glView = new AlgiersGLSurfaceView(this, new AlgiersGLSurfaceView.FrameCallback() {
            @Override public void onFrameTick() {}
            @Override public void onInitFailed(String reason) {
                uiHandler.post(() -> {
                    glInitError = reason;
                    if (splashLoadText != null) {
                        splashLoadText.setTextColor(0xFFFF8888);
                        splashLoadText.setText("⚠️ GLES 3.0 Error: " + reason);
                    }
                    if (hudView != null && started) {
                        hudView.showSubtitle("⚠️ خطأ في تشغيل الرسوميات: " + reason,
                                "GLES 3.0 Error: " + reason, true, 12000L);
                    }
                });
            }
        });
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
                                has ? "✅ تم حفظ مفتاح AI مشفّرًا داخل Android Keystore AES-256."
                                    : "📴 تم تفعيل الوضع المحلي الكامل بدون إنترنت (100% Offline).",
                                has ? "Optional AI key encrypted in Keystore" : "Offline local Darija mode active",
                                false, 3200L);
                    }
                }
            }
            @Override public String getSecuritySummary() {
                String nat = "";
                try { nat = NativeBridge.nativeGetShieldSummary(); } catch (Throwable ignored) {}
                String extra = (securityGuard != null)
                        ? ("\nCert: " + securityGuard.getCertPrefix() + "..  |  DEX: " + securityGuard.getDexPrefix() + ".."
                           + "\nالأصول: " + securityGuard.getAssetStatusLabel()
                           + "\nBuild: " + BuildConfig.SHIELD_BUILD_ID + " (v" + BuildConfig.VERSION_NAME + ")")
                        : "";
                return nat + extra;
            }
            @Override public String getSecurityAttestationJson() {
                try { return NativeBridge.nativeGetShieldAttestationJson(); } catch (Throwable ignored) { return ""; }
            }
            @Override public void onRunDeepSecurityScan(Runnable onDone) {
                if (securityGuard != null) securityGuard.triggerDeepScanNow(onDone);
                else if (onDone != null) onDone.run();
            }
            @Override public boolean isScreenSecureEnabled() { return screenSecureEnabled; }
            @Override public void onToggleScreenSecure(boolean enabled) {
                screenSecureEnabled = enabled;
                if (enabled) getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
                else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_SECURE);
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
        float dp = getResources().getDisplayMetrics().density;
        FrameLayout box = new FrameLayout(this);
        box.setBackgroundColor(0xFF04101C);

        // Clean static Maqam Echahid (مقام الشهيد) golden-hour HD splash art (zero MP4 video!)
        ImageView splashImg = new ImageView(this);
        splashImg.setScaleType(ImageView.ScaleType.CENTER_CROP);
        Bitmap splashBmp = loadAssetBitmap("textures/T_Maqam_Splash_HD.jpg");
        if (splashBmp == null) splashBmp = loadAssetBitmap("splash/ElBahdja_Splash.jpg");
        if (splashBmp != null) {
            splashImg.setImageBitmap(splashBmp);
        } else {
            int resId = getResources().getIdentifier("maqam_splash", "drawable", getPackageName());
            if (resId != 0) splashImg.setImageResource(resId);
        }
        box.addView(splashImg, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Subtle cinematic vignette keeping Maqam Echahid crisp & vibrant
        View scrim = new View(this);
        scrim.setBackground(new GradientDrawable(
                GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{0x5204101B, 0x1604101B, 0xAA040E18}));
        box.addView(scrim, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Top-left Version pill + Maqam Echahid identity
        TextView badge = new TextView(this);
        badge.setText("🏛️  مقام الشهيد · ALGER HOMTI 16");
        badge.setTextColor(0xFF9DF8C8);
        badge.setTextSize(10.5f);
        badge.setTypeface(Typeface.DEFAULT_BOLD);
        badge.setPadding((int)(12 * dp), (int)(5 * dp), (int)(12 * dp), (int)(5 * dp));
        GradientDrawable bdgBg = new GradientDrawable();
        bdgBg.setColor(0x9906241B);
        bdgBg.setCornerRadius(16 * dp);
        bdgBg.setStroke((int)(1 * dp), 0xAA3AE892);
        badge.setBackground(bdgBg);
        FrameLayout.LayoutParams bdLp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        bdLp.gravity = Gravity.TOP | Gravity.START;
        bdLp.setMargins((int)(20 * dp), (int)(18 * dp), 0, 0);
        box.addView(badge, bdLp);

        // Center-bottom floating logo + subtitle + progress bar + classic glass action bar
        LinearLayout col = new LinearLayout(this);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setGravity(Gravity.CENTER_HORIZONTAL);
        col.setPadding((int)(20 * dp), 0, (int)(20 * dp), (int)(18 * dp));

        Bitmap logoBmp = loadAssetBitmap("textures/T_AlgerHomti_Logo.png");
        if (logoBmp != null) {
            ImageView logoIv = new ImageView(this);
            logoIv.setImageBitmap(logoBmp);
            logoIv.setScaleType(ImageView.ScaleType.FIT_CENTER);
            LinearLayout.LayoutParams llp = new LinearLayout.LayoutParams(
                    (int)(340 * dp), (int)(138 * dp));
            llp.setMargins(0, 0, 0, (int)(2 * dp));
            col.addView(logoIv, llp);
        } else {
            TextView title = new TextView(this);
            title.setText("ALGER HOMTI");
            title.setTextColor(0xFFFDF5D4);
            title.setTextSize(38f);
            title.setTypeface(Typeface.DEFAULT_BOLD);
            title.setShadowLayer(12f, 0f, 3f, 0xDD000000);
            col.addView(title);
        }

        TextView sub = new TextView(this);
        sub.setText("الجزائر حومتي 16  ·  24 حيًا  ·  37 مركبة ودراجة  ·  حانوت عمي عمر  ·  مقهى شعبي أصيل");
        sub.setTextColor(0xFFF3F9FD);
        sub.setTextSize(11.8f);
        sub.setTypeface(Typeface.DEFAULT_BOLD);
        sub.setShadowLayer(8f, 0f, 2f, 0xEE000000);
        sub.setGravity(Gravity.CENTER);
        col.addView(sub, wrapParams(0, 0, 0, (int)(6 * dp)));

        // Smooth Maqam Echahid Emerald-Gold Asset Loading Progress Bar
        splashProgressMaxPx = (int)(320 * dp);
        FrameLayout progTrack = new FrameLayout(this);
        GradientDrawable ptBg = new GradientDrawable();
        ptBg.setColor(0xAA04141F);
        ptBg.setCornerRadius(8 * dp);
        ptBg.setStroke((int)(1 * dp), 0xAAE8C24E);
        progTrack.setBackground(ptBg);
        splashProgressFill = new View(this);
        GradientDrawable pfBg = new GradientDrawable(
                GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{0xFF0E9F57, 0xFF3AE892, 0xFFFACA16});
        pfBg.setCornerRadius(8 * dp);
        splashProgressFill.setBackground(pfBg);
        progTrack.addView(splashProgressFill, new FrameLayout.LayoutParams(
                (int)(28 * dp), ViewGroup.LayoutParams.MATCH_PARENT));
        col.addView(progTrack, new LinearLayout.LayoutParams(splashProgressMaxPx, (int)(7 * dp)));

        splashLoadText = new TextView(this);
        splashLoadText.setText("🏛️  جارٍ تحميل الجزائر العاصمة (مقام الشهيد)...");
        splashLoadText.setTextColor(0xFF9DF8C8);
        splashLoadText.setTextSize(10.5f);
        splashLoadText.setTypeface(Typeface.DEFAULT_BOLD);
        splashLoadText.setPadding((int)(14 * dp), (int)(4 * dp), (int)(14 * dp), (int)(4 * dp));
        GradientDrawable lbg = new GradientDrawable();
        lbg.setColor(0x99051926);
        lbg.setCornerRadius(14 * dp);
        lbg.setStroke((int)(1 * dp), 0x8838E290);
        splashLoadText.setBackground(lbg);
        col.addView(splashLoadText, wrapParams(0, (int)(4 * dp), 0, (int)(10 * dp)));

        LinearLayout btnRow = new LinearLayout(this);
        btnRow.setOrientation(LinearLayout.HORIZONTAL);
        btnRow.setGravity(Gravity.CENTER);

        Button playBtn = makeIntroBtn("▶  ابدأ اللعب", 0xEE008E48, 0xFFFACA16, Color.WHITE, 14.5f, dp);
        playBtn.setPadding((int)(24 * dp), (int)(9 * dp), (int)(24 * dp), (int)(9 * dp));
        playBtn.setOnClickListener(v -> enterGame(false, 0));
        btnRow.addView(playBtn, wrapParams((int)(4 * dp), 0, (int)(4 * dp), 0));

        Button cafeBtn = makeIntroBtn("☕ مقهى الشعبي", 0xCC5E3712, 0xFFF2BE4B, 0xFFFFF2D4, 12.2f, dp);
        cafeBtn.setPadding((int)(14 * dp), (int)(9 * dp), (int)(14 * dp), (int)(9 * dp));
        cafeBtn.setOnClickListener(v -> {
            enterGame(false, 0);
            if (glView != null) glView.applySetting(NativeBridge.SET_TELEPORT_SPOT, 2f);
        });
        btnRow.addView(cafeBtn, wrapParams((int)(3 * dp), 0, (int)(3 * dp), 0));

        Button garageBtn = makeIntroBtn("🏎️ المرآب (37)", 0xBB0C3658, 0xFF66C8FF, Color.WHITE, 12.2f, dp);
        garageBtn.setPadding((int)(14 * dp), (int)(9 * dp), (int)(14 * dp), (int)(9 * dp));
        garageBtn.setOnClickListener(v -> {
            enterGame(false, 0);
            uiHandler.postDelayed(() ->
                    AlgiersShowroomDialogs.openVehicleShowroom(MainActivity.this, showroomHost), 120L);
        });
        btnRow.addView(garageBtn, wrapParams((int)(3 * dp), 0, (int)(3 * dp), 0));

        Button setBtn = makeIntroBtn("⚙️ الإعدادات", 0xBB10263A, 0xFFFACA16, 0xFFFDF4D2, 12.2f, dp);
        setBtn.setPadding((int)(14 * dp), (int)(9 * dp), (int)(14 * dp), (int)(9 * dp));
        setBtn.setOnClickListener(v -> enterGame(true, 0));
        btnRow.addView(setBtn, wrapParams((int)(3 * dp), 0, (int)(3 * dp), 0));

        col.addView(btnRow);

        FrameLayout.LayoutParams clp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        clp.gravity = Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL;
        box.addView(col, clp);
        return box;
    }

    private void enterGame(boolean openSettings, int initialTab) {
        started = true;
        splashOverlay.setVisibility(View.GONE);
        hudView.setVisibility(View.VISIBLE);
        if (contextPanels != null) contextPanels.setVisibility(View.VISIBLE);
        if (!saveRestored) {
            saveRestored = true;
            restoreProgress();
        }
        NativeBridge.nativeSetPaused(false);
        if (glInitError != null) {
            hudView.showSubtitle("⚠️ خطأ في تشغيل الرسوميات: " + glInitError,
                    "GLES 3.0 Error: " + glInitError, true, 12000L);
        } else if (openSettings) {
            openSettingsPanel(initialTab);
        } else {
            hudView.showSubtitle(
                    "🇩🇿 مرحباً بك في الجزائر حومتي 16 · حانوت عمي عمر · 37 مركبة ودراجة!",
                    "Welcome to ALGER HOMTI 16 · Hanout Ammi Omar · 37 Vehicles",
                    false, 5000L);
        }
    }

    private void restoreProgress() {
        if (glView == null || securityGuard == null) return;
        try {
            SharedPreferences sp = getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE);
            String sealed = sp.getString("dzs1_blob", "");
            int minSeq = Math.max(0, sp.getInt("dzs1_seq", 0));
            final String salt = securityGuard.getDeviceSaveSalt();
            if (sealed != null && sealed.startsWith("DZS1:")) {
                // DZAIR-SHIELD v14.0.0: Verify ChaCha20 + HMAC-SHA256 + anti-rollback counter inside C++20!
                final String tok = sealed;
                final int seqFloor = minSeq;
                glView.queueEvent(() -> {
                    boolean ok = NativeBridge.nativeLoadSignedSave(tok, salt, seqFloor);
                    if (!ok) {
                        uiHandler.post(() -> {
                            if (hudView != null) {
                                hudView.showSubtitle(
                                        "⚠️ DZAIR-SHIELD: تم رفض ملف حفظ معدّل أو منقول من جهاز آخر!",
                                        "Tampered or replayed save rejected", true, 5200L);
                            }
                        });
                    }
                });
                return;
            }
            // Safe ONE-TIME capped migration from legacy v13.0.0 plaintext SharedPreferences -> DZS1 sealed blob!
            if (sp.getBoolean("has_save", false)) {
                final int dinar = sp.getInt("dinar", 3000);
                final int mId = sp.getInt("mission_id", 0);
                final int completed = sp.getInt("completed", 0);
                final int upgrades = sp.getInt("upgrades", 0);
                final int respect = sp.getInt("respect_xp", 0);
                glView.queueEvent(() -> {
                    if (NativeBridge.nativeMigrateLegacySave(dinar, respect, mId, completed, upgrades)) {
                        String upgraded = NativeBridge.nativeExportSignedSave(salt);
                        int seq = NativeBridge.nativeGetShieldSaveSeq();
                        if (upgraded != null && upgraded.startsWith("DZS1:")) {
                            sp.edit()
                                    .remove("dinar").remove("mission_id").remove("completed")
                                    .remove("upgrades").remove("respect_xp").remove("has_save")
                                    .putString("dzs1_blob", upgraded)
                                    .putInt("dzs1_seq", Math.max(1, seq))
                                    .apply();
                        }
                    }
                });
            }
        } catch (Throwable ignored) {}
    }

    private void persistProgress(boolean notifyUser) {
        if (!started || glView == null || securityGuard == null || hudTelemetry.length <= 202) return;
        if (Math.round(hudTelemetry[202]) >= 2) {
            if (notifyUser && hudView != null) {
                hudView.showSubtitle(
                        "🔒 DZAIR-SHIELD: الحفظ موقوف مؤقتًا بسبب رصد تلاعب في الذاكرة.",
                        "Saving disabled while in Quarantine", true, 3600L);
            }
            return;
        }
        try {
            final String salt = securityGuard.getDeviceSaveSalt();
            final int dinarDisp = Math.max(0, Math.round(hudTelemetry[105]));
            final int mIdDisp = Math.max(0, Math.round(hudTelemetry[128]));
            final int respDisp = Math.max(0, Math.round(hudTelemetry[154]));
            glView.queueEvent(() -> {
                String sealed = NativeBridge.nativeExportSignedSave(salt);
                int seq = NativeBridge.nativeGetShieldSaveSeq();
                if (sealed != null && sealed.startsWith("DZS1:")) {
                    SharedPreferences sp = getSharedPreferences(SAVE_PREFS, Context.MODE_PRIVATE);
                    int prevSeq = sp.getInt("dzs1_seq", 0);
                    sp.edit()
                            .putString("dzs1_blob", sealed)
                            .putInt("dzs1_seq", Math.max(prevSeq, seq))
                            .apply();
                    if (notifyUser) {
                        uiHandler.post(() -> {
                            if (hudView != null) {
                                hudView.showSubtitle(
                                        String.format(Locale.US, "🔐 تم حفظ التقدم مشفّرًا وموقّعًا HMAC (%,d دج · XP %d · #%d)", dinarDisp, respDisp, mIdDisp + 1),
                                        "Encrypted HMAC-signed save sealed (DZS1)", false, 2800L);
                            }
                        });
                    }
                }
            });
        } catch (Throwable ignored) {}
    }

    private void showSecurityLockdownOverlay() {
        if (rootLayout == null) return;
        NativeBridge.nativeSetPaused(true);
        if (lockdownOverlay == null) {
            float dp = getResources().getDisplayMetrics().density;
            lockdownOverlay = new FrameLayout(this);
            lockdownOverlay.setBackgroundColor(0xEE180408);
            lockdownOverlay.setClickable(true);
            lockdownOverlay.setFocusable(true);

            LinearLayout card = new LinearLayout(this);
            card.setOrientation(LinearLayout.VERTICAL);
            card.setGravity(Gravity.CENTER_HORIZONTAL);
            card.setPadding((int)(22 * dp), (int)(18 * dp), (int)(22 * dp), (int)(18 * dp));
            GradientDrawable bg = new GradientDrawable();
            bg.setColor(0xF5260A10);
            bg.setCornerRadius(16 * dp);
            bg.setStroke((int)(2 * dp), 0xFFFF4455);
            card.setBackground(bg);

            TextView title = new TextView(this);
            title.setText("🛡️ DZAIR-SHIELD · تم إيقاف اللعبة أمنيًا");
            title.setTextColor(0xFFFF6677);
            title.setTextSize(17.5f);
            title.setTypeface(Typeface.DEFAULT_BOLD);
            title.setGravity(Gravity.CENTER);
            card.addView(title);

            TextView msg = new TextView(this);
            msg.setText("\nتم اكتشاف أداة اختراق أو تعديل غير مصرح به في الذاكرة / الملفات / التوقيع.\nيرجى إغلاق جميع أدوات الحقن والسكريبتات واستخدام النسخة الرسمية فقط.\n\nSecurity Lockdown: Active tampering, hook injection, or invalid APK signature detected.");
            msg.setTextColor(0xFFFFE6E8);
            msg.setTextSize(12f);
            msg.setGravity(Gravity.CENTER);
            card.addView(msg);

            lockdownDetailText = new TextView(this);
            lockdownDetailText.setTextColor(0xFFFFB4BC);
            lockdownDetailText.setTextSize(10f);
            lockdownDetailText.setTypeface(Typeface.MONOSPACE);
            lockdownDetailText.setPadding((int)(10 * dp), (int)(10 * dp), (int)(10 * dp), (int)(10 * dp));
            card.addView(lockdownDetailText);

            Button btnExit = new Button(this);
            btnExit.setText("إغلاق اللعبة (Exit)");
            btnExit.setTextColor(Color.WHITE);
            GradientDrawable bbg = new GradientDrawable();
            bbg.setColor(0xCCAA1828);
            bbg.setCornerRadius(10 * dp);
            btnExit.setBackground(bbg);
            btnExit.setOnClickListener(v -> finishAffinity());
            LinearLayout.LayoutParams blp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            blp.topMargin = (int)(10 * dp);
            card.addView(btnExit, blp);

            FrameLayout.LayoutParams clp = new FrameLayout.LayoutParams(
                    (int)(Math.min(getResources().getDisplayMetrics().widthPixels * 0.86f, 540 * dp)),
                    ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.CENTER);
            lockdownOverlay.addView(card, clp);
            rootLayout.addView(lockdownOverlay, new FrameLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        }
        if (lockdownDetailText != null) {
            try { lockdownDetailText.setText(NativeBridge.nativeGetShieldSummary()); } catch (Throwable ignored) {}
        }
        lockdownOverlay.setVisibility(View.VISIBLE);
    }

    @Override
    public boolean dispatchTouchEvent(MotionEvent ev) {
        if (securityGuard != null) securityGuard.inspectMotionEvent(ev);
        return super.dispatchTouchEvent(ev);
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
            if (keyCode == KeyEvent.KEYCODE_ENTER || keyCode == KeyEvent.KEYCODE_SPACE) {
                enterGame(false, 0);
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
        if (audio != null) audio.onPause();
        if (glView != null) glView.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        applyImmersiveFullscreen();
        if (glView != null) glView.onResume();
        if (audio != null) audio.onResume();
        if (started) NativeBridge.nativeSetPaused(false);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        uiHandler.removeCallbacks(telemetryTick);
        if (glView != null) glView.shutdownNative();
        if (audio != null) audio.release();
        if (aiBrain != null) aiBrain.shutdown();
        if (securityGuard != null) securityGuard.shutdown();
    }
}
