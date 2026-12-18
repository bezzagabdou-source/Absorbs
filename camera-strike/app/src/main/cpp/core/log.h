// Camera Strike — logging helpers.
// Thin wrapper over android/log.h with a host (non-Android) fallback so the
// core can also be compiled by desktop unit tests (GoogleTest, M7).

#pragma once

#ifdef __ANDROID__
#include <android/log.h>
#define CS_LOG_TAG "CameraStrike"
#define CS_LOGI(...) __android_log_print(ANDROID_LOG_INFO, CS_LOG_TAG, __VA_ARGS__)
#define CS_LOGW(...) __android_log_print(ANDROID_LOG_WARN, CS_LOG_TAG, __VA_ARGS__)
#define CS_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, CS_LOG_TAG, __VA_ARGS__)
#else
#include <cstdio>
#define CS_LOGI(...) std::fprintf(stderr, "[I] " __VA_ARGS__)
#define CS_LOGW(...) std::fprintf(stderr, "[W] " __VA_ARGS__)
#define CS_LOGE(...) std::fprintf(stderr, "[E] " __VA_ARGS__)
#endif
