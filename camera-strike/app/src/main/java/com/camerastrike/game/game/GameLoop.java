package com.camerastrike.game.game;

import android.os.Process;

import com.camerastrike.game.jni.NativeBridge;

/**
 * The single owner of the native engine: a dedicated thread that pumps
 * {@link NativeBridge#nativeTick} at display rate while the C++ core runs
 * fixed 60 Hz logic internally.
 *
 * <p>Threading contract: everything native (create / resize / tick / destroy)
 * happens on this thread. The UI thread only flips volatile flags, so there is
 * no locking on the hot path.</p>
 */
public final class GameLoop extends Thread {

    /** Stats pushed back to the UI at a throttled rate (4 Hz). */
    public interface Listener {
        void onStats(float fps, String engineState);
    }

    /** Target frame budget for the pacing sleep: 60 Hz. */
    private static final long FRAME_NANOS = 16_666_667L;
    private static final float MAX_FRAME_SECONDS = 0.25f;
    private static final float STATS_INTERVAL_SECONDS = 0.25f;

    private final Listener listener;

    private volatile boolean running = true;
    private volatile int width;
    private volatile int height;
    private volatile boolean resizePending = false;

    public GameLoop(int width, int height, Listener listener) {
        super("CameraStrike-GameLoop");
        this.width = Math.max(1, width);
        this.height = Math.max(1, height);
        this.listener = listener;
    }

    /** Thread-safe: queues a surface resize for the next frame. */
    public void requestResize(int newWidth, int newHeight) {
        if (newWidth <= 0 || newHeight <= 0) {
            return;
        }
        width = newWidth;
        height = newHeight;
        resizePending = true;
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

    @Override
    public void run() {
        // Boost priority: the game loop must not be starved by UI work.
        try {
            Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_DISPLAY);
        } catch (RuntimeException ignored) {
            // Non-fatal: some devices restrict priority changes.
        }

        long handle = NativeBridge.nativeCreate(width, height);
        if (handle == 0) {
            return;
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
                    NativeBridge.nativeResize(handle, width, height);
                }

                float fps = NativeBridge.nativeTick(handle, dt);

                statsAccumulator += dt;
                if (statsAccumulator >= STATS_INTERVAL_SECONDS) {
                    statsAccumulator = 0f;
                    Listener l = listener;
                    if (l != null) {
                        l.onStats(fps, NativeBridge.nativeState(handle));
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
            NativeBridge.nativeDestroy(handle);
        }
    }
}
