package dz.elbahdja.algiers;

import android.animation.AnimatorSet;
import android.animation.ObjectAnimator;
import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.BlurMaskFilter;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.SurfaceTexture;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.TextureView;
import android.view.View;
import android.view.ViewGroup;
import android.view.animation.AccelerateDecelerateInterpolator;
import android.view.animation.LinearInterpolator;
import android.view.animation.OvershootInterpolator;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.InputStream;
import java.util.Locale;
import java.util.Random;

/**
 * v10.0.0 "LAMA: RISE OF ALGIERS" — Flagship GTA 6-Style Algerian Lobby & Entry UI.
 *
 * Features:
 *  - Photorealistic golden-violet Algiers sunset key art (T_Lobby_GTA6_Algiers.jpg) with silky
 *    parallax breathing zoom + optional live 1080p Algiers skyline MP4 video toggle.
 *  - 60 FPS GPU-accelerated LobbyFxCanvas: volumetric Maqam sunset god-rays, 64 floating glowing
 *    golden embers & bokeh orbs, tri-color subtle Algerian horizon glow & anamorphic lens glint.
 *  - Radiant multi-layer glowing emblem (الجزائر حومتي · ALGER HOMTI 16) with breathing gold/emerald
 *    corona halo, 3D chrome extrusion, and periodic sweeping diagonal specular light glint.
 *  - Ultra-modern chamfered dark-obsidian glassmorphic AAA action buttons positioned cleanly on
 *    the left/start so LAMA (in Lacoste), his Yamaha TMAX 560, and Maqam Echahid shine unobstructed!
 *
 * 100% pure native Android Views/Canvas (zero WebView, zero Google TTS SDK).
 */
public final class AlgiersLobbyView extends FrameLayout {

    public interface Callbacks {
        void onPlayPressed();
        void onWatchStoryPressed();
        void onOpenGaragePressed();
        void onOpenHanoutPressed();
        void onOpenCafePressed();
        void onOpenSettingsPressed();
        void onToggleMutePressed();
        boolean isAudioMuted();
        void onVideoSurfaceAvailable(SurfaceTexture st, int w, int h);
        void onVideoSurfaceSizeChanged(SurfaceTexture st, int w, int h);
        void onVideoSurfaceDestroyed();
    }

    private final float dp;
    private final Callbacks cb;
    private final ImageView keyArtView;
    private final TextureView bgVideoView;
    private final LobbyFxCanvas fxCanvas;
    private final GlowingLogoView logoView;
    private final View progressFill;
    private final TextView loadStatusTv;
    private final TextView profileChipTv;
    private final TextView muteChipTv;
    private final TextView modeChipTv;
    private final TextView playBadgeTv;
    private final ShimmerSweepView playShimmer;
    private boolean videoBackdropMode = false;
    private int progressTrackPx = 1;
    private ObjectAnimator bgBreathX, bgBreathY;

    public AlgiersLobbyView(Context ctx, Callbacks callbacks, boolean firstLaunchStoryPending,
                            long savedDinar, int completedMissions) {
        super(ctx);
        this.dp = ctx.getResources().getDisplayMetrics().density;
        this.cb = callbacks;
        setBackgroundColor(0xFF050B14);
        setLayoutDirection(View.LAYOUT_DIRECTION_LTR);

        // 1) Base photoreal GTA 6 Algiers key-art with gentle breathing parallax zoom
        keyArtView = new ImageView(ctx);
        keyArtView.setScaleType(ImageView.ScaleType.CENTER_CROP);
        Bitmap heroArt = loadAssetBmp(ctx, "textures/T_Lobby_GTA6_Algiers.jpg");
        if (heroArt == null) heroArt = loadAssetBmp(ctx, "textures/T_Maqam_Splash_HD.jpg");
        if (heroArt == null) heroArt = loadAssetBmp(ctx, "splash/ElBahdja_Splash.jpg");
        if (heroArt != null) keyArtView.setImageBitmap(heroArt);
        addView(keyArtView, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 2) Optional looping 1080p Algiers skyline TextureView (hidden by default to showcase GTA 6 key art!)
        bgVideoView = new TextureView(ctx);
        bgVideoView.setAlpha(0f);
        bgVideoView.setVisibility(View.INVISIBLE);
        bgVideoView.setSurfaceTextureListener(new TextureView.SurfaceTextureListener() {
            @Override public void onSurfaceTextureAvailable(SurfaceTexture st, int w, int h) {
                cb.onVideoSurfaceAvailable(st, w, h);
            }
            @Override public void onSurfaceTextureSizeChanged(SurfaceTexture st, int w, int h) {
                cb.onVideoSurfaceSizeChanged(st, w, h);
            }
            @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture st) {
                cb.onVideoSurfaceDestroyed();
                return true;
            }
            @Override public void onSurfaceTextureUpdated(SurfaceTexture st) {}
        });
        addView(bgVideoView, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 3) Directional cinematic scrim keeping right side (LAMA + TMAX + Maqam) blazing bright & sharp!
        View leftScrim = new View(ctx);
        leftScrim.setBackground(new GradientDrawable(
                GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{0xE0040912, 0xB8060D1A, 0x4207101E, 0x0A000000}));
        addView(leftScrim, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        View botScrim = new View(ctx);
        botScrim.setBackground(new GradientDrawable(
                GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{0x66040912, 0x00000000, 0x00000000, 0xCC040912}));
        addView(botScrim, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 4) 60 FPS animated VFX canvas (sunset god-rays, glowing rising embers, bokeh & lens glints!)
        fxCanvas = new LobbyFxCanvas(ctx);
        addView(fxCanvas, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // 5) Top Bar: Left live LAMA profile card · Right backdrop toggle + audio mute
        LinearLayout topBar = new LinearLayout(ctx);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        topBar.setGravity(Gravity.CENTER_VERTICAL);
        topBar.setPadding(ip(18), ip(12), ip(18), ip(6));

        profileChipTv = new TextView(ctx);
        profileChipTv.setTextColor(0xFFF3FBF7);
        profileChipTv.setTextSize(10.5f);
        profileChipTv.setTypeface(null, Typeface.BOLD);
        profileChipTv.setPadding(ip(12), ip(5), ip(12), ip(5));
        profileChipTv.setBackground(pillBg(0xAA071620, 0xBB3CE89A, 16, 1.1f));
        updateSavedStats(savedDinar, completedMissions);
        topBar.addView(profileChipTv);

        topBar.addView(new View(ctx), new LinearLayout.LayoutParams(0, 1, 1f));

        modeChipTv = new TextView(ctx);
        modeChipTv.setText("🎬  خلفية فيديو");
        modeChipTv.setTextColor(0xFFFFEFA8);
        modeChipTv.setTextSize(10.2f);
        modeChipTv.setTypeface(null, Typeface.BOLD);
        modeChipTv.setPadding(ip(11), ip(5), ip(11), ip(5));
        modeChipTv.setBackground(pillBg(0xAA0A1626, 0xAAFACA16, 16, 1.0f));
        modeChipTv.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            toggleBackdropMode();
        });
        LinearLayout.LayoutParams mcLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        mcLp.rightMargin = ip(8);
        topBar.addView(modeChipTv, mcLp);

