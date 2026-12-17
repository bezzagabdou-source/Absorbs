// Homti Engine — quality tiers and the dynamic governor.
// Low / Medium / High are detected once at startup from a short benchmark and
// then adjusted at runtime by the governor (docs/PERF.md §4).
#pragma once

#include <cstdint>

namespace homti::render {

enum class Tier : std::uint8_t { Low = 0, Medium, High, Count };

const char* tierName(Tier t);
Tier tierFromName(const char* name);  // returns Low when unknown

/// Hard budgets per tier (docs/PERF.md §1) — asserted in debug builds.
struct TierBudget {
    int maxDrawCalls;
    int maxTriangles;
    int maxTexturePx;
    bool realShadows;
    bool bloom;
    float shadowMapSize;
    int maxParticles;
};

TierBudget budgetFor(Tier t);

/// Results of the startup benchmark (frames measured while loading a probe
/// scene) — used to pick the initial tier.
struct DeviceProbe {
    /// Frames per second observed during the 0.5 s probe at 720p.
    float probeFps = 60.0f;
    /// Reported by the platform: total RAM in MB (0 = unknown).
    int ramMb = 0;
    /// Reported by the platform: logical CPU cores (0 = unknown).
    int cpuCores = 0;
    /// Android GL/Vulkan renderer string hash (0 = unknown).
    std::uint32_t rendererHash = 0;
    /// True when the platform flagged a low-power / budget device.
    bool budgetDevice = false;
};

Tier detectTier(const DeviceProbe& probe);

/// Frame-time governor: keeps the frame budget by stepping resolution first,
/// then shadows, then post-FX, then particles (docs/PERF.md §4).
class Governor {
public:
    struct State {
        Tier tier = Tier::Low;
        float resolutionScale = 1.0f;   // 0.6 .. 1.0
        bool shadowsEnabled = false;
        bool postFxEnabled = false;
        float particleDensity = 1.0f;   // 0.25 .. 1.0
        int stepDowns = 0;
        int stepUps = 0;
    };

    void reset(Tier initial);
    /// Feed the measured frame time (ms). `targetMs` is 33.3 for 30 fps,
    /// 16.6 for 60 fps. Returns true if the state changed.
    bool update(float frameMs, float targetMs);

    const State& state() const { return state_; }
    /// Average frame time over the window (ms), 0 when no samples yet.
    float averageFrameMs() const;

private:
    static constexpr int kWindow = 60;
    float samples_[kWindow] = {};
    int cursor_ = 0;
    int count_ = 0;
    float sinceChange_ = 0.0f;   // seconds since last step, avoids oscillation
    State state_{};

    void stepDown();
    void stepUp();
};

}  // namespace homti::render
