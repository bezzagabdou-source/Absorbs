#pragma once

#include "MeshBuilder.h"
#include "AlgiersWorldData.h"
#include "VehicleSpecs.h"
#include <cmath>
#include <vector>

namespace ElBahdja::AssetForge
{

// ============================================================================
// 1. MAQAM ECHAHID (مقام الشهيد) — Museum-Grade Authentic 92m Algiers Monument (1982)
//    Faithfully sculpted from real Riadh El Feth photographs (Bachir Yelles / Lavalin / Konieczny):
//    - 3 MASSIVE broad sweeping concave folded-wing concrete palm leaves (92m tall, 120 deg)
//    - Twin sky-lit arched portal cutouts at the base of each fin flanking a central spine pier
//    - Bold horizontal slipform cast-concrete lift joint bands + warm golden travertine tone
//    - Fins merge tightly at 47m and soar cleanly to beveled double-crest 92m wing tips
//    - Authentic central carved Mashrabiya vertical shaft (47-65m), 3-bay Moorish arched gallery
//      balcony (65-69m), ribbed cupola dome (69-74.5m) & cross-braced summit lattice mast (74.5-93m)
//    - 3 multi-part patinated bronze soldier statues on carved granite pedestals
//    - Dark slate-granite esplanade + lush terraced lawn + 3 wide 16-step staircases + 12 Algerian flags
//    - 12-pointed brushed-brass Eternal Flame sanctuary + 40 bronze architectural uplight pods
// ============================================================================
inline SceneModel BuildMaqamEchahid()
{
    SceneModel m;
    m.name = "MaqamEchahid";
    MeshBuilder b(m);

    // Rich sun-baked warm golden travertine & dark granite palette (ZERO blinding white!)
    const int matTravOuter    = m.AddMaterial({"Maqam_WarmConcrete",     ColorRGBA::FromSRGB8(204, 180, 138), 0.0f, 0.74f});
    const int matTravInner    = m.AddMaterial({"Maqam_ConcreteVault",    ColorRGBA::FromSRGB8(168, 146, 108), 0.0f, 0.80f});
    const int matTravSeam     = m.AddMaterial({"Maqam_ConcreteFlute",    ColorRGBA::FromSRGB8(116, 98, 72),   0.0f, 0.88f});
    const int matGraniteDark  = m.AddMaterial({"Plaza_SlateGranite",     ColorRGBA::FromSRGB8(102, 104, 102), 0.0f, 0.68f});
    const int matGraniteWarm  = m.AddMaterial({"Plaza_OchreGranite",     ColorRGBA::FromSRGB8(138, 124, 102), 0.0f, 0.64f});
    const int matLawn         = m.AddMaterial({"Maqam_TerraceLawn",      ColorRGBA::FromSRGB8(38, 108, 44),   0.0f, 0.90f});
    const int matTurretStone  = m.AddMaterial({"Turret_CarvedLimestone", ColorRGBA::FromSRGB8(212, 190, 150), 0.0f, 0.64f});
    const int matMashrabiya   = m.AddMaterial({"Turret_Mashrabiya",      ColorRGBA::FromSRGB8(192, 166, 122), 0.0f, 0.72f});
    const int matZelligeTurq  = m.AddMaterial({"Turret_ZelligeTeal",     ColorRGBA::FromSRGB8(12, 118, 124),  0.12f, 0.28f});
    const int matBronze       = m.AddMaterial({"Statue_AgedBronze",      ColorRGBA::FromSRGB8(52, 58, 46),    0.84f, 0.34f});
    const int matSteelMast    = m.AddMaterial({"Mast_LatticeSteel",      ColorRGBA::FromSRGB8(84, 88, 92),    0.82f, 0.38f});
    const int matGoldBrass    = m.AddMaterial({"Finial_PolishedBrass",   ColorRGBA::FromSRGB8(212, 166, 44),  0.94f, 0.20f});
    const int matFlameCore    = m.AddMaterial({"EternalFlame_Emissive",  ColorRGBA::FromSRGB8(255, 138, 18),  0.0f, 0.10f, {1.4f, 0.56f, 0.06f}});
    const int matBeaconRed    = m.AddMaterial({"Mast_BeaconRed",         ColorRGBA::FromSRGB8(240, 28, 28),   0.0f, 0.12f, {1.8f, 0.12f, 0.08f}});
    const int matDarkRecess   = m.AddMaterial({"Arch_DarkRecess",        ColorRGBA::FromSRGB8(26, 28, 34),    0.0f, 0.94f});
    const int matFlagGreen    = m.AddMaterial({"DZ_FlagGreen",           ColorRGBA::FromSRGB8(0, 118, 58),    0.0f, 0.72f, {0,0,0}, true});
    const int matFlagWhite    = m.AddMaterial({"DZ_FlagWhite",           ColorRGBA::FromSRGB8(218, 218, 212), 0.0f, 0.72f, {0,0,0}, true});
    const int matFlagRed      = m.AddMaterial({"DZ_FlagRed",             ColorRGBA::FromSRGB8(204, 18, 36),   0.0f, 0.65f, {0,0,0}, true});
    const int matUplight      = m.AddMaterial({"Maqam_UplightLED",       ColorRGBA::FromSRGB8(255, 224, 152), 0.0f, 0.15f, {0.9f, 0.72f, 0.32f}});

    // 1. Multi-tiered grand dark-granite & terraced green lawn esplanade podium (matches real Riadh El Feth!)
    b.AddCylinderY(matGraniteDark, {0, -1.2f, 0}, 43.0f, 42.2f, 1.2f, 24);
    b.AddCylinderY(matGraniteWarm, {0,  0.0f, 0}, 39.2f, 38.6f, 0.55f, 24);
    b.AddCylinderY(matLawn,        {0,  0.55f,0}, 36.8f, 31.8f, 2.05f, 24); // Sloped green lawn embankment!
    b.AddCylinderY(matGraniteWarm, {0,  2.45f,0}, 31.6f, 31.0f, 0.45f, 24);
    b.AddCylinderY(matGraniteDark, {0,  2.90f,0}, 28.8f, 28.5f, 0.35f, 24); // Main dark basalt sanctuary deck!

    // Radial decorative ochre granite sunburst bands on sanctuary deck
    for (int r = 0; r < 12; ++r)
    {
        const float ang = r * (Core::kTwoPi / 12.0f);
        b.AddBox(matGraniteWarm, {std::cos(ang) * 16.0f, 3.26f, std::sin(ang) * 16.0f}, {22.0f, 0.05f, 0.95f}, -ang);
    }

    // 3 Monumental 16-step grey granite staircases ascending the green embankment between the 3 palm fins
    for (int f = 0; f < 3; ++f)
    {
        const float sa = Core::DegToRad(f * 120.0f + 90.0f); // Facing directly +Z (South player spawn!), NW, NE!
        const Vec3 dir{std::cos(sa), 0, std::sin(sa)};
        const Vec3 tan{-std::sin(sa), 0, std::cos(sa)};
        const int steps = 14;
        for (int s = 0; s < steps; ++s)
        {
            const float u = static_cast<float>(s) / steps;
            const float dist = Core::Lerp(38.4f, 29.8f, u);
            const float sy = 0.55f + (s + 0.5f) * (2.68f / steps);
            b.AddBox((s % 2 == 0) ? matGraniteDark : matGraniteWarm,
                     dir * dist + Vec3{0, sy, 0}, {0.72f, (2.68f / steps) + 0.04f, 11.4f}, -sa);
        }
        // Stepped travertine stair cheek balustrade walls on both sides of every staircase
        for (int side = -1; side <= 1; side += 2)
        {
            b.AddBox(matTravInner, dir * 34.2f + tan * (side * 6.0f) + Vec3{0, 2.0f, 0}, {9.4f, 2.75f, 0.68f}, -sa);
            b.AddBox(matTravOuter, dir * 34.2f + tan * (side * 6.0f) + Vec3{0, 3.45f, 0},{9.6f, 0.22f, 0.86f}, -sa);
        }
    }

    // Low perimeter parapet bollards & 40 architectural bronze floodlights ringing the monument
    for (int i = 0; i < 36; ++i)
    {
        const float ang = i * (Core::kTwoPi / 36.0f);
        const float deg = std::fmod(i * 10.0f, 120.0f);
        // Leave openings for the 3 monumental staircases
        if (std::abs(deg - 90.0f) < 13.0f) continue;
        const Vec3 bp{std::cos(ang) * 30.8f, 3.25f, std::sin(ang) * 30.8f};
        b.AddBox(matGraniteWarm, bp + Vec3{0, 0.42f, 0}, {0.42f, 0.84f, 0.42f}, -ang);
        b.AddBox(matBronze,      bp + Vec3{0, 0.90f, 0}, {0.48f, 0.14f, 0.48f}, -ang);
        // Floodlight pod angled inward toward palm fins
        const Vec3 fp{std::cos(ang) * 26.8f, 3.30f, std::sin(ang) * 26.8f};
        b.AddBox(matBronze,  fp, {0.55f, 0.34f, 0.45f}, -ang);
        b.AddBox(matUplight, fp + Vec3{0, 0.19f, 0}, {0.36f, 0.06f, 0.28f}, -ang);
    }

    // 12 Tall silver flagpoles ringing the lower esplanade flying authentic Algerian flags!
    for (int i = 0; i < 12; ++i)
    {
        const float ang = Core::DegToRad(i * 30.0f + 15.0f);
        const float deg = std::fmod(i * 30.0f + 15.0f, 120.0f);
        if (std::abs(deg - 90.0f) < 16.0f) continue;
        const Vec3 fp{std::cos(ang) * 40.4f, 0.0f, std::sin(ang) * 40.4f};
        b.AddCylinderY(matGraniteDark, fp, 0.34f, 0.26f, 0.65f, 8);
        b.AddCylinderY(matSteelMast,   fp + Vec3{0, 0.65f, 0}, 0.09f, 0.045f, 12.2f, 8);
        b.AddSphere(matGoldBrass,      fp + Vec3{0, 12.95f, 0}, 0.14f, 0.14f, 0.14f, 6, 8);
        // Waving Algerian flag (Green hoist, off-white fly, crisp red crescent & star in center!)
        const float fYaw = -ang + 0.45f;
        const Vec3 fDir{std::cos(-fYaw), 0, std::sin(-fYaw)};
        b.AddBox(matFlagGreen, fp + Vec3{0, 11.75f, 0} + fDir * 0.72f, {1.38f, 1.72f, 0.05f}, fYaw);
        b.AddBox(matFlagWhite, fp + Vec3{0, 11.75f, 0} + fDir * 2.10f, {1.38f, 1.72f, 0.05f}, fYaw);
        b.AddBox(matFlagRed,   fp + Vec3{0, 11.75f, 0} + fDir * 1.40f, {0.58f, 0.62f, 0.08f}, fYaw);
    }

    // 2. Central Eternal Flame Sanctuary (الشعلة الأبدية) directly beneath the 47m vault!
    b.AddCylinderY(matDarkRecess,  {0, 3.25f, 0}, 6.4f, 5.9f, 0.45f, 24);
    b.AddCylinderY(matGraniteWarm, {0, 3.70f, 0}, 5.2f, 4.7f, 0.42f, 24);
    // 12-pointed brushed-brass Algerian starburst ring
    for (int s = 0; s < 12; ++s)
    {
        const float a = s * (Core::kTwoPi / 12.0f);
        b.AddBox(matGoldBrass, {std::cos(a) * 2.95f, 4.16f, std::sin(a) * 2.95f}, {2.65f, 0.16f, 0.44f}, -a);
    }
    b.AddCylinderY(matGoldBrass, {0, 4.12f, 0}, 2.5f, 2.0f, 0.42f, 24);
    b.AddCylinderY(matBronze,    {0, 4.54f, 0}, 1.35f, 1.05f, 0.72f, 16);
    // Multi-layered glowing sculpted eternal flame tongues
    b.AddCylinderY(matFlameCore, { 0.0f,  5.20f,  0.0f},  0.88f, 0.04f, 2.95f, 12);
    b.AddCylinderY(matFlameCore, { 0.34f, 5.20f,  0.16f}, 0.44f, 0.02f, 2.05f, 10);
    b.AddCylinderY(matFlameCore, {-0.30f, 5.20f, -0.24f}, 0.40f, 0.02f, 1.85f, 10);

    // 3. THREE MASSIVE BROAD CONCAVE FOLDED-WING CONCRETE PALM LEAVES (92.0 m, 120 deg apart!)
    //    Verified CCW outward winding: outer-left -> mid-left -> inner-left -> inner-right -> mid-right -> outer-right!
    constexpr int numFins = 3;
    constexpr int stacks  = 44;
    for (int f = 0; f < numFins; ++f)
    {
        // f=0 North (-90 deg), f=1 SE (+30 deg), f=2 SW (+150 deg) -> symmetric iconic postcard framing from South (+Z)!
        const float angle = Core::DegToRad(f * 120.0f - 90.0f);
        const float ca = std::cos(angle);
        const float sa = std::sin(angle);
        const Vec3 radDir{ca, 0.0f, sa};
        const Vec3 tanDir{-sa, 0.0f, ca};

        std::vector<std::vector<Vec3>> outerWingRings;
        std::vector<std::vector<Vec3>> spineRings;
        outerWingRings.reserve(stacks + 1);
        spineRings.reserve(stacks + 1);

        // Twin sweeping arched flank wings start cleanly at y = 3.1m with REAL arched portal openings (y=3..11m)!
        for (int s = 0; s <= stacks; ++s)
        {
            const float t = static_cast<float>(s) / stacks; // 0 = base (3.0m), 1 = 92.0m apex!
            const float y = 3.0f + t * 89.0f;

            // Real sweeping hyperbolic curve from Photo #1 & #2:
            // Starts VERY broad & wide out at r=29m, sweeps gracefully inward to touch firmly at r=4.1m around y=47m (t=0.50),
            // rises sharply and powerfully as broad concave shields to 92.0m with slight proud outward flare at top!
            float outerR = 0.0f;
            float innerR = 0.0f;
            float wingHalfW = 0.0f;
            if (t <= 0.50f)
            {
                const float u = t / 0.50f;
                outerR    = 10.6f + 22.8f * std::pow(1.0f - u, 2.05f);
                innerR    =  2.55f + 15.6f * std::pow(1.0f - u, 1.82f);
                wingHalfW = Core::Lerp(8.2f, 4.7f, std::pow(u, 0.80f));
            }
            else
            {
                const float u = (t - 0.50f) / 0.50f;
                // Broad solid vertical wing chord sweeping smoothly upward to the iconic sharp pointed crown!
                outerR    = Core::Lerp(10.6f, 10.2f, std::pow(u, 0.70f)) + 0.85f * u * u;
                innerR    = Core::Lerp( 2.55f, 3.85f, std::pow(u, 1.45f));
                wingHalfW = Core::Lerp( 4.7f,  2.10f, std::pow(u, 0.88f));
            }

            // Iconic Maqam Echahid angled beveled crown silhouette at top of each palm leaf:
            // Inner pointed blade tip peaks at 92m, outer wing shoulder sweeps elegantly lower (~86m)!
            const float outerDrop = (t > 0.86f) ? (t - 0.86f) * 44.0f : 0.0f;
            const float midDrop   = (t > 0.89f) ? (t - 0.89f) * 18.0f : 0.0f;
            const float thick     = Core::Lerp(2.15f, 0.82f, std::pow(t, 0.65f));
            const float midR      = Core::Lerp(innerR, outerR, 0.52f);

            // Folded concave V-wing profile (8 points around cross-section, strictly CCW outward!)
            const float rEdge = outerR - thick * 0.45f;
            const float yIn   = y;
            const float yMid  = y - midDrop;
            const float yOut  = y - outerDrop;
            std::vector<Vec3> ring = {
                radDir * outerR + tanDir * (-wingHalfW * 0.34f) + Vec3{0, yOut, 0}, // 0: outer-left spine
                radDir * rEdge  + tanDir * (-wingHalfW)         + Vec3{0, yMid, 0}, // 1: far left wing edge
                radDir * (midR - thick * 0.65f) + tanDir * (-wingHalfW * 0.76f) + Vec3{0, yMid, 0}, // 2: inner concave left
                radDir * innerR + tanDir * (-thick * 0.48f)     + Vec3{0, yIn,  0}, // 3: inner-left blade edge
                radDir * innerR + tanDir * ( thick * 0.48f)     + Vec3{0, yIn,  0}, // 4: inner-right blade edge
                radDir * (midR - thick * 0.65f) + tanDir * ( wingHalfW * 0.76f) + Vec3{0, yMid, 0}, // 5: inner concave right
                radDir * rEdge  + tanDir * ( wingHalfW)         + Vec3{0, yMid, 0}, // 6: far right wing edge
                radDir * outerR + tanDir * ( wingHalfW * 0.34f) + Vec3{0, yOut, 0}, // 7: outer-right spine
            };
            outerWingRings.push_back(std::move(ring));

            // Prominent central vertical spine pier running up the concave underside (visible clearly in Photo #2!)
            const float spW = Core::Lerp(1.85f, 0.62f, std::pow(t, 0.72f));
            const float spOut = midR + thick * 0.35f;
            const float spIn  = innerR - Core::Lerp(0.85f, 0.25f, t);
            spineRings.push_back({
                radDir * spOut + tanDir * (-spW) + Vec3{0, yMid, 0},
                radDir * spIn  + tanDir * (-spW * 0.78f) + Vec3{0, yIn, 0},
                radDir * spIn  + tanDir * ( spW * 0.78f) + Vec3{0, yIn, 0},
                radDir * spOut + tanDir * ( spW) + Vec3{0, yMid, 0},
            });

            // Flush subtle horizontal Lavalin slipform cast-concrete lift seam bands (smooth silhouette!)
            if (s >= 2 && s <= stacks - 3 && (s % 4 == 0))
            {
                b.AddBox(matTravSeam,
                         radDir * (Core::Lerp(innerR, outerR, 0.52f)) + Vec3{0, yMid, 0},
                         {(outerR - innerR) * 0.82f, 0.14f, wingHalfW * 1.48f}, -angle);
            }
        }
        b.AddClosedLoft(matTravOuter, outerWingRings, true);
        b.AddClosedLoft(matTravInner, spineRings, true);

        // Twin dark-recessed arched ground portal frames at the base of each palm leaf (matching Photo #1 & #2!)
        for (int side = -1; side <= 1; side += 2)
        {
            const Vec3 archP = radDir * 22.8f + tanDir * (side * 4.4f) + Vec3{0, 6.2f, 0};
            b.AddBox(matDarkRecess, archP, {7.6f, 6.0f, 3.3f}, -angle);
            // Outer sweeping arch heel buttress leg framing the portal
            const Vec3 legP = radDir * 27.6f + tanDir * (side * 6.5f) + Vec3{0, 5.8f, 0};
            b.AddBox(matTravOuter, legP, {4.8f, 6.2f, 1.95f}, -angle);
        }

        // Sharp vertical bronze/dark highlight channel down the very edge of each outer heel
        const Vec3 heelP = radDir * 29.8f + Vec3{0, 5.2f, 0};
        b.AddBox(matTravSeam, heelP, {1.4f, 4.8f, 2.2f}, -angle);

        // Heroic 7.5m Marian Konieczny Patinated Bronze Soldier Statue at the foot of each palm leaf!
        const Vec3 baseP = radDir * 29.5f;
        // Stepped granite pedestal + bronze inscription relief plaque
        b.AddBox(matGraniteDark, baseP + Vec3{0, 3.65f, 0}, {4.4f, 0.9f, 4.4f}, -angle);
        b.AddBox(matGraniteWarm, baseP + Vec3{0, 5.15f, 0}, {3.6f, 2.2f, 3.6f}, -angle);
        b.AddBox(matBronze,      baseP + radDir * 1.84f + Vec3{0, 5.15f, 0}, {0.10f, 1.15f, 2.2f}, -angle);
        // Sculpted heroic oxidized-bronze soldier figure (boots, legs, draped djellaba/cloak, torso, arms, head, headgear, rifle!)
        const float sy = 6.25f;
        b.AddBox(matBronze, baseP + tanDir * (-0.36f) + Vec3{0, sy + 1.15f, 0}, {0.58f, 2.3f, 0.50f}, -angle);
        b.AddBox(matBronze, baseP + tanDir * ( 0.36f) + Vec3{0, sy + 1.15f, 0}, {0.58f, 2.3f, 0.50f}, -angle);
        // Broad torso & belted tunic
        b.AddBox(matBronze, baseP + Vec3{0, sy + 3.05f, 0}, {1.02f, 1.95f, 1.56f}, -angle);
        // Sweeping draped resistance cloak behind shoulders
        b.AddBox(matBronze, baseP - radDir * 0.42f + Vec3{0, sy + 2.35f, 0}, {0.42f, 3.1f, 1.65f}, -angle);
        // Bent heroic arms gripping diagonal rifle across chest
        b.AddCylinderBetween(matBronze,
            baseP + tanDir * 0.84f + Vec3{0, sy + 3.75f, 0},
            baseP + radDir * 0.62f + tanDir * 0.42f + Vec3{0, sy + 2.85f, 0}, 0.24f, 0.19f, 8);
        b.AddCylinderBetween(matBronze,
            baseP - tanDir * 0.84f + Vec3{0, sy + 3.75f, 0},
            baseP + radDir * 0.58f - tanDir * 0.22f + Vec3{0, sy + 3.25f, 0}, 0.24f, 0.19f, 8);
        // Diagonal rifle with bayonet pointing proudly skyward
        b.AddCylinderBetween(matBronze,
            baseP + radDir * 0.68f + tanDir * 0.72f + Vec3{0, sy + 1.85f, 0},
            baseP + radDir * 0.75f - tanDir * 0.55f + Vec3{0, sy + 5.75f, 0}, 0.11f, 0.06f, 8);
        // Neck, sculpted head & distinct historical headgear (f=0 resistance turban, f=1 1954 ALN kepi, f=2 ANP helmet)
        b.AddCylinderY(matBronze, baseP + Vec3{0, sy + 4.02f, 0}, 0.24f, 0.22f, 0.35f, 8);
        b.AddSphere(matBronze, baseP + Vec3{0, sy + 4.65f, 0}, 0.40f, 0.46f, 0.38f, 8, 12);
        if (f == 0)
            b.AddSphere(matBronze, baseP + Vec3{0, sy + 4.98f, 0}, 0.48f, 0.30f, 0.48f, 6, 12); // Resistance turban
        else if (f == 1)
            b.AddCylinderY(matBronze, baseP + Vec3{0, sy + 4.92f, 0}, 0.42f, 0.44f, 0.36f, 10); // 1954 ALN casquette
        else
            b.AddSphere(matBronze, baseP + Vec3{0, sy + 4.88f, 0}, 0.46f, 0.32f, 0.48f, 6, 12); // ANP steel helmet
    }

    // 4. AUTHENTIC CENTRAL ISLAMIC TURRET (46.5m -> 74.5m) EXACTLY MATCHING REAL PHOTO #1 & #2!
    //    Sculpted warm fluted corbel vault apex nestled seamlessly between the 3 joining wings!
    b.AddCylinderY(matTravSeam,    {0, 42.8f, 0}, 1.4f, 3.85f, 3.8f, 12);
    b.AddCylinderY(matTravInner,   {0, 46.4f, 0}, 3.85f, 4.45f, 2.7f, 12);
    //    Tall vertical carved geometric Mashrabiya lattice shaft nestled tightly between the 3 fins (49m -> 65m!)
    b.AddCylinderY(matMashrabiya,  {0, 49.0f, 0}, 4.35f, 4.35f, 16.0f, 12);
    //    6 crisp vertical travertine corner framing pilasters on the shaft
    for (int p = 0; p < 6; ++p)
    {
        const float pa = Core::DegToRad(p * 60.0f);
        b.AddBox(matTurretStone, {std::cos(pa) * 4.35f, 57.0f, std::sin(pa) * 4.35f}, {0.62f, 16.4f, 0.82f}, -pa);
    }
    //    Iconic overhanging 3-bay arched Moorish gallery window balcony (65m -> 69.2m!)
    b.AddCylinderY(matTravSeam,    {0, 64.8f, 0}, 4.65f, 5.25f, 0.65f, 12);
    b.AddCylinderY(matTurretStone, {0, 65.4f, 0}, 5.15f, 5.15f, 3.6f, 12);
    for (int f = 0; f < 3; ++f)
    {
        const float fa = Core::DegToRad(f * 120.0f + 90.0f); // Directly visible between each pair of palm wings!
        const Vec3 fd{std::cos(fa), 0, std::sin(fa)};
        const Vec3 ft{-std::sin(fa), 0, std::cos(fa)};
        for (int w = -1; w <= 1; ++w)
        {
            // Deep dark horseshoe arched viewing window opening
            b.AddBox(matDarkRecess, fd * 5.02f + ft * (w * 1.15f) + Vec3{0, 67.2f, 0}, {0.58f, 2.35f, 0.78f}, -fa);
        }
    }
    b.AddCylinderY(matZelligeTurq, {0, 68.7f, 0}, 5.32f, 5.32f, 0.58f, 12);
    b.AddCylinderY(matTurretStone, {0, 69.25f,0}, 5.42f, 5.10f, 0.45f, 12);
    //    Smooth pointed Islamic cupola dome resting neatly inside the upper palm crown (69.7m -> 75.2m)
    b.AddRibbedDome(matTurretStone,{0, 69.6f, 0}, 4.85f, 5.6f, 12, 10);

    // 5. Authentic Algiers Maqam Echahid central cross-braced summit lattice spire mast (75.2m -> 93.2m!)
    b.AddCylinderY(matSteelMast, {0, 75.0f, 0}, 1.45f, 0.95f, 1.4f, 8);
    for (int c = 0; c < 4; ++c)
    {
        const float ca = c * Core::kHalfPi + 0.785f;
        const Vec3 pBot{std::cos(ca) * 0.92f, 76.2f, std::sin(ca) * 0.92f};
        const Vec3 pTop{std::cos(ca) * 0.34f, 91.6f, std::sin(ca) * 0.34f};
        b.AddCylinderBetween(matSteelMast, pBot, pTop, 0.11f, 0.06f, 6);
    }
    for (int t = 0; t < 6; ++t)
    {
        const float ty = 77.6f + t * 2.55f;
        const float tr = Core::Lerp(1.05f, 0.42f, t / 5.0f);
        b.AddCylinderY(matSteelMast, {0, ty, 0}, tr, tr, 0.18f, 8);
        if (t == 1 || t == 3)
        {
            b.AddSphere(matTurretStone, {tr + 0.35f, ty + 0.65f, 0}, 0.16f, 0.58f, 0.58f, 6, 10); // Microwave dish
        }
    }
    b.AddCylinderY(matGoldBrass, {0, 91.5f, 0}, 0.12f, 0.04f, 2.4f, 8);
    b.AddSphere(matBeaconRed,    {0, 93.9f, 0}, 0.24f, 0.24f, 0.24f, 6, 8);

    return m;
}

// ============================================================================
// 2. ALGIERS NEIGHBORHOOD MAGHREBI MOSQUE (مسجد جزائري أصيل — حجارة دافئة وزليج)
// ============================================================================
inline SceneModel BuildAlgiersMosque()
{
    SceneModel m;
    m.name = "AlgiersMosque";
    MeshBuilder b(m);

    // Rich warm sandstone-limestone & deep glazed Maghrebi ceramic (NO blinding white!)
    const int matWhite   = m.AddMaterial({"Mosque_Whitewash",    ColorRGBA::FromSRGB8(212, 198, 172), 0.0f, 0.72f});
    const int matCream   = m.AddMaterial({"Mosque_Limestone",    ColorRGBA::FromSRGB8(184, 166, 136), 0.0f, 0.76f});
    const int matZellige = m.AddMaterial({"Mosque_ZelligeTeal",  ColorRGBA::FromSRGB8(10, 128, 134),  0.12f, 0.24f});
    const int matEmerald = m.AddMaterial({"Mosque_TileEmerald",  ColorRGBA::FromSRGB8(8, 114, 62),    0.12f, 0.24f});
    const int matCobalt  = m.AddMaterial({"Mosque_TileCobalt",   ColorRGBA::FromSRGB8(16, 74, 176),   0.12f, 0.26f});
    const int matBrass   = m.AddMaterial({"Mosque_JamurBrass",   ColorRGBA::FromSRGB8(224, 176, 42),  0.94f, 0.18f});
    const int matWood    = m.AddMaterial({"Mosque_CedarDoor",    ColorRGBA::FromSRGB8(102, 56, 26),   0.05f, 0.58f});
    const int matRecess  = m.AddMaterial({"Mosque_ArchShadow",   ColorRGBA::FromSRGB8(26, 32, 42),    0.0f, 0.94f});

    // Raised stone plinth + 4 front entrance steps
    b.AddBox(matCream, {0, 0.4f, 0}, {22.0f, 0.8f, 20.0f});
    for (int s = 0; s < 4; ++s)
    {
        b.AddBox(matCream, {0, 0.1f + s * 0.2f, 10.6f - s * 0.35f}, {9.0f, 0.2f, 0.45f});
    }

    // Main prayer hall volume + lower zellige wainscot
    b.AddBox(matWhite,   {0, 5.2f, -1.0f}, {20.4f, 8.8f, 16.5f});
    b.AddBox(matZellige, {0, 1.55f,-1.0f}, {20.62f, 1.5f, 16.72f});
    b.AddBox(matZellige, {0, 8.85f,-1.0f}, {20.65f, 0.95f, 16.75f});
    b.AddBox(matEmerald, {0, 9.48f,-1.0f}, {20.72f, 0.28f, 16.82f});

    // Stepped Maghrebi merlon battlements (shurfat) along all 4 rooflines
    for (int i = -9; i <= 9; ++i)
    {
        b.AddBox(matCream, {i * 1.05f, 10.05f,  7.1f}, {0.62f, 0.85f, 0.38f});
        b.AddBox(matCream, {i * 1.05f, 10.05f, -9.1f}, {0.62f, 0.85f, 0.38f});
    }
    for (int i = -7; i <= 7; ++i)
    {
        b.AddBox(matCream, {-10.1f, 10.05f, -1.0f + i * 1.05f}, {0.38f, 0.85f, 0.62f});
        b.AddBox(matCream, { 10.1f, 10.05f, -1.0f + i * 1.05f}, {0.38f, 0.85f, 0.62f});
    }

    // Front horseshoe-arched Riwaq portico & carved cedar entrance door
    b.AddBox(matCream,  {0, 4.9f, 8.2f}, {11.6f, 1.4f, 2.4f});
    b.AddBox(matCobalt, {0, 5.5f, 9.42f}, {11.2f, 0.45f, 0.14f});
    for (int c = -2; c <= 2; ++c)
    {
        const float cx = c * 2.65f;
        b.AddCylinderY(matCream, {cx, 0.8f, 9.1f}, 0.28f, 0.25f, 3.6f, 12);
        b.AddBox(matCream, {cx, 4.45f, 9.1f}, {0.66f, 0.36f, 0.66f});
    }
    b.AddBox(matWood, {0, 2.75f, 7.28f}, {3.1f, 3.9f, 0.22f});
    b.AddSphere(matBrass, {-0.45f, 2.6f, 7.42f}, 0.14f, 0.14f, 0.08f, 6, 8);
    b.AddSphere(matBrass, { 0.45f, 2.6f, 7.42f}, 0.14f, 0.14f, 0.08f, 6, 8);

    // Recessed arched windows on BOTH sides AND rear qibla facade!
    for (int w = -2; w <= 2; ++w)
    {
        const float wz = -1.0f + w * 2.8f;
        b.AddBox(matRecess,  {-10.22f, 5.1f, wz}, {0.20f, 2.6f, 1.15f});
        b.AddBox(matRecess,  { 10.22f, 5.1f, wz}, {0.20f, 2.6f, 1.15f});
        b.AddBox(matZellige, {-10.20f, 6.55f, wz}, {0.24f, 0.42f, 1.42f});
        b.AddBox(matZellige, { 10.20f, 6.55f, wz}, {0.24f, 0.42f, 1.42f});
    }
    for (int w = -3; w <= 3; ++w)
    {
        const float wx = w * 2.65f;
        b.AddBox(matRecess,  {wx, 5.2f, -9.28f}, {1.15f, 2.7f, 0.20f});
        b.AddBox(matZellige, {wx, 6.7f, -9.26f}, {1.42f, 0.42f, 0.24f});
        if (std::abs(w) >= 2)
        {
            b.AddBox(matRecess,  {wx, 5.2f, 7.28f}, {1.10f, 2.4f, 0.20f});
            b.AddBox(matZellige, {wx, 6.55f,7.26f}, {1.36f, 0.38f, 0.24f});
        }
    }

    // Grand central octagonal drum with arched clerestory windows & ribbed emerald dome + 3-sphere brass jamour
    b.AddCylinderY(matCream,   {0, 9.6f, -1.0f}, 6.1f, 6.1f, 2.15f, 8);
    b.AddCylinderY(matZellige, {0, 11.45f, -1.0f}, 6.24f, 6.24f, 0.55f, 8);
    for (int f = 0; f < 8; ++f)
    {
        const float fa = f * (Core::kTwoPi / 8.0f);
        b.AddBox(matRecess, {std::sin(fa) * 5.82f, 10.65f, -1.0f + std::cos(fa) * 5.82f}, {0.95f, 1.15f, 0.28f}, fa);
        b.AddBox(matCobalt, {std::sin(fa) * 5.86f, 11.30f, -1.0f + std::cos(fa) * 5.86f}, {1.12f, 0.22f, 0.28f}, fa);
    }
    b.AddRibbedDome(matEmerald,{0, 11.8f, -1.0f}, 5.85f, 5.6f, 18, 14);
    b.AddCylinderY(matBrass,   {0, 17.3f, -1.0f}, 0.11f, 0.06f, 3.2f, 10);
    b.AddSphere(matBrass,      {0, 18.05f,-1.0f}, 0.42f, 0.38f, 0.42f, 8, 12);
    b.AddSphere(matBrass,      {0, 18.78f,-1.0f}, 0.31f, 0.28f, 0.31f, 8, 12);
    b.AddSphere(matBrass,      {0, 19.38f,-1.0f}, 0.21f, 0.20f, 0.21f, 8, 10);
    b.AddTorusX(matBrass,      {0, 20.15f,-1.0f}, 0.48f, 0.085f, 16, 6);
    // Warm amber courtyard arch lanterns flanking entrance stairs
    const int matLantern = m.AddMaterial({"Mosque_WarmLantern", ColorRGBA::FromSRGB8(255, 224, 152), 0.0f, 0.14f, {1.1f, 0.82f, 0.38f}});
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderY(matBrass,   {s * 3.6f, 0.8f, 9.5f}, 0.09f, 0.07f, 2.7f, 8);
        b.AddSphere(matLantern,    {s * 3.6f, 3.65f, 9.5f}, 0.24f, 0.30f, 0.24f, 8, 10);
        b.AddCylinderY(matBrass,   {s * 3.6f, 3.95f, 9.5f}, 0.26f, 0.04f, 0.24f, 8);
    }

