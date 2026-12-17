#include <catch.hpp>

#include "input/input.hpp"

using namespace homti::input;
using homti::math::Vec2;

namespace {

InputSystem makeSystem(float w = 1280.0f, float h = 720.0f) {
    InputSystem in;
    in.setViewport(w, h);
    in.beginFrame(0.0f);
    return in;
}

}  // namespace

TEST_CASE("floating joystick starts inside the left 45% of the screen") {
    InputSystem in = makeSystem();
    in.touchDown(1, 200.0f, 400.0f, 0.0f);
    REQUIRE(in.stickActive());
    REQUIRE(in.stickOrigin().x == Approx(200.0f));

    in.touchMove(1, 260.0f, 400.0f, 0.05f);
    const Vec2 v = in.stickValue();
    REQUIRE(v.x > 0.5f);
    REQUIRE(std::abs(v.y) < 0.1f);
}

TEST_CASE("joystick dead zone swallows tiny movements") {
    InputSystem in = makeSystem();
    in.touchDown(1, 300.0f, 400.0f, 0.0f);
    // 8% of the 70 px radius ≈ 5.6 px — a jitter inside it must read zero
    in.touchMove(1, 304.0f, 400.0f, 0.01f);
    REQUIRE(in.stickValue().length() == Approx(0.0f).margin(1e-5));
}

TEST_CASE("joystick magnitude is monotonic with displacement") {
    InputSystem in = makeSystem();
    in.touchDown(1, 300.0f, 400.0f, 0.0f);
    in.touchMove(1, 340.0f, 400.0f, 0.01f);
    const float near = in.stickValue().length();
    in.touchMove(1, 380.0f, 400.0f, 0.02f);
    const float far = in.stickValue().length();
    REQUIRE(far > near);
    REQUIRE(far <= 1.0f + 1e-5f);
}

TEST_CASE("stick release resets the value to zero") {
    InputSystem in = makeSystem();
    in.touchDown(1, 300.0f, 400.0f, 0.0f);
    in.touchMove(1, 380.0f, 400.0f, 0.02f);
    REQUIRE(in.stickValue().length() > 0.0f);
    in.touchUp(1, 380.0f, 400.0f, 0.05f);
    REQUIRE_FALSE(in.stickActive());
    REQUIRE(in.stickValue().length() == Approx(0.0f));
}

TEST_CASE("shoot button press produces a power curve over 0.5 s") {
    InputSystem in = makeSystem();
    const ButtonHit shoot = in.buttonHit(Button::Shoot);
    in.touchDown(7, shoot.center.x, shoot.center.y, 1.0f);
    REQUIRE(in.buttonHeld(Button::Shoot));

    InputSystem probe = makeSystem();
    probe.touchDown(7, shoot.center.x, shoot.center.y, 1.0f);
    InputSystem probe2 = makeSystem();
    probe2.touchDown(7, shoot.center.x, shoot.center.y, 1.0f);
    probe2.touchMove(7, shoot.center.x, shoot.center.y, 1.0f);

    const PlayerCommand early = in.buildCommand(1.1f, false, false);
    REQUIRE(early.shootHeld);
    REQUIRE(early.shootPower > 0.0f);
    REQUIRE(early.shootPower < 0.5f);

    const PlayerCommand late = in.buildCommand(1.5f, false, false);
    REQUIRE(late.shootHeld);
    REQUIRE(late.shootPower == Approx(1.0f).margin(1e-4));
}

TEST_CASE("release after a hold queues a shoot action inside the buffer window") {
    InputSystem in = makeSystem();
    const ButtonHit shoot = in.buttonHit(Button::Shoot);
    in.touchDown(3, shoot.center.x, shoot.center.y, 2.0f);
    in.touchUp(3, shoot.center.x, shoot.center.y, 2.3f);

    BufferedAction out[8];
    const int n = in.collectBuffered(2.35f, out, 8);
    REQUIRE(n >= 1);
    bool foundShoot = false;
    for (int i = 0; i < n; ++i) {
        if (out[i].action == Action::Shoot) foundShoot = true;
    }
    REQUIRE(foundShoot);

    // past the 150 ms buffer it must be gone
    REQUIRE(in.collectBuffered(2.60f, out, 8) == 0);
}

TEST_CASE("double tap on pass upgrades to a wall pass without queueing twice") {
    InputSystem in = makeSystem();
    const ButtonHit pass = in.buttonHit(Button::Pass);

    in.touchDown(2, pass.center.x, pass.center.y, 5.00f);
    in.touchUp(2, pass.center.x, pass.center.y, 5.05f);
    in.touchDown(2, pass.center.x, pass.center.y, 5.15f);
    in.touchUp(2, pass.center.x, pass.center.y, 5.20f);

    BufferedAction out[8];
    const int n = in.collectBuffered(5.25f, out, 8);
    REQUIRE(n == 1);
    REQUIRE(out[0].action == Action::WallPass);
}

