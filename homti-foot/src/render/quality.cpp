#include "render/quality.hpp"

#include <cstring>

#include "core/math.hpp"

namespace homti::render {

const char* tierName(Tier t) {
    switch (t) {
        case Tier::Low:
            return "low";
        case Tier::Medium:
            return "medium";
        case Tier::High:
            return "high";
        case Tier::Count:
            break;
    }
    return "low";
}

Tier tierFromName(const char* name) {
    if (name == nullptr)
        return Tier::Low;
    if (std::strcmp(name, "high") == 0)
        return Tier::High;
    if (std::strcmp(name, "medium") == 0 || std::strcmp(name, "med") == 0) {
        return Tier::Medium;
    }
    return Tier::Low;
}

TierBudget budgetFor(Tier t) {
    switch (t) {
        case Tier::Medium:
            return {250, 300'000, 1024, true, true, 1024.0f, 1000};
        case Tier::High:
            return {400, 600'000, 2048, true, true, 2048.0f, 2000};
        case Tier::Low:
        case Tier::Count:
            break;
    }
    return {150, 150'000, 1024, false, false, 0.0f, 500};
}

Tier detectTier(const DeviceProbe& probe) {
    // Budget devices and weak GPUs are forced to Low regardless of fps.
    if (probe.budgetDevice)
        return Tier::Low;
    if (probe.ramMb > 0 && probe.ramMb < 3000)
        return Tier::Low;
    if (probe.cpuCores > 0 && probe.cpuCores <= 2)
        return Tier::Low;

    if (probe.probeFps >= 55.0f && (probe.ramMb == 0 || probe.ramMb >= 6000)) {
        return Tier::High;
    }
    if (probe.probeFps >= 30.0f)
        return Tier::Medium;
    return Tier::Low;
}

void Governor::reset(Tier initial) {
    state_ = State{};
    state_.tier = initial;
    state_.shadowsEnabled = (initial != Tier::Low);
    state_.postFxEnabled = (initial == Tier::High);
    cursor_ = 0;
    count_ = 0;
    sinceChange_ = 0.0f;
    for (float& s : samples_)
        s = 0.0f;
}

float Governor::averageFrameMs() const {
    if (count_ == 0)
        return 0.0f;
    float sum = 0.0f;
    for (int i = 0; i < count_; ++i)
        sum += samples_[i];
    return sum / static_cast<float>(count_);
}

bool Governor::update(float frameMs, float targetMs) {
    if (!(frameMs > 0.0f))
        return false;
    samples_[cursor_] = frameMs;
    cursor_ = (cursor_ + 1) % kWindow;
    if (count_ < kWindow)
        ++count_;
    sinceChange_ += frameMs * 0.001f;
    if (count_ < kWindow)
        return false; // fill the window first

    const float avg = averageFrameMs();
    const bool over = avg > targetMs * 1.08f;  // >8% over budget
    const bool under = avg < targetMs * 0.70f; // comfortably under budget

    // 2 s above budget → step down; 10 s below → step up (docs/PERF.md §4).
    if (over && sinceChange_ >= 2.0f) {
        stepDown();
        sinceChange_ = 0.0f;
        return true;
    }
    if (under && sinceChange_ >= 10.0f) {
        stepUp();
        sinceChange_ = 0.0f;
        return true;
    }
    return false;
}

void Governor::stepDown() {
    ++state_.stepDowns;
    // 1. resolution  2. shadows  3. post-FX  4. particles  5. tier
    if (state_.resolutionScale > 0.61f) {
        state_.resolutionScale = math::maxf(0.6f, state_.resolutionScale - 0.1f);
        return;
    }
    if (state_.shadowsEnabled) {
        state_.shadowsEnabled = false;
        return;
    }
    if (state_.postFxEnabled) {
        state_.postFxEnabled = false;
        return;
    }
    if (state_.particleDensity > 0.26f) {
        state_.particleDensity = math::maxf(0.25f, state_.particleDensity - 0.25f);
        return;
    }
    if (state_.tier != Tier::Low) {
        state_.tier = static_cast<Tier>(static_cast<int>(state_.tier) - 1);
        const TierBudget b = budgetFor(state_.tier);
        state_.shadowsEnabled = b.realShadows;
        state_.postFxEnabled = b.bloom;
    }
}

void Governor::stepUp() {
    ++state_.stepUps;
    if (state_.tier != Tier::High) {
        state_.tier = static_cast<Tier>(static_cast<int>(state_.tier) + 1);
        const TierBudget b = budgetFor(state_.tier);
        state_.shadowsEnabled = b.realShadows;
        state_.postFxEnabled = b.bloom;
        return;
    }
    if (state_.particleDensity < 1.0f) {
        state_.particleDensity = math::minf(1.0f, state_.particleDensity + 0.25f);
        return;
    }
    if (!state_.postFxEnabled) {
        state_.postFxEnabled = true;
        return;
    }
    if (!state_.shadowsEnabled) {
        state_.shadowsEnabled = true;
        return;
    }
    if (state_.resolutionScale < 1.0f) {
        state_.resolutionScale = math::minf(1.0f, state_.resolutionScale + 0.1f);
    }
}

} // namespace homti::render
