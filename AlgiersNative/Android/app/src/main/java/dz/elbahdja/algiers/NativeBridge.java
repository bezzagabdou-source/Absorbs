package dz.elbahdja.algiers;

public final class NativeBridge {
    static {
        System.loadLibrary("elbahdja_native");
    }

    // Texture slot constants matching NativeEngine.h (19 HD PBR & real Algerian street slots!)
    public static final int TEX_ASPHALT       = 0;
    public static final int TEX_GRAFFITI_1    = 1;
    public static final int TEX_GRAFFITI_2    = 2;
    public static final int TEX_ZELLIGE       = 3;
    public static final int TEX_CAFE_SHOP     = 4;
    public static final int TEX_PLATE_WHITE   = 5;
    public static final int TEX_PLATE_YELLOW  = 6;
    public static final int TEX_PLATE_TMAX    = 7;
    public static final int TEX_TRAVERTINE    = 8;
    public static final int TEX_PLAZA_GRANITE = 9;
    public static final int TEX_MED_GRASS     = 10;
    public static final int TEX_LIMESTONE     = 11;
    public static final int TEX_MASHRABIYA    = 12;
    public static final int TEX_AD_SODA       = 13;
    public static final int TEX_AD_TELECOM    = 14;
    public static final int TEX_AD_MOBILIS    = 15;
    public static final int TEX_AD_OOREDOO    = 16;
    public static final int TEX_SIGN_ROAD     = 17;
    public static final int TEX_LACOSTE_LOGO  = 18;

    // Action IDs for nativeTriggerAction
    public static final int ACT_MOUNT_TOGGLE  = 1;
    public static final int ACT_SMOKE_TOGGLE  = 2;
    public static final int ACT_SMOKE_PUFF    = 3;
    public static final int ACT_WEAPON_SLOT   = 4;
    public static final int ACT_RELOAD        = 5;
    public static final int ACT_HORN          = 6;
    public static final int ACT_GREET         = 7;
    public static final int ACT_NEXT_VEHICLE  = 8;
    public static final int ACT_NEXT_LACOSTE  = 9;
    public static final int ACT_NEXT_TIME     = 10;
    public static final int ACT_NEXT_DISTRICT = 11;

    // Audio & Voice Event codes matching NativeEngine.h
    public static final int AE_LIGHTER_FLICK    = 1;
    public static final int AE_SMOKE_INHALE     = 2;
    public static final int AE_SMOKE_EXHALE     = 3;
    public static final int AE_KRONDARI_CLICK   = 4;
    public static final int AE_KRONDARI_SLASH   = 5;
    public static final int AE_PISTOL_SHOT      = 6;
    public static final int AE_PISTOL_RELOAD    = 7;
    public static final int AE_CASING_CLINK     = 8;
    public static final int AE_HORN_DZ          = 9;
    public static final int AE_TMAX_BEEP        = 10;
    public static final int AE_CRASH            = 11;
    public static final int AE_TRAFFIC_HONK     = 12;

    public static final int AE_VOICE_START      = 100;
    public static final int AE_VOICE_MAQAM      = 101;
    public static final int AE_VOICE_MOSQUE     = 102;
    public static final int AE_VOICE_CASBAH     = 103;
    public static final int AE_VOICE_CAFE       = 104;
    public static final int AE_VOICE_MOUNT_TMAX = 105;
    public static final int AE_VOICE_WHEELIE    = 106;
    public static final int AE_VOICE_FAST_TMAX  = 107;
    public static final int AE_VOICE_ENTER_CAR  = 108;
    public static final int AE_VOICE_CRASH      = 109;
    public static final int AE_VOICE_SMOKE      = 110;
    public static final int AE_VOICE_EXHALE     = 111;
    public static final int AE_VOICE_KRONDARI   = 112;
    public static final int AE_VOICE_PISTOL     = 113;
    public static final int AE_VOICE_RELOAD     = 114;
    public static final int AE_VOICE_HONK_REACT = 115;
    public static final int AE_VOICE_GREET      = 116;
    public static final int AE_VOICE_HAMMA      = 117;

    public static native boolean nativeInitGL();
    public static native void nativeShutdownGL();
    public static native void nativeResize(int width, int height);
    public static native void nativeRenderFrame(float dtSec);
    public static native void nativeUploadTexture(int slot, int width, int height, byte[] rgbaBytes);
    public static native void nativeSetQuality(int qualityLevel);
    public static native void nativeSetTimeOfDay(int preset);
    public static native void nativeSetPaused(boolean paused);

    public static native void nativeSetMoveStick(float x, float y);
    public static native void nativeSetDrivingControls(float throttle, float brake, float steer,
                                                       boolean handbrake, boolean wheelie);
    public static native void nativeSetHoldFlags(boolean sprint, boolean attack, boolean aim, boolean jump);
    public static native void nativeAddCameraDrag(float dxPixels, float dyPixels);
    public static native void nativeTriggerAction(int actionId, int param);

    public static native int nativeDrainAudioEvents(int[] outBuf);
    public static native int nativeCopyHudTelemetry(float[] outBuf);
    public static native String nativeGetActivePlate();
    public static native String nativeGetActiveVehicleNameAr();
    public static native String nativeGetLastError();

    private NativeBridge() {}
}
