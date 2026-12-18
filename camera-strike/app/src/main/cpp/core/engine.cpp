#include "core/engine.h"

#include <cstdio>
#include <cstring>

#include "core/log.h"

namespace cs {

namespace {
// Exponential smoothing factor for the FPS readout (higher = snappier).
constexpr double kFpsSmoothing = 0.10;
constexpr double kFallbackDt = 1.0 / 60.0;
}  // namespace

Engine::Engine(int width, int height)
    : width_(width > 0 ? width : 1), height_(height > 0 ? height : 1) {
    state_ = State::kRunning;
    CS_LOGI("Engine created (%dx%d, fixed step %.2f ms)",
            width_, height_, clock_.fixedDt() * 1000.0);
}

void Engine::resize(int width, int height) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (width <= 0 || height <= 0) {
        return;
    }
    if (width == width_ && height == height_) {
        return;
    }
    width_ = width;
    height_ = height;
    CS_LOGI("Engine resized to %dx%d", width_, height_);
}

float Engine::tick(float realDtSeconds) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == State::kShutdown) {
        return 0.0f;
    }
    state_ = State::kRunning;

    double dt = realDtSeconds;
    if (!(dt > 0.0)) {  // covers 0 and NaN defensively
        dt = kFallbackDt;
    }

    // Smoothed FPS for the HUD.
    const double instantaneous = 1.0 / dt;
    fpsEma_ = (fpsEma_ <= 0.0)
                  ? instantaneous
                  : fpsEma_ * (1.0 - kFpsSmoothing) + instantaneous * kFpsSmoothing;

    const int steps = clock_.advance(dt);
    for (int i = 0; i < steps; ++i) {
        fixedUpdate();
    }
    return static_cast<float>(fpsEma_);
}

void Engine::fixedUpdate() {
    // M1: the fixed step already advances the authoritative session clock
    // (used by cooldowns, match timers and lag compensation later on).
    // Gameplay systems land here in M3+.
}

std::string Engine::stateString() const {
    std::lock_guard<std::mutex> lock(mutex_);
    char buffer[160];
    std::snprintf(buffer, sizeof(buffer), "%s | %.1fs sim | %llu ticks | %dx%d",
                  stateName(state_),
                  clock_.elapsedSimulationSeconds(),
                  static_cast<unsigned long long>(clock_.totalSteps()),
                  width_, height_);
    return std::string(buffer);
}

void Engine::shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != State::kShutdown) {
        state_ = State::kShutdown;
        CS_LOGI("Engine shutdown after %llu ticks",
                static_cast<unsigned long long>(clock_.totalSteps()));
    }
}

int Engine::width() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return width_;
}

int Engine::height() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return height_;
}

std::uint64_t Engine::tickCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return clock_.totalSteps();
}

const char* Engine::stateName(State s) {
    switch (s) {
        case State::kBooting: return "BOOTING";
        case State::kRunning: return "RUNNING";
        case State::kShutdown: return "SHUTDOWN";
    }
    return "UNKNOWN";
}

}  // namespace cs