    // 4 small flanking corner warm-stone domes with turquoise bands
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sz = -1; sz <= 1; sz += 2)
        {
            const Vec3 dc{sx * 7.2f, 9.6f, -1.0f + sz * 5.6f};
            b.AddCylinderY(matCream,   dc, 2.1f, 2.1f, 0.8f, 8);
            b.AddCylinderY(matZellige, dc + Vec3{0, 0.65f, 0}, 2.18f, 2.18f, 0.28f, 8);
            b.AddRibbedDome(matCream,  dc + Vec3{0, 0.85f, 0}, 2.0f, 1.9f, 12, 10);
            b.AddCylinderY(matBrass,   dc + Vec3{0, 2.75f, 0}, 0.05f, 0.03f, 0.9f, 6);
            b.AddSphere(matBrass,      dc + Vec3{0, 3.25f, 0}, 0.14f, 0.14f, 0.14f, 6, 8);
        }
    }

    // Iconic tall SQUARE Maghrebi Minaret (33m total height) + Adhan acoustic speaker horns!
    const Vec3 mPos{8.4f, 0.8f, 6.8f};
    b.AddBox(matWhite,   mPos + Vec3{0, 11.2f, 0}, {4.4f, 22.4f, 4.4f});
    b.AddBox(matCream,   mPos + Vec3{0, 11.0f, 0}, {4.54f, 13.5f, 3.1f});
    b.AddBox(matCream,   mPos + Vec3{0, 11.0f, 0}, {3.1f, 13.5f, 4.54f});
    b.AddBox(matZellige, mPos + Vec3{0, 20.6f, 0}, {4.68f, 2.1f, 4.68f});
    b.AddBox(matCobalt,  mPos + Vec3{0, 21.85f, 0},{4.80f, 0.55f, 4.80f});
    for (int side = 0; side < 4; ++side)
    {
        const float sa = side * Core::kHalfPi;
        const Vec3 dir{std::sin(sa), 0, std::cos(sa)};
        // Authentic minaret Adhan speaker horns mounted under balcony cornice
        b.AddCylinderBetween(matBrass, mPos + dir * 2.25f + Vec3{0, 22.4f, 0},
                             mPos + dir * 2.78f + Vec3{0, 22.25f, 0}, 0.08f, 0.24f, 8);
    }
    for (int side = 0; side < 4; ++side)
    {
        const float ang = side * Core::kHalfPi;
        const Vec3 dir{std::sin(ang), 0, std::cos(ang)};
        const Vec3 tan{std::cos(ang), 0, -std::sin(ang)};
        b.AddBox(matRecess, mPos + Vec3{0, 14.5f, 0} + dir * 2.29f - tan * 0.55f, {0.65f, 2.0f, 0.16f}, ang);
        b.AddBox(matRecess, mPos + Vec3{0, 14.5f, 0} + dir * 2.29f + tan * 0.55f, {0.65f, 2.0f, 0.16f}, ang);
        b.AddBox(matRecess, mPos + Vec3{0, 8.6f,  0} + dir * 2.29f, {0.72f, 1.8f, 0.16f}, ang);
    }
    b.AddBox(matCream,   mPos + Vec3{0, 22.9f, 0}, {5.1f, 1.3f, 5.1f});
    b.AddBox(matWhite,   mPos + Vec3{0, 25.8f, 0}, {2.6f, 4.6f, 2.6f});
    b.AddBox(matZellige, mPos + Vec3{0, 27.6f, 0}, {2.76f, 0.85f, 2.76f});
    b.AddRibbedDome(matEmerald, mPos + Vec3{0, 28.1f, 0}, 1.45f, 2.0f, 10, 8);
    b.AddCylinderY(matBrass, mPos + Vec3{0, 30.0f, 0}, 0.08f, 0.04f, 3.0f, 8);
    b.AddSphere(matBrass, mPos + Vec3{0, 30.9f, 0}, 0.34f, 0.32f, 0.34f, 8, 10);
    b.AddSphere(matBrass, mPos + Vec3{0, 31.6f, 0}, 0.25f, 0.24f, 0.25f, 8, 10);
    b.AddSphere(matBrass, mPos + Vec3{0, 32.15f, 0},0.18f, 0.17f, 0.18f, 8, 10);

    return m;
}

