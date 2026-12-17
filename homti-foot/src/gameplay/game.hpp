// Homti Engine — game shell: scene bootstrap + fixed-step update + render.
// Phase 1 delivers the "hello engine" scene: test ground, capsule player driven
// by the floating joystick, a real ball with gravity/bounce, obstacle boxes,
// street lamps, a dusk sky and the debug overlay.
#pragma once

#include <string>

#include "character/locomotion.hpp"
#include "core/fixed_step.hpp"
#include "core/rng.hpp"
#include "data/balance.hpp"
#include "ecs/world.hpp"
#include "input/input.hpp"
#include "physics/ball.hpp"
#include "render/camera.hpp"
#include "render/quality.hpp"
#include "render/raster.hpp"
#include "render/scene.hpp"

namespace homti::game {

struct GameConfig {
    int width = 1280;
    int height = 720;
    render::Tier tier = render::Tier::Medium;
    bool enableOverlay = true;
    std::string dataRoot = "data";
    std::string assetRoot = "assets";
};

/// Everything the debug overlay and `--bench` report.
struct FrameReport {
    float fps = 0.0f;
    float frameMs = 0.0f;
    float simMs = 0.0f;
    float renderMs = 0.0f;
    int drawCalls = 0;
    int triangles = 0;
    int pixelsShaded = 0;
    int simSteps = 0;
    std::uint64_t droppedTicks = 0;
    int aliveEntities = 0;
    float ballSpeed = 0.0f;
    float playerSpeed = 0.0f;
    float resolutionScale = 1.0f;
    render::Tier tier = render::Tier::Medium;
    std::uint64_t stateHash = 0;
    std::uint64_t memoryBytes = 0;     // resident set, 0 when unavailable
    std::uint64_t peakMemoryBytes = 0; // peak resident set
};

class Game {
public:
    Game() = default;

    bool init(const GameConfig& cfg);
    void shutdown();

    void resize(int width, int height);

    // platform input feed (screen pixels, y down)
    void touchDown(int fingerId, float x, float y);
    void touchMove(int fingerId, float x, float y);
    void touchUp(int fingerId, float x, float y);
    void keyDown(int keycode);
    void keyUp(int keycode);
    void setGamepadMove(float x, float y);

    /// Advance one rendered frame by `frameDt` seconds and render it.
    void update(double frameDt);

    /// Run exactly `ticks` simulation ticks with no rendering (tests/soak).
    void stepOnly(int ticks);

    bool screenshot(const std::string& path);

    const FrameReport& report() const { return report_; }
    const data::Balance& balance() const { return balance_; }
    ecs::World& world() { return world_; }
    physics::BallState& ball() { return ball_; }
    render::RasterBackend& backend() { return backend_; }
    input::InputSystem& input() { return input_; }
    render::Governor& governor() { return governor_; }

    /// Reset the scene to the bootstrap state (used by tests and restarts).
    void resetScene();

    /// Force a quality tier now; the frame governor may override it again on
    /// the next frame if the budget is missed (docs/GDD.md §10).
    void setTier(render::Tier tier);

    /// Show or hide the debug overlay (FPS / frame ms / draws / tris).
    void setOverlayEnabled(bool enabled) { cfg_.enableOverlay = enabled; }

private:
    void buildScene();
    void simulate(double dt);
    void renderFrame(float alpha);
    void refreshReport();
    void drawOverlay();

    GameConfig cfg_{};
    data::Balance balance_{};
    core::FixedStep fixedStep_{};
    ecs::World world_{};
    physics::BallSolver ballSolver_{};
    physics::BallState ball_{};
    physics::BallState ballPrev_{};
    rng::Rng ballRng_{42u};
    physics::CollisionWorld collision_{};
    input::InputSystem input_{};
    character::LocomotionParams locoParams_{};
    render::Camera camera_{};
    render::Scene scene_{};
    render::RasterBackend backend_{};
    render::Governor governor_{};
    render::Tier tier_ = render::Tier::Medium;

    int playerEntity_ = -1;
    int ballEntity_ = -1;
    double simTime_ = 0.0;
    double renderClock_ = 0.0;
    float fpsEma_ = 60.0f;
    FrameReport report_{};

    // pre-built mesh ids
    int meshGround_ = -1;
    int meshBox_ = -1;
    int meshSphere_ = -1;
    int meshCapsule_ = -1;
    int meshCylinder_ = -1;
};

} // namespace homti::game
