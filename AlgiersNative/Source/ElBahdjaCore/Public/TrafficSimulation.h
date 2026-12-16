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

struct TrafficObstacle
{
    float x = 0.0f;
    float z = 0.0f;
    float radiusM = 2.4f;
};

struct TrafficAgent
{
    int id = 0;
    AlgerianCarModel model = AlgerianCarModel::RenaultSymbolTaxi;
    ColorRGBA paintColor;
    AlgerianLicensePlate plate;
    int roadIndex = 0;
    int waypointIndex = 0;
    int direction = 1;       // +1 forward, -1 reverse (smooth two-way Algiers traffic & open-road U-turns!)
    float segmentT = 0.0f;
    float laneOffsetM = 2.6f; // Right-hand driving in Algeria
    Vec3 position;
    float yawRad = 0.0f;
    float speedMs = 0.0f;
    float targetSpeedMs = 11.0f;
    float wheelSpinRad = 0.0f;
    float steerRad = 0.0f;      // v8.0.0: Real front-wheel steering angle derived smoothly from turn yaw delta!
    float pitchRad = 0.0f;
    float blockedTimeS = 0.0f;
    float uturnBlend = 0.0f;    // >0 while executing smooth continuous U-turn arc at open-road terminus
    float lateralPosM = 2.6f;   // Smoothed signed lateral offset along road right vector (prevents 1-frame teleport on U-turn!)
    int8_t turnSignal = 0;      // -1 = left amber blinker, 0 = off, +1 = right amber blinker
    bool braking = false;
    bool honking = false;
    float honkCooldownS = 0.0f;
    float panicTimerS = 0.0f;   // Brief speed-away/alertness reaction when player fires gunshots nearby
};

class ELBAHDJA_API AlgiersTrafficSimulation
{
public:
    AlgiersTrafficSimulation() = default;

    void Initialize(const AlgiersWorldData& world, int vehicleCount = 24, uint64_t seed = 160001ULL);
    void SetAiPaceScale(float scale) noexcept { aiPaceScale_ = Clamp(scale, 0.0f, 1.45f); } // v15.10.0: 0 = full stop (Adhan)
    float GetAiPaceScale() const noexcept { return aiPaceScale_; }
    void SetDynamicObstacles(const std::vector<TrafficObstacle>& obstacles) { dynamicObstacles_ = obstacles; }
    void Step(const AlgiersWorldData& world, const Vec3& playerPos, float dt, std::vector<int>& outHonkingAgentIds);
    void NotifyBump(int agentIndex, float stopDurationScale = 1.0f) noexcept;
    void NotifyGunshotPanic(float originX, float originZ, float radiusM = 36.0f) noexcept;

    const std::vector<TrafficAgent>& GetAgents() const noexcept { return agents_; }
    std::vector<TrafficAgent>& MutableAgents() noexcept { return agents_; }
    const std::vector<TrafficIntersection>& GetIntersections() const noexcept { return intersections_; }

private:
    std::vector<TrafficAgent> agents_;
    std::vector<TrafficIntersection> intersections_;
    std::vector<TrafficObstacle> dynamicObstacles_;
    float aiPaceScale_ = 1.0f;
};

} // namespace ElBahdja::Core
