#include <catch.hpp>

#include "core/rng.hpp"

using homti::rng::makeStream;
using homti::rng::Rng;
using homti::rng::Stream;

TEST_CASE("same seed produces the same stream") {
    Rng a(1234u);
    Rng b(1234u);
    for (int i = 0; i < 1000; ++i) {
        REQUIRE(a.nextU32() == b.nextU32());
    }
}

TEST_CASE("different seeds diverge") {
    Rng a(1u);
    Rng b(2u);
    REQUIRE(a.nextU32() != b.nextU32());
}

TEST_CASE("streams are independent: presentation draws do not perturb physics") {
    Rng physics = makeStream(Stream::Physics, 99u);
    Rng presentation = makeStream(Stream::Presentation, 99u);

    Rng physics2 = makeStream(Stream::Physics, 99u);
    for (int i = 0; i < 50; ++i)
        (void)presentation.nextU32();
    for (int i = 0; i < 50; ++i)
        REQUIRE(physics.nextU32() == physics2.nextU32());
}

TEST_CASE("floats stay in [0,1)") {
    Rng r(7u);
    for (int i = 0; i < 10000; ++i) {
        const float v = r.nextFloat();
        REQUIRE(v >= 0.0f);
        REQUIRE(v < 1.0f);
    }
}

TEST_CASE("range and integer helpers stay inside bounds") {
    Rng r(11u);
    for (int i = 0; i < 5000; ++i) {
        const float v = r.range(-3.0f, 5.0f);
        REQUIRE(v >= -3.0f);
        REQUIRE(v < 5.0f);
        const auto n = r.rangeU32(4, 9);
        REQUIRE(n >= 4u);
        REQUIRE(n <= 9u);
    }
}

TEST_CASE("gaussian has roughly zero mean and unit-ish deviation") {
    Rng r(2024u);
    double sum = 0.0;
    double sumSq = 0.0;
    const int n = 20000;
    for (int i = 0; i < n; ++i) {
        const double g = static_cast<double>(r.gaussian());
        sum += g;
        sumSq += g * g;
    }
    const double mean = sum / n;
    const double var = sumSq / n - mean * mean;
    REQUIRE(std::abs(mean) < 0.05);
    REQUIRE(var > 0.8);
    REQUIRE(var < 1.2);
}

TEST_CASE("chance respects its probability") {
    Rng r(5u);
    int hits = 0;
    const int n = 20000;
    for (int i = 0; i < n; ++i) {
        if (r.chance(0.25f))
            ++hits;
    }
    const double ratio = static_cast<double>(hits) / n;
    REQUIRE(ratio > 0.22);
    REQUIRE(ratio < 0.28);
}
