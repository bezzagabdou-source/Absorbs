#pragma once
// REDER BALL — realistic ball physics: gravity, drag, Magnus spin, bounce, rolling.
#include "vec3.h"

namespace reder {

struct Ball {
    Vec3 pos{0.f, 0.11f, 0.f};
    Vec3 vel{0.f, 0.f, 0.f};
    Vec3 spin{0.f, 0.f, 0.f}; // rad/s around axes (x=roll about X, z about Z ... used for Magnus)
    float radius = 0.11f;     // size-5 ball
    float mass = 0.43f;       // kg
    bool inNet = false;       // caught by net (damped)
    float netShake = 0.f;     // 0..1 net vibration energy after impact
    float lastKickPower = 0.f;
    Vec3 lastKickDir{0, 0, 0};

    void reset(const Vec3& p);
    // impulse: m/s change of velocity; spinImpulse: rad/s change of angular velocity
    void kick(const Vec3& impulse, const Vec3& spinImpulse, float power);
    void step(float dt);
    // true if ball crossed a plane (used by match for goal/out detection)
    bool crossedX(float plane, float fromX) const;
};

} // namespace reder
