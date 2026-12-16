package dz.elbahdja.algiers;

/**
 * Pure Native JNI bridge into C++20 libelbahdja_native.so (OpenGL ES 3.0).
 * Zero WebView, zero JavaScript — ALGER HOMTI v4.0.0 ULTRA.
 */
public final class NativeBridge {

    static {
        System.loadLibrary("elbahdja_native");
    }

    // Texture slots matching TextureSlot enum in NativeEngine.h (32 slots!)
    public static final int TEX_ASPHALT         = 0;
    public static final int TEX_GRAFFITI_1      = 1;
    public static final int TEX_GRAFFITI_2      = 2;
    public static final int TEX_ZELLIGE         = 3;
    public static final int TEX_CAFE_SHOP       = 4;
    public static final int TEX_PLATE_WHITE     = 5;
    public static final int TEX_PLATE_YELLOW    = 6;
    public static final int TEX_PLATE_TMAX      = 7;
    public static final int TEX_TRAVERTINE      = 8;
    public static final int TEX_PLAZA_GRANITE   = 9;
    public static final int TEX_MED_GRASS       = 10;
    public static final int TEX_LIMESTONE       = 11;
    public static final int TEX_MASHRABIYA      = 12;
    public static final int TEX_AD_SODA         = 13;
    public static final int TEX_AD_TELECOM      = 14;
    public static final int TEX_AD_MOBILIS      = 15;
    public static final int TEX_AD_OOREDOO      = 16;
    public static final int TEX_SIGN_ROAD       = 17;
    public static final int TEX_LACOSTE_LOGO    = 18;
    public static final int TEX_HUMAN_FACE      = 19;
    public static final int TEX_LACOSTE_SUIT    = 20;
    public static final int TEX_MOSQUE_CARPET   = 21;
    public static final int TEX_MOSQUE_CALLIG   = 22;
    public static final int TEX_MOSQUE_GLASS    = 23;
    public static final int TEX_WIN_HAUSSMANN   = 24;
    public static final int TEX_WIN_CASBAH      = 25;
    public static final int TEX_WIN_MODERN      = 26;
    public static final int TEX_GRAFFITI_HOMTI  = 27;
    public static final int TEX_GRAFFITI_CASBAH = 28;
    public static final int TEX_TMAX_TFT        = 29;
    public static final int TEX_DGSN_SIGN       = 30;
    public static final int TEX_LOGO_HOMTI      = 31;
    public static final int TEX_BRICK_YAJOUR    = 32;
    public static final int TEX_ROOF_QARMOUD    = 33;
    public static final int TEX_MOSQUE_MIHRAB   = 34;
    public static final int TEX_FACADE_RICH     = 35;
    public static final int TEX_MINARET_SEBKA   = 36;
    public static final int TEX_ALGERIAN_QAMIS  = 37;
    public static final int TEX_CAFE_MURAL      = 38;
    public static final int TEX_CAFE_PAINTING   = 39;
    public static final int TEX_CAFE_MUSICIANS  = 40;
    public static final int TEX_CAFE_FLOOR      = 41;
    public static final int TEX_DZ_COMMUNE_SIGN = 42;
    public static final int TEX_DZ_STOP_SIGN    = 43;
    public static final int TEX_DZ_SIDEWALK     = 44;
    public static final int TEX_DZ_PLASTER      = 45;
    public static final int TEX_LAMA_LACOSTE_BACK = 46;
    // v9.0.0: EL HOUMA REALISM — Flag cloth, Hanout Ammi Omar, photoreal ground/asphalt/wall
    public static final int TEX_ALGERIA_FLAG      = 47;
    public static final int TEX_HANOUT_OMAR       = 48;
    public static final int TEX_GROUND_REAL       = 49;
    public static final int TEX_ASPHALT_CRACKED   = 50;
    public static final int TEX_WALL_STREET       = 51;
    // v12.0.0: Authentic Algerian El Houma shopfront & flyer wall textures
    public static final int TEX_HOUMA_SIGNS_1     = 52;
    public static final int TEX_HOUMA_SIGNS_2     = 53;
    public static final int TEX_CLAY_PLASTER      = 54;
    public static final int TEX_CLUB_MURAL_1      = 55;
    public static final int TEX_CLUB_MURAL_2      = 56;

