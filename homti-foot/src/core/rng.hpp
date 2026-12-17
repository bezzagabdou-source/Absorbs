// Homti Engine — deterministic RNG.
// PCG32 (O'Neill 2014). One stream per system so AI randomness can never be
// perturbed by presentation-side draws — required for replay determinism
// (docs/DECISIONS.md D-008).
#pragma once

#include <cstdint>

#include "core/math.hpp"

namespace homti::rng {

class Rng {
public:
    Rng() = default;
    explicit Rng(std::uint64_t seed, std::uint64_t stream = 1u) { reseed(seed, stream); }

    void reseed(std::uint64_t seed, std::uint64_t stream = 1u) {
        state_ = 0u;
        inc_ = (stream << 1u) | 1u;
        nextU32();
        state_ += splitmix(seed);
        nextU32();
    }

    std::uint32_t nextU32() {
        const std::uint64_t old = state_;
        state_ = old * 6364136223846793005ULL + inc_;
        const std::uint32_t xorshifted = static_cast<std::uint32_t>(((old >> 18u) ^ old) >> 27u);
        const std::uint32_t rot = static_cast<std::uint32_t>(old >> 59u);
        return (xorshifted >> rot) | (xorshifted << ((~rot + 1u) & 31u));
    }

    /// Uniform in [0, 1).
    float nextFloat() {
        // 24-bit mantissa keeps the result exactly representable
        return static_cast<float>(nextU32() >> 8) * 0x1.0p-24f;
    }

    /// Uniform in [lo, hi).
    float range(float lo, float hi) { return lo + (hi - lo) * nextFloat(); }

    /// Uniform integer in [lo, hi] inclusive.
    std::uint32_t rangeU32(std::uint32_t lo, std::uint32_t hi) {
        if (hi <= lo)
            return lo;
        const std::uint32_t span = hi - lo + 1u;
        return lo + (nextU32() % span);
    }

    /// Standard normal via Box–Muller (one draw per call, no cached pair).
    float gaussian() {
        float u1 = nextFloat();
        if (u1 < 1e-7f)
            u1 = 1e-7f;
        const float u2 = nextFloat();
        return std::sqrt(-2.0f * std::log(u1)) * std::cos(math::kTwoPi * u2);
    }

    /// Gaussian in degrees, used for shot error cones.
    float gaussianDeg(float sigmaDeg) { return gaussian() * sigmaDeg; }

    bool chance(float p) { return nextFloat() < p; }

    std::uint64_t state() const { return state_; }

private:
    static std::uint64_t splitmix(std::uint64_t x) {
        x += 0x9E3779B97F4A7C15ULL;
        x = (x ^ (x >> 30u)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27u)) * 0x94D049BB133111EBULL;
        return x ^ (x >> 31u);
    }

    std::uint64_t state_ = 0u;
    std::uint64_t inc_ = 1u;
};

/// Named streams — order matters for cross-run determinism.
enum class Stream : std::uint64_t {
    Physics = 1,
    Ai = 2,
    Character = 3,
    Match = 4,
    Presentation = 5, // never feeds back into simulation
};

inline Rng makeStream(Stream s, std::uint64_t seed) {
    return Rng(seed, static_cast<std::uint64_t>(s));
}

} // namespace homti::rng
