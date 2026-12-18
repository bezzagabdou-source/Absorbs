package com.camerastrike.game.ui;

import android.content.Context;
import android.graphics.SurfaceTexture;
import android.util.AttributeSet;
import android.view.TextureView;

/**
 * Transparent {@link TextureView} that hosts the Filament surface.
 *
 * <p>Layer order (bottom → top): camera {@code PreviewView} → this view →
 * {@link HudView} → buttons. A TextureView (unlike SurfaceView) composites
 * through the normal view hierarchy, so the 3D weapon draws over the live
 * feed while the HUD and controls stay on top — and the whole overlay can
 * be transparent ({@code setOpaque(false)} + Filament's
 * {@code CONFIG_TRANSPARENT} swapchain).</p>
 *
 * <p>The surface callbacks are replayed when a late {@link Callback}
 * attaches (the game loop may start after the view is already available).</p>
 */
public final class EngineTextureView extends TextureView
        implements TextureView.SurfaceTextureListener {

    /** All methods run on the UI thread. */
    public interface Callback {
        void onSurfaceReady(SurfaceTexture texture, int width, int height);

        void onSurfaceChanged(SurfaceTexture texture, int width, int height);

        void onSurfaceGone();
    }

    private Callback callback;
    private SurfaceTexture current;
    private int currentWidth;
    private int currentHeight;
    private boolean available;

    public EngineTextureView(Context context, AttributeSet attrs) {
        super(context, attrs);
        setOpaque(false);
        setSurfaceTextureListener(this);
    }

    /** May be null (during shutdown). Replays the current surface if ready. */
    public void setCallback(Callback newCallback) {
        this.callback = newCallback;
        if (newCallback != null && available && current != null) {
            newCallback.onSurfaceReady(current, currentWidth, currentHeight);
        }
    }

    // ------------------------------------------------- SurfaceTextureListener

    @Override
    public void onSurfaceTextureAvailable(SurfaceTexture texture, int width, int height) {
        current = texture;
        currentWidth = width;
        currentHeight = height;
        available = true;
        Callback cb = callback;
        if (cb != null) {
            cb.onSurfaceReady(texture, width, height);
        }
    }

    @Override
    public void onSurfaceTextureSizeChanged(SurfaceTexture texture, int width, int height) {
        currentWidth = width;
        currentHeight = height;
        Callback cb = callback;
        if (cb != null) {
            cb.onSurfaceChanged(texture, width, height);
        }
    }

    @Override
    public boolean onSurfaceTextureDestroyed(SurfaceTexture texture) {
        available = false;
        current = null;
        Callback cb = callback;
        if (cb != null) {
            cb.onSurfaceGone();
        }
        // Release the buffer queue: we own nothing after this point.
        return true;
    }

    @Override
    public void onSurfaceTextureUpdated(SurfaceTexture texture) {
        // Frame-present hook (unused — the game thread drives rendering).
    }
}
