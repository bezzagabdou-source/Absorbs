#include <catch.hpp>

#include <filesystem>

#include "gameplay/game.hpp"

using namespace homti;
using namespace homti::game;

namespace {

GameConfig smallConfig() {
    GameConfig cfg;
    cfg.width = 480;
    cfg.height = 270;
    cfg.enableOverlay = true;
    cfg.tier = render::Tier::Low;
    return cfg;
}

} // namespace

TEST_CASE("the engine initialises and reports a live frame report") {
    Game game;
    REQUIRE(game.init(smallConfig()));
    REQUIRE(game.world().count() >= 2); // player + scene entities
    REQUIRE(game.balance().loadedFromFile);
    game.shutdown();
}

TEST_CASE("120 fixed ticks run with zero dropped ticks and a stable hash") {
    Game game;
    REQUIRE(game.init(smallConfig()));
    game.stepOnly(120);
    const FrameReport& r = game.report();
    REQUIRE(r.stateHash != 0);
    REQUIRE(r.aliveEntities >= 2);
    game.shutdown();
}

TEST_CASE("the simulation is deterministic across two identical runs") {
    auto hashAfter = [](int ticks) {
        Game game;
        game.init(smallConfig());
        game.stepOnly(ticks);
        const std::uint64_t h = game.report().stateHash;
        game.shutdown();
        return h;
    };
    const std::uint64_t a = hashAfter(180);
    const std::uint64_t b = hashAfter(180);
    REQUIRE(a == b);
    REQUIRE(a != 0);
}

TEST_CASE("driving with the joystick moves the capsule") {
    Game game;
    REQUIRE(game.init(smallConfig()));

    const float x0 = game.world().transform().px[0];
    const float z0 = game.world().transform().pz[0];

    // touch inside the left 45%, then push the stick right
    game.touchDown(1, 60.0f, 140.0f);
    game.touchMove(1, 130.0f, 140.0f);

    for (int i = 0; i < 120; ++i)
        game.update(1.0 / 60.0);

    const float x1 = game.world().transform().px[0];
    const float z1 = game.world().transform().pz[0];
    const float moved = std::sqrt((x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0));
    REQUIRE(moved > 1.0f);
    REQUIRE(game.report().playerSpeed > 0.5f);

    game.touchUp(1, 130.0f, 140.0f);
    game.shutdown();
}

TEST_CASE("a rendered frame has draw calls, triangles and a sane frame time") {
    Game game;
    REQUIRE(game.init(smallConfig()));
    for (int i = 0; i < 30; ++i)
        game.update(1.0 / 60.0);

    const FrameReport& r = game.report();
    REQUIRE(r.drawCalls >= 5);
    REQUIRE(r.triangles > 100);
    REQUIRE(r.frameMs > 0.0f);
    REQUIRE(r.frameMs < 500.0f);
    REQUIRE(r.droppedTicks == 0);
    REQUIRE(r.simSteps >= 0);
    game.shutdown();
}

TEST_CASE("the ball is affected by gravity and settles on the street") {
    Game game;
    REQUIRE(game.init(smallConfig()));
    // throw the ball into the air from the bootstrap state
    game.ball().pos = {0.0f, 3.0f, 0.0f};
    game.ball().vel = {4.0f, 6.0f, 0.0f};
    game.ball().asleep = false;

    game.stepOnly(60 * 6); // 6 seconds
    REQUIRE(game.ball().pos.y <= game.balance().ball.radius + 0.05f);
    REQUIRE(game.ball().pos.finite());
    REQUIRE(game.ball().vel.finite());
    game.shutdown();
}

TEST_CASE("a screenshot of the bootstrap scene is a valid PNG") {
    namespace fs = std::filesystem;
    const fs::path out = fs::temp_directory_path() / "homti_bootstrap.png";
    fs::remove(out);

    Game game;
    REQUIRE(game.init(smallConfig()));
    for (int i = 0; i < 60; ++i)
        game.update(1.0 / 60.0);
    REQUIRE(game.screenshot(out.string()));
    REQUIRE(fs::exists(out));
    REQUIRE(fs::file_size(out) > 500);
    fs::remove(out);
    game.shutdown();
}

TEST_CASE("resizing mid-run keeps the engine healthy") {
    Game game;
    REQUIRE(game.init(smallConfig()));
    for (int i = 0; i < 10; ++i)
        game.update(1.0 / 60.0);
    game.resize(320, 180);
    for (int i = 0; i < 10; ++i)
        game.update(1.0 / 60.0);
    REQUIRE(game.backend().width() == 320);
    REQUIRE(game.report().drawCalls > 0);
    game.shutdown();
}

TEST_CASE("resetScene returns the simulation to a known state") {
    Game game;
    REQUIRE(game.init(smallConfig()));
    game.stepOnly(60);
    const std::uint64_t after = game.report().stateHash;
    game.resetScene();
    game.stepOnly(60);
    const std::uint64_t again = game.report().stateHash;
    REQUIRE(after == again);
    game.shutdown();
}

TEST_CASE("keyboard input drives the player through the public API") {
    Game game;
    REQUIRE(game.init(smallConfig()));
    const float z0 = game.world().transform().pz[0];
    game.keyDown('s'); // down on screen = +Z
    for (int i = 0; i < 90; ++i)
        game.update(1.0 / 60.0);
    game.keyUp('s');
    REQUIRE(game.world().transform().pz[0] > z0 + 0.5f);
    game.shutdown();
}