    public static final int EXT_GLB_COUNT       = 100;
    public static final int HUD_TELEMETRY_SIZE  = 216; // v15.10.0: +8 legendary-batch channels

    // One-shot action IDs matching JniBridge / NativeEngine::TriggerAction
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

    // Live glassmorphic Settings keys matching SettingKey enum in NativeEngine.h
    public static final int SET_QUALITY         = 0;
    public static final int SET_DRAW_DIST       = 1;
    public static final int SET_SHADOW_SIZE     = 2;
    public static final int SET_FOV_DEG         = 3;
    public static final int SET_CAM_SENS        = 4;
    public static final int SET_EXPOSURE        = 5;
    public static final int SET_VIBRANCE        = 6;
    public static final int SET_TIME_PRESET     = 7;
    public static final int SET_WEATHER         = 8;
    public static final int SET_TRAFFIC_DENSITY = 9;
    public static final int SET_NPC_DENSITY     = 10;
    public static final int SET_AUTO_CAM        = 11;
    public static final int SET_LACOSTE_PRESET  = 12;
    public static final int SET_GARAGE_VEHICLE  = 13;
    public static final int SET_TELEPORT_SPOT   = 14;
    public static final int SET_WATER_ULTRA     = 15;
    public static final int SET_USE_EXT_HUMANS  = 16;
    public static final int SET_HERO_STYLE      = 17;
    public static final int SET_NITRO_TRIGGER   = 18;
    public static final int SET_HEADLIGHTS      = 19;
    public static final int SET_POLICE_SIREN    = 20;
    public static final int SET_CAM_VIEW_MODE   = 21;
    public static final int SET_SALAT_SELECT    = 22;
    public static final int SET_SALAT_ACTION    = 23;
    public static final int SET_SALAT_AUTO      = 24;
    public static final int SET_CAFE_SIT        = 25;
    public static final int SET_AI_TRAFFIC_PACE = 26;
    public static final int SET_AI_NPC_PACE     = 27;
    public static final int SET_DEBUG_OVERLAY   = 28;
    public static final int SET_SHOP_BUY        = 29;
    public static final int SET_SAVE_DINAR      = 30;
    public static final int SET_SAVE_MISSION_ID = 31;
    public static final int SET_SAVE_COMPLETED  = 32;
    public static final int SET_SAVE_UPGRADES   = 33;
    public static final int SET_HERO_PHONE_CALL     = 34;
    public static final int SET_AUTO_FPS_GUARD      = 35;
    public static final int SET_MISSION_SELECT      = 36;
    public static final int SET_MISSION_SKIP_PARLEY = 37;
    public static final int SET_SAVE_RESPECT        = 38;
    public static final int SET_CLEAR_WANTED        = 39;
    // v9.0.0: Hanout Ammi Omar interactive purchase, voice dialogue, visual armory & ammo
    public static final int SET_HANOUT_BUY          = 40;
    public static final int SET_HANOUT_EVENT        = 41;
    public static final int SET_EQUIP_WEAPON        = 42;
    public static final int SET_BUY_AMMO            = 43;
    public static final int SET_HERO_COVER          = 44;
    // Phase 9 — new toggleable features (v15.8.0)
    public static final int SET_CAM_SHAKE           = 45;
    public static final int SET_INVERT_PITCH        = 46;
    public static final int SET_FOV_SPEED_BOOST     = 47;
    public static final int SET_AUTO_SPRINT         = 48;
    public static final int SET_RECOIL_CAM          = 49;
    public static final int SET_MOUNT_ANIM          = 50;
    // v15.10.0 — legendary features batch
    public static final int SET_ADHAN_PAUSE         = 51;
    public static final int SET_RAMADAN             = 52;
    public static final int SET_ZAFFA               = 53;
    public static final int SET_ADHAN_HOLD          = 54;
    // v15.11.0 — ULTRA MAX graphics pipeline (GTA6-grade post chain)
    public static final int SET_RENDER_SCALE         = 55; // 0.75 / 1.0 / 1.25 / 1.5
    public static final int SET_POST_BLOOM           = 56;
    public static final int SET_POST_GODRAY          = 57;
    public static final int SET_POST_DOF             = 58;
    public static final int SET_POST_MBLUR           = 59;
    public static final int SET_ULTRA_SHADOWS        = 60; // 1 = 2048x2048 tiles

