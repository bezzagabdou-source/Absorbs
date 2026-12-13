#pragma once

#include "CoreMath.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ElBahdja::Core
{

// Verified 2025/2026 Yamaha TMAX 560 Tech MAX specifications
struct TMAXSpec
{
    std::string displayName     = "Yamaha TMAX 560 Tech MAX";
    std::string displayNameAr   = "ياماها تيماكس 560 تيك ماكس";
    float displacementCC        = 562.0f;
    float maxPowerKW            = 35.0f;     // 47.6 ch @ 7000 rpm
    float maxPowerRPM           = 7000.0f;
    float maxTorqueNm           = 55.7f;     // Peak torque @ 5250 rpm
    float maxTorqueRPM          = 5250.0f;
    float idleRPM               = 1250.0f;
    float redlineRPM            = 8200.0f;
    float clutchEngageRPM       = 2400.0f;

    float wetMassKg             = 221.0f;    // Tech MAX wet weight
    float riderMassKg           = 76.0f;
    float lengthM               = 2.195f;
    float widthM                = 0.780f;
    float heightMinM            = 1.415f;
    float heightMaxM            = 1.525f;    // 110 mm electric windscreen
    float seatHeightM           = 0.800f;
    float wheelbaseM            = 1.575f;
    float groundClearanceM      = 0.135f;
    float cgHeightM             = 0.56f;

    float frontTireRadiusM      = 0.274f;    // 120/70R15
    float rearTireRadiusM       = 0.286f;    // 160/60R15
    float frontForkTravelM      = 0.120f;    // KYB 41mm inverted fork
    float rearSwingarmTravelM   = 0.117f;    // Link mono-damper
    float frontSpringK          = 18500.0f;  // N/m
    float rearSpringK           = 26500.0f;
    float frontDamperC          = 1850.0f;   // N*s/m
    float rearDamperC           = 2300.0f;

    float maxFrontBrakeTorqueNm = 780.0f;    // Dual 267 mm radial discs
    float maxRearBrakeTorqueNm  = 410.0f;    // Single 282 mm disc
    float maxLeanAngleDeg       = 46.0f;
    float maxSteerAngleDeg      = 33.0f;
    float dragAreaCdA           = 0.43f;
    float rollingResistance     = 0.014f;
    float topSpeedKmh           = 168.0f;    // Slightly spirited street tune
    float cvtRatioLow           = 2.42f;
    float cvtRatioHigh          = 0.78f;
    float finalDriveRatio       = 4.86f;
    ColorRGBA paintColor        = ColorRGBA::FromSRGB8(74, 82, 92);   // Ceramic Dark Magma / Tech Kamo
    ColorRGBA accentColor       = ColorRGBA::FromSRGB8(212, 175, 55); // Gold KYB forks & accents
};

enum class AlgerianCarModel : uint8_t
{
    RenaultSymbolTaxi = 0,
    RenaultSymbolCivilian,
    VWGolf7GTI,
    RenaultClio4GT,
    Peugeot208Allure,
    DaciaSanderoStepway,
    HyundaiAccentRB
};

// v21.0.0 FORZA-GRADE: automotive paint finish classes (encoded into matKind = 5.0 + finish*0.1 for the clearcoat shader)
enum class PaintFinish : uint8_t
{
    Metallic    = 0, // Classic metallic basecoat + high-gloss clear (algebraic flakes)
    Pearlescent = 1, // Pearl-mica shimmer, rainbow rim flip (Symbol Glacier White)
    CandyTriCoat= 2, // Deep candied tri-coat — saturated flip at grazing angles (Rouge Flamme)
    Matte       = 3, // Satin/matte, zero gloss (show cars)
    Frozen      = 4  // Frozen satin-pearl (ceramic-look satin)
};

struct CarSpec
{
    AlgerianCarModel model;
    std::string id;
    std::string displayName;
    std::string displayNameAr;
    bool isTaxi = false;
    bool isRWD  = false;

    // Exact metric body dimensions
    float lengthM      = 4.261f;
    float widthM       = 1.695f;
    float heightM      = 1.450f;
    float wheelbaseM   = 2.540f;
    float trackWidthM  = 1.490f;
    float cgHeightM    = 0.52f;
    float massKg       = 1120.0f;
    float wheelRadiusM = 0.305f;

    // Powertrain
    float maxPowerKW   = 75.0f;
    float maxTorqueNm  = 148.0f;
    float peakTorqueRPM = 3750.0f;
    float idleRPM      = 820.0f;
    float redlineRPM   = 6500.0f;
    float finalDrive   = 4.07f;
    std::array<float, 6> gearRatios{3.72f, 2.05f, 1.39f, 1.03f, 0.82f, 0.68f};
    int forwardGears   = 5;
    float reverseRatio = -3.55f;

    // Suspension & Aerodynamics (v21.0.0 FORZA-GRADE: downforce pushes the car onto the road at speed)
    float suspensionRestM   = 0.24f;
    float suspensionTravelM = 0.14f;
    float springStiffness   = 29000.0f;
    float damperRate        = 3200.0f;
    float antiRollStiffness = 12000.0f;
    float dragAreaCdA       = 0.68f;
    float downforceCdA      = 0.30f;   // ClA — aerodynamic lift coefficient (front+rear, linear in v²)
    float aeroBalanceFront01 = 0.55f;  // share of aero downforce on the front axle
    float maxSteerDeg       = 35.0f;
    float maxBrakeForceN    = 14500.0f;

    // Pacejka simplified tire curve (B=stiffness, C=shape, D=peak mu, E=curvature)
    float pacejkaB = 9.8f;
    float pacejkaC = 1.65f;
    float pacejkaD = 1.12f;
    float pacejkaE = 0.35f;

    // Saturated realistic Algerian street palette (v21.0.0 FORZA-grade finish classes)
    ColorRGBA primaryPaint;
    ColorRGBA trimColor = ColorRGBA::FromSRGB8(28, 32, 38);
    PaintFinish paintFinish = PaintFinish::Metallic;
};

inline std::vector<CarSpec> GetAlgerianCarCatalog()
{
    std::vector<CarSpec> list;
    list.reserve(7);

    // 1. Renault Symbol DZ Taxi (iconic Algiers yellow Wilaya 16 taxi)
    {
        CarSpec s;
        s.model = AlgerianCarModel::RenaultSymbolTaxi;
        s.id = "Car_RenaultSymbolTaxi";
        s.displayName = "Renault Symbol 1.6 Taxi DZ";
        s.displayNameAr = "رونو سيمبول طاكسي العاصمة";
        s.isTaxi = true;
        s.lengthM = 4.261f; s.widthM = 1.733f; s.heightM = 1.485f; s.wheelbaseM = 2.634f;
        s.trackWidthM = 1.495f; s.massKg = 1095.0f; s.wheelRadiusM = 0.298f;
        s.maxPowerKW = 75.0f; s.maxTorqueNm = 148.0f; s.peakTorqueRPM = 3750.0f;
        s.redlineRPM = 6300.0f; s.forwardGears = 5; s.finalDrive = 4.07f;
        s.primaryPaint = ColorRGBA::FromSRGB8(248, 198, 18); // Vibrant Algiers Taxi yellow
        s.paintFinish = PaintFinish::Metallic; s.downforceCdA = 0.28f;
        list.push_back(s);
    }

    // 2. Renault Symbol Civilian (metallic bright white/pearl or silver)
    {
        CarSpec s = list.front();
        s.model = AlgerianCarModel::RenaultSymbolCivilian;
        s.id = "Car_RenaultSymbolCiv";
        s.displayName = "Renault Symbol 1.6 MPI";
        s.displayNameAr = "رونو سيمبول";
        s.isTaxi = false;
        s.primaryPaint = ColorRGBA::FromSRGB8(238, 242, 247); // Pearl glacier white (pearl-mica flip)
        s.paintFinish = PaintFinish::Pearlescent; s.downforceCdA = 0.34f;
        list.push_back(s);
    }

    // 3. Volkswagen Golf 7 GTI (Algiers youth dream hatchback — vivid Lapiz Blue)
    {
        CarSpec s;
        s.model = AlgerianCarModel::VWGolf7GTI;
        s.id = "Car_Golf7GTI";
        s.displayName = "VW Golf 7 GTI Performance";
        s.displayNameAr = "فولكسفاغن غولف 7 GTI";
        s.lengthM = 4.268f; s.widthM = 1.799f; s.heightM = 1.442f; s.wheelbaseM = 2.631f;
        s.trackWidthM = 1.549f; s.massKg = 1365.0f; s.wheelRadiusM = 0.318f; s.cgHeightM = 0.47f;
        s.maxPowerKW = 180.0f; s.maxTorqueNm = 370.0f; s.peakTorqueRPM = 3200.0f;
        s.redlineRPM = 6900.0f; s.forwardGears = 6; s.finalDrive = 3.94f;
        s.gearRatios = {3.77f, 2.09f, 1.47f, 1.09f, 0.86f, 0.72f};
        s.springStiffness = 38000.0f; s.damperRate = 4100.0f; s.maxBrakeForceN = 19500.0f;
        s.pacejkaD = 1.28f; s.dragAreaCdA = 0.62f;
        s.primaryPaint = ColorRGBA::FromSRGB8(13, 98, 226); // Saturated Lapiz / Electric Blue metallic
        s.trimColor = ColorRGBA::FromSRGB8(220, 26, 36);    // GTI red accent
        s.paintFinish = PaintFinish::Metallic; s.downforceCdA = 0.46f; s.aeroBalanceFront01 = 0.50f;
        list.push_back(s);
    }

    // 4. Renault Clio 4 GT-Line (Flame Red)
    {
        CarSpec s;
        s.model = AlgerianCarModel::RenaultClio4GT;
        s.id = "Car_Clio4GT";
        s.displayName = "Renault Clio 4 GT-Line";
        s.displayNameAr = "رونو كليو 4 GT-Line";
        s.lengthM = 4.091f; s.widthM = 1.732f; s.heightM = 1.448f; s.wheelbaseM = 2.589f;
        s.trackWidthM = 1.506f; s.massKg = 1140.0f; s.wheelRadiusM = 0.305f;
        s.maxPowerKW = 88.0f; s.maxTorqueNm = 205.0f; s.peakTorqueRPM = 2200.0f;
        s.redlineRPM = 6400.0f; s.forwardGears = 6; s.finalDrive = 4.11f;
        s.pacejkaD = 1.18f;
        s.primaryPaint = ColorRGBA::FromSRGB8(226, 22, 34); // Rouge Flamme — deep candy tri-coat
        s.paintFinish = PaintFinish::CandyTriCoat; s.downforceCdA = 0.36f;
        list.push_back(s);
    }

    // 5. Peugeot 208 Allure (Faro Yellow / Vertigo Blue)
    {
        CarSpec s;
        s.model = AlgerianCarModel::Peugeot208Allure;
        s.id = "Car_Peugeot208";
        s.displayName = "Peugeot 208 Allure 1.2";
        s.displayNameAr = "بيجو 208 ألوير";
        s.lengthM = 4.055f; s.widthM = 1.745f; s.heightM = 1.430f; s.wheelbaseM = 2.540f;
        s.trackWidthM = 1.500f; s.massKg = 1090.0f; s.wheelRadiusM = 0.302f;
        s.maxPowerKW = 81.0f; s.maxTorqueNm = 205.0f; s.peakTorqueRPM = 1750.0f;
        s.redlineRPM = 6200.0f; s.forwardGears = 6; s.finalDrive = 3.88f;
        s.pacejkaD = 1.17f;
        s.primaryPaint = ColorRGBA::FromSRGB8(0, 152, 216); // Saturated Sky/Vertigo Teal-Blue pearl
        s.paintFinish = PaintFinish::Pearlescent; s.downforceCdA = 0.34f;
        list.push_back(s);
    }

    // 6. Dacia Sandero Stepway (Atacama Orange — ubiquitous in Algiers!)
    {
        CarSpec s;
        s.model = AlgerianCarModel::DaciaSanderoStepway;
        s.id = "Car_SanderoStepway";
        s.displayName = "Dacia Sandero Stepway";
        s.displayNameAr = "داسيا سانديرو ستيبواي";
        s.lengthM = 4.099f; s.widthM = 1.848f; s.heightM = 1.535f; s.wheelbaseM = 2.604f;
        s.trackWidthM = 1.520f; s.massKg = 1165.0f; s.wheelRadiusM = 0.318f; s.cgHeightM = 0.58f;
        s.suspensionRestM = 0.28f; s.suspensionTravelM = 0.165f;
        s.maxPowerKW = 74.0f; s.maxTorqueNm = 160.0f; s.peakTorqueRPM = 2400.0f;
        s.redlineRPM = 6100.0f; s.forwardGears = 5; s.finalDrive = 4.18f;
        s.primaryPaint = ColorRGBA::FromSRGB8(234, 96, 20); // Vibrant Stepway Atacama Orange metallic
        s.paintFinish = PaintFinish::Metallic; s.downforceCdA = 0.27f;
        list.push_back(s);
    }

    // 7. Hyundai Accent RB (Emerald/Dark Grey Algiers classic)
    {
        CarSpec s;
        s.model = AlgerianCarModel::HyundaiAccentRB;
        s.id = "Car_HyundaiAccent";
        s.displayName = "Hyundai Accent RB 1.6";
        s.displayNameAr = "هيونداي أكسنت RB";
        s.lengthM = 4.370f; s.widthM = 1.700f; s.heightM = 1.457f; s.wheelbaseM = 2.570f;
        s.trackWidthM = 1.506f; s.massKg = 1135.0f; s.wheelRadiusM = 0.300f;
        s.maxPowerKW = 91.0f; s.maxTorqueNm = 156.0f; s.peakTorqueRPM = 4850.0f;
        s.redlineRPM = 6500.0f; s.forwardGears = 6; s.finalDrive = 4.06f;
        s.primaryPaint = ColorRGBA::FromSRGB8(13, 150, 106); // Vivid Mediterranean Emerald metallic
        s.paintFinish = PaintFinish::Metallic; s.downforceCdA = 0.25f;
        list.push_back(s);
    }

    return list;
}

// ============================================================================
// v21.0.0 FORZA-GRADE: Geared sport & hyper motorcycles (R1 / ZX-10R / MT-09)
// Public, verifiable manufacturer-published figures only:
//   YZF-R1 (2020+, EU): 998cc crossplane CP4, 147.1 kW (200 PS) @ 13500 rpm,
//     112.4 Nm @ 11500 rpm, WB 1405 mm, wet ~201 kg, rake 24deg, trail 102 mm.
//     (Yamaha; bikesales.com.au / bikez.com / Bennetts 2020 launch coverage)
//   Ninja ZX-10R (2021+): 998cc inline-4, 149.3 kW (203 PS) @ 13200 rpm,
//     114.9 Nm @ 11400 rpm, WB 1450 mm, wet 207 kg, rake 25deg, trail 104 mm,
//     ram-air 156.8 kW. (Kawasaki US; bikez.com; moto-data.net)
//   MT-09 (2021+): 890cc CP3 crossplane triple, 87.5 kW (119 PS) @ 10000 rpm,
//     93.0 Nm @ 7000 rpm, WB 1430 mm, wet 189 kg, USD 41mm fork,
//     120/70ZR17 front, 180/55ZR17 rear. (Yamaha; totalmotorcycle.com; moto-data.net)
// Gear ratios / primary & final drives are APPROXIMATIONS tuned for the
// simulation (exact ratios vary by model year & market); the topSpeedKmh
// limiter is authoritative for the rev-limited top end.
// Drag area CdA & downforce CdA are engineering estimates, not published figures.
// ============================================================================
enum class SportBikeModel : uint8_t
{
    YamahaYZFR1 = 0,
    KawasakiZX10R,
    YamahaMT09
};

struct SportBikeSpec
{
    SportBikeModel model;
    std::string id;
    std::string displayName;
    std::string displayNameAr;
    bool isNaked = false;

    // Engine (manufacturer-published figures)
    float displacementCC   = 998.0f;
    float maxPowerKW       = 147.1f;
    float maxPowerRPM      = 13500.0f;
    float maxTorqueNm      = 112.4f;
    float maxTorqueRPM     = 11500.0f;
    float idleRPM          = 1100.0f;
    float redlineRPM       = 14500.0f;   // rev-cut region (market dependent)
    float peakTorqueRadius = 0.0f;

    // Chassis (manufacturer-published figures)
    float wheelbaseM       = 1.405f;
    float lengthM          = 2.055f;
    float widthM           = 0.691f;
    float seatHeightM      = 0.855f;
    float cgHeightM        = 0.52f;
    float wetMassKg        = 201.0f;
    float riderMassKg      = 78.0f;

    // Tires (manufacturer-fitted sizes converted to rolling radius, approximate)
    float frontTireRadiusM = 0.300f;     // 120/70ZR17
    float rearTireRadiusM  = 0.320f;     // 190/55ZR17

    // Suspension (manufacturer-published travel)
    float frontForkTravelM    = 0.120f;  // 43mm KYB USD
    float rearSwingarmTravelM = 0.120f;  // KYB monoshock
    float frontSpringK        = 22000.0f;
    float rearSpringK         = 29000.0f;
    float frontDamperC        = 1750.0f;
    float rearDamperC         = 2150.0f;

    // Brakes (manufacturer-published disc sizes, front+rear combined force approximation)
    float maxFrontBrakeTorqueNm = 950.0f;   // Dual 320mm radial 4-pot
    float maxRearBrakeTorqueNm  = 420.0f;   // 220mm twin-pot / ZX-10R 220mm

    float maxLeanAngleDeg    = 55.0f;    // modern hypersport lean capability
    float maxSteerAngleDeg   = 33.0f;
    float dragAreaCdA        = 0.28f;    // ENGINEERING ESTIMATE (full fairing, tucked)
    float downforceCdA       = 0.055f;   // ENGINEERING ESTIMATE (R1 winglets, ZX-10R devices)
    float aeroBalanceFront01 = 0.46f;    // winglet share of aero load on front
    float rollingResistance  = 0.0135f;  // hypersport radial rubber
    float topSpeedKmh        = 299.0f;   // electronically limited

    // Gearbox (APPROXIMATE — varies by year/market; see header comment)
    std::array<float, 6> gearRatios{2.545f, 2.125f, 1.875f, 1.700f, 1.545f, 1.412f};
    float primaryRatio     = 1.652f;
    float finalRatio       = 2.50f;      // 40/16T approx
    float chainEfficiency  = 0.965f;     // O-ring chain drive efficiency

    // Paint & aero
    ColorRGBA paintColor;
    ColorRGBA accentColor = ColorRGBA::FromSRGB8(215, 220, 226);
    PaintFinish paintFinish = PaintFinish::Metallic;
};

inline std::vector<SportBikeSpec> GetSportBikeCatalog()
{
    std::vector<SportBikeSpec> list;
    list.reserve(3);

    // 1. Yamaha YZF-R1 (2020+, EU spec) — Tech Black / Icon Blue livery, crossplane CP4 sings!
    {
        SportBikeSpec s;
        s.model = SportBikeModel::YamahaYZFR1;
        s.id = "Bike_YamahaR1";
        s.displayName = "Yamaha YZF-R1 2020";
        s.displayNameAr = "ياماها واي زد اف آر 1";
        s.displacementCC = 998.0f;
        s.maxPowerKW = 147.1f; s.maxPowerRPM = 13500.0f;
        s.maxTorqueNm = 112.4f; s.maxTorqueRPM = 11500.0f;
        s.idleRPM = 1100.0f; s.redlineRPM = 14500.0f;
        s.wheelbaseM = 1.405f; s.lengthM = 2.055f; s.widthM = 0.691f;
        s.seatHeightM = 0.855f; s.cgHeightM = 0.520f; s.wetMassKg = 201.0f;
        s.frontTireRadiusM = 0.300f; s.rearTireRadiusM = 0.320f;
        s.frontForkTravelM = 0.120f; s.rearSwingarmTravelM = 0.120f;
        s.maxFrontBrakeTorqueNm = 955.0f;  // Dual 320mm radial monobloc
        s.maxRearBrakeTorqueNm  = 400.0f;  // 220mm
        s.maxLeanAngleDeg = 56.0f;
        s.dragAreaCdA = 0.270f; s.downforceCdA = 0.058f; // winglets (estimate)
        s.topSpeedKmh = 299.0f;
        s.gearRatios = {2.545f, 2.125f, 1.875f, 1.700f, 1.545f, 1.412f}; // APPROXIMATE
        s.primaryRatio = 1.652f; s.finalRatio = 2.500f;                   // APPROXIMATE (40/16T)
        s.paintColor = ColorRGBA::FromSRGB8(18, 96, 196);  // Icon Blue metallic
        s.accentColor = ColorRGBA::FromSRGB8(20, 22, 26);
        s.paintFinish = PaintFinish::Metallic;
        list.push_back(s);
    }

    // 2. Kawasaki Ninja ZX-10R (2021+) — KRT lime green / black, Brembo monobloc
    {
        SportBikeSpec s;
        s.model = SportBikeModel::KawasakiZX10R;
        s.id = "Bike_KawasakiZX10R";
        s.displayName = "Kawasaki Ninja ZX-10R 2021";
        s.displayNameAr = "كاواساكي نينجا زد إكس 10 آر";
        s.displacementCC = 998.0f;
        s.maxPowerKW = 149.3f; s.maxPowerRPM = 13200.0f;
        s.maxTorqueNm = 114.9f; s.maxTorqueRPM = 11400.0f;
        s.idleRPM = 1100.0f; s.redlineRPM = 14300.0f;
        s.wheelbaseM = 1.450f; s.lengthM = 2.085f; s.widthM = 0.750f;
        s.seatHeightM = 0.835f; s.cgHeightM = 0.515f; s.wetMassKg = 207.0f;
        s.frontTireRadiusM = 0.300f; s.rearTireRadiusM = 0.320f;
        s.frontForkTravelM = 0.120f; s.rearSwingarmTravelM = 0.115f;  // Balance Free fork
        s.maxFrontBrakeTorqueNm = 990.0f;  // Dual 330mm Brembo M50-ish monobloc (est. force)
        s.maxRearBrakeTorqueNm  = 410.0f;  // 220mm
        s.maxLeanAngleDeg = 55.0f;
        s.dragAreaCdA = 0.285f; s.downforceCdA = 0.066f; // aero downforce devices (estimate)
        s.aeroBalanceFront01 = 0.47f;
        s.topSpeedKmh = 299.0f;
        s.gearRatios = {2.750f, 2.125f, 1.787f, 1.500f, 1.300f, 1.131f}; // APPROXIMATE close-ratio superbike spread
        s.primaryRatio = 1.681f; s.finalRatio = 2.563f;                  // Kawasaki primary 79/47 published; final APPROXIMATE (41/16T)
        s.paintColor = ColorRGBA::FromSRGB8(84, 224, 44);  // Kawasaki Racing Team lime green metallic
        s.accentColor = ColorRGBA::FromSRGB8(16, 18, 22);
        s.paintFinish = PaintFinish::Metallic;
        list.push_back(s);
    }

    // 3. Yamaha MT-09 (2021+) — Storm Fluo / Cyan Storm, muscular CP3 naked
    {
        SportBikeSpec s;
        s.model = SportBikeModel::YamahaMT09;
        s.id = "Bike_YamahaMT09";
        s.displayName = "Yamaha MT-09 2021";
        s.displayNameAr = "ياماها إم تي 09";
        s.isNaked = true;
        s.displacementCC = 890.0f;
        s.maxPowerKW = 87.5f; s.maxPowerRPM = 10000.0f;
        s.maxTorqueNm = 93.0f; s.maxTorqueRPM = 7000.0f;
        s.idleRPM = 1200.0f; s.redlineRPM = 11500.0f;
        s.wheelbaseM = 1.430f; s.lengthM = 2.090f; s.widthM = 0.795f;
        s.seatHeightM = 0.825f; s.cgHeightM = 0.530f; s.wetMassKg = 189.0f;
        s.frontTireRadiusM = 0.300f; s.rearTireRadiusM = 0.315f;      // 180/55ZR17
        s.frontForkTravelM = 0.130f; s.rearSwingarmTravelM = 0.122f;
        s.maxFrontBrakeTorqueNm = 830.0f;  // Dual 298mm 4-pot radial
        s.maxRearBrakeTorqueNm  = 380.0f;  // 245mm
        s.maxLeanAngleDeg = 50.0f;
        s.dragAreaCdA = 0.335f; s.downforceCdA = 0.0f;  // upright naked — no aero devices
        s.topSpeedKmh = 235.0f;
        s.gearRatios = {2.571f, 1.833f, 1.400f, 1.167f, 1.037f, 0.944f}; // published-class figures, close approximation
        s.primaryRatio = 1.619f; s.finalRatio = 2.875f;                  // APPROXIMATE (46/16T)
        s.paintColor = ColorRGBA::FromSRGB8(28, 132, 178);   // Cyan Storm metallic matte-ish
        s.accentColor = ColorRGBA::FromSRGB8(32, 34, 38);
        s.paintFinish = PaintFinish::Pearlescent;
        list.push_back(s);
    }

    return list;
}

} // namespace ElBahdja::Core
