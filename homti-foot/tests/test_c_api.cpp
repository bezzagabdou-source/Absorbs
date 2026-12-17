// ---------------------------------------------------------------------------
// C ABI tests: the platform shells (Android JNI / iOS / Windows) only ever see
// src/bindings/c_api.h, so it gets its own coverage.
// ---------------------------------------------------------------------------
#include <catch.hpp>

#include <cstdio>
#include <string>
#include <vector>

#include "bindings/c_api.h"

TEST_CASE("every entry point tolerates NULL") {
    engine_destroy(nullptr);
    engine_resize(nullptr, 10, 10);
    engine_step(nullptr, 0.016);
    engine_step_only(nullptr, 1);
    engine_touch_down(nullptr, 0, 0, 0);
    engine_touch_move(nullptr, 0, 0, 0);
    engine_touch_up(nullptr, 0, 0, 0);
    engine_key_down(nullptr, 0);
    engine_key_up(nullptr, 0);
    engine_set_gamepad_move(nullptr, 0, 0);
    engine_set_tier(nullptr, 0);
    engine_set_overlay(nullptr, 0);
    engine_reset(nullptr);
    REQUIRE(engine_tier(nullptr) == HOMTI_TIER_MEDIUM);
    REQUIRE(engine_alive_entities(nullptr) == 0);
    REQUIRE(engine_state_hash(nullptr) == 0u);
    REQUIRE(engine_ball_speed(nullptr) == 0.0f);

    homti_frame_report report{};
    REQUIRE(engine_frame_report(nullptr, &report) == -1);
    REQUIRE(engine_screenshot(nullptr, "x.png") == 0);

    // a valid engine with a NULL report is still an error, not a crash
    homti_engine* e = engine_create(320, 180, HOMTI_TIER_LOW);
    REQUIRE(e != nullptr);
    REQUIRE(engine_frame_report(e, nullptr) == -1);
    REQUIRE(engine_screenshot(e, nullptr) == 0);
    engine_destroy(e);
}

TEST_CASE("engine_create rejects impossible sizes") {
    REQUIRE(engine_create(0, 100, HOMTI_TIER_LOW) == nullptr);
    REQUIRE(engine_create(100, -1, HOMTI_TIER_LOW) == nullptr);
}

TEST_CASE("a created engine reports a live frame report") {
    homti_engine* e = engine_create(480, 270, HOMTI_TIER_LOW);
    REQUIRE(e != nullptr);
    REQUIRE(std::string(engine_version()).size() > 0);

    engine_step_only(e, 60);    // headless ticks report too
    engine_step(e, 1.0 / 60.0); // ...and so does a rendered frame

    homti_frame_report r{};
    REQUIRE(engine_frame_report(e, &r) == 0);
    REQUIRE(r.alive_entities >= 2); // player + ball
    REQUIRE(r.state_hash != 0u);
    REQUIRE(r.draw_calls > 0); // the frame actually drew
    REQUIRE(r.sim_steps >= 0);
    const bool tierInRange = r.tier >= HOMTI_TIER_LOW && r.tier <= HOMTI_TIER_HIGH;
    REQUIRE(tierInRange);

    engine_destroy(e);
}

TEST_CASE("tier and overlay switches round-trip through the ABI") {
    homti_engine* e = engine_create(320, 180, HOMTI_TIER_LOW);
    REQUIRE(e != nullptr);

    engine_set_tier(e, HOMTI_TIER_HIGH);
    REQUIRE(engine_tier(e) == HOMTI_TIER_HIGH);

    engine_set_tier(e, HOMTI_TIER_MEDIUM);
    REQUIRE(engine_tier(e) == HOMTI_TIER_MEDIUM);

    engine_set_overlay(e, 0);
    engine_set_overlay(e, 1);

    engine_destroy(e);
}

TEST_CASE("touch input through the ABI reaches the simulation") {
    homti_engine* e = engine_create(640, 360, HOMTI_TIER_LOW);
    REQUIRE(e != nullptr);

    // drag the virtual stick to the right and let the match run
    engine_touch_down(e, 0, 160.0f, 280.0f);
    engine_touch_move(e, 0, 240.0f, 280.0f);
    for (int i = 0; i < 90; ++i)
        engine_step(e, 1.0 / 60.0);
    engine_touch_up(e, 0, 240.0f, 280.0f);

    homti_frame_report r{};
    REQUIRE(engine_frame_report(e, &r) == 0);
    REQUIRE(r.player_speed > 0.1f); // the capsule is actually moving
    REQUIRE(r.dropped_ticks == 0u);

    engine_destroy(e);
}

TEST_CASE("the framebuffer can be read back through the ABI") {
    homti_engine* e = engine_create(320, 180, HOMTI_TIER_LOW);
    REQUIRE(e != nullptr);
    engine_step(e, 1.0 / 60.0);

    REQUIRE(engine_width(e) == 320);
    REQUIRE(engine_height(e) == 180);

    const int bytes = engine_width(e) * engine_height(e) * 4;
    std::vector<std::uint32_t> pixels(static_cast<std::size_t>(engine_width(e) * engine_height(e)));

    // too-small buffer must fail, not overflow
    REQUIRE(engine_read_pixels(e, pixels.data(), 16) == 0);

    REQUIRE(engine_read_pixels(e, pixels.data(), bytes) == bytes);

    // the dusk sky is not a dead frame: at least some pixels are non-zero
    std::uint64_t lit = 0;
    for (std::uint32_t p : pixels) {
        if (p != 0u)
            ++lit;
    }
    REQUIRE(lit > pixels.size() / 2);

    REQUIRE(engine_read_pixels(nullptr, pixels.data(), bytes) == 0);
    REQUIRE(engine_read_pixels(e, nullptr, bytes) == 0);

    engine_destroy(e);
}

TEST_CASE("the ABI is deterministic run to run") {
    auto run = []() -> uint64_t {
        homti_engine* e = engine_create(480, 270, HOMTI_TIER_LOW);
        REQUIRE(e != nullptr);
        engine_step_only(e, 180);
        const uint64_t hash = engine_state_hash(e);
        engine_destroy(e);
        return hash;
    };
    const uint64_t a = run();
    const uint64_t b = run();
    REQUIRE(a != 0u);
    REQUIRE(a == b);
}

TEST_CASE("a screenshot can be written through the ABI") {
    homti_engine* e = engine_create(320, 180, HOMTI_TIER_LOW);
    REQUIRE(e != nullptr);
    engine_step(e, 1.0 / 60.0);

    const std::string path = "c_api_shot.png";
    REQUIRE(engine_screenshot(e, path.c_str()) == 1);
    std::FILE* f = std::fopen(path.c_str(), "rb");
    REQUIRE(f != nullptr);
    unsigned char sig[8] = {};
    REQUIRE(std::fread(sig, 1, 8, f) == 8);
    std::fclose(f);
    const unsigned char png[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    for (int i = 0; i < 8; ++i)
        REQUIRE(sig[i] == png[i]);
    std::remove(path.c_str());

    engine_destroy(e);
}
