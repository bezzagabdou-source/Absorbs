#include "physics/ball.hpp"

namespace homti::physics {
namespace {

using math::Vec3;

/// Reflect `v` about unit normal `n` with restitution `e`, damping tangential
/// component (pattern: OpenPitchbox `_reflect`, tangential damping 0.96).
Vec3 reflectWithRestitution(const Vec3& v, const Vec3& n, float e, float tangentialDamping) {
    const float vn = v.dot(n);
    if (vn >= 0.0f) return v;
    Vec3 out = v - n * (vn * (1.0f + e));
    // split into normal / tangential and damp the tangential part
    const Vec3 normalPart = n * out.dot(n);
    const Vec3 tangentPart = out - normalPart;
    return normalPart + tangentPart * tangentialDamping;
}

}  // namespace

void BallSolver::reset(BallState& s, Vec3 at) const {
    s.pos = at;
    s.vel = {0.0f, 0.0f, 0.0f};
    s.spin = {0.0f, 0.0f, 0.0f};
    s.onGround = true;
    s.asleep = false;
}

void BallSolver::teleport(BallState& s, Vec3 at) const {
    reset(s, at);
}

void BallSolver::kick(BallState& s, Vec3 direction, float power, float spinFromOffset,
                      float backSpin) const {
    Vec3 dir = direction;
    dir.y = math::maxf(dir.y, -0.2f);  // never drive a ground ball straight down
    const Vec3 d = dir.normalized();
    if (d.lengthSq() < 0.5f) return;

    const float speed = math::clampf(power, 0.0f, params_.maxSpeed);
    s.vel += d * speed;
    s.asleep = false;

    // Spin axes (brief §AD):
    //  * side spin  -> about the vertical axis  -> sideways Magnus (curve)
    //  * back spin  -> about the axis perpendicular to travel in the horizontal
    //                 plane -> upward Magnus (chip stays aloft)
    const Vec3 up{0.0f, 1.0f, 0.0f};
    const Vec3 axisSide = up;
    const Vec3 axisBack = d.cross(up);
    s.spin += axisSide * (spinFromOffset * speed * 1.6f);
    s.spin += axisBack * (backSpin * speed * 1.2f);

    // clamp so a kick can never inject runaway spin energy
    const float spinLen = s.spin.length();
    const float maxSpin = params_.maxSpin;
    if (spinLen > maxSpin) s.spin = s.spin.normalized() * maxSpin;
}

void BallSolver::step(BallState& s, float dt, const CollisionWorld& world,
                      ImpactSink& impacts, rng::Rng& rng) {
    impacts.clear();

    if (s.asleep) {
        // a sleeping ball only wakes if something pushes it (handled by kicks)
        return;
    }

    // spin clamp (no runaway Magnus energy)
    const float spinNow = s.spin.length();
    if (spinNow > params_.maxSpin) s.spin = s.spin.normalized() * params_.maxSpin;

    // speed clamp (no runaway energy)
    const float speedNow = s.vel.length();
    if (speedNow > params_.maxSpeed) {
        s.vel = s.vel.normalized() * params_.maxSpeed;
    }

    // Sub-step so no single integration can cross thin geometry.
    const float sp = s.vel.length();
    const float travel = sp * dt;
    int n = static_cast<int>(travel / params_.maxStepMeters) + 1;
    if (n > 16) n = 16;
    const float h = dt / static_cast<float>(n);

    for (int i = 0; i < n; ++i) {
        integrate(s, h, world, impacts, rng);
    }

    // numeric safety: any non-finite value would poison the whole simulation
    if (!s.pos.finite() || !s.vel.finite()) {
        s.pos = {0.0f, params_.radius, 0.0f};
        s.vel = {0.0f, 0.0f, 0.0f};
        s.spin = {0.0f, 0.0f, 0.0f};
        impacts.push({BallImpact::Kind::Sleep, Surface::Asphalt, 0.0f, s.pos, {0, 1, 0}});
        s.asleep = true;
        return;
    }

    // sleep when it stops rolling
    if (s.onGround && s.vel.length() < params_.sleepSpeed &&
        s.spin.length() < params_.sleepSpeed / math::maxf(params_.radius, 0.01f)) {
        s.vel = {0.0f, 0.0f, 0.0f};
        s.asleep = true;
        impacts.push({BallImpact::Kind::Sleep, s.groundSurface, 0.0f, s.pos, {0, 1, 0}});
    }

    // lost over the roof line
    if (s.pos.y > world.lostHeight) {
        impacts.push({BallImpact::Kind::Lost, s.groundSurface, s.vel.length(), s.pos,
                      {0.0f, 1.0f, 0.0f}});
        reset(s, {0.0f, params_.radius, 0.0f});
    }
}

void BallSolver::integrate(BallState& s, float dt, const CollisionWorld& world,
                           ImpactSink& impacts, rng::Rng& rng) {
    const float invMass = 1.0f / math::maxf(params_.massKg, 0.01f);

    // gravity
    s.vel.y -= params_.gravity * dt;

    // air drag: F = 0.5 * rho * Cd * A * v^2  (lumped into one coefficient)
    const float speed = s.vel.length();
    if (speed > 1e-4f) {
        const float dragK =
            0.5f * params_.dragCoefficient * math::kPi * params_.radius * params_.radius * invMass;
        const Vec3 dragA = s.vel * (-dragK * speed);
        s.vel += dragA * dt;
    }

    // Magnus: a = k * (spin × v)
    if (params_.magnusCoefficient > 0.0f) {
        const Vec3 magnus = s.spin.cross(s.vel) * (params_.magnusCoefficient * invMass);
        s.vel += magnus * dt;
    }

    // integrate position
    const Vec3 step = s.vel * dt;
    s.pos += step;
    s.rollDistance += step.xz().length();

    // spin decay + rolling coupling on contact is handled in collideGround
    s.spin = s.spin * math::maxf(0.0f, 1.0f - params_.spinDecay * dt);

    s.onGround = false;
    collideGround(s, dt, impacts, rng);
    collideBoxes(s, world, impacts);
    collideBounds(s, world, impacts);
}

void BallSolver::collideGround(BallState& s, float dt, ImpactSink& impacts,
                               rng::Rng& /*rng*/) {
    const float r = params_.radius;
    if (s.pos.y > r) return;

    s.pos.y = r;
    const Surface surf = s.groundSurface;
    const SurfaceProps props = propsFor(surf);

    if (s.vel.y < -0.6f) {
        const float impact = -s.vel.y;
        s.vel.y = impact * props.restitution;
        // tangential damping on the contact patch
        s.vel.x *= props.friction;
        s.vel.z *= props.friction;
        s.onGround = true;
        ++s.bounces;
        impacts.push({BallImpact::Kind::Bounce, surf, impact, s.pos, {0.0f, 1.0f, 0.0f}});
    } else {
        s.vel.y = 0.0f;
        s.onGround = true;
    }

    if (s.onGround) {
        // rolling resistance acts like a coefficient of rolling friction:
        // deceleration = mu_rr * g  (docs/GDD.md §9, brief appendix D)
        const float v = std::sqrt(s.vel.x * s.vel.x + s.vel.z * s.vel.z);
        if (v > 1e-5f) {
            const float decel = props.rollingResistance * params_.gravity;
            const float nv = math::maxf(0.0f, v - decel * dt);
            const float scale = nv / v;
            s.vel.x *= scale;
            s.vel.z *= scale;
        }
    }
}

void BallSolver::collideBoxes(BallState& s, const CollisionWorld& world, ImpactSink& impacts) {
    const float r = params_.radius;
    for (int i = 0; i < world.boxCount; ++i) {
        const BoxCollider& b = world.boxes[i];
        if (!b.solid) continue;

        // closest point on the box to the ball centre
        const float cx = math::clampf(s.pos.x, b.min.x, b.max.x);
        const float cy = math::clampf(s.pos.y, b.min.y, b.max.y);
        const float cz = math::clampf(s.pos.z, b.min.z, b.max.z);
        const float dx = s.pos.x - cx;
        const float dy = s.pos.y - cy;
        const float dz = s.pos.z - cz;
        const float d2 = dx * dx + dy * dy + dz * dz;
        if (d2 > r * r) continue;

        // inside the box (centre enclosed) — push out along the thinnest axis
        Vec3 n;
        if (d2 < 1e-9f) {
            const float px = math::minf(s.pos.x - b.min.x, b.max.x - s.pos.x);
            const float py = math::minf(s.pos.y - b.min.y, b.max.y - s.pos.y);
            const float pz = math::minf(s.pos.z - b.min.z, b.max.z - s.pos.z);
            if (px <= py && px <= pz) {
                n = {math::signf(s.pos.x - (b.min.x + b.max.x) * 0.5f), 0.0f, 0.0f};
                s.pos.x = n.x > 0.0f ? b.max.x + r : b.min.x - r;
            } else if (py <= pz) {
                n = {0.0f, math::signf(s.pos.y - (b.min.y + b.max.y) * 0.5f), 0.0f};
                s.pos.y = n.y > 0.0f ? b.max.y + r : b.min.y - r;
            } else {
                n = {0.0f, 0.0f, math::signf(s.pos.z - (b.min.z + b.max.z) * 0.5f)};
                s.pos.z = n.z > 0.0f ? b.max.z + r : b.min.z - r;
            }
        } else {
            const float d = std::sqrt(d2);
            n = {dx / d, dy / d, dz / d};
            s.pos = {cx + n.x * r, cy + n.y * r, cz + n.z * r};
        }

        const float vn = s.vel.dot(n);
        if (vn < 0.0f) {
            const float impact = -vn;
            const SurfaceProps props = propsFor(b.surface);
            s.vel = reflectWithRestitution(s.vel, n, props.restitution, props.friction);
            impacts.push({BallImpact::Kind::HitBox, b.surface, impact, s.pos, n});
        }
    }
}

void BallSolver::collideBounds(BallState& s, const CollisionWorld& world,
                               ImpactSink& impacts) {
    const float r = params_.radius;
    // street end walls / side walls
    struct Side {
        bool hit;
        Vec3 n;
        float* coord;
        float limit;
    };
    Side sides[4] = {
        {s.pos.x < world.minX + r, {1.0f, 0.0f, 0.0f}, &s.pos.x, world.minX + r},
        {s.pos.x > world.maxX - r, {-1.0f, 0.0f, 0.0f}, &s.pos.x, world.maxX - r},
        {s.pos.z < world.minZ + r, {0.0f, 0.0f, 1.0f}, &s.pos.z, world.minZ + r},
        {s.pos.z > world.maxZ - r, {0.0f, 0.0f, -1.0f}, &s.pos.z, world.maxZ - r},
    };
    for (const Side& side : sides) {
        if (!side.hit) continue;
        *side.coord = side.limit;
        const float vn = s.vel.dot(side.n);
        if (vn < 0.0f) {
            const SurfaceProps props = propsFor(Surface::Concrete);
            const float impact = -vn;
            s.vel = reflectWithRestitution(s.vel, side.n, props.restitution, props.friction);
            impacts.push({BallImpact::Kind::HitBox, Surface::Concrete, impact, s.pos,
                          side.n});
        }
    }
}

}  // namespace homti::physics
