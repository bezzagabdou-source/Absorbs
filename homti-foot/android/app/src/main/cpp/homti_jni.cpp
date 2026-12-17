// ---------------------------------------------------------------------------
// HOMTI FOOT — Android JNI glue.
//
// Deliberately thin: it only marshals primitives across the JNI boundary and
// forwards to the stable C ABI in src/bindings/c_api.h. No game logic lives
// here, so the Java layer and any future shell behave identically.
// ---------------------------------------------------------------------------
#include <jni.h>

#include <cstdint>
#include <vector>

#include "bindings/c_api.h"

namespace {

inline homti_engine* fromHandle(jlong handle) {
    return reinterpret_cast<homti_engine*>(handle);
}

inline jlong toHandle(homti_engine* engine) {
    return reinterpret_cast<jlong>(engine);
}

constexpr jsize kStatCount = 12;

}  // namespace

extern "C" {

// --- lifecycle ---------------------------------------------------------

JNIEXPORT jlong JNICALL Java_com_homti_foot_EngineBridge_nativeCreate(JNIEnv*,
                                                                      jclass,
                                                                      jint width,
                                                                      jint height,
                                                                      jint tier) {
    return toHandle(engine_create(width, height, tier));
}

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeDestroy(JNIEnv*,
                                                                     jclass,
                                                                     jlong handle) {
    engine_destroy(fromHandle(handle));
}

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeResize(JNIEnv*,
                                                                    jclass,
                                                                    jlong handle,
                                                                    jint width,
                                                                    jint height) {
    engine_resize(fromHandle(handle), width, height);
}

// --- frame loop --------------------------------------------------------

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeStep(JNIEnv*,
                                                                  jclass,
                                                                  jlong handle,
                                                                  jdouble frameDt) {
    engine_step(fromHandle(handle), frameDt);
}

// --- input -------------------------------------------------------------

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeTouchDown(JNIEnv*,
                                                                       jclass,
                                                                       jlong handle,
                                                                       jint fingerId,
                                                                       jfloat x,
                                                                       jfloat y) {
    engine_touch_down(fromHandle(handle), fingerId, x, y);
}

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeTouchMove(JNIEnv*,
                                                                       jclass,
                                                                       jlong handle,
                                                                       jint fingerId,
                                                                       jfloat x,
                                                                       jfloat y) {
    engine_touch_move(fromHandle(handle), fingerId, x, y);
}

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeTouchUp(JNIEnv*,
                                                                     jclass,
                                                                     jlong handle,
                                                                     jint fingerId,
                                                                     jfloat x,
                                                                     jfloat y) {
    engine_touch_up(fromHandle(handle), fingerId, x, y);
}

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeKeyDown(JNIEnv*,
                                                                     jclass,
                                                                     jlong handle,
                                                                     jint keycode) {
    engine_key_down(fromHandle(handle), keycode);
}

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeKeyUp(JNIEnv*,
                                                                   jclass,
                                                                   jlong handle,
                                                                   jint keycode) {
    engine_key_up(fromHandle(handle), keycode);
}

// --- configuration -----------------------------------------------------

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeSetTier(JNIEnv*,
                                                                     jclass,
                                                                     jlong handle,
                                                                     jint tier) {
    engine_set_tier(fromHandle(handle), tier);
}

JNIEXPORT jint JNICALL Java_com_homti_foot_EngineBridge_nativeTier(JNIEnv*,
                                                                  jclass,
                                                                  jlong handle) {
    return engine_tier(fromHandle(handle));
}

JNIEXPORT void JNICALL Java_com_homti_foot_EngineBridge_nativeSetOverlay(JNIEnv*,
                                                                        jclass,
                                                                        jlong handle,
                                                                        jint enabled) {
    engine_set_overlay(fromHandle(handle), enabled);
}

// --- reporting ---------------------------------------------------------

JNIEXPORT jdoubleArray JNICALL Java_com_homti_foot_EngineBridge_nativeStats(JNIEnv* env,
                                                                           jclass,
                                                                           jlong handle) {
    homti_frame_report report{};
    if (engine_frame_report(fromHandle(handle), &report) != 0) {
        return env->NewDoubleArray(0);
    }

    // The 64-bit state hash is split across two doubles: each half is at most
    // 32 bits, so both survive the double conversion exactly.
    const jdouble values[kStatCount] = {
        static_cast<jdouble>(report.fps),
        static_cast<jdouble>(report.frame_ms),
        static_cast<jdouble>(report.sim_ms),
        static_cast<jdouble>(report.render_ms),
        static_cast<jdouble>(report.draw_calls),
        static_cast<jdouble>(report.triangles),
        static_cast<jdouble>(report.alive_entities),
        static_cast<jdouble>(report.ball_speed),
        static_cast<jdouble>(report.player_speed),
        static_cast<jdouble>(report.memory_bytes),
        static_cast<jdouble>(report.state_hash >> 32u),
        static_cast<jdouble>(report.state_hash & 0xFFFFFFFFu),
    };

    jdoubleArray array = env->NewDoubleArray(kStatCount);
    if (array == nullptr) {
        return nullptr;
    }
    env->SetDoubleArrayRegion(array, 0, kStatCount, values);
    return array;
}

JNIEXPORT jint JNICALL Java_com_homti_foot_EngineBridge_nativeReadPixels(JNIEnv* env,
                                                                        jclass,
                                                                        jlong handle,
                                                                        jintArray out) {
    homti_engine* engine = fromHandle(handle);
    if (engine == nullptr || out == nullptr) {
        return 0;
    }
    const jsize capacity = env->GetArrayLength(out);
    if (capacity <= 0) {
        return 0;
    }

    std::vector<std::uint32_t> buffer(static_cast<std::size_t>(capacity));
    const int written =
        engine_read_pixels(engine, buffer.data(), static_cast<int>(capacity) * 4);
    if (written <= 0) {
        return 0;
    }
    env->SetIntArrayRegion(out, 0, written / 4,
                           reinterpret_cast<const jint*>(buffer.data()));
    return written;
}

}  // extern "C"
