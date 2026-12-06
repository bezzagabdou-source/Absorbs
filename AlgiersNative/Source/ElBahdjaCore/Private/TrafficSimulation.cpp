#include "TrafficSimulation.h"
#include <algorithm>
#include <cmath>

namespace ElBahdja::Core
{

namespace
{
inline float ShortestAngleDelta(float fromRad, float toRad) noexcept
{
    float d = std::fmod(toRad - fromRad + kPi, kTwoPi);
    if (d < 0.0f) d += kTwoPi;
    return d - kPi;
}

inline float SmoothStepF_Local(float e0, float e1, float x) noexcept
{
    const float t = Clamp((x - e0) / std::max(1e-5f, e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline void ComputeSegmentEndpoints(const RoadSpline& road, int wpIdx, int dir,
                                    Vec3& outA, Vec3& outB, float& outLimitKmh, float& outHalfW) noexcept
{
    const int n = static_cast<int>(road.waypoints.size());
    const int aIdx = ((wpIdx % n) + n) % n;
    int bIdx = aIdx + (dir >= 0 ? 1 : -1);
    if (road.closedLoop)
    {
        bIdx = ((bIdx % n) + n) % n;
    }
    else
    {
        bIdx = Clamp(bIdx, 0, n - 1);
    }
    const auto& a = road.waypoints[static_cast<size_t>(aIdx)];
    const auto& b = road.waypoints[static_cast<size_t>(bIdx)];
    outA = a.pos;
    outB = b.pos;
    outLimitKmh = a.speedLimitKmh;
    outHalfW = std::min(a.halfWidthM, b.halfWidthM);
}
} // namespace

void AlgiersTrafficSimulation::Initialize(const AlgiersWorldData& world, int vehicleCount, uint64_t seed)
{
    agents_.clear();
    intersections_.clear();

    const auto& roads = world.GetRoads();
    if (roads.empty()) return;

    // Collect signaled intersections directly from road waypoints
    for (const auto& road : roads)
    {
        for (const auto& wp : road.waypoints)
        {
            if (!wp.hasTrafficLight) continue;
            bool duplicate = false;
            for (const auto& existing : intersections_)
            {
                if ((existing.position - wp.pos).LengthSq() < 24.0f * 24.0f)
                {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate)
            {
                TrafficIntersection inter;
                inter.position = wp.pos;
                inter.phaseTimerS = static_cast<float>(intersections_.size() * 4) * 1.1f;
                intersections_.push_back(inter);
            }
        }
    }

    const auto catalog = GetAlgerianCarCatalog();
    DeterministicRng rng(seed, 16ULL);

    for (int i = 0; i < vehicleCount; ++i)
    {
        const int rIdx = i % static_cast<int>(roads.size());
        const auto& road = roads[static_cast<size_t>(rIdx)];
        const int n = static_cast<int>(road.waypoints.size());
        if (n < 2) continue;

        // Bidirectional 2-lane right-hand Algiers traffic!
        const int dirSign = ((i / static_cast<int>(roads.size())) % 2 == 0) ? 1 : -1;
        int wpIdx = (i * 3) % (road.closedLoop ? n : (n - 1));
        if (!road.closedLoop && dirSign < 0)
        {
            wpIdx = Clamp(wpIdx + 1, 1, n - 1);
        }

        Vec3 aPos, bPos;
        float speedLimitKmh = 55.0f;
        float halfW = 6.0f;
        ComputeSegmentEndpoints(road, wpIdx, dirSign, aPos, bPos, speedLimitKmh, halfW);

        const auto& spec = catalog[static_cast<size_t>(rng.RangeInt(0, static_cast<int>(catalog.size()) - 1))];
        TrafficAgent ag;
        ag.id = i + 1;
        ag.model = spec.model;
        ag.paintColor = spec.primaryPaint;
        const uint8_t wilayas[8] = {16, 16, 16, 16, 9, 35, 42, 31};
        ag.plate = AlgiersWorldData::GenerateWilayaPlate(rng, 1, wilayas[rng.RangeInt(0, 7)]);
        ag.roadIndex = rIdx;
        ag.waypointIndex = wpIdx;
        ag.direction = dirSign;
        ag.segmentT = 0.15f + 0.65f * (static_cast<float>((i * 7) % 11) / 10.0f);
        // Right-hand driving lane safely inside asphalt shoulder (curbs sit at ±halfW)
        ag.laneOffsetM = Clamp(halfW * 0.44f, 2.2f, 3.1f);
        ag.targetSpeedMs = (speedLimitKmh / 3.6f) * rng.Range(0.70f, 0.94f);
        ag.speedMs = ag.targetSpeedMs * 0.55f;

        const Vec2 segDir = Vec2{bPos.x - aPos.x, bPos.z - aPos.z}.Normalized();
        const Vec2 right{-segDir.y, segDir.x};
        const float px = Lerp(aPos.x, bPos.x, ag.segmentT) + right.x * ag.laneOffsetM;
        const float pz = Lerp(aPos.z, bPos.z, ag.segmentT) + right.y * ag.laneOffsetM;
        ag.position = {px, world.SampleTerrainHeight(px, pz), pz};
        ag.yawRad = std::atan2(segDir.x, -segDir.y);

        // Enforce initial spacing so two cars never spawn overlapping on the same road
        bool tooClose = false;
        for (const auto& prev : agents_)
        {
            const float dx = prev.position.x - ag.position.x;
            const float dz = prev.position.z - ag.position.z;
            if (dx * dx + dz * dz < 11.0f * 11.0f) { tooClose = true; break; }
        }
        if (tooClose)
        {
            ag.segmentT = std::fmod(ag.segmentT + 0.48f, 0.92f);
            const float nx = Lerp(aPos.x, bPos.x, ag.segmentT) + right.x * ag.laneOffsetM;
            const float nz = Lerp(aPos.z, bPos.z, ag.segmentT) + right.y * ag.laneOffsetM;
            ag.position = {nx, world.SampleTerrainHeight(nx, nz), nz};
        }

        agents_.push_back(std::move(ag));
    }
}

void AlgiersTrafficSimulation::NotifyBump(int agentIndex, float stopDurationScale) noexcept
{
    if (agentIndex < 0 || agentIndex >= static_cast<int>(agents_.size())) return;
    auto& ag = agents_[static_cast<size_t>(agentIndex)];
    ag.speedMs = 0.0f;
    ag.braking = true;
    ag.blockedTimeS = std::max(0.0f, ag.blockedTimeS - 1.5f * stopDurationScale);
    if (ag.honkCooldownS <= 0.0f)
    {
        ag.honking = true;
        ag.honkCooldownS = 4.5f;
    }
}

void AlgiersTrafficSimulation::Step(const AlgiersWorldData& world, const Vec3& playerPos,
                                    float dt, std::vector<int>& outHonkingAgentIds)
{
    outHonkingAgentIds.clear();
    const float h = Clamp(dt, 0.0f, 0.08f);
    if (h <= 1e-6f) return;

    const auto& roads = world.GetRoads();
    if (roads.empty()) return;

    // 1. Advance signaled Algiers intersection traffic lights
    for (auto& inter : intersections_)
    {
        inter.phaseTimerS += h;
        const float phaseDur = (inter.phase == TrafficLightPhase::NorthSouthGreen ||
                                inter.phase == TrafficLightPhase::EastWestGreen) ? 13.0f : 2.8f;
        if (inter.phaseTimerS >= phaseDur)
        {
            inter.phaseTimerS -= phaseDur;
            inter.phase = static_cast<TrafficLightPhase>((static_cast<uint8_t>(inter.phase) + 1) % 4);
        }
    }

    // 2. Step each AI vehicle with IDM car-following, smooth corner slowdown,
    //    bidirectional lanes, proper open-road U-turns, dynamic obstacle yielding & deadlock breaker!
    for (size_t i = 0; i < agents_.size(); ++i)
    {
        auto& ag = agents_[i];
        ag.honkCooldownS = std::max(0.0f, ag.honkCooldownS - h);
        ag.honking = false;

        const auto& road = roads[static_cast<size_t>(ag.roadIndex)];
        const int n = static_cast<int>(road.waypoints.size());
        if (n < 2) continue;

        Vec3 aPos, bPos;
        float speedLimitKmh = 55.0f;
        float halfW = 6.0f;
        ComputeSegmentEndpoints(road, ag.waypointIndex, ag.direction, aPos, bPos, speedLimitKmh, halfW);

        const Vec2 seg{bPos.x - aPos.x, bPos.z - aPos.z};
        const float segLen = std::max(seg.Length(), 0.5f);
        const Vec2 dir = seg / segLen;
        const Vec2 right{-dir.y, dir.x};

        // Look ahead to next segment to smoothly slow down before sharp curves!
        int nextWp = ag.waypointIndex + ag.direction;
        int nextDirSign = ag.direction;
        if (road.closedLoop)
        {
            nextWp = ((nextWp % n) + n) % n;
        }
        else if (nextWp <= 0)
        {
            nextWp = 0;
            nextDirSign = 1;
        }
        else if (nextWp >= n - 1)
        {
            nextWp = n - 1;
            nextDirSign = -1;
        }
        Vec3 naPos, nbPos;
        float nextLimit = 55.0f, nextHW = 6.0f;
        ComputeSegmentEndpoints(road, nextWp, nextDirSign, naPos, nbPos, nextLimit, nextHW);
        const Vec2 nextDir = Vec2{nbPos.x - naPos.x, nbPos.z - naPos.z}.Normalized();

        float desiredSpeed = ag.targetSpeedMs * aiPaceScale_;

        // Corner speed adaptation within 24m of vertex
        const float distToCorner = (1.0f - ag.segmentT) * segLen;
        if (distToCorner < 24.0f)
        {
            const float turnCos = Clamp(dir.Dot(nextDir), -1.0f, 1.0f);
            if (turnCos < 0.88f)
            {
                const float cornerFactor = Lerp(0.36f, 0.96f, Clamp((turnCos + 0.35f) / 1.23f, 0.0f, 1.0f));
                const float blend = Clamp(1.0f - distToCorner / 24.0f, 0.0f, 1.0f);
                desiredSpeed = std::min(desiredSpeed, desiredSpeed * Lerp(1.0f, cornerFactor, blend));
            }
        }

        // Slow gently for Algerian speedbumps ("dodanes")
        if (world.SampleSpeedBumpOffset(ag.position.x + dir.x * 4.5f, ag.position.z + dir.y * 4.5f) > 0.01f)
        {
            desiredSpeed = std::min(desiredSpeed, 4.8f);
        }

        // Respect red intersection lights (with graceful deadlock exemption if already stuck > 16s)
        bool stoppedForRed = false;
        if (ag.blockedTimeS < 16.0f)
        {
            for (const auto& inter : intersections_)
            {
                const Vec2 toInter{inter.position.x - ag.position.x, inter.position.z - ag.position.z};
                const float dist = toInter.Length();
                if (dist < 17.5f && dist > 6.8f && toInter.Dot(dir) > dist * 0.74f)
                {
                    const bool movingNS = std::abs(dir.y) >= std::abs(dir.x);
                    const bool isRed = movingNS
                        ? (inter.phase == TrafficLightPhase::EastWestGreen || inter.phase == TrafficLightPhase::EastWestAmber)
                        : (inter.phase == TrafficLightPhase::NorthSouthGreen || inter.phase == TrafficLightPhase::NorthSouthAmber);
                    if (isRed)
                    {
                        const float brakeRatio = Clamp((dist - 8.2f) / 9.3f, 0.0f, 1.0f);
                        desiredSpeed = std::min(desiredSpeed, desiredSpeed * brakeRatio * 0.45f);
                        if (dist < 10.5f) { desiredSpeed = 0.0f; stoppedForRed = true; }
                    }
                }
            }
        }

        // IDM-style forward radar checking other traffic vehicles (same-lane & cross-junction yielding!)
        bool blockedByCar = false;
        for (size_t j = 0; j < agents_.size(); ++j)
        {
            if (i == j) continue;
            const auto& other = agents_[j];
            const Vec2 delta{other.position.x - ag.position.x, other.position.z - ag.position.z};
            const float dSq = delta.LengthSq();
            if (dSq > 24.0f * 24.0f || dSq < 1e-4f) continue;

            const float ahead = delta.Dot(dir);
            if (ahead <= 0.2f) continue;
            const float lat = std::abs(delta.Dot(right));
            const Vec2 oFwd{std::sin(other.yawRad), -std::cos(other.yawRad)};
            const float align = dir.Dot(oFwd);

            // Same direction headway cone
            if (align > 0.35f && lat < 2.8f)
            {
                const float safeGap = 8.2f + ag.speedMs * 0.55f;
                if (ahead < 8.0f)
                {
                    desiredSpeed = 0.0f;
                    blockedByCar = true;
                }
                else if (ahead < safeGap)
                {
                    const float t = Clamp((ahead - 8.0f) / std::max(1.0f, safeGap - 8.0f), 0.0f, 1.0f);
                    desiredSpeed = std::min(desiredSpeed, Lerp(other.speedMs * 0.72f, desiredSpeed, t));
                }
            }
            // Cross-traffic junction right-of-way (higher ID yields to lower ID to prevent symmetric deadlock!)
            else if (std::abs(align) <= 0.45f && lat < 4.6f && ahead < 11.5f)
            {
                if (other.speedMs > 1.2f || ag.id > other.id)
                {
                    desiredSpeed = (ahead < 8.5f) ? 0.0f : std::min(desiredSpeed, 2.2f);
                    blockedByCar = (desiredSpeed < 0.2f);
                }
            }
        }

        // Yield smoothly to player hero / driven vehicle
        bool blockedByPlayer = false;
        {
            const Vec2 toPlayer{playerPos.x - ag.position.x, playerPos.z - ag.position.z};
            const float ahead = toPlayer.Dot(dir);
            const float lat = std::abs(toPlayer.Dot(right));
            if (ahead > 0.8f && ahead < 18.0f && lat < 3.1f)
            {
                if (ahead < 8.2f)
                {
                    desiredSpeed = 0.0f;
                    blockedByPlayer = true;
                }
                else
                {
                    desiredSpeed = std::min(desiredSpeed, Lerp(0.8f, 6.0f, (ahead - 8.2f) / 9.8f));
                }
                if (ahead < 11.5f && ag.honkCooldownS <= 0.0f)
                {
                    ag.honking = true;
                    ag.honkCooldownS = 5.5f;
                    outHonkingAgentIds.push_back(ag.id);
                }
            }
        }

        // Yield smoothly to parked player cars, TMAX, and DGSN cruisers
        for (const auto& obs : dynamicObstacles_)
        {
            const Vec2 toObs{obs.x - ag.position.x, obs.z - ag.position.z};
            const float ahead = toObs.Dot(dir);
            const float lat = std::abs(toObs.Dot(right));
            const float latLim = obs.radiusM + 1.25f;
            const float stopDist = obs.radiusM + 5.4f;
            if (ahead > 0.8f && ahead < stopDist + 7.5f && lat < latLim)
            {
                if (ahead < stopDist)
                {
                    desiredSpeed = 0.0f;
                    blockedByCar = true;
                }
                else
                {
                    desiredSpeed = std::min(desiredSpeed, 3.2f);
                }
            }
        }

        // Smart Deadlock / Stuck Breaker: never allow a car to freeze permanently!
        if (desiredSpeed < 0.25f && !stoppedForRed && !blockedByPlayer)
        {
            ag.blockedTimeS += h;
            if (ag.blockedTimeS > 6.5f && blockedByCar)
            {
                // Polite gentle creep/advance to unstick intersection deadlocks
                desiredSpeed = 3.6f;
                if (ag.blockedTimeS > 11.0f)
                {
                    ag.blockedTimeS = 0.0f;
                    // Relocate slightly forward along lane only if no car right there
                    ag.segmentT = std::min(0.95f, ag.segmentT + 0.14f);
                }
            }
        }
        else if (ag.speedMs > 1.2f)
        {
            ag.blockedTimeS = std::max(0.0f, ag.blockedTimeS - h * 2.0f);
        }

        // Smooth acceleration / realistic braking
        ag.braking = (desiredSpeed < ag.speedMs - 0.55f) || (desiredSpeed == 0.0f && ag.speedMs < 0.5f && (stoppedForRed || blockedByPlayer || blockedByCar));
        const float accelRate = (desiredSpeed < ag.speedMs) ? 7.2f : 2.35f;
        ag.speedMs = ExpDecay(ag.speedMs, desiredSpeed, accelRate, h);
        if (desiredSpeed == 0.0f && ag.speedMs < 0.12f) ag.speedMs = 0.0f;

        // Spin wheels accurately from ground speed (r = 0.31m)
        ag.wheelSpinRad = std::fmod(ag.wheelSpinRad + (ag.speedMs * h) / 0.31f, kTwoPi * 32.0f);

        // Advance spline respecting closedLoop vs open-road smooth U-turn!
        ag.segmentT += (ag.speedMs * h) / segLen;
        while (ag.segmentT >= 1.0f)
        {
            ag.segmentT -= 1.0f;
            if (road.closedLoop)
            {
                ag.waypointIndex = ((ag.waypointIndex + ag.direction) % n + n) % n;
            }
            else
            {
                const int nxt = ag.waypointIndex + ag.direction;
                if (nxt <= 0)
                {
                    ag.waypointIndex = 0;
                    ag.direction = 1;
                }
                else if (nxt >= n - 1)
                {
                    ag.waypointIndex = n - 1;
                    ag.direction = -1;
                }
                else
                {
                    ag.waypointIndex = nxt;
                }
            }
        }

        // Recompute position with smooth corner curve blending
        Vec3 curA, curB;
        float curLim = 55.0f, curHW = 6.0f;
        ComputeSegmentEndpoints(road, ag.waypointIndex, ag.direction, curA, curB, curLim, curHW);
        const Vec2 curDir = Vec2{curB.x - curA.x, curB.z - curA.z}.Normalized();
        const Vec2 curRight{-curDir.y, curDir.x};
        const float laneOff = Clamp(curHW * 0.44f, 2.2f, 3.1f);
        ag.laneOffsetM = ExpDecay(ag.laneOffsetM, laneOff, 5.0f, h);

        float targetX = Lerp(curA.x, curB.x, ag.segmentT) + curRight.x * ag.laneOffsetM;
        float targetZ = Lerp(curA.z, curB.z, ag.segmentT) + curRight.y * ag.laneOffsetM;

        // Smooth lateral rounding when gliding around road spline corners
        const float cornerBlend = SmoothStepF_Local(0.84f, 1.0f, ag.segmentT);
        const float targetYaw = std::atan2(
            Lerp(curDir.x, nextDir.x, cornerBlend * 0.48f),
            -Lerp(curDir.y, nextDir.y, cornerBlend * 0.48f));
        ag.yawRad += ShortestAngleDelta(ag.yawRad, targetYaw) * std::min(1.0f, h * 6.5f);

        // Hard Mosque & Grand Café Sanctuary Exclusion Guard (zero car EVER enters a mosque or café!)
        for (const auto& b : world.GetBuildings())
        {
            if (b.archetype == BuildingArchetype::NeighborhoodMosque ||
                b.archetype == BuildingArchetype::KetchaouaLandmarkMosque)
            {
                const float exclR = 0.5f * std::max(b.sizeM.x, b.sizeM.z) + 3.2f;
                const float dx = targetX - b.position.x;
                const float dz = targetZ - b.position.z;
                const float d = std::hypot(dx, dz);
                if (d < exclR && d > 1e-4f)
                {
                    targetX = b.position.x + (dx / d) * exclR;
                    targetZ = b.position.z + (dz / d) * exclR;
                }
            }
        }

        const float yCenter = world.SampleTerrainHeight(targetX, targetZ)
                            + world.SampleSpeedBumpOffset(targetX, targetZ);
        const Vec2 fwd{std::sin(ag.yawRad), -std::cos(ag.yawRad)};
        const float yFront = world.SampleTerrainHeight(targetX + fwd.x * 1.45f, targetZ + fwd.y * 1.45f)
                           + world.SampleSpeedBumpOffset(targetX + fwd.x * 1.45f, targetZ + fwd.y * 1.45f);
        const float yBack  = world.SampleTerrainHeight(targetX - fwd.x * 1.45f, targetZ - fwd.y * 1.45f)
                           + world.SampleSpeedBumpOffset(targetX - fwd.x * 1.45f, targetZ - fwd.y * 1.45f);
        const float targetPitch = std::atan2(yFront - yBack, 2.90f);
        ag.pitchRad = ExpDecay(ag.pitchRad, Clamp(targetPitch, -0.35f, 0.35f), 10.0f, h);
        ag.position = {targetX, yCenter, targetZ};
    }
}

} // namespace ElBahdja::Core
