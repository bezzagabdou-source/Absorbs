#include "core/profiler.hpp"

#include <algorithm>
#include <chrono>

namespace homti::profiler {
namespace {

struct Slot {
    float samples[kMaxSamples] = {};
    std::uint32_t count = 0;
    std::uint32_t cursor = 0;
    float sum = 0.0f;
    float maxMs = 0.0f;
};

Slot g_slots[static_cast<int>(Timer::Count)];
std::uint64_t g_frameStartNs = 0;

} // namespace

const char* timerName(Timer t) {
    switch (t) {
        case Timer::Frame:
            return "frame";
        case Timer::Sim:
            return "sim";
        case Timer::Ai:
            return "ai";
        case Timer::Input:
            return "input";
        case Timer::Physics:
            return "physics";
        case Timer::Animation:
            return "animation";
        case Timer::Render:
            return "render";
        case Timer::Ui:
            return "ui";
        case Timer::Audio:
            return "audio";
        case Timer::AssetIo:
            return "asset_io";
        case Timer::Count:
            break;
    }
    return "unknown";
}

std::uint64_t nowNs() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                          std::chrono::steady_clock::now().time_since_epoch())
                                          .count());
}

void record(Timer t, float ms) {
    const int idx = static_cast<int>(t);
    if (idx < 0 || idx >= static_cast<int>(Timer::Count))
        return;
    Slot& s = g_slots[idx];
    if (s.count == kMaxSamples) {
        s.sum -= s.samples[s.cursor];
    } else {
        ++s.count;
    }
    s.samples[s.cursor] = ms;
    s.cursor = (s.cursor + 1) % kMaxSamples;
    s.sum += ms;
    if (ms > s.maxMs)
        s.maxMs = ms;
}

Aggregate snapshot(Timer t) {
    Aggregate a;
    const int idx = static_cast<int>(t);
    if (idx < 0 || idx >= static_cast<int>(Timer::Count))
        return a;
    const Slot& s = g_slots[idx];
    if (s.count == 0)
        return a;

    a.count = s.count;
    a.meanMs = s.sum / static_cast<float>(s.count);
    a.maxMs = s.maxMs;
    a.lastMs = s.samples[(s.cursor + kMaxSamples - 1) % kMaxSamples];

    // p95 over a copy-free partial selection: samples are few (<=600), so a
    // bounded insertion into a small scratch buffer is cheapest.
    float tmp[kMaxSamples];
    const std::uint32_t n = s.count;
    for (std::uint32_t i = 0; i < n; ++i)
        tmp[i] = s.samples[i];
    const std::uint32_t idx95 = static_cast<std::uint32_t>(
        math::clampf(0.95f * static_cast<float>(n - 1), 0.0f, static_cast<float>(n - 1)));
    std::nth_element(tmp, tmp + idx95, tmp + n);
    a.p95Ms = tmp[idx95];
    return a;
}

void beginFrame() {
    g_frameStartNs = nowNs();
}

void reset() {
    for (Slot& s : g_slots) {
        s.count = 0;
        s.cursor = 0;
        s.sum = 0.0f;
        s.maxMs = 0.0f;
    }
    g_frameStartNs = 0;
}

Scope::Scope(Timer t) : timer_(t), startNs_(nowNs()) {}

Scope::~Scope() {
    const auto end = nowNs();
    const float ms = static_cast<float>(end - startNs_) / 1.0e6f;
    record(timer_, ms);
}

} // namespace homti::profiler
