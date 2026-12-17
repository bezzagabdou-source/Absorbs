#include "core/log.hpp"

#include <cstdio>
#include <cstring>

namespace homti::log {
namespace {

constexpr std::uint32_t kRingLines = 128;
constexpr std::uint32_t kRingLineBytes = 1024;
constexpr std::uint32_t kRingBytes = kRingLines * kRingLineBytes;

char g_ring[kRingBytes];
std::uint32_t g_ringHead = 0;  // next write slot
std::uint32_t g_ringCount = 0; // valid lines, <= kRingLines

Level g_level = Level::Info;
bool g_stderrEnabled = true;

const char* levelName(Level l) {
    switch (l) {
        case Level::Trace:
            return "TRACE";
        case Level::Debug:
            return "DEBUG";
        case Level::Info:
            return "INFO ";
        case Level::Warn:
            return "WARN ";
        case Level::Error:
            return "ERROR";
        case Level::Fatal:
            return "FATAL";
    }
    return "?????";
}

void ringPush(const char* line) {
    char* slot = g_ring + (g_ringHead * kRingLineBytes);
    std::snprintf(slot, kRingLineBytes, "%s", line);
    g_ringHead = (g_ringHead + 1) % kRingLines;
    if (g_ringCount < kRingLines)
        ++g_ringCount;
}

} // namespace

void vwrite(Level level, const char* tag, const char* fmt, va_list args) {
    if (static_cast<unsigned>(level) < static_cast<unsigned>(g_level))
        return;

    char msg[512];
    std::vsnprintf(msg, sizeof(msg), fmt, args);

    char line[1024];
    std::snprintf(line, sizeof(line), "[%s] %s: %s", levelName(level), tag, msg);
    ringPush(line);

    if (g_stderrEnabled) {
        std::fprintf(stderr, "%s\n", line);
        if (level == Level::Fatal)
            std::fflush(stderr);
    }
}

void write(Level level, const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vwrite(level, tag, fmt, ap);
    va_end(ap);
}

void setLevel(Level level) {
    g_level = level;
}
Level level() {
    return g_level;
}
void setStderrEnabled(bool enabled) {
    g_stderrEnabled = enabled;
}

std::uint32_t ringCount() {
    return g_ringCount;
}

std::uint32_t ringRead(char* out, std::size_t outBytes, std::uint32_t maxLines) {
    if (out == nullptr || outBytes == 0 || g_ringCount == 0)
        return 0;
    const std::uint32_t n = g_ringCount < maxLines ? g_ringCount : maxLines;
    std::size_t written = 0;
    const std::uint32_t start = (g_ringHead + kRingLines - n) % kRingLines;
    for (std::uint32_t i = 0; i < n; ++i) {
        const char* slot = g_ring + ((start + i) % kRingLines) * kRingLineBytes;
        const std::size_t len = std::strlen(slot);
        if (written + len + 2 > outBytes)
            break;
        std::memcpy(out + written, slot, len);
        written += len;
        out[written++] = '\n';
    }
    if (written < outBytes)
        out[written] = '\0';
    else
        out[outBytes - 1] = '\0';
    return n;
}

void ringClear() {
    g_ringHead = 0;
    g_ringCount = 0;
}

} // namespace homti::log
