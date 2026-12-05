#pragma once

#include "AlgiersWorldData.h"
#include "CoreMath.h"
#include "VehicleSpecs.h"
#include <cstdint>
#include <vector>

namespace ElBahdja::Core
{

enum class TrafficLightPhase : uint8_t
{
    NorthSouthGreen = 0,
    NorthSouthAmber,
    EastWestGreen,
    EastWestAmber
};

struct TrafficIntersection
{
    Vec3 position;
    float stopRadiusM = 14.0f;
    float phaseTimerS = 0.0f;
    TrafficLightPhase phase = TrafficLightPhase::NorthSouthGreen;
};

struct TrafficAgent
{
    int id = 0;
    AlgerianCarModel model = AlgerianCarModel::RenaultSymbolTaxi;
    ColorRGBA paintColor;
    AlgerianLicensePlate plate;
    int roadIndex = 0;
    int waypointIndex = 0;
    float segmentT = 0.0f;
    float laneOffsetM = 2.2f; // Right-hand driving in Algeria
    Vec3 position;
    float yawRad = 0.0f;
    float speedMs = 0.0f;
    float targetSpeedMs = 11.0f;
    float wheelSpinRad = 0.0f;
    float pitchRad = 0.0f;
    bool braking = false;
    bool honking = false;
    float honkCooldownS = 0.0f;
};

class ELBAHDJA_API AlgiersTrafficSimulation
{
public:
    AlgiersTrafficSimulation() = default;

    void Initialize(const AlgiersWorldData& world, int vehicleCount = 24, uint64_t seed = 160001ULL);
    void Step(const AlgiersWorldData& world, const Vec3& playerPos, float dt, std::vector<int>& outHonkingAgentIds);

    const std::vector<TrafficAgent>& GetAgents() const noexcept { return agents_; }
    const std::vector<TrafficIntersection>& GetIntersections() const noexcept { return intersections_; }

private:
    std::vector<TrafficAgent> agents_;
    std::vector<TrafficIntersection> intersections_;
};

} // namespace ElBahdja::Core
