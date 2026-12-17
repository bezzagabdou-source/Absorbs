#include "core/memory.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(__linux__)
#include <unistd.h>
#elif defined(__APPLE__)
#include <mach/mach.h>
#elif defined(_WIN32)
// clang-format off
// psapi.h requires windows.h first; include sorting would flip these.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
// clang-format on
#endif

namespace homti::memory {
namespace {

#if defined(__linux__)
/// Parse "VmRSS:     12345 kB" out of /proc/self/status. Returns 0 on miss.
std::uint64_t procStatusKB(const char* key) {
    std::FILE* f = std::fopen("/proc/self/status", "r");
    if (f == nullptr)
        return 0u;
    char line[256];
    const std::size_t keyLen = std::strlen(key);
    std::uint64_t kb = 0u;
    while (std::fgets(line, sizeof(line), f) != nullptr) {
        if (std::strncmp(line, key, keyLen) == 0) {
            // "VmRSS:  12345 kB" -> skip the key and the colon
            const char* p = line + keyLen;
            while (*p == ':' || *p == ' ' || *p == '\t')
                ++p;
            kb = std::strtoull(p, nullptr, 10);
            break;
        }
    }
    std::fclose(f);
    return kb;
}
#endif

} // namespace

std::uint64_t currentRSSBytes() {
#if defined(__linux__)
    return procStatusKB("VmRSS") * 1024u;
#elif defined(__APPLE__)
    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(
            mach_task_self(), MACH_TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&info), &count) !=
        KERN_SUCCESS) {
        return 0u;
    }
    return static_cast<std::uint64_t>(info.resident_size);
#elif defined(_WIN32)
    PROCESS_MEMORY_COUNTERS counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)) == 0) {
        return 0u;
    }
    return static_cast<std::uint64_t>(counters.WorkingSetSize);
#else
    return 0u;
#endif
}

std::uint64_t peakRSSBytes() {
#if defined(__linux__)
    return procStatusKB("VmHWM") * 1024u;
#elif defined(__APPLE__)
    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(
            mach_task_self(), MACH_TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&info), &count) !=
        KERN_SUCCESS) {
        return 0u;
    }
    return static_cast<std::uint64_t>(info.resident_size_max);
#elif defined(_WIN32)
    PROCESS_MEMORY_COUNTERS counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)) == 0) {
        return 0u;
    }
    return static_cast<std::uint64_t>(counters.PeakWorkingSetSize);
#else
    return 0u;
#endif
}

const char* formatBytes(std::uint64_t bytes, char* out, int outSize) {
    if (out == nullptr || outSize <= 0)
        return "";
    if (bytes >= (1ull << 20)) {
        std::snprintf(out,
                      static_cast<std::size_t>(outSize),
                      "%.1f MB",
                      static_cast<double>(bytes) / (1024.0 * 1024.0));
    } else if (bytes >= 1024u) {
        std::snprintf(out,
                      static_cast<std::size_t>(outSize),
                      "%llu KB",
                      static_cast<unsigned long long>(bytes / 1024u));
    } else {
        std::snprintf(out,
                      static_cast<std::size_t>(outSize),
                      "%llu B",
                      static_cast<unsigned long long>(bytes));
    }
    return out;
}

} // namespace homti::memory
