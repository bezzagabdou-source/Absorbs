#pragma once

#include "CoreMath.h"
#include <cstdint>
#include <string>
#include <vector>

namespace ElBahdja::Core
{

enum class AlgiersDistrict : uint8_t
{
    RiadhElFeth = 0,     // 0: Maqam Echahid plaza & amphitheater (elevation ~118m ASL)
    ElMadania,           // 1: Diar El Mahcoul & cliffside avenues
    BoisDesArcades,      // 2: Pine & palm wooded park east of the memorial
    BelouizdadBelcourt,  // 3: Vibrant terraced commercial/cafe slope north-west
    ElHammaGarden,       // 4: Jardin d'Essai palm promenade descending toward Algiers Bay
    CasbahLowerStairs,   // 5: Authentic stepped whitewashed alleys (zankat / droudj)
    AlgiersBayHorizon,   // 6: Waterfront boulevard & Algiers Bay panorama
    DidoucheMourad,      // 7: Grand central Haussmann avenue, Place Audin & Grande Poste
    BabElOued,           // 8: Iconic lively northern popular quarter & seafront promenade
    HydraElBiar,         // 9: Elevated southern hillside villas & embassies
    KoubaHusseinDey,     // 10: Eastern terraced neighborhood (Kouba upper boulevard)
    PortSablettes,       // 11: Coastal expressway RN11, Algiers Harbor & Promenade des Sablettes
    // --- 12 NEW v7.0.0 Drivable Algiers Districts (incl. ultra-realistic narrow alley quarters!) ---
    OuledGensMauvais,    // 12: أولاد عباد عيانين — iconic sunlit narrow street from Dzair refs!
    ClimatDeFrance,      // 13: كليما دو فرانس — narrow stepped colonnade quarter above Bab El Oued
    CasbahHaute,         // 14: القصبة العليا — tight shaded historic alleys & terraced rooftops
    ElHarrach,           // 15: الحراش — vibrant dense eastern industrial & market quarter
    HusseinDey,          // 16: حسين داي — lively eastern railway & boulevard avenue
    Ruisseau,            // 17: رويسو — hillside commercial hub below Kouba & Riadh El Feth
    Telemly,             // 18: تيليملي — dramatic cliffside panoramic avenue & tight curves
    BirMouradRais,       // 19: بئر مراد رايس — bustling southern interchange & cafes
    Birkhadem,           // 20: بئر خادم — leafy southern suburban market & tight lanes
    Bouzareah,           // 21: بوزريعة — high western mountain crest & pine hairpin roads
    Cheraga,             // 22: الشراقة — western vibrant avenues & night hangout strip
    OuledFayet,          // 23: أولاد فايت — south-western modern district & student cafes
    // --- 8 NEW v20.2.0 Greater Algiers Districts (Bordj El Kiffan & beyond!) ---
    BordjElKiffan,       // 24: برج الكيفان — الكورنيش والليدو (Lido beach · Ottoman 1723 fort · SETRAM Citadis 402)
    SidiMhamed,          // 25: سيدي أمحمد · ساحة الشهداء — dense colonial downtown grid
    Bachdjarah,          // 26: باش جراح · سوق الحي الشعبي — eastern popular souq & market lanes
    ElMouradia,          // 27: المرادية · تلة قصر الشعب — wooded presidential heights
    BenAknoun,           // 28: بن عكنون · المرصد الوطني — west-south research hills
    ElAchour,            // 29: العاشور · الطريق الوطني — southern RN31 commute corridor
    Draria,              // 30: الدرارية · حي السلام — south-western satellite new town
    OuedSmar,            // 31: وادي السمار · المدينة الجديدة — eastern new-city growth front
    Count
};

struct DistrictSpawnInfo
{
    AlgiersDistrict id;
    const char* nameAr;
    const char* nameEn;
    float spawnX;
    float spawnZ;
    float yawDeg;
    bool isNarrowAlley;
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

    // v7.0.0: Mosques completely closed & hidden inside all open-world districts per user request
    static constexpr bool kMosquesVisible = false;
    static constexpr int  kDistrictCount  = static_cast<int>(AlgiersDistrict::Count); // 32 drivable districts (24 legacy + 8 Greater Algiers incl. Bordj El Kiffan)!

    // Playable world bounds (1.16 km x 1.16 km seamless dense city inside 3.2km hills — ZERO blue edge void!)
    static constexpr float kWorldHalfExtentM = 580.0f;

    AlgiersWorldData();

    float SampleTerrainHeight(float x, float z) const noexcept;
    Vec3 SampleTerrainNormal(float x, float z) const noexcept;
    SurfaceType SampleSurfaceType(float x, float z) const noexcept;
    float GetSurfaceFriction(SurfaceType surface) const noexcept;
    AlgiersDistrict QueryDistrict(float x, float z) const noexcept;
    std::string GetDistrictNameAr(AlgiersDistrict d) const;
    std::string GetDistrictNameEn(AlgiersDistrict d) const;
    static const std::vector<DistrictSpawnInfo>& GetDistrictSpawns();

    // Sample vertical displacement from any Algiers speedbump ("dodane")
    float SampleSpeedBumpOffset(float x, float z) const noexcept;
    // Check if inside a Casbah/Ketchaoua staircase and output exact height + pitch angle
    bool SampleStaircase(float x, float z, float& outHeight, float& outPitchRad) const noexcept;

    // Continuous horizontal sweep/slide against building AABBs & monument plinths.
    Vec3 SweepAndSlideStaticCollisionsXZ(const Vec3& start, const Vec3& displacement, float radius,
                                         Vec3& outContactNormal, bool& outCollided) const noexcept;
    // Discrete recovery for spawn overlaps and other penetration edge cases.
    Vec3 ResolveStaticCollisionsXZ(const Vec3& pos, float radius, bool& outCollided,
                                   bool allowSeaAccess = false) const noexcept;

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
