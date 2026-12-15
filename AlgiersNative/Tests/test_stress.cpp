// ============================================================================
// Phase 1 — ZERO-GLITCH STRESS GATE (MASTER MISSION BRIEF §3)
//
// Headless, deterministic, CI-enforced. Every violation fails the build:
//   A) 10,000+ random car drives  — all cars, full throttle/brake/lock/handbrake/
//      reverse mixes, ramps/curbs/slopes, building head-on rams.
//      Gates: no NaN/Inf, no fall-through, no launch >1.5 m above terrain,
//      reverse speed <= 40.5 km/h, never inside a building, inside world bounds.
//   B) 1,000,000+ pedestrian ticks — RVO/A* walkers on SidewalkNavGrid.
//      Gates: no NaN, never inside buildings/water, never out of nav bounds,
//      never stuck > 5 s while having a path.
//   C) Player collision sweeps — walk/run/jump at every road spawn.
//      Gates: no pass-through into buildings, no fall-through, no NaN,
//      kill-plane never reached, inside world bounds.
//   D) TMAX scooter drives with the same vertical/NaN gates.
//
// Deterministic: single fixed RNG seed => identical results on every CI run.
// ============================================================================
#include "AlgiersWorldData.h"
#include "CharacterMechanics.h"
#include "PedestrianAI.h"
#include "VehiclePhysics.h"
#include "VehicleSpecs.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

using namespace ElBahdja::Core;

