package com.camerastrike.game;

import android.Manifest;
import android.content.pm.PackageManager;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.view.WindowManager;
import android.widget.TextView;

import androidx.activity.OnBackPressedCallback;
import androidx.activity.result.ActivityResultLauncher;
import androidx.activity.result.contract.ActivityResultContracts;
import androidx.appcompat.app.AppCompatActivity;
import androidx.camera.view.PreviewView;
import androidx.core.content.ContextCompat;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsCompat;
import androidx.core.view.WindowInsetsControllerCompat;

import com.camerastrike.game.camera.CameraXController;
import com.camerastrike.game.game.GameLoop;
import com.camerastrike.game.ui.HudView;

/**
 * Single-activity entry point for Milestone 1: immersive fullscreen camera
 * preview + neon HUD + the native engine pumped by {@link GameLoop}.
 *
 * <p>Lifecycle flow:
 * <pre>
 *   onCreate → safety notice (once) → camera permission → startExperience()
 *   onResume → (if ready) startExperience()
 *   onPause  → stopExperience()   [camera unbinds via lifecycle, engine stops]
 * </pre>
 */
public class MainActivity extends AppCompatActivity implements GameLoop.Listener {

    private PreviewView previewView;
    private HudView hudView;
    private View permissionPanel;
    private TextView permissionText;

    private CameraXController cameraController;
    private GameLoop gameLoop;
    private final Handler mainHandler = new Handler(Looper.getMainLooper());

    private final ActivityResultLauncher<String> cameraPermissionLauncher =
            registerForActivityResult(new ActivityResultContracts.RequestPermission(), granted -> {
                if (granted) {
                    permissionPanel.setVisibility(View.GONE);
                    startExperience();
                } else {
                    permissionPanel.setVisibility(View.VISIBLE);
                    permissionText.setText(R.string.permission_denied);
                }
            });

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        previewView = findViewById(R.id.preview_view);
        hudView = findViewById(R.id.hud_view);
        permissionPanel = findViewById(R.id.permission_panel);
        permissionText = findViewById(R.id.permission_text);

        goImmersive();

        // The engine resizes whenever the preview surface changes size
        // (rotation is locked, but display cutouts still shift the viewport).
        previewView.addOnLayoutChangeListener((v, left, top, right, bottom,
                                               oldLeft, oldTop, oldRight, oldBottom) -> {
            int w = right - left;
            int h = bottom - top;
            if (w > 0 && h > 0 && gameLoop != null) {
                gameLoop.requestResize(w, h);
            }
        });

        findViewById(R.id.btn_grant_camera).setOnClickListener(v ->
                cameraPermissionLauncher.launch(Manifest.permission.CAMERA));

        // Back press never exits mid-game accidentally: first press hides the
        // panel if shown, otherwise the default behavior applies (finish).
        getOnBackPressedDispatcher().addCallback(this, new OnBackPressedCallback(true) {
            @Override
            public void handleOnBackPressed() {
                if (permissionPanel.getVisibility() == View.VISIBLE) {
                    permissionPanel.setVisibility(View.GONE);
                } else {
                    finish();
                }
            }
        });

        // Ethics first: the safety notice gates everything else on first launch.
        if (SafetyNotice.isAcknowledged(this)) {
            requestCameraOrStart();
        } else {
            SafetyNotice.show(this, this::requestCameraOrStart);
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (SafetyNotice.isAcknowledged(this) && hasCameraPermission()) {
            startExperience();
        }
    }

    @Override
    protected void onPause() {
        stopExperience();
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        stopExperience();
        super.onDestroy();
    }

    // ------------------------------------------------------------------ flow

    private void requestCameraOrStart() {
        if (hasCameraPermission()) {
            startExperience();
            return;
        }
        if (!Prefs.get(this).wasCameraPermissionRequested()) {
            Prefs.get(this).markCameraPermissionRequested();
            cameraPermissionLauncher.launch(Manifest.permission.CAMERA);
        } else {
            // Previously denied: explain instead of re-prompting (OS would
            // auto-deny anyway once "don't ask again" is set).
            permissionPanel.setVisibility(View.VISIBLE);
            permissionText.setText(R.string.permission_denied);
        }
    }

    /** Guarded internally, so callers need no permission annotation. */
    private void startExperience() {
        if (gameLoop != null || !hasCameraPermission() || !SafetyNotice.isAcknowledged(this)) {
            return;
        }
        permissionPanel.setVisibility(View.GONE);

        // 1) Camera feed (paused/resumed automatically by the lifecycle).
        cameraController = new CameraXController();
        cameraController.start(this, this, previewView, luma ->
                mainHandler.post(() -> hudView.setLuma(luma)));

        // 2) Native engine loop.
        int w = previewView.getWidth();
        int h = previewView.getHeight();
        if (w <= 0 || h <= 0) {
            w = getResources().getDisplayMetrics().widthPixels;
            h = getResources().getDisplayMetrics().heightPixels;
        }
        gameLoop = new GameLoop(w, h, this);
        gameLoop.start();
    }

    private void stopExperience() {
        if (gameLoop != null) {
            gameLoop.shutdown();
            gameLoop = null;
        }
        if (cameraController != null) {
            cameraController.close();
            cameraController = null;
        }
    }

    private boolean hasCameraPermission() {
        return ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA)
                == PackageManager.PERMISSION_GRANTED;
    }

    /** GameLoop.Listener — called on the game thread, marshalled to the UI. */
    @Override
    public void onStats(float fps, String engineState) {
        mainHandler.post(() -> hudView.updateStats(fps, engineState));
    }

    // ------------------------------------------------------------- immersive

    private void goImmersive() {
        WindowCompat.setDecorFitsSystemWindows(getWindow(), false);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        WindowInsetsControllerCompat controller =
                WindowCompat.getInsetsController(getWindow(), getWindow().getDecorView());
        controller.hide(WindowInsetsCompat.Type.systemBars());
        controller.setSystemBarsBehavior(
                WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
    }
}
