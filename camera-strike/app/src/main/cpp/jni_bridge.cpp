// JNI bridge: Java com.camerastrike.game.jni.NativeBridge <-> cs::Engine.
//
// Conventions:
//  * The engine pointer travels as jlong; Java treats it as opaque.
//  * All entry points are safe with handle == 0 (post-destroy calls).
//  * No exceptions cross the JNI boundary: anything unexpected is caught,
//    logged and converted into a neutral return value.
//  * Surface / sensor / input calls may arrive on the UI thread — the
//    engine forwards them into thread-safe queues consumed by the game
//    thread inside nativeTick.

#include <jni.h>

#include <android/native_window.h>
#include <android/native_window_jni.h>

#include <new>
#include <string>

#include "core/engine.h"
#include "core/log.h"
#include "game/weapons.h"

namespace {

cs::Engine* engineFrom(jlong handle) {
    return reinterpret_cast<cs::Engine*>(handle);
}

}  // namespace

extern "C" {

// ---------------------------------------------------------------- lifecycle

JNIEXPORT jlong JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeCreate(JNIEnv* /*env*/, jclass /*clazz*/,
                                                         jint width, jint height) {
    try {
        auto* engine = new cs::Engine(static_cast<int>(width), static_cast<int>(height));
        return reinterpret_cast<jlong>(engine);
    } catch (const std::bad_alloc& e) {
        CS_LOGE("Engine allocation failed: %s", e.what());
        return 0;
    } catch (...) {
        CS_LOGE("Engine creation failed with an unknown error");
        return 0;
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeDestroy(JNIEnv* /*env*/, jclass /*clazz*/,
                                                          jlong handle) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->shutdown();
        delete engine;  // NOLINT(cppcoreguidelines-owning-memory) — owner is Java handle
    }
}

JNIEXPORT jfloat JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeTick(JNIEnv* /*env*/, jclass /*clazz*/,
                                                       jlong handle, jfloat dtSeconds) {
    if (cs::Engine* engine = engineFrom(handle)) {
        return engine->tick(static_cast<float>(dtSeconds));
    }
    return 0.0f;
}

JNIEXPORT jstring JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeState(JNIEnv* env, jclass /*clazz*/,
                                                        jlong handle) {
    if (cs::Engine* engine = engineFrom(handle)) {
        const std::string state = engine->stateString();
        return env->NewStringUTF(state.c_str());
    }
    return env->NewStringUTF("NO_ENGINE");
}

// ------------------------------------------------------------------ surface

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeSurfaceCreated(
        JNIEnv* env, jclass /*clazz*/, jlong handle, jobject surface) {
    cs::Engine* engine = engineFrom(handle);
    if (!engine || !surface) {
        return;
    }
    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (window) {
        engine->surfaceCreated(window);   // engine takes ownership (+1 ref)
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeSurfaceChanged(
        JNIEnv* env, jclass /*clazz*/, jlong handle, jobject surface,
        jint width, jint height) {
    cs::Engine* engine = engineFrom(handle);
    if (!engine || !surface) {
        return;
    }
    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (window) {
        engine->surfaceChanged(window, static_cast<int>(width),
                               static_cast<int>(height));  // ownership +1
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeSurfaceDestroyed(
        JNIEnv* /*env*/, jclass /*clazz*/, jlong handle) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->surfaceDestroyed();
    }
}

// -------------------------------------------------------------------- input

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeResize(JNIEnv* /*env*/, jclass /*clazz*/,
                                                         jlong handle, jint width,
                                                         jint height) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->resize(static_cast<int>(width), static_cast<int>(height));
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeSetSensor(JNIEnv* /*env*/,
                                                            jclass /*clazz*/,
                                                            jlong handle,
                                                            jfloat azimuth,
                                                            jfloat pitch) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->setSensor(static_cast<float>(azimuth), static_cast<float>(pitch));
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeSetTrigger(JNIEnv* /*env*/,
                                                             jclass /*clazz*/,
                                                             jlong handle,
                                                             jboolean down) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->setTrigger(down == JNI_TRUE);
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeSetAds(JNIEnv* /*env*/, jclass /*clazz*/,
                                                         jlong handle, jboolean down) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->setAds(down == JNI_TRUE);
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeReload(JNIEnv* /*env*/, jclass /*clazz*/,
                                                         jlong handle) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->requestReload();
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeSelectWeapon(JNIEnv* /*env*/,
                                                               jclass /*clazz*/,
                                                               jlong handle,
                                                               jint index) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->selectWeapon(static_cast<int>(index));
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeSetAmbient(JNIEnv* /*env*/,
                                                             jclass /*clazz*/,
                                                             jlong handle,
                                                             jfloat luma) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->setAmbientLuma(static_cast<float>(luma));
    }
}

// ------------------------------------------------------------------ assets

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeQueueWeapon(JNIEnv* env,
                                                              jclass /*clazz*/,
                                                              jlong handle,
                                                              jint index,
                                                              jbyteArray data) {
    cs::Engine* engine = engineFrom(handle);
    if (!engine || !data) {
        return;
    }
    const jsize len = env->GetArrayLength(data);
    if (len <= 0) {
        return;
    }
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) {
        return;
    }
    const bool ok = engine->loadWeapon(static_cast<int>(index),
                                       reinterpret_cast<const uint8_t*>(bytes),
                                       static_cast<uint32_t>(len));
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (!ok) {
        CS_LOGE("loadWeapon(%d) failed (%d bytes)", static_cast<int>(index),
                static_cast<int>(len));
    }
}

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeQueueTarget(JNIEnv* env,
                                                              jclass /*clazz*/,
                                                              jlong handle,
                                                              jbyteArray data) {
    cs::Engine* engine = engineFrom(handle);
    if (!engine || !data) {
        return;
    }
    const jsize len = env->GetArrayLength(data);
    if (len <= 0) {
        return;
    }
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) {
        return;
    }
    const bool ok = engine->loadTarget(reinterpret_cast<const uint8_t*>(bytes),
                                       static_cast<uint32_t>(len));
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (!ok) {
        CS_LOGE("loadTarget failed (%d bytes)", static_cast<int>(len));
    }
}

