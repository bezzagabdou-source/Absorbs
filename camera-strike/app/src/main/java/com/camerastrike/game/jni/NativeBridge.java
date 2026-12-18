package com.camerastrike.game.jni;

/**
 * Thin, explicit JNI surface between the Java app layer and the C++ core
 * (renderer, fixed-timestep game logic, networking client, audio live in
 * native code from M2 onwards).
 *
 * <p>Design rules:
 * <ul>
 *   <li>The native side is owned by a single game thread ({@link com.camerastrike.game.game.GameLoop});
 *       create/tick/destroy all happen there, so no cross-thread native access.</li>
 *   <li>The engine is a pointer stored as {@code long}; Java never dereferences it.</li>
 *   <li>Every method is null/zero-handle safe: after {@code nativeDestroy} further
 *       calls are no-ops instead of crashes.</li>
 * </ul>
 */
public final class NativeBridge {

    static {
        System.loadLibrary("camerastrike");
    }

    private NativeBridge() {
    }

    /** Creates the native engine. Returns an opaque handle (0 on failure). */
    public static native long nativeCreate(int width, int height);

    /** Notifies the engine of a new surface size (called from the game thread). */
    public static native void nativeResize(long handle, int width, int height);

    /**
     * Advances the engine by {@code dtSeconds} of real time; the engine runs its
     * fixed 60 Hz logic internally and interpolates rendering state.
     *
     * @return smoothed frames-per-second estimate, or 0 when the handle is dead
     */
    public static native float nativeTick(long handle, float dtSeconds);

    /** Returns a short human-readable state line for the HUD (e.g. "RUNNING | 12.3s | ..."). */
    public static native String nativeState(long handle);

    /** Destroys the engine and frees all native memory. Safe to call with 0. */
    public static native void nativeDestroy(long handle);
}
