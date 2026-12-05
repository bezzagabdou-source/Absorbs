#include "TrafficSimulation.h"

namespace ElBahdja::Core
{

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
                if ((existing.position - wp.pos).LengthSq() < 22.0f * 22.0f)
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
        if (road.waypoints.size() < 2) continue;

        const size_t n = road.waypoints.size();
        const int wpIdx = (i * 3) % static_cast<int>(n);
        const auto& a = road.waypoints[static_cast<size_t>(wpIdx)];
        const auto& b = road.waypoints[(static_cast<size_t>(wpIdx) + 1) % n];

        const auto& spec = catalog[static_cast<size_t>(rng.RangeInt(0, static_cast<int>(catalog.size()) - 1))];
        TrafficAgent ag;
        ag.id = i + 1;
        ag.model = spec.model;
        ag.paintColor = spec.primaryPaint;
        // Mostly Wilaya 16 (Alger), plus realistic neighboring commuter plates (09 Blida, 35 Boumerdes, 42 Tipaza, 15 Tizi Ouzou, 31 Oran)
        const uint8_t wilayas[8] = {16, 16, 16, 16, 9, 35, 42, 31};
        ag.plate = AlgiersWorldData::GenerateWilayaPlate(rng, 1, wilayas[rng.RangeInt(0, 7)]);
        ag.roadIndex = rIdx;
        ag.waypointIndex = wpIdx;
        ag.segmentT = rng.Range(0.05f, 0.85f);
        ag.laneOffsetM = (i % 2 == 0) ? 2.5f : 2.1f;
        ag.targetSpeedMs = (a.speedLimitKmh / 3.6f) * rng.Range(0.68f, 0.96f);
        ag.speedMs = ag.targetSpeedMs * 0.65f;

        const Vec2 dir = Vec2{b.pos.x - a.pos.x, b.pos.z - a.pos.z}.Normalized();
        const Vec2 right{-dir.y, dir.x};
        const float px = Lerp(a.pos.x, b.pos.x, ag.segmentT) + right.x * ag.laneOffsetM;
        const float pz = Lerp(a.pos.z, b.pos.z, ag.segmentT) + right.y * ag.laneOffsetM;
        ag.position = {px, world.SampleTerrainHeight(px, pz), pz};
        ag.yawRad = std::atan2(dir.x, -dir.y);
        agents_.push_back(std::move(ag));
    }
}