// ============================================================================
// 3. KETCHAOUA LANDMARK MOSQUE (جامع كتشاوة — 23-step stair + twin octagonal minarets)
// ============================================================================
inline SceneModel BuildKetchaouaMosque()
{
    SceneModel m;
    m.name = "KetchaouaMosque";
    MeshBuilder b(m);

    const int matStone  = m.AddMaterial({"Ketch_WarmStone",   ColorRGBA::FromSRGB8(188, 168, 136), 0.0f, 0.68f});
    const int matWhite  = m.AddMaterial({"Ketch_WhiteStucco", ColorRGBA::FromSRGB8(212, 198, 170), 0.0f, 0.72f});
    const int matMarble = m.AddMaterial({"Ketch_BlackMarble", ColorRGBA::FromSRGB8(36, 42, 48),    0.18f, 0.22f});
    const int matTile   = m.AddMaterial({"Ketch_Turquoise",   ColorRGBA::FromSRGB8(12, 122, 142),  0.14f, 0.24f});
    const int matBrass  = m.AddMaterial({"Ketch_GoldBrass",   ColorRGBA::FromSRGB8(224, 176, 44),  0.94f, 0.18f});
    const int matDark   = m.AddMaterial({"Ketch_ArchRecess",  ColorRGBA::FromSRGB8(24, 28, 36),    0.0f, 0.94f});

    b.AddBox(matStone, {0, 1.9f, 0}, {24.0f, 3.8f, 26.0f});
    for (int s = 0; s < 23; ++s)
    {
        const float y = (s + 0.5f) * (3.8f / 23.0f);
        const float z = 13.0f + (22 - s) * 0.34f;
        b.AddBox((s % 2 == 0) ? matStone : matMarble, {0, y, z}, {10.4f, 3.8f / 23.0f + 0.02f, 0.38f});
    }
    b.AddBox(matWhite, {0, 10.2f, -1.5f}, {22.0f, 12.8f, 22.0f});
    b.AddBox(matTile,  {0, 15.6f, -1.5f}, {22.3f, 0.95f, 22.3f});
    b.AddBox(matStone, {0, 5.0f,  -1.5f}, {22.24f, 2.2f, 22.24f});

    // Side & rear arched windows so no side is ever blank!
    for (int w = -3; w <= 3; ++w)
    {
        const float o = w * 2.75f;
        b.AddBox(matDark, {-11.06f, 10.6f, -1.5f + o}, {0.22f, 3.6f, 1.25f});
        b.AddBox(matDark, { 11.06f, 10.6f, -1.5f + o}, {0.22f, 3.6f, 1.25f});
        b.AddBox(matDark, { o, 10.6f, -12.56f}, {1.25f, 3.6f, 0.22f});
        b.AddBox(matTile, {-11.04f, 12.6f, -1.5f + o}, {0.24f, 0.42f, 1.52f});
        b.AddBox(matTile, { 11.04f, 12.6f, -1.5f + o}, {0.24f, 0.42f, 1.52f});
        b.AddBox(matTile, { o, 12.6f, -12.54f}, {1.52f, 0.42f, 0.24f});
    }

    for (int i = 0; i < 4; ++i)
    {
        const float cx = -4.2f + i * 2.8f;
        b.AddCylinderY(matMarble, {cx, 3.8f, 11.4f}, 0.34f, 0.30f, 5.4f, 14);
        b.AddBox(matStone, {cx, 9.35f, 11.4f}, {0.82f, 0.44f, 0.82f});
    }
    b.AddBox(matStone, {0, 10.6f, 10.6f}, {11.8f, 2.2f, 2.8f});
    for (int a = -1; a <= 1; ++a)
    {
        b.AddBox(matDark, {a * 2.8f, 6.4f, 9.55f}, {1.9f, 4.6f, 0.35f});
    }

    for (int side = -1; side <= 1; side += 2)
    {
        const Vec3 mp{side * 8.4f, 3.8f, 9.2f};
        b.AddBox(matStone, mp + Vec3{0, 6.5f, 0}, {5.0f, 13.0f, 5.0f});
        b.AddCylinderY(matWhite, mp + Vec3{0, 13.0f, 0}, 2.45f, 2.35f, 11.0f, 8);
        b.AddCylinderY(matTile,  mp + Vec3{0, 22.8f, 0}, 2.58f, 2.58f, 1.1f, 8);
        b.AddCylinderY(matStone, mp + Vec3{0, 24.0f, 0}, 2.95f, 2.95f, 1.0f, 8);
        b.AddCylinderY(matWhite, mp + Vec3{0, 25.0f, 0}, 1.75f, 1.65f, 5.2f, 8);
        b.AddRibbedDome(matStone, mp + Vec3{0, 30.2f, 0}, 1.70f, 2.9f, 8, 8);
        b.AddCylinderY(matBrass, mp + Vec3{0, 33.1f, 0}, 0.09f, 0.04f, 3.4f, 8);
        b.AddSphere(matBrass, mp + Vec3{0, 34.4f, 0}, 0.34f, 0.34f, 0.34f, 6, 8);
    }

    b.AddCylinderY(matStone, {0, 16.6f, -2.5f}, 6.8f, 6.8f, 3.2f, 8);
    b.AddCylinderY(matTile,  {0, 19.3f, -2.5f}, 6.94f, 6.94f, 0.65f, 8);
    b.AddRibbedDome(matStone,{0, 19.8f, -2.5f}, 6.6f, 7.2f, 16, 12);
    b.AddCylinderY(matBrass, {0, 27.0f, -2.5f}, 0.12f, 0.05f, 3.8f, 8);
    b.AddSphere(matBrass, {0, 28.4f, -2.5f}, 0.42f, 0.42f, 0.42f, 8, 10);

    return m;
}

// ============================================================================
// 4. DJAMAA EL DJAZAIR SKYLINE LANDMARK (جامع الجزائر — 265m World's Tallest Minaret)
// ============================================================================
inline SceneModel BuildDjamaaElDjazair()
{
    SceneModel m;
    m.name = "DjamaaElDjazair";
    MeshBuilder b(m);

    const int matTravertine = m.AddMaterial({"Djamaa_Travertine",  ColorRGBA::FromSRGB8(204, 184, 148), 0.0f, 0.66f});
    const int matDuctal     = m.AddMaterial({"Djamaa_Mashrabiya",  ColorRGBA::FromSRGB8(190, 170, 134), 0.0f, 0.62f});
    const int matGlass      = m.AddMaterial({"Djamaa_SummitGlass", ColorRGBA::FromSRGB8(26, 132, 196),  0.30f, 0.08f, {0.08f, 0.28f, 0.44f}});
    const int matGold       = m.AddMaterial({"Djamaa_GoldSpire",   ColorRGBA::FromSRGB8(224, 178, 46),  0.95f, 0.16f});

    b.AddBox(matTravertine, {0, 22.5f, 0}, {145.0f, 45.0f, 145.0f});
    b.AddCylinderY(matDuctal, {0, 45.0f, 0}, 26.0f, 25.5f, 4.0f, 24);
    b.AddRibbedDome(matDuctal, {0, 48.0f, 0}, 25.0f, 22.0f, 24, 12);

    const Vec3 mp{-98.0f, 0.0f, 0.0f};
    b.AddBox(matTravertine, mp + Vec3{0, 118.0f, 0}, {26.8f, 236.0f, 26.8f});
    for (int tier = 0; tier < 5; ++tier)
    {
        const float ty = 38.0f + tier * 42.0f;
        b.AddBox(matGlass, mp + Vec3{0, ty, 0}, {27.2f, 8.5f, 20.0f});
        b.AddBox(matGlass, mp + Vec3{0, ty, 0}, {20.0f, 8.5f, 27.2f});
        b.AddBox(matDuctal, mp + Vec3{0, ty + 14.0f, 0}, {27.5f, 2.2f, 27.5f});
    }
    b.AddBox(matGlass,  mp + Vec3{0, 248.0f, 0}, {22.0f, 24.0f, 22.0f});
    b.AddBox(matDuctal, mp + Vec3{0, 262.0f, 0}, {24.0f, 6.0f, 24.0f});
    b.AddCylinderY(matGold, mp + Vec3{0, 265.0f, 0}, 0.55f, 0.15f, 14.0f, 8);
    return m;
}

// ============================================================================
// 5. ALGIERS HAUSSMANN / NEO-MOORISH BUILDING — FULL 4-SIDED ARCHITECTURE (ZERO BLANK WHITE WALLS!)
// ============================================================================
inline SceneModel BuildAlgiersHaussmannBuilding(bool withCafeGround = false)
{
    SceneModel m;
    m.name = withCafeGround ? "AlgiersCafeElBahdja" : "AlgiersHaussmannBuilding";
    MeshBuilder b(m);

    // Warm sun-baked Algiers sandstone-ochre stucco + deep sapphire cobalt shutters (ZERO flat white!)
    const int matPlaster  = m.AddMaterial({"Algiers_WhitePlaster",  ColorRGBA::FromSRGB8(212, 194, 164), 0.0f, 0.76f});
    const int matCream    = m.AddMaterial({"Algiers_WarmTrim",      ColorRGBA::FromSRGB8(176, 154, 122), 0.0f, 0.74f});
    const int matPlinth   = m.AddMaterial({"Algiers_StonePlinth",   ColorRGBA::FromSRGB8(118, 108, 94),  0.0f, 0.80f});
    const int matBlueShut = m.AddMaterial({"Algiers_CobaltShutter", ColorRGBA::FromSRGB8(12, 96, 186),   0.06f, 0.44f});
    const int matIron     = m.AddMaterial({"Algiers_BalconyIron",   ColorRGBA::FromSRGB8(18, 44, 88),    0.80f, 0.36f});
    const int matGlass    = m.AddMaterial({"Algiers_WindowGlass",   ColorRGBA::FromSRGB8(24, 52, 82),    0.28f, 0.10f});
    const int matACBody   = m.AddMaterial({"AC_UnitWhite",          ColorRGBA::FromSRGB8(188, 192, 196), 0.28f, 0.44f});
    const int matACFan    = m.AddMaterial({"AC_FanGrille",          ColorRGBA::FromSRGB8(28, 32, 38),    0.48f, 0.62f});
    const int matTerra    = m.AddMaterial({"Roof_Terracotta",       ColorRGBA::FromSRGB8(178, 72, 34),   0.0f, 0.72f});
    const int matAwningG  = m.AddMaterial({"Cafe_AwningEmerald",    ColorRGBA::FromSRGB8(0, 128, 64),    0.0f, 0.68f});
    const int matAwningW  = m.AddMaterial({"Cafe_AwningWhite",      ColorRGBA::FromSRGB8(224, 214, 194), 0.0f, 0.70f});
    const int matZellige  = m.AddMaterial({"Cafe_ZelligeBase",      ColorRGBA::FromSRGB8(12, 134, 140),  0.12f, 0.24f});
    const int matWoodDoor = m.AddMaterial({"Algiers_CedarDoor",     ColorRGBA::FromSRGB8(96, 54, 28),    0.05f, 0.60f});

    const float W = 15.0f, D = 12.0f;
    const int floors = 4;
    const float floorH = 3.5f;
    const float groundH = 4.1f;
    const float totalH = groundH + (floors - 1) * floorH;

    // Core facade block + heavy ground stone wainscot + horizontal floor stringcourses + terracotta roof cornice
    b.AddBox(matPlaster, {0, totalH * 0.5f, 0}, {W, totalH, D});
    b.AddBox(withCafeGround ? matZellige : matPlinth, {0, 0.90f, 0}, {W + 0.22f, 1.80f, D + 0.22f});
    b.AddBox(matCream, {0, groundH, 0}, {W + 0.44f, 0.36f, D + 0.44f});
    for (int f = 1; f < floors; ++f)
    {
        const float sy = groundH + f * floorH;
        b.AddBox(matCream, {0, sy, 0}, {W + 0.28f, 0.22f, D + 0.28f});
    }
    // Corner stone quoins / vertical pilasters wrapping all 4 building corners
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sz = -1; sz <= 1; sz += 2)
        {
            b.AddBox(matCream, {sx * (W * 0.5f - 0.15f), totalH * 0.5f, sz * (D * 0.5f - 0.15f)},
                     {0.72f, totalH, 0.72f});
            // Vertical dark zinc rainwater downpipe
            b.AddCylinderY(matIron, {sx * (W * 0.5f + 0.12f), 0.0f, sz * (D * 0.5f - 0.85f)},
                           0.07f, 0.07f, totalH, 6);
        }
    }
    // Terracotta cornice & stepped roof parapet + flat dark roof slab (no bright white roof!)
    b.AddBox(matTerra,   {0, totalH + 0.24f, 0}, {W + 0.78f, 0.48f, D + 0.78f});
    b.AddBox(matCream,   {0, totalH + 0.88f, 0}, {W + 0.18f, 0.86f, D + 0.18f});
    b.AddBox(matPlinth,  {0, totalH + 0.56f, 0}, {W - 0.4f, 0.18f, D - 0.4f});
    // Rooftop staircase access bulkhead
    b.AddBox(matCream,   {-3.2f, totalH + 2.0f, -2.0f}, {3.8f, 2.3f, 3.4f});
    b.AddBox(matTerra,   {-3.2f, totalH + 3.25f,-2.0f}, {4.2f, 0.26f, 3.8f});
    b.AddBox(matWoodDoor,{-3.2f, totalH + 1.85f,-0.24f},{1.05f, 1.95f, 0.12f});

    // Helper: Front (+Z) & Rear (-Z) full detailed facades (windows, shutters, balconies, AC units, lintels!)
    for (int zSign = -1; zSign <= 1; zSign += 2)
    {
        const float fz = zSign * (D * 0.5f);
        const float out = static_cast<float>(zSign);
        // Ground floor arched shopfronts & carved wooden entry door
        for (int col = -1; col <= 1; ++col)
        {
            const float cx = col * 4.4f;
            const bool isDoor = (zSign == -1 && col == 0);
            b.AddBox(isDoor ? matWoodDoor : matGlass, {cx, 1.95f, fz + out * 0.06f}, {2.95f, 3.2f, 0.16f});
            b.AddBox(matBlueShut, {cx - 1.66f, 1.95f, fz + out * 0.13f}, {0.42f, 3.2f, 0.16f});
            b.AddBox(matBlueShut, {cx + 1.66f, 1.95f, fz + out * 0.13f}, {0.42f, 3.2f, 0.16f});
            b.AddBox(matCream,    {cx, 3.68f, fz + out * 0.18f}, {3.85f, 0.32f, 0.24f});
        }
        // Upper floors on BOTH front and rear!
        for (int f = 1; f < floors; ++f)
        {
            const float fy = groundH + (f - 1) * floorH;
            for (int col = -2; col <= 2; ++col)
            {
                const float cx = col * 2.82f;
                b.AddBox(matGlass,    {cx, fy + 1.68f, fz + out * 0.05f}, {1.28f, 2.15f, 0.14f});
                b.AddBox(matCream,    {cx, fy + 2.88f, fz + out * 0.15f}, {2.12f, 0.22f, 0.22f}); // Window pediment lintel
                b.AddBox(matBlueShut, {cx - 0.88f, fy + 1.68f, fz + out * 0.12f}, {0.46f, 2.15f, 0.10f});
                b.AddBox(matBlueShut, {cx + 0.88f, fy + 1.68f, fz + out * 0.12f}, {0.46f, 2.15f, 0.10f});

                if ((col + f + (zSign > 0 ? 0 : 1)) % 2 == 0 || std::abs(col) == 2)
                {
                    b.AddBox(matCream, {cx, fy + 0.42f, fz + out * 0.62f}, {2.26f, 0.20f, 1.24f});
                    b.AddBox(matIron,  {cx, fy + 1.32f, fz + out * 1.18f}, {2.26f, 0.07f, 0.07f});
                    b.AddBox(matIron,  {cx - 1.10f, fy + 1.32f, fz + out * 0.62f}, {0.07f, 0.07f, 1.18f});
                    b.AddBox(matIron,  {cx + 1.10f, fy + 1.32f, fz + out * 0.62f}, {0.07f, 0.07f, 1.18f});
                    for (int r = -3; r <= 3; ++r)
                    {
                        b.AddBox(matIron, {cx + r * 0.32f, fy + 0.88f, fz + out * 1.18f}, {0.045f, 0.88f, 0.045f});
                    }
                }
                if ((col + f * 2 + (zSign > 0 ? 0 : 1)) % 3 == 0)
                {
                    const Vec3 acP{cx + 1.30f, fy + 0.92f, fz + out * 0.26f};
                    b.AddBox(matACBody, acP, {0.78f, 0.56f, 0.34f});
                    b.AddBox(matACFan,  acP + Vec3{-0.12f, 0.0f, out * 0.18f}, {0.38f, 0.38f, 0.04f});
                }
            }
        }
    }

    // LEFT (-X) & RIGHT (+X) FULL DETAILED SIDE FACADES (eliminates ALL blank side walls!)
    for (int xSign = -1; xSign <= 1; xSign += 2)
    {
        const float sx = xSign * (W * 0.5f);
        const float out = static_cast<float>(xSign);
        // Ground recessed arched bays (leave +X clean lower space slightly framed for crisp Algerian graffiti murals!)
        if (xSign == -1)
        {
            for (int col = -1; col <= 1; ++col)
            {
                const float cz = col * 3.4f;
                b.AddBox(matGlass,    {sx + out * 0.06f, 1.95f, cz}, {0.16f, 2.9f, 2.2f});
                b.AddBox(matBlueShut, {sx + out * 0.12f, 1.95f, cz - 1.28f}, {0.14f, 2.9f, 0.36f});
                b.AddBox(matBlueShut, {sx + out * 0.12f, 1.95f, cz + 1.28f}, {0.14f, 2.9f, 0.36f});
            }
        }
        else
        {
            // Dark framed mural border on +X lower wall ready for T_Algiers_GraffitiMural_D!
            b.AddBox(matPlinth, {sx + out * 0.04f, 2.35f, 0.0f}, {0.10f, 3.4f, 8.2f});
            b.AddBox(matZellige,{sx + out * 0.05f, 2.35f, 0.0f}, {0.11f, 3.0f, 7.6f});
        }
        for (int f = 1; f < floors; ++f)
        {
            const float fy = groundH + (f - 1) * floorH;
            for (int col = -1; col <= 1; ++col)
            {
                const float cz = col * 3.35f;
                b.AddBox(matGlass,    {sx + out * 0.05f, fy + 1.68f, cz}, {0.14f, 2.12f, 1.32f});
                b.AddBox(matCream,    {sx + out * 0.15f, fy + 2.86f, cz}, {0.22f, 0.22f, 2.15f});
                b.AddBox(matBlueShut, {sx + out * 0.12f, fy + 1.68f, cz - 0.88f}, {0.10f, 2.12f, 0.44f});
                b.AddBox(matBlueShut, {sx + out * 0.12f, fy + 1.68f, cz + 0.88f}, {0.10f, 2.12f, 0.44f});
                if (col == 0)
                {
                    b.AddBox(matCream, {sx + out * 0.56f, fy + 0.44f, cz}, {1.12f, 0.18f, 2.35f});
                    b.AddBox(matIron,  {sx + out * 1.06f, fy + 1.28f, cz}, {0.07f, 0.07f, 2.35f});
                    for (int r = -3; r <= 3; ++r)
                    {
                        b.AddBox(matIron, {sx + out * 1.06f, fy + 0.86f, cz + r * 0.34f}, {0.045f, 0.84f, 0.045f});
                    }
                }
            }
        }
    }

    if (withCafeGround)
    {
        for (int st = 0; st < 12; ++st)
        {
            const float sx = -6.05f + st * 1.1f;
            const int smat = (st % 2 == 0) ? matAwningG : matAwningW;
            b.AddBox(smat, {sx, 3.55f, D * 0.5f + 1.42f}, {1.1f, 0.09f, 2.85f}, 0.0f, Core::DegToRad(18.0f));
        }
        for (int t = -1; t <= 1; ++t)
        {
            const float tx = t * 3.4f;
            const float tz = D * 0.5f + 2.05f;
            b.AddCylinderY(matIron, {tx, 0.0f, tz}, 0.22f, 0.05f, 0.74f, 8);
            b.AddCylinderY(matAwningW, {tx, 0.74f, tz}, 0.46f, 0.46f, 0.06f, 12);
            b.AddBox(matBlueShut, {tx - 0.68f, 0.44f, tz}, {0.42f, 0.06f, 0.42f});
            b.AddBox(matBlueShut, {tx + 0.68f, 0.44f, tz}, {0.42f, 0.06f, 0.42f});
        }
    }

    // Rooftop Algerian satellite dishes ("paraboles") & blue water cistern tank
    for (int d = 0; d < 3; ++d)
    {
        const Vec3 dp{-4.2f + d * 4.0f, totalH + 1.1f, 2.4f - (d % 2) * 3.2f};
        b.AddCylinderY(matIron, dp, 0.06f, 0.05f, 1.15f, 6);
        b.AddSphere(matACBody, dp + Vec3{0.0f, 1.25f, 0.18f}, 0.62f, 0.56f, 0.16f, 6, 12);
    }
    b.AddCylinderY(matBlueShut, {4.6f, totalH + 1.0f, -3.4f}, 1.05f, 1.05f, 1.75f, 12);

    return m;
}

