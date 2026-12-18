package com.camerastrike.game.game;

import android.os.Process;
import android.view.Surface;

import com.camerastrike.game.jni.NativeBridge;

import java.util.concurrent.ConcurrentLinkedQueue;

/**
 * The single owner of the native engine: a dedicated thread that pumps
 * {@link NativeBridge#nativeTick} at display rate while the C++ core runs
 * the simulation and draws the Filament frame.
 *
 * <p>Threading contract: create / tick / destroy / asset ingestion happen on
 * this thread. The UI and sensor threads only set volatile fields or call
 * through to thread-safe natives (surface, input, aim) — no locks on the
 * hot path. Surfaces that arrive before the native handle exists are held
 * in {@link #pendingSurface} and replayed right after create.</p>
 */
public final class GameLoop extends Thread {

    /** Stats pushed back to the UI at a throttled rate (4 Hz). */
    public interface Listener {
        void onStats(float fps, String engineState);

        /** Per-frame HUD/FX snapshots (arrays are copies — safe to post). */
        void onFrame(int[] hud, float[] fx);
    }

    /** One queued GLB awaiting the native handle. */
    private static final class PendingGlb {
        final boolean target;
        final int index;
        final byte[] bytes;

        PendingGlb(boolean target, int index, byte[] bytes) {
            this.target = target;
            this.index = index;
            this.bytes = bytes;
        }
    }

    /** Target frame budget for the pacing sleep: 60 Hz. */
    private static final long FRAME_NANOS = 16_666_667L;
    private static final float MAX_FRAME_SECONDS = 0.25f;
    private static final float STATS_INTERVAL_SECONDS = 0.25f;

    private final Listener listener;
    private final ConcurrentLinkedQueue<PendingGlb> pendingGlbs = new ConcurrentLinkedQueue<>();

    private volatile boolean running = true;
    private volatile int width;
    private volatile int height;
    private volatile boolean resizePending = false;

    private volatile long handle = 0;

    // Surface handoff for the window between thread start and nativeCreate.
    private final Object surfaceLock = new Object();
    private Surface pendingSurface;
    private int pendingSurfaceW;
    private int pendingSurfaceH;
    private boolean pendingSurfaceChanged;
    private boolean pendingSurfaceReleased;

    private final int[] hudSnapshot = new int[12];
    private final float[] fxSnapshot = new float[12];

    public GameLoop(int width, int height, Listener listener) {
        super("CameraStrike-GameLoop");
        this.width = Math.max(1, width);
        this.height = Math.max(1, height);
        this.listener = listener;
    }

    // ------------------------------------------------------------ UI thread

    /** Thread-safe: queues a surface resize for the next frame. */
    public void requestResize(int newWidth, int newHeight) {
        if (newWidth <= 0 || newHeight <= 0) {
            return;
        }
        width = newWidth;
        height = newHeight;
        resizePending = true;
    }

    public void surfaceCreated(Surface surface) {
        long h = handle;
        if (h != 0) {
            NativeBridge.nativeSurfaceCreated(h, surface);
            return;
        }
        synchronized (surfaceLock) {
            pendingSurface = surface;
            pendingSurfaceChanged = false;
            pendingSurfaceReleased = false;
        }
    }

    public void surfaceChanged(Surface surface, int w, int h) {
        long hnd = handle;
        if (hnd != 0) {
            NativeBridge.nativeSurfaceChanged(hnd, surface, w, h);
            return;
        }
        synchronized (surfaceLock) {
            pendingSurface = surface;
            pendingSurfaceW = w;
            pendingSurfaceH = h;
            pendingSurfaceChanged = true;
            pendingSurfaceReleased = false;
        }
    }

    public void surfaceDestroyed() {
        long h = handle;
        if (h != 0) {
            NativeBridge.nativeSurfaceDestroyed(h);
            return;
        }
        synchronized (surfaceLock) {
            pendingSurfaceReleased = true;
            pendingSurface = null;
        }
    }

    // -------------------------------------------------------- sensor thread

    public void setSensor(float yaw, float pitch) {
        long h = handle;
        if (h != 0) {
            NativeBridge.nativeSetSensor(h, yaw, pitch);
        }
    }

    // -------------------------------------------------------------- UI input

    public void setTrigger(boolean down) {
        long h = handle;
        if (h != 0) {
            NativeBridge.nativeSetTrigger(h, down);
        }
    }

