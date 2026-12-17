// Homti Engine — logging.
// Leveled, allocation-light logger with a fixed ring buffer so the debug overlay
// and crash reports can show the last N lines without touching the filesystem.
#pragma once

#include <cstdarg>
#include <cstddef>
#include <cstdint>

namespace homti::log {

enum class Level : std::uint8_t { Trace = 0, Debug, Info, Warn, Error, Fatal };

/// Format into the ring buffer and (unless silenced) write to stderr.
void write(Level level, const char* tag, const char* fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 3, 4)))
#endif
    ;

void vwrite(Level level, const char* tag, const char* fmt, va_list args);

inline void trace(const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vwrite(Level::Trace, tag, fmt, ap);
    va_end(ap);
}
inline void debug(const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vwrite(Level::Debug, tag, fmt, ap);
    va_end(ap);
}
inline void info(const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vwrite(Level::Info, tag, fmt, ap);
    va_end(ap);
}
inline void warn(const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vwrite(Level::Warn, tag, fmt, ap);
    va_end(ap);
}
inline void error(const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vwrite(Level::Error, tag, fmt, ap);
    va_end(ap);
}
inline void fatal(const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vwrite(Level::Fatal, tag, fmt, ap);
    va_end(ap);
}

void setLevel(Level level);
Level level();

/// When true, nothing is written to stderr (the ring buffer still fills).
void setStderrEnabled(bool enabled);

/// Number of entries currently in the ring buffer.
std::uint32_t ringCount();
/// Copy up to `maxLines` newest lines (oldest first) into `out`. Returns count.
std::uint32_t ringRead(char* out, std::size_t outBytes, std::uint32_t maxLines);
void ringClear();

} // namespace homti::log
