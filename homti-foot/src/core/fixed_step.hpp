// Homti Engine — fixed timestep with render interpolation.
// The simulation always advances in whole 1/60 s ticks (determinism, replays,
// tests). The renderer interpolates by `alpha` between the previous and current
// state. A spiral-of-death guard caps catch-up work per frame and counts the
// dropped time instead of trying to repay an unbounded debt.
#pragma once

#include <cstdint>

#include "core/math.hpp"

namespace homti::core {

struct FixedStepConfig {
    double tickHz = 60.0;
    /// Hard cap on the frame delta accepted from the platform (seconds).
    double maxFrameDt = 0.25;
    /// Maximum simulation steps executed in a single frame.
    int maxStepsPerFrame = 4;
};

struct FixedStepStats {
    std::uint64_t totalTicks = 0;
    std::uint64_t totalSteps = 0;
    /// Ticks that were merged away because maxStepsPerFrame was hit.
    std::uint64_t droppedTicks = 0;
    /// Times the accumulator was clamped by maxFrameDt.
    std::uint64_t clampedFrames = 0;
};

class FixedStep {
public:
    explicit FixedStep(FixedStepConfig cfg = {}) : cfg_(cfg) {
        tickDt_ = 1.0 / cfg_.tickHz;
    }

    /// Feed a frame delta; `step()` is invoked 0..maxStepsPerFrame times.
    /// Returns the number of steps executed; `alpha()` is valid afterwards.
    template <typename StepFn>
    int advance(double frameDt, StepFn&& step) {
        if (!(frameDt > 0.0) || frameDt != frameDt) {  // NaN/negative guard
            frameDt = 0.0;
        }
        if (frameDt > cfg_.maxFrameDt) {
            frameDt = cfg_.maxFrameDt;
            ++stats_.clampedFrames;
        }
        accumulator_ += frameDt;

        int steps = 0;
        while (accumulator_ >= tickDt_ && steps < cfg_.maxStepsPerFrame) {
            step(tickDt_);
            accumulator_ -= tickDt_;
            ++steps;
            ++stats_.totalTicks;
        }
        if (accumulator_ >= tickDt_) {
            // Out of budget: drop the debt so the game never enters a death
            // spiral. The dropped time is reported, never silently repaid.
            const auto dropped =
                static_cast<std::uint64_t>(accumulator_ / tickDt_);
            stats_.droppedTicks += dropped;
            accumulator_ -= static_cast<double>(dropped) * tickDt_;
            if (accumulator_ >= tickDt_) accumulator_ = 0.0;
        }
        stats_.totalSteps += static_cast<std::uint64_t>(steps);
        return steps;
    }

    /// Interpolation factor in [0, 1) between previous and current tick.
    float alpha() const {
        return static_cast<float>(accumulator_ / tickDt_);
    }

    double tickDt() const { return tickDt_; }
    double tickHz() const { return cfg_.tickHz; }
    const FixedStepStats& stats() const { return stats_; }
    FixedStepStats& stats() { return stats_; }

    void reset() {
        accumulator_ = 0.0;
        stats_ = {};
    }

private:
    FixedStepConfig cfg_{};
    double tickDt_ = 1.0 / 60.0;
    double accumulator_ = 0.0;
    FixedStepStats stats_{};
};

}  // namespace homti::core
