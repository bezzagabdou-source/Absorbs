#pragma once

#include "CoreMath.h"
#include <cstdint>
#include <string>
#include <vector>

namespace ElBahdja::Core
{

enum class AlgiersDistrict : uint8_t
{
    RiadhElFeth = 0,     // Maqam Echahid plaza & amphitheater (elevation ~118m ASL)
    ElMadania,           // Diar El Mahcoul & cliffside avenues
    BoisDesArcades,      // Pine & palm wooded park east of the memorial
    BelouizdadBelcourt,  // Vibrant terraced commercial/cafe slope north-west
    ElHammaGarden,       // Jardin d'Essai palm promenade descending toward Algiers Bay
    CasbahLowerStairs,   // Authentic stepped whitewashed alleys (zankat / droudj) + Ketchaoua-style mosque
    AlgiersBayHorizon,   // Waterfront boulevard & distant Djamaa el Djazair 265m minaret vista
    DidoucheMourad,      // Grand central Haussmann avenue, Place Audin & Grande Poste
    BabElOued,           // Iconic lively northern popular quarter & seafront promenade
    HydraElBiar,         // Elevated southern hillside diplomatic villas & avenues
    KoubaHusseinDey,     // Eastern terraced neighborhood connecting to Mohammadia
    PortSablettes        // Coastal expressway RN11, Algiers Harbor & Promenade des Sablettes
};

enum class SurfaceType : uint8_t
{
    Asphalt = 0,
    PlazaMarble,
    CasbahLimestone,
    ConcreteSidewalk,
    GardenSoil,
    SpeedBumpRubber,
    BayWater
};

enum class BuildingArchetype : uint8_t
{
    HaussmannApartment = 0,
    CafeElBahdjaCorner,
    HanoutGroceryBlock,
    CasbahTerracedHouse,
    NeighborhoodMosque,
    KetchaouaLandmarkMosque,
    KioskNewsstand
};

struct LandmarkDef
{
    std::string id;
    std::string nameAr;
    std::string nameFr;
    AlgiersDistrict district;
    GeoCoord realWorldGPS;
    Vec3 worldPos;          // Playable compressed map meters (Y = terrain height)
    float radiusM;
    float heightM;
};

struct SpeedBumpDef
{
    Vec3 center;
    Vec2 dirXZ;             // Unit road travel direction
    float widthM = 8.0f;
    float lengthM = 0.85f;
    float heightM = 0.085f; // Classic Algerian "dodane" (8.5 cm)
};

struct StaircaseDef
{
    Vec3 bottomCenter;
    Vec2 forwardXZ;         // Direction ascending stairs
    float widthM = 3.2f;
    int stepCount = 24;
    float stepRiseM = 0.165f;
    float stepRunM = 0.30f;
};

struct RoadWaypoint
{
    Vec3 pos;
    float halfWidthM = 5.0f;
    float speedLimitKmh = 50.0f;
    bool hasTrafficLight = false;
};

struct RoadSpline
{
    std::string id;
    std::string nameAr;
    std::string nameFr;
    bool closedLoop = false;
    std::vector<RoadWaypoint> waypoints;
};

struct BuildingPlacement
{
    std::string id;
    BuildingArchetype archetype;
    AlgiersDistrict district;
    Vec3 position;
    float yawRad = 0.0f;
    Vec3 sizeM{14.0f, 16.0f, 12.0f};
    int floors = 4;
    int acUnitCount = 6;
    int balconyCount = 8;
    bool hasCafeAwning = false;
    bool hasGraffitiWall = false;
    int graffitiVariant = 0; // 0: El Bahdja DZ16, 1: Dzair 16, 2: CRB/MCA stripes
    ColorRGBA facadeTint;
    ColorRGBA shutterColor;
    AABB bounds;
};

struct AlgerianLicensePlate
{
    std::string formatted;   // Official 2023 format without dashes: "04218 125 16"
    uint32_t serial5 = 0;
    uint8_t vehicleClass = 1; // 1 = passenger car, 3 = van, 9 = motorcycle
    uint8_t yearTwoDigit = 25;
    uint8_t wilayaCode = 16;  // 16 = Alger (Algiers)
    ColorRGBA frontBg = ColorRGBA::FromSRGB8(246, 247, 249); // Official white front
    ColorRGBA rearBg  = ColorRGBA::FromSRGB8(250, 206, 24);  // Official vivid yellow rear
};

class ELBAHDJA_API AlgiersWorldData
{
public:
    // Maqam Echahid verified architectural constants (Bachir Yelles / Lavalin, 1982)
    static constexpr float kMaqamTotalHeightM      = 92.0f;
    static constexpr float kMaqamPalmJunctionM     = 47.0f;
    static constexpr float kMaqamTurretBaseM       = 14.0f;
    static constexpr float kMaqamTurretDiameterM   = 10.0f;
    static constexpr float kMaqamTurretHeightM     = 7.6f;
    static constexpr float kMaqamDomeHeightM       = 6.0f;
    static constexpr float kMaqamFloodlightCount   = 40.0f;

