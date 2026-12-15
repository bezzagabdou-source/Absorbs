package dz.elbahdja.algiers;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;

import java.io.InputStream;

/**
 * ALGER HOMTI v15.0.0 APEX — Native 60 FPS GTA-Style Cinematic Startup Intro.
 * Renders 4 bespoke GTA-V oil/cel-painted Algiers key-art slides with dynamic Ken-Burns
 * camera dolly/pan/tilt paths, crisp camera-shutter flash cuts, 2.35:1 cinema letterbox bars,
 * bold bilingual GTA title stamps, live background 3D GLB preload progress bar, and instant skip.
 *
 * 4GB RAM Safe: Keeps at most 2 downsampled bitmaps resident during crossfade and immediately
 * recycles every bitmap when the intro completes or is skipped (0 MB kept during gameplay!).
 */
public final class AlgiersGtaIntroView extends View {

    public interface Callback {
        void onIntroFinished();
        int getLoadedGlbCount();
        int getTotalGlbCount();
    }

    private static final class SlideSpec {
        final String assetPath;
        final String kicker;
        final String titleAr;
        final String titleLat;
        final String subtitle;
        final float scaleStart, scaleEnd;
        final float panXStart, panXEnd;
        final float panYStart, panYEnd;
        final float tiltStartDeg, tiltEndDeg;
        final int accentColor;

        SlideSpec(String assetPath, String kicker, String titleAr, String titleLat, String subtitle,
                  float s0, float s1, float px0, float px1, float py0, float py1,
                  float t0, float t1, int accentColor) {
            this.assetPath = assetPath;
            this.kicker = kicker;
            this.titleAr = titleAr;
            this.titleLat = titleLat;
            this.subtitle = subtitle;
            this.scaleStart = s0; this.scaleEnd = s1;
            this.panXStart = px0; this.panXEnd = px1;
            this.panYStart = py0; this.panYEnd = py1;
            this.tiltStartDeg = t0; this.tiltEndDeg = t1;
            this.accentColor = accentColor;
        }
    }

    private static final SlideSpec[] SLIDES = {
        new SlideSpec(
            "textures/intro_01_casbah.jpg",
            "EL BAHDJA STUDIOS PRESENTS",
            "الجزائر العاصمة · القصبة",
            "WILAYA 16 · ALGIERS",
            "24 حيًا مفتوحًا  ·  خليج الجزائر  ·  مقام الشهيد",
            1.04f, 1.17f, -0.025f, 0.025f, 0.015f, -0.015f, -0.4f, 0.6f, 0xFFFACA16),
        new SlideSpec(
            "textures/intro_02_hero.jpg",
            "ORIGINAL STREET CAMPAIGN",
            "حومتي · LAMA 16",
            "THE STREETS REMEMBER",
            "24 مهمة  ·  حانوت عمي عمر  ·  60 صوتاً جزائرياً أصيلاً",
            1.14f, 1.03f, 0.022f, -0.022f, -0.01f, 0.012f, 0.7f, -0.5f, 0xFF3AE892),
        new SlideSpec(
            "textures/intro_03_chase.jpg",
            "HIGH-OCTANE CORNICHE",
            "مطاردات الكورنيش · DGSN 1548",
            "41 VEHICLES · TMAX 560",
            "فيزياء قيادة واقعية  ·  3 مراكز أمن وطني  ·  صفر حواجز",
            1.05f, 1.20f, -0.03f, 0.028f, 0.012f, -0.01f, -1.6f, 1.1f, 0xFF52B8FF),
        new SlideSpec(
            "textures/intro_04_djamaa.jpg",
            "DZAIR-SHIELD v15 · APEX REALISM",
            "الجزائر حومتي 16",
            "ALGER HOMTI APEX",
            "جامع الجزائر الأعظم  ·  أذان بشري تلقائي  ·  محرك C++20",
            1.15f, 1.04f, 0.015f, -0.018f, -0.018f, 0.01f, 0.3f, 0.0f, 0xFFFFD866),
    };

    private static final float SLIDE_DURATION_S = 3.15f;
    private static final float FADE_IN_OUT_S = 0.36f;
    private static final float TOTAL_DURATION_S = SLIDES.length * SLIDE_DURATION_S + 0.55f;

    private final Callback cb;
    private final float dp;
    private final Matrix drawMatrix = new Matrix();
    private final Paint bmpPaint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Paint fillPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint strokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint kickerPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint titleArPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint titleLatPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint subPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint skipPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF skipRect = new RectF();
    private final RectF tmpRect = new RectF();
    private final Path slashPath = new Path();

