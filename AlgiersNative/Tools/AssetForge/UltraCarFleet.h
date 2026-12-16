#pragma once

#include "MeshBuilder.h"
#include "CoreMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace ElBahdja::AssetForge
{

// ============================================================================
// UltraCarFleet.h — ALGER HOMTI v18.0.0 ("APEX REALISM & BMW M4 EDITION")
//   • 56 BRAND-NEW ultra-detailed legendary cars (Showroom slots 41..96 -> 97 total!)
//   • Headlined by #0 (slot 41): BMW M4 Competition G82 (@m4abod) in Isle of Man
//     Emerald Green Metallic, iconic Yellow CSL Laser twin-L DRL headlights,
//     massive vertical twin kidney grille, carbon roof/splitter/canards/diffuser,
//     golden hood graphic stripes, sculpted M-wing mirrors (rétroviseurs / طروفيزور),
//     concave silver Y-spoke M forged wheels, drilled brake discs & red calipers!
//   • Every car is 100% SOLID OPAQUE (alpha = 1.0, ZERO transparent ghost colors!)
//   • Includes curved multi-station sculpted body lofts, open wheel arches with
//     dark inner liners, slim A/B/C pillars, smoked solid reflective glass,
//     brand-accurate 3D front grilles (BMW G82 vertical kidney, AMG Panamericana,
//     Audi Singleframe, Porsche/Supercar intakes, Golf GTI/R bar, Muscle scoop),
//     recessed multi-element headlights + glowing shaped DRL signatures,
//     aerodynamic 2-tone wing mirrors with stalk + mirror glass + LED blinker,
//     flush door handles, side fender gills, wipers, shark-fin antenna,
//     3D OLED taillights + optional full-width lightbar, spoiler/GT wing,
//     multi-fin diffuser, hollow metallic exhaust tips, Algerian Wilaya 16 plates,
//     and 4 deep concave multi-spoke forged wheels with rotors & painted calipers!
// ============================================================================

enum class UltraCarStyle : uint8_t
{
    BmwG82 = 0,     // Twin tall vertical kidney grille (M4 G82, M3 G80, M4 CSL, M2)
    BmwClassic,     // Wide twin kidney grille (M5 CS, M8, E46 GTR, E92, X6M)
    MercedesAmg,    // Panamericana vertical chrome/black slats (C63, GT63, A45, S680, CLS)
    AudiRs,         // Hexagonal Singleframe honeycomb + rear lightbar (RS3, RS6, RS7, R8, RSQ8)
    VagHotHatch,    // Golf 8 R / GTI / Leon Cupra / Formentor / Scirocco / Polo GTI
    SupercarMid,    // Low wedge mid-engine (Huracan, Aventador, Ferrari, McLaren, Chiron, Jesko)
    PorscheGt,      // Fastback rounded quad-LED + full rear lightbar (911 GT3 RS, Turbo S, Taycan)
    MuscleCar,      // Long hood + supercharger scoop (Hellcat, Mustang GT500, Camaro ZL1)
    JdmLegend,      // Front intercooler + big aero wing (GT-R R35, R34, Supra MK4/MK5, RX-7, Evo)
    LuxurySuv,      // Tall 4x4 imposing stance (G63 Brabus, Urus, Range Rover, Land Cruiser, Raptor)
    ModernStreet    // Iconic Algerian/Euro sport (208 GT fang-LED, Megane RS, Giulia QV, Aston, Tesla)
};

enum class DrlStyle : uint8_t
{
    YellowBmwCsl = 0,  // Iconic twin-L CSL Yellow Laser DRL (BMW M4 @m4abod / M5 CS / M3 CS!)
    WhiteTwinL,        // Crisp white BMW/sport twin-L DRL
    WhiteSharpBlade,   // Sharp AMG / Audi / Lambo white LED eyebrow blade
    PeugeotFang,       // Vertical saber-tooth lion fang LED DRL (208/308/508 GT!)
    QuadDotPorsche,    // 4-point matrix Porsche / Supercar LED signature
    AmberClassic,      // Warm amber vintage/muscle quad round/bar halo
    CyanElectric       // Ice-cyan futuristic hybrid/EV blade (Taycan / SF90 / Chiron / Plaid)
};

enum class WingStyle : uint8_t
{
    None = 0,
    CarbonLip,         // Sleek carbon trunk ducktail lip (M4, C63, M5 CS, RS7)
    GtSwanNeck,        // Tall motorsport carbon GT wing with endplates (GT3 RS, STO, GT-R, Supra)
    HatchRoof,         // Upper tailgate hot-hatch spoiler (Golf 8 R, RS3, A45, Megane RS, 208 GT)
    SuvRoof            // Rear roof visor spoiler (Urus, Range Rover, Cayenne, RSQ8)
};

enum class ExhaustStyle : uint8_t
{
    QuadSport = 0,     // 2 left + 2 right round/oval titanium tips (M4, M3, C63, Golf R, GT-R)
    DualOval,          // Big left + right RS oval pipes (Audi RS6, RS3, RS7, Mustang)
    CenterTwin,        // Center high-mount dual/triple supercar tips (GT3 RS, Huracan, Chiron, Civic R)
    SideQuadG63        // Side-exit twin tips / heavy quad rear (G63, Raptor, SUV)
};

enum class RimStyle : uint8_t
{
    M_YSpoke = 0,      // Concave 10-arm Y-spoke M Forged silver/gunmetal (BMW M4!)
    Deep5Spoke,        // Aggressive deep-dish twin-5-spoke (JDM, Ferrari, Muscle)
    TurbineMulti,      // Luxury multi-spoke forged (AMG, Audi RS, Bugatti, Maybach)
    Offroad6Spoke      // Chunky 6-spoke beadlock SUV/4x4 (G63, Raptor, Wrangler, LC300)
};

struct UltraCarDef
{
    int           id;             // 0..55 (Showroom slot = 41 + id)
    const char*   slug;
    const char*   nameEn;
    UltraCarStyle style;
    DrlStyle      drl;
    WingStyle     wing;
    ExhaustStyle  exhaust;
    RimStyle      rim;
    // Dimensions (meters)
    float         lengthM;
    float         widthM;
    float         heightM;
    float         wheelbaseM;
    float         wheelRadiusM;
    float         groundClearM;
    float         cabinLenRatio;  // 0.36 (supercar) .. 0.68 (SUV/avant)
    float         cabinShiftZ;    // +Z shifts cabin rearward (long hood!)
    // Colors (sRGB 0..255)
    uint8_t       paintR, paintG, paintB;
    uint8_t       rimR, rimG, rimB;
    uint8_t       calipR, calipG, calipB;
    uint8_t       stripeR, stripeG, stripeB; // Accent stripe / hood decal when hasHoodGraphic or hasAccentTrim
    bool          carbonRoof;
    bool          carbonAero;     // Front lip splitter + side canards + side skirts + rear diffuser
    bool          mWingMirrors;   // Horned M aerodynamic rétroviseurs (طروفيزور!)
    bool          rearLightbar;   // Connected full-width LED rear taillight strip
    bool          hasHoodGraphic; // Gold/accent graphic stripe on hood (BMW M4 @m4abod!)
    bool          isFastback;     // Sloped coupe/hatch tail (vs notchback trunk)
    bool          isBoxySuv;      // Upright square roof (G63, Wrangler, Range Rover, LC300)
    bool          isPickup;       // Open rear bed (F-150 Raptor, Hilux GR)
    bool          hasRoofRackOrSpare; // Spare tire on rear door (G63 / Wrangler)
    bool          isPoliceOrSpecial;  // Optional roof lightbar
    float         metallic;       // 0.15..0.72
    float         roughness;      // 0.11..0.38 (higher for matte finishes!)
    // Performance
    float         powerKw;
    float         massKg;
    float         topSpeedKmh;
    bool          awd;
};

inline constexpr int kUltraCarCount = 56;

inline constexpr UltraCarDef kUltraCarCatalog[kUltraCarCount] = {
    // ================= 0..9 : BMW & M-POWER (Led by user's @m4abod BMW M4 G82!) =================
    { 0, "bmw_m4_g82_abod", "BMW M4 Competition G82 (m4abod)", UltraCarStyle::BmwG82, DrlStyle::YellowBmwCsl,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.79f, 1.94f, 1.37f, 2.86f, 0.35f, 0.105f, 0.45f, 0.20f,
      10, 108, 72,   216, 222, 230,  228, 24, 30,   196, 166, 94,
      true, true, true, false, true, true, false, false, false, false, 0.62f, 0.12f, 390.0f, 1690.0f, 302.0f, true },

    { 1, "bmw_m4_csl_grey", "BMW M4 CSL Frozen Brooklyn Grey", UltraCarStyle::BmwG82, DrlStyle::YellowBmwCsl,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.79f, 1.94f, 1.36f, 2.86f, 0.35f, 0.10f, 0.44f, 0.21f,
      142, 150, 158, 36, 38, 42,     232, 22, 28,   216, 28, 34,
      true, true, true, false, true, true, false, false, false, false, 0.36f, 0.28f, 405.0f, 1625.0f, 307.0f, false },

    { 2, "bmw_m3_g80_blue", "BMW M3 Competition G80 Portimao", UltraCarStyle::BmwG82, DrlStyle::YellowBmwCsl,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.79f, 1.91f, 1.42f, 2.86f, 0.35f, 0.115f, 0.50f, 0.14f,
      18, 72, 178,   210, 216, 224,  238, 178, 24,  18, 72, 178,
      true, true, true, false, false, false, false, false, false, false, 0.58f, 0.13f, 375.0f, 1730.0f, 290.0f, true },

    { 3, "bmw_m3_g81_touring", "BMW M3 CS Touring Sao Paulo", UltraCarStyle::BmwG82, DrlStyle::YellowBmwCsl,
      WingStyle::HatchRoof, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.80f, 1.92f, 1.44f, 2.86f, 0.35f, 0.115f, 0.62f, 0.26f,
      208, 214, 42,  28, 30, 34,     224, 24, 30,   24, 26, 28,
      true, true, true, false, false, true, false, false, false, false, 0.42f, 0.14f, 405.0f, 1810.0f, 300.0f, true },

    { 4, "bmw_m5_cs_f90", "BMW M5 CS F90 Frozen Green", UltraCarStyle::BmwClassic, DrlStyle::YellowBmwCsl,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.98f, 1.94f, 1.45f, 2.98f, 0.36f, 0.115f, 0.50f, 0.12f,
      28, 62, 46,    188, 156, 92,   228, 24, 30,   188, 156, 92,
      true, true, true, false, false, false, false, false, false, false, 0.44f, 0.26f, 467.0f, 1825.0f, 305.0f, true },

    { 5, "bmw_m8_comp", "BMW M8 Competition Coupe Black", UltraCarStyle::BmwClassic, DrlStyle::WhiteTwinL,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.87f, 1.95f, 1.35f, 2.83f, 0.36f, 0.11f, 0.43f, 0.23f,
      18, 20, 24,    198, 202, 210,  28, 96, 224,   28, 96, 224,
      true, true, true, false, false, true, false, false, false, false, 0.56f, 0.12f, 460.0f, 1885.0f, 305.0f, true },

    { 6, "bmw_m2_g87", "BMW M2 G87 Zandvoort Blue", UltraCarStyle::BmwG82, DrlStyle::WhiteTwinL,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.58f, 1.90f, 1.39f, 2.75f, 0.34f, 0.11f, 0.46f, 0.18f,
      110, 178, 222, 32, 34, 38,     226, 28, 32,   24, 28, 34,
      true, true, true, false, false, false, false, false, false, false, 0.38f, 0.14f, 353.0f, 1710.0f, 285.0f, false },

    { 7, "bmw_m3_e46_gtr", "BMW M3 E46 GTR Legend", UltraCarStyle::BmwClassic, DrlStyle::AmberClassic,
      WingStyle::GtSwanNeck, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.52f, 1.86f, 1.35f, 2.73f, 0.33f, 0.105f, 0.47f, 0.14f,
      204, 210, 218, 216, 220, 226,  218, 32, 32,   18, 84, 198,
      false, true, true, false, true, false, false, false, false, false, 0.52f, 0.15f, 331.0f, 1350.0f, 295.0f, false },

    { 8, "bmw_m3_e92_red", "BMW M3 E92 V8 Melbourne Red", UltraCarStyle::BmwClassic, DrlStyle::WhiteTwinL,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.62f, 1.84f, 1.39f, 2.76f, 0.34f, 0.115f, 0.47f, 0.14f,
      188, 20, 28,   212, 216, 222,  24, 26, 30,    24, 26, 30,
      true, true, true, false, false, false, false, false, false, false, 0.50f, 0.14f, 309.0f, 1655.0f, 280.0f, false },

    { 9, "bmw_x6m_comp", "BMW X6 M Competition Mansory", UltraCarStyle::BmwClassic, DrlStyle::WhiteTwinL,
      WingStyle::SuvRoof, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.94f, 2.04f, 1.68f, 2.97f, 0.40f, 0.19f, 0.56f, 0.16f,
      24, 28, 34,    204, 174, 108,  228, 28, 30,   204, 174, 108,
      true, true, true, false, false, true, false, false, false, false, 0.48f, 0.15f, 460.0f, 2295.0f, 290.0f, true },

    // ================= 10..17 : MERCEDES-AMG & MAYBACH =================
    { 10, "amg_g63_brabus", "Mercedes-AMG G63 Brabus 800", UltraCarStyle::LuxurySuv, DrlStyle::WhiteSharpBlade,
      WingStyle::SuvRoof, ExhaustStyle::SideQuadG63, RimStyle::Offroad6Spoke,
      4.87f, 2.02f, 1.94f, 2.89f, 0.42f, 0.24f, 0.67f, 0.24f,
      20, 22, 26,    38, 40, 44,     232, 24, 30,   220, 28, 32,
      true, true, false, false, false, false, true, false, true, false, 0.34f, 0.28f, 588.0f, 2520.0f, 240.0f, true },

    { 11, "amg_c63s_coupe", "Mercedes-AMG C63 S Coupe", UltraCarStyle::MercedesAmg, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      4.75f, 1.90f, 1.39f, 2.84f, 0.35f, 0.11f, 0.46f, 0.19f,
      196, 202, 210, 32, 34, 38,     238, 178, 20,  228, 28, 32,
      true, true, false, false, false, true, false, false, false, false, 0.58f, 0.14f, 375.0f, 1725.0f, 290.0f, false },

    { 12, "amg_gt63s_4dr", "Mercedes-AMG GT 63 S E-Perf", UltraCarStyle::MercedesAmg, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      5.05f, 1.96f, 1.42f, 2.95f, 0.36f, 0.11f, 0.50f, 0.20f,
      20, 96, 114,   216, 222, 228,  238, 196, 28,  238, 196, 28,
      true, true, false, true, false, true, false, false, false, false, 0.56f, 0.13f, 620.0f, 2180.0f, 316.0f, true },

    { 13, "amg_a45s_w177", "Mercedes-AMG A45 S 4MATIC+", UltraCarStyle::MercedesAmg, DrlStyle::WhiteSharpBlade,
      WingStyle::HatchRoof, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      4.45f, 1.86f, 1.41f, 2.73f, 0.34f, 0.115f, 0.58f, 0.20f,
      228, 186, 28,  28, 30, 34,     232, 24, 30,   24, 26, 28,
      true, true, false, false, false, true, false, false, false, false, 0.36f, 0.13f, 310.0f, 1550.0f, 270.0f, true },

    { 14, "amg_cls63_white", "Mercedes-AMG CLS 63 S Pearl", UltraCarStyle::MercedesAmg, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      4.99f, 1.91f, 1.40f, 2.88f, 0.35f, 0.115f, 0.49f, 0.16f,
      230, 232, 234, 42, 46, 52,     224, 24, 28,   28, 30, 34,
      true, true, false, false, false, true, false, false, false, false, 0.32f, 0.12f, 430.0f, 1870.0f, 300.0f, true },

    { 15, "amg_e63s_w213", "Mercedes-AMG E63 S Final Ed.", UltraCarStyle::MercedesAmg, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      4.99f, 1.92f, 1.44f, 2.94f, 0.36f, 0.12f, 0.51f, 0.12f,
      62, 68, 76,    210, 214, 220,  232, 168, 22,  210, 214, 220,
      true, true, false, false, false, false, false, false, false, false, 0.46f, 0.24f, 450.0f, 1935.0f, 300.0f, true },

    { 16, "amg_gt_black", "Mercedes-AMG GT Black Series", UltraCarStyle::MercedesAmg, DrlStyle::YellowBmwCsl,
      WingStyle::GtSwanNeck, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      4.62f, 1.99f, 1.28f, 2.63f, 0.35f, 0.095f, 0.38f, 0.36f,
      224, 92, 18,   26, 28, 32,     224, 92, 18,   24, 26, 28,
      true, true, false, false, true, true, false, false, false, false, 0.48f, 0.13f, 537.0f, 1540.0f, 325.0f, false },

    { 17, "maybach_s680", "Mercedes-Maybach S680 V12", UltraCarStyle::MercedesAmg, DrlStyle::WhiteSharpBlade,
      WingStyle::None, ExhaustStyle::DualOval, RimStyle::TurbineMulti,
      5.40f, 1.96f, 1.50f, 3.25f, 0.37f, 0.13f, 0.54f, 0.10f,
      98, 20, 34,    224, 228, 232,  160, 164, 170, 214, 198, 166,
      true, false, false, false, false, false, false, false, false, false, 0.58f, 0.11f, 450.0f, 2350.0f, 250.0f, true },

    // ================= 18..23 : AUDI SPORT RS =================
    { 18, "audi_rs6_avant", "Audi RS6 Avant Performance C8", UltraCarStyle::AudiRs, DrlStyle::WhiteSharpBlade,
      WingStyle::HatchRoof, ExhaustStyle::DualOval, RimStyle::TurbineMulti,
      4.99f, 1.98f, 1.44f, 2.93f, 0.37f, 0.11f, 0.64f, 0.26f,
      118, 124, 130, 212, 216, 222,  232, 24, 28,   24, 26, 28,
      true, true, false, true, false, true, false, false, false, false, 0.34f, 0.15f, 463.0f, 2075.0f, 305.0f, true },

    { 19, "audi_rs3_8y", "Audi RS3 Sportback Kyalami Green", UltraCarStyle::AudiRs, DrlStyle::WhiteSharpBlade,
      WingStyle::HatchRoof, ExhaustStyle::DualOval, RimStyle::M_YSpoke,
      4.39f, 1.88f, 1.41f, 2.63f, 0.34f, 0.115f, 0.59f, 0.21f,
      62, 186, 52,   28, 30, 34,     232, 28, 32,   24, 26, 28,
      true, true, false, true, false, true, false, false, false, false, 0.28f, 0.13f, 294.0f, 1570.0f, 290.0f, true },

    { 20, "audi_rs7_c8", "Audi RS7 Sportback Merlin Purple", UltraCarStyle::AudiRs, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::DualOval, RimStyle::TurbineMulti,
      5.01f, 1.97f, 1.41f, 2.93f, 0.37f, 0.11f, 0.51f, 0.19f,
      82, 26, 118,   216, 220, 226,  232, 24, 28,   28, 30, 34,
      true, true, false, true, false, true, false, false, false, false, 0.62f, 0.12f, 463.0f, 2065.0f, 305.0f, true },

    { 21, "audi_r8_v10", "Audi R8 V10 Performance", UltraCarStyle::SupercarMid, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::DualOval, RimStyle::M_YSpoke,
      4.43f, 1.97f, 1.24f, 2.65f, 0.35f, 0.095f, 0.42f, -0.05f,
      26, 108, 212,  34, 36, 40,     236, 182, 22,  24, 26, 30,
      true, true, false, false, false, true, false, false, false, false, 0.54f, 0.12f, 456.0f, 1595.0f, 331.0f, true },

    { 22, "audi_rsq8", "Audi RS Q8 Mansory Satin Black", UltraCarStyle::AudiRs, DrlStyle::WhiteSharpBlade,
      WingStyle::SuvRoof, ExhaustStyle::DualOval, RimStyle::TurbineMulti,
      5.01f, 2.04f, 1.66f, 2.99f, 0.40f, 0.19f, 0.59f, 0.17f,
      24, 26, 30,    200, 36, 42,    232, 28, 32,   212, 28, 32,
      true, true, false, true, false, true, false, false, false, false, 0.38f, 0.25f, 471.0f, 2315.0f, 305.0f, true },

    { 23, "audi_s3_sedan", "Audi S3 Sedan Tango Red", UltraCarStyle::AudiRs, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.50f, 1.85f, 1.41f, 2.63f, 0.34f, 0.12f, 0.50f, 0.11f,
      198, 24, 32,   212, 216, 224,  228, 24, 28,   212, 216, 224,
      true, true, false, false, false, false, false, false, false, false, 0.50f, 0.13f, 245.0f, 1500.0f, 250.0f, true },

    // ================= 24..29 : VW / CUPRA / VAG HOT HATCHES (ALGIERS FAVORITES!) =================
    { 24, "vw_golf8_r", "VW Golf 8 R Lapiz Blue 4MOTION", UltraCarStyle::VagHotHatch, DrlStyle::CyanElectric,
      WingStyle::HatchRoof, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.29f, 1.83f, 1.44f, 2.63f, 0.34f, 0.115f, 0.61f, 0.22f,
      18, 82, 198,   216, 222, 230,  28, 108, 238,  28, 138, 246,
      true, true, false, false, false, true, false, false, false, false, 0.56f, 0.12f, 245.0f, 1475.0f, 270.0f, true },

    { 25, "vw_golf8_gti_cs", "VW Golf 8 GTI Clubsport White", UltraCarStyle::VagHotHatch, DrlStyle::WhiteSharpBlade,
      WingStyle::HatchRoof, ExhaustStyle::DualOval, RimStyle::Deep5Spoke,
      4.29f, 1.82f, 1.44f, 2.63f, 0.34f, 0.115f, 0.61f, 0.22f,
      232, 234, 236, 30, 32, 36,     232, 22, 28,   232, 22, 28,
      true, true, false, false, false, true, false, false, false, false, 0.24f, 0.13f, 221.0f, 1460.0f, 267.0f, false },

    { 26, "vw_golf75_r", "VW Golf 7.5 R Akrapovic Black", UltraCarStyle::VagHotHatch, DrlStyle::WhiteTwinL,
      WingStyle::HatchRoof, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.26f, 1.82f, 1.43f, 2.63f, 0.34f, 0.11f, 0.61f, 0.21f,
      22, 24, 28,    210, 216, 224,  28, 104, 232,  210, 216, 224,
      false, true, false, false, false, true, false, false, false, false, 0.52f, 0.12f, 228.0f, 1480.0f, 268.0f, true },

    { 27, "cupra_leon_r", "SEAT / Cupra Leon VZ300 DZ", UltraCarStyle::VagHotHatch, DrlStyle::WhiteSharpBlade,
      WingStyle::HatchRoof, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.40f, 1.84f, 1.43f, 2.68f, 0.34f, 0.115f, 0.60f, 0.21f,
      44, 58, 72,    188, 128, 84,   188, 128, 84,  196, 134, 88,
      true, true, false, true, false, true, false, false, false, false, 0.48f, 0.18f, 221.0f, 1490.0f, 250.0f, false },

    { 28, "cupra_formentor", "Cupra Formentor VZ5 Petrol Blue", UltraCarStyle::VagHotHatch, DrlStyle::WhiteSharpBlade,
      WingStyle::SuvRoof, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.45f, 1.88f, 1.51f, 2.68f, 0.36f, 0.15f, 0.58f, 0.20f,
      26, 62, 84,    194, 132, 86,   194, 132, 86,  194, 132, 86,
      true, true, false, true, false, true, false, false, false, false, 0.48f, 0.22f, 287.0f, 1680.0f, 250.0f, true },

    { 29, "vw_tiguan_r", "VW Tiguan R-Line 2025 Dolphin", UltraCarStyle::VagHotHatch, DrlStyle::WhiteSharpBlade,
      WingStyle::SuvRoof, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      4.54f, 1.89f, 1.64f, 2.68f, 0.38f, 0.185f, 0.63f, 0.19f,
      104, 112, 120, 212, 218, 224,  28, 98, 224,   28, 98, 224,
      true, false, false, true, false, true, false, false, false, false, 0.48f, 0.14f, 235.0f, 1745.0f, 250.0f, true },

    // ================= 30..39 : SUPERCAR, HYPERCAR & PORSCHE =================
    { 30, "lambo_huracan_sto", "Lamborghini Huracan STO", UltraCarStyle::SupercarMid, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::CenterTwin, RimStyle::M_YSpoke,
      4.55f, 2.02f, 1.18f, 2.62f, 0.35f, 0.085f, 0.39f, -0.10f,
      234, 96, 16,   30, 32, 36,     238, 198, 24,  24, 146, 212,
      true, true, false, true, true, true, false, false, false, false, 0.44f, 0.13f, 470.0f, 1339.0f, 310.0f, false },

    { 31, "lambo_aventador_svj", "Lamborghini Aventador SVJ", UltraCarStyle::SupercarMid, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::CenterTwin, RimStyle::M_YSpoke,
      4.94f, 2.10f, 1.14f, 2.70f, 0.36f, 0.085f, 0.38f, -0.14f,
      62, 196, 46,   28, 30, 34,     62, 196, 46,   24, 26, 28,
      true, true, false, false, true, true, false, false, false, false, 0.48f, 0.12f, 566.0f, 1525.0f, 352.0f, true },

    { 32, "lambo_urus_perf", "Lamborghini Urus Performante", UltraCarStyle::LuxurySuv, DrlStyle::WhiteSharpBlade,
      WingStyle::SuvRoof, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      5.12f, 2.06f, 1.62f, 3.00f, 0.41f, 0.18f, 0.56f, 0.18f,
      238, 188, 18,  28, 30, 34,     232, 24, 28,   24, 26, 28,
      true, true, false, true, true, true, false, false, false, false, 0.36f, 0.13f, 490.0f, 2150.0f, 306.0f, true },

    { 33, "ferrari_488_pista", "Ferrari 488 Pista Rosso Corsa", UltraCarStyle::SupercarMid, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::DualOval, RimStyle::Deep5Spoke,
      4.61f, 1.99f, 1.20f, 2.65f, 0.35f, 0.09f, 0.40f, -0.06f,
      212, 18, 24,   208, 212, 218,  242, 196, 22,  240, 242, 246,
      true, true, false, false, true, true, false, false, false, false, 0.42f, 0.11f, 530.0f, 1385.0f, 340.0f, false },

    { 34, "ferrari_sf90", "Ferrari SF90 Stradale Giallo", UltraCarStyle::SupercarMid, DrlStyle::CyanElectric,
      WingStyle::CarbonLip, ExhaustStyle::CenterTwin, RimStyle::Deep5Spoke,
      4.71f, 2.00f, 1.19f, 2.65f, 0.35f, 0.09f, 0.39f, -0.08f,
      238, 196, 22,  32, 34, 38,     224, 22, 28,   26, 28, 32,
      true, true, false, false, false, true, false, false, false, false, 0.38f, 0.11f, 735.0f, 1570.0f, 340.0f, true },

    { 35, "mclaren_720s", "McLaren 720S Papaya Spark", UltraCarStyle::SupercarMid, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::CenterTwin, RimStyle::M_YSpoke,
      4.55f, 2.01f, 1.19f, 2.67f, 0.35f, 0.09f, 0.40f, -0.08f,
      236, 114, 24,  42, 46, 52,     236, 114, 24,  24, 26, 30,
      true, true, false, false, false, true, false, false, false, false, 0.56f, 0.11f, 530.0f, 1419.0f, 341.0f, false },

    { 36, "bugatti_chiron", "Bugatti Chiron Pur Sport", UltraCarStyle::SupercarMid, DrlStyle::CyanElectric,
      WingStyle::GtSwanNeck, ExhaustStyle::CenterTwin, RimStyle::TurbineMulti,
      4.54f, 2.06f, 1.21f, 2.71f, 0.36f, 0.09f, 0.41f, -0.06f,
      18, 92, 218,   218, 222, 228,  22, 116, 242,  20, 22, 28,
      true, true, false, true, true, true, false, false, false, false, 0.62f, 0.11f, 1103.0f, 1945.0f, 350.0f, true },

    { 37, "koenigsegg_jesko", "Koenigsegg Jesko Absolut", UltraCarStyle::SupercarMid, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::CenterTwin, RimStyle::Deep5Spoke,
      4.72f, 2.04f, 1.18f, 2.70f, 0.36f, 0.085f, 0.39f, -0.10f,
      232, 236, 240, 28, 30, 34,     238, 128, 24,  238, 128, 24,
      true, true, false, true, true, true, false, false, false, false, 0.38f, 0.11f, 1195.0f, 1390.0f, 360.0f, false },

    { 38, "porsche_911_gt3rs", "Porsche 911 GT3 RS (992)", UltraCarStyle::PorscheGt, DrlStyle::QuadDotPorsche,
      WingStyle::GtSwanNeck, ExhaustStyle::CenterTwin, RimStyle::M_YSpoke,
      4.57f, 1.94f, 1.30f, 2.46f, 0.35f, 0.095f, 0.46f, 0.08f,
      228, 230, 232, 212, 26, 34,    242, 194, 24,  212, 26, 34,
      true, true, false, true, true, true, false, false, false, false, 0.28f, 0.12f, 386.0f, 1450.0f, 296.0f, false },

    { 39, "porsche_911_turbos", "Porsche 911 Turbo S Python", UltraCarStyle::PorscheGt, DrlStyle::QuadDotPorsche,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      4.54f, 1.92f, 1.30f, 2.45f, 0.35f, 0.10f, 0.46f, 0.08f,
      26, 134, 86,   216, 220, 226,  242, 198, 22,  24, 26, 28,
      true, true, false, true, false, true, false, false, false, false, 0.44f, 0.12f, 478.0f, 1640.0f, 330.0f, true },

    // ================= 40..44 : MUSCLE & AMERICAN LEGENDS =================
    { 40, "dodge_challenger_hc", "Dodge Challenger SRT Hellcat", UltraCarStyle::MuscleCar, DrlStyle::AmberClassic,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::Deep5Spoke,
      5.02f, 1.98f, 1.44f, 2.95f, 0.36f, 0.12f, 0.44f, 0.24f,
      112, 18, 138,  34, 36, 40,     232, 24, 28,   22, 24, 26,
      true, true, false, true, true, false, false, false, false, false, 0.56f, 0.13f, 594.0f, 2015.0f, 326.0f, false },

    { 41, "dodge_charger_hc", "Dodge Charger SRT Redeye", UltraCarStyle::MuscleCar, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::DualOval, RimStyle::Deep5Spoke,
      5.10f, 1.99f, 1.47f, 3.05f, 0.36f, 0.125f, 0.50f, 0.14f,
      188, 22, 28,   28, 30, 34,     232, 24, 28,   22, 24, 26,
      true, true, false, true, false, false, false, false, false, false, 0.46f, 0.13f, 594.0f, 2080.0f, 327.0f, false },

    { 42, "ford_mustang_gt500", "Ford Mustang Shelby GT500", UltraCarStyle::MuscleCar, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::QuadSport, RimStyle::Deep5Spoke,
      4.81f, 1.95f, 1.38f, 2.72f, 0.35f, 0.11f, 0.42f, 0.26f,
      20, 114, 208,  32, 34, 38,     232, 24, 28,   236, 238, 242,
      true, true, false, false, true, true, false, false, false, false, 0.48f, 0.12f, 567.0f, 1892.0f, 290.0f, false },

    { 43, "chevy_camaro_zl1", "Chevrolet Camaro ZL1 1LE", UltraCarStyle::MuscleCar, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::QuadSport, RimStyle::Deep5Spoke,
      4.78f, 1.93f, 1.34f, 2.81f, 0.35f, 0.105f, 0.42f, 0.24f,
      234, 186, 20,  26, 28, 32,     232, 24, 28,   22, 24, 26,
      true, true, false, false, true, true, false, false, false, false, 0.34f, 0.13f, 485.0f, 1760.0f, 306.0f, false },

    { 44, "corvette_c8_z06", "Chevrolet Corvette C8 Z06", UltraCarStyle::SupercarMid, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::CenterTwin, RimStyle::M_YSpoke,
      4.69f, 2.02f, 1.23f, 2.72f, 0.35f, 0.095f, 0.40f, -0.05f,
      22, 168, 212,  32, 34, 38,     238, 198, 24,  24, 26, 28,
      true, true, false, false, false, true, false, false, false, false, 0.42f, 0.12f, 500.0f, 1561.0f, 314.0f, false },

    // ================= 45..50 : JDM LEGENDS =================
    { 45, "nissan_gtr_r35", "Nissan GT-R R35 Nismo", UltraCarStyle::JdmLegend, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::QuadSport, RimStyle::Deep5Spoke,
      4.71f, 1.92f, 1.36f, 2.78f, 0.35f, 0.105f, 0.45f, 0.18f,
      18, 76, 192,   28, 30, 34,     232, 178, 28,  224, 24, 30,
      true, true, false, false, false, true, false, false, false, false, 0.58f, 0.12f, 441.0f, 1725.0f, 315.0f, true },

    { 46, "nissan_skyline_r34", "Nissan Skyline GT-R R34 V-Spec", UltraCarStyle::JdmLegend, DrlStyle::AmberClassic,
      WingStyle::GtSwanNeck, ExhaustStyle::DualOval, RimStyle::Deep5Spoke,
      4.60f, 1.84f, 1.36f, 2.67f, 0.34f, 0.11f, 0.47f, 0.14f,
      16, 92, 216,   196, 172, 114,  218, 172, 42,  216, 222, 230,
      true, true, false, false, false, false, false, false, false, false, 0.54f, 0.13f, 360.0f, 1560.0f, 290.0f, true },

    { 47, "toyota_supra_mk4", "Toyota Supra MK4 Turbo 2JZ", UltraCarStyle::JdmLegend, DrlStyle::AmberClassic,
      WingStyle::GtSwanNeck, ExhaustStyle::DualOval, RimStyle::Deep5Spoke,
      4.52f, 1.86f, 1.28f, 2.55f, 0.34f, 0.10f, 0.41f, 0.25f,
      232, 92, 18,   216, 220, 226,  232, 24, 28,   26, 28, 32,
      false, true, false, false, false, true, false, false, false, false, 0.46f, 0.13f, 410.0f, 1490.0f, 305.0f, false },

    { 48, "toyota_supra_mk5", "Toyota GR Supra A90 Matte", UltraCarStyle::JdmLegend, DrlStyle::YellowBmwCsl,
      WingStyle::GtSwanNeck, ExhaustStyle::DualOval, RimStyle::M_YSpoke,
      4.38f, 1.88f, 1.29f, 2.47f, 0.34f, 0.10f, 0.40f, 0.29f,
      224, 226, 228, 28, 30, 34,     232, 24, 28,   224, 24, 30,
      true, true, true, false, false, true, false, false, false, false, 0.30f, 0.24f, 285.0f, 1520.0f, 275.0f, false },

    { 49, "mazda_rx7_fd", "Mazda RX-7 FD3S Spirit R", UltraCarStyle::JdmLegend, DrlStyle::AmberClassic,
      WingStyle::GtSwanNeck, ExhaustStyle::DualOval, RimStyle::Deep5Spoke,
      4.29f, 1.81f, 1.24f, 2.43f, 0.33f, 0.10f, 0.41f, 0.22f,
      204, 24, 30,   204, 174, 108,  232, 24, 28,   24, 26, 28,
      false, true, false, false, false, true, false, false, false, false, 0.48f, 0.13f, 265.0f, 1270.0f, 278.0f, false },

    { 50, "subaru_wrx_sti", "Subaru Impreza WRX STI Rally", UltraCarStyle::JdmLegend, DrlStyle::WhiteSharpBlade,
      WingStyle::GtSwanNeck, ExhaustStyle::QuadSport, RimStyle::M_YSpoke,
      4.59f, 1.84f, 1.46f, 2.65f, 0.34f, 0.125f, 0.50f, 0.11f,
      16, 68, 186,   216, 174, 52,   238, 198, 24,  216, 174, 52,
      false, true, false, false, false, false, false, false, false, false, 0.52f, 0.14f, 250.0f, 1540.0f, 265.0f, true },

    // ================= 51..55 : ALGERIA STREET FAVORITES & LUXURY SUV / 4x4 =================
    { 51, "peugeot_208_gt24", "Peugeot 208 GT 2025 (DZ)", UltraCarStyle::ModernStreet, DrlStyle::PeugeotFang,
      WingStyle::HatchRoof, ExhaustStyle::DualOval, RimStyle::M_YSpoke,
      4.06f, 1.78f, 1.43f, 2.54f, 0.32f, 0.125f, 0.60f, 0.19f,
      228, 182, 22,  34, 36, 40,     224, 28, 32,   24, 26, 28,
      true, true, false, true, false, true, false, false, false, false, 0.42f, 0.13f, 115.0f, 1165.0f, 215.0f, false },

    { 52, "renault_megane4_rs", "Renault Megane 4 RS Trophy", UltraCarStyle::ModernStreet, DrlStyle::YellowBmwCsl,
      WingStyle::HatchRoof, ExhaustStyle::CenterTwin, RimStyle::Deep5Spoke,
      4.37f, 1.88f, 1.43f, 2.67f, 0.34f, 0.115f, 0.59f, 0.19f,
      236, 124, 18,  28, 30, 34,     232, 22, 28,   24, 26, 28,
      true, true, false, true, false, true, false, false, false, false, 0.54f, 0.13f, 221.0f, 1419.0f, 260.0f, false },

    { 53, "range_rover_sv", "Range Rover SV Autobiography", UltraCarStyle::LuxurySuv, DrlStyle::WhiteSharpBlade,
      WingStyle::SuvRoof, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      5.06f, 2.05f, 1.85f, 3.00f, 0.42f, 0.22f, 0.66f, 0.20f,
      24, 72, 56,    218, 222, 226,  28, 30, 34,    192, 168, 118,
      true, false, false, false, false, false, true, false, false, false, 0.54f, 0.12f, 452.0f, 2510.0f, 261.0f, true },

    { 54, "ford_raptor_f150", "Ford F-150 Raptor R Sahara", UltraCarStyle::LuxurySuv, DrlStyle::AmberClassic,
      WingStyle::None, ExhaustStyle::SideQuadG63, RimStyle::Offroad6Spoke,
      5.48f, 2.16f, 1.98f, 3.35f, 0.45f, 0.28f, 0.44f, -0.14f,
      194, 168, 126, 30, 32, 36,     232, 62, 22,   24, 26, 28,
      false, true, false, false, true, false, true, true, false, false, 0.32f, 0.20f, 522.0f, 2690.0f, 210.0f, true },

    { 55, "alfa_giulia_qv", "Alfa Romeo Giulia Quadrifoglio", UltraCarStyle::ModernStreet, DrlStyle::WhiteSharpBlade,
      WingStyle::CarbonLip, ExhaustStyle::QuadSport, RimStyle::TurbineMulti,
      4.64f, 1.88f, 1.42f, 2.82f, 0.34f, 0.115f, 0.49f, 0.15f,
      154, 16, 30,   44, 46, 52,     242, 198, 24,  28, 148, 62,
      true, true, false, false, false, false, false, false, false, false, 0.60f, 0.12f, 382.0f, 1620.0f, 307.0f, false },
};

// Helper: add a deep concave multi-spoke forged wheel assembly aligned on X axis (left/right side).
inline void AddConcaveForgedWheel(MeshBuilder& b,
                                  int matTire, int matRim, int matRimDark, int matDisc, int matCalip, int matChrome,
                                  const Vec3& center, float radius, float width, bool isRight, RimStyle rimStyle)
{
    const float dirOut = isRight ? 1.0f : -1.0f;
    const float hw = width * 0.5f;
    const Vec3 pIn  {center.x - dirOut * hw, center.y, center.z};
    const Vec3 pOut {center.x + dirOut * hw, center.y, center.z};
    // Main tire tread cylinder + slightly beveled rounded shoulder rings
    const float rRim = radius * 0.70f;
    b.AddCylinderBetween(matTire, pIn, pOut, radius, radius, 20);
    // Beveled outer & inner sidewall rings
    b.AddCylinderBetween(matTire,
        {center.x + dirOut * (hw * 0.86f), center.y, center.z},
        {center.x + dirOut * (hw * 1.03f), center.y, center.z},
        radius * 0.96f, rRim * 1.06f, 20);
    // Outer metallic lip barrel
    b.AddCylinderBetween(matRim,
        {center.x + dirOut * (hw * 0.82f), center.y, center.z},
        {center.x + dirOut * (hw * 1.05f), center.y, center.z},
        rRim * 1.01f, rRim * 0.99f, 18);
    // Dark deep-dish inner barrel shadow behind spokes (makes spokes & caliper POP realistically!)
    b.AddCylinderBetween(matRimDark,
        {center.x - dirOut * (hw * 0.15f), center.y, center.z},
        {center.x + dirOut * (hw * 0.68f), center.y, center.z},
        rRim * 0.92f, rRim * 0.92f, 16);
    // Metallic ventilated brake rotor disc inside wheel
    b.AddCylinderBetween(matDisc,
        {center.x + dirOut * (hw * 0.52f), center.y, center.z},
        {center.x + dirOut * (hw * 0.66f), center.y, center.z},
        rRim * 0.78f, rRim * 0.78f, 14);
    // Bold painted brake caliper (mounted on rear/front edge of rotor like real Brembo/M Sport!)
    b.AddBox(matCalip,
        {center.x + dirOut * (hw * 0.70f), center.y + rRim * 0.18f, center.z + rRim * 0.52f},
        {width * 0.24f, rRim * 0.44f, rRim * 0.24f}, 0.0f, 0.34f, 0.0f);
    // Concave recessed center hub & chrome emblem cap
    const float hubX = center.x + dirOut * (hw * 0.80f);
    const float rimOuterX = center.x + dirOut * (hw * 1.02f);
    b.AddCylinderBetween(matRim,
        {hubX - dirOut * 0.02f, center.y, center.z},
        {hubX + dirOut * 0.04f, center.y, center.z},
        rRim * 0.25f, rRim * 0.21f, 12);
    b.AddCylinderBetween(matChrome,
        {hubX + dirOut * 0.035f, center.y, center.z},
        {hubX + dirOut * 0.055f, center.y, center.z},
        rRim * 0.12f, rRim * 0.11f, 10);

    // Sculpted concave forged spokes angling outward from recessed hub to outer barrel!
    if (rimStyle == RimStyle::M_YSpoke)
    {
        // Iconic BMW M 826M 5-twin-Y-spoke concave forged design (10 outer arms!)
        for (int s = 0; s < 5; ++s)
        {
            const float aBase = static_cast<float>(s) * (Core::kTwoPi / 5.0f);
            const Vec3 pHub{hubX + dirOut * 0.015f, center.y + std::sin(aBase) * rRim * 0.20f, center.z + std::cos(aBase) * rRim * 0.20f};
            const Vec3 pMid{Core::Lerp(hubX, rimOuterX, 0.45f), center.y + std::sin(aBase) * rRim * 0.48f, center.z + std::cos(aBase) * rRim * 0.48f};
            b.AddCylinderBetween(matRim, pHub, pMid, 0.019f, 0.016f, 5);
            for (int side = -1; side <= 1; side += 2)
            {
                const float aTip = aBase + static_cast<float>(side) * 0.28f;
                const Vec3 pTip{rimOuterX, center.y + std::sin(aTip) * rRim * 0.94f, center.z + std::cos(aTip) * rRim * 0.94f};
                b.AddCylinderBetween(matRim, pMid, pTip, 0.014f, 0.012f, 5);
            }
        }
    }
    else if (rimStyle == RimStyle::Deep5Spoke)
    {
        for (int s = 0; s < 5; ++s)
        {
            const float a = static_cast<float>(s) * (Core::kTwoPi / 5.0f);
            for (int side = -1; side <= 1; side += 2)
            {
                const float a0 = a + static_cast<float>(side) * 0.11f;
                const float a1 = a + static_cast<float>(side) * 0.08f;
                const Vec3 p0{hubX + dirOut * 0.01f, center.y + std::sin(a0) * rRim * 0.18f, center.z + std::cos(a0) * rRim * 0.18f};
                const Vec3 p1{rimOuterX,             center.y + std::sin(a1) * rRim * 0.94f, center.z + std::cos(a1) * rRim * 0.94f};
                b.AddCylinderBetween(matRim, p0, p1, 0.019f, 0.016f, 5);
            }
        }
    }
    else if (rimStyle == RimStyle::TurbineMulti)
    {
        for (int s = 0; s < 10; ++s)
        {
            const float a = static_cast<float>(s) * (Core::kTwoPi / 10.0f);
            const Vec3 p0{hubX + dirOut * 0.01f, center.y + std::sin(a) * rRim * 0.19f, center.z + std::cos(a) * rRim * 0.19f};
            const Vec3 p1{rimOuterX,             center.y + std::sin(a + 0.16f) * rRim * 0.94f, center.z + std::cos(a + 0.16f) * rRim * 0.94f};
            b.AddCylinderBetween(matRim, p0, p1, 0.015f, 0.012f, 5);
        }
    }
    else // Offroad6Spoke
    {
        for (int s = 0; s < 6; ++s)
        {
            const float a = static_cast<float>(s) * (Core::kTwoPi / 6.0f);
            const Vec3 p0{hubX + dirOut * 0.015f, center.y + std::sin(a) * rRim * 0.22f, center.z + std::cos(a) * rRim * 0.22f};
            const Vec3 p1{rimOuterX,              center.y + std::sin(a) * rRim * 0.93f, center.z + std::cos(a) * rRim * 0.93f};
            b.AddCylinderBetween(matRim, p0, p1, 0.028f, 0.024f, 6);
        }
    }
}

// Helper: add a sculpted curved loft along Z stations with smooth crowned top/sides.
struct LoftStation { float z; float yBot; float yTop; float halfWBot; float halfWTop; float crown; };
inline void AddSculptedBodyLoft(MeshBuilder& b, int mat, const LoftStation* st, int count)
{
    for (int i = 0; i < count - 1; ++i)
    {
        const auto& a = st[i];
        const auto& c = st[i + 1];
        // Cross-section points left->top->right (6 points per station for sleek curved fenders & hood crown!)
        auto pt = [](const LoftStation& s, int k) -> Vec3 {
            const float yMid = Core::Lerp(s.yBot, s.yTop, 0.58f);
            const float hwMid = std::max(s.halfWBot, s.halfWTop) * 1.015f;
            switch (k)
            {
                case 0: return {-s.halfWBot, s.yBot, s.z};
                case 1: return {-hwMid,      yMid,   s.z};
                case 2: return {-s.halfWTop, s.yTop, s.z};
                case 3: return {-s.halfWTop * 0.42f, s.yTop + s.crown, s.z};
                case 4: return { s.halfWTop * 0.42f, s.yTop + s.crown, s.z};
                case 5: return { s.halfWTop, s.yTop, s.z};
                case 6: return { hwMid,      yMid,   s.z};
                default:return { s.halfWBot, s.yBot, s.z};
            }
        };
        for (int k = 0; k < 7; ++k)
        {
            const Vec3 a0 = pt(a, k), a1 = pt(a, k + 1);
            const Vec3 c0 = pt(c, k), c1 = pt(c, k + 1);
            b.AddQuad(mat, a0, c0, c1, a1);
        }
        // Bottom belly close
        b.AddQuad(mat, pt(a, 7), pt(c, 7), pt(c, 0), pt(a, 0));
    }
    // Front & rear end-caps
    auto cap = [&](const LoftStation& s, bool flip) {
        const Vec3 bL{-s.halfWBot, s.yBot, s.z}, bR{s.halfWBot, s.yBot, s.z};
        const Vec3 tL{-s.halfWTop, s.yTop, s.z}, tR{s.halfWTop, s.yTop, s.z};
        const Vec3 cL{-s.halfWTop * 0.42f, s.yTop + s.crown, s.z};
        const Vec3 cR{ s.halfWTop * 0.42f, s.yTop + s.crown, s.z};
        if (!flip) {
            b.AddQuad(mat, bR, bL, tL, tR);
            b.AddQuad(mat, tR, tL, cL, cR);
        } else {
            b.AddQuad(mat, bL, bR, tR, tL);
            b.AddQuad(mat, tL, tR, cR, cL);
        }
    };
    cap(st[0], false);
    cap(st[count - 1], true);
}

// ============================================================================
// BuildUltraDetailedCar — Constructs an ultra-realistic, 100% OPAQUE 3D car!
// Coordinate system matches engine convention: -Z = front, +Z = rear, +Y = up.
// ============================================================================
inline SceneModel BuildUltraDetailedCar(const UltraCarDef& d, bool includeWheels = true)
{
    SceneModel m;
    m.name = std::string("UltraCar_") + d.slug;
    MeshBuilder b(m);

    // Every material prefixed with "UltraCar_" -> strictly opaque (alpha=1.0, alphaBlend=false)!
    const std::string p = std::string("UltraCar_") + d.slug;
    const int matPaint   = m.AddMaterial({p + "_Paint",    ColorRGBA::FromSRGB8(d.paintR, d.paintG, d.paintB), d.metallic, d.roughness});
    const int matCarbon  = m.AddMaterial({p + "_Carbon",   ColorRGBA::FromSRGB8(22, 24, 28), 0.34f, 0.22f});
    const int matTrim    = m.AddMaterial({p + "_Trim",     ColorRGBA::FromSRGB8(16, 18, 22), 0.14f, 0.56f});
    const int matGrille  = m.AddMaterial({p + "_Grille",   ColorRGBA::FromSRGB8(10, 12, 15), 0.28f, 0.42f});
    const int matGlass   = m.AddMaterial({p + "_Glass",    ColorRGBA::FromSRGB8(16, 26, 38), 0.26f, 0.08f}); // Solid dark tinted glass!
    const int matMirrorG = m.AddMaterial({p + "_Mirror",   ColorRGBA::FromSRGB8(192, 206, 218), 0.94f, 0.08f});
    const int matChrome  = m.AddMaterial({p + "_Chrome",   ColorRGBA::FromSRGB8(222, 228, 236), 0.92f, 0.14f});
    const int matAccent  = m.AddMaterial({p + "_Stripe",   ColorRGBA::FromSRGB8(d.stripeR, d.stripeG, d.stripeB), 0.48f, 0.20f});
    const int matTire    = m.AddMaterial({p + "_Tire",     ColorRGBA::FromSRGB8(18, 20, 23), 0.0f, 0.86f});
    const int matRim     = m.AddMaterial({p + "_Rim",      ColorRGBA::FromSRGB8(d.rimR, d.rimG, d.rimB), 0.88f, 0.18f});
    const int matRimDark = m.AddMaterial({p + "_RimIn",    ColorRGBA::FromSRGB8(12, 14, 17), 0.25f, 0.65f});
    const int matDisc    = m.AddMaterial({p + "_Disc",     ColorRGBA::FromSRGB8(162, 168, 176), 0.85f, 0.30f});
    const int matCalip   = m.AddMaterial({p + "_Caliper",  ColorRGBA::FromSRGB8(d.calipR, d.calipG, d.calipB), 0.42f, 0.24f});
    const int matLampBox = m.AddMaterial({p + "_LampIn",   ColorRGBA::FromSRGB8(12, 14, 18), 0.35f, 0.18f});

    // DRL signature color & intense realistic LED emission!
    ColorRGBA drlCol = ColorRGBA::FromSRGB8(245, 250, 255);
    Vec3 drlEm{2.2f, 2.35f, 2.55f};
    if (d.drl == DrlStyle::YellowBmwCsl)
    {
        drlCol = ColorRGBA::FromSRGB8(255, 236, 68);
        drlEm  = {3.6f, 2.95f, 0.28f}; // Iconic glowing yellow BMW M4 CSL Laser DRL!
    }
    else if (d.drl == DrlStyle::AmberClassic)
    {
        drlCol = ColorRGBA::FromSRGB8(255, 188, 72);
        drlEm  = {2.8f, 1.65f, 0.25f};
    }
    else if (d.drl == DrlStyle::CyanElectric)
    {
        drlCol = ColorRGBA::FromSRGB8(192, 242, 255);
        drlEm  = {1.4f, 2.6f, 3.2f};
    }
    const int matDrl     = m.AddMaterial({p + "_HeadLED",  drlCol, 0.0f, 0.08f, drlEm});
    const int matLens    = m.AddMaterial({p + "_LensLED",  ColorRGBA::FromSRGB8(244, 248, 255), 0.15f, 0.08f, {1.45f, 1.55f, 1.72f}});
    const int matAmber   = m.AddMaterial({p + "_TurnLED",  ColorRGBA::FromSRGB8(255, 146, 20), 0.0f, 0.12f, {1.40f, 0.58f, 0.06f}});
    const int matTail    = m.AddMaterial({p + "_TailLED",  ColorRGBA::FromSRGB8(242, 18, 26), 0.0f, 0.10f, {2.85f, 0.14f, 0.14f}});
    const int matTailSmk = m.AddMaterial({p + "_TailSmk",  ColorRGBA::FromSRGB8(78, 10, 14), 0.20f, 0.12f, {0.32f, 0.02f, 0.02f}});
    const int matRevLed  = m.AddMaterial({p + "_RevLED",   ColorRGBA::FromSRGB8(230, 236, 242), 0.1f, 0.12f});
    const int matPlateF  = m.AddMaterial({p + "_PlateF",   ColorRGBA::FromSRGB8(246, 248, 250), 0.05f, 0.34f});
    const int matPlateR  = m.AddMaterial({p + "_PlateR",   ColorRGBA::FromSRGB8(248, 204, 22),  0.05f, 0.34f});
    const int matRoof    = d.carbonRoof ? matCarbon : matPaint;
    const int matAero    = d.carbonAero ? matCarbon : matTrim;

    const float L  = d.lengthM;
    const float W  = d.widthM;
    const float H  = d.heightM;
    const float hL = L * 0.5f;
    const float hW = W * 0.5f;
    const float wb = d.wheelbaseM;
    const float wr = d.wheelRadiusM;
    const float gc = d.groundClearM;
    const float beltY = d.isBoxySuv ? (H * 0.56f) : (d.style == UltraCarStyle::SupercarMid ? H * 0.61f : H * 0.62f);
    const float noseY = d.style == UltraCarStyle::SupercarMid ? (gc + 0.34f)
                      : d.isBoxySuv ? (beltY - 0.04f)
                      : (beltY - 0.15f);
    const float tailY = d.isBoxySuv ? (beltY + 0.04f) : (beltY + 0.065f);
    const float fAxZ  = -wb * 0.5f;
    const float rAxZ  =  wb * 0.5f;
    const float wTrackX = hW - (d.isBoxySuv ? 0.11f : 0.095f);
    const float wWidth  = d.style == UltraCarStyle::SupercarMid ? 0.30f : (d.isBoxySuv ? 0.31f : 0.27f);

    // 1. Dark recessed chassis belly pan & inner wheel-well liners (zero see-through gaps!)
    b.AddBox(matTrim, {0.0f, gc + wr * 0.65f, 0.0f}, {W * 0.68f, wr * 1.15f, L * 0.91f});
    b.AddBox(matTrim, {0.0f, gc + 0.04f, 0.0f}, {W * 0.86f, 0.07f, L * 0.88f});

    // 2. Sculpted multi-station main body loft (front nose -> fenders -> doors -> haunches -> rear!)
    const float crownH = d.isBoxySuv ? 0.025f : (d.style == UltraCarStyle::SupercarMid ? 0.045f : 0.055f);
    const float wideRear = (d.style == UltraCarStyle::BmwG82 || d.style == UltraCarStyle::SupercarMid ||
                            d.style == UltraCarStyle::PorscheGt || d.style == UltraCarStyle::MuscleCar) ? 1.035f : 1.01f;
    const LoftStation bodySt[9] = {
        {-hL,               gc + 0.09f, noseY * 0.84f, hW * 0.72f, hW * 0.68f, crownH * 0.35f},
        {-hL + 0.18f,       gc + 0.04f, noseY,         hW * 0.93f, hW * 0.88f, crownH * 0.65f},
        {fAxZ - wr * 0.95f, gc + 0.03f, Core::Lerp(noseY, beltY, 0.42f), hW * 0.99f, hW * 0.94f, crownH * 0.90f},
        {fAxZ + wr * 0.95f, gc + 0.03f, Core::Lerp(noseY, beltY, 0.86f), hW * 1.00f, hW * 0.95f, crownH},
        {0.0f,              gc + 0.03f, beltY,         hW * 0.97f, hW * 0.93f, crownH * 0.65f},
        {rAxZ - wr * 0.95f, gc + 0.03f, beltY + 0.02f, hW * wideRear, hW * 0.96f, crownH * 0.75f},
        {rAxZ + wr * 0.95f, gc + 0.05f, tailY,         hW * wideRear, hW * 0.94f, crownH * 0.55f},
        {hL - 0.18f,        gc + 0.09f, tailY - 0.01f, hW * 0.92f, hW * 0.87f, crownH * 0.35f},
        {hL,                gc + 0.16f, tailY - 0.04f, hW * 0.78f, hW * 0.74f, crownH * 0.20f},
    };
    AddSculptedBodyLoft(b, matPaint, bodySt, 9);

    // 3. Flared Widebody Wheel Arch Over-fenders + dark recessed inner arch rings
    const float archZ[2] = {fAxZ, rAxZ};
    for (int ax = 0; ax < 2; ++ax)
    {
        const float az = archZ[ax];
        const float flareX = (ax == 1) ? (hW * wideRear + 0.018f) : (hW + 0.012f);
        const float rOut = wr + 0.085f;
        const float rIn  = wr + 0.025f;
        for (int sx = -1; sx <= 1; sx += 2)
        {
            const float fx = static_cast<float>(sx);
            const int segs = 10;
            for (int k = 0; k < segs; ++k)
            {
                const float a0 = -0.10f + (Core::kPi + 0.20f) * (static_cast<float>(k) / segs);
                const float a1 = -0.10f + (Core::kPi + 0.20f) * (static_cast<float>(k + 1) / segs);
                const Vec3 o0{fx * flareX, wr + std::sin(a0) * rOut, az - std::cos(a0) * rOut};
                const Vec3 o1{fx * flareX, wr + std::sin(a1) * rOut, az - std::cos(a1) * rOut};
                const Vec3 i0{fx * (flareX + 0.012f), wr + std::sin(a0) * rIn, az - std::cos(a0) * rIn};
                const Vec3 i1{fx * (flareX + 0.012f), wr + std::sin(a1) * rIn, az - std::cos(a1) * rIn};
                const int archMat = d.isBoxySuv ? matAero : matPaint;
                if (sx > 0) b.AddQuad(archMat, i0, i1, o1, o0);
                else        b.AddQuad(archMat, o0, o1, i1, i0);
                // Dark wheel well shroud inside arch
                const Vec3 w0{fx * (wTrackX - wWidth * 0.55f), wr + std::sin(a0) * rIn, az - std::cos(a0) * rIn};
                const Vec3 w1{fx * (wTrackX - wWidth * 0.55f), wr + std::sin(a1) * rIn, az - std::cos(a1) * rIn};
                b.AddQuad(matGrille, i0, w0, w1, i1);
            }
        }
    }

    // 4. Sculpted Hood Power-Dome Creases & Side Shoulder Character Lines
    const float hoodStartZ = -hL + 0.28f;
    const float hoodEndZ   = d.cabinShiftZ - L * d.cabinLenRatio * 0.50f;
    const float hoodMidZ   = (hoodStartZ + hoodEndZ) * 0.5f;
    const float hoodLen    = std::max(0.45f, hoodEndZ - hoodStartZ);
    const float hoodY      = Core::Lerp(noseY, beltY, 0.54f) + crownH * 0.78f;
    const float hoodPitch  = std::atan2(beltY - noseY, std::max(hoodLen, 0.6f)) * 0.85f;
    if (d.style == UltraCarStyle::BmwG82 || d.style == UltraCarStyle::BmwClassic || d.style == UltraCarStyle::MuscleCar)
    {
        // Raised sculpted center power dome + twin aero hood vents!
        b.AddBox(matPaint, {0.0f, hoodY + 0.022f, hoodMidZ}, {W * 0.44f, 0.042f, hoodLen * 0.82f}, 0.0f, hoodPitch, 0.0f);
        for (int sx = -1; sx <= 1; sx += 2)
        {
            b.AddBox(matPaint, {sx * W * 0.21f, hoodY + 0.028f, hoodMidZ - hoodLen * 0.05f},
                     {0.10f, 0.028f, hoodLen * 0.78f}, 0.0f, hoodPitch, 0.0f);
            // Dark recessed BMW G82 hood scallop accents
            if (d.style == UltraCarStyle::BmwG82)
            {
                b.AddBox(matTrim, {sx * W * 0.16f, hoodY + 0.044f, hoodMidZ - hoodLen * 0.16f},
                         {0.08f, 0.008f, hoodLen * 0.26f}, sx * 0.08f, hoodPitch, 0.0f);
            }
        }
        if (d.style == UltraCarStyle::MuscleCar)
        {
            // Big supercharger Hellcat/Shelby hood intake scoop!
            b.AddBox(matCarbon, {0.0f, hoodY + 0.068f, hoodMidZ + 0.06f}, {0.42f, 0.07f, 0.52f}, 0.0f, hoodPitch, 0.0f);
            b.AddBox(matGrille, {0.0f, hoodY + 0.072f, hoodMidZ - 0.19f}, {0.36f, 0.052f, 0.04f}, 0.0f, 0.0f, 0.0f);
        }
    }
    if (d.hasHoodGraphic)
    {
        // Signature metallic gold / racing stripes on hood (BMW M4 @m4abod & CSL/Shelby/Pista!)
        for (int sx = -1; sx <= 1; sx += 2)
        {
            b.AddBox(matAccent, {sx * 0.21f, hoodY + 0.046f, hoodMidZ + 0.02f},
                     {0.055f, 0.007f, hoodLen * 0.74f}, sx * -0.05f, hoodPitch, 0.0f);
        }
        if (d.id == 0) // @m4abod stylized gold hood center accent line
        {
            b.AddBox(matAccent, {0.0f, hoodY + 0.047f, hoodMidZ - 0.02f},
                     {0.24f, 0.006f, 0.12f}, 0.0f, hoodPitch, 0.0f);
        }
    }

    // 5. Greenhouse Cabin (Windshield + Curved Roof + Rear Glass + A/B/C Pillars + Trim!)
    const float cabLen  = L * d.cabinLenRatio;
    const float cabFrontZ = d.cabinShiftZ - cabLen * 0.50f;
    const float cabRearZ  = d.cabinShiftZ + cabLen * 0.50f;
    const float roofFrontZ = cabFrontZ + (d.isBoxySuv ? 0.26f : (d.style == UltraCarStyle::SupercarMid ? 0.68f : 0.56f));
    const float roofRearZ  = cabRearZ  - (d.isBoxySuv ? 0.14f : (d.isFastback ? 0.74f : 0.50f));
    const float cabBotW = W * (d.isBoxySuv ? 0.90f : 0.87f);
    const float cabTopW = W * (d.isBoxySuv ? 0.84f : (d.style == UltraCarStyle::SupercarMid ? 0.64f : 0.70f));
    const float roofY   = H - 0.025f;

    // Solid dark tinted reflective greenhouse core
    b.AddFrustumBox(matGlass,
        {0.0f, beltY + 0.01f, (cabFrontZ + cabRearZ) * 0.5f}, cabBotW * 0.985f, cabLen,
        {0.0f, roofY - 0.018f, (roofFrontZ + roofRearZ) * 0.5f}, cabTopW * 0.97f, std::max(0.55f, roofRearZ - roofFrontZ));
    // Curved Roof panel (Carbon fiber on M/AMG/RS/Supercars!)
    const float roofMidZ = (roofFrontZ + roofRearZ) * 0.5f;
    const float roofLen  = std::max(0.60f, roofRearZ - roofFrontZ);
    b.AddFrustumBox(matRoof,
        {0.0f, roofY - 0.032f, roofMidZ}, cabTopW * 1.01f, roofLen + 0.05f,
        {0.0f, roofY + 0.024f, roofMidZ}, cabTopW * 0.82f, roofLen * 0.86f);
    // Double-bubble carbon roof ribs on BMW M4/M3/M8
    if (d.carbonRoof && (d.style == UltraCarStyle::BmwG82 || d.style == UltraCarStyle::BmwClassic))
    {
        for (int sx = -1; sx <= 1; sx += 2)
            b.AddBox(matCarbon, {sx * cabTopW * 0.22f, roofY + 0.022f, roofMidZ}, {0.14f, 0.014f, roofLen * 0.82f});
    }
    // Distinct sculpted A, B, and C Pillars + upper window frame rails
    for (int sx = -1; sx <= 1; sx += 2)
    {
        const float fx = static_cast<float>(sx);
        const int pilMat = d.carbonRoof ? matPaint : matPaint;
        // A-pillar
        b.AddCylinderBetween(pilMat,
            {fx * cabBotW * 0.485f, beltY + 0.01f, cabFrontZ + 0.03f},
            {fx * cabTopW * 0.485f, roofY - 0.01f, roofFrontZ + 0.01f}, 0.036f, 0.030f, 6);
        // Gloss-black B-pillar
        const float bZ = Core::Lerp(cabFrontZ, cabRearZ, d.isBoxySuv ? 0.42f : 0.48f);
        b.AddCylinderBetween(matTrim,
            {fx * cabBotW * 0.492f, beltY + 0.01f, bZ},
            {fx * cabTopW * 0.488f, roofY - 0.01f, bZ}, 0.038f, 0.034f, 6);
        // Sculpted C-pillar (body color!)
        b.AddCylinderBetween(pilMat,
            {fx * cabBotW * 0.485f, beltY + 0.01f, cabRearZ - 0.03f},
            {fx * cabTopW * 0.485f, roofY - 0.01f, roofRearZ - 0.01f}, 0.068f, 0.046f, 6);
        // Side roof rail + gloss black window beltline trim strip
        b.AddCylinderBetween(matTrim,
            {fx * cabTopW * 0.488f, roofY - 0.015f, roofFrontZ},
            {fx * cabTopW * 0.488f, roofY - 0.015f, roofRearZ}, 0.022f, 0.022f, 6);
        b.AddBox(matTrim, {fx * cabBotW * 0.496f, beltY + 0.016f, (cabFrontZ + cabRearZ) * 0.5f},
                 {0.022f, 0.022f, cabLen * 0.96f});
        if (d.isBoxySuv)
        {
            // Extra D-pillar & roof rails for G63/Range Rover/LC300
            const float dZ = Core::Lerp(bZ, cabRearZ, 0.52f);
            b.AddCylinderBetween(matTrim,
                {fx * cabBotW * 0.492f, beltY + 0.01f, dZ},
                {fx * cabTopW * 0.488f, roofY - 0.01f, dZ}, 0.032f, 0.030f, 6);
        }
    }
    // Dual recessed windshield wiper blades
    for (int i = 0; i < 2; ++i)
    {
        const float wx = (i == 0) ? -0.24f : 0.20f;
        b.AddBox(matTrim, {wx, beltY + 0.045f, cabFrontZ + 0.06f}, {0.42f, 0.016f, 0.022f}, 0.14f, 0.0f, 0.04f);
    }
    // Aerodynamic shark-fin roof antenna
    if (!d.isBoxySuv && d.style != UltraCarStyle::SupercarMid)
    {
        b.AddFrustumBox(matRoof, {0.0f, roofY + 0.016f, roofRearZ - 0.22f}, 0.038f, 0.16f,
                        {0.0f, roofY + 0.072f, roofRearZ - 0.17f}, 0.012f, 0.065f);
    }
    // Rear engine bay louvered glass deck on Mid-Engine Supercars
    if (d.style == UltraCarStyle::SupercarMid)
    {
        const float engZ = Core::Lerp(cabRearZ, hL - 0.22f, 0.50f);
        const float engLen = std::max(0.45f, (hL - 0.25f) - cabRearZ);
        b.AddBox(matGlass, {0.0f, tailY + 0.024f, engZ}, {W * 0.48f, 0.025f, engLen * 0.88f});
        for (int lv = 0; lv < 5; ++lv)
        {
            const float lz = cabRearZ + 0.08f + static_cast<float>(lv) * (engLen * 0.18f);
            b.AddBox(matCarbon, {0.0f, tailY + 0.040f, lz}, {W * 0.46f, 0.016f, 0.045f}, 0.0f, -0.25f, 0.0f);
        }
    }
    // Open dark pickup bed on Ford Raptor
    if (d.isPickup)
    {
        const float bedZ = Core::Lerp(cabRearZ, hL - 0.12f, 0.50f);
        const float bedLen = std::max(0.95f, (hL - 0.12f) - cabRearZ);
        b.AddBox(matGrille, {0.0f, tailY + 0.01f, bedZ}, {W * 0.80f, 0.04f, bedLen * 0.90f});
        b.AddBox(matAero, {0.0f, tailY + 0.08f, cabRearZ + 0.16f}, {W * 0.86f, 0.22f, 0.10f});
    }

    // 6. ULTRA-DETAILED WING MIRRORS (Rétroviseurs / طروفيزور!) — base triangle + swept stalk + shell + mirror glass + LED turn strip!
    const float mirZ = cabFrontZ + (d.isBoxySuv ? 0.16f : 0.28f);
    const float mirY = beltY + 0.085f;
    for (int sx = -1; sx <= 1; sx += 2)
    {
        const float fx = static_cast<float>(sx);
        const float baseX = fx * (cabBotW * 0.50f + 0.01f);
        const float shellX = fx * (hW + 0.095f);
        const int mirCapMat = (d.carbonAero || d.mWingMirrors) ? matCarbon : matPaint;
        // Door-corner gloss black mounting triangle
        b.AddBox(matTrim, {baseX, mirY - 0.025f, mirZ - 0.02f}, {0.055f, 0.08f, 0.12f});
        // Swept aerodynamic arm stalk
        b.AddCylinderBetween(matTrim,
            {baseX, mirY - 0.02f, mirZ},
            {shellX - fx * 0.04f, mirY + 0.025f, mirZ + 0.03f}, 0.024f, 0.020f, 6);
        // Sculpted mirror cap housing
        b.AddFrustumBox(mirCapMat,
            {shellX, mirY - 0.018f, mirZ + 0.045f}, 0.175f, 0.105f,
            {shellX - fx * 0.012f, mirY + 0.075f, mirZ + 0.055f}, 0.145f, 0.082f);
        // Signature twin-horn BMW M aerodynamic inner winglet!
        if (d.mWingMirrors)
        {
            b.AddCylinderBetween(mirCapMat,
                {shellX - fx * 0.065f, mirY + 0.062f, mirZ + 0.05f},
                {baseX + fx * 0.018f,  mirY + 0.082f, mirZ + 0.02f}, 0.018f, 0.011f, 5);
        }
        // Reflective metallic mirror glass facing rearward (+Z) toward the driver!
        b.AddBox(matMirrorG, {shellX, mirY + 0.028f, mirZ + 0.098f}, {0.142f, 0.068f, 0.010f}, fx * -0.10f, 0.0f, 0.0f);
        // Crisp thin amber LED turn-signal blinker strip on outer forward housing!
        b.AddBox(matAmber, {shellX + fx * 0.02f, mirY + 0.028f, mirZ - 0.008f}, {0.105f, 0.014f, 0.012f});
    }

    // 7. Side Doors, Shutlines, 3D Handles, Fender Air-Breather Gills & Carbon Side Skirts
    const float midDoorZ = (cabFrontZ + cabRearZ) * 0.5f;
    for (int sx = -1; sx <= 1; sx += 2)
    {
        const float fx = static_cast<float>(sx);
        const float sideX = fx * (hW * 0.99f);
        // Door handle(s)
        b.AddBox(matPaint, {sideX + fx * 0.018f, beltY - 0.11f, midDoorZ + 0.16f}, {0.032f, 0.030f, 0.16f});
        b.AddBox(matTrim,  {sideX + fx * 0.006f, beltY - 0.11f, midDoorZ + 0.16f}, {0.016f, 0.044f, 0.18f});
        if (d.cabinLenRatio >= 0.49f) // 4-door rear handle
        {
            b.AddBox(matPaint, {sideX + fx * 0.018f, beltY - 0.11f, midDoorZ + 0.92f}, {0.032f, 0.030f, 0.15f});
        }
        // Subtle dark vertical door shutlines
        b.AddBox(matGrille, {sideX + fx * 0.004f, Core::Lerp(gc, beltY, 0.52f), fAxZ + wr + 0.12f},
                 {0.008f, (beltY - gc) * 0.78f, 0.012f});
        b.AddBox(matGrille, {sideX + fx * 0.004f, Core::Lerp(gc, beltY, 0.52f), rAxZ - wr - 0.10f},
                 {0.008f, (beltY - gc) * 0.74f, 0.012f});
        // M4 / Sport front fender vertical air-breather gill vent!
        if (d.carbonAero)
        {
            b.AddBox(matCarbon, {sideX + fx * 0.014f, Core::Lerp(gc, beltY, 0.56f), fAxZ + wr + 0.22f},
                     {0.018f, 0.22f, 0.075f}, 0.0f, 0.16f, 0.0f);
            // Carbon side-skirt blades running between wheels!
            const float skLen = std::max(0.8f, wb - wr * 2.25f);
            b.AddBox(matAero, {fx * (hW + 0.028f), gc + 0.036f, 0.0f}, {0.10f, 0.048f, skLen});
            // Rear side-skirt aero winglet fin
            b.AddBox(matAero, {fx * (hW + 0.048f), gc + 0.095f, rAxZ - wr * 1.18f}, {0.022f, 0.13f, 0.16f});
        }
        // Mid-engine supercar deep side cooling intakes!
        if (d.style == UltraCarStyle::SupercarMid)
        {
            b.AddBox(matGrille, {fx * (hW * wideRear - 0.01f), Core::Lerp(gc, beltY, 0.56f), rAxZ - wr - 0.28f},
                     {0.09f, 0.30f, 0.36f});
            b.AddBox(matCarbon, {fx * (hW * wideRear + 0.024f), Core::Lerp(gc, beltY, 0.56f), rAxZ - wr - 0.14f},
                     {0.032f, 0.34f, 0.08f}, 0.0f, 0.28f, 0.0f);
        }
    }

    // 8. BRAND-AUTHENTIC 3D FRONT FASCIA, GRILLES, SPLITTER, CANARDS & EMBLEM!
    const float fZ = -hL - 0.006f;
    const float fMidY = Core::Lerp(gc + 0.08f, noseY, 0.50f);
    if (d.style == UltraCarStyle::BmwG82)
    {
        // ICONIC BMW M4/M3 G82 TALL VERTICAL TWIN KIDNEY GRILLE with horizontal M-Competition slats!
        for (int sx = -1; sx <= 1; sx += 2)
        {
            const float gx = sx * 0.205f;
            const float gH = (noseY - gc) * 0.72f;
            const float gY = gc + 0.12f + gH * 0.50f;
            b.AddBox(matCarbon, {gx, gY, fZ + 0.012f}, {0.345f, gH + 0.04f, 0.048f}, sx * 0.08f, 0.10f, 0.0f);
            b.AddBox(matGrille, {gx, gY, fZ - 0.004f}, {0.305f, gH,         0.042f}, sx * 0.08f, 0.10f, 0.0f);
            // 6 crisp horizontal double-bar M slats inside each kidney!
            for (int sl = 0; sl < 6; ++sl)
            {
                const float sy = (gY - gH * 0.40f) + static_cast<float>(sl) * (gH * 0.16f);
                b.AddBox(matCarbon, {gx, sy, fZ - 0.020f}, {0.295f, 0.018f, 0.020f}, sx * 0.08f, 0.0f, 0.0f);
            }
            // Aggressive outer lower carbon air curtain intakes!
            b.AddBox(matGrille, {sx * 0.62f, gc + 0.22f, fZ + 0.05f}, {0.34f, 0.22f, 0.06f}, sx * 0.24f, 0.0f, 0.0f);
            b.AddBox(matCarbon, {sx * 0.62f, gc + 0.22f, fZ + 0.03f}, {0.35f, 0.024f, 0.06f}, sx * 0.24f, 0.0f, 0.0f);
        }
        // BMW roundel emblem nose badge (blue/white center!)
        b.AddCylinderBetween(matChrome, {0.0f, noseY - 0.01f, fZ + 0.06f}, {0.0f, noseY + 0.015f, fZ + 0.04f}, 0.042f, 0.042f, 12);
    }
    else if (d.style == UltraCarStyle::BmwClassic)
    {
        // Wide twin BMW kidney grille
        for (int sx = -1; sx <= 1; sx += 2)
        {
            b.AddBox(matChrome, {sx * 0.22f, noseY - 0.13f, fZ + 0.01f}, {0.36f, 0.18f, 0.04f}, sx * 0.06f, 0.0f, 0.0f);
            b.AddBox(matGrille, {sx * 0.22f, noseY - 0.13f, fZ - 0.005f},{0.32f, 0.145f,0.035f},sx * 0.06f, 0.0f, 0.0f);
            for (int v = -2; v <= 2; ++v)
                b.AddBox(matCarbon, {sx * 0.22f + v * 0.052f, noseY - 0.13f, fZ - 0.018f}, {0.014f, 0.14f, 0.018f});
        }
        b.AddBox(matGrille, {0.0f, gc + 0.16f, fZ + 0.02f}, {W * 0.66f, 0.15f, 0.05f});
    }
    else if (d.style == UltraCarStyle::MercedesAmg)
    {
        // AMG Panamericana wide vertical-bar grille + central silver star badge!
        b.AddBox(matChrome, {0.0f, fMidY + 0.04f, fZ + 0.01f}, {W * 0.50f, 0.24f, 0.045f});
        b.AddBox(matGrille, {0.0f, fMidY + 0.04f, fZ - 0.006f},{W * 0.47f, 0.21f, 0.040f});
        for (int v = -5; v <= 5; ++v)
            b.AddBox(matChrome, {v * (W * 0.040f), fMidY + 0.04f, fZ - 0.022f}, {0.014f, 0.20f, 0.018f});
        b.AddCylinderBetween(matChrome, {0.0f, fMidY + 0.04f, fZ - 0.01f}, {0.0f, fMidY + 0.04f, fZ - 0.035f}, 0.072f, 0.068f, 14);
        b.AddBox(matGrille, {0.0f, gc + 0.14f, fZ + 0.02f}, {W * 0.72f, 0.14f, 0.05f});
    }
    else if (d.style == UltraCarStyle::AudiRs)
    {
        // Audi hexagonal Singleframe deep black honeycomb grille + 4 silver rings!
        b.AddBox(matCarbon, {0.0f, fMidY, fZ + 0.01f}, {W * 0.58f, 0.34f, 0.048f});
        b.AddBox(matGrille, {0.0f, fMidY, fZ - 0.006f},{W * 0.54f, 0.30f, 0.042f});
        for (int r = 0; r < 4; ++r)
        {
            const float rx = (static_cast<float>(r) - 1.5f) * 0.068f;
            b.AddCylinderBetween(matChrome, {rx, fMidY + 0.08f, fZ - 0.015f}, {rx, fMidY + 0.08f, fZ - 0.030f}, 0.038f, 0.038f, 10);
        }
        for (int sx = -1; sx <= 1; sx += 2)
            b.AddBox(matGrille, {sx * W * 0.36f, gc + 0.19f, fZ + 0.04f}, {0.26f, 0.20f, 0.05f}, sx * 0.20f, 0.0f, 0.0f);
    }
    else if (d.style == UltraCarStyle::VagHotHatch)
    {
        // VW Golf R / GTI / Cupra slim upper grille with colored accent bar + glowing LED strip + big lower mesh!
        b.AddBox(matGrille, {0.0f, noseY - 0.07f, fZ + 0.005f}, {W * 0.72f, 0.09f, 0.04f});
        b.AddBox(matAccent, {0.0f, noseY - 0.09f, fZ - 0.014f}, {W * 0.74f, 0.024f, 0.018f});
        b.AddBox(matDrl,    {0.0f, noseY - 0.05f, fZ - 0.015f}, {W * 0.68f, 0.016f, 0.014f});
        b.AddBox(matGrille, {0.0f, gc + 0.17f, fZ + 0.015f}, {W * 0.78f, 0.20f, 0.05f});
    }
    else if (d.style == UltraCarStyle::JdmLegend)
    {
        // Exposed metallic front-mount intercooler (FMIC) inside wide JDM bumper opening!
        b.AddBox(matGrille, {0.0f, gc + 0.19f, fZ + 0.02f}, {W * 0.62f, 0.24f, 0.05f});
        b.AddBox(matChrome, {0.0f, gc + 0.19f, fZ + 0.008f},{W * 0.48f, 0.19f, 0.024f});
        for (int sl = -3; sl <= 3; ++sl)
            b.AddBox(matGrille, {0.0f, gc + 0.19f + sl * 0.026f, fZ - 0.005f}, {W * 0.47f, 0.008f, 0.010f});
    }
    else if (d.style == UltraCarStyle::LuxurySuv)
    {
        // Tall imposing SUV grille (G63 / Range Rover / Urus / Raptor)
        b.AddBox(matCarbon, {0.0f, fMidY + 0.10f, fZ + 0.01f}, {W * 0.56f, 0.34f, 0.05f});
        b.AddBox(matGrille, {0.0f, fMidY + 0.10f, fZ - 0.006f},{W * 0.52f, 0.30f, 0.045f});
        for (int sl = -2; sl <= 2; ++sl)
            b.AddBox(d.isBoxySuv ? matChrome : matCarbon, {0.0f, fMidY + 0.10f + sl * 0.056f, fZ - 0.024f}, {W * 0.50f, 0.018f, 0.016f});
        // Front skid plate bumper guard
        b.AddBox(matChrome, {0.0f, gc + 0.10f, fZ + 0.03f}, {W * 0.58f, 0.12f, 0.08f});
    }
    else // Supercar / Porsche / Muscle / ModernStreet
    {
        b.AddBox(matGrille, {0.0f, gc + 0.15f, fZ + 0.02f}, {W * 0.74f, 0.17f, 0.05f});
        if (d.style == UltraCarStyle::MuscleCar)
            b.AddBox(matGrille, {0.0f, noseY - 0.08f, fZ + 0.004f}, {W * 0.78f, 0.13f, 0.04f});
        if (d.id == 36) // Bugatti signature horseshoe grille!
            b.AddBox(matChrome, {0.0f, gc + 0.21f, fZ - 0.01f}, {0.42f, 0.28f, 0.032f});
        if (d.id == 55) // Alfa Romeo Trilobo V-Scudetto!
            b.AddFrustumBox(matChrome, {0.0f, gc + 0.11f, fZ - 0.01f}, 0.06f, 0.03f,
                            {0.0f, noseY - 0.04f, fZ - 0.01f}, 0.34f, 0.03f);
    }

    // Front Carbon Lip Splitter + Twin Side Aero Canards (exact match to user's BMW M4!)
    if (d.carbonAero)
    {
        b.AddBox(matAero, {0.0f, gc + 0.022f, -hL - 0.045f}, {W * 0.94f, 0.036f, 0.24f});
        for (int sx = -1; sx <= 1; sx += 2)
        {
            // Splitter side endplate winglet
            b.AddBox(matAero, {sx * hW * 0.95f, gc + 0.072f, -hL + 0.02f}, {0.024f, 0.11f, 0.18f});
            // Dual angled corner aero canards on front bumper (visible right in IMG_2758.png!)
            b.AddBox(matAero, {sx * (hW * 0.94f + 0.02f), gc + 0.19f, -hL + 0.16f}, {0.08f, 0.018f, 0.16f}, sx * -0.25f, 0.24f, 0.0f);
            b.AddBox(matAero, {sx * (hW * 0.95f + 0.02f), gc + 0.28f, -hL + 0.22f}, {0.07f, 0.016f, 0.14f}, sx * -0.25f, 0.24f, 0.0f);
        }
    }

    // 9. 3D RECESSED MULTI-ELEMENT HEADLIGHTS & GLOWING DRL SIGNATURES (ضوا واقعيين جداً!)
    const float hlY = d.isBoxySuv ? (noseY - 0.08f) : (noseY - 0.055f);
    const float hlX = hW * 0.66f;
    const float hlZ = -hL + 0.065f;
    for (int sx = -1; sx <= 1; sx += 2)
    {
        const float fx = static_cast<float>(sx);
        const float yawH = fx * 0.22f;
        // Smoked dark 3D recessed headlight housing
        b.AddBox(matLampBox, {fx * hlX, hlY, hlZ}, {0.42f, 0.125f, 0.10f}, yawH, 0.0f, 0.0f);
        // Twin chrome/LED projector lenses inside housing
        b.AddCylinderBetween(matLens,
            {fx * (hlX - 0.08f), hlY + 0.01f, hlZ - 0.02f},
            {fx * (hlX - 0.08f), hlY + 0.01f, hlZ - 0.055f}, 0.036f, 0.032f, 10);
        b.AddCylinderBetween(matLens,
            {fx * (hlX + 0.07f), hlY + 0.015f, hlZ - 0.005f},
            {fx * (hlX + 0.07f), hlY + 0.015f, hlZ - 0.042f}, 0.036f, 0.032f, 10);
        // Brand-distinctive GLOWING LED DRL signature!
        if (d.drl == DrlStyle::YellowBmwCsl || d.drl == DrlStyle::WhiteTwinL)
        {
            // Iconic double angled L-hook / hexagonal laser tubes (BMW M4 CSL yellow!)
            for (int tube = 0; tube < 2; ++tube)
            {
                const float tx = fx * (hlX - 0.085f + tube * 0.145f);
                const float tz = hlZ - 0.048f + tube * 0.020f;
                b.AddBox(matDrl, {tx, hlY - 0.036f, tz}, {0.125f, 0.024f, 0.022f}, yawH, 0.0f, fx * 0.10f);
                b.AddBox(matDrl, {tx + fx * 0.052f, hlY - 0.002f, tz}, {0.024f, 0.076f, 0.022f}, yawH, 0.0f, fx * -0.22f);
            }
        }
        else if (d.drl == DrlStyle::PeugeotFang)
        {
            // Iconic Peugeot 208/308 vertical glowing saber-tooth lion fang DRL!
            b.AddBox(matDrl, {fx * (hlX + 0.06f), hlY - 0.16f, hlZ - 0.02f}, {0.026f, 0.28f, 0.024f}, yawH, 0.0f, fx * -0.10f);
            b.AddBox(matDrl, {fx * hlX, hlY + 0.02f, hlZ - 0.048f}, {0.34f, 0.022f, 0.020f}, yawH, 0.0f, 0.0f);
        }
        else if (d.drl == DrlStyle::QuadDotPorsche)
        {
            for (int dy = -1; dy <= 1; dy += 2)
                for (int dx = -1; dx <= 1; dx += 2)
                    b.AddBox(matDrl, {fx * (hlX + dx * 0.065f), hlY + dy * 0.032f, hlZ - 0.052f}, {0.042f, 0.024f, 0.022f}, yawH, 0.0f, 0.0f);
        }
        else if (d.isBoxySuv && d.id == 10)
        {
            // G63 AMG round LED halo DRL rings!
            for (int seg = 0; seg < 10; ++seg)
            {
                const float a = static_cast<float>(seg) * (Core::kTwoPi / 10.0f);
                b.AddBox(matDrl, {fx * hlX + std::cos(a) * 0.095f, hlY + std::sin(a) * 0.095f, hlZ - 0.052f}, {0.045f, 0.022f, 0.020f});
            }
        }
        else
        {
            // Razor-sharp angry LED eyebrow + lower C-blade (AMG / Audi / Lambo / Ferrari / GT-R)
            b.AddBox(matDrl, {fx * hlX, hlY + 0.040f, hlZ - 0.048f}, {0.39f, 0.022f, 0.022f}, yawH, 0.0f, fx * -0.10f);
            b.AddBox(matDrl, {fx * (hlX - 0.02f), hlY - 0.040f, hlZ - 0.046f}, {0.32f, 0.020f, 0.020f}, yawH, 0.0f, fx * 0.08f);
        }
        // Corner amber side-marker lamp
        b.AddBox(matAmber, {fx * (hlX + 0.19f), hlY, hlZ + 0.04f}, {0.045f, 0.045f, 0.022f}, fx * 0.55f, 0.0f, 0.0f);
    }

    // 10. 3D OLED REAR TAILLIGHTS, LIGHTBAR, SPOILER / GT WING, DIFFUSER & HOLLOW EXHAUSTS!
    const float rZ = hL + 0.008f;
    const float tlY = tailY - (d.isBoxySuv ? 0.16f : 0.11f);
    const float tlX = hW * 0.65f;
    for (int sx = -1; sx <= 1; sx += 2)
    {
        const float fx = static_cast<float>(sx);
        b.AddBox(matTailSmk, {fx * tlX, tlY, rZ - 0.045f}, {0.46f, 0.12f, 0.07f}, fx * -0.14f, 0.0f, 0.0f);
        if (d.id == 45 || d.id == 46) // Iconic Nissan GT-R quad round afterburner taillights!
        {
            for (int ring = 0; ring < 2; ++ring)
            {
                const float rx = fx * (tlX - 0.08f + ring * 0.17f);
                const float rad = (ring == 1) ? 0.062f : 0.048f;
                b.AddCylinderBetween(matTail, {rx, tlY, rZ - 0.02f}, {rx, tlY, rZ + 0.014f}, rad, rad, 12);
                b.AddCylinderBetween(matTailSmk, {rx, tlY, rZ + 0.010f}, {rx, tlY, rZ + 0.020f}, rad * 0.52f, rad * 0.52f, 10);
            }
        }
        else
        {
            // Sharp dual-blade 3D OLED red taillight signature (BMW L-blade / Lambo Y / Ferrari twin)
            b.AddBox(matTail, {fx * tlX, tlY + 0.025f, rZ + 0.005f}, {0.43f, 0.026f, 0.020f}, fx * -0.14f, 0.0f, 0.0f);
            b.AddBox(matTail, {fx * (tlX + 0.03f), tlY - 0.026f, rZ + 0.006f}, {0.36f, 0.030f, 0.020f}, fx * -0.14f, 0.0f, 0.0f);
            b.AddBox(matRevLed, {fx * (tlX - 0.14f), tlY - 0.002f, rZ + 0.004f}, {0.11f, 0.016f, 0.016f}, fx * -0.14f, 0.0f, 0.0f);
        }
        // Lower rear bumper red reflector strip
        b.AddBox(matTail, {fx * hW * 0.72f, gc + 0.25f, rZ - 0.02f}, {0.18f, 0.022f, 0.018f}, fx * -0.18f, 0.0f, 0.0f);
    }
    if (d.rearLightbar)
    {
        // Full-width connected rear OLED lightbar (Porsche 911, Audi RS6/RS7, Bugatti, Urus, Cupra, 208 GT!)
        b.AddBox(matTail, {0.0f, tlY + 0.012f, rZ + 0.008f}, {W * 0.84f, 0.024f, 0.018f});
    }
    // Rear spare wheel carrier on Mercedes G63 AMG Brabus
    if (d.hasRoofRackOrSpare)
    {
        b.AddCylinderBetween(matCarbon, {0.0f, beltY - 0.02f, rZ + 0.01f}, {0.0f, beltY - 0.02f, rZ + 0.26f}, 0.39f, 0.37f, 16);
        b.AddCylinderBetween(matChrome, {0.0f, beltY - 0.02f, rZ + 0.24f}, {0.0f, beltY - 0.02f, rZ + 0.28f}, 0.34f, 0.32f, 16);
    }

    // Rear Trunk Spoiler / Motorsport Swan-Neck GT Wing / Hatch Roof Spoiler
    if (d.wing == WingStyle::CarbonLip)
    {
        b.AddBox(matCarbon, {0.0f, tailY + 0.038f, hL - 0.11f}, {W * 0.74f, 0.038f, 0.12f}, 0.0f, 0.26f, 0.0f);
    }
    else if (d.wing == WingStyle::GtSwanNeck)
    {
        const float wy = tailY + 0.28f;
        const float wz = hL - 0.14f;
        b.AddBox(matCarbon, {0.0f, wy, wz}, {W * 0.92f, 0.034f, 0.25f}, 0.0f, 0.14f, 0.0f);
        for (int sx = -1; sx <= 1; sx += 2)
        {
            // Swan-neck uprights + carbon endplates
            b.AddCylinderBetween(matCarbon, {sx * 0.34f, tailY, wz - 0.05f}, {sx * 0.34f, wy + 0.01f, wz - 0.02f}, 0.022f, 0.018f, 6);
            b.AddBox(matCarbon, {sx * W * 0.465f, wy - 0.01f, wz}, {0.024f, 0.17f, 0.32f});
        }
    }
    else if (d.wing == WingStyle::HatchRoof || d.wing == WingStyle::SuvRoof)
    {
        b.AddBox(d.carbonAero ? matCarbon : matPaint,
                 {0.0f, roofY - 0.01f, roofRearZ + 0.08f}, {cabTopW * 0.94f, 0.052f, 0.24f}, 0.0f, 0.18f, 0.0f);
    }

    // Deep Multi-Fin Carbon Rear Diffuser + Hollow Metallic Exhaust Tips!
    b.AddBox(matAero, {0.0f, gc + 0.12f, hL - 0.06f}, {W * 0.80f, 0.19f, 0.16f});
    for (int fin = -2; fin <= 2; ++fin)
        b.AddBox(matAero, {fin * 0.15f, gc + 0.10f, hL + 0.015f}, {0.020f, 0.16f, 0.12f});
    auto addPipe = [&](float px, float py, float pz, float rad) {
        b.AddCylinderBetween(matChrome, {px, py, pz - 0.07f}, {px, py, pz + 0.045f}, rad, rad, 12);
        b.AddCylinderBetween(matGrille, {px, py, pz + 0.036f}, {px, py, pz + 0.050f}, rad * 0.78f, rad * 0.78f, 10);
    };
    const float exY = gc + 0.115f;
    if (d.exhaust == ExhaustStyle::QuadSport)
    {
        for (int sx = -1; sx <= 1; sx += 2)
        {
            addPipe(sx * (hW * 0.56f), exY, hL + 0.008f, 0.044f);
            addPipe(sx * (hW * 0.56f - 0.105f), exY, hL + 0.008f, 0.044f);
        }
    }
    else if (d.exhaust == ExhaustStyle::DualOval)
    {
        for (int sx = -1; sx <= 1; sx += 2)
            addPipe(sx * (hW * 0.58f), exY, hL + 0.008f, 0.062f);
    }
    else if (d.exhaust == ExhaustStyle::CenterTwin)
    {
        addPipe(-0.075f, exY + 0.04f, hL + 0.012f, 0.052f);
        addPipe( 0.075f, exY + 0.04f, hL + 0.012f, 0.052f);
    }
    else // SideQuadG63
    {
        for (int sx = -1; sx <= 1; sx += 2)
        {
            const float fx = static_cast<float>(sx);
            b.AddCylinderBetween(matChrome, {fx * (hW - 0.02f), gc + 0.04f, rAxZ - wr - 0.24f},
                                 {fx * (hW + 0.05f), gc + 0.04f, rAxZ - wr - 0.24f}, 0.038f, 0.038f, 10);
            b.AddCylinderBetween(matChrome, {fx * (hW - 0.02f), gc + 0.04f, rAxZ - wr - 0.34f},
                                 {fx * (hW + 0.05f), gc + 0.04f, rAxZ - wr - 0.34f}, 0.038f, 0.038f, 10);
        }
    }

    // 11. Authentic Algerian Wilaya 16 License Plates (White Front, Golden-Yellow Rear!)
    const float plateFY = (d.style == UltraCarStyle::BmwG82) ? (gc + 0.20f) : (gc + 0.16f);
    b.AddBox(matTrim,   {0.0f, plateFY, fZ - 0.022f}, {0.47f, 0.115f, 0.014f});
    b.AddBox(matPlateF, {0.0f, plateFY, fZ - 0.030f}, {0.44f, 0.095f, 0.008f});
    const float plateRY = d.hasRoofRackOrSpare ? (gc + 0.34f) : (tlY - 0.17f);
    b.AddBox(matTrim,   {0.0f, plateRY, rZ + 0.002f}, {0.47f, 0.115f, 0.014f});
    b.AddBox(matPlateR, {0.0f, plateRY, rZ + 0.010f}, {0.44f, 0.095f, 0.008f});
    // Tiny dark numeric bar impression on plate so it reads like a crisp real Wilaya 16 tag!
    b.AddBox(matGrille, {0.0f, plateFY, fZ - 0.035f}, {0.34f, 0.028f, 0.004f});
    b.AddBox(matGrille, {0.0f, plateRY, rZ + 0.015f}, {0.34f, 0.028f, 0.004f});

    // 12. 4 Deep Concave Multi-Spoke Forged Wheels with Brake Rotors & Painted Calipers!
    if (includeWheels)
    {
        AddConcaveForgedWheel(b, matTire, matRim, matRimDark, matDisc, matCalip, matChrome,
                              {-wTrackX, wr, fAxZ}, wr, wWidth, false, d.rim);
        AddConcaveForgedWheel(b, matTire, matRim, matRimDark, matDisc, matCalip, matChrome,
                              { wTrackX, wr, fAxZ}, wr, wWidth, true,  d.rim);
        AddConcaveForgedWheel(b, matTire, matRim, matRimDark, matDisc, matCalip, matChrome,
                              {-wTrackX, wr, rAxZ}, wr, wWidth * 1.08f, false, d.rim);
        AddConcaveForgedWheel(b, matTire, matRim, matRimDark, matDisc, matCalip, matChrome,
                              { wTrackX, wr, rAxZ}, wr, wWidth * 1.08f, true,  d.rim);
    }

    return m;
}

// Standalone wheel mesh helper for LIVE spinning & steering wheels on driven UltraCars!
inline SceneModel BuildUltraCarSingleWheel(const UltraCarDef& d, bool isRight, bool isRear)
{
    SceneModel m;
    m.name = std::string("UltraCarWheel_") + d.slug;
    MeshBuilder b(m);
    const std::string p = std::string("UltraCar_") + d.slug;
    const int matTire    = m.AddMaterial({p + "_Tire",    ColorRGBA::FromSRGB8(18, 20, 23), 0.0f, 0.86f});
    const int matRim     = m.AddMaterial({p + "_Rim",     ColorRGBA::FromSRGB8(d.rimR, d.rimG, d.rimB), 0.88f, 0.18f});
    const int matRimDark = m.AddMaterial({p + "_RimIn",   ColorRGBA::FromSRGB8(12, 14, 17), 0.25f, 0.65f});
    const int matDisc    = m.AddMaterial({p + "_Disc",    ColorRGBA::FromSRGB8(162, 168, 176), 0.85f, 0.30f});
    const int matCalip   = m.AddMaterial({p + "_Caliper", ColorRGBA::FromSRGB8(d.calipR, d.calipG, d.calipB), 0.42f, 0.24f});
    const int matChrome  = m.AddMaterial({p + "_Chrome",  ColorRGBA::FromSRGB8(222, 228, 236), 0.92f, 0.14f});
    const float wWidth   = (d.style == UltraCarStyle::SupercarMid ? 0.30f : (d.isBoxySuv ? 0.31f : 0.27f)) * (isRear ? 1.08f : 1.0f);
    AddConcaveForgedWheel(b, matTire, matRim, matRimDark, matDisc, matCalip, matChrome,
                          {0.0f, 0.0f, 0.0f}, d.wheelRadiusM, wWidth, isRight, d.rim);
    return m;
}

} // namespace ElBahdja::AssetForge
