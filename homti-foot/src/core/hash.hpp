// Homti Engine — state hashing for determinism tests and replay verification.
// FNV-1a over raw bytes; float bits are hashed directly (no -fast-math, so the
// same build reproduces the same bits — see docs/RISK.md R14).
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace homti::hash {

inline constexpr std::uint64_t kOffsetBasis = 14695981039346656037ULL;
inline constexpr std::uint64_t kPrime = 1099511628211ULL;

constexpr std::uint64_t fnv1a(const void* data,
                              std::size_t len,
                              std::uint64_t seed = kOffsetBasis) {
    std::uint64_t h = seed;
    const auto* p = static_cast<const unsigned char*>(data);
    for (std::size_t i = 0; i < len; ++i) {
        h ^= static_cast<std::uint64_t>(p[i]);
        h *= kPrime;
    }
    return h;
}

/// Streaming hasher (no allocation) for multi-part state hashes.
class Hasher {
public:
    void update(const void* data, std::size_t len) { h_ = fnv1a(data, len, h_); }

    template <typename T>
    void updateValue(const T& v) {
        static_assert(std::is_trivially_copyable_v<T>);
        update(&v, sizeof(T));
    }

    void updateFloat(float v) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &v, sizeof(bits));
        update(&bits, sizeof(bits));
    }

    std::uint64_t value() const { return h_; }

private:
    std::uint64_t h_ = kOffsetBasis;
};

} // namespace homti::hash
