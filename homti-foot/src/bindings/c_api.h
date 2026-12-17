// ---------------------------------------------------------------------------
// HOMTI FOOT — stable C ABI for the engine.
//
// Everything a platform shell (Android JNI, iOS Objective-C++, Windows Win32,
// test harness) needs to drive the game without touching C++ types. This is
// the only header the platform layers are allowed to include.
//
// Rules:
//  * plain C, POD only, no exceptions crossing the boundary
//  * every function is total: null handles are tolerated and return safely
//  * lifetime: engine_create -> (engine_step ...)* -> engine_destroy
//  * all coordinates are in logical screen pixels with the origin at the
//    top-left, y down (matches every native touch API)
// ---------------------------------------------------------------------------
#ifndef HOMTI_BINDINGS_C_API_H
#define HOMTI_BINDINGS_C_API_H

#include <stdint.h>

#if defined(_WIN32) && defined(HOMTI_BUILD_SHARED)
#define HOMTI_API __declspec(dllexport)
#elif defined(HOMTI_BUILD_SHARED)
#define HOMTI_API __attribute__((visibility("default")))
#else
#define HOMTI_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

/// Opaque engine handle. One instance per window / surface.
typedef struct homti_engine homti_engine;

/// Quality tiers, mirrors render::Tier (keep in sync: docs/GDD.md §10).
typedef enum homti_tier {
    HOMTI_TIER_LOW = 0,
    HOMTI_TIER_MEDIUM = 1,
    HOMTI_TIER_HIGH = 2
} homti_tier;

/// Lifecycle ------------------------------------------------------------

/// Create an engine instance. Returns NULL when out of memory.
/// `width`/`height` are the initial framebuffer size in pixels; `tier` is a
/// homti_tier value (out of range falls back to HOMTI_TIER_MEDIUM).
HOMTI_API homti_engine* engine_create(int width, int height, int tier);

/// Destroy an instance. Safe with NULL.
HOMTI_API void engine_destroy(homti_engine* e);

/// Notify the engine that the surface changed size (rotation, resize).
HOMTI_API void engine_resize(homti_engine* e, int width, int height);

/// Frame loop ------------------------------------------------------------

/// Advance one rendered frame by `frame_dt` seconds: input -> fixed-step
/// simulation -> render. `frame_dt` is clamped by the fixed-step guard, so a
/// stalled main thread can never spiral.
HOMTI_API void engine_step(homti_engine* e, double frame_dt);

/// Advance `ticks` simulation ticks with no rendering (soak / headless QA).
HOMTI_API void engine_step_only(homti_engine* e, int ticks);

/// Input -----------------------------------------------------------------

/// All coordinates: logical pixels, origin top-left, y down.
HOMTI_API void engine_touch_down(homti_engine* e, int finger_id, float x, float y);
HOMTI_API void engine_touch_move(homti_engine* e, int finger_id, float x, float y);
HOMTI_API void engine_touch_up(homti_engine* e, int finger_id, float x, float y);

/// Android key codes / desktop keycodes (see src/input/input.hpp Key mapping).
HOMTI_API void engine_key_down(homti_engine* e, int keycode);
HOMTI_API void engine_key_up(homti_engine* e, int keycode);

/// Gamepad left stick in [-1, 1], y up.
HOMTI_API void engine_set_gamepad_move(homti_engine* e, float x, float y);

/// Configuration ---------------------------------------------------------

/// Switch quality tier at runtime (the governor may override it per frame).
HOMTI_API void engine_set_tier(homti_engine* e, int tier);
HOMTI_API int engine_tier(const homti_engine* e);

/// Enable or disable the debug overlay (FPS / ms / draws / tris / memory).
HOMTI_API void engine_set_overlay(homti_engine* e, int enabled);

/// Reset the match scene to the bootstrap state.
HOMTI_API void engine_reset(homti_engine* e);

/// Reporting -------------------------------------------------------------

HOMTI_API const char* engine_version(void);

typedef struct homti_frame_report {
    float fps;
    float frame_ms;
    float sim_ms;
    float render_ms;
    int draw_calls;
    int triangles;
    int sim_steps;
    uint64_t dropped_ticks;
    int alive_entities;
    float ball_speed;
    float player_speed;
    float resolution_scale;
    int tier;
    uint64_t state_hash;
    uint64_t memory_bytes;      /* resident set, 0 when unavailable */
    uint64_t peak_memory_bytes; /* peak resident set */
} homti_frame_report;

/// Copy the last frame report into `out`. Returns 0 on success, -1 if `e` or
/// `out` is NULL.
HOMTI_API int engine_frame_report(const homti_engine* e, homti_frame_report* out);

/// Write a PNG screenshot. Returns 1 on success, 0 otherwise.
HOMTI_API int engine_screenshot(const homti_engine* e, const char* path);

/// Copy the current framebuffer — RGBA8, row-major, top-left origin — into
/// `out`, which must hold at least `width * height * 4` bytes. Shells that
/// present through a native canvas (Android Bitmap, iOS CGImage, Win32
/// DIB) use this instead of a GPU swapchain while the CPU backend is in
/// charge. Returns the number of bytes written, or 0 on failure.
HOMTI_API int engine_read_pixels(const homti_engine* e, uint32_t* out, int capacityBytes);

/// Framebuffer size in pixels; 0 when `e` is NULL.
HOMTI_API int engine_width(const homti_engine* e);
HOMTI_API int engine_height(const homti_engine* e);

/// Debug -----------------------------------------------------------------

/// Number of live ECS entities (0 when `e` is NULL).
HOMTI_API int engine_alive_entities(const homti_engine* e);

/// Deterministic state hash of the last simulation tick.
HOMTI_API uint64_t engine_state_hash(const homti_engine* e);

/// Ball speed in m/s.
HOMTI_API float engine_ball_speed(const homti_engine* e);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // HOMTI_BINDINGS_C_API_H
