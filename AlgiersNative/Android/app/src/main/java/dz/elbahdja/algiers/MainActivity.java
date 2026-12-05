package dz.elbahdja.algiers;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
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

public final class MainActivity extends Activity implements
        AlgiersGLSurfaceView.FrameCallback,
        AlgiersHudOverlay.HudActionListener,
        AlgiersAudioManager.SubtitleListener {

    private AlgiersGLSurfaceView glView;
    private AlgiersHudOverlay hudOverlay;
    private AlgiersAudioManager audio;
    private View splashLayer;
    private View memeDrawer;

    private final float[] telBuf = new float[128];
    private final int[] audioEventBuf = new int[32];
    private boolean started = false;
    private int selectedQuality = 1; // 0=Medium, 1=High, 2=4K Ultra

    // Optional hardware keyboard/gamepad state
    private boolean kW, kS, kA, kD, kShift, kSpace;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xFF061420);

        // 1. Live Native C++20 + OpenGL ES 3.0 3D Algiers Open-World Surface!
        glView = new AlgiersGLSurfaceView(this, this);
        root.addView(glView, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 2. Native RTL Arabic 60 FPS Touch HUD (visible once user presses Play)
        hudOverlay = new AlgiersHudOverlay(this, this);
        hudOverlay.setVisibility(View.GONE);
        root.addView(hudOverlay, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 3. Algerian Viral Meme Soundboard Drawer
        memeDrawer = buildMemeDrawer();
        memeDrawer.setVisibility(View.GONE);
        root.addView(memeDrawer);

        // 4. Verified Splash Art Start Screen (ElBahdja_Splash.png)
        splashLayer = buildSplashOverlay();
        root.addView(splashLayer, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        setContentView(root);
        applyImmersiveFullscreen();

        // Pause simulation briefly while viewing start screen (still renders sunlit Maqam Echahid!)
        NativeBridge.nativeSetPaused(true);
        audio = new AlgiersAudioManager(this, this);
    }

    private View buildSplashOverlay() {
        float dp = getResources().getDisplayMetrics().density;
        FrameLayout wrap = new FrameLayout(this);

        ImageView bg = new ImageView(this);
        bg.setScaleType(ImageView.ScaleType.CENTER_CROP);
        boolean splashLoaded = false;
        for (String sp : new String[]{"splash/ElBahdja_Splash.jpg", "splash/ElBahdja_Splash.png"}) {
            try (InputStream is = getAssets().open(sp)) {
                Bitmap bmp = BitmapFactory.decodeStream(is);
                if (bmp != null) { bg.setImageBitmap(bmp); splashLoaded = true; break; }
            } catch (Throwable ignored) {}
        }
        if (!splashLoaded) {
            bg.setBackgroundColor(0xFF082238);
        }
        wrap.addView(bg, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Rich dark gradient scrim for crisp Arabic readability
        View scrim = new View(this);
        GradientDrawable gd = new GradientDrawable(
                GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{0x4405111C, 0x8805111C, 0xE604101A});
        scrim.setBackground(gd);
        wrap.addView(scrim, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        LinearLayout col = new LinearLayout(this);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setGravity(Gravity.CENTER_HORIZONTAL | Gravity.BOTTOM);
        col.setPadding((int)(24 * dp), (int)(18 * dp), (int)(24 * dp), (int)(26 * dp));

        TextView badge = new TextView(this);
        badge.setText("DZ 16 · v2.0.0 HD · C++20 NATIVE · OpenGL ES 3.0 · REAL HUMAN AUDIO");
        badge.setTextColor(0xFFFACA16);
        badge.setTextSize(11f);
        badge.setTypeface(Typeface.DEFAULT_BOLD);
        badge.setPadding((int)(12 * dp), (int)(4 * dp), (int)(12 * dp), (int)(4 * dp));
        GradientDrawable badgeBg = new GradientDrawable();
        badgeBg.setColor(0xAA004A28);
        badgeBg.setCornerRadius(16 * dp);
        badgeBg.setStroke((int)(1.2f * dp), 0xFFFACA16);
        badge.setBackground(badgeBg);
        col.addView(badge, wrapParams(0, 0, 0, (int)(8 * dp)));

        TextView title = new TextView(this);
        title.setText("البهجة 16  ·  EL BAHDJA");
        title.setTextColor(Color.WHITE);
        title.setTextSize(30f);
        title.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        title.setShadowLayer(12f, 0f, 4f, 0xCC000000);
        col.addView(title, wrapParams(0, 0, 0, (int)(4 * dp)));

        TextView sub = new TextView(this);
        sub.setText("مقام الشهيد الواقعي 92م · حواجز وباراج أمني · خرائط PBR فائقة بدون بياض · أصوات وميمز بشرية حقيقية · TMAX 560 · 7 سيارات · تدخين 3D · كرونداري · 9mm");
        sub.setTextColor(0xFFE0F0FA);
        sub.setTextSize(12.5f);
        sub.setGravity(Gravity.CENTER);
        col.addView(sub, wrapParams(0, 0, 0, (int)(16 * dp)));

        // Graphics Quality selector row
        LinearLayout qRow = new LinearLayout(this);
        qRow.setOrientation(LinearLayout.HORIZONTAL);
        qRow.setGravity(Gravity.CENTER);
        String[] qNames = {"متوسطة (سلسة)", "عالية (موصى بها)", "فائقة 4K HDR"};
        Button[] qBtns = new Button[3];
        for (int i = 0; i < 3; i++) {
            final int qi = i;
            Button b = new Button(this);
            b.setText(qNames[i]);
            b.setAllCaps(false);
            b.setTextSize(11.5f);
            b.setPadding((int)(14 * dp), (int)(6 * dp), (int)(14 * dp), (int)(6 * dp));
            qBtns[i] = b;
            b.setOnClickListener(v -> {
                selectedQuality = qi;
                styleQualityBtns(qBtns, qi, dp);
            });
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.WRAP_CONTENT, (int)(38 * dp));
            lp.setMargins((int)(5 * dp), 0, (int)(5 * dp), 0);
            qRow.addView(b, lp);
        }
        styleQualityBtns(qBtns, selectedQuality, dp);
        col.addView(qRow, wrapParams(0, 0, 0, (int)(16 * dp)));

        Button playBtn = new Button(this);
        playBtn.setText("▶   ابدأ اللعب في الجزائر العاصمة");
        playBtn.setAllCaps(false);
        playBtn.setTextColor(Color.WHITE);
        playBtn.setTextSize(16.5f);
        playBtn.setTypeface(Typeface.DEFAULT_BOLD);
        playBtn.setPadding((int)(34 * dp), (int)(12 * dp), (int)(34 * dp), (int)(12 * dp));
        GradientDrawable pBg = new GradientDrawable(
                GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{0xFF008E48, 0xFF00B45A});
        pBg.setCornerRadius(28 * dp);
        pBg.setStroke((int)(2 * dp), 0xFFFACA16);
        playBtn.setBackground(pBg);
        playBtn.setOnClickListener(v -> startGameplay());
        col.addView(playBtn, wrapParams(0, 0, 0, 0));

        wrap.addView(col, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        return wrap;
    }

    private void styleQualityBtns(Button[] btns, int active, float dp) {
        for (int i = 0; i < btns.length; i++) {
            GradientDrawable d = new GradientDrawable();
            d.setCornerRadius(16 * dp);
            if (i == active) {
                d.setColor(0xDD007E42);
                d.setStroke((int)(1.8f * dp), 0xFFFACA16);
                btns[i].setTextColor(Color.WHITE);
            } else {
                d.setColor(0xAA0C1E2E);
                d.setStroke((int)(1f * dp), 0x887BA8C4);
                btns[i].setTextColor(0xFFC4DCEB);
            }
            btns[i].setBackground(d);
        }
    }

    private View buildMemeDrawer() {
        float dp = getResources().getDisplayMetrics().density;
        FrameLayout.LayoutParams flp = new FrameLayout.LayoutParams((int)(250 * dp), ViewGroup.LayoutParams.MATCH_PARENT);
        flp.gravity = Gravity.END;

        LinearLayout panel = new LinearLayout(this);
        panel.setLayoutParams(flp);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setBackgroundColor(0xE8081826);
        panel.setPadding((int)(12 * dp), (int)(12 * dp), (int)(12 * dp), (int)(12 * dp));

        LinearLayout hdr = new LinearLayout(this);
        hdr.setOrientation(LinearLayout.HORIZONTAL);
        hdr.setGravity(Gravity.CENTER_VERTICAL);
        TextView tv = new TextView(this);
        tv.setText("🎙️ أصوات وميمز جزائرية حقيقية");
        tv.setTextColor(0xFFFACA16);
        tv.setTextSize(13.5f);
        tv.setTypeface(Typeface.DEFAULT_BOLD);
        LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        hdr.addView(tv, tlp);

        Button close = new Button(this);
        close.setText("✕");
        close.setTextColor(Color.WHITE);
        close.setBackgroundColor(0x88B81D24);
        close.setOnClickListener(v -> memeDrawer.setVisibility(View.GONE));
        hdr.addView(close, new LinearLayout.LayoutParams((int)(38 * dp), (int)(36 * dp)));
        panel.addView(hdr);

        // Dedicated real human Algerian Adhan quick toggle button!
        Button adhanBtn = new Button(this);
        adhanBtn.setText("🕌 تشغيل الأذان الجزائري (بشري)");
        adhanBtn.setAllCaps(false);
        adhanBtn.setTextColor(Color.WHITE);
        adhanBtn.setTextSize(12.5f);
        adhanBtn.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable aBg = new GradientDrawable();
        aBg.setColor(0xCC006B3B);
        aBg.setCornerRadius(10 * dp);
        aBg.setStroke((int)(1.4f * dp), 0xFFFACA16);
        adhanBtn.setBackground(aBg);
        adhanBtn.setOnClickListener(v -> {
            if (audio != null) {
                boolean on = audio.toggleAdhanNow();
                adhanBtn.setText(on ? "🕌 إيقاف الأذان الجزائري" : "🕌 تشغيل الأذان الجزائري (بشري)");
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
            mb.setTextSize(12.5f);
            mb.setGravity(Gravity.CENTER);
            GradientDrawable bg = new GradientDrawable();
            bg.setColor(0xBB102A3E);
            bg.setCornerRadius(10 * dp);
            bg.setStroke((int)(1 * dp), 0x88FACA16);
            mb.setBackground(bg);
            mb.setOnClickListener(v -> {
                if (audio != null) audio.playMemeIndex(idx);
                memeDrawer.setVisibility(View.GONE);
            });
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, (int)(42 * dp));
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

    private void startGameplay() {
        started = true;
        splashLayer.setVisibility(View.GONE);
        hudOverlay.setVisibility(View.VISIBLE);
        glView.applyQuality(selectedQuality);
        NativeBridge.nativeSetPaused(false);
    }

    @Override
    public void onFrameTick() {
        if (!started) return;
        NativeBridge.nativeCopyHudTelemetry(telBuf);
        int evCount = NativeBridge.nativeDrainAudioEvents(audioEventBuf);
        if (audio != null) {
            for (int i = 0; i < evCount; i++) {
                audio.handleEvent(audioEventBuf[i]);
            }
            audio.updateEngineAudio(
                    Math.round(telBuf[8]),
                    Math.round(telBuf[9]),
                    telBuf[4],
                    telBuf[5],
                    telBuf[25],
                    telBuf[31]);
        }
        String plate = NativeBridge.nativeGetActivePlate();
        String vname = NativeBridge.nativeGetActiveVehicleNameAr();
        hudOverlay.updateTelemetry(telBuf, plate, vname, audio != null && audio.isMuted());
    }

    @Override
    public void onInitFailed(String reason) {
        runOnUiThread(() -> {
            TextView err = new TextView(this);
            err.setText("تعذّر تهيئة OpenGL ES 3.0:\n" + reason);
            err.setTextColor(0xFFFF8888);
            err.setBackgroundColor(0xEE18080A);
            err.setGravity(Gravity.CENTER);
            err.setPadding(36, 36, 36, 36);
            setContentView(err);
        });
    }

    @Override
    public void onSubtitle(String ar, String lat, boolean isMeme, long durationMs) {
        hudOverlay.showSubtitle(ar, lat, isMeme, durationMs);
    }

    @Override
    public void onOpenMemeDrawer() {
        runOnUiThread(() -> memeDrawer.setVisibility(
                memeDrawer.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE));
    }

    @Override
    public void onQuickMeme() {
        if (audio != null) audio.playNextMeme();
    }

    @Override
    public void onToggleMute() {
        if (audio != null) audio.toggleMute();
    }

    @Override
    public void onCycleQuality(int nextQuality) {
        selectedQuality = nextQuality;
        glView.applyQuality(nextQuality);
    }

    // Optional physical keyboard support (emulator / tablet / Bluetooth keyboard)
    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (!started && (keyCode == KeyEvent.KEYCODE_ENTER || keyCode == KeyEvent.KEYCODE_SPACE)) {
            startGameplay();
            return true;
        }
        switch (keyCode) {
            case KeyEvent.KEYCODE_W: case KeyEvent.KEYCODE_DPAD_UP:    kW = true; syncKeys(); return true;
            case KeyEvent.KEYCODE_S: case KeyEvent.KEYCODE_DPAD_DOWN:  kS = true; syncKeys(); return true;
            case KeyEvent.KEYCODE_A: case KeyEvent.KEYCODE_DPAD_LEFT:  kA = true; syncKeys(); return true;
            case KeyEvent.KEYCODE_D: case KeyEvent.KEYCODE_DPAD_RIGHT: kD = true; syncKeys(); return true;
            case KeyEvent.KEYCODE_SHIFT_LEFT:  kShift = true; syncKeys(); return true;
            case KeyEvent.KEYCODE_SPACE:       kSpace = true; syncKeys(); return true;
            case KeyEvent.KEYCODE_F: NativeBridge.nativeTriggerAction(NativeBridge.ACT_MOUNT_TOGGLE, 0); return true;
            case KeyEvent.KEYCODE_C: NativeBridge.nativeTriggerAction(NativeBridge.ACT_SMOKE_TOGGLE, 0); return true;
            case KeyEvent.KEYCODE_1: NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 0); return true;
            case KeyEvent.KEYCODE_2: NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 1); return true;
            case KeyEvent.KEYCODE_3: NativeBridge.nativeTriggerAction(NativeBridge.ACT_WEAPON_SLOT, 2); return true;
            case KeyEvent.KEYCODE_R: NativeBridge.nativeTriggerAction(NativeBridge.ACT_RELOAD, 0); return true;
            case KeyEvent.KEYCODE_H: NativeBridge.nativeTriggerAction(NativeBridge.ACT_HORN, 0); return true;
            case KeyEvent.KEYCODE_G: NativeBridge.nativeTriggerAction(NativeBridge.ACT_GREET, 0); return true;
            case KeyEvent.KEYCODE_M: if (audio != null) audio.playNextMeme(); return true;
            case KeyEvent.KEYCODE_T: NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_TIME, 0); return true;
            case KeyEvent.KEYCODE_V: NativeBridge.nativeTriggerAction(NativeBridge.ACT_NEXT_VEHICLE, 0); return true;
            default: return super.onKeyDown(keyCode, event);
        }
    }

    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        switch (keyCode) {
            case KeyEvent.KEYCODE_W: case KeyEvent.KEYCODE_DPAD_UP:    kW = false; syncKeys(); return true;
            case KeyEvent.KEYCODE_S: case KeyEvent.KEYCODE_DPAD_DOWN:  kS = false; syncKeys(); return true;
            case KeyEvent.KEYCODE_A: case KeyEvent.KEYCODE_DPAD_LEFT:  kA = false; syncKeys(); return true;
            case KeyEvent.KEYCODE_D: case KeyEvent.KEYCODE_DPAD_RIGHT: kD = false; syncKeys(); return true;
            case KeyEvent.KEYCODE_SHIFT_LEFT:  kShift = false; syncKeys(); return true;
            case KeyEvent.KEYCODE_SPACE:       kSpace = false; syncKeys(); return true;
            default: return super.onKeyUp(keyCode, event);
        }
    }

    private void syncKeys() {
        float x = (kD ? 1f : 0f) - (kA ? 1f : 0f);
        float y = (kW ? 1f : 0f) - (kS ? 1f : 0f);
        NativeBridge.nativeSetMoveStick(x, y);
        NativeBridge.nativeSetDrivingControls(kW ? 1f : 0f, kS ? 1f : 0f, x, kSpace, kShift);
        NativeBridge.nativeSetHoldFlags(kShift, false, false, kSpace);
    }

    private void applyImmersiveFullscreen() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController c = getWindow().getInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            //noinspection deprecation
            getWindow().getDecorView().setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    | View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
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
        if (audio != null) audio.release();
    }
}