// ============================================================================
// 6. ALGIERS CASBAH TERRACED HOUSE — FULL 4-SIDED AUTHENTIC MASONRY
// ============================================================================
inline SceneModel BuildAlgiersCasbahHouse()
{
    SceneModel m;
    m.name = "AlgiersCasbahHouse";
    MeshBuilder b(m);

    const int matLime  = m.AddMaterial({"Casbah_LimeWhite",  ColorRGBA::FromSRGB8(206, 192, 166), 0.0f, 0.80f});
    const int matTrim  = m.AddMaterial({"Casbah_OchreTrim",  ColorRGBA::FromSRGB8(168, 148, 118), 0.0f, 0.82f});
    const int matBase  = m.AddMaterial({"Casbah_BlueWash",   ColorRGBA::FromSRGB8(38, 116, 178),  0.0f, 0.72f});
    const int matCedar = m.AddMaterial({"Casbah_CedarStrut", ColorRGBA::FromSRGB8(92, 54, 26),    0.0f, 0.82f});
    const int matDoor  = m.AddMaterial({"Casbah_TurqDoor",   ColorRGBA::FromSRGB8(14, 118, 156),  0.06f, 0.48f});
    const int matDark  = m.AddMaterial({"Casbah_WinDark",    ColorRGBA::FromSRGB8(26, 32, 40),    0.1f, 0.40f});
    const int matStone = m.AddMaterial({"Casbah_StepStone",  ColorRGBA::FromSRGB8(148, 138, 120), 0.0f, 0.84f});

    b.AddBox(matLime, {0, 1.9f, 0}, {9.4f, 3.8f, 9.6f});
    b.AddBox(matBase, {0, 0.72f,0}, {9.56f, 1.44f, 9.76f});
    b.AddBox(matLime, {0, 5.4f, 0.65f}, {9.6f, 3.3f, 11.0f});
    b.AddBox(matTrim, {0, 3.8f, 0.35f}, {9.75f, 0.24f, 10.6f});
    b.AddBox(matLime, {0, 8.6f, 0.95f}, {9.6f, 3.1f, 11.6f});
    b.AddBox(matTrim, {0, 7.05f,0.80f}, {9.75f, 0.24f, 11.4f});
    b.AddBox(matTrim, {0, 10.6f,0.95f}, {9.75f, 0.95f, 11.75f});

    // Diagonal cedar timber struts (khoukh / rondins de thuya)
    for (int i = -3; i <= 3; ++i)
    {
        const float x = i * 1.32f;
        b.AddCylinderBetween(matCedar, {x, 2.55f, 4.8f}, {x, 3.85f, 6.05f}, 0.09f, 0.08f, 8);
    }

    // Doors & turquoise-shuttered windows on ALL 4 sides + carved horseshoe surround & lanterns!
    const int matTerra  = m.AddMaterial({"Casbah_Terracotta", ColorRGBA::FromSRGB8(168, 86, 54),   0.0f, 0.78f});
    const int matIron   = m.AddMaterial({"Casbah_WroughtIron",ColorRGBA::FromSRGB8(28, 34, 42),    0.84f, 0.36f});
    const int matDish   = m.AddMaterial({"Casbah_SatDish",    ColorRGBA::FromSRGB8(212, 216, 222), 0.35f, 0.42f});
    const int matLamp   = m.AddMaterial({"Casbah_WarmLamp",   ColorRGBA::FromSRGB8(255, 222, 148), 0.0f, 0.14f, {1.05f, 0.78f, 0.34f}});
    const int matAC     = m.AddMaterial({"Casbah_ACUnit",     ColorRGBA::FromSRGB8(204, 206, 204), 0.25f, 0.56f});

    b.AddBox(matTrim, {-1.6f, 1.55f, 4.82f}, {2.25f, 2.95f, 0.24f}); // Carved limestone portal
    b.AddBox(matDoor, {-1.6f, 1.45f, 4.92f}, {1.65f, 2.55f, 0.18f});
    b.AddBox(matTerra,{-1.6f, 3.12f, 5.26f}, {2.45f, 0.16f, 0.85f}, 0, Core::DegToRad(22.0f)); // Glazed green/terra door awning
    b.AddBox(matIron, {-0.38f,2.65f, 5.05f}, {0.16f, 0.08f, 0.38f});
    b.AddSphere(matLamp,{-0.38f, 2.48f, 5.24f}, 0.13f, 0.18f, 0.13f, 6, 8); // Traditional Casbah street lamp
    b.AddBox(matDark, { 2.0f, 1.85f, 4.85f}, {0.95f, 1.15f, 0.14f});
    // Wrought-iron security bars on ground window
    for (int g = -2; g <= 2; ++g)
        b.AddCylinderY(matIron, {2.0f + g * 0.18f, 1.28f, 4.95f}, 0.02f, 0.02f, 1.15f, 6);
    // Upper recessed windows with open twin turquoise wooden shutters + wrought-iron flowerbox balcony!
    for (int s = -1; s <= 1; s += 2)
    {
        const float wx = s * 2.0f;
        b.AddBox(matDark, {wx, 5.6f, 6.18f}, {1.02f, 1.38f, 0.14f});
        b.AddBox(matDoor, {wx - 0.68f, 5.6f, 6.26f}, {0.42f, 1.38f, 0.08f});
        b.AddBox(matDoor, {wx + 0.68f, 5.6f, 6.26f}, {0.42f, 1.38f, 0.08f});
        b.AddBox(matTrim, {wx, 4.86f, 6.38f}, {1.65f, 0.14f, 0.48f});
        b.AddBox(matIron, {wx, 5.18f, 6.60f}, {1.62f, 0.05f, 0.05f});
    }
    b.AddBox(matDark, {0.0f, 8.7f, 6.78f}, {1.28f, 1.44f, 0.14f});
    b.AddBox(matDoor, {-0.84f, 8.7f, 6.86f}, {0.46f, 1.44f, 0.08f});
    b.AddBox(matDoor, { 0.84f, 8.7f, 6.86f}, {0.46f, 1.44f, 0.08f});
    // Authentic Algiers wall split-AC condenser unit & rooftop terracotta parapet cap + satellite dishes (paraboles!)
    b.AddBox(matAC,   {3.4f, 5.15f, 6.28f}, {0.82f, 0.54f, 0.34f});
    b.AddBox(matDark, {3.28f,5.15f, 6.46f}, {0.38f, 0.38f, 0.04f});
    b.AddBox(matTerra,{0.0f, 11.12f, 6.82f},{9.90f, 0.22f, 0.44f});
    b.AddCylinderY(matIron, {-2.6f, 10.9f, 2.2f}, 0.05f, 0.04f, 1.45f, 6);
    b.AddSphere(matDish,    {-2.6f, 12.15f, 2.0f}, 0.68f, 0.68f, 0.18f, 8, 12);
    b.AddCylinderY(matIron, { 2.8f, 10.9f, -1.6f}, 0.05f, 0.04f, 1.25f, 6);
    b.AddSphere(matDish,    { 2.8f, 11.95f, -1.8f}, 0.56f, 0.56f, 0.15f, 8, 12);
    // Rear (-Z) & Sides (-X, +X)
    for (int w = -1; w <= 1; w += 2)
    {
        b.AddBox(matDoor, {w * 2.3f, 5.6f, -4.88f}, {1.05f, 1.35f, 0.14f});
        b.AddBox(matDoor, {w * 2.3f, 8.7f, -4.88f}, {1.05f, 1.35f, 0.14f});
        b.AddBox(matDark, {w * 4.84f, 5.6f,  1.2f}, {0.14f, 1.35f, 1.05f});
        b.AddBox(matDoor, {w * 4.84f, 5.6f, -1.8f}, {0.14f, 1.35f, 1.05f});
        b.AddBox(matDark, {w * 4.84f, 8.7f,  2.2f}, {0.14f, 1.35f, 1.05f});
        b.AddBox(matDoor, {w * 4.84f, 8.7f, -1.6f}, {0.14f, 1.35f, 1.05f});
    }
    b.AddBox(matCedar, {0.0f, 1.55f, -4.86f}, {1.45f, 2.45f, 0.16f});

    // Adjacent stepped limestone Casbah alley steps (droudj)
    for (int s = 0; s < 10; ++s)
    {
        b.AddBox((s % 2 == 0) ? matStone : matTrim, {6.2f, 0.12f + s * 0.22f, 5.0f - s * 0.62f}, {3.0f, 0.24f, 0.66f});
    }
    return m;
}

// ============================================================================
// 7. HERO CHARACTER IN LACOSTE TRACKSUIT + LIT CIGARETTE & 3D SMOKE PUFFS
// ============================================================================
inline SceneModel BuildHeroLacoste()
{
    SceneModel m;
    m.name = "HeroLacoste";
    // Realistic Smooth-Shaded Anatomical Algerian Hero in Crisp Lacoste Tracksuit (ZERO Minecraft blocks!)
    MeshBuilder b(m);

    const int matSkin    = m.AddMaterial({"Hero_SkinMed",       ColorRGBA::FromSRGB8(208, 160, 124), 0.0f, 0.56f});
    const int matHair    = m.AddMaterial({"Hero_HairBeard",     ColorRGBA::FromSRGB8(22, 18, 16),    0.0f, 0.78f});
    const int matEyeW    = m.AddMaterial({"Hero_EyeWhite",      ColorRGBA::FromSRGB8(228, 226, 222), 0.0f, 0.18f});
    const int matLacG    = m.AddMaterial({"Lacoste_Emerald",    ColorRGBA::FromSRGB8(0, 122, 68),    0.0f, 0.68f});
    const int matLacW    = m.AddMaterial({"Lacoste_CrispWhite", ColorRGBA::FromSRGB8(228, 232, 236), 0.0f, 0.66f});
    const int matLacNavy = m.AddMaterial({"Lacoste_NavyStripe", ColorRGBA::FromSRGB8(12, 34, 74),    0.0f, 0.70f});
    const int matCroc    = m.AddMaterial({"Lacoste_CrocBadge",  ColorRGBA::FromSRGB8(12, 192, 66),   0.08f, 0.40f});
    const int matZip     = m.AddMaterial({"Lacoste_MetalZip",   ColorRGBA::FromSRGB8(192, 198, 206), 0.88f, 0.24f});
    const int matShoe    = m.AddMaterial({"Sneaker_WhiteAir",   ColorRGBA::FromSRGB8(226, 230, 234), 0.05f, 0.34f});
    const int matSole    = m.AddMaterial({"Sneaker_AirSole",    ColorRGBA::FromSRGB8(26, 30, 38),    0.10f, 0.46f});
    const int matCap     = m.AddMaterial({"Hero_CapBlack",      ColorRGBA::FromSRGB8(18, 24, 34),    0.0f, 0.66f});
    const int matCig     = m.AddMaterial({"Cigarette_Paper",    ColorRGBA::FromSRGB8(232, 228, 218), 0.0f, 0.85f});
    const int matEmber   = m.AddMaterial({"Cigarette_Ember",    ColorRGBA::FromSRGB8(255, 86, 12),   0.0f, 0.12f, {1.2f, 0.32f, 0.02f}});
    const int matSmoke   = m.AddMaterial({"Cigarette_Smoke3D",  ColorRGBA::FromSRGB8(214, 224, 236, 140), 0.0f, 0.95f, {0,0,0}, false, true});

    // Sculpted athletic AirMax/TN sneakers + smooth anatomical tapered Lacoste jogger legs
    for (int s = -1; s <= 1; s += 2)
    {
        const float lx = s * 0.105f;
        // Curved sneaker midsole & toe dome
        b.AddSphere(matSole, {lx, 0.028f, -0.02f}, 0.056f, 0.028f, 0.142f, 8, 14);
        b.AddSphere(matShoe, {lx, 0.062f, -0.015f}, 0.053f, 0.044f, 0.132f, 8, 14);
        b.AddSphere(matShoe, {lx, 0.046f, -0.105f}, 0.046f, 0.028f, 0.048f, 6, 10);
        b.AddCylinderY(matLacW, {lx, 0.082f, 0.02f}, 0.044f, 0.048f, 0.055f, 12); // Ribbed ankle cuff
        // Calf & Thigh (smooth muscular contour + crisp white outer stripe)
        b.AddCylinderBetween(matLacG, {lx, 0.12f, 0.01f}, {lx * 1.03f, 0.36f, 0.025f}, 0.050f, 0.070f, 14);
        b.AddCylinderBetween(matLacG, {lx * 1.03f, 0.36f, 0.025f}, {lx * 1.02f, 0.50f, -0.005f}, 0.070f, 0.066f, 14);
        b.AddSphere(matLacG, {lx * 1.02f, 0.50f, -0.005f}, 0.066f, 0.062f, 0.068f, 8, 12); // Rounded knee
        b.AddCylinderBetween(matLacG, {lx * 1.02f, 0.50f, -0.005f}, {lx * 0.96f, 0.72f, 0.0f}, 0.066f, 0.092f, 14);
        b.AddCylinderBetween(matLacG, {lx * 0.96f, 0.72f, 0.0f}, {lx * 0.88f, 0.92f, 0.0f}, 0.092f, 0.096f, 14);
        b.AddCylinderBetween(matLacW, {lx + s * 0.056f, 0.14f, 0.0f}, {lx * 0.92f + s * 0.092f, 0.88f, 0.0f}, 0.012f, 0.014f, 8);
    }

    // Smooth sculpted athletic pelvis + torso (zero sharp box edges!)
    b.AddSphere(matLacG, {0, 0.93f, 0.005f}, 0.178f, 0.105f, 0.118f, 10, 16);
    {
        const float ys[7]  = {0.96f, 1.04f, 1.13f, 1.22f, 1.31f, 1.39f, 1.44f};
        const float rxs[7] = {0.168f,0.162f,0.172f,0.194f,0.214f,0.218f,0.162f};
        const float rzs[7] = {0.108f,0.104f,0.112f,0.124f,0.128f,0.116f,0.094f};
        auto makeTorsoRing = [&](float y, float rx, float rz)
        {
            std::vector<Vec3> rg;
            constexpr int S = 18;
            rg.reserve(S);
            for (int i = 0; i < S; ++i)
            {
                const float a = -static_cast<float>(i) / S * Core::kTwoPi;
                const float ca = std::cos(a), sa = std::sin(a);
                // Slightly fuller chest (-Z) & flatter athletic back (+Z)
                const float chestBump = (sa < 0.0f && y > 1.20f) ? (1.0f + 0.08f * (-sa)) : 1.0f;
                rg.push_back({ca * rx, y, sa * rz * chestBump});
            }
            return rg;
        };
        std::vector<std::vector<Vec3>> lowerRings, upperRings;
        for (int i = 0; i <= 3; ++i) lowerRings.push_back(makeTorsoRing(ys[i], rxs[i], rzs[i]));
        for (int i = 3; i <= 6; ++i) upperRings.push_back(makeTorsoRing(ys[i], rxs[i], rzs[i]));
        b.AddSmoothLoft(matLacG, lowerRings, true);
        b.AddSmoothLoft(matLacW, upperRings, true);
    }
    // Navy chevron band, metallic zipper & Lacoste green croc emblem on chest
    b.AddCylinderY(matLacNavy, {0, 1.205f, 0}, 0.197f, 0.200f, 0.036f, 18);
    b.AddCylinderBetween(matZip, {0, 0.97f, -0.114f}, {0, 1.44f, -0.118f}, 0.008f, 0.008f, 6);
    b.AddSphere(matCroc, {0.095f, 1.33f, -0.132f}, 0.028f, 0.016f, 0.008f, 6, 10);
    b.AddCylinderY(matLacG, {0, 1.435f, 0}, 0.088f, 0.082f, 0.068f, 16); // Ribbed standing zip collar

    // Smooth sculpted muscular arms & rounded hands
    b.AddSphere(matLacG, {-0.228f, 1.375f, 0}, 0.074f, 0.072f, 0.072f, 10, 14);
    b.AddCylinderBetween(matLacG, {-0.23f, 1.375f, 0}, {-0.275f, 1.11f, -0.02f}, 0.064f, 0.052f, 14);
    b.AddSphere(matLacW, {-0.275f, 1.11f, -0.02f}, 0.052f, 0.052f, 0.052f, 8, 12);
    b.AddCylinderBetween(matLacW, {-0.275f, 1.11f, -0.02f}, {-0.265f, 0.87f, -0.075f}, 0.051f, 0.039f, 14);
    b.AddSphere(matSkin, {-0.262f, 0.825f, -0.085f}, 0.036f, 0.054f, 0.028f, 8, 10);

    b.AddSphere(matLacG, { 0.228f, 1.375f, 0}, 0.074f, 0.072f, 0.072f, 10, 14);
    b.AddCylinderBetween(matLacG, { 0.23f, 1.375f, 0}, { 0.285f, 1.15f, -0.08f}, 0.064f, 0.052f, 14);
    b.AddSphere(matLacW, { 0.285f, 1.15f, -0.08f}, 0.052f, 0.052f, 0.052f, 8, 12);
    b.AddCylinderBetween(matLacW, { 0.285f, 1.15f, -0.08f}, { 0.195f, 1.34f, -0.245f}, 0.051f, 0.039f, 14);
    b.AddSphere(matSkin, { 0.185f, 1.36f, -0.265f}, 0.036f, 0.044f, 0.032f, 8, 10);

    // Lit cigarette + glowing orange ember + rising 3D smoke wisps
    b.AddCylinderBetween(matCig, {0.175f, 1.37f, -0.28f}, {0.155f, 1.39f, -0.36f}, 0.0055f, 0.0055f, 8);
    b.AddSphere(matEmber, {0.153f, 1.392f, -0.366f}, 0.0075f, 0.0075f, 0.0075f, 6, 8);
    for (int k = 0; k < 6; ++k)
    {
        const float u = static_cast<float>(k) / 5.0f;
        const Vec3 sp{0.21f + std::sin(u * 4.5f) * 0.045f + u * 0.14f, 1.43f + u * 0.36f, -0.37f - u * 0.06f};
        const float r = 0.018f + u * 0.048f;
        b.AddSphere(matSmoke, sp, r, r * 1.1f, r, 6, 8);
    }

    // Anatomical neck, oval head, jaw, nose, ears, eyes, beard & Lacoste baseball cap
    b.AddCylinderY(matSkin, {0, 1.47f, 0}, 0.058f, 0.053f, 0.095f, 14);
    b.AddSphere(matSkin, {0, 1.645f, -0.005f}, 0.094f, 0.118f, 0.104f, 14, 18); // Cranium
    b.AddSphere(matSkin, {0, 1.575f, -0.025f}, 0.072f, 0.058f, 0.078f, 10, 14); // Jaw/chin
    b.AddSphere(matSkin, {0, 1.630f, -0.106f}, 0.016f, 0.024f, 0.022f, 6, 8);   // Nose
    b.AddSphere(matSkin, {-0.092f, 1.635f, 0.002f}, 0.014f, 0.028f, 0.018f, 6, 8); // Left ear
    b.AddSphere(matSkin, { 0.092f, 1.635f, 0.002f}, 0.014f, 0.028f, 0.018f, 6, 8); // Right ear
    b.AddSphere(matEyeW, {-0.034f, 1.652f, -0.092f}, 0.014f, 0.009f, 0.010f, 6, 8);
    b.AddSphere(matEyeW, { 0.034f, 1.652f, -0.092f}, 0.014f, 0.009f, 0.010f, 6, 8);
    b.AddSphere(matHair, {-0.034f, 1.652f, -0.100f}, 0.006f, 0.006f, 0.005f, 6, 8);
    b.AddSphere(matHair, { 0.034f, 1.652f, -0.100f}, 0.006f, 0.006f, 0.005f, 6, 8);
    b.AddSphere(matHair, {0, 1.572f, -0.032f}, 0.076f, 0.048f, 0.078f, 10, 14); // Neat trimmed beard
    b.AddSphere(matCap,  {0, 1.698f, -0.002f}, 0.100f, 0.068f, 0.108f, 10, 16);
    b.AddSphere(matCap,  {0, 1.686f, -0.108f}, 0.088f, 0.012f, 0.068f, 6, 12);  // Curved cap visor
    b.AddSphere(matCroc, {0, 1.716f, -0.106f}, 0.018f, 0.010f, 0.006f, 6, 8);

    return m;
}

