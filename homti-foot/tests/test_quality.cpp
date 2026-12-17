#include <catch.hpp>

#include "render/quality.hpp"

using namespace homti::render;

TEST_CASE("tier detection respects the budget-device flags") {
    DeviceProbe p;
    p.probeFps = 60.0f;
    p.ramMb = 8000;
    p.cpuCores = 8;
    REQUIRE(detectTier(p) == Tier::High);

    p.budgetDevice = true;
    REQUIRE(detectTier(p) == Tier::Low);

    DeviceProbe lowRam;
    lowRam.probeFps = 60.0f;
    lowRam.ramMb = 2048;
    lowRam.cpuCores = 8;
    REQUIRE(detectTier(lowRam) == Tier::Low);

    DeviceProbe dualCore;
    dualCore.probeFps = 60.0f;
    dualCore.ramMb = 8000;
    dualCore.cpuCores = 2;
    REQUIRE(detectTier(dualCore) == Tier::Low);

    DeviceProbe mid;
    mid.probeFps = 40.0f;
    mid.ramMb = 4000;
    mid.cpuCores = 8;
    REQUIRE(detectTier(mid) == Tier::Medium);

    DeviceProbe slow;
    slow.probeFps = 18.0f;
    slow.ramMb = 4000;
    slow.cpuCores = 8;
    REQUIRE(detectTier(slow) == Tier::Low);
}

TEST_CASE("budgets differ per tier and stay monotonic") {
    const TierBudget low = budgetFor(Tier::Low);
    const TierBudget med = budgetFor(Tier::Medium);
    const TierBudget high = budgetFor(Tier::High);

    REQUIRE(low.maxDrawCalls < med.maxDrawCalls);
    REQUIRE(med.maxDrawCalls < high.maxDrawCalls);
    REQUIRE(low.maxTriangles <= med.maxTriangles);
    REQUIRE(med.maxTriangles <= high.maxTriangles);
    REQUIRE_FALSE(low.realShadows);
    REQUIRE(med.realShadows);
    REQUIRE_FALSE(low.bloom);
    REQUIRE(high.bloom);
    REQUIRE(low.maxTexturePx == 1024);
    REQUIRE(high.maxTexturePx == 2048);
}

TEST_CASE("tier names round-trip") {
    REQUIRE(std::string(tierName(Tier::Low)) == "low");
    REQUIRE(std::string(tierName(Tier::Medium)) == "medium");
    REQUIRE(std::string(tierName(Tier::High)) == "high");
    REQUIRE(tierFromName("high") == Tier::High);
    REQUIRE(tierFromName("medium") == Tier::Medium);
    REQUIRE(tierFromName("med") == Tier::Medium);
    REQUIRE(tierFromName("nonsense") == Tier::Low);
    REQUIRE(tierFromName(nullptr) == Tier::Low);
}

TEST_CASE("governor steps resolution down after sustained over-budget frames") {
    Governor g;
    g.reset(Tier::Medium);
    const float target = 16.666f; // 60 fps budget

    REQUIRE_FALSE(g.update(16.0f, target)); // healthy
    REQUIRE(g.state().resolutionScale == Approx(1.0f));

    // fill the window and stay over budget for > 2 s
    bool changed = false;
    for (int i = 0; i < 400 && !changed; ++i) {
        changed = g.update(45.0f, target);
    }
    REQUIRE(changed);
    REQUIRE(g.state().resolutionScale < 1.0f);
    REQUIRE(g.state().stepDowns >= 1);
}

TEST_CASE("governor recovers only after a long healthy period") {
    Governor g;
    g.reset(Tier::Low);
    const float target = 33.333f;

    // get it to step down first
    for (int i = 0; i < 400; ++i)
        g.update(50.0f, target);
    REQUIRE(g.state().stepDowns >= 1);

    // immediately fast frames must NOT step up (needs ~10 s below budget)
    bool steppedUp = false;
    for (int i = 0; i < 120; ++i) { // only 2 s of fast frames
        if (g.update(10.0f, target))
            steppedUp = true;
    }
    REQUIRE_FALSE(steppedUp);
}

TEST_CASE("governor never drops resolution below the 0.6 floor") {
    Governor g;
    g.reset(Tier::Low);
    for (int i = 0; i < 3000; ++i) {
        g.update(200.0f, 33.333f);
    }
    REQUIRE(g.state().resolutionScale >= 0.6f);
    REQUIRE(g.state().tier == Tier::Low);
}

TEST_CASE("governor ignores non-positive frame times") {
    Governor g;
    g.reset(Tier::Medium);
    REQUIRE_FALSE(g.update(0.0f, 16.666f));
    REQUIRE_FALSE(g.update(-5.0f, 16.666f));
    REQUIRE_FALSE(g.update(static_cast<float>(std::nan("")), 16.666f));
}

TEST_CASE("reset restores the initial tier and counters") {
    Governor g;
    g.reset(Tier::High);
    REQUIRE(g.state().tier == Tier::High);
    REQUIRE(g.state().shadowsEnabled);
    REQUIRE(g.state().postFxEnabled);
    for (int i = 0; i < 400; ++i)
        g.update(60.0f, 16.666f);
    REQUIRE(g.state().stepDowns > 0);
    g.reset(Tier::High);
    REQUIRE(g.state().stepDowns == 0);
    REQUIRE(g.state().resolutionScale == Approx(1.0f));
}
