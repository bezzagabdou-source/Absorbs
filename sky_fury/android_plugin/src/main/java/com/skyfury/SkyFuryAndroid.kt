package com.skyfury

import android.app.Activity
import android.content.Context
import android.os.Build
import android.os.PowerManager
import android.os.VibrationEffect
import android.os.Vibrator
import android.os.VibratorManager
import android.view.View
import android.view.WindowInsets
import android.view.WindowInsetsController
import android.view.WindowManager
import org.godotengine.godot.Godot
import org.godotengine.godot.plugin.GodotPlugin
import org.godotengine.godot.plugin.SignalInfo
import org.godotengine.godot.plugin.UsedByGodot

/** Native Android integration registered as the SkyFuryAndroid Godot singleton. */
class SkyFuryAndroid(godot: Godot) : GodotPlugin(godot) {
    override fun getPluginName() = "SkyFuryAndroid"

    private val BACK_PRESSED = SignalInfo("back_pressed")

    override fun getPluginSignals(): Set<SignalInfo> = setOf(BACK_PRESSED)

    @UsedByGodot
    fun haptic(strength: Float) {
        val activity = activity ?: return
        val vibrator = if (Build.VERSION.SDK_INT >= 31) {
            val manager = activity.getSystemService(Context.VIBRATOR_MANAGER_SERVICE) as VibratorManager
            manager.defaultVibrator
        } else {
            @Suppress("DEPRECATION")
            activity.getSystemService(Context.VIBRATOR_SERVICE) as Vibrator
        }
        if (vibrator.hasVibrator()) {
            val effect = VibrationEffect.createOneShot((35.0f * strength.coerceIn(0.0f, 1.0f)).toLong(), VibrationEffect.DEFAULT_AMPLITUDE)
            vibrator.vibrate(effect)
        }
    }

    @UsedByGodot
    fun set_immersive(enabled: Boolean) {
        val activity = activity ?: return
        activity.runOnUiThread {
            if (enabled) {
                if (Build.VERSION.SDK_INT >= 30) {
                    activity.window.insetsController?.let { controller ->
                        controller.hide(WindowInsets.Type.systemBars())
                        controller.systemBarsBehavior = WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
                    }
                } else {
                    @Suppress("DEPRECATION")
                    activity.window.decorView.systemUiVisibility = View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or
                        View.SYSTEM_UI_FLAG_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or
                        View.SYSTEM_UI_FLAG_LAYOUT_STABLE or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or
                        View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                }
            } else if (Build.VERSION.SDK_INT >= 30) {
                activity.window.insetsController?.show(WindowInsets.Type.systemBars())
            } else {
                @Suppress("DEPRECATION")
                activity.window.decorView.systemUiVisibility = View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            }
        }
    }

    @UsedByGodot
    fun set_keep_screen_on(enabled: Boolean) {
        val activity = activity ?: return
        activity.runOnUiThread {
            if (enabled) activity.window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
            else activity.window.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        }
    }

    /** Ask Godot to pause; never directly finish the activity from the back button. */
    @UsedByGodot
    fun request_back_to_game() {
        emitSignal(BACK_PRESSED)
    }

    @UsedByGodot
    fun get_thermal_state(): String {
        val context = context ?: return "unknown"
        val power = context.getSystemService(Context.POWER_SERVICE) as PowerManager
        return if (Build.VERSION.SDK_INT >= 29 && power.isPowerSaveMode) "low_power" else "normal"
    }

    @UsedByGodot
    fun set_performance_hint(level: Int) {
        val activity = activity ?: return
        // Background priority reduces thermal load without changing gameplay timestep.
        val priority = if (level > 0) android.os.Process.THREAD_PRIORITY_BACKGROUND else android.os.Process.THREAD_PRIORITY_DEFAULT
        android.os.Process.setThreadPriority(priority)
    }
}