// --------------------------------------------------------------- snapshots

JNIEXPORT jint JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeConsumeHud(JNIEnv* env,
                                                             jclass /*clazz*/,
                                                             jlong handle,
                                                             jintArray out) {
    cs::Engine* engine = engineFrom(handle);
    if (!engine || !out) {
        return 0;
    }
    if (env->GetArrayLength(out) < cs::kHudFloats) {
        return 0;
    }
    jint buf[cs::kHudFloats];
    engine->consumeHud(buf);
    env->SetIntArrayRegion(out, 0, cs::kHudFloats, buf);
    return 1;
}

JNIEXPORT jint JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeConsumeFx(JNIEnv* env,
                                                            jclass /*clazz*/,
                                                            jlong handle,
                                                            jfloatArray out) {
    cs::Engine* engine = engineFrom(handle);
    if (!engine || !out) {
        return 0;
    }
    if (env->GetArrayLength(out) < cs::kFxFloats) {
        return 0;
    }
    jfloat buf[cs::kFxFloats];
    engine->consumeFx(buf);
    env->SetFloatArrayRegion(out, 0, cs::kFxFloats, buf);
    return 1;
}

// ------------------------------------------------------------ weapon stats

JNIEXPORT jint JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeWeaponCount(JNIEnv* /*env*/,
                                                              jclass /*clazz*/) {
    int count = 0;
    cs::weaponTable(&count);
    return count;
}

JNIEXPORT jstring JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeWeaponId(JNIEnv* env, jclass /*clazz*/,
                                                           jint index) {
    int count = 0;
    const cs::WeaponDef* table = cs::weaponTable(&count);
    if (index < 0 || index >= count) {
        return env->NewStringUTF("");
    }
    return env->NewStringUTF(table[index].id);
}

JNIEXPORT jfloatArray JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeWeaponStats(JNIEnv* env,
                                                              jclass /*clazz*/,
                                                              jint index) {
    int count = 0;
    const cs::WeaponDef* table = cs::weaponTable(&count);
    float stats[4] = {0.f, 0.f, 0.f, 0.f};
    if (index >= 0 && index < count) {
        stats[0] = table[index].damage;
        stats[1] = static_cast<float>(table[index].rpm);
        stats[2] = static_cast<float>(table[index].magSize);
        stats[3] = table[index].spreadDeg;
    }
    jfloatArray result = env->NewFloatArray(4);
    if (result) {
        env->SetFloatArrayRegion(result, 0, 4, stats);
    }
    return result;
}

}  // extern "C"
