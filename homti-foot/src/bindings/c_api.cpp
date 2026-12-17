// ---------------------------------------------------------------------------
// HOMTI FOOT — C ABI implementation.
//
// Thin, total, allocation-free wrappers around homti::game::Game. Nothing
// here may throw across the boundary; every entry point tolerates NULL.
// ---------------------------------------------------------------------------
#include "bindings/c_api.h"

#include <cstdio>
#include <cstring>
#include <new>

#include "core/version.hpp"
#include "gameplay/game.hpp"

struct homti_engine {
    homti::game::Game game;
};

namespace {

inline homti::render::Tier toTier(int tier) {
    switch (tier) {
        case HOMTI_TIER_LOW:
            return homti::render::Tier::Low;
        case HOMTI_TIER_HIGH:
            return homti::render::Tier::High;
        case HOMTI_TIER_MEDIUM:
        default:
            return homti::render::Tier::Medium;
    }
}

inline int fromTier(homti::render::Tier tier) {
    switch (tier) {
        case homti::render::Tier::Low:
            return HOMTI_TIER_LOW;
        case homti::render::Tier::High:
            return HOMTI_TIER_HIGH;
        case homti::render::Tier::Medium:
        default:
            return HOMTI_TIER_MEDIUM;
    }
}

} // namespace

extern "C" {

homti_engine* engine_create(int width, int height, int tier) {
    if (width <= 0 || height <= 0)
        return nullptr;
    auto* e = new (std::nothrow) homti_engine();
    if (e == nullptr)
        return nullptr;

    homti::game::GameConfig cfg;
    cfg.width = width;
    cfg.height = height;
    cfg.tier = toTier(tier);
    if (!e->game.init(cfg)) {
        delete e;
        return nullptr;
    }
    return e;
}

void engine_destroy(homti_engine* e) {
    if (e == nullptr)
        return;
    e->game.shutdown();
    delete e;
}

void engine_resize(homti_engine* e, int width, int height) {
    if (e == nullptr || width <= 0 || height <= 0)
        return;
    e->game.resize(width, height);
}

void engine_step(homti_engine* e, double frame_dt) {
    if (e == nullptr)
        return;
    e->game.update(frame_dt);
}

void engine_step_only(homti_engine* e, int ticks) {
    if (e == nullptr || ticks <= 0)
        return;
    e->game.stepOnly(ticks);
}

void engine_touch_down(homti_engine* e, int finger_id, float x, float y) {
    if (e == nullptr)
        return;
    e->game.touchDown(finger_id, x, y);
}

void engine_touch_move(homti_engine* e, int finger_id, float x, float y) {
    if (e == nullptr)
        return;
    e->game.touchMove(finger_id, x, y);
}

void engine_touch_up(homti_engine* e, int finger_id, float x, float y) {
    if (e == nullptr)
        return;
    e->game.touchUp(finger_id, x, y);
}

void engine_key_down(homti_engine* e, int keycode) {
    if (e == nullptr)
        return;
    e->game.keyDown(keycode);
}

void engine_key_up(homti_engine* e, int keycode) {
    if (e == nullptr)
        return;
    e->game.keyUp(keycode);
}

void engine_set_gamepad_move(homti_engine* e, float x, float y) {
    if (e == nullptr)
        return;
    e->game.setGamepadMove(x, y);
}

void engine_set_tier(homti_engine* e, int tier) {
    if (e == nullptr)
        return;
    e->game.setTier(toTier(tier));
}

int engine_tier(const homti_engine* e) {
    if (e == nullptr)
        return HOMTI_TIER_MEDIUM;
    // report_.tier is kept in step with the governor every frame and is
    // updated directly by setTier(), so the const path reads it.
    return fromTier(e->game.report().tier);
}

void engine_set_overlay(homti_engine* e, int enabled) {
    if (e == nullptr)
        return;
    e->game.setOverlayEnabled(enabled != 0);
}

void engine_reset(homti_engine* e) {
    if (e == nullptr)
        return;
    e->game.resetScene();
}

const char* engine_version(void) {
    return homti::core::version();
}

int engine_frame_report(const homti_engine* e, homti_frame_report* out) {
    if (e == nullptr || out == nullptr)
        return -1;
    const homti::game::FrameReport& r = e->game.report();
    out->fps = r.fps;
    out->frame_ms = r.frameMs;
    out->sim_ms = r.simMs;
    out->render_ms = r.renderMs;
    out->draw_calls = r.drawCalls;
    out->triangles = r.triangles;
    out->sim_steps = r.simSteps;
    out->dropped_ticks = r.droppedTicks;
    out->alive_entities = r.aliveEntities;
    out->ball_speed = r.ballSpeed;
    out->player_speed = r.playerSpeed;
    out->resolution_scale = r.resolutionScale;
    out->tier = fromTier(r.tier);
    out->state_hash = r.stateHash;
    out->memory_bytes = r.memoryBytes;
    out->peak_memory_bytes = r.peakMemoryBytes;
    return 0;
}

int engine_screenshot(const homti_engine* e, const char* path) {
    if (e == nullptr || path == nullptr)
        return 0;
    // screenshot() only reads the framebuffer it just rendered; the C API
    // still takes a const handle, so the const is dropped deliberately here.
    auto* mutableEngine = const_cast<homti_engine*>(e);
    return mutableEngine->game.screenshot(path) ? 1 : 0;
}

int engine_read_pixels(const homti_engine* e, std::uint32_t* out, int capacityBytes) {
    if (e == nullptr || out == nullptr || capacityBytes <= 0)
        return 0;
    // framebuffer access is a read of state the renderer already produced;
    // the C API keeps a const handle, so the const is dropped deliberately.
    auto* mutableEngine = const_cast<homti_engine*>(e);
    const homti::render::RasterBackend& backend = mutableEngine->game.backend();
    const int w = backend.width();
    const int h = backend.height();
    const int needed = w * h * 4;
    if (w <= 0 || h <= 0 || capacityBytes < needed)
        return 0;
    const std::uint8_t* src = backend.pixels();
    if (src == nullptr)
        return 0;
    std::memcpy(out, src, static_cast<std::size_t>(needed));
    return needed;
}

int engine_width(const homti_engine* e) {
    if (e == nullptr)
        return 0;
    return const_cast<homti_engine*>(e)->game.backend().width();
}

int engine_height(const homti_engine* e) {
    if (e == nullptr)
        return 0;
    return const_cast<homti_engine*>(e)->game.backend().height();
}

int engine_alive_entities(const homti_engine* e) {
    if (e == nullptr)
        return 0;
    return e->game.report().aliveEntities;
}

uint64_t engine_state_hash(const homti_engine* e) {
    if (e == nullptr)
        return 0u;
    return e->game.report().stateHash;
}

float engine_ball_speed(const homti_engine* e) {
    if (e == nullptr)
        return 0.0f;
    return e->game.report().ballSpeed;
}

} // extern "C"
