// Homti Engine — ball solver.
// Size-5 street ball: gravity, air drag, Magnus spin, rolling resistance per
// surface, restitution per surface, continuous collision via sub-stepping
// (pattern taken from OpenPitchbox `ball.gd`: n = ceil(speed*dt / maxStep)),
// speed clamp, NaN guards, sleeping. Deterministic given a seeded RNG.
#pragma once

#include <cstdint>

#include "core/math.hpp"
#include "core/rng.hpp"
#include "ecs/world.hpp"
#include "physics/materials.hpp"

namespace homti::physics {

/// Tunables — the defaults are the brief's appendix D values; they are loaded
/// from data/balance.json at startup (see `applyBalance`).
struct BallParams {
    float massKg = 0.43f;
    float radius = 0.11f;
    float dragCoefficient = 0.25f;
    float magnusCoefficient = 0.012f; // m^2, tuned by playtest (a = k * w x v)
    float gravity = 16.0f;            // m/s² (arcade-anchored, see GDD §9)
    float maxSpeed = 40.0f;           // m/s — CCD is proven at this speed
    float maxStepMeters = 0.10f;      // sub-step length (anti-tunnel)
    float groundRestitution = 0.78f;  // asphalt (overridden per surface)
    float airDamping = 0.02f;         // per-second velocity scale loss
    float spinDecay = 1.2f;           // 1/s
    float maxSpin = 80.0f;            // rad/s hard cap
    float sleepSpeed = 0.05f;         // below this the ball sleeps
};

struct BallState {
    math::Vec3 pos{0.0f, 0.11f, 0.0f};
    math::Vec3 vel{0.0f, 0.0f, 0.0f};
    math::Vec3 spin{0.0f, 0.0f, 0.0f}; // rad/s, sign follows the right-hand rule
    bool onGround = false;
    bool asleep = false;
    Surface groundSurface = Surface::Asphalt;
    std::uint32_t bounces = 0;
    float rollDistance = 0.0f;
};

/// Static scenery the ball can hit.
struct BoxCollider {
    math::Vec3 min{0.0f, 0.0f, 0.0f};
    math::Vec3 max{0.0f, 0.0f, 0.0f};
    Surface surface = Surface::Concrete;
    std::uint8_t solid = 1; // 0 = trigger (e.g. goal volume)
    std::uint8_t id = 0;
};

inline constexpr int kMaxBoxes = 128;

/// The street: ground plane + walls + props, all inside one axis-aligned bound.
struct CollisionWorld {
    BoxCollider boxes[kMaxBoxes] = {};
    int boxCount = 0;
    // playable bounds (the ball is clamped / bounces here)
    float minX = -14.0f;
    float maxX = 14.0f;
    float minZ = -5.5f;
    float maxZ = 5.5f;
    Surface ground = Surface::Asphalt;
    /// Beyond this height the ball is "lost" (over the roof line, GDD §9).
    float lostHeight = 14.0f;

    bool add(const BoxCollider& b) {
        if (boxCount >= kMaxBoxes)
            return false;
        boxes[boxCount++] = b;
        return true;
    }
    void clear() { boxCount = 0; }
};

struct BallImpact {
    enum class Kind : std::uint8_t { Bounce, HitBox, Lost, Sleep } kind;
    Surface surface = Surface::Asphalt;
    float speed = 0.0f;
    math::Vec3 point{0.0f, 0.0f, 0.0f};
    math::Vec3 normal{0.0f, 1.0f, 0.0f};
};

/// Sink for impacts produced during a step (fixed capacity, no allocation).
class ImpactSink {
public:
    void clear() { count_ = 0; }
    void push(const BallImpact& i) {
        if (count_ < kMax)
            items_[count_++] = i;
    }
    int count() const { return count_; }
    const BallImpact& at(int i) const { return items_[i]; }
    static constexpr int kMax = 32;

private:
    BallImpact items_[kMax] = {};
    int count_ = 0;
};

class BallSolver {
public:
    BallSolver() = default;

    void setParams(const BallParams& p) { params_ = p; }
    const BallParams& params() const { return params_; }

    /// Advance one fixed tick (1/60 s). Internal sub-stepping guarantees no
    /// tunneling at `params_.maxSpeed`.
    void step(
        BallState& s, float dt, const CollisionWorld& world, ImpactSink& impacts, rng::Rng& rng);

    /// Instantly stop the ball (goal reset, fetch animation end).
    void reset(BallState& s, math::Vec3 at) const;

    /// Apply a kick impulse. `spinFromOffset` in [-1,1] adds side-spin for curve.
    void kick(BallState& s,
              math::Vec3 direction,
              float power,
              float spinFromOffset,
              float backSpin = 0.0f) const;

    /// Force the ball to a position (used by tests and the "kid fetches" rule).
    void teleport(BallState& s, math::Vec3 at) const;

private:
    void integrate(
        BallState& s, float dt, const CollisionWorld& world, ImpactSink& impacts, rng::Rng& rng);
    void collideGround(BallState& s, float dt, ImpactSink& impacts, rng::Rng& rng);
    void collideBoxes(BallState& s, const CollisionWorld& world, ImpactSink& impacts);
    void collideBounds(BallState& s, const CollisionWorld& world, ImpactSink& impacts);

    BallParams params_{};
};

} // namespace homti::physics
