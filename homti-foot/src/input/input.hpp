// Homti Engine — input: touch pointers (per finger id), floating joystick,
// right-hand button cluster, keyboard and gamepad mapping, safe areas.
// Platform layers (JNI / iOS shell / desktop window) feed pointer events in
// screen space; gameplay consumes a normalised PlayerCommand.
//
// Reference patterns: godot-demo-projects/mobile/multitouch_view (finger ids),
// OpenPitchbox src/game/touch_controls.gd (floating stick + safe area),
// docs/UI_REFERENCES.md (button layout, 50 ms feedback).
#pragma once

#include <cstdint>

#include "core/math.hpp"

namespace homti::input {

inline constexpr int kMaxFingers = 10;

enum class Button : std::uint8_t {
    Pass = 0,
    Shoot,
    Sprint,
    Skill,
    Tackle,
    Switch,
    Pause,
    Header,     // contextual
    Volley,     // contextual
    Count,
};

enum class ButtonPhase : std::uint8_t {
    Down = 0,
    Up,           // clean tap (inside button, no swipe)
    Hold,         // still held after holdThreshold
    DoubleTap,
    SwipeLeft,
    SwipeRight,
    SwipeBack,
    SwipeForward,
};

const char* buttonName(Button b);
const char* phaseName(ButtonPhase p);

enum class Action : std::uint8_t {
    Move = 0,
    Sprint,
    Pass,
    PassLong,
    ThroughBall,
    WallPass,
    Shoot,
    SkillFeint,
    StepOverL,
    StepOverR,
    DragBack,
    Roulette,
    Nutmeg,
    Tackle,
    SlideTackle,
    SwitchPlayer,
    Header,
    Volley,
    Pause,
    Count,
};

/// A single commanded action with a timestamp, buffered for `bufferSeconds`.
struct BufferedAction {
    Action action = Action::Move;
    float time = -1.0f;       // sim/real time when pressed
    float aux = 0.0f;         // power / swipe direction
    bool valid = false;
};

/// What the gameplay layer reads each frame.
struct PlayerCommand {
    math::Vec2 move{0.0f, 0.0f};   // normalised, length <= 1
    bool sprint = false;
    bool shootHeld = false;
    float shootPower = 0.0f;       // 0..1, grows while held
    bool contextualHeader = false;
    bool contextualVolley = false;
    /// Buffered taps (150 ms window) — used for first-time kicks.
    BufferedAction buffered[8] = {};
    int bufferedCount = 0;
};

struct SafeArea {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
};

enum class Handedness : std::uint8_t { Right = 0, Left };

/// Layout of the touch controls in logical pixels.
struct TouchLayout {
    float viewportW = 1280.0f;
    float viewportH = 720.0f;
    float dpScale = 1.0f;          // 1.0 = design resolution
    Handedness handedness = Handedness::Right;
    SafeArea safe{};

    // joystick
    float stickDeadZone = 0.08f;   // fraction of radius
    float stickMaxRadiusPx = 70.0f;
    float stickCurve = 1.4f;       // >1 = softer around centre
    bool stickEaseOut = true;

    // buttons (centre in logical px, recomputed on resize)
    float buttonScale = 1.0f;      // user size slider 0.7..1.6
    float buttonOpacity = 0.85f;   // user opacity slider 0.4..1.0

    // timings
    float holdThreshold = 0.18f;   // seconds before Hold
    float doubleTapWindow = 0.25f; // seconds between taps for a double tap
    float bufferSeconds = 0.15f;   // input buffering (brief §P: 150 ms)
    float swipeMinPx = 28.0f;
};

/// Per-finger tracking (pattern: godot multitouch_view/touch_helper.gd).
struct Finger {
    int id = -1;
    bool down = false;
    math::Vec2 start{0.0f, 0.0f};
    math::Vec2 pos{0.0f, 0.0f};
    math::Vec2 prev{0.0f, 0.0f};
    float downTime = 0.0f;
    bool isJoystick = false;
    bool swiped = false;
};

struct ButtonHit {
    math::Vec2 center{0.0f, 0.0f};
    float radius = 40.0f;
    bool contextual = false;   // only shown when the context allows
};

class InputSystem {
public:
    InputSystem();

    // --- platform feed -----------------------------------------------------
    void setViewport(float w, float h, SafeArea safe = {});
    void setHandedness(Handedness h);
    void setButtonScale(float s) { layout_.buttonScale = math::clampf(s, 0.7f, 1.6f); }
    void setButtonOpacity(float o) { layout_.buttonOpacity = math::clampf(o, 0.4f, 1.0f); }

    void touchDown(int fingerId, float x, float y, float now);
    void touchMove(int fingerId, float x, float y, float now);
    void touchUp(int fingerId, float x, float y, float now);

    void keyDown(int keycode, float now);
    void keyUp(int keycode, float now);
    void gamepadMove(float x, float y);   // normalised stick
    void gamepadButton(Button b, bool down, float now);

    /// Clears per-frame edges; call once before feeding this frame's events.
    void beginFrame(float now);

    // --- queries -----------------------------------------------------------
    /// Build the command for the human player. `context` tells which
    /// contextual buttons are currently legal.
    PlayerCommand buildCommand(float now, bool ballNearHead, bool ballNearFeet) const;

    const TouchLayout& layout() const { return layout_; }
    const Finger* fingers() const { return fingers_; }

    /// Debug/UI: current joystick state (active, origin, value).
    bool stickActive() const { return stickActive_; }
    math::Vec2 stickOrigin() const { return stickOrigin_; }
    math::Vec2 stickValue() const { return stickValue_; }

    /// Centre + radius of a button in logical pixels (for the HUD renderer).
    ButtonHit buttonHit(Button b) const;

    /// True while the button is held down.
    bool buttonHeld(Button b) const;

    /// Pumps buffered actions that are still inside their 150 ms window.
    int collectBuffered(float now, BufferedAction* out, int maxOut) const;

private:
    void recomputeLayout();
    int fingerIndex(int id) const;
    int allocFinger(int id);
    void pressButton(Button b, float now);
    void releaseButton(Button b, float now, bool swiped, math::Vec2 delta);
    void pushAction(Action a, float now, float aux = 0.0f);
    void replaceLastAction(Action expected, Action replacement, float now);

    TouchLayout layout_{};
    Finger fingers_[kMaxFingers];

    // joystick
    bool stickActive_ = false;
    int stickFinger_ = -1;
    math::Vec2 stickOrigin_{0.0f, 0.0f};
    math::Vec2 stickValue_{0.0f, 0.0f};

    // buttons
    bool held_[static_cast<int>(Button::Count)] = {};
    bool suppressUp_[static_cast<int>(Button::Count)] = {};
    float heldSince_[static_cast<int>(Button::Count)] = {};
    float lastUpTime_[static_cast<int>(Button::Count)] = {};
    bool doublePending_[static_cast<int>(Button::Count)] = {};
    ButtonHit hits_[static_cast<int>(Button::Count)];

    // keyboard
    bool keyDown_[512] = {};
    int keyAction_[512];           // Action index or -1

    // gamepad
    math::Vec2 padMove_{0.0f, 0.0f};
    bool padHeld_[static_cast<int>(Button::Count)] = {};

    // action buffer (ring)
    BufferedAction buffer_[32] = {};
    int bufferHead_ = 0;
    int bufferCount_ = 0;

    float now_ = 0.0f;
};

/// Default keyboard mapping (desktop testing, brief §P/§Q).
/// Returns the Action for a key code, or Action::Count when unmapped.
Action actionForKey(int keycode);

}  // namespace homti::input