    // Djamaa el Djazair verified constants (skyline landmark across Bay of Algiers)
    static constexpr float kDjamaaMinaretHeightM   = 265.0f;
    static constexpr float kDjamaaMinaretWidthM    = 26.8f;
    static constexpr float kDjamaaDomeDiameterM    = 50.0f;
    static constexpr float kDjamaaDomeApexM        = 70.0f;

    // Playable world bounds (1.6 km x 1.6 km high-density core centered on Maqam Echahid)
    static constexpr float kWorldHalfExtentM = 800.0f;

    AlgiersWorldData();

    float SampleTerrainHeight(float x, float z) const noexcept;
    Vec3 SampleTerrainNormal(float x, float z) const noexcept;
    SurfaceType SampleSurfaceType(float x, float z) const noexcept;
    float GetSurfaceFriction(SurfaceType surface) const noexcept;
    AlgiersDistrict QueryDistrict(float x, float z) const noexcept;
    std::string GetDistrictNameAr(AlgiersDistrict d) const;

    // Sample vertical displacement from any Algiers speedbump ("dodane")
    float SampleSpeedBumpOffset(float x, float z) const noexcept;
    // Check if inside a Casbah/Ketchaoua staircase and output exact height + pitch angle
    bool SampleStaircase(float x, float z, float& outHeight, float& outPitchRad) const noexcept;

    // Resolve horizontal collision against all building AABBs & monument plinths
    Vec3 ResolveStaticCollisionsXZ(const Vec3& pos, float radius, bool& outCollided) const noexcept;

    const std::vector<LandmarkDef>& GetLandmarks() const noexcept { return landmarks_; }
    const std::vector<RoadSpline>& GetRoads() const noexcept { return roads_; }
    const std::vector<SpeedBumpDef>& GetSpeedBumps() const noexcept { return speedBumps_; }
    const std::vector<StaircaseDef>& GetStaircases() const noexcept { return staircases_; }
    const std::vector<BuildingPlacement>& GetBuildings() const noexcept { return buildings_; }
    const std::vector<AABB>& GetStaticColliders() const noexcept { return staticColliders_; }

    static AlgerianLicensePlate GenerateWilayaPlate(DeterministicRng& rng, uint8_t vehicleClass = 1, uint8_t wilaya = 16);

private:
    void BuildLandmarks();
    void BuildRoadNetwork();
    void BuildSpeedBumpsAndStairs();
    void BuildNeighborhoods();

    std::vector<LandmarkDef> landmarks_;
    std::vector<RoadSpline> roads_;
    std::vector<SpeedBumpDef> speedBumps_;
    std::vector<StaircaseDef> staircases_;
    std::vector<BuildingPlacement> buildings_;
    std::vector<AABB> staticColliders_;
};

} // namespace ElBahdja::Core