// ============================================================================
// 7B. MODULAR SMOOTH ANATOMICAL 3D HUMAN RIG PARTS (Shared by Hero & 32 NPC Bots!)
//     STRICTLY ZERO MINECRAFT BLOCKS — organic sculpted musculature & smooth normals!
// ============================================================================
inline SceneModel BuildHumanTorsoPart()
{
    SceneModel m;
    m.name = "HumanPart_Torso";
    MeshBuilder b(m);
    const int matPri = m.AddMaterial({"Human_Primary",   ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.68f});
    const int matSec = m.AddMaterial({"Human_Secondary", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.66f});
    const int matAcc = m.AddMaterial({"Human_Accent",    ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.68f});
    const int matZip = m.AddMaterial({"Human_MetalZip",  ColorRGBA::FromSRGB8(204, 210, 218), 0.88f, 0.22f});

    // Local origin y=0 at waist/hips -> y=+0.52m at base of neck (facing -Z!)
    const float ys[9]  = {0.00f, 0.06f, 0.14f, 0.22f, 0.29f, 0.36f, 0.43f, 0.48f, 0.52f};
    const float rxs[9] = {0.164f,0.160f,0.168f,0.184f,0.204f,0.220f,0.224f,0.188f,0.118f};
    const float rzs[9] = {0.106f,0.102f,0.108f,0.118f,0.128f,0.130f,0.118f,0.102f,0.088f};
    auto ring = [&](float y, float rx, float rz)
    {
        std::vector<Vec3> rg;
        constexpr int S = 18;
        rg.reserve(S);
        for (int i = 0; i < S; ++i)
        {
            const float a = -static_cast<float>(i) / S * Core::kTwoPi;
            const float ca = std::cos(a), sa = std::sin(a);
            // Natural pectoral curve (-Z front) & subtle scapular back curve (+Z back)
            float zScale = 1.0f;
            if (sa < 0.0f && y >= 0.24f && y <= 0.44f) zScale = 1.08f;
            if (sa > 0.0f && y >= 0.04f && y <= 0.18f) zScale = 0.94f; // natural lumbar hollow
            rg.push_back({ca * rx, y, sa * rz * zScale});
        }
        return rg;
    };
    std::vector<std::vector<Vec3>> lowerR, upperR;
    for (int i = 0; i <= 4; ++i) lowerR.push_back(ring(ys[i], rxs[i], rzs[i]));
    for (int i = 4; i <= 8; ++i) upperR.push_back(ring(ys[i], rxs[i], rzs[i]));
    b.AddSmoothLoft(matPri, lowerR, true);
    b.AddSmoothLoft(matSec, upperR, true);
    // Athletic ribbed hem waistband + contrast chest stripe + high sporty Lacoste zip collar
    b.AddSmoothLoft(matAcc, {ring(0.275f, 0.205f, 0.131f), ring(0.305f, 0.211f, 0.134f)}, false);
    b.AddCylinderY(matPri, {0, 0.485f, 0}, 0.086f, 0.080f, 0.068f, 16);
    b.AddCylinderBetween(matZip, {0, 0.01f, -0.109f}, {0, 0.30f, -0.137f}, 0.007f, 0.007f, 6);
    b.AddCylinderBetween(matZip, {0, 0.30f, -0.137f}, {0, 0.49f, -0.108f}, 0.007f, 0.007f, 6);
    // Soft deltoid shoulder caps
    b.AddSphere(matPri, {-0.215f, 0.42f, 0.0f}, 0.078f, 0.074f, 0.076f, 8, 12);
    b.AddSphere(matPri, { 0.215f, 0.42f, 0.0f}, 0.078f, 0.074f, 0.076f, 8, 12);
    return m;
}

inline SceneModel BuildHumanPelvisPart()
{
    SceneModel m;
    m.name = "HumanPart_Pelvis";
    MeshBuilder b(m);
    const int matPri = m.AddMaterial({"Human_Primary", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.72f});
    const int matAcc = m.AddMaterial({"Human_Accent",  ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.68f});
    b.AddSphere(matPri, {0, -0.02f, 0.005f}, 0.172f, 0.115f, 0.116f, 10, 16);
    b.AddCylinderY(matAcc, {0, 0.03f, 0.0f}, 0.168f, 0.166f, 0.034f, 16);
    return m;
}

inline SceneModel BuildHumanLimbPart(float len, float rxTop, float rzTop,
                                     float rxMid, float rzMid,
                                     float rxBot, float rzBot,
                                     float midBias, bool outerStripe)
{
    SceneModel m;
    m.name = "HumanPart_Limb";
    MeshBuilder b(m);
    const int matPri = m.AddMaterial({"Human_Primary",   ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.70f});
    const int matStr = m.AddMaterial({"Human_Secondary", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.66f});
    // Joint pivot sits at y = 0, limb extends straight DOWN to y = -len!
    b.AddAnatomicalLimbY(matPri, -0.01f, -len + 0.01f, rxTop, rzTop, rxMid, rzMid, rxBot, rzBot, midBias, 14);
    if (outerStripe)
    {
        // Dual symmetrical thin sporty tracksuit stripe ribbons visible on outer seam
        for (int s = -1; s <= 1; s += 2)
        {
            b.AddCylinderBetween(matStr,
                {s * (rxTop * 0.94f), -0.04f, 0.0f},
                {s * (rxMid * 0.98f), -len * (1.0f - midBias), 0.0f}, 0.009f, 0.010f, 6);
            b.AddCylinderBetween(matStr,
                {s * (rxMid * 0.98f), -len * (1.0f - midBias), 0.0f},
                {s * (rxBot * 0.95f), -len + 0.04f, 0.0f}, 0.010f, 0.008f, 6);
        }
    }
    return m;
}

inline SceneModel BuildHumanHandPart()
{
    SceneModel m;
    m.name = "HumanPart_Hand";
    MeshBuilder b(m);
    const int matSkin = m.AddMaterial({"Human_Skin", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.58f});
    // Smooth oval palm + relaxed fingers + thumb
    b.AddSphere(matSkin, {0.0f, -0.045f, -0.005f}, 0.036f, 0.048f, 0.022f, 8, 12);
    b.AddSphere(matSkin, {0.0f, -0.088f, -0.012f}, 0.031f, 0.026f, 0.018f, 6, 10);
    b.AddSphere(matSkin, {-0.028f, -0.048f, -0.024f}, 0.013f, 0.024f, 0.013f, 6, 8);
    return m;
}

inline SceneModel BuildHumanSneakerPart()
{
    SceneModel m;
    m.name = "HumanPart_Sneaker";
    MeshBuilder b(m);
    const int matUpper = m.AddMaterial({"Human_ShoeUpper", ColorRGBA::FromSRGB8(224, 228, 232), 0.05f, 0.36f});
    const int matSole  = m.AddMaterial({"Human_ShoeSole",  ColorRGBA::FromSRGB8(26, 30, 38),    0.10f, 0.48f});
    const int matAir   = m.AddMaterial({"Human_Accent",    ColorRGBA::FromSRGB8(255, 255, 255), 0.15f, 0.25f});
    // Origin at ankle y = 0; sole rests at y = -0.095m; toes point -Z!
    b.AddSphere(matSole,  {0, -0.074f, -0.042f}, 0.056f, 0.024f, 0.145f, 8, 14);
    b.AddSphere(matUpper, {0, -0.044f, -0.038f}, 0.052f, 0.042f, 0.132f, 8, 14);
    b.AddSphere(matUpper, {0, -0.058f, -0.125f}, 0.044f, 0.026f, 0.046f, 6, 10); // Sculpted toe cap
    b.AddSphere(matAir,   {0, -0.070f,  0.045f}, 0.054f, 0.014f, 0.044f, 6, 10); // Air bubble heel accent
    b.AddCylinderY(matUpper, {0, -0.03f, 0.012f}, 0.044f, 0.048f, 0.046f, 12);   // Padded collar
    return m;
}

inline SceneModel BuildHumanHeadPart(int headGearStyle)
{
    // headGearStyle: 0 = sleek Algerian fade haircut, 1 = Lacoste baseball cap, 2 = white chachia, 3 = DGSN police cap
    SceneModel m;
    m.name = "HumanPart_Head";
    MeshBuilder b(m);
    const int matSkin = m.AddMaterial({"Human_Skin",     ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.56f});
    const int matHair = m.AddMaterial({"Human_Hair",     ColorRGBA::FromSRGB8(24, 20, 18),    0.0f, 0.78f});
    const int matEyeW = m.AddMaterial({"Human_EyeWhite", ColorRGBA::FromSRGB8(226, 224, 220), 0.0f, 0.18f});
    const int matLips = m.AddMaterial({"Human_Lips",     ColorRGBA::FromSRGB8(162, 106, 92),  0.0f, 0.52f});
    const int matHat  = m.AddMaterial({"Human_Hat",      headGearStyle == 2 ? ColorRGBA::FromSRGB8(218, 214, 204)
                                                       : headGearStyle == 3 ? ColorRGBA::FromSRGB8(14, 48, 122)
                                                       : ColorRGBA::FromSRGB8(20, 26, 36), 0.05f, 0.62f});
    const int matCroc = m.AddMaterial({"Human_HatBadge", headGearStyle == 3 ? ColorRGBA::FromSRGB8(226, 186, 48)
                                                       : ColorRGBA::FromSRGB8(14, 196, 68), 0.25f, 0.34f});

    // Origin at neck base y=0 -> top of head ~y=0.29m, facing -Z!
    b.AddCylinderY(matSkin, {0, 0.00f, 0.005f}, 0.056f, 0.051f, 0.095f, 14); // Anatomical neck
    // Smooth oval cranium + cheekbones + sculpted jawline + chin
    b.AddSphere(matSkin, {0, 0.178f,  0.000f}, 0.092f, 0.114f, 0.104f, 14, 18);
    b.AddSphere(matSkin, {0, 0.106f, -0.024f}, 0.068f, 0.056f, 0.074f, 10, 14);
    b.AddSphere(matSkin, {0, 0.078f, -0.052f}, 0.036f, 0.026f, 0.042f, 6, 10);
    // Nose bridge + nostrils, brow ridge, left & right ears
    b.AddCylinderBetween(matSkin, {0, 0.184f, -0.092f}, {0, 0.146f, -0.112f}, 0.012f, 0.016f, 8);
    b.AddSphere(matSkin, {-0.090f, 0.165f, 0.006f}, 0.013f, 0.028f, 0.018f, 6, 8);
    b.AddSphere(matSkin, { 0.090f, 0.165f, 0.006f}, 0.013f, 0.028f, 0.018f, 6, 8);
    // Eyes, dark pupils, expressive eyebrows & natural lips
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddSphere(matEyeW, {s * 0.033f, 0.180f, -0.091f}, 0.014f, 0.009f, 0.009f, 6, 8);
        b.AddSphere(matHair, {s * 0.033f, 0.180f, -0.099f}, 0.0065f,0.0065f,0.004f, 6, 8);
        b.AddBox(matHair,    {s * 0.034f, 0.198f, -0.096f}, {0.032f, 0.007f, 0.008f}, 0, 0, s * -0.08f);
    }
    b.AddSphere(matLips, {0, 0.116f, -0.092f}, 0.024f, 0.008f, 0.010f, 6, 8);
    // Clean short Algerian trimmed beard & mustache contour
    b.AddSphere(matHair, {0, 0.102f, -0.030f}, 0.072f, 0.046f, 0.074f, 10, 14);
    b.AddBox(matHair,    {0, 0.128f, -0.094f}, {0.046f, 0.008f, 0.010f});
    // Taper-fade back/side hair
    b.AddSphere(matHair, {0, 0.214f, 0.012f}, 0.094f, 0.078f, 0.102f, 10, 14);

    if (headGearStyle == 0)
    {
        // Sculpted modern textured top haircut
        b.AddSphere(matHair, {0, 0.258f, -0.012f}, 0.086f, 0.046f, 0.096f, 8, 12);
    }
    else if (headGearStyle == 1)
    {
        // Sporty Lacoste baseball cap with curved visor + green croc emblem!
        b.AddSphere(matHat,  {0, 0.228f, 0.000f}, 0.100f, 0.068f, 0.108f, 10, 16);
        b.AddSphere(matHat,  {0, 0.212f, -0.112f}, 0.086f, 0.011f, 0.068f, 6, 12);
        b.AddSphere(matCroc, {0, 0.244f, -0.104f}, 0.019f, 0.010f, 0.006f, 6, 8);
    }
    else if (headGearStyle == 2)
    {
        // Traditional respectful Maghrebi white mosque chachia/kufi cap
        b.AddCylinderY(matHat, {0, 0.228f, 0.002f}, 0.096f, 0.092f, 0.052f, 16);
        b.AddSphere(matHat,    {0, 0.278f, 0.002f}, 0.092f, 0.022f, 0.094f, 6, 14);
    }
    else
    {
        // Algerian DGSN Police peaked cap with gold badge!
        b.AddCylinderY(matHat, {0, 0.224f, 0.002f}, 0.098f, 0.112f, 0.056f, 16);
        b.AddSphere(matHat,    {0, 0.276f, 0.002f}, 0.112f, 0.024f, 0.116f, 6, 14);
        b.AddSphere(matHair,   {0, 0.218f, -0.108f}, 0.084f, 0.010f, 0.058f, 6, 12);
        b.AddSphere(matCroc,   {0, 0.252f, -0.106f}, 0.018f, 0.018f, 0.008f, 6, 8);
    }
    return m;
}

inline SceneModel BuildSmartphonePart()
{
    SceneModel m;
    m.name = "HumanPart_Phone";
    MeshBuilder b(m);
    const int matBody = m.AddMaterial({"Phone_Titanium", ColorRGBA::FromSRGB8(32, 36, 44),    0.85f, 0.25f});
    const int matScr  = m.AddMaterial({"Phone_OLED",     ColorRGBA::FromSRGB8(135, 208, 255), 0.05f, 0.08f, {0.42f, 0.72f, 1.15f}});
    b.AddBox(matBody, {0, 0, 0}, {0.074f, 0.152f, 0.009f});
    b.AddBox(matScr,  {0, 0, 0.005f}, {0.068f, 0.144f, 0.002f});
    return m;
}

