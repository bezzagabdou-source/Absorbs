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
            // Upload ALL 13 photorealistic HD Algiers PBR textures (supports .jpg or .png seamlessly!)
            uploadAssetTexAny(NativeBridge.TEX_ASPHALT,       new String[]{"textures/T_Algiers_AsphaltReal_D.jpg", "textures/T_Algiers_AsphaltReal_D.png", "textures/T_Algiers_Asphalt_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_GRAFFITI_1,    new String[]{"textures/T_Algiers_GraffitiMural_D.jpg", "textures/T_Algiers_GraffitiMural_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_GRAFFITI_2,    new String[]{"textures/T_Algiers_GraffitiStreet2_D.jpg", "textures/T_Algiers_GraffitiStreet2_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_ZELLIGE,       new String[]{"textures/T_Maghrebi_Zellige_Mosque_D.jpg", "textures/T_Maghrebi_Zellige_Mosque_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_CAFE_SHOP,     new String[]{"textures/T_Algiers_Shopfront_Cafe_D.jpg", "textures/T_Algiers_Shopfront_Cafe_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_PLATE_WHITE,   new String[]{"textures/T_Plate_DZ16_Front_White.png", "textures/T_Plate_DZ16_Front_White.jpg"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_PLATE_YELLOW,  new String[]{"textures/T_Plate_DZ16_Rear_Yellow.png", "textures/T_Plate_DZ16_Rear_Yellow.jpg"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_PLATE_TMAX,    new String[]{"textures/T_Plate_TMAX_DZ16_Yellow.png", "textures/T_Plate_TMAX_DZ16_Yellow.jpg"}, 512);
            uploadAssetTexAny(NativeBridge.TEX_TRAVERTINE,    new String[]{"textures/T_Maqam_Travertine_D.jpg", "textures/T_Maqam_Travertine_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_PLAZA_GRANITE, new String[]{"textures/T_Algiers_PlazaGranite_D.jpg", "textures/T_Algiers_PlazaGranite_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_MED_GRASS,     new String[]{"textures/T_Algiers_MedGrass_D.jpg", "textures/T_Algiers_MedGrass_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_LIMESTONE,     new String[]{"textures/T_Algiers_LimestonePlaster_D.jpg", "textures/T_Algiers_LimestonePlaster_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_MASHRABIYA,    new String[]{"textures/T_Algiers_Mashrabiya_D.jpg", "textures/T_Algiers_Mashrabiya_D.png"}, 1024);
            // v3.0.0 Authentic Algerian Street Billboards, N11 Highway Gantry & Embroidered Lacoste Emblem!
            uploadAssetTexAny(NativeBridge.TEX_AD_SODA,       new String[]{"textures/T_Ad_Algiers_Soda_D.jpg", "textures/T_Ad_Algiers_Soda_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_AD_TELECOM,    new String[]{"textures/T_Ad_Algiers_Telecom_D.jpg", "textures/T_Ad_Algiers_Telecom_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_AD_MOBILIS,    new String[]{"textures/T_Ad_Algiers_Mobilis_D.jpg", "textures/T_Ad_Algiers_Mobilis_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_AD_OOREDOO,    new String[]{"textures/T_Ad_Algiers_Ooredoo_D.jpg", "textures/T_Ad_Algiers_Ooredoo_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_SIGN_ROAD,     new String[]{"textures/T_Sign_Algiers_Road_D.jpg", "textures/T_Sign_Algiers_Road_D.png"}, 1024);
            uploadAssetTexAny(NativeBridge.TEX_LACOSTE_LOGO,  new String[]{"textures/T_Lacoste_Logo_D.png", "textures/T_Lacoste_Logo_D.jpg"}, 512);
            lastTimeNs = SystemClock.elapsedRealtimeNanos();
        }

        private void uploadAssetTexAny(int slot, String[] candidates, int maxDim) {
            for (String p : candidates) {
                if (uploadAssetTex(slot, p, maxDim)) return;
            }
        }

        private boolean uploadAssetTex(int slot, String assetPath, int maxDim) {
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
                if (bmp == null) return false;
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
                return true;
            } catch (Throwable ignored) {
                return false;
            }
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
