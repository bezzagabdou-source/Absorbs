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

} // extern "C"
#endif
