package dz.elbahdja.algiers;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.opengl.GLSurfaceView;
import android.os.SystemClock;

import java.io.InputStream;
import java.nio.ByteBuffer;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class AlgiersGLSurfaceView extends GLSurfaceView {

    public interface FrameCallback {
        void onFrameTick();
        void onInitFailed(String reason);
    }

    private final AlgiersRenderer renderer;

    public AlgiersGLSurfaceView(Context context, FrameCallback callback) {
        super(context);
        setEGLContextClientVersion(3);
        setEGLConfigChooser(8, 8, 8, 8, 24, 0);
        setPreserveEGLContextOnPause(true);
        renderer = new AlgiersRenderer(context.getApplicationContext(), callback);
        setRenderer(renderer);
        setRenderMode(RENDERMODE_CONTINUOUSLY);
    }

    public void applyQuality(int qualityLevel) {
        queueEvent(() -> NativeBridge.nativeSetQuality(qualityLevel));
    }

    private static final class AlgiersRenderer implements Renderer {
        private final Context ctx;
        private final FrameCallback callback;
        private long lastTimeNs = 0L;
        private boolean ready = false;

        AlgiersRenderer(Context ctx, FrameCallback callback) {
            this.ctx = ctx;
            this.callback = callback;
        }

        @Override
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            ready = NativeBridge.nativeInitGL();
            if (!ready) {
                if (callback != null) {
                    callback.onInitFailed(NativeBridge.nativeGetLastError());
                }
                return;
            }
            // Upload authentic verified Algiers PBR textures, murals, Zellige & Wilaya 16 plates!
            uploadAssetTex(NativeBridge.TEX_ASPHALT,      "textures/T_Algiers_Asphalt_D.png", 512);
            uploadAssetTex(NativeBridge.TEX_GRAFFITI_1,   "textures/T_Algiers_GraffitiMural_D.png", 1024);
            uploadAssetTex(NativeBridge.TEX_GRAFFITI_2,   "textures/T_Algiers_GraffitiStreet2_D.png", 1024);
            uploadAssetTex(NativeBridge.TEX_ZELLIGE,      "textures/T_Maghrebi_Zellige_Mosque_D.png", 1024);
            uploadAssetTex(NativeBridge.TEX_CAFE_SHOP,    "textures/T_Algiers_Shopfront_Cafe_D.png", 1024);
            uploadAssetTex(NativeBridge.TEX_PLATE_WHITE,  "textures/T_Plate_DZ16_Front_White.png", 1024);
            uploadAssetTex(NativeBridge.TEX_PLATE_YELLOW, "textures/T_Plate_DZ16_Rear_Yellow.png", 1024);
            uploadAssetTex(NativeBridge.TEX_PLATE_TMAX,   "textures/T_Plate_TMAX_DZ16_Yellow.png", 512);
            lastTimeNs = SystemClock.elapsedRealtimeNanos();
        }

        private void uploadAssetTex(int slot, String assetPath, int maxDim) {
            try {
                BitmapFactory.Options bounds = new BitmapFactory.Options();
                bounds.inJustDecodeBounds = true;
                try (InputStream is = ctx.getAssets().open(assetPath)) {
                    BitmapFactory.decodeStream(is, null, bounds);
                }
                int sample = 1;
                while (bounds.outWidth / sample > maxDim || bounds.outHeight / sample > maxDim) {
                    sample *= 2;
                }
                BitmapFactory.Options opts = new BitmapFactory.Options();
                opts.inSampleSize = sample;
                opts.inPreferredConfig = Bitmap.Config.ARGB_8888;
                Bitmap bmp;
                try (InputStream is = ctx.getAssets().open(assetPath)) {
                    bmp = BitmapFactory.decodeStream(is, null, opts);
                }
                if (bmp == null) return;
                if (bmp.getConfig() != Bitmap.Config.ARGB_8888) {
                    Bitmap conv = bmp.copy(Bitmap.Config.ARGB_8888, false);
                    bmp.recycle();
                    bmp = conv;
                }
                int w = bmp.getWidth();
                int h = bmp.getHeight();
                ByteBuffer buf = ByteBuffer.allocate(w * h * 4);
                bmp.copyPixelsToBuffer(buf);
                bmp.recycle();
                NativeBridge.nativeUploadTexture(slot, w, h, buf.array());
            } catch (Throwable ignored) {}
        }

        @Override
        public void onSurfaceChanged(GL10 gl, int width, int height) {
            NativeBridge.nativeResize(width, height);
        }

        @Override
        public void onDrawFrame(GL10 gl) {
            if (!ready) return;
            long now = SystemClock.elapsedRealtimeNanos();
            float dt = (lastTimeNs == 0L) ? (1f / 60f) : ((now - lastTimeNs) * 1e-9f);
            lastTimeNs = now;
            if (dt < 0.001f) dt = 0.001f;
            if (dt > 0.05f) dt = 0.05f;
            NativeBridge.nativeRenderFrame(dt);
            if (callback != null) {
                callback.onFrameTick();
            }
        }
    }
}
