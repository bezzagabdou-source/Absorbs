// Camera Strike — training range: virtual target dummies you can shoot
// before real-player detection (M3) goes live. Targets drift slowly so
// aiming with the gyroscope matters; head hits give bonus damage/score.

#pragma once

#include <vector>

#include "core/game_types.h"

namespace cs {

class TrainingRange {
public:
    struct RayHit {
        bool hit = false;
        bool headshot = false;
        int index = -1;
        float t = 1e9f;         // distance along the ray
        float point[3] = {0, 0, 0};
    };

    struct Events {
        int hits = 0;
        int headshots = 0;
        int kills = 0;
        int bestStreakJump = 0;  // highest streak reached since last drain
    };

    void init(int targetCount = 4);
    void update(float dt, float timeSeconds);

    // Ray vs. body/head AABBs of every alive target. `dir` must be
    // normalized; only hits within maxT count. origin is the camera
    // (0,0,0) for normal shots and advanced past a hit for piercing
    // weapons (railgun).
    RayHit raycast(const float origin[3], const float dir[3], float maxT) const;

    // Applies damage, handles death/respawn, scoring and streaks.
    void damage(int index, float amount, bool headshot);

    // Area damage with linear falloff (launchers / grenades).
    void splash(const float point[3], float radiusMeters, float amount);

    const std::vector<TargetState>& targets() const { return view_; }

    int score() const { return score_; }
    int kills() const { return kills_; }
    int streak() const { return streak_; }
    int health() const { return health_; }

    Events drainEvents();

private:
    struct Target {
        float baseX = 0.f;
        float baseZ = -8.f;
        float phase = 0.f;
        float hp = 100.f;
        float respawnTimer = 0.f;
        bool alive = true;
        float x = 0.f;
        float z = -8.f;
        float scale = 1.f;
    };

    static bool rayBox(const float origin[3], const float dir[3],
                       const float center[3], const float half[3],
                       float maxT, float* tOut);

    std::vector<Target> targets_;
    std::vector<TargetState> view_;

    int score_ = 0;
    int kills_ = 0;
    int streak_ = 0;
    float sinceLastKill_ = 99.f;
    int health_ = 100;
    Events pending_;
};

}  // namespace cs
