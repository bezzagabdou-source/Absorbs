#include "reder/ball.h"
#include <cstdlib>

namespace reder {

namespace {
constexpr float kGravity = 9.81f;
constexpr float kAirDrag = 0.018f;   // quadratic-ish drag coefficient
constexpr float kMagnus = 0.0021f;   // spin -> lateral force
constexpr float kBounceRest = 0.62f; // ground restitution
constexpr float kRollFriction = 0.55f;   // m/s^2 deceleration on ground
constexpr float kSpinDecay = 1.4f;   // 1/s spin decay
constexpr float kSpinBounceLoss = 0.75f;
} // namespace

void Ball::reset(const Vec3& p) {
    pos = p;
    vel = {0, 0, 0};
    spin = {0, 0, 0};
    inNet = false;
    netShake = 0.f;
    lastKickPower = 0.f;
}

void Ball::kick(const Vec3& impulse, const Vec3& spinImpulse, float power) {
    vel += impulse;
    spin += spinImpulse;
    inNet = false;
    lastKickPower = power;
    lastKickDir = impulse.flat().normalized();
}

void Ball::step(float dt) {
    if (dt <= 0.f) return;
    if (dt > 0.05f) dt = 0.05f;

    if (inNet) {
        // Inside the net: strong damping + spring back inside the net box
        vel *= std::max(0.f, 1.f - 6.f * dt);
        pos += vel * dt;
        if (pos.y > radius) vel.y -= kGravity * dt;
        pos.y = std::max(pos.y, radius * 0.6f);
        netShake = std::max(0.f, netShake - 1.2f * dt);
        spin *= std::max(0.f, 1.f - 4.f * dt);
        return;
    }

    // --- forces ---
    Vec3 accel{0.f, -kGravity, 0.f};
    float speed = vel.len();
    if (speed > 1e-4f) {
        // air drag ~ -k * |v| * v
        accel += vel * (-kAirDrag * speed);
        // Magnus: F ~ spin x v  (keeps shots curving — free kicks / driven shots)
        Vec3 mg = spin.cross(vel) * kMagnus;
        accel += mg;
    }

    vel += accel * dt;
    pos += vel * dt;

    // spin decay
    spin *= std::max(0.f, 1.f - kSpinDecay * dt);

    // --- ground ---
    if (pos.y < radius) {
        pos.y = radius;
        if (vel.y < 0.f) {
            float impact = -vel.y;
            vel.y = impact * kBounceRest;
            // friction on bounce kills horizontal a bit, converts to spin
            vel.x *= 0.92f;
            vel.z *= 0.92f;
            spin.x += vel.z / radius * 0.05f;
            spin.z -= vel.x / radius * 0.05f;
            if (impact < 0.6f) vel.y = 0.f; // settle
        }
        // rolling friction + spin coupling
        Vec3 horiz{vel.x, 0.f, vel.z};
        float hs = horiz.len();
        if (hs > 1e-4f) {
            float dec = kRollFriction * dt;
            float ns = std::max(0.f, hs - dec);
            vel.x = vel.x / hs * ns;
            vel.z = vel.z / hs * ns;
        } else {
            vel.x = vel.z = 0.f;
        }
        netShake = std::max(0.f, netShake - 1.5f * dt);
    }

    if (netShake > 0.f) netShake = std::max(0.f, netShake - 1.5f * dt);
}

bool Ball::crossedX(float plane, float fromX) const {
    return (fromX - plane) * (pos.x - plane) < 0.f;
}

} // namespace reder
