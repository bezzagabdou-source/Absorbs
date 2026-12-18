package com.camerastrike.game.ui;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.os.SystemClock;
import android.util.AttributeSet;
import android.view.View;

import androidx.annotation.Nullable;
import androidx.core.content.ContextCompat;

import com.camerastrike.game.R;

import java.util.Locale;

/**
 * In-match HUD overlay (M2): dynamic crosshair driven by the engine's
 * spread cone, screen-space laser beam + muzzle flash, hit markers with
 * headshot gold, kill/streak announcements, ammo/score blocks, sniper
 * scope vignette — plus the M1 stats readouts.
 *
 * <p>State arrives every frame via {@link #setFrame(int[], float[])} (a copy
 * taken on the game thread) and the throttled {@link #updateStats}. All
 * drawing happens on the UI thread with two paint passes (wide translucent
 * glow under a crisp core) — cheap enough for 60 FPS beside the camera
 * feed and the 3D layer.</p>
 */
public final class HudView extends View {

    /** Breathing cadence of the idle crosshair, in Hz. */
    private static final float BREATH_HZ = 0.35f;

    // HUD flag bits — keep in sync with core/engine.cpp (kFlag*).
    private static final int FLAG_ADS = 1 << 1;
    private static final int FLAG_RELOADING = 1 << 2;
    private static final int FLAG_SCOPE = 1 << 3;

    private final Paint glowPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint corePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint dotPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint textDimPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint beamPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint flashPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint hitPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint announcePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint ammoPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint ammoDimPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint scopePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint healthPaint = new Paint(Paint.ANTI_ALIAS_FLAG);

    private volatile float fps = 0f;
    private volatile float luma = 0.5f;
    private volatile String engineState = "";
    private volatile String weaponName = "";

    // Latest engine frame (copied — never aliased to the game thread's).
    private final Object frameLock = new Object();
    private final int[] hud = new int[12];
    private final float[] fx = new float[12];
    private boolean hasFrame = false;

    public HudView(Context context, @Nullable AttributeSet attrs) {
        super(context, attrs);

        int cyan = ContextCompat.getColor(context, R.color.neon_cyan);
        int magenta = ContextCompat.getColor(context, R.color.neon_magenta);
        int gold = ContextCompat.getColor(context, R.color.neon_gold);
        int textPrimary = ContextCompat.getColor(context, R.color.text_primary);
        int textSecondary = ContextCompat.getColor(context, R.color.text_secondary);

        glowPaint.setColor(cyan);
        glowPaint.setAlpha(70);
        glowPaint.setStyle(Paint.Style.STROKE);
        glowPaint.setStrokeCap(Paint.Cap.ROUND);
        glowPaint.setStrokeWidth(dp(6));

        corePaint.setColor(cyan);
        corePaint.setStyle(Paint.Style.STROKE);
        corePaint.setStrokeCap(Paint.Cap.ROUND);
        corePaint.setStrokeWidth(dp(2));

        dotPaint.setColor(magenta);
        dotPaint.setStyle(Paint.Style.FILL);

        textPaint.setColor(textPrimary);
        textPaint.setTypeface(android.graphics.Typeface.MONOSPACE);
        textPaint.setTextSize(sp(12));
        textPaint.setShadowLayer(dp(6), 0, 0, cyan);

        textDimPaint.setColor(textSecondary);
        textDimPaint.setTypeface(android.graphics.Typeface.MONOSPACE);
        textDimPaint.setTextSize(sp(10));

        beamPaint.setColor(cyan);
        beamPaint.setStyle(Paint.Style.STROKE);
        beamPaint.setStrokeCap(Paint.Cap.ROUND);
        beamPaint.setStrokeWidth(dp(3));
        beamPaint.setShadowLayer(dp(8), 0, 0, cyan);

        flashPaint.setColor(magenta);
        flashPaint.setStyle(Paint.Style.FILL);

        hitPaint.setColor(textPrimary);
        hitPaint.setStyle(Paint.Style.STROKE);
        hitPaint.setStrokeCap(Paint.Cap.ROUND);
        hitPaint.setStrokeWidth(dp(2.5f));

        announcePaint.setColor(magenta);
        announcePaint.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
        announcePaint.setTextSize(sp(17));
        announcePaint.setTextAlign(Paint.Align.CENTER);
        announcePaint.setShadowLayer(dp(8), 0, 0, magenta);

        ammoPaint.setColor(textPrimary);
        ammoPaint.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
        ammoPaint.setTextSize(sp(30));
        ammoPaint.setTextAlign(Paint.Align.END);

        ammoDimPaint.setColor(textSecondary);
        ammoDimPaint.setTextSize(sp(14));
        ammoDimPaint.setTextAlign(Paint.Align.END);

        scopePaint.setColor(Color.BLACK);
        scopePaint.setStyle(Paint.Style.FILL);

        healthPaint.setColor(ContextCompat.getColor(context, R.color.health_green));
        healthPaint.setStyle(Paint.Style.FILL);

        // HUD must not consume touches meant for the fire button.
        setClickable(false);
        setFocusable(false);
    }