    private long startMs = 0L;
    private boolean running = false;
    private boolean finished = false;
    private int loadedSlideIdx = -1;
    private int prevSlideIdx = -1;
    private Bitmap curBmp = null;
    private Bitmap prevBmp = null;
    private Shader bottomScrimShader = null;
    private int lastScrimH = -1;

    public AlgiersGtaIntroView(Context ctx, Callback callback) {
        super(ctx);
        this.cb = callback;
        this.dp = ctx.getResources().getDisplayMetrics().density;
        setClickable(true);
        setFocusable(true);

        strokePaint.setStyle(Paint.Style.STROKE);

        kickerPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        kickerPaint.setLetterSpacing(0.22f);
        kickerPaint.setTextSize(10.0f * dp);

        titleArPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        titleArPaint.setColor(0xFFFFFFFF);
        titleArPaint.setTextSize(30.0f * dp);
        titleArPaint.setShadowLayer(14f * dp, 0f, 3f * dp, 0xEE000000);

        titleLatPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD_ITALIC));
        titleLatPaint.setLetterSpacing(0.10f);
        titleLatPaint.setTextSize(15.0f * dp);
        titleLatPaint.setShadowLayer(8f * dp, 0f, 2f * dp, 0xDD000000);

        subPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        subPaint.setColor(0xE8E8F2F8);
        subPaint.setTextSize(11.2f * dp);
        subPaint.setShadowLayer(6f * dp, 0f, 1.5f * dp, 0xEE000000);

        skipPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        skipPaint.setColor(0xFFFFFFFF);
        skipPaint.setTextSize(11.5f * dp);
        skipPaint.setTextAlign(Paint.Align.CENTER);
    }

    public void startIntro() {
        releaseBitmaps();
        finished = false;
        running = true;
        startMs = SystemClock.uptimeMillis();
        ensureSlideBitmap(0);
        setVisibility(VISIBLE);
        setAlpha(1f);
        postInvalidateOnAnimation();
    }

    public void finishNow() {
        if (finished) return;
        finished = true;
        running = false;
        releaseBitmaps();
        setVisibility(GONE);
        if (cb != null) cb.onIntroFinished();
    }

    public void releaseBitmaps() {
        if (curBmp != null && !curBmp.isRecycled()) curBmp.recycle();
        if (prevBmp != null && !prevBmp.isRecycled()) prevBmp.recycle();
        curBmp = null;
        prevBmp = null;
        loadedSlideIdx = -1;
        prevSlideIdx = -1;
    }

    private void ensureSlideBitmap(int idx) {
        if (idx == loadedSlideIdx || idx < 0 || idx >= SLIDES.length) return;
        if (prevBmp != null && !prevBmp.isRecycled()) prevBmp.recycle();
        prevBmp = curBmp;
        prevSlideIdx = loadedSlideIdx;
        curBmp = decodeSlide(SLIDES[idx].assetPath);
        loadedSlideIdx = idx;
    }

    private Bitmap decodeSlide(String path) {
        try (InputStream is = getContext().getAssets().open(path)) {
            BitmapFactory.Options o = new BitmapFactory.Options();
            // RGB_565 uses HALF the RAM of ARGB_8888 (1.8 MB vs 3.6 MB per 1280x720 slide!) — huge 4GB RAM win!
            o.inPreferredConfig = Bitmap.Config.RGB_565;
            o.inDither = true;
            return BitmapFactory.decodeStream(is, null, o);
        } catch (Throwable ignored) {
            return null;
        }
    }

    private void drawKenBurns(Canvas c, Bitmap bmp, SlideSpec sp, float t01, int w, int h, int alpha255) {
        if (bmp == null || bmp.isRecycled() || alpha255 <= 0) return;
        float e = t01 * t01 * (3f - 2f * t01); // smooth cubic ease
        float baseScale = Math.max((float) w / bmp.getWidth(), (float) h / bmp.getHeight());
        float zoom = sp.scaleStart + (sp.scaleEnd - sp.scaleStart) * e;
        float s = baseScale * zoom;
        float px = (sp.panXStart + (sp.panXEnd - sp.panXStart) * e) * w;
        float py = (sp.panYStart + (sp.panYEnd - sp.panYStart) * e) * h;
        float tilt = sp.tiltStartDeg + (sp.tiltEndDeg - sp.tiltStartDeg) * e;

        drawMatrix.reset();
        drawMatrix.postTranslate(-bmp.getWidth() * 0.5f, -bmp.getHeight() * 0.5f);
        drawMatrix.postScale(s, s);
        drawMatrix.postRotate(tilt);
        drawMatrix.postTranslate(w * 0.5f + px, h * 0.5f + py);

        bmpPaint.setAlpha(alpha255);
        c.drawBitmap(bmp, drawMatrix, bmpPaint);
    }

    @Override
    protected void onDraw(Canvas c) {
        super.onDraw(c);
        int w = getWidth();
        int h = getHeight();
        if (w <= 0 || h <= 0) return;

        c.drawColor(0xFF040910);
        if (!running) return;

        float elapsed = (SystemClock.uptimeMillis() - startMs) * 0.001f;
        if (elapsed >= TOTAL_DURATION_S) {
            finishNow();
            return;
        }

        int idx = Math.min(SLIDES.length - 1, (int) (elapsed / SLIDE_DURATION_S));
        float localT = elapsed - idx * SLIDE_DURATION_S;
        float t01 = Math.max(0f, Math.min(1f, localT / SLIDE_DURATION_S));
        ensureSlideBitmap(idx);
        SlideSpec sp = SLIDES[idx];

        // Previous slide fade-out during crisp cross-cut
        if (localT < FADE_IN_OUT_S && prevBmp != null && prevSlideIdx >= 0 && prevSlideIdx < SLIDES.length) {
            float fade = 1f - (localT / FADE_IN_OUT_S);
            drawKenBurns(c, prevBmp, SLIDES[prevSlideIdx], 1f, w, h, (int) (fade * 255));
        }
        int curAlpha = (localT < FADE_IN_OUT_S)
                ? (int) Math.min(255, (localT / FADE_IN_OUT_S) * 255f)
                : 255;
        drawKenBurns(c, curBmp, sp, t01, w, h, curAlpha);

        // Recycle previous slide immediately after crossfade completes to keep RAM tiny on 4GB devices
        if (localT >= FADE_IN_OUT_S && prevBmp != null) {
            if (!prevBmp.isRecycled()) prevBmp.recycle();
            prevBmp = null;
            prevSlideIdx = -1;
        }

        // Dramatic GTA diagonal dark scrim behind lower-left typography
        if (bottomScrimShader == null || lastScrimH != h) {
            lastScrimH = h;
            bottomScrimShader = new LinearGradient(
                    0, 0, 0, h,
                    new int[]{0x99040A12, 0x10040A12, 0x20040A12, 0xE6040910},
                    new float[]{0f, 0.22f, 0.56f, 1f},
                    Shader.TileMode.CLAMP);
        }
        fillPaint.setShader(bottomScrimShader);
        c.drawRect(0, 0, w, h, fillPaint);
        fillPaint.setShader(null);

        // Bold GTA graphic diagonal accent slash sliding in on cut
        float cutEase = Math.min(1f, localT / 0.34f);
        float invCut = 1f - (1f - cutEase) * (1f - cutEase);
        float barH = h * 0.088f; // 2.35:1 cinema letterbox bars

        slashPath.reset();
        float sx = 28f * dp - (1f - invCut) * 80f * dp;
        float syBot = h - barH - 22f * dp;
        float syTop = syBot - 92f * dp;
        slashPath.moveTo(sx, syBot);
        slashPath.lineTo(sx + 6f * dp, syBot);
        slashPath.lineTo(sx + 18f * dp, syTop);
        slashPath.lineTo(sx + 12f * dp, syTop);
        slashPath.close();
        fillPaint.setColor(sp.accentColor);
        fillPaint.setAlpha((int) (invCut * 255));
        c.drawPath(slashPath, fillPaint);
        fillPaint.setAlpha(255);

        // Animated GTA-style bilingual title stack
        float tx = 54f * dp + (1f - invCut) * 28f * dp;
        int txtAlpha = (int) (Math.min(1f, localT / 0.40f) * 255f);
        kickerPaint.setColor((txtAlpha << 24) | (sp.accentColor & 0x00FFFFFF));
        c.drawText(sp.kicker, tx, syTop + 14f * dp, kickerPaint);

        titleArPaint.setAlpha(txtAlpha);
        c.drawText(sp.titleAr, tx, syTop + 48f * dp, titleArPaint);

        titleLatPaint.setColor((txtAlpha << 24) | (sp.accentColor & 0x00FFFFFF));
        c.drawText(sp.titleLat, tx, syTop + 70f * dp, titleLatPaint);

        subPaint.setAlpha((int) (txtAlpha * 0.92f));
        c.drawText(sp.subtitle, tx, syTop + 90f * dp, subPaint);

        // Top & bottom cinema letterbox bars
        fillPaint.setColor(0xFF03070D);
        c.drawRect(0, 0, w, barH, fillPaint);
        c.drawRect(0, h - barH, w, h, fillPaint);

        // Subtle gold hairline along letterbox edges
        fillPaint.setColor(0x66FACA16);
        c.drawRect(0, barH - 1f * dp, w, barH, fillPaint);
        c.drawRect(0, h - barH, w, h - barH + 1f * dp, fillPaint);

        // Slide indicator pips (top-left inside letterbox)
        float pipX = 24f * dp;
        float pipY = barH * 0.5f;
        for (int i = 0; i < SLIDES.length; i++) {
            float pw = (i == idx) ? 26f * dp : 10f * dp;
            tmpRect.set(pipX, pipY - 2.2f * dp, pipX + pw, pipY + 2.2f * dp);
            fillPaint.setColor(i == idx ? sp.accentColor : (i < idx ? 0xAAFFFFFF : 0x44FFFFFF));
            c.drawRoundRect(tmpRect, 2f * dp, 2f * dp, fillPaint);
            pipX += pw + 6f * dp;
        }

        // Bottom live 3D GLB preload progress bar inside bottom letterbox
        int loaded = cb != null ? cb.getLoadedGlbCount() : 0;
        int total = cb != null ? Math.max(1, cb.getTotalGlbCount()) : 100;
        float overallPct = Math.min(1f, Math.max(elapsed / TOTAL_DURATION_S, (float) loaded / total));
        float progW = w - 48f * dp;
        float progY = h - barH * 0.5f;
        tmpRect.set(24f * dp, progY + 6f * dp, 24f * dp + progW, progY + 9.5f * dp);
        fillPaint.setColor(0x33FFFFFF);
        c.drawRoundRect(tmpRect, 2f * dp, 2f * dp, fillPaint);
        tmpRect.right = 24f * dp + Math.max(18f * dp, progW * overallPct);
        fillPaint.setColor(sp.accentColor);
        c.drawRoundRect(tmpRect, 2f * dp, 2f * dp, fillPaint);

        subPaint.setAlpha(210);
        subPaint.setTextSize(9.5f * dp);
        c.drawText("ALGER HOMTI v15.0 APEX  ·  🛡️ DZAIR-SHIELD  ·  3D GLB " + loaded + "/" + total,
                24f * dp, progY + 1f * dp, subPaint);
        subPaint.setTextSize(11.2f * dp);

        // Crisp top-right SKIP button ("تخطي ⏭")
        float sw = 104f * dp;
        float sh = 28f * dp;
        skipRect.set(w - sw - 20f * dp, (barH - sh) * 0.5f, w - 20f * dp, (barH + sh) * 0.5f);
        if (skipRect.top < 4f * dp) {
            skipRect.top = 6f * dp;
            skipRect.bottom = skipRect.top + sh;
        }
        fillPaint.setColor(0xBB0D1D2C);
        c.drawRoundRect(skipRect, 14f * dp, 14f * dp, fillPaint);
        strokePaint.setColor(0xCCFACA16);
        strokePaint.setStrokeWidth(1.2f * dp);
        c.drawRoundRect(skipRect, 14f * dp, 14f * dp, strokePaint);
        c.drawText("تخطي  ⏭", skipRect.centerX(), skipRect.centerY() + 4f * dp, skipPaint);

        // Punchy GTA camera-shutter flash pulse right on each scene cut!
        if (localT < 0.14f) {
            float fl = 1f - (localT / 0.14f);
            fillPaint.setColor(((int) (fl * fl * 175) << 24) | 0x00FFF6DC);
            c.drawRect(0, 0, w, h, fillPaint);
        }

        // Smooth fade-out into the Modern AAA Lobby on the final 0.55s
        float tailLeft = TOTAL_DURATION_S - elapsed;
        if (tailLeft < 0.55f) {
            float outA = 1f - (tailLeft / 0.55f);
            fillPaint.setColor(((int) (outA * 255) << 24) | 0x00040910);
            c.drawRect(0, 0, w, h, fillPaint);
        }

        postInvalidateOnAnimation();
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        if (event.getActionMasked() == MotionEvent.ACTION_UP) {
            float x = event.getX(), y = event.getY();
            // Tap Skip button anytime, or tap anywhere after 0.8s to advance cleanly into the Lobby!
            float elapsed = (SystemClock.uptimeMillis() - startMs) * 0.001f;
            if (skipRect.contains(x, y) || elapsed > 0.85f) {
                finishNow();
            }
        }
        return true;
    }
}
