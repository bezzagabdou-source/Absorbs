// The platform-independent game engine (M1: boot, session clock, stats).
// From M2 on this grows the weapon view-model, recoil patterns and FX state;
// from M4 it also hosts the authoritative-side prediction/reconciliation
// hooks. Rendering itself lives in render/ and talks to Filament.

#pragma once

#include <cstdint>
#include <mutex>
#include <string>

#include "fixed_timestep.h"

namespace cs {

class Engine {
public:
    Engine(int width, int height);
    ~Engine() = default;

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // Surface size changed (safe from any thread).
    void resize(int width, int height);

    // Advances by real elapsed seconds. Called only from the game thread;
    // the mutex exists for resize/state queries from other threads.
    // Returns a smoothed FPS estimate for the HUD.
    float tick(float realDtSeconds);

    // Human-readable state line for debugging, e.g.
    // "RUNNING | 12.3s sim | 740 ticks | 1080x2340".
    std::string stateString() const;

    void shutdown();

    int width() const;
    int height() const;
    std::uint64_t tickCount() const;

private:
    // One fixed 1/60 s update of pure gameplay state.
    void fixedUpdate();

    enum class State {
        kBooting,
        kRunning,
        kShutdown,
    };

    static const char* stateName(State s);

    mutable std::mutex mutex_;
    FixedTimestep clock_;

    State state_ = State::kBooting;
    int width_;
    int height_;
    double fpsEma_ = 0.0;
};

}  // namespace cs