    /** UI-thread only; called from {@code Activity#runOnUiThread} posts. */
    public void updateStats(float newFps, String state) {
        this.fps = newFps;
        this.engineState = (state == null) ? "" : state;
        invalidate();
    }

    /** UI-thread only. Ambient light in [0, 1] from the camera analyzer. */
    public void setLuma(float newLuma) {
        this.luma = newLuma;
        invalidate();
    }

    /** UI-thread only. Localized name of the equipped weapon. */
    public void setWeaponName(String name) {
        this.weaponName = (name == null) ? "" : name;
        invalidate();
    }

    /**
     * UI-thread only. Accepts the per-frame snapshots composed by the game
     * thread ({@code hud[12]} + {@code fx[12]}, see NativeBridge docs).
     */
    public void setFrame(int[] newHud, float[] newFx) {
        if (newHud == null || newHud.length < 12 || newFx == null || newFx.length < 12) {
            return;
        }
        synchronized (frameLock) {
            System.arraycopy(newHud, 0, hud, 0, 12);
            System.arraycopy(newFx, 0, fx, 0, 12);
            hasFrame = true;
        }
        invalidate();
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        final float cx = getWidth() / 2f;
        final float cy = getHeight() / 2f;

        int[] localHud = new int[12];
        float[] localFx = new float[12];
        boolean frame;
        synchronized (frameLock) {
            System.arraycopy(hud, 0, localHud, 0, 12);
            System.arraycopy(fx, 0, localFx, 0, 12);
            frame = hasFrame;
        }

        final int flags = frame ? localHud[9] : 0;
        final float ads = frame ? localFx[8] : 0f;
        final boolean scope = (flags & FLAG_SCOPE) != 0;

        // --- laser beam (screen space, drawn under the crosshair) ----------
        if (frame && localFx[4] > 0.01f) {
            int alpha = clamp255(localFx[4] * 255f);
            beamPaint.setAlpha(alpha);
            canvas.drawLine(localFx[0], localFx[1], localFx[2], localFx[3], beamPaint);
        }

        // --- muzzle flash at the beam origin ------------------------------
        if (frame && localFx[5] > 0.01f) {
            float a = localFx[5];
            int alpha = clamp255(a * 160f);
            flashPaint.setAlpha(alpha);
            canvas.drawCircle(localFx[0], localFx[1], dp(10 + 14 * a), flashPaint);
            flashPaint.setAlpha(clamp255(a * 90f));
            canvas.drawCircle(localFx[0], localFx[1], dp(26 * a), flashPaint);
        }

        // --- crosshair -----------------------------------------------------
        if (!scope) {
            drawCrosshair(canvas, cx, cy, ads, frame ? localFx[9] : 0f);
        } else {
            drawScopeVignette(canvas, cx, cy);
            canvas.drawCircle(cx, cy, dp(1.8f), dotPaint);
        }

        // --- hit marker ----------------------------------------------------
        if (frame && localFx[6] > 0.01f) {
            hitPaint.setAlpha(clamp255(localFx[6] * 255f));
            hitPaint.setColor(localFx[7] > 0.5f
                    ? ContextCompat.getColor(getContext(), R.color.neon_gold)
                    : ContextCompat.getColor(getContext(), R.color.text_primary));
            float inner = dp(7);
            float outer = dp(13);
            for (int sx = -1; sx <= 1; sx += 2) {
                for (int sy = -1; sy <= 1; sy += 2) {
                    canvas.drawLine(cx + sx * inner, cy + sy * inner,
                            cx + sx * outer, cy + sy * outer, hitPaint);
                }
            }
        }

        // --- announcements (center-top) ------------------------------------
        if (frame && localFx[10] > 0.01f) {           // kill confirm
            announcePaint.setAlpha(clamp255(localFx[10] * 255f));
            announcePaint.setColor(ContextCompat.getColor(getContext(),
                    R.color.neon_magenta));
            canvas.drawText(getContext().getString(R.string.hud_kill_announce),
                    cx, cy - dp(90), announcePaint);
        }
        if (frame && localFx[11] > 0.01f) {           // streak
            announcePaint.setAlpha(clamp255(localFx[11] * 255f));
            announcePaint.setColor(ContextCompat.getColor(getContext(),
                    R.color.neon_gold));
            canvas.drawText(getContext().getString(R.string.hud_streak,
                    localHud[6]), cx, cy - dp(122), announcePaint);
        }

        // --- top-start stats block (M1) ------------------------------------
        boolean rtl = getLayoutDirection() == LAYOUT_DIRECTION_RTL;
        float startX = rtl ? getWidth() - dp(12) : dp(12);
        Paint.Align startAlign = rtl ? Paint.Align.RIGHT : Paint.Align.LEFT;
        textPaint.setTextAlign(startAlign);
        textDimPaint.setTextAlign(startAlign);

        float y = dp(24);
        canvas.drawText(String.format(Locale.US,
                        getContext().getString(R.string.hud_fps),
                        String.format(Locale.US, "%.1f", fps)),
                startX, y, textPaint);
        y += dp(16);
        canvas.drawText(String.format(Locale.US,
                        getContext().getString(R.string.hud_luma),
                        Math.round(luma * 100)),
                startX, y, textDimPaint);
        y += dp(14);
        if (!engineState.isEmpty()) {
            canvas.drawText(engineState, startX, y, textDimPaint);
        }

        // --- top-end score / kills / streak --------------------------------
        float endX = rtl ? dp(12) : getWidth() - dp(12);
        Paint.Align endAlign = rtl ? Paint.Align.LEFT : Paint.Align.RIGHT;
        textPaint.setTextAlign(endAlign);
        textDimPaint.setTextAlign(endAlign);
        y = dp(24);
        if (frame) {
            canvas.drawText(getContext().getString(R.string.hud_score, localHud[3]),
                    endX, y, textPaint);
            y += dp(16);
            canvas.drawText(getContext().getString(R.string.hud_kills, localHud[7]),
                    endX, y, textDimPaint);
            if (localHud[6] > 1) {
                y += dp(14);
                canvas.drawText(getContext().getString(R.string.hud_streak, localHud[6]),
                        endX, y, textDimPaint);
            }
        }

        // --- bottom-start: weapon name + reload hint -----------------------
        textDimPaint.setTextAlign(startAlign);
        if (!weaponName.isEmpty()) {
            canvas.drawText(weaponName, startX, getHeight() - dp(24), textDimPaint);
        }
        if (frame && (flags & FLAG_RELOADING) != 0) {
            float pulse = 0.6f + 0.4f * (float) Math.sin(
                    (SystemClock.uptimeMillis() / 1000.0) * Math.PI * 2 * 1.5);
            textPaint.setTextAlign(startAlign);
            int oldAlpha = textPaint.getAlpha();
            textPaint.setAlpha(clamp255(pulse * 255f));
            canvas.drawText(getContext().getString(R.string.hud_reload),
                    startX, getHeight() - dp(48), textPaint);
            textPaint.setAlpha(oldAlpha);
        }

        // --- bottom-end: ammo block ----------------------------------------
        if (frame) {
            // Ammo hugs the end edge (opposite the weapon name).
            float ammoX = rtl ? dp(16) : getWidth() - dp(16);
            Paint.Align ammoAlign = rtl ? Paint.Align.LEFT : Paint.Align.RIGHT;
            ammoPaint.setTextAlign(ammoAlign);
            ammoDimPaint.setTextAlign(ammoAlign);
            float baseY = getHeight() - dp(30);
            int ammo = localHud[0];
            int mag = localHud[1];
            if (mag < 0) {
                // Melee: no ammo counter — show a small dash instead.
                ammoPaint.setTextSize(sp(24));
                canvas.drawText("—", ammoX, baseY, ammoPaint);
                ammoPaint.setTextSize(sp(30));
            } else {
                ammoPaint.setColor(ammo == 0
                        ? ContextCompat.getColor(getContext(), R.color.damage_red)
                        : ContextCompat.getColor(getContext(), R.color.text_primary));
                canvas.drawText(String.format(Locale.US, "%d", ammo),
                        ammoX, baseY, ammoPaint);
                ammoDimPaint.setTextAlign(rtl ? Paint.Align.RIGHT : Paint.Align.LEFT);
                float ammoWidth = ammoPaint.measureText(String.format(Locale.US, "%d", ammo));
                float slashX = rtl ? ammoX - ammoWidth - dp(6) : ammoX + ammoWidth + dp(6);
                canvas.drawText(String.format(Locale.US, "/ %d", mag),
                        slashX, baseY, ammoDimPaint);
            }
            if (localHud[2] > 0 && mag >= 0) {
                ammoDimPaint.setTextAlign(ammoAlign);
                canvas.drawText(getContext().getString(R.string.hud_ammo_reserve,
                        localHud[2]), ammoX, baseY + dp(18), ammoDimPaint);
            }
        }

        // --- health bar (bottom center, for future damage — reads M2 value)
        if (frame) {
            float barW = Math.min(dp(220), getWidth() * 0.5f);
            float barX = (getWidth() - barW) / 2f;
            float barY = getHeight() - dp(16);
            int hp = Math.max(0, Math.min(100, localHud[8]));
            scopePaint.setAlpha(140);
            canvas.drawRect(barX, barY, barX + barW, barY + dp(4), scopePaint);
            healthPaint.setAlpha(230);
            canvas.drawRect(barX, barY, barX + barW * hp / 100f,
                    barY + dp(4), healthPaint);
        }
    }

