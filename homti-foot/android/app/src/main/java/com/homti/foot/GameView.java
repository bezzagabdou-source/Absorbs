package com.homti.foot;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.util.AttributeSet;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;

/**
 * Owns the engine instance and the present loop.
 *
 * <p>The CPU raster backend hands us an RGBA framebuffer which we blit through
 * a {@link Bitmap}. When the Vulkan/Metal RHI lands (Phase 4) only
 * {@link #present()} changes — the thread, the touch plumbing and the engine
 * lifecycle stay exactly as they are.
 */
public final class GameView extends SurfaceView
        implements SurfaceHolder.Callback, Runnable {

    private static final long FRAME_NS = 16_666_667L;  // 60 Hz
    private static final double MAX_FRAME_DT = 0.25;   // matches FixedStep clamp

    private final Object lock = new Object();
    private Thread loop;
    private volatile boolean running;

    private EngineBridge engine;
    private Bitmap bitmap;
    private int[] pixels;
    private final Matrix blitMatrix = new Matrix();
    private final Paint blitPaint = new Paint(Paint.FILTER_BITMAP_FLAG);

    public GameView(Context context) {
        this(context, null);
    }

    public GameView(Context context, AttributeSet attrs) {
        super(context, attrs);
        getHolder().addCallback(this);
        setFocusable(true);
    }

    // ------------------------------------------------------------------
    // surface lifecycle
    // ------------------------------------------------------------------
    @Override
    public void surfaceCreated(SurfaceHolder holder) {
        startLoop();
    }

    @Override
    public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        if (width <= 0 || height <= 0) {
            return;
        }
        synchronized (lock) {
            ensureEngine(width, height);
        }
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder holder) {
        stopLoop();
        synchronized (lock) {
            releaseEngine();
        }
    }

    private void ensureEngine(int width, int height) {
        if (engine == null) {
            engine = new EngineBridge(width, height, EngineBridge.TIER_LOW);
            bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
            pixels = new int[width * height];
        } else if (engine.width() != width || engine.height() != height) {
            engine.resize(width, height);
            if (bitmap != null && (bitmap.getWidth() != width || bitmap.getHeight() != height)) {
                bitmap.recycle();
                bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
                pixels = new int[width * height];
            }
        }
    }

    private void releaseEngine() {
        if (engine != null) {
            engine.destroy();
            engine = null;
        }
        if (bitmap != null) {
            bitmap.recycle();
            bitmap = null;
        }
        pixels = null;
    }

    // ------------------------------------------------------------------
    // render loop
    // ------------------------------------------------------------------
    private void startLoop() {
        if (running) {
            return;
        }
        running = true;
        loop = new Thread(this, "homti-loop");
        loop.start();
    }

    private void stopLoop() {
        running = false;
        final Thread t = loop;
        loop = null;
        if (t != null) {
            try {
                t.join(1000);
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }
    }

    @Override
    public void run() {
        long last = System.nanoTime();
        while (running) {
            final long frameStart = System.nanoTime();
            double dt = (frameStart - last) / 1_000_000_000.0;
            last = frameStart;
            if (dt > MAX_FRAME_DT) {
                dt = MAX_FRAME_DT;   // never spiral after a stall
            }
            if (dt < 0.0) {
                dt = 0.0;
            }

            synchronized (lock) {
                if (engine != null && engine.isValid()) {
                    engine.step(dt);
                    present();
                }
            }

            final long spent = System.nanoTime() - frameStart;
            final long sleepNs = FRAME_NS - spent;
            if (sleepNs > 0) {
                try {
                    Thread.sleep(sleepNs / 1_000_000L, (int) (sleepNs % 1_000_000L));
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    return;
                }
            }
        }
    }

    /** Letterboxed blit of the engine framebuffer onto the surface. */
    private void present() {
        if (engine == null || bitmap == null || pixels == null) {
            return;
        }
        final int bytes = engine.readPixels(pixels);
        if (bytes <= 0) {
            return;
        }
        bitmap.setPixels(pixels, 0, engine.width(), 0, 0, engine.width(), engine.height());

        final SurfaceHolder holder = getHolder();
        Canvas canvas = holder.lockCanvas();
        if (canvas == null) {
            return;
        }
        try {
            canvas.drawColor(Color.BLACK);
            final int cw = canvas.getWidth();
            final int ch = canvas.getHeight();
            final int bw = engine.width();
            final int bh = engine.height();

            // integer-friendly fit: scale to cover, then centre
            final float scale = Math.max(cw / (float) bw, ch / (float) bh);
            final float dx = (cw - bw * scale) * 0.5f;
            final float dy = (ch - bh * scale) * 0.5f;
            blitMatrix.reset();
            blitMatrix.setScale(scale, scale);
            blitMatrix.postTranslate(dx, dy);
            canvas.drawBitmap(bitmap, blitMatrix, blitPaint);
        } finally {
            holder.unlockCanvasAndPost(canvas);
        }
    }

    // ------------------------------------------------------------------
    // touch: one finger id per pointer, exactly like the desktop feed
    // ------------------------------------------------------------------
    @Override
    public boolean onTouchEvent(MotionEvent event) {
        synchronized (lock) {
            if (engine == null) {
                return super.onTouchEvent(event);
            }
            final int action = event.getActionMasked();
            switch (action) {
                case MotionEvent.ACTION_DOWN:
                case MotionEvent.ACTION_POINTER_DOWN: {
                    final int i = event.getActionIndex();
                    engine.touchDown(event.getPointerId(i), event.getX(i), event.getY(i));
                    break;
                }
                case MotionEvent.ACTION_MOVE: {
                    for (int i = 0; i < event.getPointerCount(); i++) {
                        engine.touchMove(event.getPointerId(i), event.getX(i), event.getY(i));
                    }
                    break;
                }
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_POINTER_UP:
                case MotionEvent.ACTION_CANCEL: {
                    final int i = event.getActionIndex();
                    engine.touchUp(event.getPointerId(i), event.getX(i), event.getY(i));
                    break;
                }
                default:
                    break;
            }
        }
        return true;
    }

    /**
     * Maps Android key codes onto the engine's action keys. Returns false for
     * keys the engine does not care about so the activity can fall back to its
     * own handling (e.g. BACK).
     */
    public boolean handleKey(int keyCode, boolean down) {
        final int mapped = KeyMap.toEngineKey(keyCode);
        if (mapped == KeyMap.UNMAPPED) {
            return false;
        }
        synchronized (lock) {
            if (engine != null) {
                if (down) {
                    engine.keyDown(mapped);
                } else {
                    engine.keyUp(mapped);
                }
            }
        }
        return true;
    }

    /** Quality tier selector, called from the activity's options menu. */
    public void setTier(int tier) {
        synchronized (lock) {
            if (engine != null) {
                engine.setTier(tier);
            }
        }
    }

    /** Debug overlay toggle (FPS / ms / draws / tris / memory). */
    public void setOverlay(boolean enabled) {
        synchronized (lock) {
            if (engine != null) {
                engine.setOverlay(enabled);
            }
        }
    }

    /** Live stats for the HUD, or null when the engine is not up yet. */
    public double[] stats() {
        synchronized (lock) {
            return engine != null ? engine.stats() : null;
        }
    }
}