    public void setAds(boolean down) {
        long h = handle;
        if (h != 0) {
            NativeBridge.nativeSetAds(h, down);
        }
    }

    public void reload() {
        long h = handle;
        if (h != 0) {
            NativeBridge.nativeReload(h);
        }
    }

    public void selectWeapon(int index) {
        long h = handle;
        if (h != 0) {
            NativeBridge.nativeSelectWeapon(h, index);
        }
    }

    public void setAmbient(float luma) {
        long h = handle;
        if (h != 0) {
            NativeBridge.nativeSetAmbient(h, luma);
        }
    }

    /** Queues a GLB; delivered as soon as the native handle exists. */
    public void queueWeapon(int index, byte[] glb) {
        pendingGlbs.add(new PendingGlb(false, index, glb));
    }

    public void queueTarget(byte[] glb) {
        pendingGlbs.add(new PendingGlb(true, -1, glb));
    }

    /** Stops the loop and waits briefly for the thread to finish. */
    public void shutdown() {
        running = false;
        interrupt();
        try {
            join(500);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
    }

    // ------------------------------------------------------------ game thread

    @Override
    public void run() {
        // Boost priority: the game loop must not be starved by UI work.
        try {
            Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_DISPLAY);
        } catch (RuntimeException ignored) {
            // Non-fatal: some devices restrict priority changes.
        }

        long h = NativeBridge.nativeCreate(width, height);
        if (h == 0) {
            return;
        }
        handle = h;

        // Replay any surface that arrived while we were starting up.
        synchronized (surfaceLock) {
            if (pendingSurfaceReleased) {
                NativeBridge.nativeSurfaceDestroyed(h);
            } else if (pendingSurface != null) {
                if (pendingSurfaceChanged) {
                    NativeBridge.nativeSurfaceChanged(h, pendingSurface,
                            pendingSurfaceW, pendingSurfaceH);
                } else {
                    NativeBridge.nativeSurfaceCreated(h, pendingSurface);
                }
            }
            pendingSurface = null;
            pendingSurfaceChanged = false;
            pendingSurfaceReleased = false;
        }

        float statsAccumulator = 0f;
        long lastFrameNanos = System.nanoTime();

        try {
            while (running) {
                long frameStart = System.nanoTime();
                float dt = (frameStart - lastFrameNanos) / 1_000_000_000f;
                lastFrameNanos = frameStart;
                if (dt < 0f) {
                    dt = 0f;
                } else if (dt > MAX_FRAME_SECONDS) {
                    // After a hitch or app switch, clamp so physics never jumps.
                    dt = MAX_FRAME_SECONDS;
                }

                if (resizePending) {
                    resizePending = false;
                    NativeBridge.nativeResize(h, width, height);
                }

                // Deliver queued model bytes (cheap poll when empty).
                PendingGlb glb;
                while ((glb = pendingGlbs.poll()) != null) {
                    if (glb.target) {
                        NativeBridge.nativeQueueTarget(h, glb.bytes);
                    } else {
                        NativeBridge.nativeQueueWeapon(h, glb.index, glb.bytes);
                    }
                }

                float fps = NativeBridge.nativeTick(h, dt);

                // Per-frame HUD/FX for the overlay (fresh copies for the UI).
                if (NativeBridge.nativeConsumeHud(h, hudSnapshot) != 0) {
                    NativeBridge.nativeConsumeFx(h, fxSnapshot);
                    Listener l = listener;
                    if (l != null) {
                        int[] hud = hudSnapshot.clone();
                        float[] fx = fxSnapshot.clone();
                        l.onFrame(hud, fx);
                    }
                }

                statsAccumulator += dt;
                if (statsAccumulator >= STATS_INTERVAL_SECONDS) {
                    statsAccumulator = 0f;
                    Listener l = listener;
                    if (l != null) {
                        l.onStats(fps, NativeBridge.nativeState(h));
                    }
                }

                // Pace the loop to ~60 Hz instead of spinning at 100% CPU
                // (battery and thermal care are design requirements).
                long targetNanos = frameStart + FRAME_NANOS;
                long sleepMillis = (targetNanos - System.nanoTime()) / 1_000_000L;
                if (sleepMillis > 0) {
                    try {
                        Thread.sleep(sleepMillis);
                    } catch (InterruptedException e) {
                        Thread.currentThread().interrupt();
                        break;
                    }
                }
            }
        } finally {
            handle = 0;
            NativeBridge.nativeDestroy(h);
        }
    }
}