        muteChipTv = new TextView(ctx);
        muteChipTv.setText(cb.isAudioMuted() ? "🔇" : "🔊");
        muteChipTv.setTextColor(Color.WHITE);
        muteChipTv.setTextSize(12.5f);
        muteChipTv.setGravity(Gravity.CENTER);
        muteChipTv.setBackground(pillBg(0xAA0A1626, 0xAA68C8FF, 16, 1.0f));
        muteChipTv.setOnClickListener(v -> {
            v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            cb.onToggleMutePressed();
            refreshMuteIcon();
        });
        topBar.addView(muteChipTv, new LinearLayout.LayoutParams(ip(34), ip(28)));

        LayoutParams tbLp = new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        tbLp.gravity = Gravity.TOP;
        addView(topBar, tbLp);

        // 6) LEFT HERO STACK (GTA 6 asymmetric flagship layout — keeps LAMA & TMAX right side unobstructed!)
        int sw = ctx.getResources().getDisplayMetrics().widthPixels;
        int sh = ctx.getResources().getDisplayMetrics().heightPixels;
        boolean compactH = sh < ip(390);
        int panelW = Math.min(ip(378), Math.max(ip(296), (int)(sw * 0.47f)));

        LinearLayout leftCol = new LinearLayout(ctx);
        leftCol.setOrientation(LinearLayout.VERTICAL);
        leftCol.setGravity(Gravity.CENTER_VERTICAL);
        leftCol.setPadding(ip(22), ip(36), ip(10), ip(32));

        // 6a) Radiant 60 FPS Glowing Logo Emblem
        logoView = new GlowingLogoView(ctx);
        int logoH = compactH ? ip(102) : ip(122);
        LinearLayout.LayoutParams logoLp = new LinearLayout.LayoutParams(panelW, logoH);
        logoLp.bottomMargin = ip(compactH ? 6 : 10);
        leftCol.addView(logoView, logoLp);

        // 6b) PRIMARY HERO CTA BUTTON — ▶ ابدأ اللعب / PLAY NOW (with continuous animated sheen sweep!)
        FrameLayout playWrap = new FrameLayout(ctx);
        playWrap.setClipToPadding(false);
        GradientDrawable playBg = new GradientDrawable(
                GradientDrawable.Orientation.TL_BR,
                new int[]{0xFF009B4E, 0xFF00763D, 0xFF0A4E34});
        playBg.setCornerRadius(dp * 14f);
        playBg.setStroke(ip(1.8f), 0xFFFACA16);
        playWrap.setBackground(playBg);
        playWrap.setElevation(dp * 10f);

