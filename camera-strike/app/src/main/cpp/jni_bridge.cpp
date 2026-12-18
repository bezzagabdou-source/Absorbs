// JNI bridge: Java com.camerastrike.game.jni.NativeBridge <-> cs::Engine.
//
// Conventions:
//  * The engine pointer travels as jlong; Java treats it as opaque.
//  * All entry points are safe with handle == 0 (post-destroy calls).
//  * No exceptions cross the JNI boundary: anything unexpected is caught,
//    logged and converted into a neutral return value.

#include <jni.h>

#include <new>
#include <string>

#include "core/engine.h"
#include "core/log.h"

namespace {

cs::Engine* engineFrom(jlong handle) {
    return reinterpret_cast<cs::Engine*>(handle);
}

}  // namespace

extern "C" {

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
Java_com_camerastrike_game_jni_NativeBridge_nativeResize(JNIEnv* /*env*/, jclass /*clazz*/,
                                                         jlong handle, jint width, jint height) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->resize(static_cast<int>(width), static_cast<int>(height));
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

JNIEXPORT void JNICALL
Java_com_camerastrike_game_jni_NativeBridge_nativeDestroy(JNIEnv* /*env*/, jclass /*clazz*/,
                                                          jlong handle) {
    if (cs::Engine* engine = engineFrom(handle)) {
        engine->shutdown();
        delete engine;  // NOLINT(cppcoreguidelines-owning-memory) — owner is Java handle
    }
}

}  // extern "C"
