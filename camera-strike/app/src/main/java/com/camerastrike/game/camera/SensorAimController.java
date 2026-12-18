package com.camerastrike.game.camera;

import android.content.Context;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;

/**
 * Fused rotation-vector → aim angles for the gyroscope look controls.
 *
 * <p>Two values are derived from the 3×3 rotation matrix (device → world, ENU:</p>
 * <ul>
 *   <li><b>Yaw</b> = heading of the screen normal (device Z). The raw azimuth
 *       from {@link SensorManager#getOrientation} uses the device's top edge
 *       instead, which points at the sky when the phone is held upright —
 *       degenerate exactly in the posture players actually use.</li>
 *   <li><b>Pitch</b> = {@code getOrientation()[1] + π/2}: 0 when upright,
 *       positive when aiming up, clamped to ±80°.</li>
 * </ul>
 *
 * <p>Sign conventions are calibrated for a natural feel (turn left → view
 * turns left). If a device feels inverted, flip the sign here — single point
 * of change. Rate: {@link SensorManager#SENSOR_DELAY_GAME} (~50 Hz).</p>
 */
public final class SensorAimController implements SensorEventListener {

    /** Delivered on the sensor thread. */
    public interface Listener {
        void onAim(float yawRad, float pitchRad);
    }

    private static final float MAX_PITCH = (float) Math.toRadians(80.0);

    private final SensorManager sensorManager;
    private final Sensor rotationVector;
    private final Listener listener;
    private final float[] rotation = new float[9];
    private final float[] orientation = new float[3];

    private boolean registered = false;

    public SensorAimController(Context context, Listener listener) {
        sensorManager = (SensorManager) context.getSystemService(Context.SENSOR_SERVICE);
        rotationVector = (sensorManager != null)
                ? sensorManager.getDefaultSensor(Sensor.TYPE_ROTATION_VECTOR)
                : null;
        this.listener = listener;
    }

    /** False when the device has no rotation-vector sensor (very rare). */
    public boolean start() {
        if (sensorManager == null || rotationVector == null || registered) {
            return false;
        }
        registered = sensorManager.registerListener(this, rotationVector,
                SensorManager.SENSOR_DELAY_GAME);
        return registered;
    }

    public void stop() {
        if (registered && sensorManager != null) {
            sensorManager.unregisterListener(this);
        }
        registered = false;
    }

    @Override
    public void onSensorChanged(SensorEvent event) {
        if (event.sensor.getType() != Sensor.TYPE_ROTATION_VECTOR) {
            return;
        }
        SensorManager.getRotationMatrixFromVector(rotation, event.values);

        // Screen normal in world space: column 2 of the row-major matrix.
        final float normalX = rotation[2];
        final float normalY = rotation[5];
        // Negated bearing: turning the phone left increases the game yaw.
        final float yaw = (float) -Math.atan2(normalX, normalY);

        SensorManager.getOrientation(rotation, orientation);
        float pitch = orientation[1] + (float) (Math.PI / 2.0);
        if (pitch > MAX_PITCH) {
            pitch = MAX_PITCH;
        } else if (pitch < -MAX_PITCH) {
            pitch = -MAX_PITCH;
        }

        Listener l = listener;
        if (l != null) {
            l.onAim(yaw, pitch);
        }
    }

    @Override
    public void onAccuracyChanged(Sensor sensor, int accuracy) {
        // No action: the fusion algorithm degrades gracefully.
    }
}