// ============================================================================
// 8. ULTRA-REALISTIC YAMAHA TMAX 560 TECH MAX 2026 (ياماها تيماكس 560 واقعي جدا!)
//    Modeled directly from 2026 TMAX 560 Tech MAX side profile (length 2.195 m, wb 1.575 m)
// ============================================================================
inline SceneModel BuildYamahaTMAX560()
{
    SceneModel m;
    m.name = "YamahaTMAX560";
    MeshBuilder b(m);

    // Authentic 2026 Tech MAX Ceramic/Dark Slate Grey metallic + Stealth Matte Black + KYB Gold Forks!
    const int matBody    = m.AddMaterial({"TMAX_FairingGrey",   ColorRGBA::FromSRGB8(146, 160, 170), 0.62f, 0.20f});
    const int matDarkGr  = m.AddMaterial({"TMAX_GraphiteTrim",  ColorRGBA::FromSRGB8(58, 64, 72),    0.52f, 0.34f});
    const int matBlack   = m.AddMaterial({"TMAX_MatteCarbon",   ColorRGBA::FromSRGB8(22, 24, 29),    0.16f, 0.56f});
    const int matGlossBk = m.AddMaterial({"TMAX_GlossBlack",    ColorRGBA::FromSRGB8(16, 18, 22),    0.35f, 0.16f});
    const int matSeat    = m.AddMaterial({"TMAX_LeatherSeat",   ColorRGBA::FromSRGB8(30, 32, 36),    0.04f, 0.64f});
    const int matGold    = m.AddMaterial({"TMAX_KYBGoldFork",   ColorRGBA::FromSRGB8(216, 166, 28),  0.94f, 0.18f});
    const int matTire    = m.AddMaterial({"TMAX_RadialTire",    ColorRGBA::FromSRGB8(20, 22, 26),    0.0f, 0.84f});
    const int matRimLip  = m.AddMaterial({"TMAX_MachinedLip",   ColorRGBA::FromSRGB8(208, 214, 220), 0.94f, 0.16f});
    const int matRimSpk  = m.AddMaterial({"TMAX_ForgedSpoke",   ColorRGBA::FromSRGB8(28, 32, 38),    0.84f, 0.24f});
    const int matDisc    = m.AddMaterial({"TMAX_BrakeDisc",     ColorRGBA::FromSRGB8(196, 202, 208), 0.92f, 0.24f});
    const int matChrome  = m.AddMaterial({"TMAX_ChromeRing",    ColorRGBA::FromSRGB8(216, 222, 228), 0.96f, 0.14f});
    const int matReflect = m.AddMaterial({"TMAX_AmberRefl",     ColorRGBA::FromSRGB8(244, 112, 16),  0.15f, 0.18f, {0.42f, 0.14f, 0.02f}});
    const int matGlass   = m.AddMaterial({"TMAX_Windscreen",    ColorRGBA::FromSRGB8(186, 208, 224, 115), 0.12f, 0.04f, {0,0,0}, true, true});
    const int matLED     = m.AddMaterial({"TMAX_HeadlightLED",  ColorRGBA::FromSRGB8(236, 248, 255), 0.0f, 0.04f, {1.45f, 1.62f, 1.85f}});
    const int matTail    = m.AddMaterial({"TMAX_TaillightT",    ColorRGBA::FromSRGB8(252, 22, 26),   0.0f, 0.06f, {1.55f, 0.10f, 0.08f}});
    const int matTFT     = m.AddMaterial({"TMAX_TFTDash",       ColorRGBA::FromSRGB8(24, 164, 248),  0.0f, 0.08f, {0.22f, 0.78f, 1.25f}});
    const int matPlateY  = m.AddMaterial({"DZ_RearPlateYellow", ColorRGBA::FromSRGB8(244, 194, 18),  0.08f, 0.32f});

    // Helper: Spin-Forged 10-Spoke TMAX 15-inch Wheel with Machined Silver Rim Lip, Twin Drilled Discs & Gold Radial Calipers!
    auto buildTmaxWheel = [&](const Vec3& c, float outerR, float tireW, bool isFront)
    {
        const float rimR = outerR * 0.68f;
        const float minorR = (outerR - rimR) * 0.56f;
        const float majorR = outerR - minorR;
        // Plump realistic rounded Bridgestone Battlax radial tire profile (28-seg smooth!)
        b.AddTorusX(matTire, c, majorR, std::min(minorR, tireW * 0.50f), 28, 12);
        b.AddCylinderX(matTire, c, outerR * 0.992f, tireW * 0.62f, 28);
        // Gleaming CNC-machined bright silver outer rim lip rings (iconic 2026 Tech MAX feature!)
        b.AddTorusX(matRimLip, c + Vec3{ tireW * 0.33f, 0, 0}, rimR * 0.97f, 0.015f, 24, 8);
        b.AddTorusX(matRimLip, c + Vec3{-tireW * 0.33f, 0, 0}, rimR * 0.97f, 0.015f, 24, 8);
        b.AddCylinderX(matRimSpk, c, rimR * 0.92f, tireW * 0.58f, 24);
        b.AddCylinderX(matRimSpk, c, rimR * 0.24f, tireW * 0.88f, 14);
        b.AddCylinderX(matChrome, c, rimR * 0.11f, tireW * 1.02f, 12); // Axle bolt
        // 5 Y-split (10 spoke) forged dark alloy spokes!
        for (int s = 0; s < 5; ++s)
        {
            const float a0 = (static_cast<float>(s) / 5.0f) * Core::kTwoPi;
            for (int v = -1; v <= 1; v += 2)
            {
                const float a1 = a0 + v * 0.24f;
                const Vec3 pIn {0, std::cos(a0) * rimR * 0.24f, std::sin(a0) * rimR * 0.24f};
                const Vec3 pOut{0, std::cos(a1) * rimR * 0.94f, std::sin(a1) * rimR * 0.94f};
                for (int sx = -1; sx <= 1; sx += 2)
                {
                    b.AddCylinderBetween(matRimSpk, c + Vec3{sx * tireW * 0.28f, 0, 0} + pIn,
                                         c + Vec3{sx * tireW * 0.30f, 0, 0} + pOut, 0.012f, 0.009f, 6);
                }
            }
        }
        // Large dual front (267mm) / single rear (282mm) stainless brake rotors + gold dual-piston radial calipers!
        if (isFront)
        {
            for (int sx = -1; sx <= 1; sx += 2)
            {
                b.AddCylinderX(matDisc,   c + Vec3{sx * (tireW * 0.50f), 0, 0}, rimR * 0.78f, 0.009f, 22);
                b.AddCylinderX(matRimSpk, c + Vec3{sx * (tireW * 0.51f), 0, 0}, rimR * 0.48f, 0.010f, 16);
                b.AddBox(matGold, c + Vec3{sx * (tireW * 0.54f), 0.02f, rimR * 0.58f}, {0.044f, 0.095f, 0.062f}, 0, Core::DegToRad(-18.0f));
                b.AddCylinderX(matChrome, c + Vec3{sx * (tireW * 0.565f), 0.045f, rimR * 0.58f}, 0.014f, 0.010f, 8);
                b.AddCylinderX(matChrome, c + Vec3{sx * (tireW * 0.565f), -0.005f, rimR * 0.58f}, 0.014f, 0.010f, 8);
            }
        }
        else
        {
            b.AddCylinderX(matDisc, c + Vec3{ tireW * 0.46f, 0, 0}, rimR * 0.76f, 0.010f, 22);
            b.AddBox(matBlack,      c + Vec3{ tireW * 0.50f, rimR * 0.56f, 0.03f}, {0.045f, 0.068f, 0.085f});
        }
    };

    // Wheelbase = 1.575 m (-Z = front, +Z = rear)
    buildTmaxWheel({0, 0.285f, -0.788f}, 0.285f, 0.132f, true);
    buildTmaxWheel({0, 0.296f,  0.788f}, 0.296f, 0.172f, false);

    // Inverted 41mm KYB Gold USD Front Forks + Black Lower Sliders + Amber Side Reflectors!
    for (int s = -1; s <= 1; s += 2)
    {
        const float fx = s * 0.108f;
        b.AddCylinderBetween(matGold,   {fx, 0.50f, -0.675f}, {fx, 0.90f, -0.485f}, 0.026f, 0.027f, 14); // Gold upper USD tube!
        b.AddCylinderBetween(matChrome, {fx, 0.285f,-0.788f}, {fx, 0.52f, -0.665f}, 0.020f, 0.020f, 12); // Inner chrome stanchion
        b.AddBox(matBlack, {fx, 0.41f, -0.715f}, {0.046f, 0.22f, 0.088f}, 0, Core::DegToRad(-26.0f));    // Fork guard leg
        b.AddCylinderX(matReflect, {fx + s * 0.026f, 0.455f, -0.71f}, 0.021f, 0.008f, 12);              // Amber reflector disc!
    }
    // Triple clamp & sculpted curved metallic-grey front fender hugging tire arc!
    for (int k = 0; k < 5; ++k)
    {
        const float ang = Core::DegToRad(-42.0f + k * 21.0f);
        const Vec3 fp{0, 0.285f + std::cos(ang) * 0.318f, -0.788f + std::sin(ang) * 0.318f};
        b.AddBox(k == 4 ? matBlack : matBody, fp, {0.165f, 0.026f, 0.135f}, 0, -ang);
    }

    // SMOOTH-LOFTED SCULPTED 2026 TMAX FRONT NOSE COWL (sweeping wide angular shoulders!)
    {
        auto cowlRing = [](float z, float yBot, float yTop, float wBot, float wMid, float wTop)
        {
            const float yMid = Core::Lerp(yBot, yTop, 0.58f);
            return std::vector<Vec3>{
                { 0.0f,  yBot, z + 0.02f},
                { wBot,  Core::Lerp(yBot, yMid, 0.45f), z + 0.04f},
                { wMid,  yMid, z},
                { wTop,  Core::Lerp(yMid, yTop, 0.72f), z + 0.03f},
                { 0.0f,  yTop, z - 0.02f},
                {-wTop,  Core::Lerp(yMid, yTop, 0.72f), z + 0.03f},
                {-wMid,  yMid, z},
                {-wBot,  Core::Lerp(yBot, yMid, 0.45f), z + 0.04f},
            };
        };
        std::vector<std::vector<Vec3>> cowl = {
            cowlRing(-1.05f, 0.70f, 0.81f, 0.06f, 0.14f, 0.08f),
            cowlRing(-0.92f, 0.64f, 0.94f, 0.16f, 0.28f, 0.20f),
            cowlRing(-0.74f, 0.56f, 1.07f, 0.22f, 0.33f, 0.26f),
            cowlRing(-0.54f, 0.48f, 1.13f, 0.23f, 0.31f, 0.24f),
            cowlRing(-0.36f, 0.42f, 1.06f, 0.21f, 0.25f, 0.18f),
        };
        b.AddSmoothLoft(matBody, cowl, true, false);
    }
    // Gloss-black recessed twin aggressive nose intake mask + Yamaha round side badge emblem!
    b.AddBox(matGlossBk, {0, 0.79f, -0.97f}, {0.42f, 0.15f, 0.14f}, 0, Core::DegToRad(24.0f));
    b.AddBox(matBlack,   {0, 0.66f, -0.84f}, {0.34f, 0.16f, 0.26f}, 0, Core::DegToRad(18.0f)); // Under-nose radiator cowl
    for (int s = -1; s <= 1; s += 2)
    {
        // Razor-sharp twin boomerang LED headlights + crisp upper white DRL eyebrow strips (proud of mask!)
        b.AddBox(matLED, {s * 0.145f, 0.810f, -1.035f}, {0.165f, 0.046f, 0.036f}, Core::DegToRad(-s * 18.0f), Core::DegToRad(18.0f));
        b.AddBox(matLED, {s * 0.155f, 0.858f, -1.010f}, {0.178f, 0.020f, 0.036f}, Core::DegToRad(-s * 22.0f), Core::DegToRad(14.0f));
        // Iconic silver round Yamaha tuning-fork badge on upper front side cowl!
        b.AddCylinderX(matChrome, {s * 0.315f, 0.985f, -0.62f}, 0.028f, 0.010f, 14);
        b.AddCylinderX(matBlack,  {s * 0.320f, 0.985f, -0.62f}, 0.022f, 0.008f, 14);
        // Diagonal stealth-black boomerang V-inlay framing the front cowl lower cheek
        b.AddBox(matBlack, {s * 0.265f, 0.60f, -0.52f}, {0.065f, 0.42f, 0.22f}, 0, Core::DegToRad(-38.0f));
    }

    // Tall Sculpted Curved Electric Aerodynamic Windscreen + Black Center V-Mask (seamless overlap!)
    b.AddBox(matGlossBk, {0, 1.07f, -0.64f}, {0.28f, 0.24f, 0.04f}, 0, Core::DegToRad(-46.0f));
    for (int w = 0; w < 3; ++w)
    {
        const float x = (w - 1) * 0.125f;
        const float yaw = (w - 1) * Core::DegToRad(-12.0f);
        b.AddBox(matGlass, {x, 1.29f, -0.49f + std::abs(w - 1) * 0.018f},
                 {0.175f, 0.48f, 0.016f}, yaw, Core::DegToRad(-42.0f));
    }

    // Cockpit: 7-inch Full-Color TFT Dash, Sculpted Aluminum Handlebars, Grips, Brake Levers & Swept Mirrors!
    b.AddBox(matBlack, {0, 1.06f, -0.50f}, {0.26f, 0.14f, 0.05f}, 0, Core::DegToRad(-38.0f));
    b.AddBox(matTFT,   {0, 1.07f, -0.48f}, {0.20f, 0.105f,0.018f},0, Core::DegToRad(-38.0f));
    b.AddCylinderBetween(matDarkGr, {-0.38f, 1.03f, -0.28f}, {0.38f, 1.03f, -0.28f}, 0.018f, 0.018f, 12);
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderX(matBlack,  {s * 0.34f, 1.03f, -0.28f}, 0.024f, 0.135f, 12); // Rubber grips
        b.AddCylinderX(matChrome, {s * 0.42f, 1.03f, -0.28f}, 0.019f, 0.025f, 10); // Bar-end weights
        b.AddCylinderBetween(matChrome, {s * 0.24f, 1.02f, -0.33f}, {s * 0.37f, 1.015f, -0.35f}, 0.007f, 0.005f, 6); // Brake levers
        // Forward-swept iconic TMAX fairing mirrors on angled stalks
        b.AddCylinderBetween(matBlack, {s * 0.21f, 1.08f, -0.64f}, {s * 0.32f, 1.24f, -0.74f}, 0.012f, 0.010f, 8);
        b.AddCylinderBetween(matBlack, {s * 0.32f, 1.24f, -0.74f}, {s * 0.38f, 1.29f, -0.72f}, 0.010f, 0.009f, 8);
        b.AddSphere(matBlack, {s * 0.41f, 1.30f, -0.71f}, 0.072f, 0.042f, 0.028f, 8, 12);
    }

    // Center Matte-Black Boomerang Chassis Tunnel, Stepped Floorboards, Lower Ceramic-Grey Chin Blade & CVT Clutch Case!
    b.AddBox(matBlack,  {0, 0.36f, -0.04f}, {0.44f, 0.30f, 1.12f});
    b.AddBox(matBlack,  {0, 0.58f, -0.10f}, {0.30f, 0.24f, 0.72f}); // Sculpted high central fuel tunnel
    b.AddBox(matDarkGr, {0, 0.69f, -0.14f}, {0.20f, 0.05f, 0.48f}, 0, Core::DegToRad(8.0f));
    for (int s = -1; s <= 1; s += 2)
    {
        // Angled lower metallic-grey Tech MAX belly spoiler blade (exact match to 2026 photo!)
        b.AddBox(matBody,  {s * 0.225f, 0.25f, -0.16f}, {0.042f, 0.088f, 0.78f}, 0, Core::DegToRad(14.0f));
        // Wide ergonomic footboards + angled cruiser forward footpads
        b.AddBox(matBlack, {s * 0.255f, 0.33f, -0.05f}, {0.14f, 0.045f, 0.88f});
        b.AddBox(matBlack, {s * 0.245f, 0.45f, -0.46f}, {0.13f, 0.045f, 0.32f}, 0, Core::DegToRad(42.0f));
        // Sculpted stealth matte-black boomerang mid-panel
        b.AddBox(matBlack, {s * 0.238f, 0.56f,  0.14f}, {0.068f, 0.30f, 0.84f}, 0, Core::DegToRad(-12.0f));
        // Circular TMAX CVT belt drive clutch housing with machined chrome accent ring!
        b.AddCylinderX(matBlack,  {s * 0.245f, 0.39f, 0.36f}, 0.102f, 0.06f, 18);
        b.AddTorusX(matChrome,    {s * 0.275f, 0.39f, 0.36f}, 0.076f, 0.011f, 18, 8);
        b.AddCylinderX(matDarkGr, {s * 0.278f, 0.39f, 0.36f}, 0.060f, 0.018f, 14);
        // Folding machined silver pillion footpeg
        b.AddCylinderBetween(matChrome, {s * 0.235f, 0.47f, 0.48f}, {s * 0.285f, 0.54f, 0.56f}, 0.013f, 0.011f, 8);
    }

    // Swept Dual Ceramic-Grey Tail Side Fairings + Two-Tier Luxury Leather Seat + Rider Lumbar Bolster + Grab Rails!
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matBody, {s * 0.215f, 0.76f, 0.62f}, {0.088f, 0.21f, 0.78f}, Core::DegToRad(s * 6.0f), Core::DegToRad(-17.0f));
        b.AddBox(matBody, {s * 0.165f, 0.89f, 0.90f}, {0.072f, 0.12f, 0.38f}, Core::DegToRad(s * 12.0f), Core::DegToRad(-20.0f));
        // Swept sculpted passenger grab rails
        b.AddCylinderBetween(matBody, {s * 0.185f, 0.88f, 0.58f}, {s * 0.145f, 0.985f, 0.98f}, 0.018f, 0.015f, 10);
    }
    b.AddSphere(matSeat, {0, 0.755f, 0.12f}, 0.195f, 0.072f, 0.30f, 10, 16); // Plush rider saddle
    b.AddSphere(matSeat, {0, 0.850f, 0.36f}, 0.145f, 0.075f, 0.14f, 8, 14);  // Iconic adjustable TMAX lumbar backrest pad!
    b.AddSphere(matSeat, {0, 0.895f, 0.66f}, 0.180f, 0.068f, 0.28f, 10, 16); // Elevated pillion saddle

    // Cast Aluminum Swingarm + Signature High-Swept 38° Right-Side Gloss-Black/Titanium TMAX Exhaust Muffler!
    b.AddBox(matBlack, {-0.145f, 0.32f, 0.54f}, {0.062f, 0.095f, 0.64f});
    b.AddBox(matBlack, { 0.145f, 0.32f, 0.54f}, {0.056f, 0.088f, 0.62f});
    // Header pipe -> sculpted hexagonal high-mounted muffler + chrome bolts + beveled end cap!
    b.AddCylinderBetween(matDarkGr,  {0.18f, 0.28f, 0.14f}, {0.235f, 0.42f, 0.56f}, 0.032f, 0.038f, 12);
    b.AddCylinderBetween(matGlossBk, {0.235f,0.44f, 0.55f}, {0.265f, 0.73f, 0.98f}, 0.068f, 0.084f, 6);
    b.AddBox(matBlack,   {0.295f, 0.585f, 0.76f}, {0.028f, 0.145f, 0.44f}, 0, Core::DegToRad(-35.0f)); // Heat shield plate
    b.AddCylinderX(matChrome, {0.312f, 0.52f, 0.67f}, 0.009f, 0.008f, 8);
    b.AddCylinderX(matChrome, {0.312f, 0.65f, 0.85f}, 0.009f, 0.008f, 8);
    b.AddCylinderBetween(matDarkGr,  {0.265f,0.73f, 0.98f}, {0.275f, 0.79f, 1.06f}, 0.082f, 0.054f, 6);

    // Sharp T-Shaped Glowing LED Taillight, Rear Mudguard & Yellow Wilaya 16 Plate Bracket!
    b.AddBox(matGlossBk, {0, 0.89f, 1.03f}, {0.30f, 0.14f, 0.14f}, 0, Core::DegToRad(-14.0f));
    b.AddBox(matTail,    {0, 0.925f, 1.105f}, {0.27f, 0.038f, 0.03f});
    b.AddBox(matTail,    {0, 0.865f, 1.105f}, {0.044f, 0.115f, 0.03f}); // Signature TMAX T-light vertical stem
    b.AddBox(matBlack,   {0, 0.65f, 1.05f}, {0.13f, 0.36f, 0.036f}, 0, Core::DegToRad(26.0f));
    b.AddBox(matPlateY,  {0, 0.58f, 1.11f}, {0.275f, 0.200f, 0.016f}, 0, Core::DegToRad(26.0f));

    return m;
}

// ============================================================================
// 9. ALGERIAN STREET CAR BUILDER (Symbol Taxi/Civ, Golf 7 GTI, Clio 4, 208, Sandero Stepway)
// ============================================================================
inline SceneModel BuildAlgerianCar(const Core::CarSpec& spec)
{
    SceneModel m;
    m.name = spec.id;
    MeshBuilder b(m);

    const bool isSedan   = (spec.model == Core::AlgerianCarModel::RenaultSymbolTaxi ||
                            spec.model == Core::AlgerianCarModel::RenaultSymbolCivilian ||
                            spec.model == Core::AlgerianCarModel::HyundaiAccentRB);
    const bool isGTI     = (spec.model == Core::AlgerianCarModel::VWGolf7GTI);
    const bool isStepway = (spec.model == Core::AlgerianCarModel::DaciaSanderoStepway);

    const float paintMetal = spec.isTaxi ? 0.12f : 0.30f;
    const int matPaint  = m.AddMaterial({spec.id + "_Paint",    spec.primaryPaint, paintMetal, 0.18f});
    const int matTrim   = m.AddMaterial({spec.id + "_Trim",     ColorRGBA::FromSRGB8(26, 30, 36), 0.15f, 0.62f});
    const int matAccent = m.AddMaterial({spec.id + "_Accent",   spec.trimColor, 0.45f, 0.28f});
    const int matGlass  = m.AddMaterial({spec.id + "_Glass",    ColorRGBA::FromSRGB8(24, 42, 62), 0.25f, 0.06f});
    const int matChrome = m.AddMaterial({spec.id + "_Chrome",   ColorRGBA::FromSRGB8(226, 232, 238), 0.94f, 0.14f});
    const int matTire   = m.AddMaterial({spec.id + "_Tire",     ColorRGBA::FromSRGB8(22, 24, 28), 0.0f, 0.85f});
    const int matRim    = m.AddMaterial({spec.id + "_Rim",      ColorRGBA::FromSRGB8(196, 202, 210), 0.88f, 0.20f});
    const int matDisc   = m.AddMaterial({spec.id + "_Disc",     ColorRGBA::FromSRGB8(168, 174, 180), 0.85f, 0.32f});
    const int matCalip  = m.AddMaterial({spec.id + "_Caliper",  isGTI ? ColorRGBA::FromSRGB8(232, 24, 30) : ColorRGBA::FromSRGB8(110, 118, 126), 0.5f, 0.35f});
    const int matHead   = m.AddMaterial({spec.id + "_HeadLED",  ColorRGBA::FromSRGB8(242, 250, 255), 0.0f, 0.06f, {0.82f, 0.90f, 1.0f}});
    const int matTail   = m.AddMaterial({spec.id + "_TailLED",  ColorRGBA::FromSRGB8(236, 22, 28), 0.0f, 0.10f, {0.88f, 0.08f, 0.08f}});
    const int matPlateF = m.AddMaterial({"DZ_FrontPlateWhite",  ColorRGBA::FromSRGB8(248, 249, 250), 0.05f, 0.32f});
    const int matPlateR = m.AddMaterial({"DZ_RearPlateYellow",  ColorRGBA::FromSRGB8(250, 206, 22),  0.05f, 0.32f});
    const int matTaxi   = m.AddMaterial({"DZ_TaxiSign",         ColorRGBA::FromSRGB8(255, 218, 32),  0.0f, 0.18f, {0.65f, 0.52f, 0.06f}});

    const float L = spec.lengthM;
    const float W = spec.widthM;
    const float H = spec.heightM;
    const float wb = spec.wheelbaseM;
    const float wr = spec.wheelRadiusM;
    const float wheelX = W * 0.5f - 0.09f; // Flush sporty stance exposing rims & calipers cleanly
    const float groundCl = isStepway ? 0.22f : 0.16f;
    const float archTopY = wr * 1.68f;
    const float beltY = H * 0.60f;
    const float archHalfZ = wr * 1.24f;

    // 4 multi-spoke alloy wheels seated cleanly inside carved wheel arches
    b.AddWheelAssembly(matTire, matRim, matDisc, matCalip, {-wheelX, wr, -wb * 0.5f}, wr, 0.22f, true);
    b.AddWheelAssembly(matTire, matRim, matDisc, matCalip, { wheelX, wr, -wb * 0.5f}, wr, 0.22f, true);
    b.AddWheelAssembly(matTire, matRim, matDisc, matCalip, {-wheelX, wr,  wb * 0.5f}, wr, 0.22f, false);
    b.AddWheelAssembly(matTire, matRim, matDisc, matCalip, { wheelX, wr,  wb * 0.5f}, wr, 0.22f, false);

    // Narrow recessed inner chassis floor pan (dark wheel-well liner behind the tires)
    b.AddBox(matTrim, {0, (groundCl + archTopY) * 0.5f, 0}, {W * 0.68f, archTopY - groundCl, L * 0.94f});

    // Lower full-width body split into 3 segments so all 4 wheel arches are genuinely open!
    const float midLen = std::max(0.4f, wb - 2.0f * archHalfZ);
    const float frontStart = -L * 0.49f;
    const float frontEnd   = -wb * 0.5f - archHalfZ;
    const float rearStart  =  wb * 0.5f + archHalfZ;
    const float rearEnd    =  L * 0.49f;
    const float lowH       = archTopY - groundCl;
    const float lowCY      = groundCl + lowH * 0.5f;

    b.AddBox(matPaint, {0, lowCY, 0.0f}, {W, lowH, midLen});                                      // Center door sill
    b.AddBox(matTrim,  {0, groundCl + 0.05f, 0.0f}, {W * 1.01f, 0.10f, midLen * 1.01f});          // Black rocker skirt
    if (frontEnd > frontStart)
        b.AddBox(matPaint, {0, lowCY, (frontStart + frontEnd) * 0.5f}, {W * 0.98f, lowH, frontEnd - frontStart}); // Front bumper
    if (rearEnd > rearStart)
        b.AddBox(matPaint, {0, lowCY, (rearStart + rearEnd) * 0.5f},   {W * 0.98f, lowH, rearEnd - rearStart});   // Rear bumper

    // Upper full-length fender & waist beltline above wheel arches (-Z = front)
    b.AddFrustumBox(matPaint,
        {0, archTopY, 0.0f}, W, L * 0.98f,
        {0, beltY,    0.04f}, W * 0.94f, L * 0.92f);

    // Sculpted sloped hood
    b.AddFrustumBox(matPaint,
        {0, beltY - 0.12f, -L * 0.27f}, W * 0.92f, L * 0.34f,
        {0, beltY + 0.06f, -L * 0.19f}, W * 0.88f, L * 0.22f);

    // Upper greenhouse cabin (sleek hatch vs 3-box Symbol/Accent sedan!)
    const float cabBotZ = isSedan ? 0.16f : 0.34f;
    const float cabBotL = isSedan ? L * 0.49f : L * 0.56f;
    const float cabTopZ = isSedan ? 0.19f : 0.36f;
    const float cabTopL = isSedan ? L * 0.34f : L * 0.42f;
    b.AddFrustumBox(matGlass,
        {0, beltY - 0.01f, cabBotZ}, W * 0.86f, cabBotL,
        {0, H - 0.04f,     cabTopZ}, W * 0.72f, cabTopL);
    // Painted roof panel & A/B/C pillars
    b.AddBox(matPaint, {0, H - 0.025f, cabTopZ}, {W * 0.73f, 0.06f, cabTopL * 1.01f});
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matPaint, {s * W * 0.40f, (beltY + H) * 0.5f, cabTopZ - cabTopL * 0.02f}, {0.06f, H - beltY, 0.10f});
        // Side mirrors
        b.AddBox(matPaint, {s * (W * 0.54f), beltY + 0.12f, -L * 0.11f}, {0.17f, 0.11f, 0.14f});
        // Door handles
        b.AddBox(matChrome, {s * (W * 0.485f), beltY - 0.08f, -0.05f}, {0.03f, 0.035f, 0.14f});
        b.AddBox(matChrome, {s * (W * 0.485f), beltY - 0.08f,  0.76f}, {0.03f, 0.035f, 0.14f});
    }

    // Front radiator grille, emblem, GTI red stripe & crisp dual headlights
    b.AddBox(matTrim, {0, beltY - 0.24f, -L * 0.485f}, {W * 0.62f, 0.22f, 0.08f});
    b.AddBox(matChrome, {0, beltY - 0.21f, -L * 0.495f}, {0.16f, 0.16f, 0.04f});
    if (isGTI)
    {
        b.AddBox(matAccent, {0, beltY - 0.20f, -L * 0.493f}, {W * 0.64f, 0.042f, 0.04f}); // Iconic Golf GTI red bar
        b.AddBox(matPaint,  {0, H - 0.04f, cabTopZ + cabTopL * 0.56f}, {W * 0.74f, 0.05f, 0.22f}, 0, Core::DegToRad(-12.0f)); // Hatch spoiler
        b.AddCylinderBetween(matChrome, {-0.52f, groundCl + 0.08f, L * 0.45f}, {-0.52f, groundCl + 0.08f, L * 0.51f}, 0.045f, 0.045f, 10);
        b.AddCylinderBetween(matChrome, { 0.52f, groundCl + 0.08f, L * 0.45f}, { 0.52f, groundCl + 0.08f, L * 0.51f}, 0.045f, 0.045f, 10);
    }
    if (isStepway)
    {
        // Signature Sandero Stepway roof rails & protective wheel arch cladding
        for (int s = -1; s <= 1; s += 2)
        {
            b.AddBox(matChrome, {s * W * 0.33f, H + 0.055f, cabTopZ}, {0.05f, 0.05f, cabTopL * 0.90f});
            b.AddBox(matTrim,   {s * W * 0.495f, groundCl + 0.12f, 0}, {0.06f, 0.16f, L * 0.88f});
        }
    }

    // Headlights & Taillights
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matHead, {s * W * 0.34f, beltY - 0.16f, -L * 0.478f}, {0.36f, 0.15f, 0.10f});
        b.AddBox(matTail, {s * W * 0.35f, beltY - 0.10f,  L * 0.478f}, {0.38f, 0.16f, 0.09f});
    }

    // Official Algerian 520 x 110 mm License Plates: WHITE front, YELLOW rear!
    b.AddBox(matPlateF, {0, groundCl + 0.24f, -L * 0.494f}, {0.52f, 0.11f, 0.02f});
    b.AddBox(matPlateR, {0, groundCl + 0.34f,  L * 0.494f}, {0.52f, 0.11f, 0.02f});

    // Algiers Yellow Taxi luminous roof sign (Renault Symbol Taxi DZ)
    if (spec.isTaxi)
    {
        b.AddBox(matTrim, {0, H + 0.03f, cabTopZ - 0.12f}, {0.54f, 0.04f, 0.20f});
        b.AddFrustumBox(matTaxi, {0, H + 0.05f, cabTopZ - 0.12f}, 0.50f, 0.18f, {0, H + 0.18f, cabTopZ - 0.12f}, 0.38f, 0.12f);
    }

    return m;
}

