#include <catch.hpp>

#include <vector>

#include "core/fixed_step.hpp"
#include "core/hash.hpp"

using homti::core::FixedStep;
using homti::core::FixedStepConfig;

TEST_CASE("fixed step runs exactly one tick per 1/60 s frame") {
    FixedStep fs;
    int ticks = 0;
    for (int i = 0; i < 60; ++i) {
        ticks += fs.advance(1.0 / 60.0, [](double) {});
    }
    REQUIRE(ticks == 60);
    REQUIRE(fs.stats().droppedTicks == 0);
    REQUIRE(fs.alpha() == Approx(0.0f).margin(1e-6));
}

TEST_CASE("interpolation alpha stays in [0,1) and tracks the remainder") {
    FixedStep fs;
    fs.advance(1.0 / 60.0, [](double) {});
    fs.advance(0.5 / 60.0, [](double) {});
    REQUIRE(fs.alpha() == Approx(0.5f).margin(1e-5));
    REQUIRE(fs.alpha() >= 0.0f);
    REQUIRE(fs.alpha() < 1.0f);
}

TEST_CASE("spiral of death: a huge frame delta is clamped and counted") {
    FixedStepConfig cfg;
    cfg.maxStepsPerFrame = 4;
    FixedStep fs(cfg);
    int ran = 0;
    fs.advance(5.0, [&](double) { ++ran; });   // 5 s of frame time
    REQUIRE(ran <= cfg.maxStepsPerFrame);
    REQUIRE(fs.stats().clampedFrames == 1);
    REQUIRE(fs.stats().droppedTicks > 0);      // debt was dropped, not repaid
    REQUIRE(fs.alpha() < 1.0f);
}

TEST_CASE("dropped ticks never accumulate into a permanent backlog") {
    FixedStepConfig cfg;
    cfg.maxStepsPerFrame = 2;
    FixedStep fs(cfg);
    int steps = 0;
    int ran = 0;
    for (int i = 0; i < 100; ++i) {
        steps += fs.advance(0.1, [&](double) { ++ran; });  // 10 ticks/frame wanted
    }
    // 100 frames * 10 wanted = 1000; we only ever do 2 per frame
    REQUIRE(steps <= 2 * 100);
    REQUIRE(ran == steps);
    REQUIRE(fs.alpha() < 1.0f);
    REQUIRE(fs.stats().droppedTicks > 0);
}

TEST_CASE("NaN and negative frame deltas are ignored") {
    FixedStep fs;
    const int a = fs.advance(std::nan(""), [](double) {});
    const int b = fs.advance(-1.0, [](double) {});
    REQUIRE(a == 0);
    REQUIRE(b == 0);
    REQUIRE(fs.stats().totalTicks == 0);
}

TEST_CASE("simulation driven by the fixed step is deterministic") {
    auto run = [](std::uint64_t& hashOut) {
        FixedStep fs;
        homti::hash::Hasher h;
        float x = 0.0f, v = 0.0f;
        const float dt = static_cast<float>(fs.tickDt());
        for (int frame = 0; frame < 600; ++frame) {
            fs.advance(1.0 / 60.0, [&](double stepDt) {
                v += std::sin(static_cast<float>(frame) * 0.01f) * static_cast<float>(stepDt);
                x += v * dt;
                h.updateFloat(x);
                h.updateFloat(v);
            });
        }
        hashOut = h.value();
    };

    std::uint64_t a = 0;
    std::uint64_t b = 0;
    run(a);
    run(b);
    REQUIRE(a == b);
    REQUIRE(a != 0);
}

TEST_CASE("statistics expose totals for the bench report") {
    FixedStep fs;
    for (int i = 0; i < 120; ++i) fs.advance(1.0 / 60.0, [](double) {});
    REQUIRE(fs.stats().totalTicks == 120);
    REQUIRE(fs.stats().totalSteps == 120);
    REQUIRE(fs.stats().droppedTicks == 0);
}
