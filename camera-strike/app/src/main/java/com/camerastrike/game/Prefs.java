package com.camerastrike.game;

import android.content.Context;
import android.content.SharedPreferences;

import androidx.annotation.NonNull;

/**
 * Typed wrapper around the app's private SharedPreferences.
 * Everything the user could lose (safety acknowledgement, settings, progress)
 * is persisted here; M5+ extends it with sensitivity, language and loadouts.
 */
public final class Prefs {

    private static final String FILE_NAME = "camerastrike_prefs";
    private static final String KEY_SAFETY_ACK = "safety_notice_version";
    private static final String KEY_CAMERA_PERMISSION_ASKED = "camera_permission_asked";

    /** Bump when the safety text changes so existing players see it again. */
    private static final int SAFETY_NOTICE_VERSION = 1;

    private final SharedPreferences prefs;

    private Prefs(SharedPreferences prefs) {
        this.prefs = prefs;
    }

    @NonNull
    public static Prefs get(@NonNull Context context) {
        SharedPreferences p = context.getApplicationContext()
                .getSharedPreferences(FILE_NAME, Context.MODE_PRIVATE);
        return new Prefs(p);
    }

    /** True once the player has accepted the first-launch safety notice. */
    public boolean isSafetyAcknowledged() {
        return prefs.getInt(KEY_SAFETY_ACK, 0) >= SAFETY_NOTICE_VERSION;
    }

    public void setSafetyAcknowledged(boolean acknowledged) {
        prefs.edit().putInt(KEY_SAFETY_ACK, acknowledged ? SAFETY_NOTICE_VERSION : 0).apply();
    }

    /** Distinguishes "never asked" from "asked and denied" for the permission flow. */
    public boolean wasCameraPermissionRequested() {
        return prefs.getBoolean(KEY_CAMERA_PERMISSION_ASKED, false);
    }

    public void markCameraPermissionRequested() {
        prefs.edit().putBoolean(KEY_CAMERA_PERMISSION_ASKED, true).apply();
    }
}