// ============================================================================
// 10. OKAPI / KRONDARI FOLDING KNIFE (سكين كرونداري الأصلي بالهلال والنجوم والحلقة)
//     Verified KO9070 specs: 140mm cherry wood handle + 100mm 1055 carbon blade + pull-ring lock
// ============================================================================
inline SceneModel BuildWeaponKrondari()
{
    SceneModel m;
    m.name = "Weapon_Krondari";
    MeshBuilder b(m);

    const int matWood  = m.AddMaterial({"Krondari_CherryWood", ColorRGBA::FromSRGB8(104, 34, 22),   0.04f, 0.48f});
    const int matSteel = m.AddMaterial({"Krondari_1055Steel",  ColorRGBA::FromSRGB8(216, 222, 228), 0.96f, 0.14f});
    const int matDarkS = m.AddMaterial({"Krondari_SpringLock", ColorRGBA::FromSRGB8(152, 158, 166), 0.90f, 0.28f});
    const int matBrass = m.AddMaterial({"Krondari_BrassInlay", ColorRGBA::FromSRGB8(236, 194, 52),  0.95f, 0.18f});

    // Gently arched stabilized cherry-wood handle (scaled cleanly in meters, total ~0.24m)
    b.AddBox(matWood, {0, 0.0f,  0.03f}, {0.014f, 0.024f, 0.075f}, 0, Core::DegToRad(3.0f));
    b.AddBox(matWood, {0, -0.004f, 0.095f}, {0.013f, 0.020f, 0.068f}, 0, Core::DegToRad(-6.0f));
    // Metal bolster collar + pivot rivet
    b.AddBox(matDarkS, {0, 0.002f, -0.008f}, {0.016f, 0.025f, 0.016f});
    b.AddCylinderX(matBrass, {0, 0.002f, -0.008f}, 0.004f, 0.018f, 10);

    // Signature brass crescent moon & 3 stars inlaid on both sides of the cherry handle!
    for (int s = -1; s <= 1; s += 2)
    {
        const float sx = s * 0.0074f;
        b.AddSphere(matBrass, {sx, 0.001f, 0.022f}, 0.0014f, 0.0055f, 0.0055f, 6, 8);
        b.AddBox(matBrass, {sx, 0.001f, 0.045f}, {0.0016f, 0.0055f, 0.0055f}, 0, Core::DegToRad(45.0f));
        b.AddBox(matBrass, {sx, 0.000f, 0.064f}, {0.0016f, 0.0055f, 0.0055f}, 0, Core::DegToRad(45.0f));
        b.AddBox(matBrass, {sx, -0.002f, 0.083f}, {0.0016f, 0.0055f, 0.0055f}, 0, Core::DegToRad(45.0f));
    }

    // External dorsal flat lockback ratchet spring strap + iconic pull-ring release!
    b.AddBox(matDarkS, {0, 0.014f, 0.042f}, {0.009f, 0.004f, 0.105f});
    b.AddTorusX(matDarkS, {0, 0.024f, -0.002f}, 0.012f, 0.0022f, 16, 8);

    // 1055 high-carbon mirror clip-point blade (-Z forward, 102 mm length) with beveled edge
    b.AddFrustumBox(matSteel,
        {0, -0.008f, -0.056f}, 0.0012f, 0.082f,
        {0,  0.011f, -0.052f}, 0.0038f, 0.076f);
    // Sharp clip-point tip pyramid
    b.AddTri(matSteel, {-0.0019f, 0.011f, -0.090f}, {0.0019f, 0.011f, -0.090f}, {0, 0.001f, -0.118f});
    b.AddTri(matSteel, { 0.0019f, 0.011f, -0.090f}, {0.0006f,-0.008f, -0.097f}, {0, 0.001f, -0.118f});
    b.AddTri(matSteel, {-0.0006f,-0.008f, -0.097f}, {-0.0019f,0.011f, -0.090f}, {0, 0.001f, -0.118f});
    b.AddTri(matSteel, { 0.0006f,-0.008f, -0.097f}, {-0.0006f,-0.008f,-0.097f}, {0, 0.001f, -0.118f});

    return m;
}

// ============================================================================
// 11. 9MM TACTICAL SEMI-AUTO SIDEARM PISTOL
// ============================================================================
inline SceneModel BuildWeaponPistol9mm()
{
    SceneModel m;
    m.name = "Weapon_Pistol9mm";
    MeshBuilder b(m);

    const int matSlide  = m.AddMaterial({"Pistol_GunmetalSlide", ColorRGBA::FromSRGB8(52, 58, 66),   0.88f, 0.28f});
    const int matFrame  = m.AddMaterial({"Pistol_PolymerFrame",  ColorRGBA::FromSRGB8(24, 26, 30),   0.10f, 0.70f});
    const int matBarrel = m.AddMaterial({"Pistol_SteelBarrel",   ColorRGBA::FromSRGB8(146, 152, 160),0.94f, 0.22f});
    const int matSight  = m.AddMaterial({"Pistol_SightDot",      ColorRGBA::FromSRGB8(240, 255, 240),0.0f, 0.15f, {0.3f, 0.9f, 0.3f}});

    // Upper slide (-Z = muzzle)
    b.AddBox(matSlide, {0, 0.022f, -0.02f}, {0.026f, 0.026f, 0.186f});
    // Rear slide serrations
    for (int i = 0; i < 6; ++i)
    {
        b.AddBox(matFrame, {0, 0.022f, 0.025f + i * 0.007f}, {0.0272f, 0.020f, 0.0024f});
    }
    // Exposed barrel chamber & muzzle crown
    b.AddBox(matBarrel, {0, 0.028f, -0.015f}, {0.016f, 0.016f, 0.032f});
    b.AddCylinderBetween(matBarrel, {0, 0.022f, -0.105f}, {0, 0.022f, -0.118f}, 0.007f, 0.007f, 10);
    // Glowing tritium 3-dot iron sights
    b.AddBox(matSight, {0, 0.038f, -0.104f}, {0.004f, 0.006f, 0.006f});
    b.AddBox(matSight, {-0.007f, 0.038f, 0.062f}, {0.004f, 0.006f, 0.006f});
    b.AddBox(matSight, { 0.007f, 0.038f, 0.062f}, {0.004f, 0.006f, 0.006f});

    // Polymer lower dust cover + Picatinny rail + angled ergonomic grip + mag base
    b.AddBox(matFrame, {0, 0.002f, -0.018f}, {0.024f, 0.016f, 0.175f});
    b.AddBox(matFrame, {0, -0.052f, 0.048f}, {0.028f, 0.104f, 0.048f}, 0, Core::DegToRad(-17.0f));
    b.AddBox(matSlide, {0, -0.104f, 0.063f}, {0.031f, 0.011f, 0.054f}, 0, Core::DegToRad(-17.0f));
    // Trigger guard & trigger
    b.AddBox(matFrame, {0, -0.026f, -0.005f}, {0.012f, 0.005f, 0.048f});
    b.AddBox(matFrame, {0, -0.014f, -0.028f}, {0.012f, 0.024f, 0.005f});
    b.AddBox(matBarrel,{0, -0.013f,  0.003f}, {0.005f, 0.018f, 0.006f}, 0, Core::DegToRad(24.0f));

    return m;
}

// ============================================================================
// 12. STREET PROPS: PALM TREE (Jardin d'Essai), LAMPPOST, TRAFFIC LIGHT & DODANE
// ============================================================================
inline SceneModel BuildPropPalmTree()
{
    SceneModel m;
    m.name = "Prop_PalmTree";
    MeshBuilder b(m);
    const int matTrunk = m.AddMaterial({"Palm_Bark",  ColorRGBA::FromSRGB8(122, 88, 54), 0.0f, 0.88f});
    const int matLeaf  = m.AddMaterial({"Palm_Frond", ColorRGBA::FromSRGB8(24, 146, 52), 0.0f, 0.62f, {0,0,0}, true});

    constexpr int segs = 10;
    Vec3 prev{0, 0, 0};
    for (int i = 1; i <= segs; ++i)
    {
        const float u = static_cast<float>(i) / segs;
        Vec3 cur{std::sin(u * 1.4f) * 0.45f, u * 9.5f, std::cos(u * 1.1f) * 0.25f - 0.25f};
        b.AddCylinderBetween(matTrunk, prev, cur, Core::Lerp(0.46f, 0.24f, (i - 1) / float(segs)), Core::Lerp(0.46f, 0.24f, u), 9);
        prev = cur;
    }
    for (int f = 0; f < 14; ++f)
    {
        const float a = (static_cast<float>(f) / 14.0f) * Core::kTwoPi;
        const float pitch = (f % 2 == 0) ? 0.35f : -0.15f;
        const Vec3 dir{std::cos(a), 0, std::sin(a)};
        const Vec3 tan{-std::sin(a), 0, std::cos(a)};
        Vec3 p0 = prev;
        Vec3 p1 = prev + dir * 1.6f + Vec3{0, 0.7f + pitch, 0};
        Vec3 p2 = prev + dir * 3.3f + Vec3{0, 0.1f + pitch * 0.5f, 0};
        Vec3 p3 = prev + dir * 4.4f + Vec3{0, -0.95f, 0};
        b.AddQuad(matLeaf, p0 - tan * 0.12f, p0 + tan * 0.12f, p1 + tan * 0.52f, p1 - tan * 0.52f);
        b.AddQuad(matLeaf, p1 - tan * 0.52f, p1 + tan * 0.52f, p2 + tan * 0.40f, p2 - tan * 0.40f);
        b.AddTri (matLeaf, p2 - tan * 0.40f, p2 + tan * 0.40f, p3);
    }
    return m;
}

inline SceneModel BuildPropLamppost()
{
    SceneModel m;
    m.name = "Prop_Lamppost";
    MeshBuilder b(m);
    const int matIron = m.AddMaterial({"Lamp_AlgiersGreen", ColorRGBA::FromSRGB8(24, 58, 46), 0.75f, 0.38f});
    const int matGlow = m.AddMaterial({"Lamp_WarmLED",      ColorRGBA::FromSRGB8(255, 232, 174), 0.0f, 0.1f, {1.0f, 0.85f, 0.52f}});

    b.AddCylinderY(matIron, {0, 0, 0}, 0.24f, 0.16f, 0.85f, 8);
    b.AddCylinderY(matIron, {0, 0.85f, 0}, 0.11f, 0.07f, 6.2f, 8);
    b.AddCylinderBetween(matIron, {0, 6.95f, 0}, {1.25f, 7.25f, 0}, 0.06f, 0.045f, 8);
    b.AddBox(matIron, {1.35f, 7.28f, 0}, {0.55f, 0.12f, 0.26f});
    b.AddBox(matGlow, {1.35f, 7.20f, 0}, {0.42f, 0.06f, 0.18f});
    return m;
}

// ============================================================================
// 12B. ROAD BARRIERS, GUARDRAILS & ALGERIAN POLICE CHECKPOINT ("حواجز وباراج أمني")
// ============================================================================
inline SceneModel BuildJerseyBarrier()
{
    SceneModel m;
    m.name = "Prop_JerseyBarrier";
    MeshBuilder b(m);
    const int matConc   = m.AddMaterial({"Barrier_Concrete",    ColorRGBA::FromSRGB8(138, 134, 124), 0.0f, 0.86f});
    const int matDark   = m.AddMaterial({"Barrier_StripeBlack", ColorRGBA::FromSRGB8(24, 26, 30),    0.0f, 0.72f});
    const int matYellow = m.AddMaterial({"Barrier_StripeYel",   ColorRGBA::FromSRGB8(242, 186, 16),  0.08f, 0.34f});
    const int matRed    = m.AddMaterial({"Barrier_ReflectRed",  ColorRGBA::FromSRGB8(224, 28, 34),   0.12f, 0.20f, {0.45f, 0.04f, 0.04f}});

    // Authentic trapezoidal New-Jersey highway concrete barrier profile (3.2m long x 0.94m tall)
    b.AddFrustumBox(matConc, {0, 0.0f,  0}, 3.2f, 0.64f, {0, 0.26f, 0}, 3.16f, 0.44f);
    b.AddFrustumBox(matConc, {0, 0.26f, 0}, 3.16f, 0.44f,{0, 0.92f, 0}, 3.10f, 0.22f);
    // Crisp high-visibility yellow & charcoal hazard stripes along upper face
    for (int i = 0; i < 6; ++i)
    {
        const float x = -1.25f + i * 0.50f;
        const int sm = (i % 2 == 0) ? matYellow : matDark;
        b.AddBox(sm, {x, 0.76f,  0.145f}, {0.48f, 0.20f, 0.03f});
        b.AddBox(sm, {x, 0.76f, -0.145f}, {0.48f, 0.20f, 0.03f});
    }
    // Top reflective amber/red delineator markers
    b.AddBox(matRed,    {-1.25f, 0.98f, 0}, {0.14f, 0.12f, 0.08f});
    b.AddBox(matYellow, { 0.00f, 0.98f, 0}, {0.14f, 0.12f, 0.08f});
    b.AddBox(matRed,    { 1.25f, 0.98f, 0}, {0.14f, 0.12f, 0.08f});
    return m;
}

inline SceneModel BuildSteelGuardrail()
{
    SceneModel m;
    m.name = "Prop_SteelGuardrail";
    MeshBuilder b(m);
    const int matSteel = m.AddMaterial({"Guard_GalvSteel",  ColorRGBA::FromSRGB8(142, 150, 158), 0.78f, 0.40f});
    const int matPost  = m.AddMaterial({"Guard_DarkPost",   ColorRGBA::FromSRGB8(64, 70, 78),    0.82f, 0.46f});
    const int matRefl  = m.AddMaterial({"Guard_Reflector",  ColorRGBA::FromSRGB8(244, 62, 22),   0.15f, 0.18f, {0.55f, 0.12f, 0.02f}});
    const int matWhite = m.AddMaterial({"Guard_ReflWhite",  ColorRGBA::FromSRGB8(226, 232, 238), 0.15f, 0.22f, {0.22f, 0.24f, 0.26f}});

    // W-beam corrugated highway guardrail (4.2m span) + 3 sturdy steel I-beam posts
    for (int p = -1; p <= 1; ++p)
    {
        const float px = p * 1.85f;
        b.AddBox(matPost, {px, 0.44f, -0.12f}, {0.11f, 0.88f, 0.14f});
        b.AddBox(matPost, {px, 0.62f, -0.02f}, {0.10f, 0.30f, 0.10f}); // Spacer block
    }
    // Dual sculpted W-beam steel corrugation ridges
    b.AddBox(matSteel, {0, 0.72f, 0.06f}, {4.24f, 0.12f, 0.06f});
    b.AddBox(matPost,  {0, 0.62f, 0.03f}, {4.24f, 0.08f, 0.04f});
    b.AddBox(matSteel, {0, 0.52f, 0.06f}, {4.24f, 0.12f, 0.06f});
    // High-visibility road reflectors on every post
    b.AddBox(matRefl,  {-1.85f, 0.90f, 0.04f}, {0.12f, 0.09f, 0.04f});
    b.AddBox(matWhite, { 0.00f, 0.90f, 0.04f}, {0.12f, 0.09f, 0.04f});
    b.AddBox(matRefl,  { 1.85f, 0.90f, 0.04f}, {0.12f, 0.09f, 0.04f});
    return m;
}

