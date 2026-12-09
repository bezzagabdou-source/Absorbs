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

} // namespace ElBahdja::Core