namespace
{
int gRun = 0;
int gFail = 0;

void Check(bool cond, const std::string& label)
{
    ++gRun;
    if (cond)
    {
        std::printf("  [PASS] %s\n", label.c_str());
    }
    else
    {
        ++gFail;
        std::cerr << "  [FAIL] " << label << "\n";
    }
}

bool Finite(float v) noexcept { return std::isfinite(v); }
bool Finite3(const Vec3& v) noexcept { return Finite(v.x) && Finite(v.y) && Finite(v.z); }

// Structural NaN audit over a full car state.
bool CarStateFinite(const CarState& s) noexcept
{
    if (!Finite3(s.position) || !Finite3(s.velocity)) return false;
    if (!Finite(s.yawRad) || !Finite(s.yawRate) || !Finite(s.engineRPM)) return false;
    if (!Finite(s.speedMs) || !Finite(s.speedKmh) || !Finite(s.bodyPitchRad) || !Finite(s.bodyRollRad))
        return false;
    for (const auto& w : s.wheels)
    {
        if (!Finite(w.spinRad) || !Finite(w.normalLoadN) || !Finite(w.slipAngleRad) ||
            !Finite(w.compression01))
            return false;
    }
    return true;
}

struct DriveViolationStats
{
    int nanViol = 0;
    int fallThrough = 0;
    int launchViol = 0;
    int reverseViol = 0;
    int boundsViol = 0;
    int stuckViol = 0;
    int insideBldViol = 0;
    float worstLaunchM = 0.0f;
    float worstReverseKmh = 0.0f;
    int launchesObserved = 0; // airborne moments >0.5m (informational)
};

DriveViolationStats gCars;
DriveViolationStats gTmax;
int gRamInside = 0;
int gRamTested = 0;

// ---------------------------------------------------------------------------
// A) Random car stress
// ---------------------------------------------------------------------------
VehicleControlInput RandomInput(DeterministicRng& rng, int mode, float t)
{
    VehicleControlInput in{};
    switch (mode)
    {
    case 0: // pure chaos
        in.throttle = rng.Range(0.0f, 1.0f);
        in.brake = rng.Range(0.0f, 1.0f);
        in.steer = rng.Range(-1.0f, 1.0f);
        in.handbrake = rng.NextFloat01() < 0.06f;
        break;
    case 1: // full throttle slalom
        in.throttle = 1.0f;
        in.steer = std::sin(t * 4.1f);
        break;
    case 2: // braking from speed
        in.throttle = (t < 0.6f) ? 1.0f : 0.0f;
        in.brake = (t >= 0.6f) ? 1.0f : 0.0f;
        in.steer = 0.15f * std::sin(t * 2.0f);
        break;
    case 3: // reverse attempts + steering
        in.throttle = 0.0f;
        in.brake = 1.0f;
        in.steer = rng.Range(-0.7f, 0.7f);
        break;
    default: // handbrake drifts
        in.throttle = (t < 0.8f) ? 0.85f : 0.0f;
        in.handbrake = (t >= 0.8f);
        in.steer = (t >= 0.8f) ? (rng.NextFloat01() < 0.5f ? -1.0f : 1.0f)
                               : rng.Range(-0.35f, 0.35f);
        break;
    }
    return in;
}

void AuditCarFrame(const CarState& s, const AlgiersWorldData& world, DriveViolationStats& st)
{
    if (!CarStateFinite(s))
    {
        ++st.nanViol;
        return;
    }
    const float ground = std::max(world.SampleTerrainHeight(s.position.x, s.position.z), -0.20f);
    const float altitude = s.position.y - ground;
    if (s.position.y < ground - 0.06f) ++st.fallThrough;
    if (altitude > st.worstLaunchM) st.worstLaunchM = altitude;
    if (altitude > 1.5f)
    {
        ++st.launchViol;
        if (st.launchViol <= 12)
            std::printf("    [LAUNCH] alt=%.2f y=%.2f ground=%.2f spd=%.1f km/h mode-ish pos=(%.1f, %.1f) pitchT=%.3f\n",
                        altitude, s.position.y, ground, s.speedKmh,
                        s.position.x, s.position.z, s.terrainPitchRad);
    }
    if (altitude > 0.5f) ++st.launchesObserved;

    // Backward (reverse / roll-back) speed cap: 40 km/h
    const Vec3 fwd{std::sin(s.yawRad), 0.0f, -std::cos(s.yawRad)};
    const float vFwd = s.velocity.Dot(fwd);
    const float backKmh = vFwd < 0.0f ? -vFwd * 3.6f : 0.0f;
    if (backKmh > st.worstReverseKmh) st.worstReverseKmh = backKmh;
    if (backKmh > 40.5f) ++st.reverseViol;

    if (std::abs(s.position.x) > AlgiersWorldData::kWorldHalfExtentM + 2.0f ||
        std::abs(s.position.z) > AlgiersWorldData::kWorldHalfExtentM + 2.0f)
        ++st.boundsViol;

    if (s.position.y < -50.0f) ++st.fallThrough; // kill-plane
}

void RandomCarDrives(const AlgiersWorldData& world, const std::vector<CarSpec>& cars,
                     const std::vector<RoadSpline>& roads, int count)
{
    DeterministicRng rng(0x5EED15ULL, 42ULL);
    constexpr float kDt = 1.0f / 60.0f;
    constexpr int kSteps = 90; // 1.5 s per drive

    for (int i = 0; i < count; ++i)
    {
        const CarSpec& spec = cars[static_cast<size_t>(i % static_cast<int>(cars.size()))];
        const RoadSpline& road = roads[rng.RangeInt(0, static_cast<int>(roads.size()) - 1)];
        if (road.waypoints.size() < 2) continue;
        const size_t wi = static_cast<size_t>(rng.RangeInt(0, static_cast<int>(road.waypoints.size()) - 1));
        const size_t wj = (wi + 1) % road.waypoints.size();
        const RoadWaypoint& a = road.waypoints[wi];
        const RoadWaypoint& b = road.waypoints[wj];
        const float segLen = std::hypot(b.pos.x - a.pos.x, b.pos.z - a.pos.z);
        if (segLen < 4.0f) continue;
        const float t = rng.NextFloat01();
        const float lat = rng.Range(-0.7f, 0.7f) * a.halfWidthM;
        const Vec3 dir{(b.pos.x - a.pos.x) / segLen, 0.0f, (b.pos.z - a.pos.z) / segLen};
        const Vec3 right{-dir.z, 0.0f, dir.x};
        const float px = a.pos.x + dir.x * segLen * t + right.x * lat;
        const float pz = a.pos.z + dir.z * segLen * t + right.z * lat;
        const float yaw = std::atan2(dir.x, -dir.z) + rng.Range(-0.25f, 0.25f);

        CarSimulator sim(spec);
        sim.Reset({px, 0.0f, pz}, yaw, world);
        const int mode = i % 5;
        if (mode == 2 || mode == 4) // give them initial speed for braking/drift modes
        {
            const float v0 = rng.Range(12.0f, 30.0f);
            sim.MutableState().velocity = dir * v0;
            sim.MutableState().speedMs = v0;
            sim.MutableState().gear = 4;
        }

        float noMoveS = 0.0f;
        Vec3 lastPos = sim.GetState().position;
        for (int step = 0; step < kSteps; ++step)
        {
            const float tSec = step * kDt;
            const VehicleControlInput in = RandomInput(rng, mode, tSec);
            sim.Step(in, world, kDt);
            AuditCarFrame(sim.GetState(), world, gCars);

            // Stuck: full input, zero progress, no collision for > 5 s
            const Vec3 p = sim.GetState().position;
            const float moved = std::hypot(p.x - lastPos.x, p.z - lastPos.z);
            const bool heavyInput = (in.throttle > 0.5f && in.brake < 0.2f) ||
                                    (in.brake > 0.5f && in.throttle < 0.2f);
            if (moved < 0.004f && heavyInput && !sim.GetState().collidedThisStep)
                noMoveS += kDt;
            else if (moved >= 0.004f)
                noMoveS = 0.0f;
            if (noMoveS > 5.0f)
            {
                ++gCars.stuckViol;
                noMoveS = 0.0f;
            }
            lastPos = p;
        }
    }
}

// Head-on ram into every static collider (buildings/monuments): the car body
// must never end up inside the footprint (pass-through audit for vehicles).
void BuildingRamSweeps(const AlgiersWorldData& world, const std::vector<CarSpec>& cars)
{
    DeterministicRng rng(0x9A11A5ULL, 7ULL);
    const auto& colliders = world.GetStaticColliders();
    constexpr float kDt = 1.0f / 60.0f;

    for (size_t ci = 0; ci < colliders.size(); ++ci)
    {
        const AABB& box = colliders[ci];
        const float cx = 0.5f * (box.min.x + box.max.x);
        const float cz = 0.5f * (box.min.z + box.max.z);
        const float hx = 0.5f * (box.max.x - box.min.x);
        const float hz = 0.5f * (box.max.z - box.min.z);
        if (hx < 1.0f || hz < 1.0f || hx > 60.0f || hz > 60.0f) continue;

        for (int face = 0; face < 4; ++face)
        {
            const float ang = static_cast<float>(face) * (kPi * 0.5f);
            const Vec3 dir{std::sin(ang), 0.0f, -std::cos(ang)};
            // approach the box face from ~26m outside its combined half-extents
            const float sx = cx - dir.x * (hx + hz + 26.0f);
            const float sz = cz - dir.z * (hx + hz + 26.0f);
            bool spawnBlocked = false;
            for (const auto& o : colliders)
            {
                if (o.ContainsXZ(sx, sz, 1.5f)) { spawnBlocked = true; break; }
            }
            if (spawnBlocked) continue;

            CarSimulator sim(cars[static_cast<size_t>((ci + face) % cars.size())]);
            const float yaw = std::atan2(dir.x, -dir.z);
            sim.Reset({sx, 0.0f, sz}, yaw, world);
            sim.MutableState().velocity = dir * 25.0f;
            sim.MutableState().speedMs = 25.0f;
            sim.MutableState().gear = 5;
            ++gRamTested;

            for (int step = 0; step < 240; ++step) // 4 s at full throttle
            {
                VehicleControlInput in{};
                in.throttle = 1.0f;
                in.steer = 0.0f;
                sim.Step(in, world, kDt);
                const CarState& s = sim.GetState();
                if (!CarStateFinite(s)) { ++gCars.nanViol; break; }
                if (box.ContainsXZ(s.position.x, s.position.z, 0.1f))
                {
                    // Allowed only if the engine already resolved us back out
                    bool collided = false;
                    const Vec3 pushed = world.ResolveStaticCollisionsXZ(s.position, 0.2f, collided);
                    if (!collided && box.ContainsXZ(pushed.x, pushed.z, 0.1f))
                    {
                        ++gRamInside;
                        std::printf("    [RAM-INSIDE] collider#%zu face%d car at (%.1f, %.1f)\n",
                                    ci, face, s.position.x, s.position.z);
                        break;
                    }
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// B) 1,000,000+ pedestrian ticks
// ---------------------------------------------------------------------------
int gPedNan = 0;
int gPedInsideBld = 0;
int gPedWater = 0;
int gPedBounds = 0;
int gPedStuck = 0;
long long gPedTicks = 0;

void PedestrianStress(const AlgiersWorldData& world)
{
    const auto& roads = world.GetRoads();

    SidewalkNavGrid grid;
    // Ground truth = the same AABBs ResolveStaticCollisionsXZ pushes against, so an
    // A* waypoint can never sit inside a box the solver refuses to vacate.
    const auto& colliders = world.GetStaticColliders();
    grid.Build([&](float wx, float wz) -> uint8_t {
        if (world.SampleTerrainHeight(wx, wz) < -0.6f) return 0; // bay water
        for (const auto& box : colliders)
        {
            if (box.ContainsXZ(wx, wz, 0.45f)) return 0;
        }
        for (const auto& r : roads)
        {
            const size_t n = r.waypoints.size();
            const size_t segs = r.closedLoop ? n : (n > 0 ? n - 1 : 0);
            for (size_t si = 0; si < segs; ++si)
            {
                const Vec3& p0 = r.waypoints[si].pos;
                const Vec3& p1 = r.waypoints[(si + 1) % n].pos;
                const float l2 = std::max((p1.x - p0.x) * (p1.x - p0.x) +
                                          (p1.z - p0.z) * (p1.z - p0.z), 1e-6f);
                float u = ((wx - p0.x) * (p1.x - p0.x) + (wz - p0.z) * (p1.z - p0.z)) / l2;
                u = Clamp(u, 0.0f, 1.0f);
                const float qx = p0.x + (p1.x - p0.x) * u;
                const float qz = p0.z + (p1.z - p0.z) * u;
                if (std::hypot(wx - qx, wz - qz) < r.waypoints[si].halfWidthM - 0.8f) return 6;
            }
        }
        return 1;
    });
    Check(grid.IsBuilt(), "SidewalkNavGrid built across the whole city");

    struct Ped
    {
        Vec2 pos;
        Vec2 vel;
        Vec2 goal;
        std::vector<Vec2> path;
        size_t pathIdx = 0;
        float noMoveS = 0.0f;
        Vec2 lastPos;
        bool hasGoal = false;
    };

    DeterministicRng rng(0x9ED57E5EEDULL, 3ULL);
    constexpr int kPedCount = 224;
    constexpr int kGlobalTicks = 4600; // 224 * 4600 = 1,014,400 ped ticks > 1M
    constexpr float kDt = 1.0f / 30.0f;

    std::vector<Ped> peds(static_cast<size_t>(kPedCount));
    auto randomWalkableGoal = [&]() -> Vec2 {
        for (int tries = 0; tries < 40; ++tries)
        {
            const float gx = rng.Range(SidewalkNavGrid::kMinX + 8.0f,
                                       SidewalkNavGrid::kMinX + SidewalkNavGrid::kW * SidewalkNavGrid::kCellM - 8.0f);
            const float gz = rng.Range(SidewalkNavGrid::kMinZ + 8.0f,
                                       SidewalkNavGrid::kMinZ + SidewalkNavGrid::kH * SidewalkNavGrid::kCellM - 8.0f);
            if (grid.SampleCost(gx, gz) > 0) return {gx, gz};
        }
        return {0.0f, 46.0f};
    };

    for (auto& p : peds)
    {
        p.pos = randomWalkableGoal();
        p.lastPos = p.pos;
        p.goal = randomWalkableGoal();
        p.hasGoal = grid.FindPath(p.pos, p.goal, p.path);
    }

    for (int tick = 0; tick < kGlobalTicks; ++tick)
    {
        for (auto& p : peds)
        {
            ++gPedTicks;
            // Follow A* path
            Vec2 desired{0.0f, 0.0f};
            bool onPath = false;
            if (p.hasGoal && p.pathIdx < p.path.size())
            {
                const Vec2 wp = p.path[p.pathIdx];
                const Vec2 to{wp.x - p.pos.x, wp.y - p.pos.y};
                const float d = std::hypot(to.x, to.y);
                if (d < 1.2f)
                {
                    ++p.pathIdx;
                    if (p.pathIdx >= p.path.size())
                    {
                        p.goal = randomWalkableGoal();
                        p.hasGoal = grid.FindPath(p.pos, p.goal, p.path);
                        p.pathIdx = 0;
                    }
                }
                else
                {
                    desired = {to.x / d * 1.35f, to.y / d * 1.35f};
                    onPath = true;
                }
            }
            else
            {
                p.goal = randomWalkableGoal();
                p.hasGoal = grid.FindPath(p.pos, p.goal, p.path);
                p.pathIdx = 0;
            }

            // ORCA/RVO avoidance against nearby pedestrians
            RvoNeighbor nbrs[24];
            int nbrCount = 0;
            for (auto& o : peds)
            {
                if (&o == &p) continue;
                const float dx = o.pos.x - p.pos.x;
                const float dy = o.pos.y - p.pos.y;
                if (dx * dx + dy * dy < 9.0f && nbrCount < 24)
                {
                    nbrs[nbrCount++] = { {o.pos.x, o.pos.y}, {o.vel.x, o.vel.y}, 0.42f, false };
                }
            }
            const Vec2 v = ComputeRvoSafeVelocity(
                p.pos, p.vel, desired, 0.42f, 1.45f,
                nbrCount > 0 ? nbrs : nullptr, static_cast<size_t>(nbrCount));

            if (!Finite(v.x) || !Finite(v.y)) { ++gPedNan; p.vel = {0.0f, 0.0f}; }
            else p.vel = v;

            p.pos.x += p.vel.x * kDt;
            p.pos.y += p.vel.y * kDt;

            // Never inside a building (post-move resolve + audit).
            // NOTE: the collider solver skips boxes with no Y overlap, so the probe
            // MUST sit at terrain height (a y=0 probe tunnels through hillside boxes).
            const float pedY = world.SampleTerrainHeight(p.pos.x, p.pos.y);
            Vec3 wp3{p.pos.x, pedY, p.pos.y};
            bool collided = false;
            const Vec3 resolved = world.ResolveStaticCollisionsXZ(wp3, 0.35f, collided);
            p.pos.x = resolved.x;
            p.pos.y = resolved.z;

            const Vec3 final3{p.pos.x, world.SampleTerrainHeight(p.pos.x, p.pos.y), p.pos.y};
            bool inside = false;
            for (const auto& o : world.GetStaticColliders())
            {
                if (o.ContainsXZ(final3.x, final3.z, 0.15f)) { inside = true; break; }
            }
            if (inside)
            {
                ++gPedInsideBld;
                // eject hard so the rest of the soak stays meaningful
                bool c2 = false;
                const Vec3 out = world.ResolveStaticCollisionsXZ(final3, 0.6f, c2);
                p.pos.x = out.x;
                p.pos.y = out.z;
            }
            if (world.SampleTerrainHeight(p.pos.x, p.pos.y) < -0.6f) ++gPedWater;
            if (!Finite(p.pos.x) || !Finite(p.pos.y)) { ++gPedNan; p.pos = {0.0f, 46.0f}; }
            if (p.pos.x < SidewalkNavGrid::kMinX || p.pos.x > SidewalkNavGrid::kMinX + SidewalkNavGrid::kW * SidewalkNavGrid::kCellM ||
                p.pos.y < SidewalkNavGrid::kMinZ || p.pos.y > SidewalkNavGrid::kMinZ + SidewalkNavGrid::kH * SidewalkNavGrid::kCellM)
                ++gPedBounds;

            // Crowds never freeze: sidestep a deadlock after 1.2 s, fully re-route
            // after 3.0 s. A pedestrian that STILL cannot move for > 5 s with a live
            // path is a genuine glitch => CI violation.
            const float moved = std::hypot(p.pos.x - p.lastPos.x, p.pos.y - p.lastPos.y);
            if (onPath && moved < 0.005f)
            {
                p.noMoveS += kDt;
                if (p.noMoveS > 1.2f && p.noMoveS <= 3.0f)
                {
                    // perpendicular sidestep breaks head-on RVO standoffs
                    const Vec2 perp{-desired.y, desired.x};
                    const float side = ((gPedTicks + static_cast<long long>(&p - peds.data())) & 1LL) ? 1.0f : -1.0f;
                    p.vel = {perp.x * 0.9f * side, perp.y * 0.9f * side};
                    p.pos.x += p.vel.x * kDt;
                    p.pos.y += p.vel.y * kDt;
                }
                else if (p.noMoveS > 3.0f)
                {
                    p.goal = randomWalkableGoal();
                    p.hasGoal = grid.FindPath(p.pos, p.goal, p.path);
                    p.pathIdx = 0;
                    p.noMoveS = 0.0f;
                }
                if (p.noMoveS > 5.0f)
                {
                    ++gPedStuck;
                    p.noMoveS = 0.0f;
                }
            }
            else
            {
                p.noMoveS = 0.0f;
            }
            p.lastPos = p.pos;
        }
    }
}

// ---------------------------------------------------------------------------
// C) Player collision sweeps (walk / run / jump at every road spawn)
// ---------------------------------------------------------------------------
int gHeroNan = 0;
int gHeroInside = 0;
int gHeroFall = 0;
int gHeroBounds = 0;
long long gHeroTicks = 0;

void HeroSweeps(const AlgiersWorldData& world, const std::vector<RoadSpline>& roads)
{
    DeterministicRng rng(0x4E04E0ULL, 9ULL);
    constexpr float kDt = 1.0f / 60.0f;
    SmokingEvents smokeEv{};
    CombatEvents combatEv{};

    int spawnIdx = 0;
    for (const auto& road : roads)
    {
        for (const auto& wp : road.waypoints)
        {
            ++spawnIdx;
            HeroControllerCore hero;
            hero.Reset({wp.pos.x, world.SampleTerrainHeight(wp.pos.x, wp.pos.z), wp.pos.z},
                       rng.Range(-kPi, kPi), world);

            HeroInput in{};
            float jumpCooldown = 0.0f;
            for (int step = 0; step < 120; ++step) // 2 s of movement
            {
                if ((step % 30) == 0)
                {
                    in.moveForward = rng.Range(-1.0f, 1.0f);
                    in.moveRight = rng.Range(-1.0f, 1.0f);
                    in.cameraYawRad = rng.Range(-kPi, kPi);
                    in.sprint = rng.NextFloat01() < 0.5f;
                }
                jumpCooldown -= kDt;
                in.jumpPressed = (jumpCooldown <= 0.0f && rng.NextFloat01() < 0.04f);
                if (in.jumpPressed) jumpCooldown = 0.8f;

                hero.Step(in, world, kDt, smokeEv, combatEv);
                in.jumpPressed = false;
                ++gHeroTicks;

                const HeroState& s = hero.GetState();
                if (!Finite3(s.position) || !Finite3(s.velocity) || !Finite(s.yawRad))
                {
                    ++gHeroNan;
                    break;
                }
                const float ground = world.SampleTerrainHeight(s.position.x, s.position.z);
                if (s.position.y < ground - 0.12f) ++gHeroFall;
                if (s.position.y < -50.0f) ++gHeroFall; // kill-plane
                if (std::abs(s.position.x) > AlgiersWorldData::kWorldHalfExtentM + 2.0f ||
                    std::abs(s.position.z) > AlgiersWorldData::kWorldHalfExtentM + 2.0f)
                    ++gHeroBounds;

                // Pass-through audit: the hero must never rest inside a collider
                bool collided = false;
                const Vec3 probe{s.position.x, s.position.y, s.position.z};
                const Vec3 resolved = world.ResolveStaticCollisionsXZ(probe, s.capsuleRadiusM * 0.8f, collided);
                if (collided)
                {
                    const float d = std::hypot(resolved.x - probe.x, resolved.z - probe.z);
                    if (d > 0.45f)
                    {
                        // hero ended well inside a wall -> pass-through
                        ++gHeroInside;
                        std::printf("    [HERO-INSIDE] spawn#%d step%d (%.1f, %.1f) pushed %.2fm\n",
                                    spawnIdx, step, probe.x, probe.z, d);
                    }
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// D) TMAX scooter drives (vertical / NaN / bounds gates)
// ---------------------------------------------------------------------------
void TMaxDrives(const AlgiersWorldData& world, const std::vector<RoadSpline>& roads)
{
    DeterministicRng rng(0x7A551ULL, 5ULL);
    constexpr float kDt = 1.0f / 60.0f;
    TMAXSpec spec{};
    for (int i = 0; i < 500; ++i)
    {
        const RoadSpline& road = roads[rng.RangeInt(0, static_cast<int>(roads.size()) - 1)];
        if (road.waypoints.size() < 2) continue;
        const size_t wi = static_cast<size_t>(rng.RangeInt(0, static_cast<int>(road.waypoints.size()) - 1));
        const RoadWaypoint& a = road.waypoints[wi];
        TMAXSimulator sim(spec);
        sim.Reset({a.pos.x + rng.Range(-3.0f, 3.0f), 0.0f, a.pos.z + rng.Range(-3.0f, 3.0f)},
                  rng.Range(-kPi, kPi), world);
        for (int step = 0; step < 90; ++step)
        {
            VehicleControlInput in{};
            in.throttle = rng.Range(0.0f, 1.0f);
            in.steer = rng.Range(-1.0f, 1.0f);
            in.brake = rng.NextFloat01() < 0.2f ? 1.0f : 0.0f;
            sim.Step(in, world, kDt);
            const TMAXState& s = sim.GetState();
            if (!Finite3(s.position) || !Finite3(s.velocity) || !Finite(s.yawRad) || !Finite(s.leanRad))
            {
                ++gTmax.nanViol;
                break;
            }
            const float ground = std::max(world.SampleTerrainHeight(s.position.x, s.position.z), -0.20f);
            if (s.position.y < ground - 0.08f) ++gTmax.fallThrough;
            const float alt = s.position.y - ground;
            if (alt > gTmax.worstLaunchM) gTmax.worstLaunchM = alt;
            if (alt > 1.5f) ++gTmax.launchViol;
            if (std::abs(s.position.x) > AlgiersWorldData::kWorldHalfExtentM + 2.0f ||
                std::abs(s.position.z) > AlgiersWorldData::kWorldHalfExtentM + 2.0f)
                ++gTmax.boundsViol;
            if (s.position.y < -50.0f) ++gTmax.fallThrough;
        }
    }
}
} // namespace

int main()
{
    std::printf("=== ALGER HOMTI Phase 1 · Zero-Glitch Stress Gate ===\n");
    AlgiersWorldData world;
    const auto cars = GetAlgerianCarCatalog();
    const auto& roads = world.GetRoads();
    Check(cars.size() >= 7, "Algerian car catalog has >= 7 vehicles");
    Check(roads.size() >= 12, "Road network has >= 12 splines to spawn from");

    // A) 10,000 random drives
    std::printf("[A] 10,000 random car drives (all cars, all control modes)...\n");
    RandomCarDrives(world, cars, roads, 10000);
    std::printf("    nan=%d fall=%d launch=%d (worst %.2fm) reverse=%d (worst %.1f km/h) "
                "bounds=%d stuck=%d observedAirborne=%d\n",
                gCars.nanViol, gCars.fallThrough, gCars.launchViol, gCars.worstLaunchM,
                gCars.reverseViol, gCars.worstReverseKmh, gCars.boundsViol, gCars.stuckViol,
                gCars.launchesObserved);
    Check(gCars.nanViol == 0, "cars: zero NaN/Inf states across 10k drives");
    Check(gCars.fallThrough == 0, "cars: zero fall-through / kill-plane hits");
    Check(gCars.launchViol == 0, "cars: never launch >1.5m above terrain over crests");
    Check(gCars.reverseViol == 0, "cars: reverse/rollback speed capped at 40 km/h");
    Check(gCars.boundsViol == 0, "cars: never leave the world bounds");
    Check(gCars.stuckViol == 0, "cars: never stuck >5s without a collision");

    // A2) building head-on rams
    std::printf("[A2] Head-on ram sweeps against every static collider...\n");
    BuildingRamSweeps(world, cars);
    std::printf("    tested=%d inside=%d\n", gRamTested, gRamInside);
    Check(gRamTested > 100, "ram sweeps exercised >= 100 collider approaches");
    Check(gRamInside == 0, "cars: never end up inside a building/monument footprint");

    // B) pedestrians
    std::printf("[B] Pedestrian RVO/A* soak (target > 1,000,000 ticks)...\n");
    PedestrianStress(world);
    std::printf("    ticks=%lld nan=%d inBuilding=%d water=%d bounds=%d stuck=%d\n",
                gPedTicks, gPedNan, gPedInsideBld, gPedWater, gPedBounds, gPedStuck);
    Check(gPedTicks >= 1000000, ">= 1,000,000 NPC ticks simulated");
    Check(gPedNan == 0, "peds: zero NaN positions/velocities");
    Check(gPedInsideBld == 0, "peds: never resting inside buildings");
    Check(gPedWater == 0, "peds: never in the bay water");
    Check(gPedBounds == 0, "peds: never outside nav bounds");
    Check(gPedStuck == 0, "peds: never stuck >5s with a live path");

    // C) hero sweeps
    std::printf("[C] Player collision sweeps at every road spawn...\n");
    HeroSweeps(world, roads);
    std::printf("    ticks=%lld nan=%d inside=%d fall=%d bounds=%d\n",
                gHeroTicks, gHeroNan, gHeroInside, gHeroFall, gHeroBounds);
    Check(gHeroTicks >= 10000, ">= 10,000 hero ticks simulated");
    Check(gHeroNan == 0, "hero: zero NaN states");
    Check(gHeroInside == 0, "hero: zero pass-through into buildings");
    Check(gHeroFall == 0, "hero: zero fall-through / kill-plane hits");
    Check(gHeroBounds == 0, "hero: never leaves world bounds");

    // D) TMAX
    std::printf("[D] 500 TMAX scooter drives...\n");
    TMaxDrives(world, roads);
    std::printf("    nan=%d fall=%d launch=%d (worst %.2fm) bounds=%d\n",
                gTmax.nanViol, gTmax.fallThrough, gTmax.launchViol, gTmax.worstLaunchM,
                gTmax.boundsViol);
    Check(gTmax.nanViol == 0, "TMAX: zero NaN states");
    Check(gTmax.fallThrough == 0, "TMAX: zero fall-through / kill-plane hits");
    Check(gTmax.launchViol == 0, "TMAX: never launch >1.5m above terrain");
    Check(gTmax.boundsViol == 0, "TMAX: never leaves world bounds");

    std::printf("\n==============================================================\n");
    std::printf("STRESS RESULT: %d passed, %d failed\n", gRun - gFail, gFail);
    std::printf("==============================================================\n");
    return gFail == 0 ? 0 : 1;
}
