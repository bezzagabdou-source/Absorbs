// Homti Engine — assertions.
// HOMTI_ASSERT  : debug-only, aborts with file:line + message.
// HOMTI_FAIL    : always-on fatal (unrecoverable invariant).
// HOMTI_ENSURE  : always-on, logs and continues (used at API boundaries where
//                 a bad value must not take the process down, e.g. JNI input).
#pragma once

#include <cstdio>
#include <cstdlib>

#include "core/log.hpp"

#define HOMTI_ASSERT(cond, msg)                                                                \
    do {                                                                                       \
        if (!(cond)) {                                                                         \
            ::homti::log::fatal(                                                               \
                "assert", "%s:%d: assertion failed: %s (%s)", __FILE__, __LINE__, #cond, msg); \
            std::abort();                                                                      \
        }                                                                                      \
    } while (0)

#define HOMTI_FAIL(msg)                                                             \
    do {                                                                            \
        ::homti::log::fatal("assert", "%s:%d: fatal: %s", __FILE__, __LINE__, msg); \
        std::abort();                                                               \
    } while (0)

/// Returns the condition itself so callers can branch on it.
#define HOMTI_ENSURE(cond, msg)                                                                   \
    (((cond)) ? (true)                                                                            \
              : (::homti::log::error("ensure", "%s:%d: %s (%s)", __FILE__, __LINE__, msg, #cond), \
                 false))
