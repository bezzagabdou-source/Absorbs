package com.camerastrike.game;

import android.app.Activity;
import android.content.DialogInterface;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AlertDialog;

/**
 * First-launch safety notice — a mandatory, non-skippable consent step.
 *
 * <p>Ethics baked into the product: the player explicitly agrees to play only
 * with friends in their own room and never to aim at strangers. The dialog
 * cannot be dismissed by tapping outside, and the acknowledgement is persisted
 * (see {@link Prefs#isSafetyAcknowledged()}).</p>
 */
public final class SafetyNotice {

    /** Called once the player taps the accept button. */
    public interface OnAccepted {
        void onAccepted();
    }

    private SafetyNotice() {
    }

    public static boolean isAcknowledged(@NonNull Activity activity) {
        return Prefs.get(activity).isSafetyAcknowledged();
    }

    /** Shows the blocking notice; acceptance is stored before the callback fires. */
    public static void show(@NonNull Activity activity, @NonNull OnAccepted callback) {
        new AlertDialog.Builder(activity)
                .setTitle(R.string.safety_title)
                .setMessage(activity.getString(R.string.safety_message)
                        + "\n\n"
                        + activity.getString(R.string.safety_details)
                        + "\n\n"
                        + activity.getString(R.string.safety_age_note))
                .setCancelable(false)
                .setPositiveButton(R.string.safety_accept,
                        (DialogInterface dialog, int which) -> {
                            Prefs.get(activity).setSafetyAcknowledged(true);
                            callback.onAccepted();
                        })
                .show();
    }
}
