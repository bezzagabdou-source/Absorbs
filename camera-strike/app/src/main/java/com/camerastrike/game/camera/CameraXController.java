package com.camerastrike.game.camera;

import android.content.Context;
import android.util.Size;

import androidx.annotation.RequiresPermission;
import androidx.camera.core.CameraSelector;
import androidx.camera.core.ImageAnalysis;
import androidx.camera.core.ImageProxy;
import androidx.camera.core.resolutionselector.ResolutionSelector;
import androidx.camera.core.resolutionselector.ResolutionStrategy;
import androidx.camera.lifecycle.ProcessCameraProvider;
import androidx.camera.view.PreviewView;
import androidx.core.content.ContextCompat;
import androidx.lifecycle.LifecycleOwner;

import com.google.common.util.concurrent.ListenableFuture;

import java.io.Closeable;
import java.nio.ByteBuffer;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicLong;

/**
 * Owns the CameraX pipeline: a full-screen {@link Preview} (what the player
 * sees) plus a low-resolution {@link ImageAnalysis} stream used for ambient
 * light estimation (M2 lights the weapon from it) and later person detection.
 *
 * <p><b>Privacy contract:</b> frames are analyzed synchronously on a private
 * executor and discarded immediately. Nothing is recorded, uploaded or stored —
 * there is deliberately no ImageCapture/VideoCapture binding here.</p>
 */
public final class CameraXController implements Closeable {

    /** Average scene luminance in [0, 1], delivered on the analysis thread. */
    public interface LumaListener {
        void onLuma(float luma);
    }

    private static final int ANALYSIS_TARGET_WIDTH = 640;
    private static final int ANALYSIS_TARGET_HEIGHT = 480;
    /** Analyze at most every ~66 ms (≈15 Hz) — plenty for lighting. */
    private static final long LUMA_INTERVAL_MS = 66L;

    private final ExecutorService analysisExecutor = Executors.newSingleThreadExecutor(r -> {
        Thread t = new Thread(r, "CameraStrike-Analysis");
        t.setPriority(Thread.NORM_PRIORITY - 1);
        return t;
    });

    private ProcessCameraProvider provider;
    private boolean bound = false;

    /**
     * Binds preview + analysis to the given lifecycle. Safe to call from the
     * main thread; the provider future resolves on the main executor.
     */
    @RequiresPermission(android.Manifest.permission.CAMERA)
    public void start(Context context, LifecycleOwner lifecycleOwner, PreviewView previewView,
                      LumaListener lumaListener) {
        if (bound) {
            return;
        }
        ListenableFuture<ProcessCameraProvider> future = ProcessCameraProvider.getInstance(context);
        future.addListener(() -> {
            try {
                provider = future.get();
                bindToLifecycle(lifecycleOwner, previewView, lumaListener);
            } catch (Exception e) {
                // Camera failed to open (in-use, missing, or emulator quirk).
                android.util.Log.e("CameraStrike", "Camera provider failed", e);
            }
        }, ContextCompat.getMainExecutor(context));
    }

    @androidx.annotation.RequiresPermission(android.Manifest.permission.CAMERA)
    private void bindToLifecycle(LifecycleOwner lifecycleOwner, PreviewView previewView,
                                 LumaListener lumaListener) {
        if (provider == null || bound) {
            return;
        }

        androidx.camera.core.Preview preview = new androidx.camera.core.Preview.Builder().build();
        preview.setSurfaceProvider(previewView.getSurfaceProvider());

        ResolutionSelector resolutionSelector = new ResolutionSelector.Builder()
                .setResolutionStrategy(new ResolutionStrategy(
                        new Size(ANALYSIS_TARGET_WIDTH, ANALYSIS_TARGET_HEIGHT),
                        ResolutionStrategy.FALLBACK_RULE_CLOSEST_LOWER_THEN_HIGHER))
                .build();

        ImageAnalysis analysis = new ImageAnalysis.Builder()
                .setResolutionSelector(resolutionSelector)
                // Keep only the newest frame: detection must never queue up
                // behind a slow consumer (the classic latency trap).
                .setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST)
                .build();
        analysis.setAnalyzer(analysisExecutor, new LumaAnalyzer(lumaListener));

        provider.bindToLifecycle(lifecycleOwner, CameraSelector.DEFAULT_BACK_CAMERA,
                preview, analysis);
        bound = true;
    }

    /** Unbinds everything and stops the analysis thread. Idempotent. */
    @Override
    public void close() {
        if (provider != null && bound) {
            provider.unbindAll();
        }
        bound = false;
        analysisExecutor.shutdown();
        try {
            if (!analysisExecutor.awaitTermination(300, TimeUnit.MILLISECONDS)) {
                analysisExecutor.shutdownNow();
            }
        } catch (InterruptedException e) {
            analysisExecutor.shutdownNow();
            Thread.currentThread().interrupt();
        }
    }

    /**
     * Down-samples the Y (luma) plane of the NV21/YUV frame and reports the
     * average brightness. Pure on-device math — the frame never leaves this
     * method and the ImageProxy is always closed.
     */
    private static final class LumaAnalyzer implements ImageAnalysis.Analyzer {

        private final LumaListener listener;
        private final AtomicLong lastAnalysisMs = new AtomicLong(0);

        LumaAnalyzer(LumaListener listener) {
            this.listener = listener;
        }

        @Override
        public void onAnalyzeImage(ImageProxy image) {
            try {
                long now = android.os.SystemClock.uptimeMillis();
                long last = lastAnalysisMs.get();
                if (now - last < LUMA_INTERVAL_MS || !lastAnalysisMs.compareAndSet(last, now)) {
                    return; // throttled — frame dropped, not analyzed
                }

                if (image.getPlanes().length == 0 || listener == null) {
                    return;
                }
                ImageProxy.PlaneProxy plane = image.getPlanes()[0];
                ByteBuffer buffer = plane.getBuffer();
                int width = image.getWidth();
                int height = image.getHeight();
                if (width <= 0 || height <= 0 || buffer.remaining() == 0) {
                    return;
                }

                int rowStep = Math.max(1, height / 48);
                int colStep = Math.max(1, width / 64);
                long sum = 0;
                int count = 0;
                for (int y = 0; y < height; y += rowStep) {
                    int rowStart = y * plane.getRowStride();
                    for (int x = 0; x < width; x += colStep) {
                        int index = rowStart + x * plane.getPixelStride();
                        if (index >= buffer.capacity()) {
                            break;
                        }
                        sum += buffer.get(index) & 0xFF;
                        count++;
                    }
                }
                if (count > 0) {
                    float luma = sum / (count * 255f);
                    listener.onLuma(Math.max(0f, Math.min(1f, luma)));
                }
            } finally {
                image.close();
            }
        }
    }
}
