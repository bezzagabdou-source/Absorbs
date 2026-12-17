#include <catch.hpp>

#include "data/balance.hpp"
#include "physics/materials.hpp"

using namespace homti;

TEST_CASE("built-in defaults match the documented appendix D values") {
    const data::Balance b = data::defaultBalance();
    REQUIRE(b.ball.massKg == Approx(0.43f));
    REQUIRE(b.ball.radius == Approx(0.11f));
    REQUIRE(b.ball.dragCoefficient == Approx(0.25f));
    REQUIRE(b.ball.maxSpeed == Approx(40.0f));
    REQUIRE(b.ball.maxStepMeters == Approx(0.10f));

    const int asphalt = static_cast<int>(physics::Surface::Asphalt);
    REQUIRE(b.surfaces[asphalt].restitution == Approx(0.78f));
    REQUIRE(b.surfaces[asphalt].rollingResistance == Approx(0.015f));

    const int dirt = static_cast<int>(physics::Surface::Dirt);
    REQUIRE(b.surfaces[dirt].restitution == Approx(0.45f));
    REQUIRE(b.surfaces[dirt].rollingResistance == Approx(0.06f));

    const int grass = static_cast<int>(physics::Surface::Grass);
    REQUIRE(b.surfaces[grass].restitution == Approx(0.55f));
    REQUIRE(b.surfaces[grass].rollingResistance == Approx(0.045f));

    const int puddle = static_cast<int>(physics::Surface::Puddle);
    REQUIRE(b.surfaces[puddle].rollingResistance == Approx(0.09f));

    const int car = static_cast<int>(physics::Surface::MetalCar);
    REQUIRE(b.surfaces[car].restitution == Approx(0.55f));

    const int wall = static_cast<int>(physics::Surface::Concrete);
    REQUIRE(b.surfaces[wall].restitution == Approx(0.70f));
}

TEST_CASE("data/balance.json parses and overrides the defaults") {
    const data::Balance b = data::loadBalance("data/balance.json");
    REQUIRE(b.loadedFromFile);
    REQUIRE(b.warnings.empty());
    REQUIRE(b.ball.massKg == Approx(0.43f));
    REQUIRE(b.locomotion.sprintSpeed == Approx(7.0f));
    REQUIRE(b.chargeFullSeconds == Approx(0.5f));
    REQUIRE(b.inputBufferSeconds == Approx(0.15f));
    REQUIRE(b.goalWidthM == Approx(4.5f));
    REQUIRE(b.mapLengthM == Approx(28.0f));
    REQUIRE(b.mapWidthM == Approx(11.0f));
    REQUIRE(b.fixedStep.tickHz == Approx(60.0).margin(1e-6));
}

TEST_CASE("a missing balance file falls back to defaults without crashing") {
    const data::Balance b = data::loadBalance("data/does_not_exist.json");
    REQUIRE_FALSE(b.loadedFromFile);
    REQUIRE_FALSE(b.warnings.empty());
    REQUIRE(b.ball.massKg == Approx(0.43f));   // defaults still valid
}

TEST_CASE("every surface enum has a name and a round trip") {
    for (int i = 0; i < static_cast<int>(physics::Surface::Count); ++i) {
        const auto s = static_cast<physics::Surface>(i);
        const char* name = physics::surfaceName(s);
        REQUIRE(physics::surfaceFromName(name) == s);
        const physics::SurfaceProps p = physics::propsFor(s);
        REQUIRE(p.restitution > 0.0f);
        REQUIRE(p.restitution <= 1.0f);
        REQUIRE(p.rollingResistance > 0.0f);
        REQUIRE(p.friction > 0.0f);
        REQUIRE(p.friction <= 1.0f);
    }
}