    private void drawCrosshair(Canvas canvas, float cx, float cy,
                               float ads, float spreadPx) {
        double phase = (SystemClock.uptimeMillis() / 1000.0) * Math.PI * 2 * BREATH_HZ;
        float breathe = 1f + 0.05f * (float) Math.sin(phase);

        // Engine-driven cone in pixels; ADS tightens the idle gap as well.
        float gap = spreadPx > 1f ? spreadPx : dp(10) * breathe;
        gap = gap * (1f - 0.45f * ads);
        if (gap < dp(4)) {
            gap = dp(4);
        }
        float arm = dp(9) * (1f - 0.35f * ads);

        int alpha = clamp255((1f - 0.6f * ads) * 255f);
        glowPaint.setAlpha(clamp255(alpha * 0.28f));
        corePaint.setAlpha(alpha);
        dotPaint.setAlpha(clamp255((1f - 0.4f * ads) * 255f));

        drawArm(canvas, cx, cy, gap, arm, glowPaint, 0, -1);
        drawArm(canvas, cx, cy, gap, arm, glowPaint, 0, 1);
        drawArm(canvas, cx, cy, gap, arm, glowPaint, -1, 0);
        drawArm(canvas, cx, cy, gap, arm, glowPaint, 1, 0);
        drawArm(canvas, cx, cy, gap, arm, corePaint, 0, -1);
        drawArm(canvas, cx, cy, gap, arm, corePaint, 0, 1);
        drawArm(canvas, cx, cy, gap, arm, corePaint, -1, 0);
        drawArm(canvas, cx, cy, gap, arm, corePaint, 1, 0);
        canvas.drawCircle(cx, cy, dp(1.6f), dotPaint);
    }

