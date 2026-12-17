#include "input/input.hpp"

#include <cmath>
#include <cstring>

namespace homti::input {
namespace {

/// What a clean tap of `b` queues (used by press/release pairing).
Action tapAction(Button b) {
    switch (b) {
        case Button::Pass:
            return Action::Pass;
        case Button::Shoot:
            return Action::Shoot;
        case Button::Sprint:
            return Action::Sprint;
        case Button::Skill:
            return Action::SkillFeint;
        case Button::Tackle:
            return Action::Tackle;
        case Button::Switch:
            return Action::SwitchPlayer;
        case Button::Pause:
            return Action::Pause;
        case Button::Header:
            return Action::Header;
        case Button::Volley:
            return Action::Volley;
        case Button::Count:
            break;
    }
    return Action::SkillFeint;
}

Action doubleTapAction(Button b) {
    switch (b) {
        case Button::Skill:
            return Action::Roulette;
        case Button::Tackle:
            return Action::SlideTackle;
        case Button::Pass:
            return Action::WallPass;
        case Button::Shoot:
            return Action::Shoot;
        default:
            return Action::SkillFeint;
    }
}

// Design-space button geometry (logical px at dpScale = 1, 1280x720 reference).
// Positions are expressed from the bottom-right corner so that flipping
// handedness mirrors the whole cluster.
struct DesignButton {
    float dxFromRight;
    float dyFromBottom;
    float radius;
    Button id;
};

// Order matters: biggest/primary closest to the thumb corner.
constexpr DesignButton kDesign[] = {
    {118.0f, 92.0f, 52.0f, Button::Shoot},   // large, bottom right
    {36.0f, 168.0f, 44.0f, Button::Pass},    // left of shoot
    {188.0f, 176.0f, 36.0f, Button::Sprint}, // above shoot
    {104.0f, 248.0f, 36.0f, Button::Skill},  // above pass
    {252.0f, 96.0f, 34.0f, Button::Tackle},  // outer edge
    {258.0f, 244.0f, 30.0f, Button::Switch},
    {36.0f, 36.0f, 26.0f, Button::Pause},    // top-left of cluster → set below
    {196.0f, 300.0f, 34.0f, Button::Header}, // contextual
    {44.0f, 320.0f, 34.0f, Button::Volley},  // contextual
};

constexpr int kKeyTableSize = 512;

} // namespace

const char* buttonName(Button b) {
    switch (b) {
        case Button::Pass:
            return "pass";
        case Button::Shoot:
            return "shoot";
        case Button::Sprint:
            return "sprint";
        case Button::Skill:
            return "skill";
        case Button::Tackle:
            return "tackle";
        case Button::Switch:
            return "switch";
        case Button::Pause:
            return "pause";
        case Button::Header:
            return "header";
        case Button::Volley:
            return "volley";
        case Button::Count:
            break;
    }
    return "unknown";
}

const char* phaseName(ButtonPhase p) {
    switch (p) {
        case ButtonPhase::Down:
            return "down";
        case ButtonPhase::Up:
            return "up";
        case ButtonPhase::Hold:
            return "hold";
        case ButtonPhase::DoubleTap:
            return "double_tap";
        case ButtonPhase::SwipeLeft:
            return "swipe_left";
        case ButtonPhase::SwipeRight:
            return "swipe_right";
        case ButtonPhase::SwipeBack:
            return "swipe_back";
        case ButtonPhase::SwipeForward:
            return "swipe_forward";
    }
    return "unknown";
}

Action actionForKey(int keycode) {
    switch (keycode) {
        case 'w':
        case 'W':
            return Action::Move; // direction handled by keys
        case 'a':
        case 'A':
            return Action::Move;
        case 's':
        case 'S':
            return Action::Move;
        case 'd':
        case 'D':
            return Action::Move;
        case 'j':
        case 'J':
            return Action::Pass;
        case 'k':
        case 'K':
            return Action::Shoot;
        case ' ':
            return Action::Shoot;
        case 'l':
        case 'L':
            return Action::SkillFeint;
        case 'i':
        case 'I':
            return Action::Header;
        case 'e':
        case 'E':
            return Action::Sprint;
        case 'q':
        case 'Q':
            return Action::SwitchPlayer;
        case 'c':
        case 'C':
            return Action::Tackle;
        case 27:
            return Action::Pause; // ESC
        default:
            return Action::Count;
    }
}

InputSystem::InputSystem() {
    for (int i = 0; i < static_cast<int>(Button::Count); ++i) {
        held_[i] = false;
        suppressUp_[i] = false;
        heldSince_[i] = -1.0f;
        lastUpTime_[i] = -10.0f;
        doublePending_[i] = false;
    }
    for (int i = 0; i < kKeyTableSize; ++i)
        keyAction_[i] = -1;
    recomputeLayout();
}

void InputSystem::recomputeLayout() {
    const float w = layout_.viewportW;
    const float h = layout_.viewportH;
    const float s = layout_.dpScale * layout_.buttonScale;
    const bool left = layout_.handedness == Handedness::Left;
    const float right = left ? layout_.safe.left : layout_.safe.right;
    const float leftInset = left ? layout_.safe.right : layout_.safe.left;

    for (const DesignButton& d : kDesign) {
        ButtonHit hit;
        float xFromRight = d.dxFromRight * s;
        if (d.id == Button::Pause) {
            // pause lives top-left regardless of handedness
            hit.center = {leftInset + d.dxFromRight * s, d.dyFromBottom * s};
            hit.radius = d.radius * s;
            hits_[static_cast<int>(d.id)] = hit;
            continue;
        }
        if (left)
            xFromRight = w - (w - xFromRight); // mirror horizontally
        const float cx = left ? (leftInset + d.dxFromRight * s) : (w - right - xFromRight);
        const float cy = h - layout_.safe.bottom - d.dyFromBottom * s;
        hit.center = {cx, cy};
        hit.radius = d.radius * s;
        hit.contextual = (d.id == Button::Header || d.id == Button::Volley);
        hits_[static_cast<int>(d.id)] = hit;
    }
    // Pause sits at the top-left of the screen, not the bottom cluster.
    ButtonHit pause = hits_[static_cast<int>(Button::Pause)];
    pause.center = {leftInset + 40.0f * s, layout_.safe.top + 40.0f * s};
    pause.radius = 26.0f * s;
    hits_[static_cast<int>(Button::Pause)] = pause;
}

void InputSystem::setHandedness(Handedness h) {
    layout_.handedness = h;
    recomputeLayout();
}

void InputSystem::setViewport(float w, float h, SafeArea safe) {
    layout_.viewportW = w > 1.0f ? w : 1.0f;
    layout_.viewportH = h > 1.0f ? h : 1.0f;
    layout_.safe = safe;
    layout_.dpScale = math::minf(w / 1280.0f, h / 720.0f);
    if (layout_.dpScale <= 0.0f)
        layout_.dpScale = 1.0f;
    recomputeLayout();
}

void InputSystem::beginFrame(float now) {
    now_ = now;
    for (int i = 0; i < kMaxFingers; ++i) {
        fingers_[i].prev = fingers_[i].pos;
    }
}

int InputSystem::fingerIndex(int id) const {
    for (int i = 0; i < kMaxFingers; ++i) {
        if (fingers_[i].down && fingers_[i].id == id)
            return i;
    }
    return -1;
}

int InputSystem::allocFinger(int id) {
    for (int i = 0; i < kMaxFingers; ++i) {
        if (!fingers_[i].down) {
            fingers_[i] = Finger{};
            fingers_[i].id = id;
            fingers_[i].down = true;
            return i;
        }
    }
    return -1;
}

ButtonHit InputSystem::buttonHit(Button b) const {
    return hits_[static_cast<int>(b)];
}

bool InputSystem::buttonHeld(Button b) const {
    return held_[static_cast<int>(b)];
}

void InputSystem::pressButton(Button b, float now) {
    const int i = static_cast<int>(b);
    if (held_[i])
        return;
    held_[i] = true;
    heldSince_[i] = now;
    if (doublePending_[i]) {
        // second tap inside the window: upgrade the queued tap instead of
        // queueing a second action, and swallow the matching release
        replaceLastAction(tapAction(b), doubleTapAction(b), now);
        doublePending_[i] = false;
        suppressUp_[i] = true;
    } else {
        suppressUp_[i] = false;
    }
}

void InputSystem::releaseButton(Button b, float now, bool swiped, math::Vec2 delta) {
    const int i = static_cast<int>(b);
    if (!held_[i])
        return;
    const float heldFor = now - heldSince_[i];
    held_[i] = false;
    heldSince_[i] = -1.0f;

    if (suppressUp_[i]) {
        // the double tap already fired on press; do not emit a second action
        suppressUp_[i] = false;
        lastUpTime_[i] = now;
        return;
    }

    if (swiped && delta.length() >= layout_.swipeMinPx) {
        const float ax = math::absv(delta.x);
        const float ay = math::absv(delta.y);
        if (b == Button::Pass) {
            // swipe up on pass = through ball (brief §P)
            pushAction(delta.y < -layout_.swipeMinPx ? Action::ThroughBall : Action::PassLong,
                       now,
                       delta.y);
        } else if (ax >= ay) {
            pushAction(delta.x < 0.0f ? Action::StepOverL : Action::StepOverR, now, delta.x);
        } else {
            pushAction(delta.y > 0.0f ? Action::DragBack : Action::Nutmeg, now, delta.y);
        }
        return;
    }

    if (b == Button::Shoot) {
        // released: gameplay reads shootPower from the held duration itself
        pushAction(Action::Shoot, now, heldFor);
        return;
    }

    if (b == Button::Pass) {
        if (heldFor < layout_.holdThreshold) {
            if (doublePending_[i]) {
                // second tap inside the window upgrades the pending pass to a
                // wall pass instead of queueing a second action
                replaceLastAction(Action::Pass, Action::WallPass, now);
                doublePending_[i] = false;
            } else {
                doublePending_[i] = true;
                pushAction(Action::Pass, now, 0.0f); // fires immediately (≤80 ms)
            }
        } else {
            pushAction(Action::PassLong, now, heldFor);
        }
        lastUpTime_[i] = now;
        return;
    }

    // generic tap (skill / tackle / switch / pause / contextual)
    pushAction(tapAction(b), now, heldFor);
    lastUpTime_[i] = now;
}

void InputSystem::pushAction(Action a, float now, float aux) {
    if (bufferCount_ >= static_cast<int>(sizeof(buffer_) / sizeof(buffer_[0])))
        return;
    const int idx = (bufferHead_ + bufferCount_) % 32;
    buffer_[idx].action = a;
    buffer_[idx].time = now;
    buffer_[idx].aux = aux;
    buffer_[idx].valid = true;
    ++bufferCount_;
}

void InputSystem::replaceLastAction(Action expected, Action replacement, float now) {
    if (bufferCount_ == 0) {
        pushAction(replacement, now, 0.0f);
        return;
    }
    const int idx = (bufferHead_ + bufferCount_ - 1) % 32;
    if (buffer_[idx].valid && buffer_[idx].action == expected) {
        buffer_[idx].action = replacement;
        buffer_[idx].time = now;
    } else {
        pushAction(replacement, now, 0.0f);
    }
}

int InputSystem::collectBuffered(float now, BufferedAction* out, int maxOut) const {
    int n = 0;
    for (int i = 0; i < bufferCount_ && n < maxOut; ++i) {
        const BufferedAction& a = buffer_[(bufferHead_ + i) % 32];
        if (!a.valid)
            continue;
        if (now - a.time <= layout_.bufferSeconds)
            out[n++] = a;
    }
    return n;
}

// ---------------------------------------------------------------------------
// touch feed
// ---------------------------------------------------------------------------
void InputSystem::touchDown(int fingerId, float x, float y, float now) {
    int idx = fingerIndex(fingerId);
    if (idx < 0)
        idx = allocFinger(fingerId);
    if (idx < 0)
        return;
    Finger& f = fingers_[idx];
    f.down = true;
    f.id = fingerId;
    f.start = {x, y};
    f.pos = {x, y};
    f.prev = {x, y};
    f.downTime = now;
    f.isJoystick = false;
    f.swiped = false;

    // Left 45% of the screen starts the floating joystick (brief §P).
    const float stickZone = layout_.viewportW * 0.45f;
    if (x <= stickZone && !stickActive_) {
        stickActive_ = true;
        stickFinger_ = fingerId;
        stickOrigin_ = {x, y};
        stickValue_ = {0.0f, 0.0f};
        f.isJoystick = true;
        return;
    }

    // Otherwise try a button.
    for (int b = 0; b < static_cast<int>(Button::Count); ++b) {
        const ButtonHit& hit = hits_[b];
        const float dx = x - hit.center.x;
        const float dy = y - hit.center.y;
        if (dx * dx + dy * dy <= hit.radius * hit.radius) {
            if (hit.contextual)
                continue; // only shown when legal (buildCommand)
            pressButton(static_cast<Button>(b), now);
            return;
        }
    }
}

void InputSystem::touchMove(int fingerId, float x, float y, float /*now*/) {
    const int idx = fingerIndex(fingerId);
    if (idx < 0)
        return;
    Finger& f = fingers_[idx];
    f.prev = f.pos;
    f.pos = {x, y};

    if (f.isJoystick && stickActive_ && stickFinger_ == fingerId) {
        math::Vec2 delta = f.pos - stickOrigin_;
        const float maxR = layout_.stickMaxRadiusPx * layout_.dpScale;
        const float len = delta.length();
        if (len > layout_.swipeMinPx)
            f.swiped = true;
        if (len > maxR) {
            // drag the origin with the thumb so the stick never "hits a wall"
            stickOrigin_ = f.pos - delta.normalized() * maxR;
            delta = f.pos - stickOrigin_;
        }
        const float r = math::minf(delta.length(), maxR);
        if (r <= maxR * layout_.stickDeadZone) {
            stickValue_ = {0.0f, 0.0f};
        } else {
            const float t =
                (r - maxR * layout_.stickDeadZone) / (maxR * (1.0f - layout_.stickDeadZone));
            const float curved = math::clampf(
                layout_.stickCurve >= 1.0f ? std::pow(t, layout_.stickCurve) : t, 0.0f, 1.0f);
            stickValue_ = delta.normalized() * curved;
        }
    }
}

void InputSystem::touchUp(int fingerId, float x, float y, float now) {
    const int idx = fingerIndex(fingerId);
    if (idx < 0)
        return;
    Finger& f = fingers_[idx];
    f.pos = {x, y};
    const math::Vec2 delta = f.pos - f.start;
    const bool swiped = f.swiped || delta.length() >= layout_.swipeMinPx;

    if (f.isJoystick && stickFinger_ == fingerId) {
        stickActive_ = false;
        stickFinger_ = -1;
        stickValue_ = {0.0f, 0.0f};
    } else if (swiped) {
        // swipe that started on a button → skill gesture
        for (int b = 0; b < static_cast<int>(Button::Count); ++b) {
            const ButtonHit& hit = hits_[b];
            const float dx = f.start.x - hit.center.x;
            const float dy = f.start.y - hit.center.y;
            if (dx * dx + dy * dy <= hit.radius * hit.radius) {
                releaseButton(static_cast<Button>(b), now, true, delta);
                break;
            }
        }
    } else {
        for (int b = 0; b < static_cast<int>(Button::Count); ++b) {
            if (!held_[b])
                continue;
            const ButtonHit& hit = hits_[b];
            const float dx = x - hit.center.x;
            const float dy = y - hit.center.y;
            // release inside a slightly grown hit box still counts as a tap
            const float r = hit.radius * 1.15f;
            if (dx * dx + dy * dy <= r * r) {
                releaseButton(static_cast<Button>(b), now, false, delta);
                break;
            }
        }
    }

    f.down = false;
    f.id = -1;
    f.isJoystick = false;
}

// ---------------------------------------------------------------------------
// keyboard / gamepad
// ---------------------------------------------------------------------------
void InputSystem::keyDown(int keycode, float now) {
    if (keycode < 0 || keycode >= kKeyTableSize)
        return;
    if (keyDown_[keycode])
        return; // debounce auto-repeat
    keyDown_[keycode] = true;
    const Action a = actionForKey(keycode);
    if (a != Action::Count)
        pushAction(a, now, 0.0f);
}

void InputSystem::keyUp(int keycode, float now) {
    if (keycode < 0 || keycode >= kKeyTableSize)
        return;
    keyDown_[keycode] = false;
    (void)now;
}

void InputSystem::gamepadMove(float x, float y) {
    const float len2 = x * x + y * y;
    if (len2 < layout_.stickDeadZone * layout_.stickDeadZone) {
        padMove_ = {0.0f, 0.0f};
        return;
    }
    padMove_ = {math::clampf(x, -1.0f, 1.0f), math::clampf(y, -1.0f, 1.0f)};
}

void InputSystem::gamepadButton(Button b, bool down, float now) {
    const int i = static_cast<int>(b);
    if (down && !padHeld_[i]) {
        padHeld_[i] = true;
        pressButton(b, now);
    } else if (!down && padHeld_[i]) {
        padHeld_[i] = false;
        releaseButton(b, now, false, {0.0f, 0.0f});
    }
}

// ---------------------------------------------------------------------------
// command assembly
// ---------------------------------------------------------------------------
PlayerCommand InputSystem::buildCommand(float now, bool ballNearHead, bool ballNearFeet) const {
    PlayerCommand cmd;

    // --- movement: touch stick, else keyboard WASD, else gamepad ------------
    // char literals are not valid subscripts (they can be negative on some
    // targets); go through unsigned char so every toolchain is happy.
    const auto key = [this](char c) {
        return keyDown_[static_cast<unsigned char>(c)];
    };
    math::Vec2 move = stickValue_;
    if (move.lengthSq() < 1e-6f) {
        math::Vec2 k{0.0f, 0.0f};
        if (key('w') || key('W'))
            k.y -= 1.0f;
        if (key('s') || key('S'))
            k.y += 1.0f;
        if (key('a') || key('A'))
            k.x -= 1.0f;
        if (key('d') || key('D'))
            k.x += 1.0f;
        if (k.lengthSq() > 0.0f)
            move = k.normalized();
    }
    if (move.lengthSq() < 1e-6f)
        move = padMove_;
    cmd.move = move;

    // --- sprint ------------------------------------------------------------
    bool sprint = held_[static_cast<int>(Button::Sprint)];
    if (!sprint) {
        // keyboard: E held
        sprint = key('e') || key('E');
    }
    cmd.sprint = sprint;

    // --- shoot power grows while held ---------------------------------------
    const int shootIdx = static_cast<int>(Button::Shoot);
    cmd.shootHeld = held_[shootIdx];
    if (cmd.shootHeld) {
        const float heldFor = now - heldSince_[shootIdx];
        // full power at 0.5 s (open-soccer CHARGE_FULL)
        cmd.shootPower = math::clampf(heldFor / 0.5f, 0.05f, 1.0f);
    } else {
        cmd.shootPower = 0.0f;
    }

    cmd.contextualHeader = ballNearHead;
    cmd.contextualVolley = ballNearHead && !ballNearFeet;

    cmd.bufferedCount = collectBuffered(
        now, cmd.buffered, static_cast<int>(sizeof(cmd.buffered) / sizeof(cmd.buffered[0])));
    return cmd;
}

} // namespace homti::input