        playShimmer = new ShimmerSweepView(ctx);
        playWrap.addView(playShimmer, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        LinearLayout playInner = new LinearLayout(ctx);
        playInner.setOrientation(LinearLayout.HORIZONTAL);
        playInner.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        playInner.setGravity(Gravity.CENTER_VERTICAL);
        playInner.setPadding(ip(16), ip(compactH ? 9 : 12), ip(16), ip(compactH ? 9 : 12));

        TextView playIcon = new TextView(ctx);
        playIcon.setText("▶");
        playIcon.setTextColor(0xFF061A10);
        playIcon.setTextSize(15f);
        playIcon.setTypeface(null, Typeface.BOLD);
        playIcon.setGravity(Gravity.CENTER);
        playIcon.setBackground(pillBg(0xFFFACA16, Color.WHITE, 18, 1.2f));
        LinearLayout.LayoutParams piLp = new LinearLayout.LayoutParams(ip(34), ip(34));
        piLp.setMarginEnd(ip(12));
        playInner.addView(playIcon, piLp);

        LinearLayout playTxt = new LinearLayout(ctx);
        playTxt.setOrientation(LinearLayout.VERTICAL);
        TextView playTitle = new TextView(ctx);
        playTitle.setText("ابدأ اللعب الآن");
        playTitle.setTextColor(Color.WHITE);
        playTitle.setTextSize(compactH ? 15.5f : 17.5f);
        playTitle.setTypeface(null, Typeface.BOLD);
        playTitle.setShadowLayer(8f, 0f, 2f, 0xAA000000);
        TextView playSub = new TextView(ctx);
        playSub.setText("ENTER ALGIERS · OPEN WORLD 16");
        playSub.setTextColor(0xFFD6FFE8);
        playSub.setTextSize(8.8f);
        playSub.setLetterSpacing(0.08f);
        playTxt.addView(playTitle);
        playTxt.addView(playSub);
        playInner.addView(playTxt, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        playBadgeTv = new TextView(ctx);
        playBadgeTv.setText(firstLaunchStoryPending ? "🎬 قصة جديدة" : "⚡ مباشر");
        playBadgeTv.setTextColor(0xFF0A140C);
        playBadgeTv.setTextSize(8.8f);
        playBadgeTv.setTypeface(null, Typeface.BOLD);
        playBadgeTv.setPadding(ip(8), ip(3), ip(8), ip(3));
        playBadgeTv.setBackground(pillBg(0xFFFDF098, Color.WHITE, 10, 0.8f));
        playInner.addView(playBadgeTv);

        playWrap.addView(playInner, new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        attachSpringPress(playWrap, () -> cb.onPlayPressed());
        LinearLayout.LayoutParams pwLp = new LinearLayout.LayoutParams(panelW, ViewGroup.LayoutParams.WRAP_CONTENT);
        pwLp.bottomMargin = ip(compactH ? 6 : 8);
        leftCol.addView(playWrap, pwLp);

        // 6c) FEATURED CINEMA BUTTON — 🎬 فيلم القصة: لاما ضد عمّار (62s HD · Clear Algerian Darija!)
        View storyBtn = makeWideProButton(ctx, "🎬", "فيلم القصة: لاما ضد عمّار",
                "STORY INTRO · 62s FULL HD · صوت دارجة واضحة", "🔥 جديد v10",
                0xE63B101A, 0xE61E0A16, 0xFFFF6848, 0xFFFFB246, compactH,
                () -> cb.onWatchStoryPressed());
        LinearLayout.LayoutParams sbLp = new LinearLayout.LayoutParams(panelW, ViewGroup.LayoutParams.WRAP_CONTENT);
        sbLp.bottomMargin = ip(compactH ? 6 : 8);
        leftCol.addView(storyBtn, sbLp);

        // 6d) 2×2 Sleek Frosted-Glass Action Tiles (Garage 37 | Hanout Ammi Omar | Chaabi Cafe | Settings)
        LinearLayout row1 = new LinearLayout(ctx);
        row1.setOrientation(LinearLayout.HORIZONTAL);
        row1.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        row1.addView(makeGridTile(ctx, "🚘", "معرض المركبات", "37 مركبة ودراجة", 0xFF3CE0FF, compactH,
                () -> cb.onOpenGaragePressed()), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        row1.addView(new View(ctx), new LinearLayout.LayoutParams(ip(7), 1));
        row1.addView(makeGridTile(ctx, "🏪", "حانوت عمي عمر", "14 منتج جزائري", 0xFF42F09B, compactH,
                () -> cb.onOpenHanoutPressed()), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        LinearLayout.LayoutParams r1Lp = new LinearLayout.LayoutParams(panelW, ViewGroup.LayoutParams.WRAP_CONTENT);
        r1Lp.bottomMargin = ip(compactH ? 5 : 7);
        leftCol.addView(row1, r1Lp);

        LinearLayout row2 = new LinearLayout(ctx);
        row2.setOrientation(LinearLayout.HORIZONTAL);
        row2.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        row2.addView(makeGridTile(ctx, "☕", "مقهى الشعبي", "تراث البهجة 1929", 0xFFFFBA49, compactH,
                () -> cb.onOpenCafePressed()), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        row2.addView(new View(ctx), new LinearLayout.LayoutParams(ip(7), 1));
        row2.addView(makeGridTile(ctx, "⚙️", "الإعدادات", "جرافيك · صوت · حفظ", 0xFFD0A8FF, compactH,
                () -> cb.onOpenSettingsPressed()), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        leftCol.addView(row2, new LinearLayout.LayoutParams(panelW, ViewGroup.LayoutParams.WRAP_CONTENT));

        LayoutParams lcLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.MATCH_PARENT);
        lcLp.gravity = Gravity.START | Gravity.CENTER_VERTICAL;
        addView(leftCol, lcLp);

        // 7) Subtle Bottom-Right Hero Identity Tag (under LAMA + TMAX)
        TextView heroTag = new TextView(ctx);
        heroTag.setText("🐊 LAMA  ·  TMAX 560  ·  DRIVER  ·  COXI  ·  JOCKEY  ·  v10.0");
        heroTag.setTextColor(0xDDFCEFC8);
        heroTag.setTextSize(8.8f);
        heroTag.setTypeface(null, Typeface.BOLD);
        heroTag.setLetterSpacing(0.06f);
        heroTag.setPadding(ip(10), ip(3), ip(10), ip(3));
        heroTag.setBackground(pillBg(0x88040B14, 0x66FACA16, 10, 0.8f));
        LayoutParams htLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        htLp.gravity = Gravity.BOTTOM | Gravity.END;
        htLp.setMargins(0, 0, ip(18), ip(18));
        addView(heroTag, htLp);

        // 8) Ultra-thin Bottom Neon Streaming Progress Strip
        LinearLayout botStrip = new LinearLayout(ctx);
        botStrip.setOrientation(LinearLayout.VERTICAL);
        botStrip.setPadding(ip(22), 0, ip(22), ip(6));

        loadStatusTv = new TextView(ctx);
        loadStatusTv.setText("🏛️  جارٍ تجهيز الجزائر العاصمة: 96 مجسم 3D · 52 خامة 2K PBR · فيلم القصة 1080p...");
        loadStatusTv.setTextColor(0xCC9DF8C8);
        loadStatusTv.setTextSize(8.8f);
        loadStatusTv.setTypeface(null, Typeface.BOLD);
        botStrip.addView(loadStatusTv);

        progressTrackPx = Math.max(ip(240), panelW);
        FrameLayout track = new FrameLayout(ctx);
        track.setBackground(pillBg(0xAA07131E, 0x66FACA16, 4, 0.7f));
        progressFill = new View(ctx);
        GradientDrawable fillG = new GradientDrawable(
                GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{0xFF00B85C, 0xFF3CE0FF, 0xFFFACA16});
        fillG.setCornerRadius(dp * 4f);
        progressFill.setBackground(fillG);
        track.addView(progressFill, new LayoutParams(ip(28), ViewGroup.LayoutParams.MATCH_PARENT));
        LinearLayout.LayoutParams trLp = new LinearLayout.LayoutParams(progressTrackPx, ip(4.5f));
        trLp.topMargin = ip(3);
        botStrip.addView(track, trLp);

        LayoutParams bsLp = new LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        bsLp.gravity = Gravity.BOTTOM | Gravity.START;
        addView(botStrip, bsLp);

        // Start subtle breathing parallax on GTA 6 Algiers key-art
        startKeyArtParallax();
        playEntranceAnimation(leftCol);
    }

    public TextureView getBackgroundVideoView() {
        return bgVideoView;
    }

    public void setFirstLaunchBadge(boolean pending) {
        if (playBadgeTv != null) {
            playBadgeTv.setText(pending ? "🎬 قصة جديدة" : "⚡ متابعة");
        }
    }

    public void updateSavedStats(long dinar, int completedMissions) {
        if (profileChipTv != null) {
            profileChipTv.setText(String.format(Locale.US,
                    "🇩🇿  LAMA  ·  💰 %,d دج  ·  🎯 %d/24 مهمة  ·  v10.0",
                    dinar, Math.max(0, Math.min(24, completedMissions))));
        }
    }

    public void updateLoadProgress(int loaded, int total) {
        int safeTotal = Math.max(1, total);
        float pct = Math.max(0.06f, Math.min(1f, (float) loaded / safeTotal));
        if (progressFill != null) {
            ViewGroup.LayoutParams lp = progressFill.getLayoutParams();
            int want = Math.max(ip(12), Math.round(progressTrackPx * pct));
            if (lp.width != want) {
                lp.width = want;
                progressFill.setLayoutParams(lp);
            }
        }
        if (loadStatusTv != null) {
            if (loaded >= safeTotal) {
                loadStatusTv.setText(String.format(Locale.US,
                        "✅  العاصمة جاهزة 100%% · %d مجسم HD · 52 خامة 2K · 100%% بدون إنترنت", safeTotal));
                loadStatusTv.setTextColor(0xFF66FFB2);
            } else {
                loadStatusTv.setText(String.format(Locale.US,
                        "🏛️  تحميل مجسمات الجزائر: %d / %d (%d%%) · جاهز للّعب الآن!",
                        loaded, safeTotal, Math.round(pct * 100f)));
                loadStatusTv.setTextColor(0xFFE0F4FF);
            }
        }
    }

    public void setLoadError(String err) {
        if (loadStatusTv != null) {
            loadStatusTv.setText("⚠️ " + err);
            loadStatusTv.setTextColor(0xFFFF888E);
        }
    }

    public void refreshMuteIcon() {
        if (muteChipTv != null) muteChipTv.setText(cb.isAudioMuted() ? "🔇" : "🔊");
    }

    public void toggleBackdropMode() {
        videoBackdropMode = !videoBackdropMode;
        if (videoBackdropMode) {
            bgVideoView.setVisibility(View.VISIBLE);
            bgVideoView.animate().alpha(1f).setDuration(520L).start();
            modeChipTv.setText("🎨  غلاف GTA 6");
        } else {
            bgVideoView.animate().alpha(0f).setDuration(480L)
                    .withEndAction(() -> bgVideoView.setVisibility(View.INVISIBLE)).start();
            modeChipTv.setText("🎬  خلفية فيديو");
        }
    }

    public void pauseAnimations() {
        fxCanvas.setActive(false);
        logoView.setActive(false);
        playShimmer.setActive(false);
        if (bgBreathX != null) bgBreathX.pause();
        if (bgBreathY != null) bgBreathY.pause();
    }

    public void resumeAnimations() {
        fxCanvas.setActive(true);
        logoView.setActive(true);
        playShimmer.setActive(true);
        if (bgBreathX != null && bgBreathX.isPaused()) bgBreathX.resume();
        if (bgBreathY != null && bgBreathY.isPaused()) bgBreathY.resume();
    }

    private void startKeyArtParallax() {
        keyArtView.setScaleX(1.015f);
        keyArtView.setScaleY(1.015f);
        bgBreathX = ObjectAnimator.ofFloat(keyArtView, View.SCALE_X, 1.015f, 1.072f);
        bgBreathX.setDuration(14000L);
        bgBreathX.setRepeatMode(ValueAnimator.REVERSE);
        bgBreathX.setRepeatCount(ValueAnimator.INFINITE);
        bgBreathX.setInterpolator(new AccelerateDecelerateInterpolator());
        bgBreathX.start();

        bgBreathY = ObjectAnimator.ofFloat(keyArtView, View.SCALE_Y, 1.015f, 1.072f);
        bgBreathY.setDuration(14000L);
        bgBreathY.setRepeatMode(ValueAnimator.REVERSE);
        bgBreathY.setRepeatCount(ValueAnimator.INFINITE);
        bgBreathY.setInterpolator(new AccelerateDecelerateInterpolator());
        bgBreathY.start();
    }

    private void playEntranceAnimation(View leftCol) {
        leftCol.setAlpha(0f);
        leftCol.setTranslationX(-dp * 28f);
        AnimatorSet as = new AnimatorSet();
        as.playTogether(
                ObjectAnimator.ofFloat(leftCol, View.ALPHA, 0f, 1f),
                ObjectAnimator.ofFloat(leftCol, View.TRANSLATION_X, -dp * 28f, 0f));
        as.setDuration(680L);
        as.setInterpolator(new OvershootInterpolator(0.85f));
        as.start();
    }

    private View makeWideProButton(Context ctx, String icon, String titleAr, String subTxt, String badge,
                                   int cTop, int cBot, int stroke, int accent, boolean compact, Runnable onClick) {
        LinearLayout box = new LinearLayout(ctx);
        box.setOrientation(LinearLayout.HORIZONTAL);
        box.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        box.setGravity(Gravity.CENTER_VERTICAL);
        box.setPadding(ip(13), ip(compact ? 7 : 9), ip(12), ip(compact ? 7 : 9));
        GradientDrawable bg = new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT, new int[]{cTop, cBot});
        bg.setCornerRadius(dp * 12f);
        bg.setStroke(ip(1.35f), stroke);
        box.setBackground(bg);
        box.setElevation(dp * 6f);

        View bar = new View(ctx);
        bar.setBackground(pillBg(accent, 0, 3, 0));
        LinearLayout.LayoutParams bLp = new LinearLayout.LayoutParams(ip(3.5f), ip(compact ? 26 : 30));
        bLp.setMarginEnd(ip(9));
        box.addView(bar, bLp);

        TextView ic = new TextView(ctx);
        ic.setText(icon);
        ic.setTextSize(17f);
        LinearLayout.LayoutParams icLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        icLp.setMarginEnd(ip(9));
        box.addView(ic, icLp);

        LinearLayout col = new LinearLayout(ctx);
        col.setOrientation(LinearLayout.VERTICAL);
        TextView t = new TextView(ctx);
        t.setText(titleAr);
        t.setTextColor(Color.WHITE);
        t.setTextSize(compact ? 12.2f : 13.2f);
        t.setTypeface(null, Typeface.BOLD);
        TextView s = new TextView(ctx);
        s.setText(subTxt);
        s.setTextColor(0xFFFFD8C8);
        s.setTextSize(8.0f);
        col.addView(t);
        col.addView(s);
        box.addView(col, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView bd = new TextView(ctx);
        bd.setText(badge);
        bd.setTextColor(0xFF1A0708);
        bd.setTextSize(8.0f);
        bd.setTypeface(null, Typeface.BOLD);
        bd.setPadding(ip(7), ip(2.5f), ip(7), ip(2.5f));
        bd.setBackground(pillBg(accent, Color.WHITE, 8, 0.6f));
        box.addView(bd);

        attachSpringPress(box, onClick);
        return box;
    }

    private View makeGridTile(Context ctx, String icon, String titleAr, String subAr,
                              int neonAccent, boolean compact, Runnable onClick) {
        LinearLayout tile = new LinearLayout(ctx);
        tile.setOrientation(LinearLayout.HORIZONTAL);
        tile.setLayoutDirection(View.LAYOUT_DIRECTION_RTL);
        tile.setGravity(Gravity.CENTER_VERTICAL);
        tile.setPadding(ip(10), ip(compact ? 6 : 8), ip(10), ip(compact ? 6 : 8));
        GradientDrawable bg = new GradientDrawable(
                GradientDrawable.Orientation.TOP_BOTTOM,
                new int[]{0xCC0D1B2D, 0xD907101C});
        bg.setCornerRadius(dp * 11f);
        int softStroke = (0xAA << 24) | (neonAccent & 0x00FFFFFF);
        bg.setStroke(ip(1.1f), softStroke);
        tile.setBackground(bg);
        tile.setElevation(dp * 4f);

        View bar = new View(ctx);
        bar.setBackground(pillBg(neonAccent, 0, 2.5f, 0));
        LinearLayout.LayoutParams bLp = new LinearLayout.LayoutParams(ip(3f), ip(compact ? 22 : 26));
        bLp.setMarginEnd(ip(7));
        tile.addView(bar, bLp);

        TextView ic = new TextView(ctx);
        ic.setText(icon);
        ic.setTextSize(compact ? 14f : 16f);
        LinearLayout.LayoutParams icLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        icLp.setMarginEnd(ip(7));
        tile.addView(ic, icLp);

        LinearLayout col = new LinearLayout(ctx);
        col.setOrientation(LinearLayout.VERTICAL);
        TextView t = new TextView(ctx);
        t.setText(titleAr);
        t.setTextColor(Color.WHITE);
        t.setTextSize(compact ? 10.8f : 11.6f);
        t.setTypeface(null, Typeface.BOLD);
        t.setMaxLines(1);
        TextView s = new TextView(ctx);
        s.setText(subAr);
        s.setTextColor((0xCC << 24) | (neonAccent & 0x00FFFFFF));
        s.setTextSize(7.8f);
        s.setMaxLines(1);
        col.addView(t);
        col.addView(s);
        tile.addView(col, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        attachSpringPress(tile, onClick);
        return tile;
    }

    private void attachSpringPress(View v, Runnable onClick) {
        v.setClickable(true);
        v.setOnTouchListener((view, ev) -> {
            int act = ev.getActionMasked();
            if (act == MotionEvent.ACTION_DOWN) {
                view.animate().scaleX(0.955f).scaleY(0.955f).setDuration(85L).start();
            } else if (act == MotionEvent.ACTION_UP || act == MotionEvent.ACTION_CANCEL) {
                view.animate().scaleX(1f).scaleY(1f).setDuration(140L)
                        .setInterpolator(new OvershootInterpolator(1.6f)).start();
            }
            return false;
        });
        v.setOnClickListener(view -> {
            view.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            onClick.run();
        });
    }

    private GradientDrawable pillBg(int fill, int stroke, float rDp, float sDp) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(rDp * dp);
        if (sDp > 0f && stroke != 0) d.setStroke(Math.max(1, ip(sDp)), stroke);
        return d;
    }

    private int ip(float v) { return Math.round(v * dp); }

    private static Bitmap loadAssetBmp(Context ctx, String rel) {
        try (InputStream is = ctx.getAssets().open(rel)) {
            BitmapFactory.Options o = new BitmapFactory.Options();
            o.inPreferredConfig = Bitmap.Config.RGB_565;
            return BitmapFactory.decodeStream(is, null, o);
        } catch (Throwable ignored) {
            return null;
        }
    }

    // =========================================================================
    // Radiant 60 FPS Multi-Pass Glowing Logo ("الجزائر حومتي · ALGER HOMTI 16")
    // =========================================================================
    private static final class GlowingLogoView extends View {
        private final float dp;
        private final Paint pGlow = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pShadow = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pAr = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pEn = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pSub = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pLine = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pSweep = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pBadge = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF badgeRect = new RectF();
        private final long startMs = System.currentTimeMillis();
        private boolean active = true;
        private int lastW = -1, lastH = -1;

        GlowingLogoView(Context ctx) {
            super(ctx);
            this.dp = ctx.getResources().getDisplayMetrics().density;
            setLayerType(LAYER_TYPE_SOFTWARE, null); // Crisp BlurMaskFilter real optical bloom!
            pAr.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
            pAr.setTextAlign(Paint.Align.LEFT);
            pEn.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD_ITALIC));
            pEn.setTextAlign(Paint.Align.LEFT);
            pEn.setLetterSpacing(0.11f);
            pSub.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
            pSub.setTextAlign(Paint.Align.LEFT);
            pSub.setLetterSpacing(0.10f);
            pGlow.setMaskFilter(new BlurMaskFilter(18f * dp, BlurMaskFilter.Blur.NORMAL));
            pShadow.setTypeface(pAr.getTypeface());
            pShadow.setColor(0xDD02060C);
        }

        void setActive(boolean a) {
            active = a;
            if (a) postInvalidateOnAnimation();
        }

        @Override
        protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            float t = (System.currentTimeMillis() - startMs) * 0.001f;
            float pulse = 0.5f + 0.5f * (float) Math.sin(t * 2.35);

            // Soft radial sunset-gold & emerald neon aura directly behind the logo
            if (w != lastW || h != lastH) {
                lastW = w; lastH = h;
            }
            pGlow.setMaskFilter(null);
            pGlow.setShader(new RadialGradient(
                    w * 0.36f, h * 0.44f, w * 0.50f,
                    new int[]{
                            Color.argb((int)(52 + 34 * pulse), 255, 184, 36),
                            Color.argb((int)(34 + 22 * pulse), 16, 224, 128),
                            0x00000000
                    },
                    new float[]{0f, 0.52f, 1f}, Shader.TileMode.CLAMP));
            c.drawRect(0, 0, w, h, pGlow);
            pGlow.setShader(null);

            // Top eyebrow micro tag + Algerian tri-color bar
            float padX = 2f * dp;
            pBadge.setColor(0xFF00A854);
            c.drawRoundRect(padX, 6f * dp, padX + 14f * dp, 10f * dp, 2f * dp, 2f * dp, pBadge);
            pBadge.setColor(0xFFFFFFFF);
            c.drawRoundRect(padX + 15f * dp, 6f * dp, padX + 29f * dp, 10f * dp, 2f * dp, 2f * dp, pBadge);
            pBadge.setColor(0xFFE02030);
            c.drawRoundRect(padX + 30f * dp, 6f * dp, padX + 44f * dp, 10f * dp, 2f * dp, 2f * dp, pBadge);

            pSub.setTextSize(8.4f * dp);
            pSub.setColor(0xFFEAFCE8);
            c.drawText("EL BAHDJA STUDIOS  ·  EDITION 2026", padX + 52f * dp, 11.2f * dp, pSub);

            // HUGE GLOWING ARABIC TITLE: الجزائر حومتي
            float arSize = Math.min(35f * dp, h * 0.34f);
            float arY = h * 0.46f;
            String titleAr = "الجزائر حومتي";

            // Optical neon outer bloom
            pGlow.setTypeface(pAr.getTypeface());
            pGlow.setTextSize(arSize);
            pGlow.setTextAlign(Paint.Align.LEFT);
            pGlow.setMaskFilter(new BlurMaskFilter((11f + 6f * pulse) * dp, BlurMaskFilter.Blur.NORMAL));
            pGlow.setColor(Color.argb((int)(145 + 75 * pulse), 255, 198, 44));
            c.drawText(titleAr, padX, arY, pGlow);

            // Deep 3D extrusion shadow
            pShadow.setTextSize(arSize);
            c.drawText(titleAr, padX + 2.2f * dp, arY + 3.0f * dp, pShadow);

            // Liquid gold -> pearl white -> warm sunset amber metallic gradient
            pAr.setTextSize(arSize);
            pAr.setShader(new LinearGradient(
                    0, arY - arSize, 0, arY + 4f * dp,
                    new int[]{0xFFFFFFFF, 0xFFFFF2B0, 0xFFFACA16, 0xFFFF8C2B},
                    new float[]{0f, 0.35f, 0.72f, 1f}, Shader.TileMode.CLAMP));
            c.drawText(titleAr, padX, arY, pAr);
            pAr.setShader(null);

            // Periodic diagonal white-gold specular glint beam sweeping across title!
            float cycle = (t % 3.4f) / 1.15f;
            if (cycle <= 1.0f) {
                float sx = -w * 0.2f + cycle * (w * 1.4f);
                pSweep.setTypeface(pAr.getTypeface());
                pSweep.setTextSize(arSize);
                pSweep.setShader(new LinearGradient(
                        sx - 28f * dp, arY - arSize, sx + 28f * dp, arY,
                        new int[]{0x00FFFFFF, 0xCCFFFFFF, 0x00FFFFFF},
                        null, Shader.TileMode.CLAMP));
                c.drawText(titleAr, padX, arY, pSweep);
                pSweep.setShader(null);
            }

            // BOLD ROCKSTAR-STYLE CHROME SUB-EMBLEM: ALGER HOMTI  [16]
            float enSize = Math.min(22.5f * dp, h * 0.21f);
            float enY = h * 0.73f;
            String titleEn = "ALGER HOMTI";
            pGlow.setTypeface(pEn.getTypeface());
            pGlow.setTextSize(enSize);
            pGlow.setMaskFilter(new BlurMaskFilter((8f + 5f * pulse) * dp, BlurMaskFilter.Blur.NORMAL));
            pGlow.setColor(Color.argb((int)(120 + 70 * pulse), 48, 240, 168));
            c.drawText(titleEn, padX, enY, pGlow);

            pEn.setTextSize(enSize);
            pEn.setShader(new LinearGradient(
                    0, enY - enSize, w * 0.75f, enY,
                    new int[]{0xFFFFFFFF, 0xFF8CFFCE, 0xFF42E6FF, 0xFFFFD86B},
                    null, Shader.TileMode.CLAMP));
            c.drawText(titleEn, padX, enY, pEn);
            float enW = pEn.measureText(titleEn);
            pEn.setShader(null);

            // Glowing [16] Wilaya emblem badge right beside ALGER HOMTI!
            float bx = padX + enW + 9f * dp;
            float bw = 36f * dp, bh = 21f * dp;
            badgeRect.set(bx, enY - bh + 3.5f * dp, bx + bw, enY + 3.5f * dp);
            pGlow.setMaskFilter(new BlurMaskFilter((7f + 4f * pulse) * dp, BlurMaskFilter.Blur.NORMAL));
            pGlow.setColor(Color.argb((int)(145 + 65 * pulse), 255, 88, 128));
            c.drawRoundRect(badgeRect, 6f * dp, 6f * dp, pGlow);

            pBadge.setShader(new LinearGradient(
                    badgeRect.left, badgeRect.top, badgeRect.right, badgeRect.bottom,
                    new int[]{0xFFFF4D6D, 0xFFFF9A2E, 0xFFFACA16}, null, Shader.TileMode.CLAMP));
            c.drawRoundRect(badgeRect, 6f * dp, 6f * dp, pBadge);
            pBadge.setShader(null);

            Paint p16 = new Paint(Paint.ANTI_ALIAS_FLAG);
            p16.setColor(0xFF0A0810);
            p16.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD_ITALIC));
            p16.setTextSize(13f * dp);
            p16.setTextAlign(Paint.Align.CENTER);
            c.drawText("16", badgeRect.centerX(), badgeRect.centerY() + 4.8f * dp, p16);

            // Glowing sunset-to-emerald razor divider rule + Story tagline
            float ly = h * 0.82f;
            pLine.setStrokeWidth(1.8f * dp);
            pLine.setShader(new LinearGradient(
                    padX, ly, w * 0.88f, ly,
                    new int[]{0xFF00E676, 0xFFFACA16, 0xFFFF5E7E, 0x00FF5E7E},
                    null, Shader.TileMode.CLAMP));
            c.drawLine(padX, ly, w * 0.88f, ly, pLine);
            pLine.setShader(null);

            pSub.setTextSize(8.8f * dp);
            pSub.setColor(0xF0FFEEC2);
            c.drawText("LAMA : RISE OF ALGIERS  ·  قصة الإنتقام والشارع الجزائري", padX, h * 0.95f, pSub);

            if (active && isAttachedToWindow()) postInvalidateOnAnimation();
        }
    }