TEST_CASE("swipe on the skill button maps to a step-over") {
    InputSystem in = makeSystem();
    const ButtonHit skill = in.buttonHit(Button::Skill);
    in.touchDown(4, skill.center.x, skill.center.y, 3.0f);
    in.touchMove(4, skill.center.x - 60.0f, skill.center.y, 3.1f);
    in.touchUp(4, skill.center.x - 60.0f, skill.center.y, 3.2f);

    BufferedAction out[8];
    const int n = in.collectBuffered(3.25f, out, 8);
    REQUIRE(n == 1);
    REQUIRE(out[0].action == Action::StepOverL);
}

TEST_CASE("swipe up on pass is a through ball") {
    InputSystem in = makeSystem();
    const ButtonHit pass = in.buttonHit(Button::Pass);
    in.touchDown(5, pass.center.x, pass.center.y, 4.0f);
    in.touchMove(5, pass.center.x, pass.center.y - 70.0f, 4.1f);
    in.touchUp(5, pass.center.x, pass.center.y - 70.0f, 4.2f);

    BufferedAction out[8];
    const int n = in.collectBuffered(4.25f, out, 8);
    REQUIRE(n == 1);
    REQUIRE(out[0].action == Action::ThroughBall);
}

TEST_CASE("two fingers are tracked independently") {
    InputSystem in = makeSystem();
    in.touchDown(1, 200.0f, 400.0f, 0.0f);   // joystick
    in.touchDown(9, 1100.0f, 600.0f, 0.0f);  // a button
    REQUIRE(in.stickActive());
    REQUIRE(in.fingers()[0].down);
    REQUIRE(in.fingers()[1].down);
    REQUIRE(in.fingers()[0].id == 1);
    REQUIRE(in.fingers()[1].id == 9);

    in.touchUp(1, 200.0f, 400.0f, 0.1f);
    REQUIRE_FALSE(in.stickActive());
    REQUIRE(in.fingers()[1].down);  // the other finger is unaffected
}

TEST_CASE("keyboard movement and sprint reach the command") {
    InputSystem in = makeSystem();
    in.beginFrame(0.0f);
    in.keyDown('w', 0.0f);
    in.keyDown('e', 0.0f);
    const PlayerCommand cmd = in.buildCommand(0.05f, false, false);
    REQUIRE(cmd.move.y < -0.9f);   // W is "up" on screen = -Z in world terms
    REQUIRE(cmd.sprint);
}

TEST_CASE("gamepad stick has its own dead zone") {
    InputSystem in = makeSystem();
    in.gamepadMove(0.02f, 0.0f);
    REQUIRE(in.buildCommand(0.0f, false, false).move.length() == Approx(0.0f));
    in.gamepadMove(0.8f, 0.0f);
    const Vec2 m = in.buildCommand(0.0f, false, false).move;
    REQUIRE(m.x > 0.7f);
}

TEST_CASE("left-handed layout mirrors the action cluster") {
    InputSystem right = makeSystem();
    right.setHandedness(Handedness::Right);
    InputSystem left = makeSystem();
    left.setHandedness(Handedness::Left);

    const float dx = left.buttonHit(Button::Shoot).center.x -
                     right.buttonHit(Button::Shoot).center.x;
    REQUIRE(std::abs(dx) > 100.0f);   // mirrored to the other side

    // both keep the shoot button inside the screen
    REQUIRE(left.buttonHit(Button::Shoot).center.x > 0.0f);
    REQUIRE(left.buttonHit(Button::Shoot).center.x < 1280.0f);
    REQUIRE(right.buttonHit(Button::Shoot).center.x < 1280.0f);
}

TEST_CASE("contextual buttons are flagged so the HUD can hide them") {
    InputSystem in = makeSystem();
    REQUIRE(in.buttonHit(Button::Header).contextual);
    REQUIRE(in.buttonHit(Button::Volley).contextual);
    REQUIRE_FALSE(in.buttonHit(Button::Shoot).contextual);
}

TEST_CASE("button scale and opacity sliders stay inside their ranges") {
    InputSystem in = makeSystem();
    in.setButtonScale(5.0f);
    REQUIRE(in.layout().buttonScale <= 1.6f);
    in.setButtonScale(0.1f);
    REQUIRE(in.layout().buttonScale >= 0.7f);
    in.setButtonOpacity(0.05f);
    REQUIRE(in.layout().buttonOpacity >= 0.4f);
    in.setButtonOpacity(0.99f);
    REQUIRE(in.layout().buttonOpacity <= 1.0f);
}