    // Audio event codes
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
    public static final int AE_VOICE_MEME       = 118;
    public static final int AE_POLICE_ALERT     = 119;
    public static final int AE_POLICE_BUSTED    = 120;
    public static final int AE_POLICE_ESCAPED   = 121;
    public static final int AE_PED_PANIC        = 122;
    public static final int AE_HIT_CONFIRM      = 123;
    public static final int AE_KILL_CONFIRM     = 124;
    // v9.0.0: Physical street SFX (125..135) & offline human-voice Hanout Ammi Omar OGG clips (136..147)
    public static final int AE_SHOP_BELL          = 125;
    public static final int AE_CASH_REGISTER      = 126;
    public static final int AE_SODA_OPEN          = 127;
    public static final int AE_FOOD_CRUNCH        = 128;
    public static final int AE_DODANE_THUMP       = 129;
    public static final int AE_SCOOTER_REV        = 130;
    public static final int AE_FLAG_FLAP          = 131;
    public static final int AE_FOOTSTEP_CONCRETE  = 132;
    public static final int AE_WEAPON_EQUIP       = 133;
    public static final int AE_CAR_DOOR_SLAM      = 134;
    public static final int AE_STREET_CROWD       = 135;
    public static final int AE_HANOUT_LAMA_GREET  = 136;
    public static final int AE_HANOUT_OMAR_GREET  = 137;
    public static final int AE_HANOUT_BUY_DRINK   = 138;
    public static final int AE_HANOUT_BUY_FOOD    = 139;
    public static final int AE_HANOUT_BUY_SNACK   = 140;
    public static final int AE_HANOUT_BUY_CIG     = 141;
    public static final int AE_HANOUT_NO_MONEY    = 142;
    public static final int AE_HANOUT_OMAR_BYE    = 143;
    public static final int AE_HANOUT_LAMA_THANKS = 144;
    public static final int AE_VENDOR_GARANTITA   = 145;
    public static final int AE_HANOUT_BUY_CAFE    = 146;
    public static final int AE_HANOUT_OMAR_GREET2 = 147;
    public static final int AE_MISSION_MEET_BASE  = 200;
    public static final int AE_MISSION_DONE_BASE = 300;

    private NativeBridge() {}

    public static native boolean nativeInitGL();
    public static native void nativeShutdownGL();
    public static native void nativeResize(int width, int height);
    public static native void nativeRenderFrame(float dtSec);
    public static native void nativeUploadTexture(int slot, int width, int height, byte[] rgbaPixels);
    public static native void nativeUploadExternalMesh(
            int slot, float[] pnuVerts, int vertCount, int[] indices, int indexCount,
            byte[] rgbaPixels, int texW, int texH,
            float targetMaxMeters, float yawFixRad,
            float metallic, float roughness, float clearcoat, int flags);
    public static native int nativeGetLoadedExternalMeshCount();
    public static native void nativeSetSetting(int key, float value);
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

    // DZAIR-SHIELD v14.0.0: Authenticated Save, Asset HMAC, Challenge-Response & Deep Scan
    public static native boolean nativeLoadSignedSave(String token, String deviceSalt, int minSeq);
    public static native boolean nativeMigrateLegacySave(int dinar, int respect, int missionId,
                                                         int completed, int upgrades);
    public static native String nativeExportSignedSave(String deviceSalt);
    public static native int nativeGetShieldSaveSeq();
    public static native String nativeGetShieldChallenge();
    public static native boolean nativeSubmitShieldResponse(
            String challenge, int javaFlags, String certSha256, String assetRoot, String macHex);
    public static native boolean nativeVerifyAssetManifest(String canonical, String hmacHex);
    public static native void nativeMarkAssetsVerified(String rootHex);
    public static native void nativeRunDeepSecurityScan();
    public static native String nativeGetShieldSummary();
    public static native String nativeGetShieldAttestationJson();
}
