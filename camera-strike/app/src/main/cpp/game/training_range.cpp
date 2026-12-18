#include "game/training_range.h"

#include <cmath>

namespace cs {

namespace {

// Gameplay hitboxes (meters, relative to the target root at ground level).
const float kBodyCenter[3] = {0.f, 1.0f, 0.f};
const float kBodyHalf[3] = {0.45f, 0.6f, 0.28f};
const float kHeadCenter[3] = {0.f, 1.62f, 0.f};
const float kHeadHalf[3] = {0.2f, 0.2f, 0.2f};

constexpr float kRespawnSec = 1.4f;
constexpr float kDeathAnimSec = 0.35f;
constexpr float kStreakWindowSec = 4.0f;

}  // namespace

void TrainingRange::init(int targetCount) {
    targets_.clear();
    view_.clear();
    // Spread dummies across the forward field of view so the player
    // sweeps the phone to acquire targets.
    const float baseX[4] = {-2.6f, -0.9f, 0.9f, 2.6f};
    const float baseZ[4] = {-8.5f, -10.f, -9.f, -8.f};
    for (int i = 0; i < targetCount; ++i) {
        Target t;
        t.baseX = baseX[i % 4];
        t.baseZ = baseZ[i % 4];
        t.phase = static_cast<float>(i) * 1.7f;
        t.hp = 100.f;
        t.alive = true;
        t.x = t.baseX;
        t.z = t.baseZ;
        t.scale = 1.f;
        targets_.push_back(t);
    }
    view_.resize(targets_.size());
    score_ = 0;
    kills_ = 0;
    streak_ = 0;
    health_ = 100;
    sinceLastKill_ = 99.f;
    pending_ = {};
}

void TrainingRange::update(float dt, float timeSeconds) {
    for (size_t i = 0; i < targets_.size(); ++i) {
        Target& t = targets_[i];
        if (t.alive) {
            // Lazy figure-eight drift: keeps targets moving but hittable.
            t.x = t.baseX + std::sin(timeSeconds * 0.55f + t.phase) * 0.9f;
            t.z = t.baseZ + std::cos(timeSeconds * 0.31f + t.phase) * 0.6f;
            t.scale = 1.f;
        } else {
            if (t.respawnTimer > 0.f) {
                t.respawnTimer -= dt;
                // Shrink during the death beat, keep invisible while waiting.
                const float deathPhase = t.respawnTimer - (kRespawnSec - kDeathAnimSec);
                t.scale = deathPhase > 0.f
                                  ? (deathPhase / kDeathAnimSec)
                                  : 0.f;
                if (t.respawnTimer <= 0.f) {
                    t.alive = true;
                    t.hp = 100.f;
                    t.scale = 1.f;
                    // Respawn somewhere new.
                    t.baseX = ((static_cast<int>(i) * 7 + static_cast<int>(timeSeconds)) % 9 - 4) * 1.1f;
                    t.x = t.baseX;
                    t.z = t.baseZ;
                }
            }
        }
        TargetState& v = view_[i];
        v.active = t.alive;
        v.x = t.x;
        v.y = 0.f;
        v.z = t.z;
        v.scale = t.scale;
    }

    // Streak expires when the player stops converting kills.
    sinceLastKill_ += dt;
    if (sinceLastKill_ > kStreakWindowSec && streak_ > 0) {
        streak_ = 0;
    }
}

bool TrainingRange::rayBox(const float origin[3], const float dir[3],
                           const float center[3], const float half[3],
                           float maxT, float* tOut) {
    // Slab test.
    float tMin = 0.f;
    float tMax = maxT;
    for (int axis = 0; axis < 3; ++axis) {
        const float o = origin[axis];
        const float d = dir[axis];
        const float minB = center[axis] - half[axis];
        const float maxB = center[axis] + half[axis];
        if (std::fabs(d) < 1e-8f) {
            if (o < minB || o > maxB) {
                return false;
            }
        } else {
            float t1 = (minB - o) / d;
            float t2 = (maxB - o) / d;
            if (t1 > t2) {
                const float tmp = t1;
                t1 = t2;
                t2 = tmp;
            }
            if (t1 > tMin) tMin = t1;
            if (t2 < tMax) tMax = t2;
            if (tMin > tMax) {
                return false;
            }
        }
    }
    *tOut = tMin;
    return true;
}

TrainingRange::RayHit TrainingRange::raycast(const float origin[3], const float dir[3],
                                             float maxT) const {
    RayHit best;
    for (size_t i = 0; i < targets_.size(); ++i) {
        const Target& t = targets_[i];
        if (!t.alive || t.scale < 0.5f) {
            continue;
        }
        const float bodyC[3] = {t.x + kBodyCenter[0] * t.scale,
                                kBodyCenter[1] * t.scale,
                                t.z + kBodyCenter[2] * t.scale};
        const float bodyH[3] = {kBodyHalf[0] * t.scale,
                                kBodyHalf[1] * t.scale,
                                kBodyHalf[2] * t.scale};
        const float headC[3] = {t.x + kHeadCenter[0] * t.scale,
                                kHeadCenter[1] * t.scale,
                                t.z + kHeadCenter[2] * t.scale};
        const float headH[3] = {kHeadHalf[0] * t.scale,
                                kHeadHalf[1] * t.scale,
                                kHeadHalf[2] * t.scale};

        float tHead = 1e9f;
        float tBody = 1e9f;
        const bool hitHead = rayBox(origin, dir, headC, headH, maxT, &tHead);
        const bool hitBody = rayBox(origin, dir, bodyC, bodyH, maxT, &tBody);

        if (hitHead && tHead < best.t) {
            best.hit = true;
            best.headshot = true;
            best.index = static_cast<int>(i);
            best.t = tHead;
        }
        if (hitBody && tBody < best.t) {
            best.hit = true;
            best.headshot = false;
            best.index = static_cast<int>(i);
            best.t = tBody;
        }
    }
    if (best.hit) {
        best.point[0] = origin[0] + dir[0] * best.t;
        best.point[1] = origin[1] + dir[1] * best.t;
        best.point[2] = origin[2] + dir[2] * best.t;
    }
    return best;
}

void TrainingRange::damage(int index, float amount, bool headshot) {
    if (index < 0 || index >= static_cast<int>(targets_.size())) {
        return;
    }
    Target& t = targets_[static_cast<size_t>(index)];
    if (!t.alive) {
        return;
    }
    t.hp -= amount;
    pending_.hits += 1;
    if (headshot) {
        pending_.headshots += 1;
    }
    score_ += headshot ? 25 : 10;

    if (t.hp <= 0.f) {
        t.alive = false;
        t.respawnTimer = kRespawnSec;
        kills_ += 1;
        pending_.kills += 1;
        score_ += headshot ? 150 : 100;
        if (sinceLastKill_ <= kStreakWindowSec) {
            streak_ += 1;
        } else {
            streak_ = 1;
        }
        sinceLastKill_ = 0.f;
        if (streak_ > pending_.bestStreakJump) {
            pending_.bestStreakJump = streak_;
        }
    }
}

void TrainingRange::splash(const float point[3], float radiusMeters, float amount) {
    for (size_t i = 0; i < targets_.size(); ++i) {
        const Target& t = targets_[i];
        if (!t.alive) {
            continue;
        }
        const float dx = t.x - point[0];
        const float dy = 1.1f - point[1];
        const float dz = t.z - point[2];
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist <= radiusMeters) {
            const float falloff = 1.f - 0.6f * (dist / radiusMeters);
            damage(static_cast<int>(i), amount * falloff, false);
        }
    }
}

TrainingRange::Events TrainingRange::drainEvents() {
    Events e = pending_;
    pending_ = {};
    return e;
}

}  // namespace cs