inline SceneModel BuildPoliceBarrage()
{
    SceneModel m;
    m.name = "Prop_PoliceBarrage";
    MeshBuilder b(m);
    const int matRed    = m.AddMaterial({"Barrage_Red",      ColorRGBA::FromSRGB8(212, 24, 34),   0.08f, 0.36f});
    const int matWhite  = m.AddMaterial({"Barrage_OffWhite", ColorRGBA::FromSRGB8(216, 218, 216), 0.05f, 0.44f});
    const int matBlue   = m.AddMaterial({"Barrage_PoliceBl", ColorRGBA::FromSRGB8(12, 58, 146),   0.25f, 0.34f});
    const int matDark   = m.AddMaterial({"Barrage_DarkIron", ColorRGBA::FromSRGB8(32, 36, 44),    0.78f, 0.44f});
    const int matGlass  = m.AddMaterial({"Barrage_Glass",    ColorRGBA::FromSRGB8(28, 62, 96),    0.22f, 0.10f});
    const int matOrange = m.AddMaterial({"Barrage_ConeOrg",  ColorRGBA::FromSRGB8(244, 96, 12),   0.04f, 0.38f});
    const int matLedB   = m.AddMaterial({"Barrage_LedBlue",  ColorRGBA::FromSRGB8(24, 132, 255),  0.0f, 0.10f, {0.25f, 1.35f, 3.2f}});
    const int matLedR   = m.AddMaterial({"Barrage_LedRed",   ColorRGBA::FromSRGB8(255, 34, 34),   0.0f, 0.10f, {3.0f, 0.22f, 0.18f}});

    // Algerian DGSN roadside checkpoint booth (positioned neatly on right shoulder x = +4.8m so road stays drivable!)
    b.AddBox(matWhite, {4.8f, 1.25f, 0}, {2.2f, 2.5f, 2.2f});
    b.AddBox(matBlue,  {4.8f, 0.55f, 0}, {2.28f, 1.1f, 2.28f});
    b.AddBox(matGlass, {4.8f, 1.72f, 0}, {2.26f, 0.85f, 1.65f});
    b.AddBox(matGlass, {4.8f, 1.72f, 0}, {1.65f, 0.85f, 2.26f});
    b.AddBox(matBlue,  {4.8f, 2.62f, 0}, {2.65f, 0.28f, 2.65f});
    // Flashing Police Blue/Red roof lightbar
    b.AddBox(matDark,  {4.8f, 2.82f, 0}, {1.15f, 0.12f, 0.32f});
    b.AddBox(matLedB,  {4.42f,2.90f, 0}, {0.42f, 0.18f, 0.28f});
    b.AddBox(matLedR,  {5.18f,2.90f, 0}, {0.42f, 0.18f, 0.28f});

    // Red-and-white striped partial chicane barricade on BOTH road shoulders (leaves wide 4.8m central drive-through lane!)
    for (int side = -1; side <= 1; side += 2)
    {
        const float bx = side * 4.4f;
        const float bz = (side < 0) ? -1.4f : 1.9f;
        b.AddBox(matDark, {bx - 1.1f, 0.50f, bz}, {0.10f, 1.0f, 0.65f});
        b.AddBox(matDark, {bx + 1.1f, 0.50f, bz}, {0.10f, 1.0f, 0.65f});
        for (int s = 0; s < 6; ++s)
        {
            b.AddBox((s % 2 == 0) ? matRed : matWhite, {bx - 1.05f + s * 0.42f, 0.86f, bz}, {0.42f, 0.28f, 0.08f});
        }
        // Overhead warning beacon cap on inner end of barricade
        b.AddSphere((side < 0) ? matLedB : matLedR, {bx - side * 1.1f, 1.12f, bz}, 0.11f, 0.13f, 0.11f, 6, 8);
    }

    // Raised/angled red-and-white counterweighted boom barrier pole on right shoulder
    b.AddBox(matBlue, {3.15f, 0.58f, 0.0f}, {0.44f, 1.16f, 0.44f});
    for (int s = 0; s < 6; ++s)
    {
        const float d = 0.45f + s * 0.52f;
        b.AddBox((s % 2 == 0) ? matRed : matWhite,
                 {3.15f - d * 0.72f, 1.05f + d * 0.68f, 0.0f},
                 {0.52f, 0.11f, 0.09f}, 0.0f, 0.0f, Core::DegToRad(-43.0f));
    }

    // 4 Weighted Orange Reflective Traffic Cones guiding cars cleanly through the chicane
    const float conePos[4][2] = {{-2.6f, -3.2f}, {-2.6f, 0.4f}, {2.6f, 3.6f}, {2.6f, -1.8f}};
    for (const auto& cp : conePos)
    {
        b.AddBox(matDark,        {cp[0], 0.03f, cp[1]}, {0.44f, 0.06f, 0.44f});
        b.AddCylinderY(matOrange,{cp[0], 0.06f, cp[1]}, 0.17f, 0.035f, 0.66f, 10);
        b.AddCylinderY(matWhite, {cp[0], 0.36f, cp[1]}, 0.115f, 0.085f, 0.15f, 10);
    }
    return m;
}

inline SceneModel BuildStoneBollard()
{
    SceneModel m;
    m.name = "Prop_StoneBollard";
    MeshBuilder b(m);
    const int matStone = m.AddMaterial({"Bollard_Granite", ColorRGBA::FromSRGB8(122, 118, 110), 0.0f, 0.76f});
    const int matIron  = m.AddMaterial({"Bollard_Iron",    ColorRGBA::FromSRGB8(28, 34, 42),    0.82f, 0.34f});
    const int matBrass = m.AddMaterial({"Bollard_Brass",   ColorRGBA::FromSRGB8(216, 174, 46),  0.92f, 0.22f});
    b.AddCylinderY(matStone, {0, 0.0f,  0}, 0.24f, 0.20f, 0.22f, 10);
    b.AddCylinderY(matIron,  {0, 0.22f, 0}, 0.12f, 0.10f, 0.68f, 10);
    b.AddCylinderY(matBrass, {0, 0.80f, 0}, 0.125f, 0.125f, 0.07f, 10);
    b.AddSphere(matIron,     {0, 0.94f, 0}, 0.13f, 0.12f, 0.13f, 6, 10);
    return m;
}

// ============================================================================
// 12B. AUTHENTIC ALGIERS 4x3m & 8x3m ROADSIDE BILLBOARD MONOPOLE + HIGHWAY GANTRY + BUS SHELTER
// ============================================================================
inline SceneModel BuildBillboardStand(float panelW = 8.4f, float panelH = 3.8f, float poleH = 4.2f)
{
    SceneModel m;
    m.name = "Prop_AlgiersBillboard";
    MeshBuilder b(m);
    const int matSteel = m.AddMaterial({"Billboard_GalvSteel", ColorRGBA::FromSRGB8(92, 98, 106),   0.82f, 0.38f});
    const int matFrame = m.AddMaterial({"Billboard_DarkFrame", ColorRGBA::FromSRGB8(28, 32, 38),    0.65f, 0.40f});
    const int matConc  = m.AddMaterial({"Billboard_Plinth",    ColorRGBA::FromSRGB8(138, 134, 126), 0.0f,  0.86f});
    const int matLamp  = m.AddMaterial({"Billboard_FloodLED",  ColorRGBA::FromSRGB8(248, 246, 232), 0.0f,  0.12f, {1.1f, 1.05f, 0.92f}});

    // Reinforced concrete footing plinth + sturdy central steel monopole column
    b.AddBox(matConc, {0, 0.35f, 0}, {1.6f, 0.70f, 1.6f});
    b.AddCylinderY(matSteel, {0, 0.65f, 0}, 0.36f, 0.30f, poleH + panelH * 0.45f, 14);
    b.AddBox(matFrame, {0, poleH + panelH * 0.5f, 0}, {panelW + 0.42f, panelH + 0.42f, 0.34f});
    // Maintenance catwalk bar + 3 overhead billboard floodlights front & back
    b.AddBox(matSteel, {0, poleH - 0.18f, 0.58f},  {panelW * 0.92f, 0.08f, 0.52f});
    b.AddBox(matSteel, {0, poleH - 0.18f, -0.58f}, {panelW * 0.92f, 0.08f, 0.52f});
    for (int l = -1; l <= 1; ++l)
    {
        const float lx = l * (panelW * 0.30f);
        for (int s = -1; s <= 1; s += 2)
        {
            b.AddCylinderBetween(matSteel, {lx, poleH + panelH + 0.16f, s * 0.18f},
                                           {lx, poleH + panelH + 0.42f, s * 1.15f}, 0.03f, 0.025f, 6);
            b.AddBox(matFrame, {lx, poleH + panelH + 0.38f, s * 1.20f}, {0.38f, 0.14f, 0.24f});
            b.AddBox(matLamp,  {lx, poleH + panelH + 0.30f, s * 1.16f}, {0.32f, 0.04f, 0.18f});
        }
    }
    return m;
}

inline SceneModel BuildHighwayGantry(float spanW = 19.6f, float clearH = 6.2f, float signW = 11.4f, float signH = 3.2f)
{
    SceneModel m;
    m.name = "Prop_AlgiersHighwayGantry";
    MeshBuilder b(m);
    const int matSteel = m.AddMaterial({"Gantry_GalvSteel", ColorRGBA::FromSRGB8(132, 138, 146), 0.86f, 0.34f});
    const int matConc  = m.AddMaterial({"Gantry_FootConc",  ColorRGBA::FromSRGB8(142, 138, 130), 0.0f,  0.86f});
    const int matBack  = m.AddMaterial({"Gantry_SignBack",  ColorRGBA::FromSRGB8(52, 58, 66),    0.65f, 0.42f});

    const float hx = spanW * 0.5f;
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matConc, {s * hx, 0.55f, 0}, {1.25f, 1.10f, 1.45f});
        b.AddCylinderY(matSteel, {s * hx, 1.0f, -0.35f}, 0.22f, 0.20f, clearH + 1.8f, 12);
        b.AddCylinderY(matSteel, {s * hx, 1.0f,  0.35f}, 0.22f, 0.20f, clearH + 1.8f, 12);
        for (int k = 0; k < 5; ++k)
            b.AddBox(matSteel, {s * hx, 1.8f + k * 1.35f, 0}, {0.14f, 0.14f, 0.72f});
    }
    // Dual truss beam spanning across boulevard (zero vehicle clearance hazard at 6.2m!)
    b.AddCylinderBetween(matSteel, {-hx, clearH + 0.6f, -0.35f}, {hx, clearH + 0.6f, -0.35f}, 0.14f, 0.14f, 10);
    b.AddCylinderBetween(matSteel, {-hx, clearH + 0.6f,  0.35f}, {hx, clearH + 0.6f,  0.35f}, 0.14f, 0.14f, 10);
    b.AddCylinderBetween(matSteel, {-hx, clearH + 2.2f, -0.35f}, {hx, clearH + 2.2f, -0.35f}, 0.14f, 0.14f, 10);
    b.AddCylinderBetween(matSteel, {-hx, clearH + 2.2f,  0.35f}, {hx, clearH + 2.2f,  0.35f}, 0.14f, 0.14f, 10);
    for (int t = -6; t <= 6; ++t)
    {
        const float tx = t * (spanW / 13.0f);
        b.AddBox(matSteel, {tx, clearH + 1.4f, 0}, {0.10f, 1.6f, 0.72f});
    }
    b.AddBox(matBack, {0, clearH + 1.45f, 0}, {signW + 0.28f, signH + 0.28f, 0.22f});
    return m;
}

inline SceneModel BuildBusStopShelter()
{
    SceneModel m;
    m.name = "Prop_AlgiersBusShelter";
    MeshBuilder b(m);
    const int matMetal = m.AddMaterial({"ETUSA_Frame", ColorRGBA::FromSRGB8(24, 62, 114), 0.72f, 0.34f});
    const int matGlass = m.AddMaterial({"ETUSA_Glass", ColorRGBA::FromSRGB8(180, 212, 232, 110), 0.1f, 0.06f, {0,0,0}, true, true});
    const int matWood  = m.AddMaterial({"ETUSA_Bench", ColorRGBA::FromSRGB8(122, 74, 34), 0.0f, 0.72f});
    const int matLight = m.AddMaterial({"ETUSA_LED",   ColorRGBA::FromSRGB8(246, 248, 255), 0.0f, 0.1f, {0.9f, 0.96f, 1.1f}});
    // Roof canopy + rear steel pillars + curved glass + wooden waiting bench + side ad lightbox
    b.AddBox(matMetal, {0, 2.55f, 0.12f}, {4.4f, 0.16f, 1.65f});
    b.AddBox(matLight, {0, 2.45f, 0.12f}, {3.6f, 0.04f, 0.25f});
    for (int p = -1; p <= 1; ++p)
        b.AddBox(matMetal, {p * 1.95f, 1.25f, -0.58f}, {0.11f, 2.5f, 0.11f});
    b.AddBox(matGlass, {0, 1.35f, -0.58f}, {3.8f, 1.95f, 0.04f});
    b.AddBox(matWood,  {-0.45f, 0.48f, -0.18f}, {2.4f, 0.08f, 0.46f});
    b.AddBox(matMetal, {-1.35f, 0.24f, -0.18f}, {0.08f, 0.48f, 0.38f});
    b.AddBox(matMetal, { 0.45f, 0.24f, -0.18f}, {0.08f, 0.48f, 0.38f});
    // Vertical glowing street-side ad cabinet (MUPI lightbox) on right end (+X)
    b.AddBox(matMetal, {2.12f, 1.30f, 0.06f}, {0.22f, 2.35f, 1.38f});
    return m;
}

// ============================================================================
// 13. FULL ASSEMBLED ALGIERS NEIGHBORHOOD CHUNK (El Madania + Maqam Echahid + Mosque + Barriers + TMAX + Cars)
// ============================================================================
inline SceneModel BuildAlgiersDistrictShowcase()
{
    SceneModel scene;
    scene.name = "AlgiersDistrictChunk";
    MeshBuilder b(scene);

    // Rich balanced slate-granite plaza, deep charcoal asphalt & lush emerald grass (ZERO white washout!)
    const int matPlaza   = scene.AddMaterial({"Ground_Plaza",   ColorRGBA::FromSRGB8(116, 116, 112), 0.0f, 0.70f});
    const int matPlazaB  = scene.AddMaterial({"Ground_PlazaB",  ColorRGBA::FromSRGB8(146, 134, 114), 0.0f, 0.68f});
    const int matAsphalt = scene.AddMaterial({"Road_Asphalt",   ColorRGBA::FromSRGB8(40, 44, 50),    0.0f, 0.84f});
    const int matLine    = scene.AddMaterial({"Road_WhiteLine", ColorRGBA::FromSRGB8(218, 220, 214), 0.0f, 0.56f});
    const int matDodaneY = scene.AddMaterial({"Dodane_Yellow",  ColorRGBA::FromSRGB8(242, 190, 16),  0.0f, 0.42f});
    const int matGrass   = scene.AddMaterial({"Park_Grass",     ColorRGBA::FromSRGB8(34, 108, 42),   0.0f, 0.90f});
    const int matSea     = scene.AddMaterial({"Algiers_BaySea", ColorRGBA::FromSRGB8(10, 96, 178),   0.16f, 0.10f});
    const int matCurb    = scene.AddMaterial({"Sidewalk_Curb",  ColorRGBA::FromSRGB8(128, 124, 116), 0.0f, 0.80f});

    // Ground plaza checker tiles, deep lush green hillside & sapphire Algiers Bay
    b.AddBox(matGrass,   {0, -0.55f, 0}, {320.0f, 1.0f, 320.0f});
    for (int gx = -5; gx <= 5; ++gx)
    {
        for (int gz = -5; gz <= 5; ++gz)
        {
            b.AddBox(((gx + gz) & 1) ? matPlaza : matPlazaB, {gx * 10.5f, -0.05f, gz * 10.5f}, {10.35f, 0.12f, 10.35f});
        }
    }
    b.AddBox(matSea,     {0, -6.0f, -240.0f}, {520.0f, 0.5f, 220.0f});

    // Main sunlit Algiers boulevard running past Maqam Echahid, Mosque & Cafe El Bahdja
    b.AddBox(matAsphalt, {0, 0.04f, 44.0f}, {260.0f, 0.08f, 12.0f});
    b.AddBox(matCurb,    {0, 0.14f, 37.5f}, {260.0f, 0.24f, 1.4f});
    b.AddBox(matCurb,    {0, 0.14f, 50.5f}, {260.0f, 0.24f, 1.4f});
    for (int d = -14; d <= 14; ++d)
    {
        b.AddBox(matLine, {d * 8.0f, 0.095f, 44.0f}, {3.8f, 0.02f, 0.18f});
    }
    // Authentic yellow/black Algerian "dodane" speedbump
    for (int s = 0; s < 10; ++s)
    {
        b.AddBox((s % 2 == 0) ? matDodaneY : matAsphalt,
                 {-12.0f, 0.11f, 38.8f + s * 1.15f}, {0.85f, 0.12f, 1.15f});
    }

    // Centerpiece: Museum-Grade Authentic 92m Maqam Echahid!
    b.AppendModel(BuildMaqamEchahid(), {{0, 0, -18.0f}, 0, 0, 0, {1, 1, 1}});

    // Authentic Maghrebi Mosque on the right overlooking the avenue
    b.AppendModel(BuildAlgiersMosque(), {{46.0f, 0, 18.0f}, Core::DegToRad(-18.0f), 0, 0, {1, 1, 1}});

    // Full 4-sided Cafe El Bahdja & Haussmannian Algiers apartment blocks (ZERO blank white walls!)
    auto cafe = BuildAlgiersHaussmannBuilding(true);
    auto bldg = BuildAlgiersHaussmannBuilding(false);
    auto casb = BuildAlgiersCasbahHouse();
    b.AppendModel(cafe, {{-38.0f, 0, 20.0f}, Core::DegToRad(14.0f), 0, 0, {1, 1, 1}});
    b.AppendModel(bldg, {{-58.0f, 0, 24.0f}, Core::DegToRad(6.0f),  0, 0, {1, 1, 1}});
    b.AppendModel(bldg, {{ 44.0f, 0, 62.0f}, Core::DegToRad(180.0f),0, 0, {1, 1, 1}});
    b.AppendModel(cafe, {{-44.0f, 0, 62.0f}, Core::DegToRad(180.0f),0, 0, {1, 1, 1}});
    b.AppendModel(casb, {{-48.0f, 0, -6.0f}, Core::DegToRad(28.0f), 0, 0, {1, 1, 1}});

    // Realistic Jersey concrete barriers, steel guardrails & Algerian Police Barrage checkpoint!
    auto jersey = BuildJerseyBarrier();
    auto guard  = BuildSteelGuardrail();
    for (int j = 0; j < 4; ++j)
    {
        b.AppendModel(jersey, {{-28.0f - j * 3.4f, 0.24f, 51.0f}, 0, 0, 0, {1, 1, 1}});
        b.AppendModel(jersey, {{ 20.0f + j * 3.4f, 0.24f, 51.0f}, 0, 0, 0, {1, 1, 1}});
    }
    for (int g = -3; g <= 3; ++g)
    {
        if (std::abs(g) <= 1) continue;
        b.AppendModel(guard, {{g * 4.4f, 0.22f, 36.8f}, 0, 0, 0, {1, 1, 1}});
    }
    b.AppendModel(BuildPoliceBarrage(), {{28.0f, 0.08f, 44.0f}, Core::DegToRad(90.0f), 0, 0, {1, 1, 1}});

    // Iconic vehicles & Lacoste Hero parked in the sunlit foreground
    const auto cars = Core::GetAlgerianCarCatalog();
    b.AppendModel(BuildHeroLacoste(),        {{ 1.2f, 0.08f, 41.2f}, Core::DegToRad(18.0f), 0, 0, {1, 1, 1}});
    b.AppendModel(BuildYamahaTMAX560(),      {{ 3.1f, 0.08f, 41.4f}, Core::DegToRad(-55.0f), 0, 0, {1, 1, 1}});
    b.AppendModel(BuildAlgerianCar(cars[0]), {{-4.5f, 0.08f, 41.6f}, Core::DegToRad(84.0f), 0, 0, {1, 1, 1}});
    b.AppendModel(BuildAlgerianCar(cars[2]), {{10.5f, 0.08f, 46.2f}, Core::DegToRad(-88.0f),0, 0, {1, 1, 1}});
    b.AppendModel(BuildAlgerianCar(cars[3]), {{-18.0f,0.08f, 46.2f}, Core::DegToRad(90.0f), 0, 0, {1, 1, 1}});

    // Palms & Algiers green iron boulevard lamps
    auto palm = BuildPropPalmTree();
    auto lamp = BuildPropLamppost();
    const float palmCoords[][2] = {{-24, 33}, {24, 33}, {-46, 35}, {60, 34}, {-42, -26}, {40, -24}, {18, -36}};
    for (const auto& pc : palmCoords)
    {
        b.AppendModel(palm, {{pc[0], 0, pc[1]}, pc[0] * 0.2f, 0, 0, {1, 1, 1}});
    }
    for (int l = -3; l <= 3; ++l)
    {
        b.AppendModel(lamp, {{l * 24.0f, 0.18f, 37.3f}, Core::DegToRad(-90.0f), 0, 0, {1, 1, 1}});
    }

    return scene;
}

} // namespace ElBahdja::AssetForge
