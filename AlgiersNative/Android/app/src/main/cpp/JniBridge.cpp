#include "NativeEngine.h"

#if defined(__ANDROID__)
#include <jni.h>
#include <memory>

namespace
{
std::unique_ptr<ElBahdja::Android::NativeEngine> gEngine;

ElBahdja::Android::NativeEngine& Engine()
{
    if (!gEngine)
    {
        gEngine = std::make_unique<ElBahdja::Android::NativeEngine>();
    }
    return *gEngine;
}
} // namespace

extern "C"
{

JNIEXPORT jboolean JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeInitGL(JNIEnv*, jclass)
{
    return Engine().InitGL() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeShutdownGL(JNIEnv*, jclass)
{
    if (gEngine) gEngine->ShutdownGL();
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeResize(JNIEnv*, jclass, jint w, jint h)
{
    Engine().Resize(w, h);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeRenderFrame(JNIEnv*, jclass, jfloat dtSec)
{
    Engine().RenderFrame(dtSec);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeUploadTexture(JNIEnv* env, jclass,
                                                          jint slot, jint w, jint h, jbyteArray rgbaBytes)
{
    if (!rgbaBytes || w <= 0 || h <= 0) return;
    const int64_t need = static_cast<int64_t>(w) * static_cast<int64_t>(h) * 4;
    if (env->GetArrayLength(rgbaBytes) < need) return;
    jbyte* ptr = env->GetByteArrayElements(rgbaBytes, nullptr);
    if (ptr)
    {
        Engine().UploadTextureRGBA(slot, w, h, reinterpret_cast<const uint8_t*>(ptr));
        env->ReleaseByteArrayElements(rgbaBytes, ptr, JNI_ABORT);
    }
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSetQuality(JNIEnv*, jclass, jint q)
{
    Engine().SetQuality(q);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSetTimeOfDay(JNIEnv*, jclass, jint preset)
{
    Engine().SetTimeOfDay(preset);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSetPaused(JNIEnv*, jclass, jboolean paused)
{
    Engine().SetPaused(paused == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSetCustomWaypoint(JNIEnv*, jclass, jfloat x, jfloat z, jboolean enabled)
{
    Engine().SetCustomWaypoint(x, z, enabled == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSetMoveStick(JNIEnv*, jclass, jfloat x, jfloat y)
{
    Engine().SetMoveStick(x, y);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSetDrivingControls(JNIEnv*, jclass,
                                                               jfloat throttle, jfloat brake, jfloat steer,
                                                               jboolean handbrake, jboolean wheelie)
{
    Engine().SetDrivingControls(throttle, brake, steer, handbrake == JNI_TRUE, wheelie == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSetHoldFlags(JNIEnv*, jclass,
                                                         jboolean sprint, jboolean attack,
                                                         jboolean aim, jboolean jump)
{
    Engine().SetHoldFlags(sprint == JNI_TRUE, attack == JNI_TRUE, aim == JNI_TRUE, jump == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeAddCameraDrag(JNIEnv*, jclass, jfloat dx, jfloat dy)
{
    Engine().AddCameraDrag(dx, dy);
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeTriggerAction(JNIEnv*, jclass, jint actionId, jint param)
{
    Engine().TriggerAction(actionId, param);
}

JNIEXPORT jint JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeDrainAudioEvents(JNIEnv* env, jclass, jintArray outArr)
{
    if (!outArr) return 0;
    const jsize len = env->GetArrayLength(outArr);
    jint* ptr = env->GetIntArrayElements(outArr, nullptr);
    if (!ptr) return 0;
    const int count = Engine().DrainAudioEvents(reinterpret_cast<int*>(ptr), static_cast<int>(len));
    env->ReleaseIntArrayElements(outArr, ptr, 0);
    return count;
}

JNIEXPORT jint JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeCopyHudTelemetry(JNIEnv* env, jclass, jfloatArray outArr)
{
    if (!outArr) return 0;
    const jsize len = env->GetArrayLength(outArr);
    jfloat* ptr = env->GetFloatArrayElements(outArr, nullptr);
    if (!ptr) return 0;
    const int count = Engine().CopyHudTelemetry(ptr, static_cast<int>(len));
    env->ReleaseFloatArrayElements(outArr, ptr, 0);
    return count;
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetActivePlate(JNIEnv* env, jclass)
{
    const std::string s = Engine().GetActivePlateString();
    return env->NewStringUTF(s.c_str());
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetActiveVehicleNameAr(JNIEnv* env, jclass)
{
    const std::string s = Engine().GetActiveVehicleNameAr();
    return env->NewStringUTF(s.c_str());
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetLastError(JNIEnv* env, jclass)
{
    const std::string s = Engine().GetLastInitError();
    return env->NewStringUTF(s.c_str());
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetGlRendererInfo(JNIEnv* env, jclass)
{
    const std::string s = Engine().GetGlRenderer();
    return env->NewStringUTF(s.c_str());
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetGlVendorInfo(JNIEnv* env, jclass)
{
    const std::string s = Engine().GetGlVendor();
    return env->NewStringUTF(s.c_str());
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeUploadExternalMesh(
    JNIEnv* env, jclass, jint slot,
    jfloatArray pnuVerts, jint vertCount,
    jintArray indices, jint indexCount,
    jbyteArray rgbaPixels, jint texW, jint texH,
    jfloat targetMaxMeters, jfloat yawFixRad,
    jfloat metallic, jfloat roughness, jfloat clearcoat, jint flags)
{
    if (!pnuVerts || !indices || vertCount <= 0 || indexCount <= 0) return;
    jfloat* vPtr = env->GetFloatArrayElements(pnuVerts, nullptr);
    jint* iPtr = env->GetIntArrayElements(indices, nullptr);
    jbyte* tPtr = (rgbaPixels && texW > 0 && texH > 0)
                      ? env->GetByteArrayElements(rgbaPixels, nullptr)
                      : nullptr;
    if (vPtr && iPtr)
    {
        Engine().UploadExternalMesh(
            static_cast<int>(slot),
            reinterpret_cast<const float*>(vPtr), static_cast<int>(vertCount),
            reinterpret_cast<const uint32_t*>(iPtr), static_cast<int>(indexCount),
            reinterpret_cast<const uint8_t*>(tPtr), static_cast<int>(texW), static_cast<int>(texH),
            static_cast<float>(targetMaxMeters), static_cast<float>(yawFixRad),
            static_cast<float>(metallic), static_cast<float>(roughness),
            static_cast<float>(clearcoat), static_cast<int>(flags));
    }
    if (tPtr) env->ReleaseByteArrayElements(rgbaPixels, tPtr, JNI_ABORT);
    if (iPtr) env->ReleaseIntArrayElements(indices, iPtr, JNI_ABORT);
    if (vPtr) env->ReleaseFloatArrayElements(pnuVerts, vPtr, JNI_ABORT);
}

JNIEXPORT jint JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetLoadedExternalMeshCount(JNIEnv*, jclass)
{
    return static_cast<jint>(Engine().GetLoadedExternalMeshCount());
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSetSetting(JNIEnv*, jclass, jint key, jfloat value)
{
    Engine().SetGraphicsSetting(static_cast<int>(key), static_cast<float>(value));
}

// ---- DZAIR-SHIELD v14.0.0 JNI Security & Authenticated Save Endpoints ----
static std::string JStrToStd(JNIEnv* env, jstring js)
{
    if (!js) return {};
    const char* c = env->GetStringUTFChars(js, nullptr);
    if (!c) return {};
    std::string out(c);
    env->ReleaseStringUTFChars(js, c);
    return out;
}

JNIEXPORT jboolean JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeLoadSignedSave(JNIEnv* env, jclass,
                                                           jstring token, jstring deviceSalt, jint minSeq)
{
    const bool ok = Engine().LoadSignedSave(
        JStrToStd(env, token), JStrToStd(env, deviceSalt),
        minSeq > 0 ? static_cast<uint32_t>(minSeq) : 0u);
    return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeMigrateLegacySave(JNIEnv*, jclass,
                                                              jint dinar, jint respect, jint missionId,
                                                              jint completed, jint upgrades)
{
    return Engine().MigrateLegacySaveOnce(
        static_cast<int>(dinar), static_cast<int>(respect), static_cast<int>(missionId),
        static_cast<int>(completed), static_cast<int>(upgrades)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeExportSignedSave(JNIEnv* env, jclass, jstring deviceSalt)
{
    const std::string blob = Engine().ExportSignedSave(JStrToStd(env, deviceSalt));
    return env->NewStringUTF(blob.c_str());
}

JNIEXPORT jint JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetShieldSaveSeq(JNIEnv*, jclass)
{
    return static_cast<jint>(Engine().GetShieldSaveSeq());
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetShieldChallenge(JNIEnv* env, jclass)
{
    const std::string ch = Engine().GetShieldChallenge();
    return env->NewStringUTF(ch.c_str());
}

JNIEXPORT jboolean JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeSubmitShieldResponse(
    JNIEnv* env, jclass, jstring challenge, jint javaFlags,
    jstring certSha256, jstring assetRoot, jstring macHex)
{
    const void* jniTbl = reinterpret_cast<const void*>(env->functions);
    const bool ok = Engine().SubmitShieldResponse(
        JStrToStd(env, challenge), static_cast<uint32_t>(javaFlags),
        JStrToStd(env, certSha256), JStrToStd(env, assetRoot),
        JStrToStd(env, macHex), jniTbl);
    return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeVerifyAssetManifest(JNIEnv* env, jclass,
                                                                jstring canonical, jstring hmacHex)
{
    return Engine().VerifyAssetManifest(JStrToStd(env, canonical), JStrToStd(env, hmacHex))
           ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeMarkAssetsVerified(JNIEnv* env, jclass, jstring rootHex)
{
    Engine().MarkAssetsVerified(JStrToStd(env, rootHex));
}

JNIEXPORT void JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeRunDeepSecurityScan(JNIEnv* env, jclass)
{
    Engine().RunDeepSecurityScan(reinterpret_cast<const void*>(env->functions));
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetShieldSummary(JNIEnv* env, jclass)
{
    const std::string s = Engine().GetShieldSummary();
    return env->NewStringUTF(s.c_str());
}

JNIEXPORT jstring JNICALL
Java_dz_elbahdja_algiers_NativeBridge_nativeGetShieldAttestationJson(JNIEnv* env, jclass)
{
    const std::string s = Engine().GetShieldAttestationJson();
    return env->NewStringUTF(s.c_str());
}

} // extern "C"
#endif