    private void drawScopeVignette(Canvas canvas, float cx, float cy) {
        float radius = Math.min(getWidth(), getHeight()) * 0.42f;
        Path outer = new Path();
        outer.addRect(0, 0, getWidth(), getHeight(), Path.Direction.CW);
        Path inner = new Path();
        inner.addCircle(cx, cy, radius, Path.Direction.CW);
        outer.op(inner, Path.Op.DIFFERENCE);
        scopePaint.setAlpha(225);
        canvas.drawPath(outer, scopePaint);

        // Thin cyan ring marks the scope edge.
        Paint ring = new Paint(Paint.ANTI_ALIAS_FLAG);
        ring.setStyle(Paint.Style.STROKE);
        ring.setStrokeWidth(dp(1.5f));
        ring.setColor(ContextCompat.getColor(getContext(), R.color.neon_cyan));
        ring.setAlpha(160);
        canvas.drawCircle(cx, cy, radius, ring);
    }

    private void drawArm(Canvas canvas, float cx, float cy, float gap, float arm,
                         Paint paint, int dirX, int dirY) {
        float startX = cx + dirX * gap;
        float startY = cy + dirY * gap;
        float endX = cx + dirX * (gap + arm);
        float endY = cy + dirY * (gap + arm);
        canvas.drawLine(startX, startY, endX, endY, paint);
    }

    private static int clamp255(float value) {
        if (value <= 0f) {
            return 0;
        }
        if (value >= 255f) {
            return 255;
        }
        return Math.round(value);
    }

    private float dp(float value) {
        return value * getResources().getDisplayMetrics().density;
    }

    private float sp(float value) {
        return value * getResources().getDisplayMetrics().scaledDensity;
    }
}