void AlgiersTrafficSimulation::Step(const AlgiersWorldData& world, const Vec3& playerPos,
                                    float dt, std::vector<int>& outHonkingAgentIds)
{
    outHonkingAgentIds.clear();
    const float h = Clamp(dt, 0.0f, 0.08f);
    if (h <= 1e-6f) return;

    // 1. Advance Algiers intersection traffic light phases
    for (auto& inter : intersections_)
    {
        inter.phaseTimerS += h;
        const float phaseDur = (inter.phase == TrafficLightPhase::NorthSouthGreen ||
                                inter.phase == TrafficLightPhase::EastWestGreen) ? 14.0f : 3.0f;
        if (inter.phaseTimerS >= phaseDur)
        {
            inter.phaseTimerS -= phaseDur;
            inter.phase = static_cast<TrafficLightPhase>((static_cast<uint8_t>(inter.phase) + 1) % 4);
        }
    }

    const auto& roads = world.GetRoads();

    // 2. Step each AI Algerian car using smooth headway gap braking
    for (size_t i = 0; i < agents_.size(); ++i)
    {
        auto& ag = agents_[i];
        ag.honkCooldownS = std::max(0.0f, ag.honkCooldownS - h);
        ag.honking = false;

        const auto& road = roads[static_cast<size_t>(ag.roadIndex)];
        const size_t n = road.waypoints.size();
        const auto& a = road.waypoints[static_cast<size_t>(ag.waypointIndex)];
        const auto& b = road.waypoints[(static_cast<size_t>(ag.waypointIndex) + 1) % n];

        const Vec2 seg{b.pos.x - a.pos.x, b.pos.z - a.pos.z};
        const float segLen = std::max(seg.Length(), 0.5f);
        const Vec2 dir = seg / segLen;
        const Vec2 right{-dir.y, dir.x};

        float desiredSpeed = ag.targetSpeedMs;

        // Slow gently for Algerian speedbumps ("dodanes")
        if (world.SampleSpeedBumpOffset(ag.position.x + dir.x * 4.0f, ag.position.z + dir.y * 4.0f) > 0.01f)
        {
            desiredSpeed = std::min(desiredSpeed, 5.2f);
        }

        // Check red traffic light right ahead
        for (const auto& inter : intersections_)
        {
            const Vec2 toInter{inter.position.x - ag.position.x, inter.position.z - ag.position.z};
            const float dist = toInter.Length();
            if (dist < 16.0f && dist > 6.5f && toInter.Dot(dir) > dist * 0.72f)
            {
                const bool movingNS = std::abs(dir.y) >= std::abs(dir.x);
                const bool isRed = movingNS
                    ? (inter.phase == TrafficLightPhase::EastWestGreen || inter.phase == TrafficLightPhase::EastWestAmber)
                    : (inter.phase == TrafficLightPhase::NorthSouthGreen || inter.phase == TrafficLightPhase::NorthSouthAmber);
                if (isRed) desiredSpeed = 0.0f;
            }
        }

        // Check leading traffic agent headway
        for (size_t j = 0; j < agents_.size(); ++j)
        {
            if (i == j) continue;
            const auto& other = agents_[j];
            const Vec2 delta{other.position.x - ag.position.x, other.position.z - ag.position.z};
            const float d = delta.Length();
            if (d < 14.0f && d > 0.1f)
            {
                const float ahead = delta.Dot(dir);
                const float lat   = std::abs(delta.Dot(right));
                if (ahead > 0.0f && lat < 2.6f)
                {
                    if (ahead < 7.8f) desiredSpeed = 0.0f;
                    else desiredSpeed = std::min(desiredSpeed, other.speedMs * 0.85f);
                }
            }
        }

        // Check player crossing / cutting off the lane -> realistic Algiers horn reaction!
        {
            const Vec2 toPlayer{playerPos.x - ag.position.x, playerPos.z - ag.position.z};
            const float ahead = toPlayer.Dot(dir);
            const float lat   = std::abs(toPlayer.Dot(right));
            if (ahead > 1.5f && ahead < 13.5f && lat < 2.9f)
            {
                desiredSpeed = (ahead < 7.5f) ? 0.0f : std::min(desiredSpeed, 3.0f);
                if (ag.honkCooldownS <= 0.0f)
                {
                    ag.honking = true;
                    ag.honkCooldownS = 5.5f;
                    outHonkingAgentIds.push_back(ag.id);
                }
            }
        }

        // Smooth acceleration / braking
        ag.braking = (desiredSpeed < ag.speedMs - 0.6f);
        const float rate = ag.braking ? 7.5f : 2.6f;
        ag.speedMs = ExpDecay(ag.speedMs, desiredSpeed, rate, h);
        if (desiredSpeed == 0.0f && ag.speedMs < 0.15f) ag.speedMs = 0.0f;

        // Advance spline
        ag.segmentT += (ag.speedMs * h) / segLen;
        while (ag.segmentT >= 1.0f)
        {
            ag.segmentT -= 1.0f;
            ag.waypointIndex = (ag.waypointIndex + 1) % static_cast<int>(n);
        }

        const auto& na = road.waypoints[static_cast<size_t>(ag.waypointIndex)];
        const auto& nb = road.waypoints[(static_cast<size_t>(ag.waypointIndex) + 1) % n];
        const Vec2 nDir = Vec2{nb.pos.x - na.pos.x, nb.pos.z - na.pos.z}.Normalized();
        const Vec2 nRight{-nDir.y, nDir.x};

        const float px = Lerp(na.pos.x, nb.pos.x, ag.segmentT) + nRight.x * ag.laneOffsetM;
        const float pz = Lerp(na.pos.z, nb.pos.z, ag.segmentT) + nRight.y * ag.laneOffsetM;
        const float py = world.SampleTerrainHeight(px, pz);
        const float pyAhead = world.SampleTerrainHeight(px + nDir.x * 2.5f, pz + nDir.y * 2.5f);

        ag.position = {px, py, pz};
        ag.pitchRad = ExpDecay(ag.pitchRad, std::atan2(pyAhead - py, 2.5f), 10.0f, h);

        const float targetYaw = std::atan2(nDir.x, -nDir.y);
        float diff = targetYaw - ag.yawRad;
        while (diff >  kPi) diff -= kTwoPi;
        while (diff < -kPi) diff += kTwoPi;
        ag.yawRad += diff * Clamp(6.5f * h, 0.0f, 1.0f);
        ag.wheelSpinRad += (ag.speedMs / 0.305f) * h;
    }
}

} // namespace ElBahdja::Core
