// REDER BALL — JNI bridge (Java <-> C++ engine)
#include <jni.h>
#include "reder/engine.h"

extern "C" {

JNIEXPORT jlong JNICALL
Java_com_rederball_game_Engine_nativeCreate(JNIEnv*, jclass) {
    return reinterpret_cast<jlong>(rb_create());
}

JNIEXPORT void JNICALL
Java_com_rederball_game_Engine_nativeDestroy(JNIEnv*, jclass, jlong ctx) {
    rb_destroy(reinterpret_cast<void*>(ctx));
}

JNIEXPORT void JNICALL
Java_com_rederball_game_Engine_nativeReset(JNIEnv*, jclass, jlong ctx, jint a, jint b) {
    rb_reset(reinterpret_cast<void*>(ctx), a, b);
}

JNIEXPORT void JNICALL
Java_com_rederball_game_Engine_nativeStep(JNIEnv*, jclass, jlong ctx, jfloat dt) {
    rb_step(reinterpret_cast<void*>(ctx), dt);
}

JNIEXPORT void JNICALL
Java_com_rederball_game_Engine_nativeSetInput(JNIEnv*, jclass, jlong ctx,
        jfloat mx, jfloat my, jint shoot, jfloat power, jint passBtn,
        jint skillBtn, jint tackleBtn, jint sprintBtn) {
    rb_set_input(reinterpret_cast<void*>(ctx), mx, my, shoot, power,
                 passBtn, skillBtn, tackleBtn, sprintBtn);
}

JNIEXPORT void JNICALL
Java_com_rederball_game_Engine_nativeSetControlled(JNIEnv*, jclass, jlong ctx, jint idx) {
    rb_set_controlled(reinterpret_cast<void*>(ctx), idx);
}

JNIEXPORT jint JNICALL
Java_com_rederball_game_Engine_nativePackSnapshot(JNIEnv* env, jclass, jlong ctx,
                                                  jfloatArray out) {
    jsize cap = env->GetArrayLength(out);
    jfloat* buf = env->GetFloatArrayElements(out, nullptr);
    int need = rb_pack_snapshot(reinterpret_cast<void*>(ctx), buf, cap);
    env->ReleaseFloatArrayElements(out, buf, 0);
    return need;
}

JNIEXPORT jint JNICALL
Java_com_rederball_game_Engine_nativePollEvents(JNIEnv* env, jclass, jlong ctx,
        jintArray types, jintArray teams, jintArray players, jfloatArray powers) {
    jsize cap = env->GetArrayLength(types);
    jint* t = env->GetIntArrayElements(types, nullptr);
    jint* m = env->GetIntArrayElements(teams, nullptr);
    jint* p = env->GetIntArrayElements(players, nullptr);
    jfloat* pw = powers ? env->GetFloatArrayElements(powers, nullptr) : nullptr;
    int n = rb_poll_events(reinterpret_cast<void*>(ctx), t, m, p, pw, cap);
    env->ReleaseIntArrayElements(types, t, 0);
    env->ReleaseIntArrayElements(teams, m, 0);
    env->ReleaseIntArrayElements(players, p, 0);
    if (pw) env->ReleaseFloatArrayElements(powers, pw, 0);
    return n;
}

JNIEXPORT jint JNICALL
Java_com_rederball_game_Engine_nativeState(JNIEnv*, jclass, jlong ctx) {
    return rb_state(reinterpret_cast<void*>(ctx));
}

JNIEXPORT jfloat JNICALL
Java_com_rederball_game_Engine_nativeClock(JNIEnv*, jclass, jlong ctx) {
    return rb_clock(reinterpret_cast<void*>(ctx));
}

JNIEXPORT jstring JNICALL
Java_com_rederball_game_Engine_nativeVersion(JNIEnv* env, jclass) {
    return env->NewStringUTF(rb_version());
}

} // extern "C"
