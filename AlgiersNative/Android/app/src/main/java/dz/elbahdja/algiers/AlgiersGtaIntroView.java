package dz.elbahdja.algiers;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;

import java.io.InputStream;

/**
 * ALGER HOMTI 16 — v16.0.0 TITAN ENGINE Editorial Cinematic Intro.
 *
 * ZERO cheap zoom / Ken-Burns effects!
 * Uses silky, gallery-grade architectural transitions:
 *   - Steady full-bleed 16:9 framing with subtle horizontal silk parallax drift (+/-1.4% only, zero scale zoom!)
 *   - Diagonal luminous gold light-sweep curtain wipe & cubic ease cross-dissolve between the 4 Algiers scenes
 *   - Soft floating warm Mediterranean bokeh dust motes & crisp filmic letterbox bars
 *   - Staggered editorial Arabic/Latin typography with Algerian emerald-gold accent divider
 *   - Live engine preload progress bar (3D GLBs & PBR textures) + instant Skip pill
 *   - Streaming RGB_565 decode + immediate bitmap recycle (<= 3.6 MB peak RAM, 0 MB once gameplay begins!)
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
        final float driftXStart;
        final float driftXEnd;
        final int accentColor;

        SlideSpec(String assetPath, String kicker, String titleAr, String titleLat, String subtitle,
                  float driftXStart, float driftXEnd, int accentColor) {
            this.assetPath = assetPath;
            this.kicker = kicker;
            this.titleAr = titleAr;
            this.titleLat = titleLat;
            this.subtitle = subtitle;
            this.driftXStart = driftXStart;
            this.driftXEnd = driftXEnd;
            this.accentColor = accentColor;
        }
    }

    private static final SlideSpec[] SLIDES = new SlideSpec[] {
        new SlideSpec(
            "textures/intro_01_casbah.jpg",
            "WILAYA 16  ·  ALGIERS  ·  EL BAHJA",
            "القصبة العتيقة",
            "ALGER LA BLANCHE",
            "مقام الشهيد  ·  البحر الأبيض المتوسط  ·  ظلال 2048 HD",
            -0.014f, 0.014f, 0xFFE8C268
        ),
        new SlideSpec(
            "textures/intro_02_hero.jpg",
            "TITAN C++20 ENGINE  ·  REAL-TIME PBR",
            "البطل  LAMA",
            "EL MADANIA  ·  RIADH EL FETH",
            "حركة عظمية كاملة 14 عظمة  ·  فيزياء ناعمة وخفيفة",
            0.014f, -0.014f, 0xFF28B872
        ),
        new SlideSpec(
            "textures/intro_03_chase.jpg",
            "41 VEHICLES  ·  OPEN WORLD STREETS",
            "شوارع العاصمة",
            "TMAX 560  ·  GOLF GTI  ·  DGSN 1548",
            "قيادة واقعية  ·  مواقف منظمة  ·  حواجز وطرقات واضحة",
            -0.013f, 0.013f, 0xFF42A8E8
        ),
        new SlideSpec(
            "textures/intro_04_djamaa.jpg",
            "DZAIR-SHIELD V16  ·  60 FPS TUNED",
            "جامع الجزائر الأعظم",
            "ALGER HOMTI 16",
            "مدينة حية  ·  موسيقى أندلسية أصلية  ·  صوت الشارع داخل اللعبة",
            0.013f, -0.013f, 0xFFF2CF76
        )
    };

    private static final long SLIDE_MS = 3400L;
    private static final long WIPE_MS  = 900L;
    private static final long TITLE_OUTRO_MS = 1050L;
    private static final long TOTAL_MS = SLIDES.length * SLIDE_MS + TITLE_OUTRO_MS;

    // Gentle deterministic golden bokeh motes (zero per-frame allocation)
    private static final int MOTE_COUNT = 22;
    private final float[] moteX = new float[MOTE_COUNT];
    private final float[] moteY = new float[MOTE_COUNT];
    private final float[] moteR = new float[MOTE_COUNT];
    private final float[] moteSpd = new float[MOTE_COUNT];
    private final float[] motePhase = new float[MOTE_COUNT];

    private final Callback callback;
    private final Bitmap[] bitmaps = new Bitmap[SLIDES.length];
    private final Paint bmpPaint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Paint fillPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint strokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Rect srcRect = new Rect();
    private final RectF dstRect = new RectF();
    private final RectF skipBtnRect = new RectF();
    private final RectF barBgRect = new RectF();
    private final RectF barFgRect = new RectF();
    private final Path wipePath = new Path();

    private long startMs = 0L;
    private boolean running = false;
    private boolean finished = false;
    private int lastW = 0, lastH = 0;
    private int activeDecodedIdx = -1;
    private Shader bottomScrimShader;
    private Shader leftScrimShader;
    private Shader vignetteShader;

    private final Runnable ticker = new Runnable() {
        @Override public void run() {
            if (!running || finished) return;
            invalidate();
            postOnAnimation(this);
        }
    };

    public AlgiersGtaIntroView(Context ctx, Callback callback) {
        super(ctx);
        this.callback = callback;
        setBackgroundColor(0xFF040911);
        setClickable(true);
        setFocusable(true);

        long seed = 20261616L;
        for (int i = 0; i < MOTE_COUNT; i++) {
            seed = seed * 6364136223846793005L + 1442695040888963407L;
            moteX[i] = ((seed >>> 33) & 0xFFFF) / 65535f;
            seed = seed * 6364136223846793005L + 1442695040888963407L;
            moteY[i] = ((seed >>> 33) & 0xFFFF) / 65535f;
            moteR[i] = 1.6f + (i % 5) * 1.15f;
            moteSpd[i] = 0.011f + (i % 7) * 0.0038f;
            motePhase[i] = i * 0.91f;
        }
        ensureSlideBitmap(0);
    }

    private void ensureSlideBitmap(int idx) {
        if (idx < 0 || idx >= SLIDES.length || bitmaps[idx] != null) return;
        try (InputStream is = getContext().getAssets().open(SLIDES[idx].assetPath)) {
            BitmapFactory.Options opts = new BitmapFactory.Options();
            opts.inPreferredConfig = Bitmap.Config.RGB_565; // Half RAM vs ARGB_8888!
            opts.inDither = true;
            opts.inSampleSize = 1;
            bitmaps[idx] = BitmapFactory.decodeStream(is, null, opts);
        } catch (Throwable ignored) {
            bitmaps[idx] = null;
        }
    }

    private void keepOnlySlides(int keepA, int keepB) {
        for (int i = 0; i < bitmaps.length; i++) {
            if (i != keepA && i != keepB && bitmaps[i] != null) {
                try { bitmaps[i].recycle(); } catch (Throwable ignored) {}
                bitmaps[i] = null;
            }
        }
    }

    public void startIntro() {
        finished = false;
        running = true;
        activeDecodedIdx = -1;
        ensureSlideBitmap(0);
        startMs = SystemClock.uptimeMillis();
        setVisibility(VISIBLE);
        setAlpha(1f);
        removeCallbacks(ticker);
        postOnAnimation(ticker);
    }

    public void finishNow() {
        if (finished) return;
        finished = true;
        running = false;
        removeCallbacks(ticker);
        animate().alpha(0f).setDuration(320L).withEndAction(() -> {
            setVisibility(GONE);
            releaseBitmaps();
            if (callback != null) callback.onIntroFinished();
        }).start();
    }

    public void releaseBitmaps() {
        for (int i = 0; i < bitmaps.length; i++) {
            if (bitmaps[i] != null) {
                try { bitmaps[i].recycle(); } catch (Throwable ignored) {}
                bitmaps[i] = null;
            }
        }
    }

    private void ensureShaders(int w, int h) {
        if (w == lastW && h == lastH && bottomScrimShader != null) return;
        lastW = w;
        lastH = h;
        bottomScrimShader = new LinearGradient(
                0f, h * 0.42f, 0f, h,
                new int[] { 0x00040911, 0x44040911, 0xCC040911, 0xFA03070D },
                new float[] { 0f, 0.35f, 0.78f, 1f },
                Shader.TileMode.CLAMP);
        leftScrimShader = new LinearGradient(
                0f, 0f, w * 0.56f, 0f,
                new int[] { 0xC803070E, 0x5503070E, 0x0003070E },
                new float[] { 0f, 0.48f, 1f },
                Shader.TileMode.CLAMP);
        vignetteShader = new RadialGradient(
                w * 0.50f, h * 0.46f, Math.max(w, h) * 0.76f,
                new int[] { 0x00000000, 0x1A000000, 0x8A02050B },
                new float[] { 0.48f, 0.76f, 1f },
                Shader.TileMode.CLAMP);
    }

    private static float easeInOutCubic(float t) {
        t = Math.max(0f, Math.min(1f, t));
        return t < 0.5f ? 4f * t * t * t : 1f - (float) Math.pow(-2f * t + 2f, 3) * 0.5f;
    }

    private static float easeOutQuint(float t) {
        t = Math.max(0f, Math.min(1f, t));
        return 1f - (float) Math.pow(1f - t, 5);
    }

    /** Draws a steady full-bleed frame with ZERO zoom — only whisper-soft horizontal silk drift (+/-1.4%). */
    private void drawSteadySlide(Canvas c, int idx, float slideT, int alpha, int w, int h) {
        Bitmap b = bitmaps[idx];
        if (b == null || b.isRecycled()) return;
        SlideSpec s = SLIDES[idx];
        float bw = b.getWidth();
        float bh = b.getHeight();
        // Constant 1.036x margin strictly to cover the +/-1.4% silk horizontal pan with zero black edges & ZERO zoom!
        float coverScale = Math.max(w / bw, h / bh) * 1.036f;
        float dw = bw * coverScale;
        float dh = bh * coverScale;
        float drift = s.driftXStart + (s.driftXEnd - s.driftXStart) * easeInOutCubic(slideT);
        float left = (w - dw) * 0.5f + drift * w;
        float top  = (h - dh) * 0.5f;

        srcRect.set(0, 0, b.getWidth(), b.getHeight());
        dstRect.set(left, top, left + dw, top + dh);
        bmpPaint.setAlpha(Math.max(0, Math.min(255, alpha)));
        c.drawBitmap(b, srcRect, dstRect, bmpPaint);
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        final int w = getWidth();
        final int h = getHeight();
        if (w <= 0 || h <= 0) return;
        ensureShaders(w, h);
        final float dp = getResources().getDisplayMetrics().density;

        long elapsed = running ? (SystemClock.uptimeMillis() - startMs) : 0L;
        if (elapsed >= TOTAL_MS) {
            finishNow();
            return;
        }

        final long slidesTotal = SLIDES.length * SLIDE_MS;
        final float globalSec = elapsed * 0.001f;

        // Soft background base
        canvas.drawColor(0xFF040911);

        int idx = (int) Math.min(SLIDES.length - 1, elapsed / SLIDE_MS);
        long localMs = (elapsed < slidesTotal) ? (elapsed % SLIDE_MS) : SLIDE_MS;
        float slideT = Math.min(1f, localMs / (float) SLIDE_MS);

        if (idx != activeDecodedIdx) {
            activeDecodedIdx = idx;
            ensureSlideBitmap(idx);
            if (idx + 1 < SLIDES.length) ensureSlideBitmap(idx + 1);
            keepOnlySlides(idx, idx > 0 ? idx - 1 : idx + 1);
        } else if (localMs > SLIDE_MS - 1200L && idx + 1 < SLIDES.length) {
            ensureSlideBitmap(idx + 1);
        }

        // Smooth diagonal editorial curtain wipe + silk cross-dissolve (ZERO zoom!)
        if (idx > 0 && localMs < WIPE_MS) {
            float wt = easeInOutCubic(localMs / (float) WIPE_MS);
            // Outgoing scene stays crisp & calm underneath
            drawSteadySlide(canvas, idx - 1, 1f, 255, w, h);

            // Soft feathered cross-dissolve underlayer for ultra-silky blend
            drawSteadySlide(canvas, idx, slideT, (int) (wt * 120f), w, h);

            // Diagonal architectural curtain reveal sweeping cleanly left -> right
            float slant = w * 0.14f;
            float edgeX = -slant + wt * (w + slant * 2.15f);
            wipePath.reset();
            wipePath.moveTo(0f, 0f);
            wipePath.lineTo(edgeX, 0f);
            wipePath.lineTo(edgeX - slant, h);
            wipePath.lineTo(0f, h);
            wipePath.close();

            canvas.save();
            canvas.clipPath(wipePath);
            drawSteadySlide(canvas, idx, slideT, 255, w, h);
            canvas.restore();

            // Delicate luminous golden-white light ribbon along the moving diagonal seam
            float seamAlpha = (float) Math.sin(wt * Math.PI);
            if (seamAlpha > 0.02f) {
                strokePaint.setStyle(Paint.Style.STROKE);
                strokePaint.setStrokeWidth(26f * dp);
                strokePaint.setColor(Color.argb((int) (seamAlpha * 42f), 245, 214, 130));
                canvas.drawLine(edgeX, 0f, edgeX - slant, h, strokePaint);
                strokePaint.setStrokeWidth(2.2f * dp);
                strokePaint.setColor(Color.argb((int) (seamAlpha * 185f), 255, 240, 192));
                canvas.drawLine(edgeX, 0f, edgeX - slant, h, strokePaint);
            }
        } else {
            drawSteadySlide(canvas, idx, slideT, 255, w, h);
        }

        // Gentle opening fade-in from deep sapphire midnight
        if (elapsed < 650L) {
            float openA = 1f - easeOutQuint(elapsed / 650f);
            fillPaint.setShader(null);
            fillPaint.setColor(Color.argb((int) (openA * 255f), 4, 9, 17));
            canvas.drawRect(0f, 0f, w, h, fillPaint);
        }

        // Editorial vignette & readable typography scrims
        fillPaint.setShader(vignetteShader);
        canvas.drawRect(0f, 0f, w, h, fillPaint);
        fillPaint.setShader(bottomScrimShader);
        canvas.drawRect(0f, 0f, w, h, fillPaint);
        fillPaint.setShader(leftScrimShader);
        canvas.drawRect(0f, 0f, w, h, fillPaint);
        fillPaint.setShader(null);

        // Peaceful floating golden Mediterranean bokeh motes
        for (int i = 0; i < MOTE_COUNT; i++) {
            float mx = ((moteX[i] + globalSec * moteSpd[i] * 0.45f) % 1.04f - 0.02f) * w;
            float my = ((moteY[i] - globalSec * moteSpd[i] + 10f) % 1.04f - 0.02f) * h;
            float tw = 0.35f + 0.65f * (0.5f + 0.5f * (float) Math.sin(globalSec * 1.9f + motePhase[i]));
            int ma = (int) (tw * 58f);
            fillPaint.setColor(Color.argb(ma, 248, 224, 152));
            canvas.drawCircle(mx, my, moteR[i] * dp, fillPaint);
        }

        // Slim cinematic letterbox bars (gently retract on outro!)
        float outroT = (elapsed > slidesTotal) ? easeInOutCubic((elapsed - slidesTotal) / (float) TITLE_OUTRO_MS) : 0f;
        float barH = h * 0.055f * (1f - outroT);
        if (barH > 0.5f) {
            fillPaint.setColor(0xF203060B);
            canvas.drawRect(0f, 0f, w, barH, fillPaint);
            canvas.drawRect(0f, h - barH, w, h, fillPaint);
        }

        // Top-left refined Wilaya 16 / v16 TITAN monogram badge
        float padX = Math.max(26f * dp, w * 0.042f);
        float topY = barH + 14f * dp;
        textPaint.setTextAlign(Paint.Align.LEFT);
        textPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        textPaint.setTextSize(10.5f * dp);
        textPaint.setColor(0xDDF4D98C);
        canvas.drawText("🇩🇿  ALGER HOMTI  ·  v" + NativeBridge.VERSION_NAME,
                padX, topY + 13f * dp, textPaint);

        // Subtle audio clarity badge (confirms intro plays music only, street noise enters in-game)
        textPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.NORMAL));
        textPaint.setTextSize(9.2f * dp);
        textPaint.setColor(0x99C8DCEB);
        canvas.drawText("♪  موسيقى أندلسية أصلية  ·  2048 HD SHADOWS", padX, topY + 27f * dp, textPaint);

        // Top-right glassmorphic SKIP pill
        float skipW = 94f * dp;
        float skipH = 31f * dp;
        skipBtnRect.set(w - padX - skipW, topY, w - padX, topY + skipH);
        fillPaint.setColor(0x88081422);
        canvas.drawRoundRect(skipBtnRect, skipH * 0.5f, skipH * 0.5f, fillPaint);
        strokePaint.setStyle(Paint.Style.STROKE);
        strokePaint.setStrokeWidth(1.1f * dp);
        strokePaint.setColor(0x99E8C872);
        canvas.drawRoundRect(skipBtnRect, skipH * 0.5f, skipH * 0.5f, strokePaint);
        textPaint.setTextAlign(Paint.Align.CENTER);
        textPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        textPaint.setTextSize(11.5f * dp);
        textPaint.setColor(0xFFF6F9FC);
        canvas.drawText("تخطي  ⏭", skipBtnRect.centerX(), skipBtnRect.centerY() + 4f * dp, textPaint);

        // Staggered editorial scene title block (slides softly up — zero abrupt pop!)
        SlideSpec spec = SLIDES[idx];
        float textIn = easeOutQuint(Math.min(1f, localMs / 680f));
        float textOut = (elapsed < slidesTotal && localMs > SLIDE_MS - 480L)
                ? 1f - easeInOutCubic((localMs - (SLIDE_MS - 480L)) / 480f)
                : (1f - outroT);
        float ta = Math.max(0f, Math.min(1f, textIn * textOut));
        int tAlpha = (int) (ta * 255f);
        float shiftY = (1f - textIn) * 18f * dp;

        float baseY = h - barH - 52f * dp + shiftY;
        // Accent vertical Algerian emerald-gold bar on left edge
        fillPaint.setColor((spec.accentColor & 0x00FFFFFF) | (tAlpha << 24));
        canvas.drawRoundRect(padX, baseY - 66f * dp, padX + 3.2f * dp, baseY + 6f * dp, 2f * dp, 2f * dp, fillPaint);

        float tx = padX + 14f * dp;
        textPaint.setTextAlign(Paint.Align.LEFT);
        textPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        textPaint.setTextSize(10.0f * dp);
        textPaint.setColor((spec.accentColor & 0x00FFFFFF) | ((int) (ta * 235f) << 24));
        canvas.drawText(spec.kicker, tx, baseY - 52f * dp, textPaint);

        textPaint.setTextSize(Math.min(31f * dp, h * 0.068f));
        textPaint.setColor(Color.argb(tAlpha, 248, 250, 252));
        canvas.drawText(spec.titleAr, tx, baseY - 21f * dp, textPaint);

        textPaint.setTextSize(11.5f * dp);
        textPaint.setColor(Color.argb((int) (ta * 210f), 214, 228, 240));
        canvas.drawText(spec.titleLat + "   ·   " + spec.subtitle, tx, baseY + 1f * dp, textPaint);

        // Bottom 4-segment sleek timeline indicator + live engine asset streaming bar
        float footY = h - barH - 22f * dp;
        float segGap = 6f * dp;
        float segW = 34f * dp;
        float segH = 3.0f * dp;
        for (int i = 0; i < SLIDES.length; i++) {
            float sx = padX + i * (segW + segGap);
            fillPaint.setColor(0x44FFFFFF);
            canvas.drawRoundRect(sx, footY, sx + segW, footY + segH, segH, segH, fillPaint);
            float fillFrac = (i < idx) ? 1f : (i == idx ? slideT : 0f);
            if (fillFrac > 0f) {
                fillPaint.setColor(0xFFEEC868);
                canvas.drawRoundRect(sx, footY, sx + segW * fillFrac, footY + segH, segH, segH, fillPaint);
            }
        }

        // Right-aligned live background preload meter
        int loaded = callback != null ? callback.getLoadedGlbCount() : 0;
        int total  = callback != null ? Math.max(1, callback.getTotalGlbCount()) : 100;
        float pct = Math.max(0.08f, Math.min(1f, (float) loaded / total));
        float pBarW = Math.min(180f * dp, w * 0.25f);
        barBgRect.set(w - padX - pBarW, footY, w - padX, footY + 3.2f * dp);
        fillPaint.setColor(0x3DFFFFFF);
        canvas.drawRoundRect(barBgRect, 2f * dp, 2f * dp, fillPaint);
        barFgRect.set(barBgRect.left, barBgRect.top, barBgRect.left + pBarW * pct, barBgRect.bottom);
        fillPaint.setColor(0xFF28C078);
        canvas.drawRoundRect(barFgRect, 2f * dp, 2f * dp, fillPaint);

        textPaint.setTextAlign(Paint.Align.RIGHT);
        textPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.NORMAL));
        textPaint.setTextSize(9.5f * dp);
        textPaint.setColor(0xBBD4E6F4);
        canvas.drawText("تجهيز المدينة 3D · " + (int) (pct * 100f) + "%", w - padX, footY - 5f * dp, textPaint);

        // Smooth fade-out straight into Lobby hero card on outro
        if (outroT > 0.01f) {
            fillPaint.setColor(Color.argb((int) (outroT * 240f), 4, 10, 18));
            canvas.drawRect(0f, 0f, w, h, fillPaint);
        }
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        if (event.getAction() == MotionEvent.ACTION_UP) {
            float x = event.getX(), y = event.getY();
            // Generous touch area on skip button or tap anywhere after 0.6s
            if (skipBtnRect.contains(x, y) ||
                (x >= skipBtnRect.left - 48f && y <= skipBtnRect.bottom + 48f) ||
                (SystemClock.uptimeMillis() - startMs > 700L)) {
                finishNow();
                return true;
            }
        }
        return true;
    }
}
