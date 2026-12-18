// Fixed-timestep accumulator: the heartbeat of deterministic gameplay.
//
// Rendering may run at any rate (30/60/90/120 Hz), but game logic always
// advances in exact 1/60 s steps so physics, cooldowns and lag-compensated
// hit validation behave identically on every device and on the server.

#pragma once

#include <cstdint>

namespace cs {

class FixedTimestep {
public:
    explicit FixedTimestep(double fixedDt = 1.0 / 60.0, int maxStepsPerFrame = 5)
        : fixedDt_(fixedDt), maxStepsPerFrame_(maxStepsPerFrame) {}

    // Feeds real elapsed seconds; returns how many fixed updates to execute.
    int advance(double realDtSeconds) {
        if (realDtSeconds < 0.0) {
            realDtSeconds = 0.0;
        }
        // Clamp after hitches/app switches so we never spiral into death.
        if (realDtSeconds > 0.25) {
            realDtSeconds = 0.25;
        }
        accumulator_ += realDtSeconds;

        int steps = 0;
        while (accumulator_ >= fixedDt_ && steps < maxStepsPerFrame_) {
            accumulator_ -= fixedDt_;
            ++steps;
            ++totalSteps_;
        }
        // If we still owe time after the cap, drop it: better a slow-motion
        // moment than an ever-growing backlog.
        if (steps == maxStepsPerFrame_ && accumulator_ >= fixedDt_) {
            accumulator_ = 0.0;
        }
        return steps;
    }

    // Interpolation factor in [0,1) for smooth rendering between steps.
    double alpha() const { return accumulator_ / fixedDt_; }

    std::uint64_t totalSteps() const { return totalSteps_; }
    double fixedDt() const { return fixedDt_; }
    double elapsedSimulationSeconds() const {
        return static_cast<double>(totalSteps_) * fixedDt_;
    }

private:
    double fixedDt_;
    double accumulator_ = 0.0;
    int maxStepsPerFrame_;
    std::uint64_t totalSteps_ = 0;
};

}  // namespace cs
