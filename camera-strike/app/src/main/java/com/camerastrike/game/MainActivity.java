package com.camerastrike.game;

import android.Manifest;
import android.content.pm.PackageManager;
import android.graphics.SurfaceTexture;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.MotionEvent;
import android.view.Surface;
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
import com.camerastrike.game.camera.SensorAimController;
import com.camerastrike.game.game.GameLoop;
import com.camerastrike.game.jni.NativeBridge;
import com.camerastrike.game.ui.ArmoryView;
import com.camerastrike.game.ui.EngineTextureView;
import com.camerastrike.game.ui.HudView;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;

/**
 * Single-activity entry point: immersive fullscreen camera preview + Filament
 * 3D weapon overlay + neon HUD + fire/ADS/reload controls + armory strip.
 *
 * <p>Lifecycle flow:
 * <pre>
 *   onCreate → safety notice (once) → camera permission → startExperience()
 *   onResume → (if ready) startExperience()
 *   onPause  → stopExperience()
 * </pre>
 *
 * <p>Stop order matters (documented in BUILDING.md): detach the 3D surface
 * callback → stop the gyroscope → shut down the game thread → close the
 * camera. The reverse happens on start.</p>
 */
public class MainActivity extends AppCompatActivity
        implements GameLoop.Listener, EngineTextureView.Callback,
        SensorAimController.Listener, ArmoryView.Listener {

    private static final String TAG = "CameraStrike";

    private PreviewView previewView;
    private EngineTextureView engineView;
    private HudView hudView;
    private ArmoryView armoryView;
    private View permissionPanel;
    private TextView permissionText;
    private View btnFire;
    private View btnAds;

    private CameraXController cameraController;
    private SensorAimController aimController;
    private GameLoop gameLoop;
    private Surface engineSurface;
    private final Handler mainHandler = new Handler(Looper.getMainLooper());

    private boolean adsOn = false;
    private int selectedWeapon = 0;

    // GLB bytes are read once and reused across pause/resume cycles
    // (the native engine is recreated each time, so assets are re-queued).
    private static byte[][] weaponGlbCache;
    private static byte[] targetGlbCache;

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
        engineView = findViewById(R.id.engine_view);
        hudView = findViewById(R.id.hud_view);
        armoryView = findViewById(R.id.armory_view);
        permissionPanel = findViewById(R.id.permission_panel);
        permissionText = findViewById(R.id.permission_text);
        btnFire = findViewById(R.id.btn_fire);
        btnAds = findViewById(R.id.btn_ads);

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

        wireControls();
        armoryView.setListener(this);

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
        //    Luma drives both the HUD readout and the native key/fill light.
        cameraController = new CameraXController();
        cameraController.start(this, this, previewView, luma -> {
            GameLoop loop = gameLoop;
            if (loop != null) {
                loop.setAmbient(luma);
            }
            mainHandler.post(() -> hudView.setLuma(luma));
        });

        // 2) Native engine loop.
        int w = previewView.getWidth();
        int h = previewView.getHeight();
        if (w <= 0 || h <= 0) {
            w = getResources().getDisplayMetrics().widthPixels;
            h = getResources().getDisplayMetrics().heightPixels;
        }
        gameLoop = new GameLoop(w, h, this);
        gameLoop.start();

        // 3) 3D surface + gyroscope aim (replays the surface if the view is
        //    already available; the loop queues it until the handle exists).
        engineView.setCallback(this);
        aimController = new SensorAimController(this, this);
        if (!aimController.start()) {
            Log.w(TAG, "Rotation vector sensor unavailable — touch aim only (M3)");
        }

        // 4) Models + armory selection. (The surface itself is replayed by
        //    setCallback above whenever the TextureView is available.)
        queueAssets();
        armoryView.setSelectedWeapon(selectedWeapon, false);
        hudView.setWeaponName(weaponTitle(selectedWeapon));
    }

    private void stopExperience() {
        // Documented teardown order: view → sensor → loop → camera.
        engineView.setCallback(null);
        engineSurface = null;   // recreated on resume via the callback replay
        if (aimController != null) {
            aimController.stop();
            aimController = null;
        }
        if (gameLoop != null) {
            gameLoop.shutdown();
            gameLoop = null;
        }
        if (cameraController != null) {
            cameraController.close();
            cameraController = null;
        }
        adsOn = false;
    }

    private boolean hasCameraPermission() {
        return ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA)
                == PackageManager.PERMISSION_GRANTED;
    }

    // --------------------------------------------------------------- controls

    private void wireControls() {
        // Hold-to-fire: DOWN → trigger on, UP/CANCEL → trigger off.
        btnFire.setOnTouchListener((v, event) -> {
            GameLoop loop = gameLoop;
            if (loop == null) {
                return false;
            }
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    loop.setTrigger(true);
                    v.setPressed(true);
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    loop.setTrigger(false);
                    v.setPressed(false);
                    return true;
                default:
                    return false;
            }
        });

        // ADS toggle.
        btnAds.setOnClickListener(v -> {
            GameLoop loop = gameLoop;
            if (loop == null) {
                return;
            }
            adsOn = !adsOn;
            loop.setAds(adsOn);
            btnAds.setAlpha(adsOn ? 1f : 0.75f);
            btnAds.setSelected(adsOn);
        });

        findViewById(R.id.btn_reload).setOnClickListener(v -> {
            GameLoop loop = gameLoop;
            if (loop != null) {
                loop.reload();
            }
        });
    }

    // ---------------------------------------------------------- EngineTextureView

    @Override
    public void onSurfaceReady(SurfaceTexture texture, int width, int height) {
        engineSurface = new Surface(texture);
        GameLoop loop = gameLoop;
        if (loop != null) {
            loop.surfaceCreated(engineSurface);
        }
    }

    @Override
    public void onSurfaceChanged(SurfaceTexture texture, int width, int height) {
        GameLoop loop = gameLoop;
        if (loop != null && engineSurface != null) {
            loop.surfaceChanged(engineSurface, width, height);
        }
    }

    @Override
    public void onSurfaceGone() {
        GameLoop loop = gameLoop;
        if (loop != null) {
            loop.surfaceDestroyed();
        }
        engineSurface = null;
    }

    // ----------------------------------------------------- SensorAimController

    /** Sensor thread → game thread (native queues it). */
    @Override
    public void onAim(float yawRad, float pitchRad) {
        GameLoop loop = gameLoop;
        if (loop != null) {
            loop.setSensor(yawRad, pitchRad);
        }
    }

    // ---------------------------------------------------------------- Armory

    @Override
    public void onWeaponSelected(int index) {
        selectedWeapon = index;
        GameLoop loop = gameLoop;
        if (loop != null) {
            loop.selectWeapon(index);
        }
        hudView.setWeaponName(weaponTitle(index));
    }

    private String weaponTitle(int index) {
        try {
            String id = NativeBridge.nativeWeaponId(index);
            int resId = getResources().getIdentifier("weapon_" + id, "string",
                    getPackageName());
            return resId != 0 ? getString(resId) : id;
        } catch (RuntimeException e) {
            return "";
        }
    }

    // ------------------------------------------------------------ GameLoop.Listener

    /** Game thread → UI (fresh copies, safe to post). */
    @Override
    public void onFrame(int[] hud, float[] fx) {
        mainHandler.post(() -> hudView.setFrame(hud, fx));
    }

    @Override
    public void onStats(float fps, String engineState) {
        mainHandler.post(() -> hudView.updateStats(fps, engineState));
    }

    // ---------------------------------------------------------------- assets

    /**
     * Reads the 13 generated GLBs once (cached statically) and queues them
     * for the engine — ingestion happens on the game thread inside the loop.
     */
    private void queueAssets() {
        GameLoop loop = gameLoop;
        if (loop == null) {
            return;
        }
        new Thread(() -> {
            try {
                if (weaponGlbCache == null || targetGlbCache == null) {
                    int count = NativeBridge.nativeWeaponCount();
                    byte[][] weapons = new byte[count][];
                    for (int i = 0; i < count; i++) {
                        String id = NativeBridge.nativeWeaponId(i);
                        weapons[i] = readAsset("weapons/" + id + ".glb");
                    }
                    targetGlbCache = readAsset("weapons/training_target.glb");
                    weaponGlbCache = weapons;
                }
                GameLoop gl = gameLoop;
                if (gl == null) {
                    return;
                }
                for (int i = 0; i < weaponGlbCache.length; i++) {
                    gl.queueWeapon(i, weaponGlbCache[i]);
                }
                gl.queueTarget(targetGlbCache);
            } catch (IOException | RuntimeException e) {
                Log.e(TAG, "Failed to queue model assets", e);
            }
        }, "CameraStrike-Assets").start();
    }

    private byte[] readAsset(String path) throws IOException {
        try (InputStream in = getAssets().open(path);
             ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[16 * 1024];
            int read;
            while ((read = in.read(buffer)) != -1) {
                out.write(buffer, 0, read);
            }
            return out.toByteArray();
        }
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