    // =========================================================================
    // Continuous Diagonal Specular Sheen Sweep inside Primary Hero PLAY Button
    // =========================================================================
    private static final class ShimmerSweepView extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path clipPath = new Path();
        private final RectF rect = new RectF();
        private final float radiusPx;
        private final long t0 = System.currentTimeMillis();
        private boolean active = true;

        ShimmerSweepView(Context ctx) {
            super(ctx);
            this.radiusPx = 14f * ctx.getResources().getDisplayMetrics().density;
        }

        void setActive(boolean a) {
            active = a;
            if (a) postInvalidateOnAnimation();
        }

        @Override
        protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            float t = ((System.currentTimeMillis() - t0) % 2800L) / 950f;
            if (t <= 1.0f) {
                rect.set(0, 0, w, h);
                clipPath.reset();
                clipPath.addRoundRect(rect, radiusPx, radiusPx, Path.Direction.CW);
                c.save();
                c.clipPath(clipPath);
                float cx = -w * 0.25f + t * (w * 1.5f);
                p.setShader(new LinearGradient(
                        cx - h * 0.9f, 0, cx + h * 0.9f, h,
                        new int[]{0x00FFFFFF, 0x55FFF9CC, 0x00FFFFFF},
                        null, Shader.TileMode.CLAMP));
                c.drawRect(rect, p);
                c.restore();
            }
            if (active && isAttachedToWindow()) postInvalidateOnAnimation();
        }
    }

    // =========================================================================
    // 60 FPS GTA-6 Atmospheric Particles: Volumetric God-Rays + Rising Embers
    // =========================================================================
    private static final class LobbyFxCanvas extends View {
        private static final int COUNT = 56;
        private final float[] px = new float[COUNT];
        private final float[] py = new float[COUNT];
        private final float[] spd = new float[COUNT];
        private final float[] rad = new float[COUNT];
        private final float[] ph = new float[COUNT];
        private final int[] col = new int[COUNT];
        private final Paint pRay = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pDot = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path rayPath = new Path();
        private final float dp;
        private long lastMs = System.currentTimeMillis();
        private final long t0 = lastMs;
        private boolean active = true;

        LobbyFxCanvas(Context ctx) {
            super(ctx);
            this.dp = ctx.getResources().getDisplayMetrics().density;
            Random r = new Random(162026L);
            int[] palette = {0xFFFFD86B, 0xFFFF9640, 0xFF42FFA8, 0xFFFF6E9C, 0xFFFFFFFF};
            for (int i = 0; i < COUNT; i++) {
                px[i] = r.nextFloat();
                py[i] = r.nextFloat();
                spd[i] = 0.018f + r.nextFloat() * 0.042f;
                rad[i] = (1.1f + r.nextFloat() * (i % 7 == 0 ? 5.2f : 2.2f)) * dp;
                ph[i] = r.nextFloat() * 6.283f;
                col[i] = palette[i % palette.length];
            }
        }

        void setActive(boolean a) {
            active = a;
            lastMs = System.currentTimeMillis();
            if (a) postInvalidateOnAnimation();
        }

        @Override
        protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            long now = System.currentTimeMillis();
            float dt = Math.min(0.05f, Math.max(0.001f, (now - lastMs) * 0.001f));
            lastMs = now;
            float t = (now - t0) * 0.001f;

            // Soft diagonal volumetric golden sunset rays fanning from Maqam Echahid (upper-right 0.72, 0.14)
            float ox = w * 0.72f, oy = h * 0.14f;
            for (int ri = 0; ri < 3; ri++) {
                float sway = (float) Math.sin(t * (0.42 + ri * 0.18) + ri * 1.7) * w * 0.045f;
                float bx = w * (0.12f + ri * 0.24f) + sway;
                float bw = w * (0.14f + ri * 0.03f);
                rayPath.reset();
                rayPath.moveTo(ox, oy);
                rayPath.lineTo(bx, h);
                rayPath.lineTo(bx + bw, h);
                rayPath.close();
                int a = (int)(16 + 10 * Math.sin(t * 0.9 + ri * 2.1));
                pRay.setShader(new LinearGradient(
                        ox, oy, bx + bw * 0.5f, h,
                        Color.argb(a, 255, 206, 110), 0x00FFCE6E, Shader.TileMode.CLAMP));
                c.drawPath(rayPath, pRay);
            }
            pRay.setShader(null);

            // Subtle horizontal anamorphic magenta-gold sunset streak near upper sky
            float flareA = 18f + 12f * (float) Math.sin(t * 1.3);
            pRay.setShader(new LinearGradient(
                    0, h * 0.22f, w, h * 0.22f,
                    new int[]{0x00FF7090, Color.argb((int) flareA, 255, 195, 92), Color.argb((int)(flareA * 1.3f), 255, 240, 180), 0x00FF7090},
                    new float[]{0f, 0.45f, 0.72f, 1f}, Shader.TileMode.CLAMP));
            c.drawRect(0, h * 0.205f, w, h * 0.232f, pRay);
            pRay.setShader(null);

            // Drifting glowing golden embers & sunset bokeh orbs
            for (int i = 0; i < COUNT; i++) {
                py[i] -= spd[i] * dt;
                px[i] += (float) Math.sin(t * 1.15 + ph[i]) * 0.008f * dt;
                if (py[i] < -0.05f) {
                    py[i] = 1.05f;
                    px[i] = (px[i] + 0.37f) % 1.0f;
                }
                float x = px[i] * w;
                float y = py[i] * h;
                float tw = 0.45f + 0.55f * (float) Math.sin(t * 3.1 + ph[i]);
                float r = rad[i];
                int base = col[i] & 0x00FFFFFF;
                // Outer soft halo
                pDot.setColor((Math.round(tw * (i % 7 == 0 ? 34 : 62)) << 24) | base);
                c.drawCircle(x, y, r * 2.6f, pDot);
                // Crisp glowing core
                pDot.setColor((Math.round(tw * (i % 7 == 0 ? 95 : 195)) << 24) | base);
                c.drawCircle(x, y, r, pDot);
            }

            if (active && isAttachedToWindow()) postInvalidateOnAnimation();
        }
    }
}
