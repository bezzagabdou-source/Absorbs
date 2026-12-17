// ---------------------------------------------------------------------------
// Process memory reporting for the debug overlay and the frame report.
// Three tiny platform backends plus a safe fallback: an unknown platform
// reports 0 rather than lying or pulling in a heavy dependency.
// ---------------------------------------------------------------------------
#ifndef HOMTI_CORE_MEMORY_HPP
#define HOMTI_CORE_MEMORY_HPP

#include <cstdint>

namespace homti::memory {

/// Resident set size of this process in bytes, 0 when unavailable.
std::uint64_t currentRSSBytes();

/// Peak resident set size in bytes, 0 when unavailable.
std::uint64_t peakRSSBytes();

/// Human readable, one decimal place: "12.4 MB", "812 KB", "0 B".
/// Writes into `out` (at least 24 bytes) and returns `out`.
const char* formatBytes(std::uint64_t bytes, char* out, int outSize);

} // namespace homti::memory

#endif // HOMTI_CORE_MEMORY_HPP
