// Homti Engine — profiler.
// Fixed-capacity scoped timers. Every timer record is a POD written into a
// pre-allocated array: no heap allocation, no strings built per frame. The debug
// overlay and `--bench` read the aggregates.
#pragma once

#include <cstdint>

#include "core/math.hpp"

namespace homti::profiler {

inline constexpr int kMaxTimers = 64;
inline constexpr int kMaxSamples = 600;  // 10 s at 60 Hz

enum class Timer : std::uint8_t {
    Frame = 0,
    Sim,
    Ai,
    Input,
    Physics,
    Animation,
    Render,
    Ui,
    Audio,
    AssetIo,
    Count,
};

const char* timerName(Timer t);

struct Aggregate {
    float meanMs = 0.0f;
    float p95Ms = 0.0f;
    float maxMs = 0.0f;
    float lastMs = 0.0f;
    std::uint32_t count = 0;
};

class Scope {
public:
    explicit Scope(Timer t);
    ~Scope();

    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

private:
    Timer timer_;
    std::uint64_t startNs_ = 0;
};

void beginFrame();
void record(Timer t, float ms);
Aggregate snapshot(Timer t);
void reset();

/// Monotonic nanoseconds since an arbitrary epoch (steady clock).
std::uint64_t nowNs();

}  // namespace homti::profiler

#define HOMTI_SCOPE(t) ::homti::profiler::Scope HOMTI_UNIQUE_JOIN(homti_scope_, __LINE__)(t)
#define HOMTI_UNIQUE_JOIN2(a, b) a##b
#define HOMTI_UNIQUE_JOIN(a, b) HOMTI_UNIQUE_JOIN2(a, b)
