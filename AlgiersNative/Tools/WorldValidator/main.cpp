#include "AlgiersWorldData.h"
#include "MissionSystem.h"
#include "PedestrianAI.h"
#include "TrafficSimulation.h"

#include <cmath>
#include <iostream>
#include <vector>

using namespace ElBahdja::Core;

namespace
{
float DistPointSegXZ(float px, float pz, float ax, float az, float bx, float bz) noexcept
{
    const float dx = bx - ax;
    const float dz = bz - az;
    const float l2 = dx * dx + dz * dz;
    const float t = (l2 > 1e-6f) ? Clamp(((px - ax) * dx + (pz - az) * dz) / l2, 0.0f, 1.0f) : 0.0f;
    return std::hypot(px - (ax + dx * t), pz - (az + dz * t));
}
} // namespace

int main()
{
    int violations = 0;
    AlgiersWorldData world;
    const auto& roads = world.GetRoads();
    const auto& buildings = world.GetBuildings();

    std::cout << "[WorldValidator] Checking " << roads.size() << " roads and "
              << buildings.size() << " buildings...\n";

    // 1. Every building strictly clear of every road segment (respecting closedLoop)
    for (const auto& b : buildings)
    {
        const float bRad = 0.5f * std::max(b.sizeM.x, b.sizeM.z);
        for (size_t ri = 0; ri < roads.size(); ++ri)
        {
            const auto& r = roads[ri];
            const size_t n = r.waypoints.size();
            const size_t segs = r.closedLoop ? n : (n > 0 ? n - 1 : 0);
            for (size_t si = 0; si < segs; ++si)
            {
                const auto& a = r.waypoints[si];
                const auto& c = r.waypoints[(si + 1) % n];
                const float d = DistPointSegXZ(b.position.x, b.position.z, a.pos.x, a.pos.z, c.pos.x, c.pos.z);
                const float hw = std::max(a.halfWidthM, c.halfWidthM);
                if (d < bRad + hw + 1.5f)
                {
                    std::cerr << "FAIL [ROAD-BLD] " << b.id << " @ (" << b.position.x << "," << b.position.z
                              << ") dist=" << d << " < " << (bRad + hw + 1.5f)
                              << " on road#" << ri << " seg " << si << "\n";
                    ++violations;
                }
            }
        }
        // Valid finite terrain height
        if (!std::isfinite(b.position.y))
        {
            std::cerr << "FAIL [NAN-Y] " << b.id << "\n";
            ++violations;
        }
    }

    // 2. Zero building-to-building overlaps
    for (size_t i = 0; i < buildings.size(); ++i)
    {
        const float r1 = 0.5f * std::max(buildings[i].sizeM.x, buildings[i].sizeM.z);
        for (size_t j = i + 1; j < buildings.size(); ++j)
        {
            const float r2 = 0.5f * std::max(buildings[j].sizeM.x, buildings[j].sizeM.z);
            const float d = std::hypot(buildings[i].position.x - buildings[j].position.x,
                                       buildings[i].position.z - buildings[j].position.z);
            if (d < r1 + r2 + 1.5f)
            {
                std::cerr << "FAIL [BLD-OVERLAP] " << buildings[i].id << " <-> "
                          << buildings[j].id << " dist=" << d << " < " << (r1 + r2 + 1.5f) << "\n";
                ++violations;
            }
        }
    }

    // 3. Verify Grand Chaabi Cafe (-56, 20) and DGSN HQ (56, 18) clear of ALL roads & buildings
    struct SpecialSite { const char* name; float x; float z; float r; };
    const SpecialSite sites[] = {
        { "GrandChaabiCafe", -56.0f, 20.0f, 11.5f },
        { "DGSN_HQ_1548",     56.0f, 18.0f, 10.5f },
        { "HeroSpawn",         0.0f, 46.5f,  1.2f },
        { "TmaxSpawn",         3.8f, 40.5f,  1.5f },
    };
    for (const auto& s : sites)
    {
        for (size_t ri = 0; ri < roads.size(); ++ri)
        {
            const auto& r = roads[ri];
            const size_t n = r.waypoints.size();
            const size_t segs = r.closedLoop ? n : (n > 0 ? n - 1 : 0);
            for (size_t si = 0; si < segs; ++si)
            {
                const auto& a = r.waypoints[si];
                const auto& c = r.waypoints[(si + 1) % n];
                const float d = DistPointSegXZ(s.x, s.z, a.pos.x, a.pos.z, c.pos.x, c.pos.z);
                if (d < s.r + std::max(a.halfWidthM, c.halfWidthM))
                {
                    std::cerr << "FAIL [SITE-ROAD] " << s.name << " hits road#" << ri
                              << " seg " << si << " dist=" << d << "\n";
                    ++violations;
                }
            }
        }
        for (const auto& b : buildings)
        {
            const float br = 0.5f * std::max(b.sizeM.x, b.sizeM.z);
            const float d = std::hypot(s.x - b.position.x, s.z - b.position.z);
            if (d < s.r + br)
            {
                std::cerr << "FAIL [SITE-BLD] " << s.name << " hits " << b.id << " dist=" << d << "\n";
                ++violations;
            }
        }
    }

    // 4. Verify all 7 esplanade parked player cars clear of mosques, cafe, buildings & outdoor tables
    const float parkedCars[7][2] = {
        { -5.0f, 42.0f }, {  11.2f, 43.0f }, { -12.0f, 46.5f },
        { 18.5f, 46.5f }, { -20.5f, 52.0f }, {  26.0f, 50.0f }, { -28.0f, 54.0f }
    };
    for (int ci = 0; ci < 7; ++ci)
    {
        for (const auto& b : buildings)
        {
            const float br = 0.5f * std::max(b.sizeM.x, b.sizeM.z);
            const float d = std::hypot(parkedCars[ci][0] - b.position.x, parkedCars[ci][1] - b.position.z);
            if (d < br + 4.0f)
            {
                std::cerr << "FAIL [PARKED-BLD] car#" << ci << " too close to " << b.id << " dist=" << d << "\n";
                ++violations;
            }
        }
        if (std::hypot(parkedCars[ci][0] - (-56.0f), parkedCars[ci][1] - 20.0f) < 16.0f)
        {
            std::cerr << "FAIL [PARKED-CAFE] car#" << ci << " inside Grand Cafe\n";
            ++violations;
        }
    }

    // 5. Simulate 28 live AI traffic vehicles for 180 seconds (3,600 ticks @ 20 Hz):
    //    ZERO cars may EVER enter any mosque, Grand Cafe, DGSN HQ, or solid building,
    //    AND all vehicles must travel meaningful distance (zero permanently frozen cars!).
    AlgiersTrafficSimulation traffic;
    traffic.Initialize(world, 28, 160001ULL);
    std::vector<float> distMoved(traffic.GetAgents().size(), 0.0f);
    std::vector<Vec3> prevPos;
    for (const auto& ag : traffic.GetAgents()) prevPos.push_back(ag.position);

    std::vector<int> honks;
    int mosqueCarHits = 0;
    int cafeCarHits = 0;
    int bldCarHits = 0;
    for (int tick = 0; tick < 3600; ++tick)
    {
        traffic.Step(world, {999.0f, 0.0f, 999.0f}, 0.05f, honks);
        const auto& agents = traffic.GetAgents();
        for (size_t i = 0; i < agents.size(); ++i)
        {
            const auto& ag = agents[i];
            if (!std::isfinite(ag.position.x) || !std::isfinite(ag.position.y) || !std::isfinite(ag.position.z))
            {
                std::cerr << "FAIL [TRAFFIC-NAN] agent#" << ag.id << "\n";
                ++violations;
                continue;
            }
            distMoved[i] += std::hypot(ag.position.x - prevPos[i].x, ag.position.z - prevPos[i].z);
            prevPos[i] = ag.position;

            for (const auto& b : buildings)
            {
                const bool isMosque = (b.archetype == BuildingArchetype::NeighborhoodMosque ||
                                       b.archetype == BuildingArchetype::KetchaouaLandmarkMosque);
                const float r = 0.5f * std::max(b.sizeM.x, b.sizeM.z) + (isMosque ? 2.5f : 1.0f);
                const float d = std::hypot(ag.position.x - b.position.x, ag.position.z - b.position.z);
                if (d < r)
                {
                    if (isMosque) ++mosqueCarHits;
                    else ++bldCarHits;
                }
            }
            if (std::hypot(ag.position.x - (-56.0f), ag.position.z - 20.0f) < 13.0f)
                ++cafeCarHits;
        }
    }
    if (mosqueCarHits > 0)
    {
        std::cerr << "FAIL [TRAFFIC-IN-MOSQUE] hits=" << mosqueCarHits << "\n";
        violations += mosqueCarHits;
    }
    if (cafeCarHits > 0)
    {
        std::cerr << "FAIL [TRAFFIC-IN-CAFE] hits=" << cafeCarHits << "\n";
        violations += cafeCarHits;
    }
    if (bldCarHits > 0)
    {
        std::cerr << "FAIL [TRAFFIC-IN-BLD] hits=" << bldCarHits << "\n";
        violations += bldCarHits;
    }
    int stuckCars = 0;
    for (size_t i = 0; i < distMoved.size(); ++i)
    {
        if (distMoved[i] < 25.0f)
        {
            std::cerr << "FAIL [TRAFFIC-STUCK] agent#" << (i + 1) << " moved only " << distMoved[i] << "m in 180s\n";
            ++stuckCars;
        }
    }
    violations += stuckCars;

    // 6. Verify all 12 mission pickups sit outside solid buildings & mosques
    AlgiersMissionSystem ms;
    ms.Initialize();
    for (const auto& pk : ms.GetPickups())
    {
        for (const auto& b : buildings)
        {
            const float r = 0.5f * std::max(b.sizeM.x, b.sizeM.z);
            if (std::hypot(pk.x - b.position.x, pk.z - b.position.z) < r)
            {
                std::cerr << "FAIL [PICKUP-IN-BLD] pickup#" << pk.id << " inside " << b.id << "\n";
                ++violations;
            }
        }
    }

    // 7. Build sidewalk navgrid and validate A* pathfinding around Maqam Echahid
    SidewalkNavGrid nav;
    nav.Build([&](float wx, float wz) -> uint8_t {
        if (wz < -332.0f) return 0; // Mediterranean Sea
        if (std::hypot(wx, wz) < 30.0f) return 0; // Maqam sanctuary center
        for (const auto& b : buildings)
        {
            const float r = 0.5f * std::max(b.sizeM.x, b.sizeM.z) + 1.0f;
            if (std::hypot(wx - b.position.x, wz - b.position.z) < r) return 0;
        }
        return (world.SampleSurfaceType(wx, wz) == SurfaceType::Asphalt) ? 6 : 1;
    });
    std::vector<Vec2> path;
    if (!nav.FindPath({0.0f, 48.0f}, {-42.0f, 34.0f}, path) || path.empty())
    {
        std::cerr << "FAIL [NAV-ASTAR] Could not route between Maqam plaza and Grand Cafe plaza!\n";
        ++violations;
    }

    // 8. v7.0.0: Enforce 24 districts & mosques strictly closed/hidden
    const auto& dSpawns = AlgiersWorldData::GetDistrictSpawns();
    if (AlgiersWorldData::kDistrictCount != 24 || static_cast<int>(dSpawns.size()) != 24)
    {
        std::cerr << "FAIL [DISTRICTS] Expected 24 districts, got " << dSpawns.size() << "\n";
        ++violations;
    }
    if (AlgiersWorldData::kMosquesVisible)
    {
        std::cerr << "FAIL [MOSQUE-CLOSED] kMosquesVisible must be false in v7.0.0!\n";
        ++violations;
    }
    for (const auto& b : buildings)
    {
        if (b.archetype == BuildingArchetype::NeighborhoodMosque ||
            b.archetype == BuildingArchetype::KetchaouaLandmarkMosque)
        {
            std::cerr << "FAIL [MOSQUE-CLOSED] Mosque building still present: " << b.id << "\n";
            ++violations;
        }
    }

    if (violations == 0)
    {
        std::cout << "[WorldValidator] PASS! 0 violations across " << buildings.size()
                  << " buildings, " << world.GetRoads().size() << " roads, "
                  << dSpawns.size() << " districts, "
                  << "28 AI vehicles (3600 ticks, 0 cafe/bld hits, 0 stuck, mosques=CLOSED), "
                  << ms.GetPickups().size() << " pickups, "
                  << ms.GetAllMissions().size() << " LAMA gang missions, "
                  << "A* path (" << path.size() << " nodes).\n";
        return 0;
    }
    std::cerr << "[WorldValidator] FAILED with " << violations << " total violation(s).\n";
    return 1;
}
