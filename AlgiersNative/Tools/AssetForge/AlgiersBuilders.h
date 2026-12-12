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

    // v16.0.0: Authentic real-life Maqam Echahid (El Madania, Algiers) cool weathered reinforced-concrete GREY,
    //          deep recessed formwork flute ribs, honed pale/mid/charcoal granite plaza & patinated bronze statues!
    const int matTravOuter    = m.AddMaterial({"Maqam_WarmConcrete",     ColorRGBA::FromSRGB8(184, 188, 193), 0.0f, 0.72f});
    const int matTravInner    = m.AddMaterial({"Maqam_ConcreteVault",    ColorRGBA::FromSRGB8(142, 147, 154), 0.0f, 0.78f});
    const int matTravSeam     = m.AddMaterial({"Maqam_ConcreteFlute",    ColorRGBA::FromSRGB8(88, 94, 102),   0.0f, 0.86f});
    const int matGraniteDark  = m.AddMaterial({"Plaza_SlateGranite",     ColorRGBA::FromSRGB8(68, 74, 82),    0.06f, 0.46f});
    const int matGraniteWarm  = m.AddMaterial({"Plaza_OchreGranite",     ColorRGBA::FromSRGB8(162, 166, 171), 0.04f, 0.40f});
    const int matMarbleCream  = m.AddMaterial({"Plaza_CreamMarble",      ColorRGBA::FromSRGB8(204, 207, 211), 0.05f, 0.34f});
    const int matMarbleGold   = m.AddMaterial({"Plaza_GoldenMarble",     ColorRGBA::FromSRGB8(136, 141, 148), 0.06f, 0.38f});
    const int matLawn         = m.AddMaterial({"Maqam_TerraceLawn",      ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.88f});
    const int matTurretStone  = m.AddMaterial({"Turret_CarvedLimestone", ColorRGBA::FromSRGB8(168, 173, 179), 0.0f, 0.66f});
    const int matMashrabiya   = m.AddMaterial({"Turret_Mashrabiya",      ColorRGBA::FromSRGB8(126, 132, 140), 0.0f, 0.74f});
    const int matZelligeTurq  = m.AddMaterial({"Turret_ZelligeTeal",     ColorRGBA::FromSRGB8(16, 122, 130),  0.14f, 0.24f});
    const int matBronze       = m.AddMaterial({"Statue_AgedBronze",      ColorRGBA::FromSRGB8(52, 58, 50),    0.84f, 0.34f});
    const int matSteelMast    = m.AddMaterial({"Mast_LatticeSteel",      ColorRGBA::FromSRGB8(84, 88, 92),    0.82f, 0.38f});
    const int matGoldBrass    = m.AddMaterial({"Finial_PolishedBrass",   ColorRGBA::FromSRGB8(218, 172, 50),  0.94f, 0.18f});
    const int matFlameCore    = m.AddMaterial({"EternalFlame_Emissive",  ColorRGBA::FromSRGB8(255, 144, 22),  0.0f, 0.10f, {1.8f, 0.72f, 0.10f}});
    const int matBeaconRed    = m.AddMaterial({"Mast_BeaconRed",         ColorRGBA::FromSRGB8(240, 28, 28),   0.0f, 0.12f, {1.8f, 0.12f, 0.08f}});
    const int matDarkRecess   = m.AddMaterial({"Arch_DarkRecess",        ColorRGBA::FromSRGB8(26, 28, 34),    0.0f, 0.94f});
    const int matUplight      = m.AddMaterial({"Maqam_UplightLED",       ColorRGBA::FromSRGB8(255, 226, 158), 0.0f, 0.15f, {1.2f, 0.92f, 0.42f}});
    const int matCedarBench   = m.AddMaterial({"Maqam_CedarWood",        ColorRGBA::FromSRGB8(118, 72, 38),   0.04f, 0.58f});
    const int matPoolWater    = m.AddMaterial({"Maqam_ReflectWater",     ColorRGBA::FromSRGB8(18, 128, 152),  0.24f, 0.06f, {0.02f, 0.08f, 0.11f}});
    const int matHedge        = m.AddMaterial({"Maqam_PlanterHedge",     ColorRGBA::FromSRGB8(34, 96, 44),    0.0f, 0.84f});

    // 1. Multi-tiered grand honed marble & travertine esplanade podium + DEEP -18m solid bedrock skirt (ZERO blue void!)
    b.AddCylinderY(matGraniteDark, {0, -18.0f, 0}, 47.5f, 44.0f, 17.75f, 40); // Deep underground retaining foundation (-18..-0.25m)
    b.AddCylinderY(matGraniteDark, {0, -0.06f, 0}, 42.2f, 41.5f, 0.28f,  48); // Crisp charcoal-slate outer bevel curb (+0.22m)
    b.AddCylinderY(matMarbleCream, {0,  0.22f, 0}, 40.4f, 39.8f, 0.36f,  48); // Luminous honed cream marble ring step (+0.58m)
    b.AddCylinderY(matLawn,        {0,  0.58f, 0}, 37.2f, 31.8f, 1.98f,  48); // Lush photorealistic grass embankment!
    b.AddCylinderY(matMarbleGold,  {0,  2.52f, 0}, 31.8f, 31.1f, 0.44f,  48); // Warm golden marble crown curb
    b.AddCylinderY(matMarbleCream, {0,  2.96f, 0}, 29.2f, 28.8f, 0.35f,  48); // Grand honed cream travertine sanctuary deck (+3.31m)!

    // Concentric royal Algerian geometric compass & zellige mosaic floor inlays (strictly non-coplanar -> ZERO Z-fighting!)
    b.AddCylinderY(matGraniteDark, {0,  3.31f, 0}, 27.6f, 27.4f, 0.025f, 48); // Outer charcoal border frame
    b.AddCylinderY(matMarbleCream, {0,  3.335f,0}, 26.2f, 26.0f, 0.022f, 48); // Main luminous marble walking apron
    b.AddCylinderY(matMarbleGold,  {0,  3.357f,0}, 18.8f, 18.6f, 0.020f, 48); // Golden ochre mid-ring
    b.AddCylinderY(matZelligeTurq, {0,  3.377f,0}, 12.6f, 12.4f, 0.018f, 36); // Turquoise Maghrebi zellige star band
    b.AddCylinderY(matMarbleCream, {0,  3.395f,0}, 10.2f, 10.0f, 0.018f, 36); // Inner white-cream flame court
    b.AddCylinderY(matGoldBrass,   {0,  3.413f,0},  6.6f,  6.4f, 0.016f, 24); // Gleaming aged-brass collar ring
    b.AddCylinderY(matGraniteDark, {0,  3.429f,0},  5.9f,  5.8f, 0.016f, 24); // Contrast dark basalt core around flame

    // 12 sculpted travertine pedestals & glowing bronze garden lanterns ringing the Maqam lawn
    for (int lp = 0; lp < 12; ++lp)
    {
        const float la = lp * (Core::kTwoPi / 12.0f) + 0.13f;
        const float lx = std::sin(la) * 40.6f;
        const float lz = std::cos(la) * 40.6f;
        b.AddBox(matMarbleCream, {lx, 0.56f, lz}, {0.96f, 0.78f, 0.96f}, la);
        b.AddBox(matGoldBrass,   {lx, 0.97f, lz}, {1.02f, 0.07f, 1.02f}, la);
        b.AddCylinderY(matBronze, {lx, 1.00f, lz}, 0.20f, 0.12f, 0.88f, 10);
        b.AddSphere(matUplight, {lx, 1.96f, lz}, 0.18f, 0.24f, 0.18f, 8, 10);
    }

    // 24 Radial inlaid golden-marble & aged-brass sunburst compass rays + diamond cabochons on sanctuary deck!
    for (int r = 0; r < 12; ++r)
    {
        const float ang = r * (Core::kTwoPi / 12.0f);
        b.AddBox(matGraniteDark, {std::cos(ang) * 19.2f, 3.356f, std::sin(ang) * 19.2f}, {14.6f, 0.018f, 0.92f}, -ang);
        b.AddBox(matGoldBrass,   {std::cos(ang) * 19.2f, 3.368f, std::sin(ang) * 19.2f}, {14.4f, 0.014f, 0.26f}, -ang);
        const float midAng = ang + (Core::kTwoPi / 24.0f);
        b.AddBox(matZelligeTurq, {std::cos(midAng) * 22.4f, 3.362f, std::sin(midAng) * 22.4f}, {1.45f, 0.016f, 1.45f}, -midAng + 0.785f);
        b.AddBox(matGoldBrass,   {std::cos(midAng) * 22.4f, 3.372f, std::sin(midAng) * 22.4f}, {0.72f, 0.014f, 0.72f}, -midAng + 0.785f);
    }

    // v17.0.0: CLEAN, UNOBSTRUCTED, ICONIC CIRCULAR MAQAM ECHAHID ESPLANADE!
    //   Removed the blocky staircase + cheek-wall "stair/chair" protrusions, protruding cedar benches,
    //   and oversized front pylons directly facing the monument — matching the real wide circular Algiers
    //   granite & manicured grass sanctuary base! (All 360° of the smooth sloped terrace remain walkable.)

    // Low perimeter parapet bollards & 36 architectural bronze floodlights ringing the monument deck cleanly
    for (int i = 0; i < 36; ++i)
    {
        const float ang = i * (Core::kTwoPi / 36.0f);
        const float deg = std::fmod(i * 10.0f, 120.0f);
        // Leave wide grand open walkway entries at +Z south, NW, NE
        if (std::abs(deg - 90.0f) < 16.0f) continue;
        const Vec3 bp{std::cos(ang) * 30.8f, 3.25f, std::sin(ang) * 30.8f};
        b.AddBox(matGraniteWarm, bp + Vec3{0, 0.40f, 0}, {0.38f, 0.78f, 0.38f}, -ang);
        b.AddBox(matBronze,      bp + Vec3{0, 0.84f, 0}, {0.44f, 0.12f, 0.44f}, -ang);
        // Floodlight pod angled inward toward palm fins
        const Vec3 fp{std::cos(ang) * 26.8f, 3.30f, std::sin(ang) * 26.8f};
        b.AddBox(matBronze,  fp, {0.55f, 0.34f, 0.45f}, -ang);
        b.AddBox(matUplight, fp + Vec3{0, 0.19f, 0}, {0.36f, 0.06f, 0.28f}, -ang);
    }

    // 1) Clean brushed-steel ceremonial flagpoles (GPU-waving T_Algeria_Flag_Cloth_D.jpg attaches in NativeEngine!)
    for (int i = 0; i < 12; ++i)
    {
        const float ang = Core::DegToRad(i * 30.0f + 15.0f);
        const float deg = std::fmod(i * 30.0f + 15.0f, 120.0f);
        if (std::abs(deg - 90.0f) < 18.0f) continue;
        const Vec3 fp{std::cos(ang) * 40.4f, 0.0f, std::sin(ang) * 40.4f};
        b.AddCylinderY(matMarbleCream, fp, 0.56f, 0.46f, 0.42f, 8);
        b.AddCylinderY(matGraniteDark, fp + Vec3{0, 0.42f, 0}, 0.34f, 0.26f, 0.48f, 8);
        b.AddCylinderY(matSteelMast,   fp + Vec3{0, 0.90f, 0}, 0.09f, 0.048f, 12.2f, 8);
        b.AddSphere(matGoldBrass,      fp + Vec3{0, 13.18f, 0}, 0.16f, 0.16f, 0.16f, 6, 8);
    }

    // 2) Flush Low Outer Turquoise Zellige Reflecting Basins & Trimmed Olive Planters (NO chair/bench clutter in front!)
    for (int i = 0; i < 12; ++i)
    {
        const float ang = Core::DegToRad(i * 30.0f);
        const float deg = std::fmod(i * 30.0f, 120.0f);
        if (std::abs(deg - 90.0f) < 28.0f) continue; // Keep entire front view (+Z south) & NW/NE axes 100% open!
        const Vec3 dir{std::cos(ang), 0.0f, std::sin(ang)};
        if (i % 2 == 0)
        {
            const Vec3 bp = dir * 43.8f;
            b.AddBox(matMarbleCream, bp + Vec3{0, 0.18f, 0}, {2.55f, 0.36f, 6.20f}, -ang);
            b.AddBox(matZelligeTurq, bp + Vec3{0, 0.29f, 0}, {2.14f, 0.22f, 5.75f}, -ang);
            b.AddBox(matPoolWater,   bp + Vec3{0, 0.38f, 0}, {2.02f, 0.06f, 5.62f}, -ang);
        }
        else
        {
            const Vec3 pp = dir * 43.4f;
            b.AddBox(matMarbleCream, pp + Vec3{0, 0.26f, 0}, {1.55f, 0.52f, 4.00f}, -ang);
            b.AddBox(matMarbleGold,  pp + Vec3{0, 0.54f, 0}, {1.66f, 0.08f, 4.12f}, -ang);
            b.AddBox(matHedge,       pp + Vec3{0, 0.80f, 0}, {1.26f, 0.52f, 3.68f}, -ang);
        }
    }
    (void)matCedarBench;

    //   3) Ornate 12-post marble & brass ceremonial balustrade framing the Eternal Flame sanctuary
    for (int r = 0; r < 12; ++r)
    {
        const float a = r * (Core::kTwoPi / 12.0f) + 0.26f;
        const Vec3 bp{std::cos(a) * 8.4f, 3.40f, std::sin(a) * 8.4f};
        b.AddCylinderY(matMarbleCream, bp, 0.22f, 0.16f, 0.92f, 8);
        b.AddSphere(matGoldBrass,      bp + Vec3{0, 1.00f, 0}, 0.14f, 0.14f, 0.14f, 6, 8);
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
    //    Warm golden backlit viewing windows & glowing Islamic crescent crown on Maqam Echahid!
    //    (v13.0.0: REMOVED old procedural red-dot sphere flags! Clean chrome poles fly real GPU-waving cloth flags in NativeEngine!)
    const int matAmber = m.AddMaterial({"Maqam_WarmGlow", ColorRGBA::FromSRGB8(255, 208, 112), 0.0f, 0.14f, {1.45f, 0.96f, 0.34f}});
    b.AddCylinderY(matGoldBrass, {0, 69.52f, 0}, 5.18f, 5.02f, 0.35f, 16);
    // Ceremonial circular flagpole ring + granite perimeter lighting bollards on upper esplanade
    for (int f = 0; f < 6; ++f)
    {
        const float fa = Core::DegToRad(f * 60.0f + 30.0f);
        const Vec3 fp{std::cos(fa) * 26.5f, 0.0f, std::sin(fa) * 26.5f};
        b.AddCylinderY(matTurretStone, fp, 0.65f, 0.55f, 0.85f, 8);
        b.AddCylinderY(matSteelMast,   fp + Vec3{0, 0.85f, 0}, 0.11f, 0.06f, 12.8f, 8);
        b.AddSphere(matGoldBrass,      fp + Vec3{0, 13.75f, 0}, 0.18f, 0.18f, 0.18f, 6, 8);
        // Esplanade uplight lantern column casting warm gold monument glow
        const float la = fa + Core::DegToRad(30.0f);
        const Vec3 lp{std::cos(la) * 19.5f, 0.0f, std::sin(la) * 19.5f};
        b.AddCylinderY(matTurretStone, lp, 0.45f, 0.36f, 1.45f, 8);
        b.AddSphere(matAmber,          lp + Vec3{0, 1.68f, 0}, 0.32f, 0.24f, 0.32f, 8, 10);
    }
    // Elevated glowing Eternal Flame brass amphora directly at monument heart (0,0,0)!
    b.AddCylinderY(matTurretStone, {0, 0.0f, 0}, 4.8f, 4.2f, 0.65f, 16);
    b.AddCylinderY(matZelligeTurq, {0, 0.65f, 0}, 3.6f, 3.3f, 0.45f, 12);
    b.AddCylinderY(matGoldBrass,   {0, 1.10f, 0}, 1.35f, 1.85f, 0.95f, 12);
    b.AddSphere(matAmber,          {0, 2.55f, 0}, 0.72f, 1.35f, 0.72f, 10, 12);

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

    // Rich warm sandstone-limestone, glazed Maghrebi ceramic & luminous walkable prayer hall interior!
    const int matWhite   = m.AddMaterial({"Mosque_Whitewash",    ColorRGBA::FromSRGB8(216, 204, 180), 0.0f, 0.72f});
    const int matCream   = m.AddMaterial({"Mosque_Limestone",    ColorRGBA::FromSRGB8(188, 170, 140), 0.0f, 0.74f});
    const int matMarble  = m.AddMaterial({"Mosque_WhiteMarble",  ColorRGBA::FromSRGB8(232, 226, 214), 0.14f, 0.22f});
    const int matZellige = m.AddMaterial({"Mosque_ZelligeTeal",  ColorRGBA::FromSRGB8(255, 255, 255), 0.14f, 0.24f});
    const int matEmerald = m.AddMaterial({"Mosque_TileEmerald",  ColorRGBA::FromSRGB8(8, 118, 66),    0.16f, 0.22f});
    const int matCobalt  = m.AddMaterial({"Mosque_TileCobalt",   ColorRGBA::FromSRGB8(16, 78, 182),   0.14f, 0.26f});
    const int matBrass   = m.AddMaterial({"Mosque_JamurBrass",   ColorRGBA::FromSRGB8(232, 186, 52),  0.94f, 0.16f});
    const int matWood    = m.AddMaterial({"Mosque_CedarDoor",    ColorRGBA::FromSRGB8(106, 58, 28),   0.06f, 0.54f});
    const int matCarpet  = m.AddMaterial({"Mosque_PrayerCarpet", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.88f});
    const int matCallig  = m.AddMaterial({"Mosque_Calligraphy",  ColorRGBA::FromSRGB8(255, 255, 255), 0.12f, 0.30f, {0.06f, 0.08f, 0.05f}});
    const int matGlass   = m.AddMaterial({"Mosque_StainedGlass", ColorRGBA::FromSRGB8(255, 255, 255), 0.10f, 0.12f, {0.55f, 0.44f, 0.26f}});
    const int matWater   = m.AddMaterial({"Mosque_WuduWater",    ColorRGBA::FromSRGB8(24, 152, 178),  0.22f, 0.06f});
    const int matPage    = m.AddMaterial({"Mosque_MushafPage",   ColorRGBA::FromSRGB8(246, 238, 212), 0.0f, 0.80f});
    const int matLantern = m.AddMaterial({"Mosque_WarmLantern",  ColorRGBA::FromSRGB8(255, 228, 156), 0.0f, 0.12f, {1.45f, 1.08f, 0.48f}});
    const int matMihrab  = m.AddMaterial({"Mosque_MihrabWall",   ColorRGBA::FromSRGB8(255, 255, 255), 0.10f, 0.28f, {0.08f, 0.07f, 0.05f}});
    const int matSebka   = m.AddMaterial({"Mosque_MinaretSebka", ColorRGBA::FromSRGB8(255, 255, 255), 0.06f, 0.56f});

    // Gentle marble plinth & 3 low wide walkable front entrance steps (floor = y +0.60m inside!)
    b.AddBox(matMarble, {0, 0.30f, 0.0f}, {22.4f, 0.60f, 20.6f});
    for (int s = 0; s < 3; ++s)
    {
        b.AddBox(matMarble, {0, 0.10f + s * 0.20f, 10.95f - s * 0.42f}, {9.4f, 0.20f, 0.52f});
    }

    // =========================================================================
    // HOLLOW 4-WALL PERIMETER SO PLAYER CAN PHYSICALLY WALK INSIDE THE MOSQUE!
    // Interior hall spans x in [-9.6..+9.6], z in [-8.7..+6.8], floor y = 0.62m
    // Wide OPEN grand arched doorway: x in [-2.25..+2.25], y in [0.60..4.95], z = +7.05
    // =========================================================================
    const float wT = 0.62f; // Solid thick stone masonry walls
    // Rear Qibla wall (z = -9.0)
    b.AddBox(matWhite,   {0.0f, 5.10f, -9.0f}, {20.4f, 9.0f, wT});
    // Left wall (x = -9.9) & Right wall (x = +9.9)
    b.AddBox(matWhite,   {-9.9f, 5.10f, -1.0f}, {wT, 9.0f, 16.6f});
    b.AddBox(matWhite,   { 9.9f, 5.10f, -1.0f}, {wT, 9.0f, 16.6f});
    // Front wall (z = +7.05) SPLIT around wide 4.5m open entrance doorway!
    b.AddBox(matWhite,   {-6.22f, 5.10f, 7.05f}, {7.96f, 9.0f, wT});
    b.AddBox(matWhite,   { 6.22f, 5.10f, 7.05f}, {7.96f, 9.0f, wT});
    b.AddBox(matWhite,   { 0.00f, 7.30f, 7.05f}, {4.60f, 4.6f, wT}); // Lintel header above open arch!
    // Ornate carved horseshoe entrance arch frame + OPEN carved cedar doors swung wide inward!
    b.AddBox(matZellige, {-2.32f, 2.85f, 7.08f}, {0.36f, 4.55f, 0.72f});
    b.AddBox(matZellige, { 2.32f, 2.85f, 7.08f}, {0.36f, 4.55f, 0.72f});
    b.AddBox(matBrass,   { 0.00f, 5.02f, 7.10f}, {5.02f, 0.24f, 0.74f});
    // Left & Right double cedar doors swung wide open inside the vestibule (welcoming!)
    b.AddBox(matWood,    {-2.22f, 2.75f, 5.85f}, {0.16f, 4.25f, 2.05f}, Core::DegToRad(14.0f));
    b.AddBox(matWood,    { 2.22f, 2.75f, 5.85f}, {0.16f, 4.25f, 2.05f}, Core::DegToRad(-14.0f));
    b.AddSphere(matBrass,{-2.10f, 2.55f, 5.20f}, 0.11f, 0.11f, 0.08f, 6, 8);
    b.AddSphere(matBrass,{ 2.10f, 2.55f, 5.20f}, 0.11f, 0.11f, 0.08f, 6, 8);

    // Flat coffered roof perimeter slabs leaving central octagonal dome skylight WIDE OPEN inside!
    b.AddBox(matWhite,   {0.0f, 9.45f, -6.9f}, {20.4f, 0.45f, 4.8f});
    b.AddBox(matWhite,   {0.0f, 9.45f,  4.9f}, {20.4f, 0.45f, 4.8f});
    b.AddBox(matWhite,   {-7.4f, 9.45f,-1.0f}, {5.6f, 0.45f, 8.2f});
    b.AddBox(matWhite,   { 7.4f, 9.45f,-1.0f}, {5.6f, 0.45f, 8.2f});
    // Interior gilded octagonal dome cornice ring
    for (int f = 0; f < 8; ++f)
    {
        const float fa = f * (Core::kTwoPi / 8.0f);
        b.AddBox(matBrass, {std::sin(fa) * 5.35f, 9.32f, -1.0f + std::cos(fa) * 5.35f}, {4.45f, 0.30f, 0.38f}, fa);
    }

    // Exterior Zellige wainscots, frieze bands & stepped merlon battlements (shurfat)
    b.AddBox(matZellige, {0.0f, 1.48f, -9.35f}, {20.6f, 1.75f, 0.12f});
    b.AddBox(matZellige, {-10.25f, 1.48f, -1.0f}, {0.12f, 1.75f, 16.8f});
    b.AddBox(matZellige, { 10.25f, 1.48f, -1.0f}, {0.12f, 1.75f, 16.8f});
    b.AddBox(matZellige, {-6.25f, 1.48f, 7.40f}, {7.9f, 1.75f, 0.12f});
    b.AddBox(matZellige, { 6.25f, 1.48f, 7.40f}, {7.9f, 1.75f, 0.12f});
    b.AddBox(matZellige, {0.0f, 8.95f, -1.0f}, {20.68f, 0.85f, 16.84f});
    b.AddBox(matEmerald, {0.0f, 9.52f, -1.0f}, {20.76f, 0.28f, 16.92f});
    // Exterior calligraphy banner over the grand entrance portico!
    b.AddQuad(matCallig,
              {-4.6f, 5.20f, 9.52f}, { 4.6f, 5.20f, 9.52f},
              { 4.6f, 6.45f, 9.52f}, {-4.6f, 6.45f, 9.52f},
              {0, 1}, {1, 1}, {1, 0}, {0, 0});

    for (int i = -9; i <= 9; ++i)
    {
        b.AddBox(matCream, {i * 1.05f, 10.08f,  7.2f}, {0.62f, 0.86f, 0.38f});
        b.AddBox(matCream, {i * 1.05f, 10.08f, -9.2f}, {0.62f, 0.86f, 0.38f});
    }
    for (int i = -7; i <= 7; ++i)
    {
        b.AddBox(matCream, {-10.15f, 10.08f, -1.0f + i * 1.05f}, {0.38f, 0.86f, 0.62f});
        b.AddBox(matCream, { 10.15f, 10.08f, -1.0f + i * 1.05f}, {0.38f, 0.86f, 0.62f});
    }

    // Front horseshoe-arched Riwaq portico on white marble columns + gilded capitals
    b.AddBox(matCream,  {0, 5.55f, 8.25f}, {11.8f, 1.85f, 2.45f});
    b.AddBox(matCobalt, {0, 6.52f, 9.48f}, {11.6f, 0.34f, 0.14f});
    for (int c = -2; c <= 2; ++c)
    {
        if (c == 0) continue; // Keep center doorway approach wide open!
        const float cx = c * 2.65f;
        b.AddCylinderY(matMarble, {cx, 0.60f, 9.15f}, 0.30f, 0.26f, 3.85f, 16);
        b.AddBox(matBrass,        {cx, 4.52f, 9.15f}, {0.72f, 0.34f, 0.72f});
    }

    // Glowing stained-glass arched windows on BOTH exterior & interior faces of side & rear walls!
    for (int w = -2; w <= 2; ++w)
    {
        const float wz = -1.0f + w * 2.85f;
        // Left & right stained glass panels (visible from outside AND luminous inside!)
        b.AddBox(matGlass,   {-9.90f, 4.95f, wz}, {0.72f, 2.75f, 1.32f});
        b.AddBox(matGlass,   { 9.90f, 4.95f, wz}, {0.72f, 2.75f, 1.32f});
        b.AddBox(matZellige, {-10.22f, 6.50f, wz}, {0.16f, 0.42f, 1.56f});
        b.AddBox(matZellige, { 10.22f, 6.50f, wz}, {0.16f, 0.42f, 1.56f});
        b.AddBox(matBrass,   {-9.56f, 6.46f, wz}, {0.12f, 0.24f, 1.48f});
        b.AddBox(matBrass,   { 9.56f, 6.46f, wz}, {0.12f, 0.24f, 1.48f});
    }
    for (int w = -3; w <= 3; ++w)
    {
        if (w == 0) continue; // Center is sacred Mihrab!
        const float wx = w * 2.65f;
        b.AddBox(matGlass,   {wx, 5.25f, -9.00f}, {1.28f, 2.75f, 0.72f});
        b.AddBox(matZellige, {wx, 6.80f, -9.32f}, {1.54f, 0.42f, 0.16f});
        if (std::abs(w) >= 2)
        {
            b.AddBox(matGlass,   {wx, 5.10f, 7.05f}, {1.22f, 2.55f, 0.72f});
            b.AddBox(matZellige, {wx, 6.52f, 7.36f}, {1.48f, 0.38f, 0.16f});
        }
    }

    // =========================================================================
    // BREATHTAKING ULTRA-DETAILED WALKABLE MOSQUE INTERIOR (الساحة والصلاة)
    // =========================================================================
    // 1. Lush plush Crimson & Gold Algerian Prayer Carpet (Sajjada rows aligned to Qibla -Z!)
    b.AddQuad(matCarpet,
              {-9.45f, 0.625f,  5.60f}, { 9.45f, 0.625f,  5.60f},
              { 9.45f, 0.625f, -8.55f}, {-9.45f, 0.625f, -8.55f},
              {0.0f, 0.0f}, {4.5f, 0.0f}, {4.5f, 4.0f}, {0.0f, 4.0f});

    // 2. Interior glazed Zellige ceramic dado wainscoting around ALL 4 interior walls
    b.AddQuad(matZellige, {-9.55f, 0.62f, -8.66f}, { 9.55f, 0.62f, -8.66f}, { 9.55f, 2.65f, -8.66f}, {-9.55f, 2.65f, -8.66f}, {0,1},{6,1},{6,0},{0,0});
    b.AddQuad(matZellige, {-9.56f, 0.62f,  6.65f}, {-9.56f, 0.62f, -8.66f}, {-9.56f, 2.65f, -8.66f}, {-9.56f, 2.65f,  6.65f}, {0,1},{5,1},{5,0},{0,0});
    b.AddQuad(matZellige, { 9.56f, 0.62f, -8.66f}, { 9.56f, 0.62f,  6.65f}, { 9.56f, 2.65f,  6.65f}, { 9.56f, 2.65f, -8.66f}, {0,1},{5,1},{5,0},{0,0});
    b.AddQuad(matZellige, {-2.40f, 0.62f,  6.70f}, {-9.55f, 0.62f,  6.70f}, {-9.55f, 2.65f,  6.70f}, {-2.40f, 2.65f,  6.70f}, {0,1},{2.5f,1},{2.5f,0},{0,0});
    b.AddQuad(matZellige, { 9.55f, 0.62f,  6.70f}, { 2.40f, 0.62f,  6.70f}, { 2.40f, 2.65f,  6.70f}, { 9.55f, 2.65f,  6.70f}, {0,1},{2.5f,1},{2.5f,0},{0,0});

    // 3. Raised Gold Thuluth Arabic Calligraphy Frieze ("لا إله إلا الله · الله أكبر") running across Qibla & side walls!
    b.AddQuad(matCallig, {-9.30f, 7.15f, -8.64f}, { 9.30f, 7.15f, -8.64f}, { 9.30f, 8.75f, -8.64f}, {-9.30f, 8.75f, -8.64f}, {0,1},{2.0f,1},{2.0f,0},{0,0});
    b.AddQuad(matCallig, {-9.54f, 7.15f,  6.40f}, {-9.54f, 7.15f, -8.40f}, {-9.54f, 8.75f, -8.40f}, {-9.54f, 8.75f,  6.40f}, {0,1},{2.0f,1},{2.0f,0},{0,0});
    b.AddQuad(matCallig, { 9.54f, 7.15f, -8.40f}, { 9.54f, 7.15f,  6.40f}, { 9.54f, 8.75f,  6.40f}, { 9.54f, 8.75f, -8.40f}, {0,1},{2.0f,1},{2.0f,0},{0,0});

    // 4. Grand Sunken Ornate MIHRAB Niche (المحراب) on center Qibla wall (z = -8.55)
    b.AddBox(matMarble,  {-1.45f, 3.25f, -8.35f}, {0.68f, 5.30f, 0.75f});
    b.AddBox(matMarble,  { 1.45f, 3.25f, -8.35f}, {0.68f, 5.30f, 0.75f});
    b.AddBox(matZellige, { 0.00f, 6.05f, -8.28f}, {3.85f, 0.92f, 0.86f});
    b.AddBox(matBrass,   { 0.00f, 6.56f, -8.22f}, {4.05f, 0.18f, 0.92f});
    b.AddQuad(matCallig, {-1.25f, 4.95f, -7.84f}, { 1.25f, 4.95f, -7.84f}, { 1.25f, 5.65f, -7.84f}, {-1.25f, 5.65f, -7.84f}, {0,1},{1,1},{1,0},{0,0});
    // Twin marble colonnettes + tiered gilded Muqarnas semi-dome inside Mihrab
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderY(matMarble,  {s * 1.02f, 0.62f, -8.12f}, 0.16f, 0.14f, 3.35f, 14);
        b.AddBox(matBrass,         {s * 1.02f, 4.02f, -8.12f}, {0.38f, 0.24f, 0.38f});
        // Tall Ottoman/Algerian brass floor candlesticks flanking the Mihrab
        b.AddCylinderY(matBrass,   {s * 2.08f, 0.62f, -7.75f}, 0.22f, 0.08f, 1.55f, 12);
        b.AddSphere(matLantern,    {s * 2.08f, 2.34f, -7.75f}, 0.14f, 0.22f, 0.14f, 8, 10);
    }
    b.AddRibbedDome(matBrass, {0.0f, 4.05f, -8.52f}, 1.08f, 0.98f, 12, 8);
    // Single Imam glowing glass lamp hanging inside Mihrab arch
    b.AddCylinderY(matBrass,  {0.0f, 3.55f, -8.10f}, 0.02f, 0.02f, 1.35f, 6);
    b.AddSphere(matLantern,   {0.0f, 3.38f, -8.10f}, 0.20f, 0.26f, 0.20f, 8, 12);

    // 5. Elevated 7-Step Carved Cedarwood MINBAR (المنبر) to right of Mihrab (x = +3.35, z = -7.0)
    const float mx = 3.35f;
    for (int st = 0; st < 7; ++st)
    {
        const float sy = 0.62f + (st + 0.5f) * 0.28f;
        const float sz = -5.65f - st * 0.34f;
        b.AddBox(matWood, {mx, sy, sz}, {1.26f, 0.28f, 0.38f});
        b.AddBox(matWood, {mx - 0.66f, sy + 0.55f, sz}, {0.08f, 0.92f, 0.38f});
        b.AddBox(matWood, {mx + 0.66f, sy + 0.55f, sz}, {0.08f, 0.92f, 0.38f});
    }
    // Minbar speaker pavilion + gilded finial dome + decorative entrance gate
    b.AddBox(matWood,   {mx, 1.60f, -8.05f}, {1.42f, 1.96f, 1.18f});
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sz = -1; sz <= 1; sz += 2)
        {
            b.AddCylinderY(matWood, {mx + sx * 0.60f, 2.58f, -8.05f + sz * 0.48f}, 0.06f, 0.06f, 1.85f, 8);
        }
    }
    b.AddBox(matBrass,  {mx, 4.46f, -8.05f}, {1.48f, 0.22f, 1.24f});
    b.AddRibbedDome(matWood,  {mx, 4.56f, -8.05f}, 0.68f, 1.05f, 8, 8);
    b.AddSphere(matBrass,     {mx, 5.72f, -8.05f}, 0.14f, 0.14f, 0.14f, 6, 8);
    b.AddBox(matBrass,  {mx, 2.58f, -5.48f}, {1.48f, 0.24f, 0.18f}); // Entrance portal arch

    // 6. Grand Colonnade of 8 Turned White Marble Interior Columns + Gilded Capitals + Horseshoe Arcades!
    for (int side = -1; side <= 1; side += 2)
    {
        const float cx = side * 5.25f;
        for (int row = 0; row < 4; ++row)
        {
            const float cz = -6.0f + row * 3.55f;
            b.AddBox(matMarble,       {cx, 0.78f, cz}, {0.72f, 0.32f, 0.72f});
            b.AddCylinderY(matMarble, {cx, 0.94f, cz}, 0.28f, 0.24f, 5.55f, 16);
            b.AddBox(matBrass,        {cx, 6.62f, cz}, {0.76f, 0.34f, 0.76f});
            b.AddBox(matCream,        {cx, 7.65f, cz}, {0.68f, 1.75f, 0.68f});
        }
        // Continuous longitudinal arcade beam connecting the columns
        b.AddBox(matWhite,   {cx, 8.25f, -0.68f}, {0.66f, 1.45f, 12.6f});
        b.AddBox(matZellige, {cx, 7.52f, -0.68f}, {0.72f, 0.26f, 12.6f});
    }

    // 7. Majestic 3-Tier Suspended Andalusian Brass Chandelier (الثريا) beneath central dome!
    b.AddCylinderY(matBrass, {0.0f, 5.45f, -1.0f}, 0.045f, 0.045f, 11.4f, 8); // Central brass suspension chain
    const float ringR[3] = {2.75f, 1.85f, 0.98f};
    const float ringY[3] = {5.55f, 6.35f, 7.05f};
    const int   ringN[3] = {16, 12, 6};
    for (int t = 0; t < 3; ++t)
    {
        for (int k = 0; k < ringN[t]; ++k)
        {
            const float a0 = k * (Core::kTwoPi / ringN[t]);
            const float a1 = (k + 1) * (Core::kTwoPi / ringN[t]);
            const Vec3 p0{std::sin(a0) * ringR[t], ringY[t], -1.0f + std::cos(a0) * ringR[t]};
            const Vec3 p1{std::sin(a1) * ringR[t], ringY[t], -1.0f + std::cos(a1) * ringR[t]};
            b.AddCylinderBetween(matBrass, p0, p1, 0.045f, 0.045f, 6);
            b.AddSphere(matLantern, p0 + Vec3{0, 0.20f, 0}, 0.12f, 0.17f, 0.12f, 6, 8);
            if (k % 2 == 0)
            {
                b.AddCylinderBetween(matBrass, p0, {0.0f, ringY[t] + 1.45f, -1.0f}, 0.014f, 0.014f, 5);
            }
        }
    }
    b.AddSphere(matBrass,   {0.0f, 5.20f, -1.0f}, 0.26f, 0.34f, 0.26f, 8, 12);
    b.AddSphere(matLantern, {0.0f, 4.78f, -1.0f}, 0.18f, 0.24f, 0.18f, 8, 10);

    // 8. Carved Cedarwood Quran Stands (Rehal) with open Mushafs + Entrance Shoe Rack!
    const Vec3 rehalPts[4] = {{-2.6f, 0.63f, -4.8f}, {1.6f, 0.63f, -4.8f}, {-3.2f, 0.63f, -1.2f}, {3.2f, 0.63f, -1.2f}};
    for (const auto& rp : rehalPts)
    {
        b.AddBox(matWood, rp + Vec3{0, 0.16f, 0}, {0.42f, 0.32f, 0.06f}, 0, Core::DegToRad(32.0f));
        b.AddBox(matWood, rp + Vec3{0, 0.16f, 0}, {0.42f, 0.32f, 0.06f}, 0, Core::DegToRad(-32.0f));
        b.AddBox(matPage, rp + Vec3{-0.01f, 0.30f, -0.05f}, {0.34f, 0.03f, 0.22f}, 0, Core::DegToRad(-24.0f));
        b.AddBox(matPage, rp + Vec3{ 0.01f, 0.30f,  0.05f}, {0.34f, 0.03f, 0.22f}, 0, Core::DegToRad( 24.0f));
    }
    // Entrance cedar shoe-racks neatly flanking inside vestibule (x = +/- 4.2, z = +6.15)
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matWood, {s * 4.4f, 1.05f, 6.22f}, {2.4f, 0.86f, 0.42f});
        b.AddBox(matMarble,{s * 4.4f, 1.50f, 6.22f}, {2.48f, 0.08f, 0.46f});
    }

    // 9. Side Outdoor Marble Wudu Ablution Fountain (نافورة الوضوء) + Courtyard Arch Lanterns!
    const Vec3 wp{-12.8f, 0.0f, 4.2f};
    b.AddCylinderY(matMarble,  wp, 2.35f, 2.20f, 0.58f, 8);
    b.AddCylinderY(matWater,   wp + Vec3{0, 0.52f, 0}, 1.92f, 1.92f, 0.10f, 8);
    b.AddCylinderY(matMarble,  wp + Vec3{0, 0.58f, 0}, 0.36f, 0.26f, 1.45f, 12);
    b.AddCylinderY(matMarble,  wp + Vec3{0, 1.95f, 0}, 0.88f, 0.52f, 0.24f, 12);
    b.AddSphere(matBrass,      wp + Vec3{0, 2.32f, 0}, 0.18f, 0.22f, 0.18f, 8, 10);

    // Grand central octagonal drum with 8 LUMINOUS stained-glass clerestory windows & ribbed emerald dome + 3-sphere brass jamour
    b.AddCylinderY(matCream,   {0, 9.6f, -1.0f}, 6.15f, 6.15f, 2.30f, 8);
    b.AddCylinderY(matZellige, {0, 11.6f, -1.0f}, 6.28f, 6.28f, 0.55f, 8);
    for (int f = 0; f < 8; ++f)
    {
        const float fa = f * (Core::kTwoPi / 8.0f);
        b.AddBox(matGlass,  {std::sin(fa) * 5.82f, 10.75f, -1.0f + std::cos(fa) * 5.82f}, {1.35f, 1.35f, 0.65f}, fa);
        b.AddBox(matCobalt, {std::sin(fa) * 5.92f, 11.50f, -1.0f + std::cos(fa) * 5.92f}, {1.52f, 0.24f, 0.34f}, fa);
    }
    b.AddRibbedDome(matEmerald,{0, 11.9f, -1.0f}, 5.90f, 5.75f, 20, 16);
    // Warm sunlit inner dome vault glow visible when player looks straight UP inside the mosque!
    b.AddCylinderY(matBrass,   {0, 17.55f,-1.0f}, 0.11f, 0.06f, 3.4f, 10);
    b.AddSphere(matBrass,      {0, 18.25f,-1.0f}, 0.44f, 0.40f, 0.44f, 8, 12);
    b.AddSphere(matBrass,      {0, 19.00f,-1.0f}, 0.33f, 0.30f, 0.33f, 8, 12);
    b.AddSphere(matBrass,      {0, 19.62f,-1.0f}, 0.22f, 0.21f, 0.22f, 8, 10);
    b.AddTorusX(matBrass,      {0, 20.42f,-1.0f}, 0.52f, 0.09f, 16, 6);

    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderY(matBrass,   {s * 3.85f, 0.60f, 9.65f}, 0.10f, 0.07f, 2.85f, 10);
        b.AddSphere(matLantern,    {s * 3.85f, 3.62f, 9.65f}, 0.26f, 0.32f, 0.26f, 8, 12);
        b.AddCylinderY(matBrass,   {s * 3.85f, 3.94f, 9.65f}, 0.28f, 0.04f, 0.26f, 10);
    }

    // 4 flanking corner warm-stone domes with turquoise bands & brass finials
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sz = -1; sz <= 1; sz += 2)
        {
            const Vec3 dc{sx * 7.25f, 9.6f, -1.0f + sz * 5.65f};
            b.AddCylinderY(matCream,   dc, 2.15f, 2.15f, 0.85f, 8);
            b.AddCylinderY(matZellige, dc + Vec3{0, 0.68f, 0}, 2.24f, 2.24f, 0.30f, 8);
            b.AddRibbedDome(matCream,  dc + Vec3{0, 0.88f, 0}, 2.05f, 1.98f, 14, 12);
            b.AddCylinderY(matBrass,   dc + Vec3{0, 2.82f, 0}, 0.05f, 0.03f, 0.95f, 6);
            b.AddSphere(matBrass,      dc + Vec3{0, 3.34f, 0}, 0.15f, 0.15f, 0.15f, 6, 8);
        }
    }

    // Grand palace-grade Qibla Mihrab altar panel (T_Mosque_Marble_Mihrab_D.jpg) + glowing interior lanterns!
    b.AddQuad(matMihrab, {-2.35f, 0.64f, -8.30f}, {2.35f, 0.64f, -8.30f}, {2.35f, 7.60f, -8.30f}, {-2.35f, 7.60f, -8.30f},
              {0,1}, {1,1}, {1,0}, {0,0});
    for (int side = -1; side <= 1; side += 2)
    {
        for (int lz = -2; lz <= 1; ++lz)
        {
            const float lx = side * 9.02f;
            const float pz = lz * 3.6f;
            b.AddCylinderY(matBrass, {lx, 4.95f, pz}, 0.04f, 0.04f, 1.15f, 6);
            b.AddSphere(matLantern, {lx, 4.78f, pz}, 0.22f, 0.30f, 0.22f, 8, 10);
        }
        b.AddQuad(matMihrab, {side * 5.2f - 1.35f, 0.92f, -8.38f}, {side * 5.2f + 1.35f, 0.92f, -8.38f},
                  {side * 5.2f + 1.35f, 5.45f, -8.38f}, {side * 5.2f - 1.35f, 5.45f, -8.38f},
                  {0.08f,0.92f}, {0.92f,0.92f}, {0.92f,0.08f}, {0.08f,0.08f});
    }

    // TOWERING 47m ALGERIAN MAGHREBI SQUARE MINARET (مئذنة أندلسية مغاربية شاهقة ومنقوشة!)
    const Vec3 mPos{9.45f, 0.60f, 7.25f};
    const float mw = 4.75f;
    const float mh = mw * 0.5f + 0.04f;
    b.AddBox(matCream,   mPos + Vec3{0,  2.1f, 0}, {mw + 0.55f, 4.2f, mw + 0.55f});
    b.AddBox(matEmerald, mPos + Vec3{0,  4.3f, 0}, {mw + 0.68f, 0.44f, mw + 0.68f});
    b.AddBox(matWhite,   mPos + Vec3{0, 19.8f, 0}, {mw, 31.0f, mw});
    // Carved diamond Sebka & horseshoe-arch relief panels on ALL 4 faces x 3 tiers!
    for (int tier = 0; tier < 3; ++tier)
    {
        const float y0 = 4.8f + tier * 9.8f;
        const float y1 = y0 + 9.2f;
        b.AddQuad(matSebka, mPos+Vec3{-mh+0.28f,y0, mh}, mPos+Vec3{ mh-0.28f,y0, mh}, mPos+Vec3{ mh-0.28f,y1, mh}, mPos+Vec3{-mh+0.28f,y1, mh}, {0,1},{1,1},{1,0},{0,0});
        b.AddQuad(matSebka, mPos+Vec3{ mh-0.28f,y0,-mh}, mPos+Vec3{-mh+0.28f,y0,-mh}, mPos+Vec3{-mh+0.28f,y1,-mh}, mPos+Vec3{ mh-0.28f,y1,-mh}, {0,1},{1,1},{1,0},{0,0});
        b.AddQuad(matSebka, mPos+Vec3{ mh,y0, mh-0.28f}, mPos+Vec3{ mh,y0,-mh+0.28f}, mPos+Vec3{ mh,y1,-mh+0.28f}, mPos+Vec3{ mh,y1, mh-0.28f}, {0,1},{1,1},{1,0},{0,0});
        b.AddQuad(matSebka, mPos+Vec3{-mh,y0,-mh+0.28f}, mPos+Vec3{-mh,y0, mh-0.28f}, mPos+Vec3{-mh,y1, mh-0.28f}, mPos+Vec3{-mh,y1,-mh+0.28f}, {0,1},{1,1},{1,0},{0,0});
    }
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sz = -1; sz <= 1; sz += 2)
        {
            b.AddBox(matCream, mPos + Vec3{sx * (mw * 0.5f - 0.04f), 19.9f, sz * (mw * 0.5f - 0.04f)}, {0.56f, 31.2f, 0.56f});
        }
    }
    // Mid-gallery zellige frieze + upper muqarnas Muezzin balcony (y=35.4m) + merlon battlements + 4 brass Adhan horns
    b.AddBox(matZellige, mPos + Vec3{0, 22.8f, 0}, {mw + 0.36f, 0.90f, mw + 0.36f});
    b.AddBox(matCream,   mPos + Vec3{0, 23.5f, 0}, {mw + 1.05f, 0.55f, mw + 1.05f});
    b.AddBox(matZellige, mPos + Vec3{0, 32.6f, 0}, {mw + 0.32f, 1.85f, mw + 0.32f});
    b.AddBox(matCobalt,  mPos + Vec3{0, 33.85f,0}, {mw + 0.44f, 0.62f, mw + 0.44f});
    b.AddBox(matBrass,   mPos + Vec3{0, 34.35f,0}, {mw + 0.52f, 0.22f, mw + 0.52f});
    b.AddBox(matCream,   mPos + Vec3{0, 35.05f,0}, {mw + 1.15f, 0.65f, mw + 1.15f});
    b.AddBox(matCream,   mPos + Vec3{0, 35.75f,0}, {mw + 1.82f, 0.78f, mw + 1.82f});
    b.AddBox(matWhite,   mPos + Vec3{0, 36.60f,0}, {mw + 1.56f, 1.02f, mw + 1.56f});
    for (int side = 0; side < 4; ++side)
    {
        const float sa = side * Core::kHalfPi;
        const Vec3 dir{std::sin(sa), 0, std::cos(sa)};
        const Vec3 tan{std::cos(sa), 0, -std::sin(sa)};
        b.AddCylinderBetween(matBrass, mPos + dir * 2.95f + Vec3{0, 36.6f, 0},
                             mPos + dir * 3.55f + Vec3{0, 36.45f, 0}, 0.09f, 0.28f, 10);
        for (int k = -2; k <= 2; ++k)
        {
            b.AddBox(matWhite, mPos + dir * 3.02f + tan * (k * 1.14f) + Vec3{0, 37.38f, 0}, {0.42f, 0.62f, 0.42f});
        }
        b.AddBox(matGlass, mPos + Vec3{0, 15.6f, 0} + dir * (mh + 0.04f) - tan * 0.58f, {0.62f, 2.2f, 0.14f}, sa);
        b.AddBox(matGlass, mPos + Vec3{0, 15.6f, 0} + dir * (mh + 0.04f) + tan * 0.58f, {0.62f, 2.2f, 0.14f}, sa);
        b.AddBox(matLantern, mPos + Vec3{0, 39.4f, 0} + dir * 1.48f, {0.72f, 2.15f, 0.14f}, sa);
    }
    // Upper lantern pavilion + ribbed emerald cupola + gleaming 3-sphere brass Jamour finial (total ~47.4m!)
    b.AddBox(matWhite,   mPos + Vec3{0, 39.3f, 0}, {2.88f, 5.2f, 2.88f});
    b.AddBox(matZellige, mPos + Vec3{0, 41.45f,0}, {3.04f, 0.92f, 3.04f});
    b.AddRibbedDome(matEmerald, mPos + Vec3{0, 41.95f, 0}, 1.62f, 2.45f, 14, 10);
    b.AddCylinderY(matBrass, mPos + Vec3{0, 44.30f, 0}, 0.11f, 0.04f, 3.6f, 8);
    b.AddSphere(matBrass, mPos + Vec3{0, 45.05f, 0}, 0.42f, 0.40f, 0.42f, 8, 10);
    b.AddSphere(matBrass, mPos + Vec3{0, 45.92f, 0}, 0.30f, 0.28f, 0.30f, 8, 10);
    b.AddSphere(matBrass, mPos + Vec3{0, 46.62f, 0}, 0.22f, 0.20f, 0.22f, 8, 10);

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
    // Hollow walkable Ketchaoua sanctuary (stairs arrive at y = 3.80m!)
    const int matCarpet  = m.AddMaterial({"Mosque_PrayerCarpet", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.88f});
    const int matCallig  = m.AddMaterial({"Mosque_Calligraphy",  ColorRGBA::FromSRGB8(255, 255, 255), 0.12f, 0.28f, {0.06f, 0.08f, 0.05f}});
    const int matGlass   = m.AddMaterial({"Mosque_StainedGlass", ColorRGBA::FromSRGB8(255, 255, 255), 0.10f, 0.12f, {0.52f, 0.42f, 0.24f}});
    const int matLantern = m.AddMaterial({"Mosque_WarmLantern",  ColorRGBA::FromSRGB8(255, 228, 156), 0.0f, 0.12f, {1.4f, 1.05f, 0.45f}});
    const int matWood    = m.AddMaterial({"Mosque_CedarDoor",    ColorRGBA::FromSRGB8(104, 56, 26),   0.06f, 0.54f});

    b.AddBox(matWhite, { 0.0f, 10.2f, -12.1f}, {22.0f, 12.8f, 0.78f}); // Rear Qibla wall
    b.AddBox(matWhite, {-10.6f,10.2f,  -1.5f}, {0.78f, 12.8f, 22.0f}); // Left wall
    b.AddBox(matWhite, { 10.6f,10.2f,  -1.5f}, {0.78f, 12.8f, 22.0f}); // Right wall
    b.AddBox(matWhite, {-6.75f,10.2f,   9.1f}, {8.50f, 12.8f, 0.78f}); // Front left pier
    b.AddBox(matWhite, { 6.75f,10.2f,   9.1f}, {8.50f, 12.8f, 0.78f}); // Front right pier
    b.AddBox(matWhite, { 0.00f,12.8f,   9.1f}, {5.10f,  7.6f, 0.78f}); // Front arch header (open doorway 5.0m x 5.2m!)
    b.AddBox(matWood,  {-2.40f, 6.2f,   7.7f}, {0.18f,  4.8f, 2.20f}, Core::DegToRad(15.0f));
    b.AddBox(matWood,  { 2.40f, 6.2f,   7.7f}, {0.18f,  4.8f, 2.20f}, Core::DegToRad(-15.0f));
    // Roof ring slabs leaving central dome open from inside
    b.AddBox(matWhite, {0.0f, 16.45f, -9.2f}, {22.0f, 0.45f, 6.4f});
    b.AddBox(matWhite, {0.0f, 16.45f,  6.2f}, {22.0f, 0.45f, 6.4f});
    b.AddBox(matWhite, {-8.2f,16.45f, -1.5f}, {5.6f,  0.45f, 9.6f});
    b.AddBox(matWhite, { 8.2f,16.45f, -1.5f}, {5.6f,  0.45f, 9.6f});
    b.AddBox(matTile,  {0, 15.6f, -1.5f}, {22.3f, 0.95f, 22.3f});
    b.AddBox(matStone, {0, 5.0f,  -12.55f},{22.24f, 2.2f, 0.25f});
    b.AddBox(matStone, {-11.06f, 5.0f, -1.5f}, {0.25f, 2.2f, 22.24f});
    b.AddBox(matStone, { 11.06f, 5.0f, -1.5f}, {0.25f, 2.2f, 22.24f});

    // Ketchaoua interior crimson prayer carpet, calligraphy frieze, marble colonnade, Mihrab & chandelier!
    b.AddQuad(matCarpet, {-10.0f, 3.83f, 8.2f}, {10.0f, 3.83f, 8.2f}, {10.0f, 3.83f, -11.5f}, {-10.0f, 3.83f, -11.5f},
              {0,0},{5,0},{5,5},{0,5});
    b.AddQuad(matCallig, {-9.8f, 11.8f, -11.66f}, {9.8f, 11.8f, -11.66f}, {9.8f, 13.6f, -11.66f}, {-9.8f, 13.6f, -11.66f},
              {0,1},{2,1},{2,0},{0,0});
    b.AddBox(matMarble, {-1.55f, 6.8f, -11.35f}, {0.72f, 6.0f, 0.85f});
    b.AddBox(matMarble, { 1.55f, 6.8f, -11.35f}, {0.72f, 6.0f, 0.85f});
    b.AddRibbedDome(matBrass, {0.0f, 7.6f, -11.45f}, 1.25f, 1.15f, 12, 8);
    for (int side = -1; side <= 1; side += 2)
    {
        for (int row = 0; row < 4; ++row)
        {
            const float cz = -8.2f + row * 4.5f;
            b.AddCylinderY(matWhite, {side * 5.6f, 3.82f, cz}, 0.34f, 0.30f, 8.2f, 14);
            b.AddBox(matBrass,       {side * 5.6f, 12.1f, cz}, {0.86f, 0.38f, 0.86f});
        }
    }
    // Suspended Ketchaoua grand chandelier
    b.AddCylinderY(matBrass, {0, 9.6f, -2.5f}, 0.05f, 0.05f, 11.8f, 8);
    for (int k = 0; k < 14; ++k)
    {
        const float a0 = k * (Core::kTwoPi / 14.0f);
        const float a1 = (k + 1) * (Core::kTwoPi / 14.0f);
        const Vec3 p0{std::sin(a0) * 3.1f, 9.8f, -2.5f + std::cos(a0) * 3.1f};
        const Vec3 p1{std::sin(a1) * 3.1f, 9.8f, -2.5f + std::cos(a1) * 3.1f};
        b.AddCylinderBetween(matBrass, p0, p1, 0.05f, 0.05f, 6);
        b.AddSphere(matLantern, p0 + Vec3{0, 0.24f, 0}, 0.14f, 0.20f, 0.14f, 6, 8);
    }

    // Side & rear glowing stained glass arched windows!
    for (int w = -3; w <= 3; ++w)
    {
        const float o = w * 2.75f;
        b.AddBox(matGlass, {-10.65f, 10.6f, -1.5f + o}, {0.92f, 3.6f, 1.32f});
        b.AddBox(matGlass, { 10.65f, 10.6f, -1.5f + o}, {0.92f, 3.6f, 1.32f});
        if (w != 0) b.AddBox(matGlass, {o, 10.6f, -12.15f}, {1.32f, 3.6f, 0.92f});
        b.AddBox(matTile, {-11.04f, 12.6f, -1.5f + o}, {0.24f, 0.42f, 1.56f});
        b.AddBox(matTile, { 11.04f, 12.6f, -1.5f + o}, {0.24f, 0.42f, 1.56f});
        b.AddBox(matTile, { o, 12.6f, -12.54f}, {1.56f, 0.42f, 0.24f});
    }

    for (int i = 0; i < 4; ++i)
    {
        const float cx = -4.2f + i * 2.8f;
        b.AddCylinderY(matMarble, {cx, 3.8f, 11.6f}, 0.35f, 0.31f, 5.5f, 16);
        b.AddBox(matBrass,        {cx, 9.42f,11.6f}, {0.86f, 0.40f, 0.86f});
    }
    b.AddBox(matStone, {0, 10.6f, 10.6f}, {11.8f, 2.2f, 2.8f});
    b.AddQuad(matCallig, {-4.8f, 9.9f, 12.04f}, {4.8f, 9.9f, 12.04f}, {4.8f, 11.3f, 12.04f}, {-4.8f, 11.3f, 12.04f},
              {0,1},{1,1},{1,0},{0,0});
    for (int a = -1; a <= 1; a += 2)
    {
        b.AddBox(matDark, {a * 3.8f, 6.4f, 9.55f}, {1.6f, 4.6f, 0.28f});
    }

    const int matSebkaK  = m.AddMaterial({"Mosque_MinaretSebka", ColorRGBA::FromSRGB8(255, 255, 255), 0.06f, 0.56f});
    const int matMihrabK = m.AddMaterial({"Mosque_MihrabWall",   ColorRGBA::FromSRGB8(255, 255, 255), 0.10f, 0.28f, {0.08f, 0.07f, 0.05f}});
    b.AddQuad(matMihrabK, {-2.5f, 3.86f, -11.45f}, {2.5f, 3.86f, -11.45f}, {2.5f, 11.4f, -11.45f}, {-2.5f, 11.4f, -11.45f},
              {0,1},{1,1},{1,0},{0,0});

    // Towering 48m twin Ketchaoua Ottoman-Maghrebi octagonal minarets with carved Sebka masonry!
    for (int side = -1; side <= 1; side += 2)
    {
        const Vec3 mp{side * 8.6f, 3.8f, 9.2f};
        b.AddBox(matStone, mp + Vec3{0, 7.5f, 0}, {5.2f, 15.0f, 5.2f});
        b.AddQuad(matSebkaK, mp+Vec3{-2.2f,2.0f,2.63f}, mp+Vec3{2.2f,2.0f,2.63f}, mp+Vec3{2.2f,14.2f,2.63f}, mp+Vec3{-2.2f,14.2f,2.63f}, {0,1},{1,1},{1,0},{0,0});
        b.AddCylinderY(matSebkaK, mp + Vec3{0, 15.0f, 0}, 2.55f, 2.40f, 15.5f, 8);
        b.AddCylinderY(matTile,   mp + Vec3{0, 29.8f, 0}, 2.70f, 2.70f, 1.25f, 8);
        b.AddCylinderY(matStone,  mp + Vec3{0, 31.1f, 0}, 3.25f, 3.25f, 1.15f, 8);
        b.AddCylinderY(matWhite,  mp + Vec3{0, 32.25f, 0}, 1.95f, 1.82f, 6.8f, 8);
        b.AddCylinderY(matTile,   mp + Vec3{0, 38.6f, 0}, 2.08f, 2.08f, 0.72f, 8);
        b.AddRibbedDome(matStone, mp + Vec3{0, 39.2f, 0}, 1.90f, 3.6f, 10, 8);
        b.AddCylinderY(matBrass,  mp + Vec3{0, 42.8f, 0}, 0.11f, 0.04f, 4.2f, 8);
        b.AddSphere(matBrass,     mp + Vec3{0, 43.9f, 0}, 0.42f, 0.42f, 0.42f, 6, 8);
        b.AddSphere(matBrass,     mp + Vec3{0, 44.8f, 0}, 0.28f, 0.28f, 0.28f, 6, 8);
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
// 4. DJAMAA EL DJAZAIR (جامع الجزائر الأعظم — v13.0.0 FULL WALKABLE MASTERPIECE!)
//    Researched authentic architecture:
//    - Hollow walkable 48m x 44m marble prayer hall w/ open triple-arched Sidi Boumediene entrance (+Z)
//    - 50m-proportion ribbed central dome w/ turquoise ceramic ring, clerestory & golden spire
//    - Iconic soaring square Maghrebi minaret (168m scaled from 265m) w/ kaim-naim sebka louvers,
//      6 backlit cyan glass tiers, cantilevered observation decks & 1,200-panel glass soumaah crown!
//    - Full interior: turquoise-emerald Algerian floral prayer carpet, 12 soaring octagonal calla-lily
//      columns, 5-marble translucent onyx Mihrab niche, carved oak & mother-of-pearl stepped Minbar,
//      Andalusian calligraphy frieze bands, stained-glass arches, & 24k gold rosary crystal chandelier!
// ============================================================================
inline SceneModel BuildDjamaaElDjazair()
{
    SceneModel m;
    m.name = "DjamaaElDjazair";
    MeshBuilder b(m);

    const int matTravertine = m.AddMaterial({"Djamaa_Travertine",  ColorRGBA::FromSRGB8(224, 210, 182), 0.04f, 0.56f});
    const int matMarble     = m.AddMaterial({"Mosque_WhiteMarble", ColorRGBA::FromSRGB8(238, 232, 220), 0.14f, 0.22f});
    const int matDuctal     = m.AddMaterial({"Djamaa_Mashrabiya",  ColorRGBA::FromSRGB8(204, 188, 156), 0.04f, 0.54f});
    const int matSebka      = m.AddMaterial({"Mosque_MinaretSebka",ColorRGBA::FromSRGB8(255, 255, 255), 0.06f, 0.52f});
    const int matZellige    = m.AddMaterial({"Mosque_ZelligeTeal", ColorRGBA::FromSRGB8(255, 255, 255), 0.14f, 0.22f});
    const int matTeal       = m.AddMaterial({"Djamaa_TurqRing",    ColorRGBA::FromSRGB8(12, 138, 152),  0.20f, 0.20f});
    const int matGlass      = m.AddMaterial({"Djamaa_SummitGlass", ColorRGBA::FromSRGB8(236, 241, 247), 0.10f, 0.16f, {0.05f, 0.07f, 0.09f}}); // v19 FATAKA: near-white Maghrebi lattice (real 265m look!)
    const int matStained    = m.AddMaterial({"Mosque_StainedGlass",ColorRGBA::FromSRGB8(255, 255, 255), 0.10f, 0.12f, {0.62f, 0.50f, 0.30f}});
    const int matGold       = m.AddMaterial({"Djamaa_GoldSpire",   ColorRGBA::FromSRGB8(232, 186, 52),  0.96f, 0.15f});
    const int matCarpet     = m.AddMaterial({"Mosque_PrayerCarpet",ColorRGBA::FromSRGB8(255, 255, 255), 0.0f,  0.88f});
    const int matCallig     = m.AddMaterial({"Mosque_Calligraphy", ColorRGBA::FromSRGB8(255, 255, 255), 0.12f, 0.28f, {0.10f, 0.12f, 0.08f}});
    const int matMihrab     = m.AddMaterial({"Mosque_MihrabWall",  ColorRGBA::FromSRGB8(255, 255, 255), 0.12f, 0.24f, {0.18f, 0.14f, 0.09f}});
    const int matOnyx       = m.AddMaterial({"Djamaa_OnyxFrame",   ColorRGBA::FromSRGB8(242, 216, 168), 0.18f, 0.18f, {0.26f, 0.19f, 0.09f}});
    const int matOak        = m.AddMaterial({"Mosque_CedarDoor",   ColorRGBA::FromSRGB8(110, 62, 30),   0.08f, 0.46f});
    const int matPearl      = m.AddMaterial({"Djamaa_MotherPearl", ColorRGBA::FromSRGB8(238, 240, 232), 0.42f, 0.18f});
    const int matLantern    = m.AddMaterial({"Mosque_WarmLantern", ColorRGBA::FromSRGB8(255, 232, 162), 0.0f,  0.10f, {1.75f, 1.32f, 0.62f}});
    const int matWater      = m.AddMaterial({"Mosque_WuduWater",   ColorRGBA::FromSRGB8(22, 158, 184),  0.24f, 0.06f});

    // 1. Grand raised white-marble esplanade podium (-8m bedrock foundation skirt + gentle front steps to y=+0.60m!)
    b.AddBox(matTravertine, {0.0f, -4.0f, 4.0f},  {64.0f, 8.0f, 70.0f});
    b.AddBox(matMarble,     {0.0f,  0.30f, 4.0f}, {62.0f, 0.60f, 68.0f});
    for (int s = 0; s < 3; ++s)
    {
        b.AddBox(matMarble, {0.0f, 0.10f + s * 0.20f, 39.2f - s * 0.55f}, {22.0f, 0.20f, 0.62f});
    }

    // 2. HOLLOW WALKABLE PRAYER HALL (interior x in [-22.6..+22.6], z in [-20.6..+20.6], floor y=+0.62m, H=24.0m)
    const float hallH = 24.0f;
    const float wT = 1.25f;
    // Rear Qibla wall (z = -22.0)
    b.AddBox(matTravertine, {  0.0f, hallH * 0.5f + 0.6f, -22.0f}, {48.0f, hallH, wT});
    // Left (x = -24.0) & Right (x = +24.0) perimeter walls
    b.AddBox(matTravertine, {-24.0f, hallH * 0.5f + 0.6f,   0.0f}, {wT, hallH, 45.2f});
    b.AddBox(matTravertine, { 24.0f, hallH * 0.5f + 0.6f,   0.0f}, {wT, hallH, 45.2f});
    // Front wall (z = +22.0) with WIDE OPEN monumental Sidi Boumediene doorway (x in [-5.8..+5.8], y in [0.6..10.8]!)
    b.AddBox(matTravertine, {-14.9f, hallH * 0.5f + 0.6f,  22.0f}, {18.2f, hallH, wT});
    b.AddBox(matTravertine, { 14.9f, hallH * 0.5f + 0.6f,  22.0f}, {18.2f, hallH, wT});
    b.AddBox(matTravertine, {  0.0f, 17.7f,                22.0f}, {11.6f, 13.8f, wT});
    // Ornate golden & turquoise Sidi Boumediene entrance portal frame + open double carved cedar doors pinned flat!
    b.AddBox(matZellige,    {  0.0f, 11.4f,                22.72f},{14.4f, 1.35f, 0.35f});
    b.AddBox(matGold,       { -6.05f, 5.8f,                22.72f},{ 0.55f, 10.4f, 0.42f});
    b.AddBox(matGold,       {  6.05f, 5.8f,                22.72f},{ 0.55f, 10.4f, 0.42f});
    b.AddBox(matOak,        { -6.45f, 5.2f,                20.1f}, { 0.28f,  9.2f, 3.2f});
    b.AddBox(matOak,        {  6.45f, 5.2f,                20.1f}, { 0.28f,  9.2f, 3.2f});
    // Roof slabs surrounding open central dome oculus (so daylight & dome vault soar overhead inside!)
    b.AddBox(matDuctal, {  0.0f, 25.0f, -16.8f}, {50.0f, 1.4f, 12.6f});
    b.AddBox(matDuctal, {  0.0f, 25.0f,  16.8f}, {50.0f, 1.4f, 12.6f});
    b.AddBox(matDuctal, {-17.8f, 25.0f,   0.0f}, {14.4f, 1.4f, 21.6f});
    b.AddBox(matDuctal, { 17.8f, 25.0f,   0.0f}, {14.4f, 1.4f, 21.6f});
    // Exterior decorative cornice & teal turquoise roof fascia
    b.AddBox(matTeal,   {  0.0f, 26.05f,  0.0f}, {50.6f, 0.85f, 46.6f});
    b.AddBox(matGold,   {  0.0f, 26.62f,  0.0f}, {51.0f, 0.32f, 47.0f});

    // 3. MONUMENTAL 50m-PROPORTION CENTRAL RIBBED DOME + CLERESTORY + 24K GOLD FINIAL SPIRE
    b.AddCylinderY(matDuctal,  {0, 25.6f, 0}, 15.8f, 15.4f, 4.2f, 32);
    b.AddCylinderY(matTeal,    {0, 29.8f, 0}, 16.0f, 15.8f, 1.6f, 32);
    b.AddCylinderY(matStained, {0, 27.6f, 0}, 15.95f,15.95f,1.8f, 24);
    b.AddRibbedDome(matMarble, {0, 31.2f, 0}, 15.2f, 14.6f, 32, 14);
    b.AddCylinderY(matGold,    {0, 45.6f, 0}, 0.42f, 0.12f, 9.8f, 10);
    b.AddSphere(matGold,       {0, 49.0f, 0}, 0.85f, 0.85f, 0.85f, 8, 10);
    b.AddSphere(matGold,       {0, 51.8f, 0}, 0.58f, 0.58f, 0.58f, 8, 10);

    // 4. INTERIOR SANCTUARY — TURQUOISE-EMERALD ALGERIAN PRAYER CARPET, CALLA-LILY COLUMNS, ONYX MIHRAB, MINBAR & CHANDELIER!
    b.AddQuad(matCarpet,
              {-22.8f, 0.635f,  20.8f}, { 22.8f, 0.635f,  20.8f},
              { 22.8f, 0.635f, -20.8f}, {-22.8f, 0.635f, -20.8f},
              {0, 0}, {8, 0}, {8, 8}, {0, 8});
    // Interior zellige dado wainscot + Andalusian/Maghrebi Arabic calligraphy ribbon bands on all 4 walls!
    b.AddQuad(matCallig, {-22.4f, 12.2f, -21.25f}, { 22.4f, 12.2f, -21.25f}, { 22.4f, 14.8f, -21.25f}, {-22.4f, 14.8f, -21.25f}, {0,1},{6,1},{6,0},{0,0});
    b.AddQuad(matCallig, {-23.25f,12.2f,  20.0f},  {-23.25f,12.2f, -20.0f},  {-23.25f,14.8f, -20.0f},  {-23.25f,14.8f,  20.0f},  {0,1},{5,1},{5,0},{0,0});
    b.AddQuad(matCallig, { 23.25f,12.2f, -20.0f},  { 23.25f,12.2f,  20.0f},  { 23.25f,14.8f,  20.0f},  { 23.25f,14.8f, -20.0f},  {0,1},{5,1},{5,0},{0,0});
    b.AddQuad(matCallig, {-22.0f, 13.0f,  22.74f}, { 22.0f, 13.0f,  22.74f}, { 22.0f, 15.6f,  22.74f}, {-22.0f, 15.6f,  22.74f}, {0,1},{6,1},{6,0},{0,0});

    // 12 Interior octagonal white calla-lily colonnade columns flaring into sculpted lotus capitals!
    const float colX[4] = {-15.5f, -8.5f, 8.5f, 15.5f};
    const float colZ[3] = {-12.5f,  0.0f, 12.5f};
    for (int ix = 0; ix < 4; ++ix)
    {
        for (int iz = 0; iz < 3; ++iz)
        {
            const float cx = colX[ix], cz = colZ[iz];
            b.AddCylinderY(matGold,   {cx, 0.62f, cz}, 0.92f, 0.82f, 0.55f, 8);
            b.AddCylinderY(matMarble, {cx, 1.15f, cz}, 0.72f, 0.94f, 19.8f, 8);
            b.AddCylinderY(matDuctal, {cx, 20.9f, cz}, 0.94f, 2.35f, 3.6f,  8); // Iconic flared calla-lily capital!
            b.AddCylinderY(matGold,   {cx, 20.6f, cz}, 0.98f, 0.98f, 0.28f, 8);
        }
    }

    // Glowing tall stained-glass arched windows along East, West & Qibla walls
    for (int wi = -2; wi <= 2; ++wi)
    {
        const float wz = wi * 7.4f;
        b.AddBox(matStained, {-23.4f, 7.2f, wz}, {0.35f, 7.4f, 2.6f});
        b.AddBox(matStained, { 23.4f, 7.2f, wz}, {0.35f, 7.4f, 2.6f});
        b.AddBox(matStained, {-24.6f, 7.2f, wz}, {0.22f, 7.4f, 2.6f});
        b.AddBox(matStained, { 24.6f, 7.2f, wz}, {0.22f, 7.4f, 2.6f});
        if (wi != 0)
        {
            b.AddBox(matStained, {wi * 8.2f, 7.2f, -21.4f}, {2.6f, 7.4f, 0.32f});
            b.AddBox(matStained, {wi * 8.2f, 7.2f, -22.6f}, {2.6f, 7.4f, 0.22f});
        }
    }

    // 5-type marble & translucent onyx MIHRAB (المحراب) centered on Qibla wall (z = -21.1m)
    b.AddBox(matOnyx,   { 0.0f,  6.4f, -21.05f}, {7.8f, 11.4f, 0.82f});
    b.AddBox(matGold,   {-3.9f,  6.4f, -20.65f}, {0.38f,11.6f, 0.45f});
    b.AddBox(matGold,   { 3.9f,  6.4f, -20.65f}, {0.38f,11.6f, 0.45f});
    b.AddBox(matGold,   { 0.0f, 12.15f,-20.65f}, {8.2f,  0.48f,0.52f});
    b.AddQuad(matMihrab,{-3.35f, 0.72f,-20.58f}, {3.35f, 0.72f,-20.58f}, {3.35f, 11.4f,-20.58f}, {-3.35f, 11.4f,-20.58f}, {0,1},{1,1},{1,0},{0,0});
    b.AddSphere(matLantern, {0.0f, 9.6f, -20.1f}, 0.36f, 0.52f, 0.36f, 8, 10);

    // Carved Oak & Mother-of-Pearl Stepped MINBAR pulpit (المنبر) to the right of the Mihrab!
    const float mx = 6.8f, mz = -17.6f;
    for (int st = 0; st < 7; ++st)
    {
        const float sh = 0.45f + st * 0.42f;
        b.AddBox(matOak,   {mx, 0.62f + sh * 0.5f, mz + 2.2f - st * 0.48f}, {2.1f, sh, 0.50f});
        b.AddBox(matPearl, {mx, 0.62f + sh + 0.03f, mz + 2.2f - st * 0.48f},{1.7f, 0.04f, 0.14f});
    }
    b.AddBox(matOak,   {mx, 5.1f, mz - 1.1f}, {2.2f, 2.8f, 1.3f});
    b.AddRibbedDome(matGold, {mx, 6.5f, mz - 1.1f}, 1.05f, 1.35f, 12, 6);

    // Iconic 13.7m-style 24k Gold & Crystal Rosary Chandelier (الثريا العملاقة — suspended under dome!)
    b.AddCylinderY(matGold, {0, 15.2f, 0}, 0.18f, 0.18f, 26.0f, 8);
    const float ringR[3] = {6.8f, 4.4f, 2.2f};
    const float ringY[3] = {15.6f, 13.9f, 12.4f};
    const int   ringN[3] = {14, 10, 6};
    for (int ti = 0; ti < 3; ++ti)
    {
        for (int k = 0; k < ringN[ti]; ++k)
        {
            const float a = k * (Core::kTwoPi / ringN[ti]);
            const float lx = std::cos(a) * ringR[ti];
            const float lz = std::sin(a) * ringR[ti];
            b.AddBox(matGold,       {lx * 0.5f, ringY[ti] + 0.12f, lz * 0.5f}, {ringR[ti], 0.12f, 0.14f}, -a);
            b.AddCylinderY(matGold, {lx, ringY[ti] - 0.15f, lz}, 0.24f, 0.18f, 0.36f, 8);
            b.AddSphere(matLantern, {lx, ringY[ti] - 0.52f, lz}, 0.30f, 0.42f, 0.30f, 6, 8);
        }
    }

    // 5. EXTERIOR SOARING CALLA-LILY PORTICO COLONNADE & COURTYARD ABLUTION FOUNTAIN (+Z Sahn!)
    for (int i = -4; i <= 4; ++i)
    {
        if (i == 0) continue; // Wide clear vista directly into Sidi Boumediene doorway!
        const float cx = i * 5.6f;
        b.AddCylinderY(matMarble, {cx, 0.60f, 28.2f}, 0.85f, 1.08f, 21.0f, 8);
        b.AddCylinderY(matDuctal, {cx, 21.5f, 28.2f}, 1.08f, 2.55f, 3.2f,  8);
    }
    b.AddBox(matDuctal, {0.0f, 24.8f, 28.2f}, {49.6f, 1.8f, 7.6f});
    // Serene turquoise zellige courtyard fountain (x=0, z=+34.2) off to side so entry path stays clear
    for (int side = -1; side <= 1; side += 2)
    {
        const float fx = side * 14.5f, fz = 33.2f;
        b.AddCylinderY(matMarble,  {fx, 0.60f, fz}, 3.4f, 3.2f, 0.68f, 12);
        b.AddCylinderY(matZellige, {fx, 0.85f, fz}, 2.95f,2.95f,0.36f, 12);
        b.AddCylinderY(matWater,   {fx, 1.18f, fz}, 2.82f,2.82f,0.10f, 12);
        b.AddCylinderY(matGold,    {fx, 1.24f, fz}, 0.32f,0.14f,1.35f, 8);
    }

    // 6. ICONIC SOARING SQUARE MAGHREBI MINARET (168m scaled from world-record 265m!)
    const Vec3 mp{-34.5f, 0.0f, 12.0f};
    b.AddBox(matTravertine, mp + Vec3{0, -4.0f, 0}, {19.5f, 8.0f, 19.5f});
    b.AddBox(matSebka,      mp + Vec3{0, 74.0f, 0}, {16.2f, 148.0f, 16.2f});
    // Corner dressed white-marble pilasters running full height
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            b.AddBox(matMarble, mp + Vec3{sx * 7.75f, 74.0f, sz * 7.75f}, {1.65f, 148.0f, 1.65f});
    // 6 backlit cyan glass museum/observation tiers + kaim-naim moucharaby ledges
    for (int tier = 0; tier < 6; ++tier)
    {
        const float ty = 22.0f + tier * 22.0f;
        b.AddBox(matGlass,  mp + Vec3{0, ty, 0},        {16.7f, 5.2f, 11.4f});
        b.AddBox(matGlass,  mp + Vec3{0, ty, 0},        {11.4f, 5.2f, 16.7f});
        b.AddBox(matDuctal, mp + Vec3{0, ty + 8.5f, 0}, {17.4f, 1.5f, 17.4f});
        if (tier % 2 == 1)
            b.AddBox(matTeal, mp + Vec3{0, ty + 10.0f, 0}, {17.0f, 0.9f, 17.0f});
    }
    // Illuminated 1,200-panel glass soumaah crown lantern (y = 148..168m) + 24k gold crescent spire!
    b.AddBox(matMarble, mp + Vec3{0, 149.2f, 0}, {18.2f, 2.6f, 18.2f});
    b.AddBox(matGlass,  mp + Vec3{0, 158.0f, 0}, {13.6f, 15.2f, 13.6f});
    b.AddBox(matDuctal, mp + Vec3{0, 166.6f, 0}, {14.8f, 3.2f, 14.8f});
    b.AddBox(matGold,   mp + Vec3{0, 168.5f, 0}, {15.2f, 0.7f, 15.2f});
    b.AddCylinderY(matGold, mp + Vec3{0, 168.8f, 0}, 0.45f, 0.12f, 12.5f, 8);
    b.AddSphere(matGold,    mp + Vec3{0, 173.8f, 0}, 0.92f, 0.92f, 0.92f, 8, 10);
    b.AddSphere(matLantern, mp + Vec3{0, 161.5f, 0}, 1.4f,  2.2f,  1.4f,  6, 8);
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
    const int matTerra    = m.AddMaterial({"Roof_Terracotta",       ColorRGBA::FromSRGB8(198, 84, 30),   0.0f, 0.70f});
    const int matAwningG  = m.AddMaterial({"Cafe_AwningEmerald",    ColorRGBA::FromSRGB8(0, 128, 64),    0.0f, 0.68f});
    const int matAwningW  = m.AddMaterial({"Cafe_AwningWhite",      ColorRGBA::FromSRGB8(224, 214, 194), 0.0f, 0.70f});
    const int matZellige  = m.AddMaterial({"Cafe_ZelligeBase",      ColorRGBA::FromSRGB8(12, 134, 140),  0.12f, 0.24f});
    const int matWoodDoor = m.AddMaterial({"Algiers_CedarDoor",     ColorRGBA::FromSRGB8(96, 54, 28),    0.05f, 0.60f});
    // v20.0.0: VIVID SATURATED palette — bougainvillea magenta, vivid teal/green/ochre painted shutters, coral wash
    const int matBougain = m.AddMaterial({"Algiers_Bougainvillea", ColorRGBA::FromSRGB8(206, 44, 122),  0.0f, 0.66f});
    const int matTealShut= m.AddMaterial({"Algiers_TealShutter",   ColorRGBA::FromSRGB8(18, 148, 152),  0.06f, 0.46f});
    const int matGreenShut=m.AddMaterial({"Algiers_GreenShutter",  ColorRGBA::FromSRGB8(22, 158, 78),   0.06f, 0.46f});
    const int matOchreShut=m.AddMaterial({"Algiers_OchreShutter",  ColorRGBA::FromSRGB8(216, 152, 28),  0.05f, 0.48f});
    const int matCoralBand=m.AddMaterial({"Algiers_CoralBand",     ColorRGBA::FromSRGB8(214, 96, 66),   0.0f, 0.70f});
    const int matGoldTrim = m.AddMaterial({"Algiers_GoldSign",     ColorRGBA::FromSRGB8(240, 186, 44),  0.18f, 0.32f});
    const int matCrack    = m.AddMaterial({"Algiers_WallCrack",    ColorRGBA::FromSRGB8(66, 58, 48),    0.0f, 0.94f});
    const int matClothR   = m.AddMaterial({"Laundry_Red",          ColorRGBA::FromSRGB8(212, 46, 40),   0.0f, 0.72f});
    const int matClothW   = m.AddMaterial({"Laundry_White",        ColorRGBA::FromSRGB8(238, 234, 226), 0.0f, 0.74f});
    const int matClothB   = m.AddMaterial({"Laundry_Blue",         ColorRGBA::FromSRGB8(36, 110, 214),  0.0f, 0.72f});
    const int matClothG   = m.AddMaterial({"Laundry_Green",        ColorRGBA::FromSRGB8(36, 160, 88),   0.0f, 0.72f});
    const int matClothY   = m.AddMaterial({"Laundry_Yellow",       ColorRGBA::FromSRGB8(236, 204, 62),  0.0f, 0.72f});

    const float W = 15.0f, D = 12.0f;
    const int floors = 4;
    const float floorH = 3.5f;
    const float groundH = 4.1f;
    const float totalH = groundH + (floors - 1) * floorH;

    // Core facade block + deep -3.2m underground foundation skirt (ZERO floating buildings on Algiers slopes!)
    // + heavy ground stone wainscot + horizontal floor stringcourses + terracotta roof cornice
    b.AddBox(matPlinth, {0, -1.60f, 0}, {W + 0.32f, 3.20f, D + 0.32f});
    b.AddBox(matPlaster, {0, totalH * 0.5f, 0}, {W, totalH, D});
    b.AddBox(withCafeGround ? matZellige : matPlinth, {0, 0.90f, 0}, {W + 0.22f, 1.80f, D + 0.22f});
    // v20.0.0: vivid coral storefront sign band with gold trim — instant saturation pop on the street
    b.AddBox(matCoralBand, {0, 3.62f, 0}, {W + 0.34f, 0.30f, D + 0.34f});
    b.AddBox(matGoldTrim,  {0, 3.80f, 0}, {W + 0.30f, 0.06f, D + 0.30f});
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
    // v20.0.0: hairline plaster cracks (diagonal thin boxes) — agedAlgiers wall storytelling
    b.AddBox(matCrack, {-5.6f, 8.2f,  D * 0.5f + 0.07f}, {0.10f, 2.6f, 0.06f}, 0.0f, 0.0f, Core::DegToRad(28.0f));
    b.AddBox(matCrack, { 5.1f, 11.0f, D * 0.5f + 0.07f}, {0.08f, 1.8f, 0.06f}, 0.0f, 0.0f, Core::DegToRad(-34.0f));
    b.AddBox(matCrack, { W * 0.5f + 0.07f, 6.4f, -3.2f},  {0.06f, 3.1f, 0.10f}, 0.0f, 0.0f, Core::DegToRad(22.0f));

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
                // v20.0.0: vivid shutter colour cycle — cobalt / teal / green / ochre
                const int shutMat = ((col + f * 2 + (zSign > 0 ? 0 : 1)) & 3) == 0 ? matBlueShut
                                  : ((col + f * 2 + (zSign > 0 ? 0 : 1)) & 3) == 1 ? matTealShut
                                  : ((col + f * 2 + (zSign > 0 ? 0 : 1)) & 3) == 2 ? matGreenShut
                                                                               : matOchreShut;
                b.AddBox(matGlass,    {cx, fy + 1.68f, fz + out * 0.05f}, {1.28f, 2.15f, 0.14f});
                b.AddBox(matCream,    {cx, fy + 2.88f, fz + out * 0.15f}, {2.12f, 0.22f, 0.22f}); // Window pediment lintel
                b.AddBox(shutMat,     {cx - 0.88f, fy + 1.68f, fz + out * 0.12f}, {0.46f, 2.15f, 0.10f});
                b.AddBox(shutMat,     {cx + 0.88f, fy + 1.68f, fz + out * 0.12f}, {0.46f, 2.15f, 0.10f});
                // v20.0.0: flower box with bougainvillea blossoms on every other balcony window (street-level delight!)
                if ((col + f) % 3 == 0)
                {
                    b.AddBox(matWoodDoor, {cx, fy + 0.62f, fz + out * 0.24f}, {1.34f, 0.24f, 0.30f});
                    b.AddSphere(matBougain, {cx - 0.44f, fy + 0.80f, fz + out * 0.28f}, 0.15f, 0.13f, 0.12f, 6, 8);
                    b.AddSphere(matGoldTrim,{cx,         fy + 0.82f, fz + out * 0.28f}, 0.13f, 0.12f, 0.11f, 6, 8);
                    b.AddSphere(matBougain, {cx + 0.44f, fy + 0.80f, fz + out * 0.28f}, 0.15f, 0.13f, 0.12f, 6, 8);
                }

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
                    // v20.0.0: bougainvillea cascade spilling from the balcony rail
                    b.AddSphere(matBougain, {sx + out * 0.72f, fy + 0.46f, cz - 0.75f}, 0.17f, 0.20f, 0.17f, 6, 8);
                    b.AddSphere(matBougain, {sx + out * 0.74f, fy + 0.30f, cz + 0.25f}, 0.15f, 0.26f, 0.15f, 6, 8);
                    b.AddSphere(matGoldTrim,{sx + out * 0.72f, fy + 0.44f, cz + 0.85f}, 0.14f, 0.16f, 0.14f, 6, 8);
                }
            }
        }
    }

    // v20.0.0: Algerian street-life — two laundry lines with vivid hanging cloth (white 804, blue džallaba, red, green, yellow)
    {
        const float ly1 = groundH + 0.55f, ly2 = groundH + floorH + 0.55f;
        const int clothMats[5] = {matClothW, matClothB, matClothR, matClothG, matClothY};
        for (int line = 0; line < 2; ++line)
        {
            const float ly = (line == 0) ? ly1 : ly2;
            const float zOff = D * 0.5f + 0.46f + line * 0.14f;
            b.AddCylinderBetween(matIron, {-6.9f, ly, zOff}, {6.9f, ly, zOff}, 0.016f, 0.016f, 6);
            for (int c = 0; c < 6; ++c)
            {
                const float cx = -5.9f + c * 2.15f + line * 0.8f;
                const float drop = 0.55f + 0.22f * ((c * 7 + line * 3) % 4);
                b.AddBox(clothMats[(c + line * 2) % 5], {cx, ly - drop * 0.5f, zOff + 0.02f}, {1.15f, drop, 0.045f});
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

    // Authentic Algerian pitched terracotta roof tiles (قرمود) + red clay hollow brick (ياجور) parapet & chimneys!
    const int matQarmoud = m.AddMaterial({"Algiers_RoofQarmoud", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.78f});
    const int matYajour  = m.AddMaterial({"Algiers_BrickYajour", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.86f});
    // Sloped mansard/Mediterranean qarmoud roof overhangs on front & rear
    b.AddBox(matQarmoud, {0.0f, totalH + 1.55f,  D * 0.25f + 0.15f}, {W + 0.85f, 0.28f, D * 0.56f}, 0.0f,  Core::DegToRad(22.0f));
    b.AddBox(matQarmoud, {0.0f, totalH + 1.55f, -D * 0.25f - 0.15f}, {W + 0.85f, 0.28f, D * 0.56f}, 0.0f, -Core::DegToRad(22.0f));
    b.AddBox(matQarmoud, {0.0f, totalH + 2.42f, 0.0f},               {W + 0.92f, 0.42f, 0.65f});
    // Red clay Algerian brick (ياجور) rooftop staircase penthouse, side wall band & twin chimneys
    b.AddBox(matYajour,  {-W * 0.30f, totalH + 1.85f, -1.6f}, {3.6f, 2.2f, 3.2f});
    b.AddBox(matYajour,  { W * 0.36f, totalH + 2.65f,  1.2f}, {1.05f, 1.65f, 1.05f});
    b.AddBox(matYajour,  {-W * 0.48f - 0.04f, totalH * 0.50f, 0.0f}, {0.14f, totalH * 0.94f, D * 0.94f});
    b.AddBox(matYajour,  { W * 0.48f + 0.04f, totalH * 0.50f, 0.0f}, {0.14f, totalH * 0.94f, D * 0.94f});

    // Rooftop Algerian satellite dishes ("paraboles") & blue water cistern tank
    for (int d = 0; d < 3; ++d)
    {
        const Vec3 dp{-4.2f + d * 4.0f, totalH + 2.55f, 2.4f - (d % 2) * 3.2f};
        b.AddCylinderY(matIron, dp, 0.06f, 0.05f, 1.15f, 6);
        b.AddSphere(matACBody, dp + Vec3{0.0f, 1.25f, 0.18f}, 0.62f, 0.56f, 0.16f, 6, 12);
    }
    b.AddCylinderY(matBlueShut, {4.6f, totalH + 2.15f, -3.4f}, 1.05f, 1.05f, 1.75f, 12);
    // v20.0.0: twin rooftop TV yagi antennas (classic Algiers rooflines!)
    for (int a = 0; a < 2; ++a)
    {
        const float ax = -5.6f + a * 9.4f, az = -3.6f + a * 1.4f;
        b.AddCylinderY(matIron, {ax, totalH + 2.6f, az}, 0.055f, 0.045f, 3.1f, 6);
        for (int bar = 0; bar < 4; ++bar)
        {
            b.AddBox(matIron, {ax, totalH + 2.0f + bar * 0.62f, az}, {1.35f - bar * 0.28f, 0.045f, 0.045f});
        }
    }
    // v20.0.0: rooftop bougainvillea terrace urn — magenta crown visible from the street
    b.AddCylinderY(matTerra, {0.8f, totalH + 2.35f, 3.6f}, 0.42f, 0.30f, 0.72f, 8);
    b.AddSphere(matBougain, {0.8f, totalH + 3.05f, 3.6f}, 0.72f, 0.58f, 0.72f, 8, 10);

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

    // Deep -3.0m Casbah hillside stone retaining skirt so stepped-hill houses NEVER float!
    b.AddBox(matStone, {0, -1.50f, 0}, {9.64f, 3.00f, 9.84f});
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
    // v20.0.0: vivid Casbah extras — bougainvillea magenta, gold ochre trim, cracked lime
    const int matBougainC = m.AddMaterial({"Casbah_Bougainvillea", ColorRGBA::FromSRGB8(210, 50, 128), 0.0f, 0.66f});
    const int matGoldC    = m.AddMaterial({"Casbah_GoldTrim",      ColorRGBA::FromSRGB8(238, 190, 58),  0.14f, 0.34f});
    const int matCrackC   = m.AddMaterial({"Casbah_WallCrack",     ColorRGBA::FromSRGB8(70, 64, 52),    0.0f, 0.94f});
    const int matClothRC  = m.AddMaterial({"Laundry_Red",          ColorRGBA::FromSRGB8(212, 46, 40),   0.0f, 0.72f});
    const int matClothWC  = m.AddMaterial({"Laundry_White",        ColorRGBA::FromSRGB8(238, 234, 226), 0.0f, 0.74f});
    const int matClothBC  = m.AddMaterial({"Laundry_Blue",         ColorRGBA::FromSRGB8(36, 110, 214),  0.0f, 0.72f});
    const int matClothGC  = m.AddMaterial({"Laundry_Green",        ColorRGBA::FromSRGB8(36, 160, 88),   0.0f, 0.72f});
    const int matClothYC  = m.AddMaterial({"Laundry_Yellow",       ColorRGBA::FromSRGB8(236, 204, 62),  0.0f, 0.72f});

    b.AddBox(matTrim, {-1.6f, 1.55f, 4.82f}, {2.25f, 2.95f, 0.24f}); // Carved limestone portal
    b.AddBox(matDoor, {-1.6f, 1.45f, 4.92f}, {1.65f, 2.55f, 0.18f});
    b.AddBox(matTerra,{-1.6f, 3.12f, 5.26f}, {2.45f, 0.16f, 0.85f}, 0, Core::DegToRad(22.0f)); // Glazed green/terra door awning
    // v20.0.0: vivid bougainvillea spilling over the door arch + gold-painted portal studs
    b.AddSphere(matBougainC, {-2.75f, 2.95f, 5.05f}, 0.42f, 0.34f, 0.26f, 6, 8);
    b.AddSphere(matBougainC, {-0.45f, 2.88f, 5.02f}, 0.34f, 0.30f, 0.24f, 6, 8);
    b.AddSphere(matBougainC, {-1.62f, 3.42f, 5.02f}, 0.30f, 0.22f, 0.22f, 6, 8);
    b.AddSphere(matGoldC,    {-2.52f, 1.62f, 5.05f}, 0.09f, 0.09f, 0.06f, 6, 8);
    b.AddSphere(matGoldC,    {-0.68f, 1.62f, 5.05f}, 0.09f, 0.09f, 0.06f, 6, 8);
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
        // v20.0.0: geranium window box — vivid geranium red + magenta spill
        b.AddBox(matTerra, {wx, 4.68f, 6.44f}, {1.45f, 0.16f, 0.22f});
        b.AddSphere(matClothRC, {wx - 0.42f, 4.80f, 6.47f}, 0.13f, 0.11f, 0.10f, 6, 8);
        b.AddSphere(matBougainC,{wx + 0.05f, 4.82f, 6.47f}, 0.14f, 0.12f, 0.10f, 6, 8);
        b.AddSphere(matClothRC, {wx + 0.48f, 4.80f, 6.47f}, 0.12f, 0.10f, 0.09f, 6, 8);
    }
    b.AddBox(matDark, {0.0f, 8.7f, 6.78f}, {1.28f, 1.44f, 0.14f});
    b.AddBox(matDoor, {-0.84f, 8.7f, 6.86f}, {0.46f, 1.44f, 0.08f});
    b.AddBox(matDoor, { 0.84f, 8.7f, 6.86f}, {0.46f, 1.44f, 0.08f});
    // Authentic Algiers wall split-AC condenser unit & rooftop terracotta parapet cap + satellite dishes (paraboles!)
    b.AddBox(matAC,   {3.4f, 5.15f, 6.28f}, {0.82f, 0.54f, 0.34f});
    b.AddBox(matDark, {3.28f,5.15f, 6.46f}, {0.38f, 0.38f, 0.04f});
    b.AddBox(matTerra,{0.0f, 11.12f, 6.82f},{9.90f, 0.22f, 0.44f});
    b.AddCylinderY(matIron, {-2.6f, 10.9f, 2.2f}, 0.05f, 0.04f, 1.45f, 6);
    // v20.0.0: rooftop TV yagi antenna
    b.AddCylinderY(matIron, {3.6f, 11.4f, -3.4f}, 0.05f, 0.04f, 2.6f, 6);
    for (int bar = 0; bar < 4; ++bar)
        b.AddBox(matIron, {3.6f, 10.9f + bar * 0.55f, -3.4f}, {1.15f - bar * 0.24f, 0.04f, 0.04f});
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
    // v20.0.0: hairline cracks on Casbah lime-washed walls + vivid laundry line high on the facade
    b.AddBox(matCrackC, {-3.6f, 7.6f, 6.83f}, {0.09f, 2.4f, 0.05f}, 0.0f, 0.0f, Core::DegToRad(24.0f));
    b.AddBox(matCrackC, { 4.1f, 4.2f, 6.83f}, {0.07f, 1.7f, 0.05f}, 0.0f, 0.0f, Core::DegToRad(-30.0f));
    {
        const int clothMatsC[5] = {matClothWC, matClothBC, matClothRC, matClothGC, matClothYC};
        b.AddCylinderBetween(matIron, {-4.6f, 7.35f, 7.02f}, {4.6f, 7.35f, 7.02f}, 0.014f, 0.014f, 6);
        for (int c = 0; c < 5; ++c)
        {
            const float cx = -3.6f + c * 1.85f;
            const float drop = 0.45f + 0.2f * ((c * 5) % 3);
            b.AddBox(clothMatsC[c % 5], {cx, 7.35f - drop * 0.5f, 7.03f}, {1.02f, drop, 0.04f});
        }
    }

    // Authentic Algerian red clay brick (ياجور) lower wall & rooftop pitched terracotta tiles (قرمود)!
    const int matYajourC  = m.AddMaterial({"Algiers_BrickYajour", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.86f});
    const int matQarmoudC = m.AddMaterial({"Algiers_RoofQarmoud", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.78f});
    b.AddBox(matYajourC,  { 0.0f, 11.45f, 6.72f}, {9.85f, 0.92f, 0.36f});
    b.AddBox(matYajourC,  {-4.82f, 5.45f, 0.9f},  {0.20f, 10.6f, 10.8f});
    b.AddBox(matYajourC,  { 0.0f, 12.1f, -2.2f},  {4.4f, 2.2f, 3.8f});
    b.AddBox(matQarmoudC, { 0.0f, 13.45f, -1.25f},{4.85f, 0.24f, 2.45f}, 0.0f,  Core::DegToRad(24.0f));
    b.AddBox(matQarmoudC, { 0.0f, 13.45f, -3.15f},{4.85f, 0.24f, 2.45f}, 0.0f, -Core::DegToRad(24.0f));
    b.AddBox(matQarmoudC, { 0.0f, 11.25f, 6.95f}, {10.2f, 0.22f, 1.35f}, 0.0f,  Core::DegToRad(22.0f));
    b.AddBox(matQarmoudC, { 0.0f,  3.82f, 6.22f}, {3.6f,  0.18f, 1.15f}, 0.0f,  Core::DegToRad(20.0f));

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
    const int matPri = m.AddMaterial({"Human_LacosteTex", ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.72f});
    const int matSec = m.AddMaterial({"Human_Secondary",  ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.70f});
    const int matAcc = m.AddMaterial({"Human_Accent",     ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.70f});
    const int matZip = m.AddMaterial({"Human_MetalZip",   ColorRGBA::FromSRGB8(212, 218, 226), 0.88f, 0.22f});

    // Organic continuous torso loft y=0 (waist/hips overlap) -> y=+0.53m (neck base), facing -Z!
    // Front (-Z) and back (+Z) mapped directly with planar UVs [0..1] onto cropped T_Lacoste_Tracksuit_D.jpg
    // so the REAL woven piqué cotton, white chest band, navy piping, zipper & green Lacoste croc show crisply!
    const float ys[10]  = {-0.03f, 0.04f, 0.12f, 0.20f, 0.28f, 0.35f, 0.42f, 0.47f, 0.51f, 0.54f};
    const float rxs[10] = {0.172f, 0.166f, 0.170f, 0.186f, 0.206f, 0.224f, 0.232f, 0.198f, 0.126f, 0.088f};
    const float rzs[10] = {0.114f, 0.108f, 0.110f, 0.120f, 0.130f, 0.132f, 0.122f, 0.106f, 0.092f, 0.080f};
    constexpr int S = 24;
    auto& sm = m.GetOrCreateSubMesh(matPri);
    const uint32_t baseV = static_cast<uint32_t>(sm.vertices.size());
    for (int r = 0; r < 10; ++r)
    {
        const float y = ys[r];
        const float v = 1.0f - (y + 0.03f) / 0.57f; // 0 = collar top, 1 = waistband bottom
        for (int i = 0; i <= S; ++i)
        {
            const float a = static_cast<float>(i) / S * Core::kTwoPi;
            const float ca = std::cos(a), sa = std::sin(a);
            float zScale = 1.0f;
            if (sa < 0.0f && y >= 0.22f && y <= 0.44f) zScale = 1.09f; // natural pectoral volume
            if (sa > 0.0f && y >= 0.04f && y <= 0.18f) zScale = 0.93f; // natural lumbar hollow
            const Vec3 p{ca * rxs[r], y, sa * rzs[r] * zScale};
            const Vec3 n = Vec3{ca / rxs[r], (r == 8 || r == 9) ? 0.35f : 0.0f, sa / (rzs[r] * zScale)}.Normalized();
            // Seamless mirror-free planar X UV so front chest (-Z, sa<0) shows exact centered Lacoste jacket!
            const float u = Core::Clamp(0.5f + (p.x / 0.46f), 0.02f, 0.98f);
            sm.vertices.push_back({p, n, {u, Core::Clamp(v, 0.02f, 0.98f)}});
        }
    }
    for (int r = 0; r < 9; ++r)
    {
        for (int i = 0; i < S; ++i)
        {
            const uint32_t i0 = baseV + r * (S + 1) + i;
            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = i0 + (S + 1);
            const uint32_t i3 = i2 + 1;
            sm.indices.push_back(i0); sm.indices.push_back(i2); sm.indices.push_back(i1);
            sm.indices.push_back(i1); sm.indices.push_back(i2); sm.indices.push_back(i3);
        }
    }
    // Sporty high Lacoste zip collar, metal slider zipper, & seamless rounded deltoid shoulder blends
    b.AddCylinderY(matAcc, {0, 0.495f, 0}, 0.090f, 0.084f, 0.070f, 20);
    b.AddCylinderBetween(matZip, {0, 0.01f, -0.112f}, {0, 0.30f, -0.143f}, 0.006f, 0.006f, 6);
    b.AddCylinderBetween(matZip, {0, 0.30f, -0.143f}, {0, 0.50f, -0.110f}, 0.006f, 0.006f, 6);
    b.AddSphere(matSec, {-0.218f, 0.422f, 0.0f}, 0.088f, 0.082f, 0.086f, 12, 16);
    b.AddSphere(matSec, { 0.218f, 0.422f, 0.0f}, 0.088f, 0.082f, 0.086f, 12, 16);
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
    // Joint pivot sits at y = 0, limb extends straight DOWN to y = -len with generous smooth rounded joint overlap (ZERO robot gaps!)
    b.AddAnatomicalLimbY(matPri, 0.036f, -len - 0.028f, rxTop * 1.04f, rzTop * 1.04f, rxMid, rzMid, rxBot * 1.04f, rzBot * 1.04f, midBias, 18);
    b.AddSphere(matPri, {0.0f, 0.0f, 0.0f}, rxTop * 1.02f, rxTop * 0.96f, rzTop * 1.02f, 10, 14);
    b.AddSphere(matPri, {0.0f, -len, 0.0f}, rxBot * 1.02f, rxBot * 0.96f, rzBot * 1.02f, 10, 14);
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
    const int matFace = m.AddMaterial({"Human_FaceTex",  ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.54f});
    const int matSkin = m.AddMaterial({"Human_Skin",     ColorRGBA::FromSRGB8(224, 184, 152), 0.0f, 0.54f});
    const int matHair = m.AddMaterial({"Human_Hair",     ColorRGBA::FromSRGB8(22, 18, 16),    0.0f, 0.78f});
    const int matHat  = m.AddMaterial({"Human_Hat",      headGearStyle == 2 ? ColorRGBA::FromSRGB8(224, 220, 210)
                                                       : headGearStyle == 3 ? ColorRGBA::FromSRGB8(14, 48, 122)
                                                       : ColorRGBA::FromSRGB8(18, 24, 34), 0.04f, 0.62f});
    const int matCroc = m.AddMaterial({"Human_HatBadge", headGearStyle == 3 ? ColorRGBA::FromSRGB8(232, 190, 52)
                                                       : ColorRGBA::FromSRGB8(12, 168, 74), 0.22f, 0.34f});

    // Organic continuous neck blending seamlessly into torso collar (starts y=-0.025m!)
    b.AddCylinderY(matSkin, {0, -0.025f, 0.004f}, 0.062f, 0.055f, 0.125f, 20);

    // HIGH-RES SCULPTED ORGANIC HUMAN HEAD with cylindrical front-face UVs matching T_Human_Face_Algerian_D.jpg!
    // (-Z = nose front => u=0.50; eyes sit near v=0.40; lips near v=0.68; fade beard & chin v=0.72..0.90!)
    auto& sm = m.GetOrCreateSubMesh(matFace);
    constexpr int RINGS = 24;
    constexpr int SEGS  = 28;
    const uint32_t baseV = static_cast<uint32_t>(sm.vertices.size());
    for (int r = 0; r <= RINGS; ++r)
    {
        const float tf = static_cast<float>(r) / RINGS; // 0 = crown top, 1 = chin bottom
        const float phi = tf * Core::kPi;
        const float sp = std::sin(phi), cp = std::cos(phi);
        for (int s = 0; s <= SEGS; ++s)
        {
            const float sf = static_cast<float>(s) / SEGS; // 0..1 around azimuth, 0.5 = straight front (-Z)
            const float theta = (sf - 0.5f) * Core::kTwoPi; // 0 at -Z
            const float sx = std::sin(theta), cz = -std::cos(theta);
            // Natural human cranium + tapered jaw/chin + gentle cheekbone + organic nose bridge relief!
            float rx = 0.094f * (tf > 0.55f ? Core::Lerp(1.0f, 0.68f, (tf - 0.55f) / 0.45f) : 1.0f);
            float ry = 0.122f;
            float rz = 0.106f * (tf > 0.60f ? Core::Lerp(1.0f, 0.86f, (tf - 0.60f) / 0.40f) : 1.0f);
            float px = sp * sx * rx;
            float py = 0.180f + cp * ry;
            float pz = sp * cz * rz;
            // Subtle organic nose bridge & chin prominence facing -Z (NO blocky attached cylinder!)
            const float frontMask = std::max(0.0f, -cz);
            const float noseHoriz = std::exp(-theta * theta * 26.0f);
            const float noseVert  = std::exp(-(tf - 0.54f) * (tf - 0.54f) * 85.0f);
            pz -= 0.022f * noseHoriz * noseVert * frontMask;
            const float browVert  = std::exp(-(tf - 0.42f) * (tf - 0.42f) * 140.0f);
            pz -= 0.005f * std::exp(-theta * theta * 5.0f) * browVert;
            const float chinVert  = std::exp(-(tf - 0.82f) * (tf - 0.82f) * 90.0f);
            pz -= 0.011f * std::exp(-theta * theta * 8.0f) * chinVert;
            // Cylindrical UV map matching our audited T_Human_Face_Algerian_D.jpg:
            // front face [-65..+65 deg] maps across U=[0.24..0.76], top-of-head..chin maps V=[0.04..0.94]
            const float u = Core::Clamp(0.50f + (theta / Core::kPi) * 0.48f, 0.01f, 0.99f);
            const float v = Core::Clamp(0.04f + tf * 0.90f, 0.01f, 0.99f);
            const Vec3 n = Vec3{px / (rx * rx), (py - 0.180f) / (ry * ry), pz / (rz * rz)}.Normalized();
            sm.vertices.push_back({{px, py, pz}, n, {u, v}});
        }
    }
    for (int r = 0; r < RINGS; ++r)
    {
        for (int s = 0; s < SEGS; ++s)
        {
            const uint32_t i0 = baseV + r * (SEGS + 1) + s;
            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = i0 + (SEGS + 1);
            const uint32_t i3 = i2 + 1;
            sm.indices.push_back(i0); sm.indices.push_back(i1); sm.indices.push_back(i2);
            sm.indices.push_back(i1); sm.indices.push_back(i3); sm.indices.push_back(i2);
        }
    }
    // Soft sculpted human ears
    b.AddSphere(matSkin, {-0.091f, 0.170f, 0.004f}, 0.013f, 0.029f, 0.018f, 8, 10);
    b.AddSphere(matSkin, { 0.091f, 0.170f, 0.004f}, 0.013f, 0.029f, 0.018f, 8, 10);

    // Sleek taper-fade back/top hair shell hugging the rear cranium (never overlaps face!)
    b.AddSphere(matHair, {0, 0.228f, 0.022f}, 0.092f, 0.072f, 0.096f, 12, 16);

    if (headGearStyle == 0)
    {
        b.AddSphere(matHair, {0, 0.270f, -0.004f}, 0.088f, 0.044f, 0.098f, 10, 14);
    }
    else if (headGearStyle == 1)
    {
        // Sporty Lacoste baseball cap with smooth curved visor + green crocodile emblem!
        b.AddSphere(matHat,  {0, 0.242f, 0.002f}, 0.102f, 0.068f, 0.110f, 12, 18);
        b.AddSphere(matHat,  {0, 0.226f,-0.114f}, 0.088f, 0.011f, 0.070f, 8, 14);
        b.AddSphere(matCroc, {0, 0.258f,-0.106f}, 0.020f, 0.011f, 0.006f, 6, 8);
    }
    else if (headGearStyle == 2)
    {
        // Traditional respectful Maghrebi white mosque chachia/kufi cap
        b.AddCylinderY(matHat, {0, 0.242f, 0.002f}, 0.098f, 0.094f, 0.052f, 18);
        b.AddSphere(matHat,    {0, 0.292f, 0.002f}, 0.094f, 0.022f, 0.096f, 8, 16);
    }
    else
    {
        // Algerian DGSN Police peaked cap with gold badge!
        b.AddCylinderY(matHat, {0, 0.238f, 0.002f}, 0.100f, 0.114f, 0.056f, 18);
        b.AddSphere(matHat,    {0, 0.290f, 0.002f}, 0.114f, 0.024f, 0.118f, 8, 16);
        b.AddSphere(matHair,   {0, 0.230f,-0.110f}, 0.086f, 0.010f, 0.060f, 8, 14);
        b.AddSphere(matCroc,   {0, 0.266f,-0.108f}, 0.019f, 0.019f, 0.008f, 6, 8);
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
    const int matGlass   = m.AddMaterial({"TMAX_Windscreen",    ColorRGBA::FromSRGB8(24, 34, 48, 255), 0.28f, 0.06f, {0,0,0}, true, false});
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

    // SMOOTH 13-STATION ULTRA-REALISTIC 2026 TMAX 560 TECH MAX FRONT NOSE COWL (zero sharp polygonal creases!)
    {
        auto cowlRing = [](float z, float yBot, float yTop, float wBot, float wMid, float wTop)
        {
            const float yMid = Core::Lerp(yBot, yTop, 0.56f);
            std::vector<Vec3> rg;
            constexpr int S = 16;
            rg.reserve(S);
            for (int i = 0; i < S; ++i)
            {
                const float a = static_cast<float>(i) / S * Core::kTwoPi; // 0 = bottom, PI/2 = +X, PI = top
                const float sx = std::sin(a);
                const float cy = -std::cos(a); // -1 bot .. +1 top
                const float t = 0.5f * (cy + 1.0f);
                const float w = (t < 0.56f)
                    ? Core::Lerp(wBot, wMid, std::sin(t / 0.56f * Core::kHalfPi))
                    : Core::Lerp(wMid, wTop, 1.0f - std::cos((t - 0.56f) / 0.44f * Core::kHalfPi));
                const float y = Core::Lerp(yBot, yTop, t);
                const float zPull = (1.0f - std::abs(sx)) * (t > 0.65f ? -0.025f : 0.015f) + std::abs(sx) * 0.032f;
                rg.push_back({sx * w, (std::abs(t - 0.56f) < 0.05f) ? yMid : y, z + zPull});
            }
            return rg;
        };
        const float zs[9]    = {-1.07f,-1.01f,-0.93f,-0.83f,-0.72f,-0.60f,-0.49f,-0.40f,-0.32f};
        const float yB[9]    = { 0.72f, 0.68f, 0.64f, 0.59f, 0.54f, 0.49f, 0.45f, 0.42f, 0.40f};
        const float yT[9]    = { 0.79f, 0.87f, 0.94f, 1.01f, 1.07f, 1.11f, 1.12f, 1.09f, 1.03f};
        const float wB[9]    = { 0.05f, 0.12f, 0.17f, 0.21f, 0.23f, 0.24f, 0.23f, 0.22f, 0.20f};
        const float wM[9]    = { 0.12f, 0.22f, 0.28f, 0.32f, 0.34f, 0.33f, 0.31f, 0.28f, 0.24f};
        const float wT[9]    = { 0.07f, 0.15f, 0.21f, 0.25f, 0.27f, 0.26f, 0.24f, 0.21f, 0.17f};
        std::vector<std::vector<Vec3>> cowl;
        for (int i = 0; i < 9; ++i) cowl.push_back(cowlRing(zs[i], yB[i], yT[i], wB[i], wM[i], wT[i]));
        b.AddSmoothLoft(matBody, cowl, true, false);
    }
    // Gloss-black recessed twin aggressive nose intake mask + central ram-air duct + Yamaha round side badge!
    b.AddBox(matGlossBk, {0, 0.79f, -0.97f}, {0.42f, 0.15f, 0.14f}, 0, Core::DegToRad(24.0f));
    b.AddBox(matBlack,   {0, 0.66f, -0.84f}, {0.34f, 0.16f, 0.26f}, 0, Core::DegToRad(18.0f));
    for (int s = -1; s <= 1; s += 2)
    {
        // Razor-sharp 2026 twin projector-eye LED headlights + upper boomerang white DRL eyebrows + turn indicator slits
        b.AddBox(matLED, {s * 0.145f, 0.810f, -1.045f}, {0.168f, 0.044f, 0.032f}, Core::DegToRad(-s * 17.0f), Core::DegToRad(18.0f));
        b.AddSphere(matChrome, {s * 0.125f, 0.810f, -1.055f}, 0.022f, 0.020f, 0.012f, 6, 10); // Projector lens ring!
        b.AddBox(matLED, {s * 0.158f, 0.858f, -1.018f}, {0.182f, 0.019f, 0.032f}, Core::DegToRad(-s * 21.0f), Core::DegToRad(14.0f));
        b.AddBox(matReflect, {s * 0.255f, 0.775f, -0.935f}, {0.048f, 0.018f, 0.068f}, Core::DegToRad(-s * 34.0f), Core::DegToRad(12.0f));
        // Iconic silver round Yamaha tuning-fork badge on upper front side cowl!
        b.AddCylinderX(matChrome, {s * 0.325f, 0.985f, -0.62f}, 0.029f, 0.010f, 16);
        b.AddCylinderX(matBlack,  {s * 0.330f, 0.985f, -0.62f}, 0.023f, 0.008f, 16);
        // Signature matte-silver C-boomerang cheek curve framing mid-chassis (iconic TMAX DNA!)
        b.AddCylinderBetween(matChrome, {s * 0.275f, 0.82f, -0.34f}, {s * 0.285f, 0.56f, -0.14f}, 0.026f, 0.030f, 10);
        b.AddCylinderBetween(matChrome, {s * 0.285f, 0.56f, -0.14f}, {s * 0.275f, 0.42f,  0.22f}, 0.030f, 0.026f, 10);
        b.AddBox(matBlack, {s * 0.268f, 0.60f, -0.52f}, {0.065f, 0.42f, 0.22f}, 0, Core::DegToRad(-38.0f));
    }

    // Tall Sculpted Smooth Double-Bubble Smoked Electric Windscreen (seamless curved loft!)
    b.AddBox(matGlossBk, {0, 1.07f, -0.64f}, {0.26f, 0.22f, 0.035f}, 0, Core::DegToRad(-46.0f));
    {
        constexpr int NX = 14, NY = 6;
        auto screenPt = [](int ix, int iy, float thickOff) -> Vec3 {
            const float u = (static_cast<float>(ix) / (NX - 1)) * 2.0f - 1.0f;
            const float v = static_cast<float>(iy) / (NY - 1);
            const float halfW = Core::Lerp(0.245f, 0.165f, std::pow(v, 1.25f));
            const float x = u * halfW;
            const float arch = (1.0f - u * u) * (0.068f * (1.0f - 0.25f * v));
            const float bubble = std::exp(-u * u * 3.2f) * std::sin(v * Core::kPi) * 0.028f;
            const float y = Core::Lerp(1.05f, 1.46f - u * u * 0.065f, v);
            const float z = Core::Lerp(-0.70f, -0.35f, v) - arch - bubble + thickOff;
            return {x, y, z};
        };
        for (int iy = 0; iy < NY - 1; ++iy)
        {
            for (int ix = 0; ix < NX - 1; ++ix)
            {
                const Vec3 p00 = screenPt(ix, iy, 0.0f),     p10 = screenPt(ix + 1, iy, 0.0f);
                const Vec3 p11 = screenPt(ix + 1, iy + 1, 0),p01 = screenPt(ix, iy + 1, 0.0f);
                b.AddQuad(matGlass, p00, p10, p11, p01, {0, 0}, {1, 0}, {1, 1}, {0, 1});
                const Vec3 q00 = screenPt(ix, iy, 0.011f),     q10 = screenPt(ix + 1, iy, 0.011f);
                const Vec3 q11 = screenPt(ix + 1, iy + 1, 0.011f), q01 = screenPt(ix, iy + 1, 0.011f);
                b.AddQuad(matGlass, q01, q11, q10, q00, {0, 0}, {1, 0}, {1, 1}, {0, 1});
            }
        }
    }

    // Cockpit: UV-mapped 7-inch Full-Color Garmin TFT Dash + Switchgear Cubes + Brake Master Cylinders + Levers!
    b.AddBox(matBlack, {0, 1.06f, -0.50f}, {0.27f, 0.145f, 0.052f}, 0, Core::DegToRad(-38.0f));
    b.AddQuad(matTFT,
              {-0.112f, 1.028f, -0.448f}, { 0.112f, 1.028f, -0.448f},
              { 0.112f, 1.116f, -0.514f}, {-0.112f, 1.116f, -0.514f},
              {0, 1}, {1, 1}, {1, 0}, {0, 0});
    b.AddCylinderBetween(matDarkGr, {-0.38f, 1.03f, -0.28f}, {0.38f, 1.03f, -0.28f}, 0.018f, 0.018f, 14);
    b.AddBox(matDarkGr, {0, 1.02f, -0.28f}, {0.14f, 0.052f, 0.068f}); // Central brushed handlebar clamp!
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matBlack,        {s * 0.24f, 1.035f, -0.28f}, {0.056f, 0.058f, 0.056f}); // Switchgear cube
        b.AddBox(matGlossBk,      {s * 0.21f, 1.068f, -0.31f}, {0.042f, 0.030f, 0.036f}); // Brake fluid reservoir
        b.AddCylinderX(matBlack,  {s * 0.34f, 1.03f, -0.28f}, 0.024f, 0.138f, 14);        // Heated grips
        b.AddCylinderX(matChrome, {s * 0.42f, 1.03f, -0.28f}, 0.020f, 0.028f, 12);        // Bar-end weights
        b.AddCylinderBetween(matChrome, {s * 0.24f, 1.02f, -0.33f}, {s * 0.37f, 1.015f, -0.35f}, 0.007f, 0.005f, 6);
        b.AddCylinderBetween(matBlack, {s * 0.21f, 1.08f, -0.64f}, {s * 0.32f, 1.24f, -0.74f}, 0.012f, 0.010f, 8);
        b.AddCylinderBetween(matBlack, {s * 0.32f, 1.24f, -0.74f}, {s * 0.38f, 1.29f, -0.72f}, 0.010f, 0.009f, 8);
        b.AddSphere(matBlack, {s * 0.41f, 1.30f, -0.71f}, 0.075f, 0.044f, 0.028f, 10, 14);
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

    // Swept Smooth-Lofted 2026 TMAX Ceramic-Grey Tail Fairing + Two-Tier Stitched Leather Seat + Grab Rails!
    {
        auto tailRing = [](float z, float yBot, float yTop, float wMax)
        {
            std::vector<Vec3> rg;
            constexpr int S = 14;
            for (int i = 0; i < S; ++i)
            {
                const float a = static_cast<float>(i) / S * Core::kTwoPi;
                const float sx = std::sin(a);
                const float t = 0.5f * (-std::cos(a) + 1.0f);
                const float w = wMax * (0.45f + 0.55f * std::sin(t * Core::kPi));
                rg.push_back({sx * w, Core::Lerp(yBot, yTop, t), z});
            }
            return rg;
        };
        std::vector<std::vector<Vec3>> tail = {
            tailRing(0.18f, 0.50f, 0.74f, 0.255f),
            tailRing(0.42f, 0.56f, 0.81f, 0.250f),
            tailRing(0.68f, 0.66f, 0.88f, 0.228f),
            tailRing(0.90f, 0.77f, 0.93f, 0.185f),
            tailRing(1.06f, 0.84f, 0.95f, 0.125f),
        };
        b.AddSmoothLoft(matBody, tail, true, false);
    }
    for (int s = -1; s <= 1; s += 2)
    {
        // Sculpted brushed passenger grab rails sweeping rearward
        b.AddCylinderBetween(matChrome, {s * 0.205f, 0.87f, 0.54f}, {s * 0.165f, 0.975f, 0.92f}, 0.017f, 0.015f, 12);
        b.AddCylinderBetween(matChrome, {s * 0.165f, 0.975f, 0.92f}, {s * 0.115f, 0.955f, 1.04f}, 0.015f, 0.013f, 10);
    }
    // v7.0.0 Showroom 2026 TMAX 560 Tech MAX: sculpted dual-tone titanium Akrapovic exhaust,
    // aero nose winglets, Ohlins gold monoshock, stitched saddle bolster, rear hugger & T-LED array!
    const int matTitanium = m.AddMaterial({"TMAX_BrushedTitan", ColorRGBA::FromSRGB8(168, 174, 182), 0.92f, 0.22f});
    const int matBlueTip  = m.AddMaterial({"TMAX_HeatBlueTip",  ColorRGBA::FromSRGB8(78, 128, 212),  0.96f, 0.14f});
    for (int s = -1; s <= 1; s += 2)
    {
        // Front aerodynamic matte-carbon downforce nose winglets & radiator side louver vents
        b.AddBox(matBlack,    {s * 0.305f, 0.72f, -0.86f}, {0.095f, 0.018f, 0.17f}, Core::DegToRad(-s * 18.0f), Core::DegToRad(-12.0f));
        b.AddBox(matTitanium, {s * 0.260f, 0.34f, -0.04f}, {0.105f, 0.012f, 0.74f}); // CNC brushed footplate grip
        b.AddBox(matGold,     {s * 0.238f, 0.73f,  0.52f}, {0.014f, 0.024f, 0.22f}, 0, Core::DegToRad(-14.0f)); // Gold "TMAX 560" tail badge bar!
    }
    b.AddSphere(matSeat, {0, 0.768f, 0.12f}, 0.212f, 0.080f, 0.32f, 16, 22); // Plush heated Alcantara rider saddle
    b.AddSphere(matSeat, {0, 0.865f, 0.36f}, 0.162f, 0.084f, 0.150f, 12, 18);// Sculpted adjustable lumbar bolster
    b.AddBox(matGold,    {0, 0.840f, 0.43f}, {0.18f, 0.012f, 0.020f});       // Gold contrast bolster stitch band
    b.AddSphere(matSeat, {0, 0.908f, 0.68f}, 0.192f, 0.074f, 0.30f, 16, 22); // Elevated pillion saddle

    // Die-cast dual-sided aluminum swingarm + belt guard + rear tire hugger + Ohlins gold horizontal monoshock!
    b.AddBox(matDarkGr, {-0.148f, 0.32f, 0.54f}, {0.066f, 0.098f, 0.66f});
    b.AddBox(matDarkGr, { 0.148f, 0.32f, 0.54f}, {0.060f, 0.092f, 0.64f});
    b.AddBox(matBlack,  {-0.165f, 0.40f, 0.56f}, {0.045f, 0.032f, 0.56f}); // Drive belt cover
    b.AddCylinderBetween(matGold, {0.0f, 0.44f, 0.34f}, {0.0f, 0.52f, 0.62f}, 0.036f, 0.036f, 12); // Gold monoshock spring!
    for (int k = 0; k < 4; ++k)
    {
        const float ha = Core::DegToRad(-60.0f + k * 24.0f);
        b.AddBox(matBlack, {0, 0.296f + std::cos(ha) * 0.328f, 0.788f + std::sin(ha) * 0.328f},
                 {0.195f, 0.022f, 0.125f}, 0, -ha); // Curved carbon rear tire hugger
    }

    // Akrapovic-style high-swept 36° hexagonal titanium/carbon exhaust + carbon heat shield + heat-blued twin end-caps!
    b.AddCylinderBetween(matTitanium, {0.18f, 0.28f, 0.14f}, {0.238f, 0.42f, 0.56f}, 0.034f, 0.040f, 14);
    b.AddCylinderBetween(matTitanium, {0.238f,0.44f, 0.55f}, {0.272f, 0.74f, 1.00f}, 0.072f, 0.088f, 6); // Hex titanium canister
    b.AddCylinderBetween(matBlack,    {0.236f,0.43f, 0.54f}, {0.244f, 0.48f, 0.62f}, 0.076f, 0.080f, 6); // Inlet carbon clamp
    b.AddCylinderBetween(matBlack,    {0.268f,0.72f, 0.97f}, {0.282f, 0.81f, 1.09f}, 0.090f, 0.064f, 6); // Sculpted carbon tip cap
    b.AddCylinderBetween(matBlueTip,  {0.276f,0.78f, 1.05f}, {0.288f, 0.83f, 1.12f}, 0.026f, 0.024f, 12);// Heat-blued upper outlet
    b.AddCylinderBetween(matBlueTip,  {0.272f,0.74f, 1.05f}, {0.284f, 0.79f, 1.12f}, 0.024f, 0.022f, 12);// Heat-blued lower outlet
    b.AddBox(matBlack,    {0.304f, 0.585f, 0.76f}, {0.028f, 0.155f, 0.46f}, 0, Core::DegToRad(-35.0f));  // Carbon heat shield
    b.AddBox(matGold,     {0.320f, 0.595f, 0.78f}, {0.008f, 0.036f, 0.12f}, 0, Core::DegToRad(-35.0f));  // Exhaust emblem badge
    b.AddCylinderX(matChrome, {0.320f, 0.52f, 0.67f}, 0.009f, 0.008f, 8);
    b.AddCylinderX(matChrome, {0.320f, 0.65f, 0.85f}, 0.009f, 0.008f, 8);

    // v9.0.0: Refined 2026 Tech MAX detailing — flush radiator louver, red Brembo pin, keyless dial & clean pillion grab rails!
    const int matSilverBoom = m.AddMaterial({"TMAX_SilverBoomerang", ColorRGBA::FromSRGB8(206, 212, 220), 0.90f, 0.18f});
    const int matBremboRed  = m.AddMaterial({"TMAX_BrakeAccent",     ColorRGBA::FromSRGB8(216, 30, 36),   0.48f, 0.24f});
    // Flush honeycomb radiator intake grille recessed behind front wheel
    b.AddBox(matDarkGr, {0, 0.50f, -0.56f}, {0.25f, 0.17f, 0.04f}, 0, Core::DegToRad(-18.0f));
    for (int gi = 0; gi < 5; ++gi)
        b.AddBox(matBlack, {0, 0.44f + gi * 0.030f, -0.582f}, {0.22f, 0.010f, 0.014f});
    // Brushed chrome nose emblem & keyless smart-ignition dial
    b.AddCylinderBetween(matChrome, {0, 0.945f, -0.92f}, {0, 0.950f, -0.955f}, 0.022f, 0.022f, 14);
    b.AddCylinderBetween(matChrome, {0, 0.72f, -0.35f},  {0, 0.74f, -0.33f},  0.025f, 0.025f, 14);
    for (int s = -1; s <= 1; s += 2)
    {
        // Sculpted cast-aluminum pillion grab rails hugging the ceramic-grey tail!
        b.AddCylinderBetween(matSilverBoom, {s * 0.212f, 0.875f, 0.56f}, {s * 0.195f, 0.925f, 0.93f}, 0.016f, 0.014f, 10);
        // Anodized red radial Brembo caliper accent badge
        b.AddBox(matBremboRed, {s * 0.118f, 0.285f, -0.715f}, {0.018f, 0.032f, 0.022f});
    }
    // Razor-sharp 3D Split T-Shaped Glowing LED Taillight + Recessed Amber Turn Slits + Yellow Wilaya 16 Plate!
    b.AddBox(matGlossBk, {0, 0.895f, 1.035f}, {0.33f, 0.15f, 0.15f}, 0, Core::DegToRad(-14.0f));
    b.AddBox(matTail,    {0, 0.932f, 1.112f}, {0.30f, 0.042f, 0.032f});
    b.AddBox(matTail,    {0, 0.862f, 1.112f}, {0.048f, 0.132f, 0.032f}); // Signature bright T-light stem
    b.AddBox(matReflect, {-0.145f, 0.880f, 1.095f}, {0.055f, 0.020f, 0.026f}); // Left rear indicator
    b.AddBox(matReflect, { 0.145f, 0.880f, 1.095f}, {0.055f, 0.020f, 0.026f}); // Right rear indicator
    b.AddBox(matBlack,   {0, 0.65f, 1.05f}, {0.13f, 0.36f, 0.036f}, 0, Core::DegToRad(26.0f));
    b.AddBox(matPlateY,  {0, 0.58f, 1.11f}, {0.275f, 0.200f, 0.016f}, 0, Core::DegToRad(26.0f));

    return m;
}

// Helper: superellipse smooth curved ring for sculpted organic motorcycle fairings!
inline std::vector<Vec3> MakeScooterRing(float z, float yBot, float yTop, float halfW,
                                         float power = 2.6f, float nosePull = 0.0f, int segs = 18)
{
    std::vector<Vec3> rg;
    rg.reserve(segs);
    const float yc = 0.5f * (yBot + yTop);
    const float ry = 0.5f * (yTop - yBot);
    const float expP = 2.0f / std::max(1.2f, power);
    for (int i = 0; i < segs; ++i)
    {
        const float a = static_cast<float>(i) / segs * Core::kTwoPi;
        const float sa = std::sin(a);
        const float ca = -std::cos(a);
        const float sx = (sa >= 0.0f ? 1.0f : -1.0f) * std::pow(std::abs(sa), expP);
        const float sy = (ca >= 0.0f ? 1.0f : -1.0f) * std::pow(std::abs(ca), expP);
        const float zp = nosePull * (1.0f - std::abs(sx));
        rg.push_back({sx * halfW, yc + sy * ry, z + zp});
    }
    return rg;
}

// Helper: continuous curved arc mudguard/fender tightly hugging a wheel tire!
inline void AddCurvedFender(MeshBuilder& b, int mat, const Vec3& wheelC, float r,
                            float halfW, float startDeg, float endDeg, int steps = 10)
{
    constexpr int WSEGS = 6;
    auto pt = [&](int is, int iw, float dr) -> Vec3 {
        const float t = static_cast<float>(is) / steps;
        const float ang = Core::DegToRad(Core::Lerp(startDeg, endDeg, t));
        const float u = (static_cast<float>(iw) / WSEGS) * 2.0f - 1.0f;
        const float taper = 1.0f - 0.24f * std::pow(std::abs(t * 2.0f - 1.0f), 1.8f);
        const float rr = r + dr - u * u * 0.022f;
        return {wheelC.x + u * halfW * taper, wheelC.y + std::cos(ang) * rr, wheelC.z + std::sin(ang) * rr};
    };
    for (int is = 0; is < steps; ++is)
    {
        for (int iw = 0; iw < WSEGS; ++iw)
        {
            b.AddQuad(mat, pt(is, iw, 0.012f), pt(is, iw + 1, 0.012f), pt(is + 1, iw + 1, 0.012f), pt(is + 1, iw, 0.012f), {0,0},{1,0},{1,1},{0,1});
            b.AddQuad(mat, pt(is + 1, iw, 0.0f), pt(is + 1, iw + 1, 0.0f), pt(is, iw + 1, 0.0f), pt(is, iw, 0.0f), {0,0},{1,0},{1,1},{0,1});
        }
    }
}

// ============================================================================
// 8B. VMS DRIVER 150 (دراجة درايفر — Algeria's #1 Sport Scooter, Bejaia VMS Industrie!)
//     Smooth-lofted organic 2025 RR bi-tone Metallic Orange & Gunmetal Grey, 13" dual-disc wheels!
// ============================================================================
inline SceneModel BuildMotoDriver150()
{
    SceneModel m;
    m.name = "Moto_Driver150";
    MeshBuilder b(m);

    const int matOrange  = m.AddMaterial({"DRV_MetallicOrange", ColorRGBA::FromSRGB8(236, 86, 14),   0.64f, 0.16f});
    const int matGrey    = m.AddMaterial({"DRV_GunmetalGrey",   ColorRGBA::FromSRGB8(48, 54, 62),    0.62f, 0.24f});
    const int matBlack   = m.AddMaterial({"DRV_MattePlastic",   ColorRGBA::FromSRGB8(22, 24, 29),    0.08f, 0.68f});
    const int matSeat    = m.AddMaterial({"DRV_StitchedSeat",   ColorRGBA::FromSRGB8(26, 28, 32),    0.04f, 0.66f});
    const int matWhite   = m.AddMaterial({"DRV_SportStripe",    ColorRGBA::FromSRGB8(242, 244, 248), 0.16f, 0.22f});
    const int matTire    = m.AddMaterial({"DRV_RadialTire",     ColorRGBA::FromSRGB8(18, 20, 24),    0.0f,  0.86f});
    const int matRim     = m.AddMaterial({"DRV_AlloyRim",       ColorRGBA::FromSRGB8(36, 40, 46),    0.86f, 0.20f});
    const int matDisc    = m.AddMaterial({"DRV_BrakeDisc",      ColorRGBA::FromSRGB8(202, 208, 214), 0.94f, 0.18f});
    const int matChrome  = m.AddMaterial({"DRV_Chrome",         ColorRGBA::FromSRGB8(226, 232, 238), 0.96f, 0.12f});
    const int matRedCal  = m.AddMaterial({"DRV_RedCaliper",     ColorRGBA::FromSRGB8(220, 30, 32),   0.54f, 0.22f});
    const int matLED     = m.AddMaterial({"DRV_DualOpticLED",   ColorRGBA::FromSRGB8(242, 250, 255), 0.0f,  0.04f, {1.45f, 1.60f, 1.85f}});
    const int matAmber   = m.AddMaterial({"DRV_BlinkerAmber",   ColorRGBA::FromSRGB8(248, 132, 16),  0.10f, 0.16f, {0.55f, 0.22f, 0.02f}});
    const int matTail    = m.AddMaterial({"DRV_TailLED",        ColorRGBA::FromSRGB8(248, 22, 26),   0.0f,  0.06f, {1.45f, 0.10f, 0.08f}});
    const int matDash    = m.AddMaterial({"DRV_LCDPod",         ColorRGBA::FromSRGB8(28, 178, 248),  0.0f,  0.08f, {0.28f, 0.78f, 1.20f}});
    const int matPlateY  = m.AddMaterial({"DZ_RearPlateYellow", ColorRGBA::FromSRGB8(244, 194, 18),  0.08f, 0.30f});

    auto buildWheel13 = [&](const Vec3& c, float outerR, float w)
    {
        const float rimR = outerR * 0.66f;
        const float minR = (outerR - rimR) * 0.54f;
        b.AddTorusX(matTire, c, outerR - minR, std::min(minR, w * 0.49f), 28, 12);
        b.AddCylinderX(matTire, c, outerR * 0.99f, w * 0.60f, 26);
        b.AddTorusX(matOrange, c + Vec3{ w * 0.32f, 0, 0}, rimR * 0.98f, 0.010f, 24, 6);
        b.AddTorusX(matOrange, c + Vec3{-w * 0.32f, 0, 0}, rimR * 0.98f, 0.010f, 24, 6);
        b.AddCylinderX(matRim, c, rimR * 0.92f, w * 0.52f, 22);
        b.AddCylinderX(matRim, c, rimR * 0.26f, w * 0.86f, 14);
        b.AddCylinderX(matChrome, c, rimR * 0.11f, w * 1.02f, 10);
        for (int s = 0; s < 5; ++s)
        {
            const float a = (static_cast<float>(s) / 5.0f) * Core::kTwoPi;
            for (int pair = -1; pair <= 1; pair += 2)
            {
                const float ap = a + pair * 0.16f;
                const Vec3 p0{0, std::cos(a) * rimR * 0.22f, std::sin(a) * rimR * 0.22f};
                const Vec3 p1{0, std::cos(ap) * rimR * 0.92f, std::sin(ap) * rimR * 0.92f};
                for (int sx = -1; sx <= 1; sx += 2)
                    b.AddCylinderBetween(matRim, c + Vec3{sx * w * 0.24f, 0, 0} + p0, c + Vec3{sx * w * 0.27f, 0, 0} + p1, 0.011f, 0.008f, 6);
            }
        }
        b.AddCylinderX(matDisc, c + Vec3{-w * 0.48f, 0, 0}, rimR * 0.80f, 0.008f, 22);
        b.AddBox(matRedCal,     c + Vec3{-w * 0.52f, 0.03f, rimR * 0.56f}, {0.038f, 0.072f, 0.050f});
    };

    buildWheel13({0, 0.248f, -0.665f}, 0.248f, 0.126f);
    buildWheel13({0, 0.254f,  0.655f}, 0.254f, 0.140f);

    // Hydraulic front forks + sleek curved arc mudguard hugging the 13" tire!
    for (int s = -1; s <= 1; s += 2)
    {
        const float fx = s * 0.094f;
        b.AddCylinderBetween(matGrey,   {fx, 0.248f, -0.665f}, {fx, 0.50f, -0.565f}, 0.022f, 0.022f, 12);
        b.AddCylinderBetween(matChrome, {fx, 0.48f,  -0.575f}, {fx, 0.89f, -0.410f}, 0.016f, 0.016f, 12);
    }
    AddCurvedFender(b, matOrange, {0, 0.248f, -0.665f}, 0.268f, 0.084f, -46.0f, 38.0f, 12);

    // Sculpted sleek smooth-lofted VMS Driver 150 V-nose aerodynamic front shield!
    {
        std::vector<std::vector<Vec3>> nose = {
            MakeScooterRing(-0.80f, 0.57f, 0.67f, 0.065f, 2.2f, -0.045f, 18),
            MakeScooterRing(-0.74f, 0.52f, 0.78f, 0.155f, 2.3f, -0.055f, 18),
            MakeScooterRing(-0.66f, 0.46f, 0.88f, 0.215f, 2.4f, -0.050f, 18),
            MakeScooterRing(-0.56f, 0.40f, 0.94f, 0.232f, 2.5f, -0.032f, 18),
            MakeScooterRing(-0.46f, 0.34f, 0.96f, 0.220f, 2.6f, -0.012f, 18),
            MakeScooterRing(-0.37f, 0.30f, 0.92f, 0.192f, 2.7f,  0.008f, 18),
        };
        b.AddSmoothLoft(matOrange, nose, true, true);
        // Dark gunmetal inner legshield & central V-intake aero mask!
        std::vector<std::vector<Vec3>> mask = {
            MakeScooterRing(-0.815f, 0.59f, 0.65f, 0.048f, 2.1f, -0.03f, 14),
            MakeScooterRing(-0.750f, 0.62f, 0.79f, 0.115f, 2.2f, -0.04f, 14),
            MakeScooterRing(-0.655f, 0.72f, 0.90f, 0.125f, 2.3f, -0.03f, 14),
            MakeScooterRing(-0.555f, 0.82f, 0.95f, 0.100f, 2.3f, -0.01f, 14),
        };
        b.AddSmoothLoft(matGrey, mask, true, true);
        // Sleek slanted lower keel connecting front apron to floorboard
        std::vector<std::vector<Vec3>> keel = {
            MakeScooterRing(-0.54f, 0.24f, 0.42f, 0.195f, 3.0f, 0.0f, 14),
            MakeScooterRing(-0.34f, 0.19f, 0.33f, 0.212f, 3.4f, 0.0f, 14),
            MakeScooterRing( 0.08f, 0.19f, 0.33f, 0.216f, 3.4f, 0.0f, 14),
            MakeScooterRing( 0.28f, 0.24f, 0.40f, 0.205f, 3.0f, 0.0f, 14),
        };
        b.AddSmoothLoft(matGrey, keel, true, true);
    }
    // Flat ribbed matte-black grip floorboard + white VMS racing side pinstripes + recessed dual-optic eyes!
    b.AddBox(matBlack, {0, 0.326f, -0.11f}, {0.37f, 0.024f, 0.50f});
    for (int ri = 0; ri < 6; ++ri)
        b.AddBox(matGrey, {0, 0.340f, -0.30f + ri * 0.075f}, {0.32f, 0.007f, 0.020f});
    for (int s = -1; s <= 1; s += 2)
    {
        // Angry recessed twin LED headlights + corner amber eyebrow blinkers + sporty white racing flash
        b.AddSphere(matLED,   {s * 0.105f, 0.635f, -0.768f}, 0.068f, 0.032f, 0.026f, 10, 14);
        b.AddBox(matAmber,    {s * 0.165f, 0.735f, -0.708f}, {0.062f, 0.020f, 0.042f}, Core::DegToRad(s * 28.0f), Core::DegToRad(-18.0f));
        b.AddCylinderBetween(matWhite, {s * 0.228f, 0.56f, -0.60f}, {s * 0.222f, 0.78f, -0.45f}, 0.011f, 0.008f, 6);
    }

    // Smooth sculpted handlebar cowl + smoked flyscreen + glowing cyan digital dash + mirrors + levers!
    {
        std::vector<std::vector<Vec3>> hc = {
            MakeScooterRing(-0.56f, 0.96f, 1.05f, 0.115f, 2.2f, -0.025f, 14),
            MakeScooterRing(-0.46f, 0.94f, 1.09f, 0.178f, 2.3f, -0.015f, 14),
            MakeScooterRing(-0.36f, 0.95f, 1.06f, 0.155f, 2.4f,  0.005f, 14),
        };
        b.AddSmoothLoft(matOrange, hc, true, true);
    }
    b.AddSphere(matBlack, {0, 1.11f, -0.50f}, 0.135f, 0.085f, 0.024f, 10, 14); // Smoked bubble flyscreen!
    b.AddBox(matDash,     {0, 1.068f,-0.39f}, {0.145f, 0.068f, 0.018f}, 0, Core::DegToRad(26.0f));
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderBetween(matBlack,  {s * 0.16f, 1.01f, -0.42f}, {s * 0.35f, 1.00f, -0.34f}, 0.018f, 0.021f, 10);
        b.AddCylinderBetween(matChrome, {s * 0.18f, 1.00f, -0.45f}, {s * 0.32f, 0.99f, -0.39f}, 0.006f, 0.005f, 6);
        b.AddCylinderBetween(matBlack,  {s * 0.16f, 1.07f, -0.43f}, {s * 0.28f, 1.19f, -0.41f}, 0.008f, 0.007f, 6);
        b.AddSphere(matBlack,           {s * 0.31f, 1.21f, -0.41f}, 0.068f, 0.038f, 0.018f, 10, 14);
    }

    // Sleek tapered smooth-lofted sport rear tail bodywork (gunmetal under-belly + metallic orange upper shell!)
    {
        std::vector<std::vector<Vec3>> rearBody = {
            MakeScooterRing(0.06f, 0.31f, 0.64f, 0.195f, 2.5f, 0.0f, 18),
            MakeScooterRing(0.24f, 0.37f, 0.72f, 0.228f, 2.4f, 0.0f, 18),
            MakeScooterRing(0.46f, 0.46f, 0.76f, 0.222f, 2.3f, 0.0f, 18),
            MakeScooterRing(0.68f, 0.56f, 0.78f, 0.188f, 2.2f, 0.0f, 18),
            MakeScooterRing(0.86f, 0.65f, 0.78f, 0.132f, 2.1f, 0.025f, 18),
        };
        b.AddSmoothLoft(matOrange, rearBody, true, true);
        // Sculpted lower dark-grey fairing skirt blending into rear wheel well
        std::vector<std::vector<Vec3>> under = {
            MakeScooterRing(0.08f, 0.27f, 0.46f, 0.198f, 2.8f, 0.0f, 14),
            MakeScooterRing(0.32f, 0.34f, 0.52f, 0.205f, 2.6f, 0.0f, 14),
            MakeScooterRing(0.58f, 0.44f, 0.58f, 0.175f, 2.4f, 0.0f, 14),
        };
        b.AddSmoothLoft(matGrey, under, true, true);
        // Smooth sculpted contoured stepped saddle (10-ring ergonomic loft!)
        std::vector<std::vector<Vec3>> saddle = {
            MakeScooterRing(0.04f, 0.61f, 0.70f, 0.125f, 2.2f, 0.0f, 16),
            MakeScooterRing(0.18f, 0.66f, 0.77f, 0.178f, 2.2f, 0.0f, 16),
            MakeScooterRing(0.36f, 0.69f, 0.79f, 0.188f, 2.3f, 0.0f, 16),
            MakeScooterRing(0.54f, 0.72f, 0.83f, 0.176f, 2.3f, 0.0f, 16),
            MakeScooterRing(0.72f, 0.74f, 0.83f, 0.145f, 2.2f, 0.0f, 16),
            MakeScooterRing(0.82f, 0.74f, 0.80f, 0.095f, 2.0f, 0.0f, 16),
        };
        b.AddSmoothLoft(matSeat, saddle, true, true);
    }
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderBetween(matWhite,  {s * 0.228f, 0.58f, 0.24f}, {s * 0.185f, 0.70f, 0.72f}, 0.011f, 0.008f, 6);
        b.AddCylinderBetween(matGrey,   {s * 0.168f, 0.79f, 0.58f}, {s * 0.135f, 0.82f, 0.89f}, 0.015f, 0.013f, 8);
        b.AddCylinderBetween(matChrome, {s * 0.185f, 0.37f, 0.24f}, {s * 0.270f, 0.37f, 0.26f}, 0.012f, 0.010f, 6);
    }
    b.AddCylinderBetween(matGrey, {-0.135f, 0.82f, 0.89f}, {0.135f, 0.82f, 0.89f}, 0.014f, 0.014f, 8);
    // Left CVT aluminum engine case + red rear shock + right upswept muffler + heat shield + DZ plate!
    b.AddBox(matGrey,   {-0.145f, 0.28f, 0.47f}, {0.105f, 0.14f, 0.42f});
    b.AddSphere(matBlack,{-0.175f, 0.41f, 0.52f}, 0.052f, 0.068f, 0.14f, 8, 12);
    b.AddCylinderBetween(matRedCal, {-0.135f, 0.34f, 0.60f}, {-0.115f, 0.58f, 0.48f}, 0.026f, 0.026f, 10);
    b.AddCylinderBetween(matChrome, {0.13f, 0.24f, 0.24f}, {0.185f, 0.30f, 0.46f}, 0.021f, 0.025f, 10);
    b.AddCylinderBetween(matBlack,  {0.185f,0.31f, 0.45f}, {0.212f, 0.45f, 0.85f}, 0.054f, 0.062f, 14);
    b.AddBox(matChrome,             {0.248f,0.38f, 0.65f}, {0.014f, 0.082f,0.30f}, 0, Core::DegToRad(-20.0f));
    b.AddCylinderBetween(matChrome, {0.210f,0.45f, 0.84f}, {0.218f, 0.47f, 0.89f}, 0.024f, 0.022f, 10);
    b.AddBox(matTail,   {0, 0.72f, 0.88f}, {0.19f, 0.082f, 0.036f});
    b.AddBox(matAmber,  {-0.125f, 0.71f, 0.86f}, {0.048f, 0.055f, 0.030f});
    b.AddBox(matAmber,  { 0.125f, 0.71f, 0.86f}, {0.048f, 0.055f, 0.030f});
    b.AddBox(matBlack,  {0, 0.50f, 0.87f}, {0.16f, 0.28f, 0.024f}, 0, Core::DegToRad(22.0f));
    b.AddBox(matPlateY, {0, 0.48f, 0.90f}, {0.21f, 0.15f, 0.014f}, 0, Core::DegToRad(22.0f));
    return m;
}

// ============================================================================
// 8C. VMS COXI / CUXI 115 (دراجة كوكسي — Iconic Soft-Rounded Retro-Square Algerian Scooter!)
//     Smooth pillowed-superellipse Emerald Metallic & Pearl Cream shell, stitched tan bench, 10" whitewalls!
// ============================================================================
inline SceneModel BuildMotoCoxi115()
{
    SceneModel m;
    m.name = "Moto_Coxi115";
    MeshBuilder b(m);

    const int matEmerald = m.AddMaterial({"CX_EmeraldMet",  ColorRGBA::FromSRGB8(12, 118, 86),   0.62f, 0.15f});
    const int matCream   = m.AddMaterial({"CX_PearlCream",  ColorRGBA::FromSRGB8(244, 237, 222), 0.24f, 0.18f});
    const int matTanSeat = m.AddMaterial({"CX_TanLeather",  ColorRGBA::FromSRGB8(136, 74, 34),   0.04f, 0.58f});
    const int matBlack   = m.AddMaterial({"CX_MatteBlack",  ColorRGBA::FromSRGB8(24, 26, 30),    0.08f, 0.68f});
    const int matChrome  = m.AddMaterial({"CX_MirrorChrome",ColorRGBA::FromSRGB8(232, 236, 242), 0.98f, 0.08f});
    const int matTire    = m.AddMaterial({"CX_Tire10",      ColorRGBA::FromSRGB8(19, 21, 25),    0.0f,  0.86f});
    const int matRim     = m.AddMaterial({"CX_SilverAlloy", ColorRGBA::FromSRGB8(198, 204, 212), 0.90f, 0.18f});
    const int matLED     = m.AddMaterial({"CX_RetroLamp",   ColorRGBA::FromSRGB8(255, 248, 226), 0.0f,  0.04f, {1.45f, 1.42f, 1.25f}});
    const int matAmber   = m.AddMaterial({"CX_Amber",       ColorRGBA::FromSRGB8(248, 146, 20),  0.10f, 0.16f, {0.50f, 0.24f, 0.04f}});
    const int matTail    = m.AddMaterial({"CX_RubyTail",    ColorRGBA::FromSRGB8(242, 24, 34),   0.0f,  0.06f, {1.40f, 0.10f, 0.10f}});
    const int matPlateY  = m.AddMaterial({"DZ_RearPlateYellow", ColorRGBA::FromSRGB8(244, 194, 18), 0.08f, 0.30f});

    auto buildWheel10 = [&](const Vec3& c, float outerR, float w)
    {
        const float rimR = outerR * 0.62f;
        const float minR = (outerR - rimR) * 0.56f;
        b.AddTorusX(matTire, c, outerR - minR, std::min(minR, w * 0.49f), 26, 12);
        b.AddCylinderX(matTire, c, outerR * 0.99f, w * 0.58f, 24);
        b.AddTorusX(matCream, c + Vec3{ w * 0.35f, 0, 0}, rimR * 1.12f, 0.013f, 24, 6);
        b.AddTorusX(matCream, c + Vec3{-w * 0.35f, 0, 0}, rimR * 1.12f, 0.013f, 24, 6);
        b.AddCylinderX(matRim, c, rimR * 0.92f, w * 0.56f, 22);
        b.AddCylinderX(matChrome, c, rimR * 0.22f, w * 0.92f, 14);
        for (int s = 0; s < 5; ++s)
        {
            const float a = (static_cast<float>(s) / 5.0f) * Core::kTwoPi;
            b.AddCylinderBetween(matChrome,
                c + Vec3{0, std::cos(a) * rimR * 0.20f, std::sin(a) * rimR * 0.20f},
                c + Vec3{0, std::cos(a) * rimR * 0.88f, std::sin(a) * rimR * 0.88f}, 0.014f, 0.011f, 8);
        }
    };

    buildWheel10({0, 0.212f, -0.595f}, 0.212f, 0.108f);
    buildWheel10({0, 0.212f,  0.595f}, 0.212f, 0.114f);

    for (int s = -1; s <= 1; s += 2)
        b.AddCylinderBetween(matChrome, {s * 0.080f, 0.212f, -0.595f}, {s * 0.080f, 0.80f, -0.40f}, 0.017f, 0.017f, 12);
    // Smooth retro dome curved front fender + chrome bird crest!
    AddCurvedFender(b, matEmerald, {0, 0.212f, -0.595f}, 0.232f, 0.082f, -52.0f, 44.0f, 12);
    b.AddSphere(matChrome, {0, 0.456f, -0.680f}, 0.018f, 0.016f, 0.052f, 8, 12);

    // Pillowed soft-rounded superellipse CUXI front shield (emerald metallic + pearl-cream center inlay!)
    {
        std::vector<std::vector<Vec3>> shield = {
            MakeScooterRing(-0.62f, 0.50f, 0.78f, 0.145f, 3.2f, -0.025f, 20),
            MakeScooterRing(-0.56f, 0.43f, 0.85f, 0.208f, 3.4f, -0.028f, 20),
            MakeScooterRing(-0.46f, 0.36f, 0.88f, 0.218f, 3.5f, -0.015f, 20),
            MakeScooterRing(-0.37f, 0.30f, 0.86f, 0.198f, 3.4f,  0.005f, 20),
        };
        b.AddSmoothLoft(matEmerald, shield, true, true);
        std::vector<std::vector<Vec3>> inlay = {
            MakeScooterRing(-0.635f, 0.54f, 0.76f, 0.105f, 3.2f, -0.02f, 16),
            MakeScooterRing(-0.585f, 0.48f, 0.82f, 0.142f, 3.3f, -0.02f, 16),
            MakeScooterRing(-0.535f, 0.47f, 0.82f, 0.132f, 3.3f, -0.01f, 16),
        };
        b.AddSmoothLoft(matCream, inlay, true, true);
        // Smooth rounded step-through floorboard deck
        std::vector<std::vector<Vec3>> deck = {
            MakeScooterRing(-0.39f, 0.20f, 0.30f, 0.212f, 3.8f, 0.0f, 16),
            MakeScooterRing( 0.14f, 0.20f, 0.30f, 0.218f, 3.8f, 0.0f, 16),
        };
        b.AddSmoothLoft(matEmerald, deck, true, true);
        // Classic curved Vespa/Cuxi wide pillowed rear body shell!
        std::vector<std::vector<Vec3>> rear = {
            MakeScooterRing(0.08f, 0.30f, 0.64f, 0.205f, 3.2f, 0.0f, 20),
            MakeScooterRing(0.24f, 0.34f, 0.68f, 0.236f, 3.2f, 0.0f, 20),
            MakeScooterRing(0.46f, 0.37f, 0.69f, 0.238f, 3.2f, 0.0f, 20),
            MakeScooterRing(0.64f, 0.42f, 0.68f, 0.205f, 3.0f, 0.015f, 20),
            MakeScooterRing(0.75f, 0.49f, 0.66f, 0.148f, 2.8f, 0.030f, 20),
        };
        b.AddSmoothLoft(matEmerald, rear, true, true);
        // Plush pillowed stitched tan leather bench seat (seamless rounded top!)
        std::vector<std::vector<Vec3>> bench = {
            MakeScooterRing(0.10f, 0.65f, 0.74f, 0.145f, 2.5f, 0.0f, 18),
            MakeScooterRing(0.22f, 0.67f, 0.78f, 0.188f, 2.8f, 0.0f, 18),
            MakeScooterRing(0.52f, 0.68f, 0.79f, 0.192f, 2.8f, 0.0f, 18),
            MakeScooterRing(0.68f, 0.67f, 0.77f, 0.158f, 2.5f, 0.0f, 18),
            MakeScooterRing(0.74f, 0.66f, 0.73f, 0.105f, 2.2f, 0.0f, 18),
        };
        b.AddSmoothLoft(matTanSeat, bench, true, true);
    }
    b.AddBox(matBlack, {0, 0.304f, -0.12f}, {0.36f, 0.016f, 0.44f});
    // Iconic rounded-square chrome headlamp bezel + side cream racing ovals & chrome trim strips!
    b.AddSphere(matChrome, {0, 0.68f, -0.635f}, 0.095f, 0.072f, 0.038f, 12, 18);
    b.AddSphere(matLED,    {0, 0.68f, -0.660f}, 0.076f, 0.056f, 0.018f, 12, 18);
    b.AddBox(matChrome,    {0, 0.55f, -0.642f}, {0.115f, 0.022f, 0.018f});
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddSphere(matChrome, {s * 0.158f, 0.68f, -0.605f}, 0.032f, 0.034f, 0.024f, 8, 12);
        b.AddSphere(matAmber,  {s * 0.158f, 0.68f, -0.622f}, 0.024f, 0.026f, 0.014f, 8, 12);
        b.AddSphere(matCream,  {s * 0.232f, 0.52f,  0.40f},  0.016f, 0.095f, 0.225f, 10, 16);
        b.AddCylinderBetween(matChrome, {s * 0.244f, 0.52f, 0.22f}, {s * 0.244f, 0.52f, 0.58f}, 0.008f, 0.008f, 8);
    }

    // Exposed chrome handlebar risers + oval retro chrome speedo + iconic round chrome mirrors!
    b.AddCylinderBetween(matChrome, {0, 0.85f, -0.43f}, {0, 0.97f, -0.39f}, 0.022f, 0.020f, 14);
    b.AddCylinderBetween(matChrome, {-0.26f, 0.97f, -0.35f}, {0.26f, 0.97f, -0.35f}, 0.015f, 0.015f, 12);
    b.AddSphere(matChrome, {0, 1.00f, -0.42f}, 0.075f, 0.048f, 0.042f, 10, 16);
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderBetween(matTanSeat,{s * 0.21f, 0.97f, -0.35f}, {s * 0.33f, 0.96f, -0.31f}, 0.020f, 0.020f, 12);
        b.AddCylinderBetween(matChrome, {s * 0.17f, 0.98f, -0.36f}, {s * 0.26f, 1.14f, -0.36f}, 0.007f, 0.007f, 8);
        b.AddSphere(matChrome,          {s * 0.28f, 1.17f, -0.36f}, 0.056f, 0.056f, 0.016f, 12, 18);
    }
    b.AddCylinderBetween(matChrome, {-0.16f, 0.72f, 0.60f}, {-0.15f, 0.76f, 0.82f}, 0.013f, 0.013f, 8);
    b.AddCylinderBetween(matChrome, { 0.16f, 0.72f, 0.60f}, { 0.15f, 0.76f, 0.82f}, 0.013f, 0.013f, 8);
    b.AddCylinderBetween(matChrome, {-0.15f, 0.76f, 0.82f}, { 0.15f, 0.76f, 0.82f}, 0.013f, 0.013f, 8);
    b.AddCylinderBetween(matBlack,  {0.16f, 0.24f, 0.36f}, {0.19f, 0.30f, 0.74f}, 0.048f, 0.052f, 14);
    b.AddBox(matChrome,             {0.228f,0.28f, 0.55f}, {0.014f,0.076f,0.28f}, 0, Core::DegToRad(-10.0f));
    b.AddBox(matRim,                {-0.14f,0.24f, 0.42f}, {0.095f,0.13f, 0.38f});
    b.AddSphere(matChrome,          {0, 0.58f, 0.765f}, 0.086f, 0.052f, 0.026f, 10, 14);
    b.AddSphere(matTail,            {0, 0.58f, 0.784f}, 0.068f, 0.040f, 0.014f, 10, 14);
    b.AddBox(matBlack,              {0, 0.40f, 0.76f}, {0.15f, 0.22f, 0.022f}, 0, Core::DegToRad(16.0f));
    b.AddBox(matPlateY,             {0, 0.39f, 0.78f}, {0.20f, 0.14f, 0.014f}, 0, Core::DegToRad(16.0f));
    return m;
}

// ============================================================================
// 8D. VMS JOCKEY / JOC-i 125 (دراجة جوكي — Legendary Agile Algerian Youth Scooter!)
//     Smooth-lofted sharp V-beak Cobalt Blue & Gloss Black aero fairing, crystal bar lamp & spoiler!
// ============================================================================
inline SceneModel BuildMotoJockey125()
{
    SceneModel m;
    m.name = "Moto_Jockey125";
    MeshBuilder b(m);

    const int matCobalt  = m.AddMaterial({"JCK_CobaltBlue", ColorRGBA::FromSRGB8(16, 86, 208),   0.66f, 0.15f});
    const int matBlack   = m.AddMaterial({"JCK_GlossBlack", ColorRGBA::FromSRGB8(18, 20, 25),    0.36f, 0.18f});
    const int matMatteBk = m.AddMaterial({"JCK_MatteTrim",  ColorRGBA::FromSRGB8(26, 28, 34),    0.08f, 0.68f});
    const int matSilver  = m.AddMaterial({"JCK_SilverTrim", ColorRGBA::FromSRGB8(208, 214, 222), 0.90f, 0.18f});
    const int matChrome  = m.AddMaterial({"JCK_Chrome",     ColorRGBA::FromSRGB8(228, 234, 240), 0.96f, 0.10f});
    const int matRedShk  = m.AddMaterial({"JCK_RedShock",   ColorRGBA::FromSRGB8(226, 28, 34),   0.50f, 0.22f});
    const int matSeat    = m.AddMaterial({"JCK_SportSeat",  ColorRGBA::FromSRGB8(24, 26, 30),    0.04f, 0.64f});
    const int matTire    = m.AddMaterial({"JCK_Tire10",     ColorRGBA::FromSRGB8(18, 20, 24),    0.0f,  0.86f});
    const int matLED     = m.AddMaterial({"JCK_CrystalLED", ColorRGBA::FromSRGB8(240, 248, 255), 0.0f,  0.04f, {1.50f, 1.62f, 1.85f}});
    const int matAmber   = m.AddMaterial({"JCK_Amber",      ColorRGBA::FromSRGB8(248, 134, 18),  0.10f, 0.16f, {0.55f, 0.24f, 0.02f}});
    const int matTail    = m.AddMaterial({"JCK_TailRed",    ColorRGBA::FromSRGB8(248, 22, 28),   0.0f,  0.06f, {1.45f, 0.10f, 0.08f}});
    const int matPlateY  = m.AddMaterial({"DZ_RearPlateYellow", ColorRGBA::FromSRGB8(244, 194, 18), 0.08f, 0.30f});

    auto buildJckWheel = [&](const Vec3& c, float outerR, float w, bool hasDisc)
    {
        const float rimR = outerR * 0.64f;
        const float minR = (outerR - rimR) * 0.56f;
        b.AddTorusX(matTire, c, outerR - minR, std::min(minR, w * 0.49f), 26, 12);
        b.AddCylinderX(matTire, c, outerR * 0.99f, w * 0.60f, 24);
        b.AddTorusX(matCobalt, c + Vec3{ w * 0.32f, 0, 0}, rimR * 0.97f, 0.010f, 22, 6);
        b.AddTorusX(matCobalt, c + Vec3{-w * 0.32f, 0, 0}, rimR * 0.97f, 0.010f, 22, 6);
        b.AddCylinderX(matBlack, c, rimR * 0.90f, w * 0.56f, 22);
        b.AddCylinderX(matSilver, c, rimR * 0.24f, w * 0.88f, 14);
        for (int s = 0; s < 6; ++s)
        {
            const float a = (static_cast<float>(s) / 6.0f) * Core::kTwoPi;
            b.AddCylinderBetween(matSilver,
                c + Vec3{0, std::cos(a) * rimR * 0.22f, std::sin(a) * rimR * 0.22f},
                c + Vec3{0, std::cos(a) * rimR * 0.88f, std::sin(a) * rimR * 0.88f}, 0.012f, 0.009f, 6);
        }
        if (hasDisc)
        {
            b.AddCylinderX(matSilver, c + Vec3{-w * 0.48f, 0, 0}, rimR * 0.80f, 0.008f, 22);
            b.AddBox(matRedShk,       c + Vec3{-w * 0.52f, 0.02f, rimR * 0.55f}, {0.036f, 0.068f, 0.048f});
        }
    };

    buildJckWheel({0, 0.226f, -0.665f}, 0.226f, 0.116f, true);
    buildJckWheel({0, 0.226f,  0.665f}, 0.226f, 0.118f, false);

    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderBetween(matBlack,  {s * 0.086f, 0.226f, -0.665f}, {s * 0.086f, 0.46f, -0.57f}, 0.020f, 0.020f, 12);
        b.AddCylinderBetween(matChrome, {s * 0.086f, 0.44f,  -0.58f},  {s * 0.086f, 0.84f, -0.42f}, 0.015f, 0.015f, 12);
    }
    AddCurvedFender(b, matCobalt, {0, 0.226f, -0.665f}, 0.246f, 0.080f, -46.0f, 38.0f, 12);

    // Smooth-lofted sharp aerodynamic JOC-i triangular V-beak apron + sleek tail + handlebar diamond pod!
    {
        std::vector<std::vector<Vec3>> beak = {
            MakeScooterRing(-0.79f, 0.56f, 0.64f, 0.055f, 1.9f, -0.050f, 18),
            MakeScooterRing(-0.71f, 0.50f, 0.77f, 0.145f, 2.0f, -0.058f, 18),
            MakeScooterRing(-0.61f, 0.43f, 0.85f, 0.205f, 2.2f, -0.046f, 18),
            MakeScooterRing(-0.50f, 0.36f, 0.89f, 0.212f, 2.4f, -0.022f, 18),
            MakeScooterRing(-0.39f, 0.30f, 0.86f, 0.185f, 2.5f,  0.005f, 18),
        };
        b.AddSmoothLoft(matCobalt, beak, true, true);
        // Gloss-black central sporty V-tie nose shield
        std::vector<std::vector<Vec3>> tie = {
            MakeScooterRing(-0.80f, 0.58f, 0.63f, 0.040f, 1.9f, -0.04f, 12),
            MakeScooterRing(-0.70f, 0.62f, 0.79f, 0.082f, 2.0f, -0.04f, 12),
            MakeScooterRing(-0.58f, 0.72f, 0.88f, 0.092f, 2.1f, -0.02f, 12),
        };
        b.AddSmoothLoft(matBlack, tie, true, true);
        // Sculpted flat sport floorboard deck with cobalt aero skirts
        std::vector<std::vector<Vec3>> deck = {
            MakeScooterRing(-0.42f, 0.20f, 0.29f, 0.202f, 3.2f, 0.0f, 16),
            MakeScooterRing( 0.16f, 0.20f, 0.29f, 0.206f, 3.2f, 0.0f, 16),
        };
        b.AddSmoothLoft(matCobalt, deck, true, true);
        // Smooth handlebar diamond headlamp cowl!
        std::vector<std::vector<Vec3>> hc = {
            MakeScooterRing(-0.56f, 0.90f, 0.99f, 0.125f, 2.1f, -0.030f, 16),
            MakeScooterRing(-0.45f, 0.88f, 1.03f, 0.188f, 2.2f, -0.015f, 16),
            MakeScooterRing(-0.35f, 0.90f, 1.00f, 0.152f, 2.3f,  0.005f, 16),
        };
        b.AddSmoothLoft(matCobalt, hc, true, true);
        // Swept angular-smooth rear tail body!
        std::vector<std::vector<Vec3>> tail = {
            MakeScooterRing(0.08f, 0.29f, 0.62f, 0.186f, 2.4f, 0.0f, 18),
            MakeScooterRing(0.28f, 0.36f, 0.69f, 0.214f, 2.3f, 0.0f, 18),
            MakeScooterRing(0.50f, 0.45f, 0.73f, 0.204f, 2.2f, 0.0f, 18),
            MakeScooterRing(0.70f, 0.56f, 0.74f, 0.165f, 2.1f, 0.015f, 18),
            MakeScooterRing(0.84f, 0.63f, 0.74f, 0.112f, 2.0f, 0.025f, 18),
        };
        b.AddSmoothLoft(matCobalt, tail, true, true);
        // Sculpted slim ergonomic sport seat
        std::vector<std::vector<Vec3>> seat = {
            MakeScooterRing(0.08f, 0.60f, 0.69f, 0.118f, 2.2f, 0.0f, 16),
            MakeScooterRing(0.26f, 0.65f, 0.75f, 0.172f, 2.2f, 0.0f, 16),
            MakeScooterRing(0.54f, 0.68f, 0.78f, 0.168f, 2.2f, 0.0f, 16),
            MakeScooterRing(0.74f, 0.70f, 0.78f, 0.132f, 2.1f, 0.0f, 16),
            MakeScooterRing(0.82f, 0.70f, 0.75f, 0.082f, 2.0f, 0.0f, 16),
        };
        b.AddSmoothLoft(matSeat, seat, true, true);
    }
    b.AddBox(matMatteBk, {0, 0.294f, -0.13f}, {0.35f, 0.018f, 0.50f});
    // Signature JOCKEY crystal diamond headlamp + vertical boomerang side blinkers + silver accents!
    b.AddSphere(matLED, {0, 0.945f, -0.578f}, 0.092f, 0.044f, 0.024f, 10, 16);
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddSphere(matAmber, {s * 0.142f, 0.635f, -0.718f}, 0.028f, 0.058f, 0.022f, 8, 12);
        b.AddCylinderBetween(matSilver, {s * 0.214f, 0.55f, 0.26f}, {s * 0.165f, 0.67f, 0.72f}, 0.010f, 0.008f, 6);
        b.AddCylinderBetween(matMatteBk,{s * 0.17f, 0.95f, -0.42f}, {s * 0.36f, 0.94f, -0.34f}, 0.018f, 0.020f, 10);
        b.AddCylinderBetween(matChrome, {s * 0.19f, 0.94f, -0.45f}, {s * 0.33f, 0.93f, -0.39f}, 0.006f, 0.005f, 6);
        b.AddCylinderBetween(matBlack,  {s * 0.16f, 1.02f, -0.43f}, {s * 0.28f, 1.14f, -0.41f}, 0.007f, 0.006f, 6);
        b.AddSphere(matBlack,           {s * 0.31f, 1.16f, -0.41f}, 0.064f, 0.036f, 0.016f, 10, 14);
    }
    // Signature JOCKEY swept silver rear sport spoiler wing + red coil shock + exhaust + DZ plate!
    b.AddSphere(matSilver, {0, 0.805f, 0.83f}, 0.155f, 0.018f, 0.088f, 8, 16);
    b.AddCylinderBetween(matSilver, {-0.12f, 0.72f, 0.72f}, {-0.12f, 0.80f, 0.82f}, 0.016f, 0.014f, 8);
    b.AddCylinderBetween(matSilver, { 0.12f, 0.72f, 0.72f}, { 0.12f, 0.80f, 0.82f}, 0.016f, 0.014f, 8);
    b.AddBox(matSilver,  {-0.14f, 0.26f, 0.46f}, {0.095f, 0.13f, 0.42f});
    b.AddCylinderBetween(matRedShk, {-0.13f, 0.30f, 0.62f}, {-0.11f, 0.56f, 0.50f}, 0.026f, 0.026f, 10);
    b.AddCylinderBetween(matChrome, {0.12f, 0.22f, 0.26f}, {0.175f, 0.29f, 0.48f}, 0.020f, 0.024f, 10);
    b.AddCylinderBetween(matBlack,  {0.175f,0.30f, 0.46f}, {0.205f, 0.46f, 0.84f}, 0.052f, 0.058f, 14);
    b.AddBox(matSilver,             {0.238f,0.38f, 0.65f}, {0.014f, 0.078f,0.28f}, 0, Core::DegToRad(-24.0f));
    b.AddSphere(matTail,            {0, 0.68f, 0.848f}, 0.092f, 0.042f, 0.022f, 8, 14);
    b.AddBox(matMatteBk,            {0, 0.45f, 0.83f}, {0.15f, 0.26f, 0.022f}, 0, Core::DegToRad(24.0f));
    b.AddBox(matPlateY,             {0, 0.43f, 0.86f}, {0.20f, 0.14f, 0.014f}, 0, Core::DegToRad(24.0f));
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

    // ==========================================================================
    // v21.0.0 FORZA-GRADE DETAIL LAYER — the fine factory-line furniture:
    // DRL blades, grille slats, fog bezels, splitter, shut lines, chrome window
    // surround, B-pillar blackout, shark-fin antenna, high-mount stop lamp,
    // wiper blades, exhaust bore, bumper corner indicators, GTI/Stepway aerokit.
    // (All real geometry, zero decals — reads cleanly at 4x MSAA full native res.)
    // ==========================================================================
    const int matAmber = m.AddMaterial({spec.id + "_Indicator", ColorRGBA::FromSRGB8(255, 168, 24), 0.15f, 0.30f, {0.85f, 0.45f, 0.04f}});
    const int matFogBz = m.AddMaterial({spec.id + "_FogBezel",  ColorRGBA::FromSRGB8(148, 156, 164), 0.85f, 0.26f});

    // Headlight inner DRL blade + LED brow (vivid at dusk, invisible emissive by day)
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matHead, {s * W * 0.34f, beltY - 0.115f, -L * 0.533f}, {0.30f, 0.032f, 0.012f});
        b.AddBox(matAmber, {s * W * 0.415f, beltY - 0.27f, -L * 0.496f}, {0.055f, 0.055f, 0.030f}); // bumper-corner indicator
        // Fog lamp bezel + inner lamp body (low bumper corners)
        b.AddBox(matFogBz, {s * W * 0.30f, groundCl + 0.155f, -L * 0.491f}, {0.155f, 0.085f, 0.045f});
        b.AddBox(matHead,  {s * W * 0.30f, groundCl + 0.155f, -L * 0.516f}, {0.105f, 0.052f, 0.012f});
    }

    // Front splitter lip (Stepway/GTI get a gloss-black blade; sedans a subtle chin)
    b.AddBox(matTrim, {0, groundCl + 0.015f, -L * 0.476f}, {W * (isStepway || isGTI ? 1.03f : 0.99f), 0.055f, 0.105f});
    // Grille slats (bright brightwork on sedans, piano-black honeycomb on GTI)
    for (int gi = 0; gi < 3; ++gi)
    {
        b.AddBox(isGTI ? matTrim : matChrome, {0, beltY - 0.315f + gi * 0.062f, -L * 0.531f}, {W * 0.50f, 0.016f, 0.012f});
    }
    if (isGTI)
    {
        // GTI honeycomb mesh hint: 5 vertical divider teeth across the grille
        for (int ti = -2; ti <= 2; ++ti)
        {
            b.AddBox(matTrim, {static_cast<float>(ti) * W * 0.098f, beltY - 0.24f, -L * 0.530f}, {0.030f, 0.175f, 0.014f});
        }
        // GTI hood power bulge + rear roof spoiler already exists; add rear diffuser + fins
        b.AddFrustumBox(matTrim, {0, groundCl - 0.01f, L * 0.475f}, W * 0.64f, 0.10f, {0, groundCl + 0.15f, L * 0.442f}, W * 0.57f, 0.06f);
        for (int fi = -2; fi <= 2; ++fi)
        {
            b.AddBox(matTrim, {static_cast<float>(fi) * W * 0.115f, groundCl + 0.035f, L * 0.470f}, {0.022f, 0.075f, 0.065f});
        }
    }

    // Door shut lines — recessed vertical gaps (front door trailing edge + rear door trailing edge, both sides)
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matTrim, {s * W * 0.486f, (archTopY + beltY) * 0.5f + 0.02f, -0.46f}, {0.014f, beltY - archTopY + 0.06f, 0.022f});
        b.AddBox(matTrim, {s * W * 0.486f, (archTopY + beltY) * 0.5f + 0.02f,  0.74f}, {0.014f, beltY - archTopY + 0.06f, 0.022f});
    }

    // Chrome window surround (sedans) / black surround (hatch) along the glasshouse base
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(isSedan ? matChrome : matTrim, {s * W * 0.425f, beltY + 0.004f, cabBotZ}, {0.022f, 0.028f, cabBotL * 0.90f});
        // B-pillar gloss blackout
        b.AddBox(matTrim, {s * W * 0.360f, (beltY + H) * 0.5f - 0.02f, cabTopZ + cabTopL * 0.06f}, {0.042f, H - beltY - 0.10f, 0.055f});
        // Side turn repeater on the front fender (amber LED)
        b.AddBox(matAmber, {s * W * 0.4875f, beltY - 0.045f, -L * 0.265f}, {0.012f, 0.028f, 0.085f});
        // Door handles — knurled signature caps
        b.AddBox(matChrome, {s * W * 0.488f, beltY - 0.075f, -0.045f}, {0.018f, 0.042f, 0.145f});
        b.AddBox(matChrome, {s * W * 0.488f, beltY - 0.075f,  0.765f}, {0.018f, 0.042f, 0.145f});
    }

    // Shark-fin roof antenna (GPS/GSM housing) at the rear third of the roof
    b.AddFrustumBox(spec.isTaxi ? matTaxi : matPaint, {0, H - 0.028f, cabTopZ + cabTopL * 0.26f},
                                                    0.060f, 0.150f,
                                                    {0, H + 0.068f, cabTopZ + cabTopL * 0.30f},
                                                    0.034f, 0.095f);

    // High-mount LED stop lamp strip (under the roof edge / GTI spoiler base)
    b.AddBox(matTail, {0, H - 0.045f, cabTopZ + cabTopL * 0.505f}, {W * 0.32f, 0.026f, 0.018f});

    // Wiper blades parked at the windshield base (both sides, slight sweep angle)
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matTrim, {s * W * 0.175f, beltY + 0.075f, cabBotZ - cabBotL * 0.5f + 0.035f},
                          {0.30f, 0.012f, 0.028f}, Core::DegToRad(s * 16.0f), Core::DegToRad(-54.0f), 0.0f);
    }

    // Exhaust bore: dark inner + bright outer lip (right side on sedans & Stepway, dual on GTI)
    {
        const float tipY = groundCl + 0.075f;
        const auto emitTip = [&](float x)
        {
            b.AddCylinderBetween(matTrim,   {x, tipY, L * 0.470f}, {x, tipY, L * 0.512f}, 0.034f, 0.037f, 12);
            b.AddCylinderBetween(matChrome, {x, tipY, L * 0.470f}, {x, tipY, L * 0.508f}, 0.048f, 0.052f, 12);
        };
        if (isGTI) { emitTip(-0.52f); emitTip(0.52f); }
        else       { emitTip(0.52f); }
    }

    // Stepway: black rear roof spoiler lip + matte black mirror caps (rally homage)
    if (isStepway)
    {
        b.AddBox(matTrim, {0, H - 0.030f, cabTopZ + cabTopL * 0.55f}, {W * 0.70f, 0.040f, 0.17f}, 0.0f, Core::DegToRad(-11.0f));
    }

    // Taxi: black-and-yellow checker waist band (Algiers Symbol Taxi livery, original geometry stripes)
    if (spec.isTaxi)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            for (int ti = 0; ti < 6; ++ti)
            {
                b.AddBox((ti % 2 == 0) ? matTrim : matTaxi,
                         {s * W * 0.50f + s * 0.004f, beltY - 0.135f, -1.15f + static_cast<float>(ti) * 0.46f},
                         {0.012f, 0.045f, 0.42f});
            }
        }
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
    const int matTrunk = m.AddMaterial({"Palm_Bark",      ColorRGBA::FromSRGB8(116, 86, 58),  0.0f, 0.90f});
    const int matRing  = m.AddMaterial({"Palm_BarkRing",  ColorRGBA::FromSRGB8(84,  62, 42),  0.0f, 0.94f});
    const int matLeaf1 = m.AddMaterial({"Palm_Frond",     ColorRGBA::FromSRGB8(56, 108, 48),  0.0f, 0.72f, {0,0,0}, true});
    const int matLeaf2 = m.AddMaterial({"Palm_FrondSun",  ColorRGBA::FromSRGB8(84, 132, 60),  0.0f, 0.68f, {0,0,0}, true});

    constexpr int segs = 12;
    Vec3 prev{0, 0, 0};
    for (int i = 1; i <= segs; ++i)
    {
        const float u0 = static_cast<float>(i - 1) / segs;
        const float u  = static_cast<float>(i) / segs;
        Vec3 cur{std::sin(u * 1.45f) * 0.42f, u * 9.8f, std::cos(u * 1.15f) * 0.24f - 0.24f};
        const float r0 = Core::Lerp(0.52f, 0.24f, u0) * (i == 1 ? 1.18f : 1.0f);
        const float r1 = Core::Lerp(0.52f, 0.24f, u);
        b.AddCylinderBetween((i % 2 == 0) ? matTrunk : matRing, prev, cur, r0, r1, 10);
        prev = cur;
    }
    // Dried palm leaf-base crown collar ("stipe head")
    b.AddSphere(matRing, prev + Vec3{0.0f, -0.18f, 0.0f}, 0.56f, 0.52f, 0.56f, 6, 10);
    // 20 natural layered Phoenix/Washingtonia arched palm fronds (lower drooping + upper sunlit crown!)
    for (int f = 0; f < 20; ++f)
    {
        const bool upper = (f >= 10);
        const float a = (static_cast<float>(f % 10) / 10.0f) * Core::kTwoPi + (upper ? 0.314f : 0.0f);
        const float lenScale = upper ? 0.86f : 1.08f;
        const float lift = upper ? 1.35f : 0.25f;
        const float drop = upper ? -0.42f : -1.55f;
        const Vec3 dir{std::cos(a), 0.0f, std::sin(a)};
        const Vec3 tan{-std::sin(a), 0.0f, std::cos(a)};
        const int lm = upper ? matLeaf2 : matLeaf1;
        const Vec3 p0 = prev + Vec3{0.0f, upper ? 0.16f : -0.08f, 0.0f};
        const Vec3 p1 = p0 + dir * (1.45f * lenScale) + Vec3{0.0f, lift + 0.55f, 0.0f};
        const Vec3 p2 = p0 + dir * (2.95f * lenScale) + Vec3{0.0f, lift * 0.45f, 0.0f};
        const Vec3 p3 = p0 + dir * (4.15f * lenScale) + Vec3{0.0f, drop * 0.55f, 0.0f};
        const Vec3 p4 = p0 + dir * (4.85f * lenScale) + Vec3{0.0f, drop, 0.0f};
        // V-folded pinnate leaflet blades (realistic 3D volume from every camera angle!)
        const Vec3 droopV{0.0f, -0.22f, 0.0f};
        for (int side = -1; side <= 1; side += 2)
        {
            const Vec3 sT = tan * static_cast<float>(side);
            b.AddQuad(lm, p0, p0 + sT * 0.14f, p1 + sT * 0.56f + droopV, p1);
            b.AddQuad(lm, p1, p1 + sT * 0.56f + droopV, p2 + sT * 0.62f + droopV, p2);
            b.AddQuad(lm, p2, p2 + sT * 0.62f + droopV, p3 + sT * 0.36f + droopV * 0.7f, p3);
            b.AddTri (lm, p3, p3 + sT * 0.36f + droopV * 0.7f, p4);
        }
        // Central woody frond spine rib
        b.AddCylinderBetween(matTrunk, p0, p2, 0.036f, 0.016f, 4);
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

// ============================================================================
// 28. OFFICIAL DGSN 1548 ALGERIAN POLICE STATION (مفوضية الشرطة البلدية · الجزائر 16)
// ============================================================================
inline SceneModel BuildDgsnPoliceStation()
{
    SceneModel m;
    m.name = "DgsnPoliceStation";
    MeshBuilder b(m);

    const int matYajour = m.AddMaterial({"Algiers_BrickYajour",   ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.84f});
    const int matStone  = m.AddMaterial({"Algiers_FacadeRich",    ColorRGBA::FromSRGB8(226, 218, 204), 0.0f, 0.66f});
    const int matNavy   = m.AddMaterial({"DGSN_NavySteel",        ColorRGBA::FromSRGB8(14, 46, 98),    0.35f, 0.36f});
    const int matGlass  = m.AddMaterial({"DGSN_DarkGlass",        ColorRGBA::FromSRGB8(18, 36, 56),    0.20f, 0.12f, {0.06f, 0.12f, 0.18f}});
    const int matSign   = m.AddMaterial({"DGSN_PlaqueSign",       ColorRGBA::FromSRGB8(255, 255, 255), 0.08f, 0.24f, {0.26f, 0.30f, 0.38f}});
    const int matRoof   = m.AddMaterial({"Algiers_RoofQarmoud",   ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.78f});
    const int matBlueLED= m.AddMaterial({"DGSN_StrobeBlue",       ColorRGBA::FromSRGB8(40, 140, 255),  0.0f, 0.10f, {1.8f, 2.8f, 5.2f}});
    const int matRedLED = m.AddMaterial({"DGSN_StrobeRed",        ColorRGBA::FromSRGB8(255, 45, 55),   0.0f, 0.10f, {4.5f, 0.6f, 0.5f}});
    const int matGran   = m.AddMaterial({"Plaza_SlateGranite",    ColorRGBA::FromSRGB8(122, 124, 128), 0.04f, 0.72f});
    const int matChrome = m.AddMaterial({"Steel_Mast",            ColorRGBA::FromSRGB8(196, 202, 210), 0.88f, 0.22f});
    const int matGreen  = m.AddMaterial({"DZ_FlagGreen",          ColorRGBA::FromSRGB8(0, 118, 58),    0.0f, 0.72f, {0,0,0}, true});
    const int matWhite  = m.AddMaterial({"DZ_FlagWhite",          ColorRGBA::FromSRGB8(230, 230, 224), 0.0f, 0.72f, {0,0,0}, true});
    const int matRed    = m.AddMaterial({"DZ_FlagRed",            ColorRGBA::FromSRGB8(204, 18, 36),   0.0f, 0.65f, {0,0,0}, true});

    // Raised granite podium & 3 wide entrance steps
    b.AddBox(matGran, {0, 0.28f, 0.0f}, {20.4f, 0.56f, 13.6f});
    for (int s = 0; s < 3; ++s)
    {
        b.AddBox(matGran, {0, 0.09f + s * 0.18f, 7.25f - s * 0.38f}, {6.6f, 0.18f, 0.44f});
    }
    // Lower red clay brick (ياجور) security dado + two upper dressed sandstone floors
    b.AddBox(matYajour, {0, 1.95f, 0.0f}, {19.2f, 2.80f, 12.2f});
    b.AddBox(matStone,  {0, 6.20f, 0.0f}, {19.0f, 5.75f, 12.0f});
    // Horizontal official Algerian flag tricolor + DGSN navy cornice fascia
    b.AddBox(matNavy,   {0, 9.25f, 0.0f}, {19.8f, 0.86f, 12.8f});
    b.AddBox(matGreen,  {0, 9.78f, 6.42f},{19.8f, 0.18f, 0.12f});
    b.AddBox(matWhite,  {0, 9.96f, 6.42f},{19.8f, 0.18f, 0.12f});
    b.AddBox(matRed,    {0, 10.14f,6.42f},{19.8f, 0.18f, 0.12f});
    // Pitched qarmoud perimeter roof crown & central radio comms tower
    b.AddBox(matRoof,   {0, 10.55f,  3.2f}, {19.8f, 0.26f, 6.8f}, 0.0f,  Core::DegToRad(14.0f));
    b.AddBox(matRoof,   {0, 10.55f, -3.2f}, {19.8f, 0.26f, 6.8f}, 0.0f, -Core::DegToRad(14.0f));
    b.AddCylinderY(matChrome, {6.4f, 10.4f, -2.0f}, 0.12f, 0.05f, 6.8f, 8);
    b.AddSphere(matRedLED,    {6.4f, 17.3f, -2.0f}, 0.18f, 0.18f, 0.18f, 6, 8);
    // Columned entrance portico + HUGE razor-sharp glowing DGSN 1548 facade sign!
    b.AddBox(matNavy, {0, 4.35f, 7.15f}, {7.8f, 1.85f, 2.55f});
    for (int cx = -1; cx <= 1; cx += 2)
    {
        b.AddBox(matStone, {cx * 3.35f, 2.05f, 8.05f}, {0.74f, 3.05f, 0.74f});
        b.AddBox(matNavy,  {cx * 3.35f, 0.72f, 8.05f}, {0.92f, 0.42f, 0.92f});
    }
    b.AddQuad(matSign, {-3.55f, 3.55f, 8.46f}, {3.55f, 3.55f, 8.46f}, {3.55f, 5.18f, 8.46f}, {-3.55f, 5.18f, 8.46f},
              {0,1},{1,1},{1,0},{0,0});
    // Dual rooftop flashing LED police light beacons on portico + dark recessed glass entrance doors
    b.AddBox(matBlueLED, {-2.2f, 5.42f, 8.15f}, {1.65f, 0.26f, 0.36f});
    b.AddBox(matRedLED,  { 2.2f, 5.42f, 8.15f}, {1.65f, 0.26f, 0.36f});
    b.AddBox(matGlass,   { 0.0f, 2.05f, 6.14f}, {3.4f, 2.85f, 0.18f});
    b.AddBox(matNavy,    { 0.0f, 2.05f, 6.24f}, {0.14f, 2.85f, 0.12f});
    // Crisp recessed blue-framed architectural windows across front, back & sides (2 floors)
    for (int col = -3; col <= 3; ++col)
    {
        if (col == 0) continue;
        const float wx = col * 2.55f;
        for (int fl = 0; fl < 2; ++fl)
        {
            const float wy = (fl == 0) ? 2.15f : 6.75f;
            if (fl == 0 && std::abs(col) <= 1) continue;
            b.AddBox(matNavy,  {wx, wy,  6.08f}, {1.62f, 1.92f, 0.22f});
            b.AddBox(matGlass, {wx, wy,  6.17f}, {1.38f, 1.66f, 0.08f});
            b.AddBox(matNavy,  {wx, wy, -6.08f}, {1.62f, 1.92f, 0.22f});
            b.AddBox(matGlass, {wx, wy, -6.17f}, {1.38f, 1.66f, 0.08f});
        }
    }
    // v13.0.0: Authentic Algerian DGSN 1548 guard sentry box + clean steel flag mast (ZERO red-dot sphere flag!
    //   Real GPU-waving embroidered T_Algeria_Flag_Cloth_D.jpg flag flies from this mast in NativeEngine!)
    b.AddBox(matNavy,   {-8.2f, 1.45f, 7.65f}, {1.95f, 2.65f, 1.95f});
    b.AddBox(matWhite,  {-8.2f, 2.86f, 7.65f}, {2.22f, 0.24f, 2.22f});
    b.AddBox(matGlass,  {-8.2f, 1.95f, 7.65f}, {2.02f, 1.12f, 1.48f});
    b.AddBox(matBlueLED,{-8.2f, 3.06f, 7.65f}, {0.52f, 0.16f, 0.52f});
    // Raised open entrance security boom arm on sentry post (keeps plaza walking 100% open!)
    b.AddCylinderY(matNavy, {-6.9f, 0.56f, 7.8f}, 0.14f, 0.14f, 1.15f, 8);
    b.AddBox(matRed,   {-6.9f, 2.55f, 7.8f}, {0.10f, 2.20f, 0.10f}, 0.0f, 0.0f);
    b.AddBox(matWhite, {-6.9f, 2.05f, 7.8f}, {0.11f, 0.45f, 0.11f}, 0.0f, 0.0f);
    b.AddBox(matWhite, {-6.9f, 3.05f, 7.8f}, {0.11f, 0.45f, 0.11f}, 0.0f, 0.0f);
    // Clean secondary roof radio comms mast
    b.AddCylinderY(matChrome, {-6.4f, 10.4f, -2.0f}, 0.10f, 0.04f, 5.2f, 8);
    b.AddSphere(matBlueLED,   {-6.4f, 15.7f, -2.0f}, 0.16f, 0.16f, 0.16f, 6, 8);
    // Clean ceremonial DGSN front plaza flag mast (no red dot!)
    b.AddCylinderY(matGran,   {8.4f, 0.56f, 7.8f}, 0.36f, 0.28f, 0.48f, 8);
    b.AddCylinderY(matChrome, {8.4f, 1.04f, 7.8f}, 0.09f, 0.05f, 8.9f,  8);
    b.AddSphere(matChrome,    {8.4f, 10.02f,7.8f}, 0.16f, 0.16f, 0.16f, 6, 8);
    // Steel security bollards across entrance front
    for (int bp = -4; bp <= 4; ++bp)
    {
        if (std::abs(bp) <= 1) continue;
        b.AddCylinderY(matNavy, {bp * 2.1f, 0.0f, 9.25f}, 0.14f, 0.14f, 0.92f, 8);
        b.AddCylinderY(matChrome, {bp * 2.1f, 0.78f, 9.25f}, 0.145f, 0.145f, 0.10f, 8);
    }
    return m;
}

// ============================================================================
// 29. GRAND WALKABLE ALGERIAN CHAABI CAFÉ (مقهى البهجة الشعبي الكبير · 22m x 16m!)
//     Full open-door interior w/ mosaic zellige floor, marble espresso/tea bar,
//     8 bistro tables + dominoes, acoustic Chaabi stage + speakers, warm brass
//     pendant lanterns, AND 4 LARGE FRAMED ARTISTIC WALL MURALS & PAINTINGS!
// ============================================================================
inline SceneModel BuildGrandChaabiCafe()
{
    SceneModel m;
    m.name = "GrandChaabiCafe";
    MeshBuilder b(m);

    const int matFloor   = m.AddMaterial({"Cafe_ZelligeFloor",    ColorRGBA::FromSRGB8(255, 255, 255), 0.08f, 0.28f});
    const int matWallIn  = m.AddMaterial({"Cafe_WarmPlaster",     ColorRGBA::FromSRGB8(226, 208, 176), 0.0f, 0.72f});
    const int matWallOut = m.AddMaterial({"Algiers_FacadeRich",   ColorRGBA::FromSRGB8(218, 198, 166), 0.0f, 0.70f});
    const int matYajour  = m.AddMaterial({"Algiers_BrickYajour",  ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.84f});
    const int matQarmoud = m.AddMaterial({"Algiers_RoofQarmoud",  ColorRGBA::FromSRGB8(255, 255, 255), 0.0f, 0.78f});
    const int matDado    = m.AddMaterial({"Mosque_ZelligeTeal",   ColorRGBA::FromSRGB8(255, 255, 255), 0.12f, 0.24f});
    const int matCedar   = m.AddMaterial({"Cafe_CarvedCedar",     ColorRGBA::FromSRGB8(92, 52, 26),    0.06f, 0.50f});
    const int matGold    = m.AddMaterial({"Cafe_BrassGold",       ColorRGBA::FromSRGB8(222, 176, 56),  0.90f, 0.20f});
    const int matMarble  = m.AddMaterial({"Cafe_CounterMarble",   ColorRGBA::FromSRGB8(228, 222, 212), 0.10f, 0.22f});
    const int matEmerald = m.AddMaterial({"Cafe_EmeraldVelvet",   ColorRGBA::FromSRGB8(12, 114, 68),   0.04f, 0.76f});
    const int matCream   = m.AddMaterial({"Cafe_AwningCream",     ColorRGBA::FromSRGB8(236, 224, 196), 0.0f, 0.78f});
    const int matIron    = m.AddMaterial({"Cafe_WroughtIron",     ColorRGBA::FromSRGB8(32, 36, 40),    0.80f, 0.36f});
    const int matGlass   = m.AddMaterial({"Cafe_WarmWindow",      ColorRGBA::FromSRGB8(190, 216, 224), 0.14f, 0.10f, {0.14f, 0.11f, 0.06f}});
    const int matLamp    = m.AddMaterial({"Cafe_LanternGlow",     ColorRGBA::FromSRGB8(255, 218, 128), 0.0f, 0.10f, {2.1f, 1.45f, 0.55f}});
    const int matSign    = m.AddMaterial({"Cafe_FlagshipSign",    ColorRGBA::FromSRGB8(255, 255, 255), 0.06f, 0.26f, {0.32f, 0.26f, 0.14f}});
    const int matMural   = m.AddMaterial({"Cafe_ChaabiMural",     ColorRGBA::FromSRGB8(255, 255, 255), 0.04f, 0.42f, {0.12f, 0.10f, 0.07f}});
    const int matMusic   = m.AddMaterial({"Cafe_ChaabiMusicians", ColorRGBA::FromSRGB8(255, 255, 255), 0.04f, 0.42f, {0.12f, 0.10f, 0.07f}});
    const int matPaint   = m.AddMaterial({"Cafe_CasbahPainting",  ColorRGBA::FromSRGB8(255, 255, 255), 0.04f, 0.42f, {0.10f, 0.09f, 0.06f}});
    const int matGraf    = m.AddMaterial({"Cafe_CasbahGraffiti",  ColorRGBA::FromSRGB8(255, 255, 255), 0.04f, 0.45f, {0.10f, 0.09f, 0.06f}});
    const int matRed     = m.AddMaterial({"Cafe_MintTeaAmber",    ColorRGBA::FromSRGB8(186, 86, 22),   0.18f, 0.16f});

    // Dimensions: W=22m (-11..+11), D=16m (-8..+8), ceiling H=5.4m, floor top y=+0.24m (gentle walkable ramp!)
    // Tiled mosaic floor (4x3 tiled quads for razor-sharp pattern scale!)
    b.AddBox(matMarble, {0, 0.11f, 0.0f}, {22.8f, 0.22f, 16.8f});
    for (int tx = -2; tx < 2; ++tx)
    {
        for (int tz = -2; tz < 2; ++tz)
        {
            const float x0 = tx * 5.4f, x1 = x0 + 5.4f;
            const float z0 = tz * 3.9f, z1 = z0 + 3.9f;
            b.AddQuad(matFloor, {x0, 0.245f, z1}, {x1, 0.245f, z1}, {x1, 0.245f, z0}, {x0, 0.245f, z0},
                      {0,0}, {2,0}, {2,1.5f}, {0,1.5f});
        }
    }
    // Gentle wide walk-in entrance threshold ramp at z = +8.0..+9.4m
    b.AddBox(matMarble, {0, 0.11f, 8.65f}, {6.4f, 0.16f, 1.45f}, 0.0f, Core::DegToRad(8.5f));

    // HOLLOW 4-WALL SHELL WITH WIDE OPEN DOUBLE ARCHWAY DOORWAY (x in [-2.85..+2.85], z = +8.0m)
    const float H = 5.40f;
    // Rear wall (-Z = -8.0m)
    b.AddBox(matWallIn,  {0.0f, H * 0.5f, -7.85f}, {22.0f, H, 0.48f});
    b.AddBox(matDado,    {0.0f, 0.92f,    -7.56f}, {21.2f, 1.36f, 0.08f});
    // Left wall (-X = -11.0m) & Right wall (+X = +11.0m)
    b.AddBox(matWallIn,  {-10.85f, H * 0.5f, 0.0f}, {0.48f, H, 16.0f});
    b.AddBox(matDado,    {-10.56f, 0.92f,    0.0f}, {0.08f, 1.36f, 15.2f});
    b.AddBox(matWallIn,  { 10.85f, H * 0.5f, 0.0f}, {0.48f, H, 16.0f});
    b.AddBox(matDado,    { 10.56f, 0.92f,    0.0f}, {0.08f, 1.36f, 15.2f});
    // Exterior brick (ياجور) corner pilasters & lower dado trim
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sz = -1; sz <= 1; sz += 2)
        {
            b.AddBox(matYajour, {sx * 11.05f, H * 0.5f, sz * 8.02f}, {0.95f, H + 0.4f, 0.95f});
        }
        // Front wall wings leaving wide 5.7m open double entrance portal at center!
        b.AddBox(matWallOut, {sx * 6.95f, H * 0.5f, 7.85f}, {8.2f, H, 0.48f});
        b.AddBox(matYajour,  {sx * 6.95f, 0.85f,    8.12f}, {8.0f, 1.28f, 0.14f});
        // Panoramic storefront glass windows with carved cedar mullions
        b.AddBox(matCedar,   {sx * 6.95f, 2.75f, 8.10f}, {5.6f, 2.45f, 0.18f});
        b.AddBox(matGlass,   {sx * 6.95f, 2.75f, 8.14f}, {5.15f, 2.05f, 0.08f});
        b.AddBox(matCedar,   {sx * 6.95f, 2.75f, 8.19f}, {0.14f, 2.15f, 0.10f});
        // Open carved cedar entrance double doors swung invitingly inward
        b.AddBox(matCedar,   {sx * 3.05f, 2.12f, 7.15f}, {0.14f, 3.65f, 1.35f});
    }
    // High lintel above open doorway + carved cedar arch trim
    b.AddBox(matWallOut, {0.0f, 4.72f, 7.85f}, {6.1f, 1.38f, 0.52f});
    b.AddBox(matCedar,   {0.0f, 4.02f, 7.92f}, {6.15f, 0.26f, 0.62f});

    // Illuminated GRAND CAFÉ EL BAHDJA exterior signboard + striped green/cream Algiers awning!
    b.AddBox(matCedar, {0.0f, 5.25f, 8.48f}, {11.4f, 1.62f, 0.36f});
    b.AddQuad(matSign, {-5.35f, 4.58f, 8.69f}, {5.35f, 4.58f, 8.69f}, {5.35f, 5.92f, 8.69f}, {-5.35f, 5.92f, 8.69f},
              {0,1},{1,1},{1,0},{0,0});
    for (int st = 0; st < 18; ++st)
    {
        const float sx = -9.35f + st * 1.10f;
        b.AddBox((st % 2 == 0) ? matEmerald : matCream,
                 {sx, 3.92f, 9.65f}, {1.08f, 0.08f, 2.95f}, 0.0f, Core::DegToRad(16.0f));
    }

    // Coffered cedar ceiling & pitched Algerian terracotta roof (قرمود!)
    b.AddBox(matWallOut, {0.0f, H + 0.22f, 0.0f}, {22.6f, 0.44f, 16.6f});
    b.AddBox(matQarmoud, {0.0f, H + 1.48f,  4.3f}, {23.4f, 0.28f, 9.2f}, 0.0f,  Core::DegToRad(18.0f));
    b.AddBox(matQarmoud, {0.0f, H + 1.48f, -4.3f}, {23.4f, 0.28f, 9.2f}, 0.0f, -Core::DegToRad(18.0f));
    b.AddBox(matQarmoud, {0.0f, H + 2.75f,  0.0f}, {23.5f, 0.42f, 0.68f});
    for (int bx = -4; bx <= 4; ++bx)
    {
        b.AddBox(matCedar, {bx * 2.45f, H - 0.14f, 0.0f}, {0.26f, 0.30f, 15.6f});
    }

    // Warm hanging Maghrebi brass pendant lanterns illuminating the whole interior!
    for (int lx = -2; lx <= 2; ++lx)
    {
        for (int lz = -1; lz <= 1; ++lz)
        {
            const float px = lx * 4.1f;
            const float pz = lz * 4.4f;
            b.AddCylinderY(matGold, {px, H - 1.15f, pz}, 0.03f, 0.03f, 1.05f, 6);
            b.AddCylinderY(matGold, {px, H - 1.25f, pz}, 0.24f, 0.10f, 0.18f, 8);
            b.AddSphere(matLamp,    {px, H - 1.46f, pz}, 0.24f, 0.30f, 0.24f, 8, 10);
        }
    }

    // =========================================================================
    // 4 MASSIVE FRAMED ARTISTIC WALL MURALS & PAINTINGS (رسومات فنية داخل المقهى!)
    // =========================================================================
    // 1. Center-Right Rear Wall: GRAND CHAABI MUSICIANS OIL PAINTING (5.6m x 3.1m!)
    b.AddBox(matCedar, { 3.2f, 3.25f, -7.54f}, {6.05f, 3.45f, 0.14f});
    b.AddBox(matGold,  { 3.2f, 3.25f, -7.48f}, {5.82f, 3.24f, 0.06f});
    b.AddQuad(matMusic, {0.38f, 1.72f, -7.43f}, {6.02f, 1.72f, -7.43f}, {6.02f, 4.78f, -7.43f}, {0.38f, 4.78f, -7.43f},
              {0,1},{1,1},{1,0},{0,0});

    // 2. Left Wall (-X): GRAND ZELLIGE-BORDERED MANDOLE & MINT TEA MURAL (6.2m x 3.2m!)
    b.AddBox(matCedar, {-10.54f, 3.25f, -0.4f}, {0.14f, 3.55f, 6.65f});
    b.AddBox(matGold,  {-10.48f, 3.25f, -0.4f}, {0.06f, 3.34f, 6.42f});
    b.AddQuad(matMural, {-10.43f, 1.66f, 2.72f}, {-10.43f, 1.66f, -3.52f}, {-10.43f, 4.84f, -3.52f}, {-10.43f, 4.84f, 2.72f},
              {0,1},{1,1},{1,0},{0,0});

    // 3. Right Wall (+X): FRAMED HISTORIC CASBAH OIL PAINTING (two balanced frames!)
    for (int pf = 0; pf < 2; ++pf)
    {
        const float pz = (pf == 0) ? -2.8f : 2.6f;
        b.AddBox(matCedar, {10.54f, 3.25f, pz}, {0.14f, 3.35f, 2.75f});
        b.AddQuad((pf == 0) ? matPaint : matMural,
                  {10.44f, 1.68f, pz - 1.24f}, {10.44f, 1.68f, pz + 1.24f},
                  {10.44f, 4.82f, pz + 1.24f}, {10.44f, 4.82f, pz - 1.24f},
                  {0,1},{1,1},{1,0},{0,0});
    }

    // 4. Left Rear Wall (above espresso counter): VIBRANT EL BAHDJA CASBAH ART MURAL!
    b.AddBox(matCedar, {-5.5f, 3.45f, -7.54f}, {5.45f, 2.65f, 0.14f});
    b.AddQuad(matGraf, {-8.08f, 2.24f, -7.44f}, {-2.92f, 2.24f, -7.44f}, {-2.92f, 4.66f, -7.44f}, {-8.08f, 4.66f, -7.44f},
              {0,1},{1,1},{1,0},{0,0});

    // LONG MARBLE & CEDAR ESPRESSO / MINT-TEA COUNTER BAR (rear-left)
    b.AddBox(matCedar,  {-5.5f, 0.78f, -4.85f}, {8.2f, 1.08f, 0.92f});
    b.AddBox(matDado,   {-5.5f, 0.78f, -4.36f}, {7.8f, 0.88f, 0.08f});
    b.AddBox(matMarble, {-5.5f, 1.36f, -4.82f}, {8.55f, 0.12f, 1.16f});
    // Back shelf sideboard + brass espresso machine + copper teapots + pastry glass case!
    b.AddBox(matCedar,  {-5.5f, 0.82f, -6.95f}, {7.8f, 1.14f, 0.76f});
    b.AddBox(matMarble, {-5.5f, 1.42f, -6.95f}, {7.9f, 0.08f, 0.82f});
    b.AddBox(matGold,   {-7.2f, 1.78f, -4.82f}, {1.25f, 0.74f, 0.62f}); // Brass La Pavoni espresso machine!
    b.AddBox(matIron,   {-7.2f, 1.56f, -4.54f}, {1.15f, 0.18f, 0.24f});
    b.AddBox(matGlass,  {-3.1f, 1.72f, -4.82f}, {2.15f, 0.64f, 0.74f}); // Qalb El Louz & Makrout pastry case!
    b.AddBox(matRed,    {-3.1f, 1.52f, -4.82f}, {1.85f, 0.14f, 0.56f});
    for (int tp = 0; tp < 3; ++tp)
    {
        const float tx = -5.4f + tp * 0.62f;
        b.AddCylinderY(matGold, {tx, 1.42f, -4.82f}, 0.13f, 0.07f, 0.28f, 10);
        b.AddSphere(matGold,    {tx, 1.72f, -4.82f}, 0.05f, 0.06f, 0.05f, 6, 8);
    }

    // RAISED ACOUSTIC CHAABI STAGE NOOK (rear-right, under the grand Chaabi Musicians painting!)
    b.AddBox(matCedar,   {5.6f, 0.44f, -5.2f}, {5.6f, 0.40f, 3.6f});
    b.AddBox(matEmerald, {5.6f, 0.65f, -5.2f}, {5.1f, 0.05f, 3.1f}); // Velvet stage rug!
    // Vintage wall-mounted acoustic stereo speakers + antique Chaabi radio box
    for (int sp = -1; sp <= 1; sp += 2)
    {
        b.AddBox(matIron,  {5.6f + sp * 2.55f, 3.85f, -7.25f}, {0.58f, 0.92f, 0.46f});
        b.AddCylinderY(matGold, {5.6f + sp * 2.55f, 3.72f, -6.99f}, 0.18f, 0.18f, 0.05f, 10);
    }
    b.AddBox(matCedar, {5.6f, 1.05f, -6.45f}, {1.25f, 0.78f, 0.52f});
    b.AddBox(matGold,  {5.6f, 1.08f, -6.17f}, {0.92f, 0.42f, 0.06f});
    // Sculpted display mandole & derbouka drum resting on the Chaabi stage!
    b.AddCylinderY(matGold,  {4.35f, 0.68f, -5.05f}, 0.16f, 0.22f, 0.56f, 12);
    b.AddSphere(matCedar,    {6.85f, 1.02f, -5.25f}, 0.34f, 0.24f, 0.14f, 8, 12);
    b.AddCylinderBetween(matCedar, {6.85f, 1.18f, -5.25f}, {7.35f, 1.72f, -5.35f}, 0.05f, 0.04f, 8);

    // 8 COZY INTERIOR MARBLE BISTRO TABLES, VELVET CHAIRS, DOMINOES & MINT TEA TRAYS!
    const float tablePos[][2] = {
        {-7.6f,  0.4f}, {-7.6f,  4.2f}, {-3.8f,  0.8f}, {-3.8f,  4.4f},
        { 3.8f,  0.8f}, { 3.8f,  4.4f}, { 7.6f,  0.4f}, { 7.6f,  4.2f},
    };
    for (const auto& tp : tablePos)
    {
        const float tx = tp[0], tz = tp[1];
        b.AddCylinderY(matIron,   {tx, 0.24f, tz}, 0.28f, 0.06f, 0.76f, 10);
        b.AddCylinderY(matMarble, {tx, 1.00f, tz}, 0.62f, 0.62f, 0.06f, 14);
        b.AddCylinderY(matGold,   {tx, 1.06f, tz}, 0.24f, 0.24f, 0.02f, 12); // Copper tea tray!
        b.AddCylinderY(matRed,    {tx - 0.09f, 1.08f, tz}, 0.04f, 0.045f, 0.11f, 8);
        b.AddCylinderY(matRed,    {tx + 0.09f, 1.08f, tz}, 0.04f, 0.045f, 0.11f, 8);
        b.AddBox(matCream,        {tx, 1.075f, tz + 0.30f}, {0.26f, 0.02f, 0.14f}); // Domino tiles!
        for (int ch = -1; ch <= 1; ch += 2)
        {
            const float cx = tx + ch * 0.94f;
            b.AddBox(matEmerald, {cx, 0.70f, tz}, {0.48f, 0.08f, 0.48f});
            b.AddBox(matIron,    {cx + ch * 0.22f, 1.04f, tz}, {0.06f, 0.62f, 0.46f});
            b.AddCylinderY(matIron, {cx, 0.24f, tz}, 0.05f, 0.05f, 0.46f, 6);
        }
    }
    // 4 outdoor sidewalk terrace tables flanking the open entrance
    for (int ox = -1; ox <= 1; ox += 2)
    {
        for (int k = 0; k < 2; ++k)
        {
            const float tx = ox * (5.2f + k * 3.1f);
            const float tz = 10.15f;
            b.AddCylinderY(matIron,   {tx, 0.0f,  tz}, 0.24f, 0.05f, 0.75f, 8);
            b.AddCylinderY(matMarble, {tx, 0.75f, tz}, 0.52f, 0.52f, 0.05f, 12);
            b.AddBox(matEmerald,      {tx - 0.78f, 0.46f, tz}, {0.42f, 0.06f, 0.42f});
            b.AddBox(matEmerald,      {tx + 0.78f, 0.46f, tz}, {0.42f, 0.06f, 0.42f});
        }
    }
    // Emerald tufted velvet bench sofas along left & right walls
    for (int sx = -1; sx <= 1; sx += 2)
    {
        b.AddBox(matEmerald, {sx * 9.95f, 0.68f, 2.2f}, {0.95f, 0.48f, 6.8f});
        b.AddBox(matEmerald, {sx * 10.34f, 1.18f, 2.2f}, {0.22f, 0.62f, 6.8f});
    }
    return m;
}

// ============================================================================
// 30. HIGH-DETAIL 3D SPINNING & STEERING AUTOMOTIVE WHEEL ASSEMBLY
// ============================================================================
inline SceneModel BuildWheel3D()
{
    SceneModel m;
    m.name = "CarWheel3D";
    MeshBuilder b(m);

    const int matTire    = m.AddMaterial({"Wheel_RubberTire",   ColorRGBA::FromSRGB8(24, 26, 28),    0.02f, 0.86f});
    const int matRim     = m.AddMaterial({"Wheel_MachinedRim",  ColorRGBA::FromSRGB8(198, 204, 212), 0.90f, 0.20f});
    const int matDisc    = m.AddMaterial({"Wheel_BrakeRotor",   ColorRGBA::FromSRGB8(142, 146, 152), 0.86f, 0.34f});
    const int matCaliper = m.AddMaterial({"Wheel_SportCaliper", ColorRGBA::FromSRGB8(204, 24, 34),   0.35f, 0.26f});

    b.AddWheelAssembly(matTire, matRim, matDisc, matCaliper, {0, 0, 0}, 0.34f, 0.23f, 20);
    // Extra 5-spoke dark sport detail ring so wheel rotation is unmistakably crisp in motion!
    for (int sp = 0; sp < 5; ++sp)
    {
        const float a = sp * (Core::kTwoPi / 5.0f);
        const Vec3 tip{0.105f, std::sin(a) * 0.20f, std::cos(a) * 0.20f};
        b.AddCylinderBetween(matRim, {0.112f, 0, 0}, tip, 0.028f, 0.020f, 6);
        b.AddCylinderBetween(matRim, {-0.112f, 0, 0}, {-tip.x, tip.y, tip.z}, 0.028f, 0.020f, 6);
    }
    return m;
}

// ============================================================================
// 31. SMOOTH ORGANIC ALGERIAN QAMIS (قميص جزائري مطرّز) GARMENT MESHES
//     Textured with T_Algerian_Qamis_D.jpg (ivory cotton + gold Sfifa strip!)
//     Used automatically upon entering any mosque & throughout every Salat pose!
// ============================================================================
inline SceneModel BuildQamisGarmentPart(int partIdx)
{
    SceneModel m;
    MeshBuilder b(m);
    const int matQamis = m.AddMaterial({"Hero_QamisFabric", ColorRGBA::FromSRGB8(255, 255, 255), 0.02f, 0.78f});
    const int matGold  = m.AddMaterial({"Hero_QamisSfifa",  ColorRGBA::FromSRGB8(218, 192, 134), 0.16f, 0.48f});

    if (partIdx == 0)
    {
        // Upper embroidered Qamis chest/torso (base pivot at pelvis y=0 -> shoulders y=0.58m!)
        m.name = "QamisTorso";
        b.AddAnatomicalLimbY(matQamis, 0.56f, 0.0f, 0.205f, 0.132f, 0.195f, 0.130f, 0.185f, 0.125f, 18);
        // Sculpted smooth rounded shoulders + traditional stand-up Maghrebi mandarin collar
        b.AddSphere(matQamis, {-0.195f, 0.51f, 0.0f}, 0.088f, 0.082f, 0.095f, 8, 12);
        b.AddSphere(matQamis, { 0.195f, 0.51f, 0.0f}, 0.088f, 0.082f, 0.095f, 8, 12);
        b.AddCylinderY(matQamis, {0.0f, 0.54f, 0.0f}, 0.088f, 0.080f, 0.068f, 16);
        b.AddCylinderY(matGold,  {0.0f, 0.592f, 0.0f}, 0.083f, 0.082f, 0.018f, 16);
        // Front vertical gold-ivory sfifa chest placket stripe (-Z is front!)
        b.AddBox(matGold, {0.0f, 0.39f, -0.132f}, {0.048f, 0.31f, 0.014f});
    }
    else if (partIdx == 1)
    {
        // Flowing ankle-length draped Qamis lower robe skirt (base pivot at pelvis y=0 -> hem y=-0.78m!)
        m.name = "QamisSkirt";
        b.AddAnatomicalLimbY(matQamis, 0.05f, -0.78f, 0.198f, 0.135f, 0.235f, 0.168f, 0.285f, 0.215f, 20);
        b.AddCylinderY(matGold, {0.0f, -0.785f, 0.0f}, 0.286f, 0.283f, 0.022f, 20);
    }
    else if (partIdx == 2)
    {
        // Smooth flowing long sleeve segment (pivot at top joint y=0 -> y=-0.29m)
        m.name = "QamisSleeve";
        b.AddAnatomicalLimbY(matQamis, 0.02f, -0.29f, 0.072f, 0.072f, 0.064f, 0.064f, 0.056f, 0.056f, 14);
        b.AddCylinderY(matGold, {0.0f, -0.292f, 0.0f}, 0.058f, 0.057f, 0.016f, 14);
    }
    else
    {
        // Kneeling/folded draped lower Qamis thigh-lap segment (pivot at hip y=0 -> knee y=-0.43m)
        m.name = "QamisThigh";
        b.AddAnatomicalLimbY(matQamis, 0.04f, -0.43f, 0.115f, 0.112f, 0.098f, 0.095f, 0.082f, 0.080f, 14);
    }
    return m;
}

// ============================================================================
// #32. AUTHENTIC ALGERIAN MUNICIPAL WELCOME SIGN (بلدية الجزائر الوسطى ترحب بكم)
//      Matches Dzair The Game IMG_2729: twin concrete/steel posts + dual-sided board!
// ============================================================================
inline SceneModel BuildCommuneWelcomeSign()
{
    SceneModel m;
    m.name = "DzCommuneSign";
    MeshBuilder b(m);
    const int matPost  = m.AddMaterial({"Sign_GalvPost",     ColorRGBA::FromSRGB8(162, 160, 152), 0.45f, 0.65f});
    const int matBase  = m.AddMaterial({"Sign_ConcreteFoot", ColorRGBA::FromSRGB8(148, 142, 132), 0.0f,  0.88f});
    const int matBack  = m.AddMaterial({"Sign_MetalBack",    ColorRGBA::FromSRGB8(116, 118, 120), 0.55f, 0.58f});
    const int matFace  = m.AddMaterial({"Dz_CommuneSignTex", ColorRGBA::FromSRGB8(255, 255, 255), 0.12f, 0.46f});

    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matBase, {s * 0.92f, 0.14f, 0.0f}, {0.34f, 0.36f, 0.34f});
        b.AddCylinderY(matPost, {s * 0.92f, 0.0f, 0.0f}, 0.095f, 0.090f, 2.78f, 10);
    }
    b.AddBox(matBack, {0.0f, 1.82f, 0.0f}, {3.06f, 1.56f, 0.07f});
    // Front (+Z) & Back (-Z) weathered bilingual municipal welcome plate
    b.AddQuad(matFace, {-1.49f, 1.07f,  0.042f}, { 1.49f, 1.07f,  0.042f},
                       { 1.49f, 2.57f,  0.042f}, {-1.49f, 2.57f,  0.042f},
                       {0,1}, {1,1}, {1,0}, {0,0});
    b.AddQuad(matFace, { 1.49f, 1.07f, -0.042f}, {-1.49f, 1.07f, -0.042f},
                       {-1.49f, 2.57f, -0.042f}, { 1.49f, 2.57f, -0.042f},
                       {0,1}, {1,1}, {1,0}, {0,0});
    return m;
}

// ============================================================================
// #33. OCTAGONAL BILINGUAL ALGERIAN STOP SIGN (قف / STOP — matches IMG_2730!)
// ============================================================================
inline SceneModel BuildAlgerianStopSign()
{
    SceneModel m;
    m.name = "DzStopSign";
    MeshBuilder b(m);
    const int matPole = m.AddMaterial({"Stop_WhitePole",  ColorRGBA::FromSRGB8(204, 200, 192), 0.35f, 0.56f});
    const int matBase = m.AddMaterial({"Stop_Base",       ColorRGBA::FromSRGB8(136, 132, 126), 0.0f,  0.88f});
    const int matBack = m.AddMaterial({"Stop_Back",       ColorRGBA::FromSRGB8(146, 148, 150), 0.55f, 0.52f});
    const int matFace = m.AddMaterial({"Dz_StopSignTex",  ColorRGBA::FromSRGB8(255, 255, 255), 0.14f, 0.36f});

    b.AddCylinderY(matBase, {0.0f, 0.0f, 0.0f}, 0.12f, 0.10f, 0.14f, 8);
    b.AddCylinderY(matPole, {0.0f, 0.0f, 0.0f}, 0.042f, 0.038f, 2.58f, 10);

    // True 8-sided octagonal metal plate centered at y = 2.38m (R = 0.44m)
    const float cy = 2.38f;
    const float R = 0.44f;
    const float uvR = 0.445f; // Safely inside octagonal border of T_Dz_StopSign.jpg (zero dark corners!)
    b.AddCylinderBetween(matBack, {0.0f, cy, -0.025f}, {0.0f, cy, 0.012f}, R, R, 8);
    for (int i = 0; i < 8; ++i)
    {
        const float a0 = (static_cast<float>(i) + 0.5f) * (Core::kTwoPi / 8.0f);
        const float a1 = (static_cast<float>(i + 1) + 0.5f) * (Core::kTwoPi / 8.0f);
        const float x0 = std::cos(a0) * R, y0 = std::sin(a0) * R;
        const float x1 = std::cos(a1) * R, y1 = std::sin(a1) * R;
        const Vec2 uvc{0.5f, 0.5f};
        const Vec2 uv0{0.5f + std::cos(a0) * uvR, 0.5f - std::sin(a0) * uvR};
        const Vec2 uv1{0.5f + std::cos(a1) * uvR, 0.5f - std::sin(a1) * uvR};
        b.AddQuad(matFace, {0.0f, cy, 0.018f}, {x0, cy + y0, 0.018f},
                           {x1, cy + y1, 0.018f}, {0.0f, cy, 0.018f},
                           uvc, uv0, uv1, uvc);
    }
    return m;
}

// ============================================================================
// #34. WHITEWASHED-TRUNK ALGIERS STREET TREE (جذع مطلي بالجير الأبيض — IMG_2728/2730!)
// ============================================================================
inline SceneModel BuildWhitewashedAlgiersTree()
{
    SceneModel m;
    m.name = "AlgiersLimeTree";
    MeshBuilder b(m);
    // v18.0.0: Lush multi-tier Algiers Ficus/Olive boulevard tree (natural shaded core + sunlit olive-green foliage tufts!)
    const int matRim   = m.AddMaterial({"Tree_PitCurb",    ColorRGBA::FromSRGB8(168, 160, 148), 0.0f, 0.90f});
    const int matSoil  = m.AddMaterial({"Tree_Planter",    ColorRGBA::FromSRGB8(82,  70,  56),  0.0f, 0.96f});
    const int matLime  = m.AddMaterial({"Tree_WhiteLime",  ColorRGBA::FromSRGB8(206, 200, 190), 0.0f, 0.92f});
    const int matBark  = m.AddMaterial({"Tree_Bark",       ColorRGBA::FromSRGB8(84,  72,  58),  0.0f, 0.94f});
    const int matDeep  = m.AddMaterial({"Tree_OliveCore",  ColorRGBA::FromSRGB8(42,  56,  30),  0.0f, 0.86f});
    const int matLeaf1 = m.AddMaterial({"Tree_OliveDark",  ColorRGBA::FromSRGB8(64,  82,  44),  0.0f, 0.80f});
    const int matLeaf2 = m.AddMaterial({"Tree_OliveSun",   ColorRGBA::FromSRGB8(92,  112, 58),  0.0f, 0.76f});
    const int matLeaf3 = m.AddMaterial({"Tree_OliveTip",   ColorRGBA::FromSRGB8(114, 132, 72),  0.0f, 0.74f});

    // Beveled stone sidewalk planter curb + recessed dark earth bed
    b.AddBox(matRim,  {0.0f, 0.055f, 0.0f}, {1.56f, 0.13f, 1.56f});
    b.AddBox(matSoil, {0.0f, 0.095f, 0.0f}, {1.30f, 0.08f, 1.30f});
    // Flared root buttress + authentic Algerian whitewashed lime lower trunk (0..1.45m)
    b.AddCylinderY(matLime, {0.0f, 0.0f, 0.0f}, 0.34f, 0.23f, 0.42f, 10);
    b.AddCylinderY(matLime, {0.0f, 0.38f, 0.0f}, 0.23f, 0.195f, 1.10f, 10);
    // Natural curved upper trunk splitting into 6 organic primary boughs + sub-twigs
    b.AddCylinderBetween(matBark, {0.0f, 1.44f, 0.0f}, {0.10f, 2.75f, -0.06f}, 0.20f, 0.155f, 9);
    // Dark ambient-occluded inner crown core for real volumetric depth
    b.AddSphere(matDeep, {0.06f, 4.15f, -0.04f}, 1.42f, 1.15f, 1.38f, 6, 9);

    const Vec3 tips[6] = {
        { 1.75f, 4.10f,  0.92f},
        {-1.82f, 4.28f,  0.74f},
        { 1.15f, 4.55f, -1.52f},
        {-1.38f, 4.02f, -1.36f},
        { 0.12f, 4.65f,  1.68f},
        {-0.24f, 4.45f, -1.78f},
    };
    for (int i = 0; i < 6; ++i)
    {
        const Vec3 fork{0.10f, 2.68f, -0.06f};
        const Vec3 mid = (fork + tips[i]) * 0.52f + Vec3{0.0f, 0.26f, 0.0f};
        b.AddCylinderBetween(matBark, fork, mid, 0.105f, 0.072f, 7);
        b.AddCylinderBetween(matBark, mid, tips[i], 0.072f, 0.042f, 6);
        // Secondary side twig for airy Mediterranean silhouette
        const Vec3 sideTwig = mid + Vec3{-tips[i].z * 0.36f, 0.92f, tips[i].x * 0.36f};
        b.AddCylinderBetween(matBark, mid, sideTwig, 0.048f, 0.026f, 5);
        // Layered irregular foliage clusters (underside dark -> mid olive -> sunlit outer tuft!)
        b.AddSphere(matDeep,  tips[i] + Vec3{0.0f, -0.18f, 0.0f}, 0.98f, 0.62f, 0.94f, 5, 8);
        b.AddSphere(matLeaf1, tips[i] + Vec3{0.0f,  0.28f, 0.0f}, 1.18f, 0.86f, 1.12f, 6, 9);
        b.AddSphere(matLeaf2, tips[i] + Vec3{tips[i].x * 0.22f, 0.68f, tips[i].z * 0.22f}, 0.86f, 0.68f, 0.82f, 5, 8);
        b.AddSphere((i % 2 == 0) ? matLeaf2 : matLeaf3, sideTwig + Vec3{0.0f, 0.25f, 0.0f}, 0.84f, 0.66f, 0.80f, 5, 8);
    }
    // Tall asymmetrical sunlit upper Algiers Ficus crown (matches IMG_2758 silhouette!)
    b.AddSphere(matLeaf1, { 0.05f, 5.15f,  0.04f}, 1.62f, 1.16f, 1.56f, 6, 10);
    b.AddSphere(matLeaf2, { 0.58f, 5.65f, -0.32f}, 1.18f, 0.96f, 1.12f, 6, 9);
    b.AddSphere(matLeaf2, {-0.54f, 5.52f,  0.42f}, 1.12f, 0.90f, 1.08f, 6, 9);
    b.AddSphere(matLeaf3, { 0.12f, 6.18f, -0.08f}, 0.98f, 0.82f, 0.95f, 5, 8);
    return m;
}

// ============================================================================
// #35. FLOATING GOLDEN DZD MISSION PICKUP + SATELLITE DISH + ROOF WATER TANK
// ============================================================================
inline SceneModel BuildDinarPickupProp()
{
    SceneModel m;
    m.name = "DinarPickup";
    MeshBuilder b(m);
    const int matGold = m.AddMaterial({"Dzd_Gold", ColorRGBA::FromSRGB8(245, 192, 54), 0.85f, 0.20f, {1.15f, 0.82f, 0.16f}});
    const int matGreen = m.AddMaterial({"Dzd_Note", ColorRGBA::FromSRGB8(42, 146, 84), 0.15f, 0.35f, {0.25f, 0.72f, 0.36f}});
    b.AddBox(matGreen, {0.0f, 0.42f, 0.0f}, {0.58f, 0.32f, 0.22f});
    b.AddBox(matGold,  {0.0f, 0.42f, 0.0f}, {0.16f, 0.34f, 0.24f});
    b.AddCylinderY(matGold, {0.0f, 0.06f, 0.0f}, 0.52f, 0.52f, 0.04f, 16);
    return m;
}

// ============================================================================
// v20.2.0 BORDJ EL KIFFAN PACK — SETRAM Citadis 402 tram, Cité Clair Matin
// station, walkable Polyclinique Municipale & the Ottoman Bordj (1723)
// ============================================================================

// Full low-floor articulated 7-module Citadis 402 (42.1 m) — SETRAM teal/pearl
// livery, orange door shells, night-running LED markers & pantograph.
inline SceneModel BuildSeTramCitadis402()
{
    SceneModel m;
    m.name = "SeTramCitadis402";
    MeshBuilder b(m);
    const int matWhite  = m.AddMaterial({"SeTram_PearlWhite",  ColorRGBA::FromSRGB8(232, 236, 238), 0.18f, 0.32f});
    const int matTeal   = m.AddMaterial({"SeTram_TealSwoosh",  ColorRGBA::FromSRGB8(0, 146, 152),   0.10f, 0.30f});
    const int matOrange = m.AddMaterial({"SeTram_DoorShell",   ColorRGBA::FromSRGB8(226, 88, 24),   0.06f, 0.38f});
    const int matDark   = m.AddMaterial({"SeTram_SkirtDark",   ColorRGBA::FromSRGB8(28, 32, 38),    0.30f, 0.55f});
    const int matGlass  = m.AddMaterial({"SeTram_WindowGlass", ColorRGBA::FromSRGB8(18, 38, 54),    0.45f, 0.14f});
    const int matWheel  = m.AddMaterial({"SeTram_BogieDark",   ColorRGBA::FromSRGB8(18, 20, 24),    0.55f, 0.42f});
    const int matSteel  = m.AddMaterial({"SeTram_RoofGrey",    ColorRGBA::FromSRGB8(158, 162, 168), 0.62f, 0.48f});
    const int matLedW   = m.AddMaterial({"SeTram_HeadlightLED",ColorRGBA::FromSRGB8(255, 248, 226), 0.0f, 0.10f, {1.65f, 1.55f, 1.30f}});
    const int matLedR   = m.AddMaterial({"SeTram_TaillightLED",ColorRGBA::FromSRGB8(255, 34, 30),   0.0f, 0.10f, {1.9f, 0.18f, 0.14f}});
    const int matDest   = m.AddMaterial({"SeTram_DestAmber",   ColorRGBA::FromSRGB8(255, 176, 32),  0.0f, 0.12f, {1.5f, 0.95f, 0.18f}});

    // 7 articulated modules, 42.1 m overall (front at -Z)
    const float moduleLen[7] = {5.9f, 5.6f, 5.6f, 6.1f, 5.6f, 5.6f, 7.7f};
    const float segGap = 0.32f;
    float cursor = -21.05f; // front bumper -Z
    for (int i = 0; i < 7; ++i)
    {
        const float L = moduleLen[i];
        const float cz = cursor + L * 0.5f;
        const bool endCar = (i == 0 || i == 6);
        const float roofH = endCar ? 3.62f : 3.52f;
        // Low-floor hull (0.35 m floor, full height)
        b.AddFrustumBox(matWhite, {0.0f, 0.35f, cz}, 2.62f, L, {0.0f, roofH, cz}, 2.52f, L - 0.10f);
        // Dark skirt + roof  оборудования pod
        b.AddBox(matDark,  {0.0f, 0.42f, cz}, {2.66f, 0.34f, L + 0.01f});
        b.AddBox(matSteel, {0.0f, roofH + 0.13f, cz}, {2.18f, 0.26f, L * 0.72f});
        // SETRAM teal swoosh along both flanks
        for (int side = -1; side <= 1; side += 2)
        {
            const float sx = side * 1.315f;
            b.AddBox(matTeal, {sx, 1.62f, cz}, {0.045f, 0.46f, L * 0.94f});
            b.AddBox(matTeal, {sx, 1.05f, cz + L * 0.18f}, {0.045f, 0.16f, L * 0.42f});
            // Full-height dark window band (passenger saloon)
            b.AddBox(matGlass, {sx, 2.46f, cz}, {0.04f, 0.78f, L * 0.80f});
            // Orange double doors every other module edge
            if (i % 2 == 0)
            {
                b.AddBox(matOrange, {sx, 1.32f, cz - L * 0.30f}, {0.05f, 1.94f, 1.34f});
                b.AddBox(matGlass,  {sx, 2.10f, cz - L * 0.30f}, {0.055f, 0.62f, 1.02f});
            }
        }
        cursor += L + segGap;
    }
    // Sloped aerodynamic nose cone (front -Z) + rear cab
    b.AddFrustumBox(matWhite, {0.0f, 0.42f, -21.05f}, 2.62f, 2.1f, {0.0f, 3.28f, -22.55f}, 1.9f, 0.9f);
    b.AddFrustumBox(matWhite, {0.0f, 0.42f,  21.05f}, 2.62f, 2.1f, {0.0f, 3.28f,  22.55f}, 1.9f, 0.9f);
    // Swept black windshields (front/rear)
    b.AddBox(matGlass, {0.0f, 2.62f, -22.42f}, {1.66f, 1.02f, 0.10f});
    b.AddBox(matGlass, {0.0f, 2.62f,  22.42f}, {1.66f, 1.02f, 0.10f});
    // Amber destination displays + LED light signatures
    b.AddBox(matDest, {0.0f, 3.24f, -22.47f}, {1.30f, 0.30f, 0.06f});
    b.AddBox(matDest, {0.0f, 3.24f,  22.47f}, {1.30f, 0.30f, 0.06f});
    for (int side = -1; side <= 1; side += 2)
    {
        b.AddBox(matLedW, {side * 0.78f, 1.06f, -22.46f}, {0.42f, 0.22f, 0.06f});
        b.AddBox(matLedR, {side * 0.78f, 1.06f,  22.46f}, {0.42f, 0.22f, 0.06f});
    }
    // Teal SETRAM front badge bar below the windshield
    b.AddBox(matTeal, {0.0f, 1.78f, -22.47f}, {2.05f, 0.24f, 0.06f});
    b.AddBox(matTeal, {0.0f, 1.78f,  22.47f}, {2.05f, 0.24f, 0.06f});
    // 4 bogies + 8 flanged wheels (standard gauge 1435 mm)
    const float bogieZ[4] = {-15.5f, -5.2f,  5.2f, 15.5f};
    for (const float bz : bogieZ)
    {
        b.AddBox(matWheel, {0.0f, 0.42f, bz}, {2.10f, 0.50f, 2.6f});
        for (int side = -1; side <= 1; side += 2)
        {
            b.AddCylinderX(matWheel, {side * 0.76f, 0.37f, bz - 0.82f}, 0.335f, 0.19f, 14);
            b.AddCylinderX(matWheel, {side * 0.76f, 0.37f, bz + 0.82f}, 0.335f, 0.19f, 14);
        }
    }
    // Scissor pantograph (raised, touching 750 V DC catenary wire height 5.6 m)
    b.AddCylinderBetween(matSteel, {-0.75f, 3.90f, 8.2f}, {-0.12f, 5.28f, 8.2f}, 0.055f, 0.045f, 6);
    b.AddCylinderBetween(matSteel, { 0.75f, 3.90f, 8.2f}, { 0.12f, 5.28f, 8.2f}, 0.055f, 0.045f, 6);
    b.AddCylinderBetween(matSteel, {-0.12f, 5.28f, 8.2f}, {-0.95f, 5.52f, 8.2f}, 0.040f, 0.030f, 6);
    b.AddCylinderBetween(matSteel, { 0.12f, 5.28f, 8.2f}, { 0.95f, 5.52f, 8.2f}, 0.040f, 0.030f, 6);
    b.AddBox(matDark, {0.0f, 5.55f, 8.2f}, {2.30f, 0.07f, 0.24f});
    return m;
}

// Cité Clair Matin SETRAM station: 34 m island platform, cantilever canopy,
// timetable pylon, tactile warning strip & bench. Faces -Z (track at -Z).
inline SceneModel BuildSeTramStationBordjElKiffan()
{
    SceneModel m;
    m.name = "SeTramStationBordjElKiffan";
    MeshBuilder b(m);
    const int matPlat  = m.AddMaterial({"SeTram_PlatformSlab", ColorRGBA::FromSRGB8(168, 166, 158), 0.0f, 0.82f});
    const int matPlatB = m.AddMaterial({"SeTram_PlatformEdge", ColorRGBA::FromSRGB8(240, 200, 32),  0.05f, 0.55f});
    const int matPave  = m.AddMaterial({"SeTram_TactilePav",   ColorRGBA::FromSRGB8(226, 176, 26),  0.05f, 0.48f});
    const int matSteel = m.AddMaterial({"SeTram_CanopySteel",  ColorRGBA::FromSRGB8(44, 52, 62),    0.72f, 0.38f});
    const int matRoof  = m.AddMaterial({"SeTram_CanopyTeal",   ColorRGBA::FromSRGB8(0, 128, 134),   0.18f, 0.42f});
    const int matGlass = m.AddMaterial({"SeTram_ShelterGlass", ColorRGBA::FromSRGB8(30, 58, 78),    0.40f, 0.12f});
    const int matBench = m.AddMaterial({"SeTram_BenchTimber",  ColorRGBA::FromSRGB8(112, 66, 34),   0.0f, 0.62f});
    const int matSign  = m.AddMaterial({"SeTram_SignTeal",     ColorRGBA::FromSRGB8(0, 146, 152),   0.05f, 0.30f, {0.10f, 0.75f, 0.78f}});
    const int matWhite = m.AddMaterial({"SeTram_SignWhite",    ColorRGBA::FromSRGB8(240, 244, 244), 0.0f, 0.35f, {0.55f, 0.60f, 0.60f}});

    // Island platform slab (raised 0.55 m for step-free boarding)
    b.AddBox(matPlat, {0.0f, 0.275f, 0.0f}, {34.0f, 0.55f, 7.2f});
    // Yellow safety edges both sides + tactile blister paving rows
    for (int side = -1; side <= 1; side += 2)
    {
        b.AddBox(matPlatB, {0.0f, 0.565f, side * 3.28f}, {34.0f, 0.045f, 0.34f});
        for (int i = 0; i < 17; ++i)
            b.AddBox(matPave, {-16.0f + i * 2.0f, 0.568f, side * 2.55f}, {0.9f, 0.035f, 0.5f});
    }
    // Cantilevered canopy on 4 slim columns (clear span, no obstruction)
    const float colX[4] = {-9.0f, -3.0f, 3.0f, 9.0f};
    for (const float cx : colX)
        b.AddCylinderY(matSteel, {cx, 0.55f, 0.0f}, 0.14f, 0.11f, 2.62f, 10);
    b.AddBox(matRoof, {0.0f, 3.30f, 0.0f}, {22.5f, 0.18f, 5.6f});
    b.AddBox(matSteel,{0.0f, 3.16f, 0.0f}, {22.5f, 0.10f, 0.30f});
    // Back-of-platform full-height glazed windbreak screen
    b.AddBox(matGlass, {0.0f, 1.85f, 2.05f}, {21.0f, 2.15f, 0.10f});
    // Slatted timber bench
    b.AddBox(matBench, {0.0f, 1.02f, 1.55f}, {6.4f, 0.10f, 0.52f});
    for (const float lx : {-2.6f, -0.85f, 0.85f, 2.6f})
        b.AddBox(matSteel, {lx, 0.76f, 1.55f}, {0.12f, 0.44f, 0.44f});
    // Timetable pylon + SETRAM teal roundel sign (emissive for dusk legibility)
    b.AddCylinderY(matSteel, {12.5f, 0.55f, 0.0f}, 0.10f, 0.085f, 3.6f, 10);
    b.AddBox(matSign, {12.5f, 3.65f, 0.0f}, {1.75f, 1.05f, 0.14f});
    b.AddBox(matWhite, {12.5f, 3.82f, -0.085f}, {1.30f, 0.16f, 0.02f});
    b.AddBox(matWhite, {12.5f, 3.48f, -0.085f}, {0.95f, 0.14f, 0.02f});
    b.AddCylinderY(matSteel, {-12.5f, 0.55f, 0.0f}, 0.10f, 0.085f, 3.6f, 10);
    b.AddBox(matSign, {-12.5f, 3.65f, 0.0f}, {1.75f, 1.05f, 0.14f});
    b.AddBox(matWhite, {-12.5f, 3.82f, -0.085f}, {1.30f, 0.16f, 0.02f});
    b.AddBox(matWhite, {-12.5f, 3.48f, -0.085f}, {0.95f, 0.14f, 0.02f});
    return m;
}

// Polyclinique Municipale Bordj El Kiffan — walkable single-storey + mezzanine
// clinic block (hollow, door on -Z): reception desk, 2 exam beds, medicine
// cabinet & waiting chairs. Plaster-white walls, Algerian green cross.
inline SceneModel BuildPolyclinicBordj()
{
    SceneModel m;
    m.name = "PolyclinicBordjElKiffan";
    MeshBuilder b(m);
    const int matWall   = m.AddMaterial({"Clinic_PlasterWhite", ColorRGBA::FromSRGB8(240, 240, 236), 0.0f, 0.62f});
    const int matTrim   = m.AddMaterial({"Clinic_TealTrim",     ColorRGBA::FromSRGB8(0, 120, 120),   0.08f, 0.40f});
    const int matRoof   = m.AddMaterial({"Clinic_RedTileEdge",  ColorRGBA::FromSRGB8(166, 44, 34),   0.0f, 0.66f});
    const int matDark   = m.AddMaterial({"Clinic_BasePlinth",   ColorRGBA::FromSRGB8(84, 84, 88),    0.0f, 0.78f});
    const int matDoor   = m.AddMaterial({"Clinic_DoorGlass",    ColorRGBA::FromSRGB8(22, 44, 58),    0.35f, 0.15f});
    const int matFloor  = m.AddMaterial({"Clinic_FloorTile",    ColorRGBA::FromSRGB8(206, 212, 208), 0.02f, 0.30f});
    const int matCross  = m.AddMaterial({"Clinic_GreenCross",   ColorRGBA::FromSRGB8(16, 168, 80),   0.0f, 0.20f, {0.15f, 1.25f, 0.42f}});
    const int matBed    = m.AddMaterial({"Clinic_BedFrame",     ColorRGBA::FromSRGB8(210, 214, 218), 0.55f, 0.30f});
    const int matSheet  = m.AddMaterial({"Clinic_BedSheet",     ColorRGBA::FromSRGB8(246, 248, 250), 0.0f, 0.85f});
    const int matWood   = m.AddMaterial({"Clinic_CedarWood",    ColorRGBA::FromSRGB8(96, 56, 30),    0.0f, 0.52f});
    const int matSteel  = m.AddMaterial({"Clinic_SteelCab",     ColorRGBA::FromSRGB8(188, 194, 200), 0.72f, 0.34f});

    // --- Shell (hollow): interior hall x in [-3.35, 3.35], z in [-2.35, 2.35], floor y=0.18
    b.AddBox(matFloor, {0.0f, 0.09f, 0.0f}, {6.9f, 0.18f, 4.9f});
    // Back wall (+Z), side walls
    b.AddBox(matWall, {0.0f, 2.35f, 2.425f}, {6.9f, 4.34f, 0.15f});
    b.AddBox(matWall, {-3.375f, 2.35f, 0.0f}, {0.15f, 4.34f, 4.9f});
    b.AddBox(matWall, { 3.375f, 2.35f, 0.0f}, {0.15f, 4.34f, 4.9f});
    // Mezzanine back-of-hall examination rooms band
    b.AddBox(matWall, {0.0f, 4.72f, 0.9f}, {6.9f, 0.76f, 3.1f});
    // Front (-Z): two pillars + sign band, leaving a 4.9 m clear door opening
    for (int side = -1; side <= 1; side += 2)
        b.AddBox(matWall, {side * 3.05f, 2.35f, -2.425f}, {0.80f, 4.34f, 0.15f});
    b.AddBox(matWall, {0.0f, 4.24f, -2.425f}, {5.3f, 0.86f, 0.15f});
    // Teal fascia band + red tile parapet edge
    b.AddBox(matTrim, {0.0f, 3.28f, -2.46f}, {6.94f, 0.34f, 0.06f});
    b.AddBox(matRoof, {0.0f, 5.16f, 0.0f}, {7.05f, 0.30f, 5.05f});
    b.AddBox(matDark, {0.0f, 0.14f, -2.48f}, {6.95f, 0.28f, 0.10f});
    // Glazed door leaves folded open (recessed) + teal door frames
    for (int side = -1; side <= 1; side += 2)
    {
        b.AddBox(matDoor, {side * 2.62f, 1.28f, -2.30f}, {0.72f, 2.18f, 0.06f});
        b.AddBox(matTrim, {side * 1.86f, 1.28f, -2.44f}, {0.14f, 2.36f, 0.10f});
    }
    // Luminous Algerian green cross on the facade sign band (clinic signage)
    b.AddBox(matCross, {0.0f, 4.26f, -2.51f}, {0.30f, 1.14f, 0.05f});
    b.AddBox(matCross, {0.0f, 4.26f, -2.51f}, {1.14f, 0.30f, 0.05f});
    // Exterior wall-mounted AC units + downpipes
    b.AddBox(matSteel, {-2.6f, 4.15f, 2.52f}, {0.85f, 0.55f, 0.30f});
    b.AddBox(matSteel, { 2.2f, 4.15f, 2.52f}, {0.85f, 0.55f, 0.30f});
    b.AddCylinderBetween(matSteel, {-3.30f, 0.2f, 2.52f}, {-3.30f, 4.6f, 2.52f}, 0.055f, 0.055f, 6);
    b.AddCylinderBetween(matSteel, { 3.30f, 0.2f, 2.52f}, { 3.30f, 4.6f, 2.52f}, 0.055f, 0.055f, 6);
    // --- Interior fit-out: reception desk, 2 exam beds, steel medicine cabinet, 4 chairs
    b.AddBox(matWood, {-2.35f, 0.62f, 1.55f}, {1.7f, 0.10f, 0.62f});
    b.AddBox(matWood, {-2.35f, 0.36f, 1.55f}, {1.6f, 0.42f, 0.55f});
    b.AddBox(matSheet,{-2.45f, 0.56f, -0.9f}, {0.92f, 0.14f, 1.95f});
    b.AddBox(matBed,  {-2.45f, 0.40f, -0.9f}, {0.98f, 0.16f, 2.02f});
    b.AddBox(matSheet,{ 1.1f, 0.56f, -1.15f}, {0.92f, 0.14f, 1.95f});
    b.AddBox(matBed,  { 1.1f, 0.40f, -1.15f}, {0.98f, 0.16f, 2.02f});
    b.AddBox(matSteel,{ 3.05f, 1.32f, 2.18f}, {0.52f, 1.9f, 0.42f});
    for (int i = 0; i < 4; ++i)
        b.AddBox(matWood, {-0.9f + i * 0.95f, 0.32f, 0.62f}, {0.42f, 0.09f, 0.42f});
    return m;
}

// Ottoman Bordj (Bordj El Kiffan, 1723) — cylindrical coralline-limestone
// watchtower, crenellated parapet, arched gate, gold crescent finial & flag.
inline SceneModel BuildOttomanBordj1723()
{
    SceneModel m;
    m.name = "OttomanBordj1723";
    MeshBuilder b(m);
    const int matStone  = m.AddMaterial({"Fort_CorallineStone", ColorRGBA::FromSRGB8(206, 186, 152), 0.0f, 0.84f});
    const int matStoneD = m.AddMaterial({"Fort_StoneShadow",    ColorRGBA::FromSRGB8(168, 148, 116), 0.0f, 0.88f});
    const int matDark   = m.AddMaterial({"Fort_GateIron",       ColorRGBA::FromSRGB8(38, 30, 24),    0.45f, 0.62f});
    const int matGold   = m.AddMaterial({"Fort_GoldCrescent",   ColorRGBA::FromSRGB8(212, 175, 55),  0.85f, 0.22f});
    const int matWood   = m.AddMaterial({"Fort_CedarGate",      ColorRGBA::FromSRGB8(88, 50, 26),    0.0f, 0.68f});
    const int matFlagG  = m.AddMaterial({"Fort_FlagGreen",      ColorRGBA::FromSRGB8(0, 98, 51),     0.05f, 0.62f});
    const int matFlagW  = m.AddMaterial({"Fort_FlagWhite",      ColorRGBA::FromSRGB8(240, 240, 236), 0.0f, 0.62f});
    const int matFlagR  = m.AddMaterial({"Fort_FlagRed",        ColorRGBA::FromSRGB8(210, 16, 52),   0.10f, 0.35f, {0.5f, 0.03f, 0.06f}});

    // Main drum: slightly tapered 16-sided bastion, ~13 m tall
    b.AddCylinderY(matStone, {0.0f, 0.0f, 0.0f}, 9.6f, 8.35f, 13.0f, 16);
    b.AddCylinderY(matStoneD,{0.0f, 13.0f, 0.0f}, 8.9f, 8.9f, 1.1f, 16);
    // Shadow-course string lines (Ottoman masonry banding)
    b.AddCylinderY(matStoneD,{0.0f, 4.2f, 0.0f}, 9.25f, 9.25f, 0.28f, 16, false);
    b.AddCylinderY(matStoneD,{0.0f, 8.4f, 0.0f}, 8.75f, 8.75f, 0.28f, 16, false);
    // Crenellated crown: 20 merlons around the rim
    for (int i = 0; i < 20; ++i)
    {
        const float a = (static_cast<float>(i) / 20.0f) * Core::kTwoPi;
        const float mx = std::cos(a) * 8.35f;
        const float mz = std::sin(a) * 8.35f;
        b.AddBox(matStone, {mx, 14.62f, mz}, {1.15f, 0.85f, 0.72f}, -a);
    }
    // Upper lantern drum + crescent finial (Ottoman crescent & star silhouette)
    b.AddCylinderY(matStone, {0.0f, 14.1f, 0.0f}, 3.4f, 3.05f, 3.6f, 12);
    b.AddCylinderY(matGold,  {0.0f, 17.7f, 0.0f}, 0.16f, 0.16f, 1.15f, 8);
    b.AddSphere(matGold, {0.0f, 19.05f, 0.0f}, 0.42f, 0.50f, 0.42f, 8, 12);
    // Arched main gate on the -Z face (dark recess + cedar double doors + arch cap)
    b.AddBox(matDark, {0.0f, 1.62f, -9.02f}, {3.15f, 3.25f, 0.55f});
    b.AddBox(matWood, {-0.78f, 1.34f, -9.28f}, {1.42f, 2.42f, 0.08f});
    b.AddBox(matWood, { 0.78f, 1.34f, -9.28f}, {1.42f, 2.42f, 0.08f});
    b.AddCylinderBetween(matStoneD, {-1.62f, 3.22f, -9.28f}, {1.62f, 3.22f, -9.28f}, 0.34f, 0.34f, 12);
    // Cannon-port embrasures around the main drum (dark slits, two tiers)
    for (int tier = 0; tier < 2; ++tier)
    {
        const float y = 5.6f + tier * 3.4f;
        const float rr = (tier == 0) ? 9.05f : 8.75f;
        for (int i = 0; i < 7; ++i)
        {
            const float a = (static_cast<float>(i) / 7.0f) * Core::kTwoPi + 0.36f + tier * 0.22f;
            const float ex = std::cos(a) * rr;
            const float ez = std::sin(a) * rr;
            b.AddBox(matDark, {ex, y, ez}, {0.62f, 0.95f, 0.30f}, -a);
        }
    }
    // Flag pole + Algerian flag (vertical green-white bicolour + red disc)
    b.AddCylinderY(matDark, {6.4f, 0.0f, 3.2f}, 0.09f, 0.07f, 11.4f, 8);
    b.AddBox(matFlagG, {6.4f, 10.6f, 4.05f}, {0.02f, 1.15f, 0.78f});
    b.AddBox(matFlagW, {6.4f, 10.6f, 4.83f}, {0.02f, 1.15f, 0.78f});
    b.AddBox(matFlagR, {6.4f, 10.6f, 4.44f}, {0.04f, 0.52f, 0.52f});
    return m;
}

// ============================================================================
// v21.0.0 FORZA-GRADE: Parametric Hyper Sport bike builder (R1 / ZX-10R / MT-09)
// 998cc/890cc crossplane monsters — full-fairing superbike or muscular naked.
// Forward = -Z ( Algiers convention ), origin at ground center, wheelbase from spec.
// ============================================================================
inline SceneModel BuildSportBike(const Core::SportBikeSpec& spec)
{
    SceneModel m;
    m.name = spec.id;
    MeshBuilder b(m);
    const bool naked   = spec.isNaked;
    const bool isR1    = (spec.model == Core::SportBikeModel::YamahaYZFR1);
    const bool isZX10R = (spec.model == Core::SportBikeModel::KawasakiZX10R);

    // --- Paint & material palette (names must contain "_Paint" for the engine finish-class shader!) ---
    const int matPaint   = m.AddMaterial({spec.id + "_Paint",      spec.paintColor,  0.62f, 0.16f});
    const int matCarbon  = m.AddMaterial({spec.id + "_Carbon",     ColorRGBA::FromSRGB8(16, 17, 20), 0.35f, 0.32f});
    const int matBlack   = m.AddMaterial({spec.id + "_MatteBlack", ColorRGBA::FromSRGB8(22, 23, 27), 0.08f, 0.58f});
    const int matSeat    = m.AddMaterial({spec.id + "_LeatherSeat",ColorRGBA::FromSRGB8(26, 27, 31), 0.02f, 0.66f});
    const int matEngine  = m.AddMaterial({spec.id + "_Crankcase",  ColorRGBA::FromSRGB8(62, 64, 70), 0.88f, 0.30f});
    const int matFrame   = m.AddMaterial({spec.id + "_AluFrame",   (isR1 ? ColorRGBA::FromSRGB8(150, 158, 168) : (isZX10R ? ColorRGBA::FromSRGB8(34, 36, 40) : ColorRGBA::FromSRGB8(44, 46, 52))), 0.90f, 0.26f});
    const int matRad     = m.AddMaterial({spec.id + "_Radiator",   ColorRGBA::FromSRGB8(18, 19, 22), 0.30f, 0.62f});
    const int matTire    = m.AddMaterial({spec.id + "_Tire",       ColorRGBA::FromSRGB8(18, 19, 23), 0.0f,  0.86f});
    const int matRim     = m.AddMaterial({spec.id + "_RimDark",    ColorRGBA::FromSRGB8(26, 27, 31), 0.82f, 0.22f});
    const int matRimLip  = m.AddMaterial({spec.id + "_MachinedLip",ColorRGBA::FromSRGB8(214, 219, 225), 0.95f, 0.15f});
    const int matDisc    = m.AddMaterial({spec.id + "_BrakeDisc",  ColorRGBA::FromSRGB8(198, 204, 210), 0.92f, 0.21f});
    const int matCaliper = m.AddMaterial({spec.id + "_Caliper",    (isR1 ? ColorRGBA::FromSRGB8(212, 168, 44) : (isZX10R ? ColorRGBA::FromSRGB8(30, 32, 38) : ColorRGBA::FromSRGB8(30, 32, 38))), 0.55f, 0.32f});
    const int matFork    = m.AddMaterial({spec.id + "_ForkUSD",    (isR1 ? ColorRGBA::FromSRGB8(196, 152, 34) : (isZX10R ? ColorRGBA::FromSRGB8(28, 30, 34) : ColorRGBA::FromSRGB8(24, 25, 29))), 0.88f, 0.19f});
    const int matChrome  = m.AddMaterial({spec.id + "_Chrome",     ColorRGBA::FromSRGB8(226, 231, 237), 0.96f, 0.12f});
    const int matGlass   = m.AddMaterial({spec.id + "_Glass",      ColorRGBA::FromSRGB8(22, 28, 38, 255), 0.30f, 0.05f, {0,0,0}, true, false});
    const int matLED     = m.AddMaterial({spec.id + "_HeadlightLED", ColorRGBA::FromSRGB8(238, 250, 255), 0.0f, 0.04f, {1.55f, 1.72f, 1.95f}});
    const int matTail    = m.AddMaterial({spec.id + "_TaillightLED", ColorRGBA::FromSRGB8(252, 20, 26), 0.0f, 0.05f, {1.6f, 0.12f, 0.09f}});
    const int matTFT     = m.AddMaterial({spec.id + "_TFTDash",    ColorRGBA::FromSRGB8(28, 170, 252), 0.0f, 0.07f, {0.25f, 0.82f, 1.3f}});
    const int matPlateY  = m.AddMaterial({"DZ_RearPlateYellow",   ColorRGBA::FromSRGB8(244, 194, 18), 0.08f, 0.32f});
    const int matAccent  = m.AddMaterial({spec.id + "_Accent",     spec.accentColor, 0.45f, 0.30f});

    const float wheelbase = spec.wheelbaseM;
    const float halfWb    = wheelbase * 0.5f;
    const float frontZ    = -halfWb;
    const float rearZ     =  halfWb;
    const float frontR    = spec.frontTireRadiusM;
    const float rearR     = spec.rearTireRadiusM;

    // --- Wheels: forged 5 Y-spoke alloys, machined lips, drilled rotors ---
    auto buildWheel = [&](const Vec3& c, float outerR, float tireW, bool isFront)
    {
        const float rimR = outerR * 0.66f;
        const float minorR = std::max(0.020f, (outerR - rimR) * 0.55f);
        const float majorR = outerR - minorR;
        b.AddTorusX(matTire, c, majorR, std::min(minorR, tireW * 0.52f), 26, 12);
        b.AddCylinderX(matTire, c, outerR * 0.985f, tireW * 0.64f, 26);
        b.AddTorusX(matRimLip, c + Vec3{ tireW * 0.34f, 0.0f, 0.0f}, rimR * 0.97f, 0.012f, 22, 8);
        b.AddTorusX(matRimLip, c + Vec3{-tireW * 0.34f, 0.0f, 0.0f}, rimR * 0.97f, 0.012f, 22, 8);
        b.AddCylinderX(matRim, c, rimR * 0.90f, tireW * 0.60f, 22);
        b.AddCylinderX(matRim, c, rimR * 0.22f, tireW * 0.86f, 14);
        b.AddCylinderX(matChrome, c, rimR * 0.10f, tireW * 1.04f, 10);
        for (int s = 0; s < 5; ++s)
        {
            const float a0 = (static_cast<float>(s) / 5.0f) * Core::kTwoPi;
            for (int v = -1; v <= 1; v += 2)
            {
                const float a1 = a0 + static_cast<float>(v) * 0.26f;
                const Vec3 pIn {0, std::cos(a0) * rimR * 0.22f, std::sin(a0) * rimR * 0.22f};
                const Vec3 pOut{0, std::cos(a1) * rimR * 0.92f, std::sin(a1) * rimR * 0.92f};
                for (int sx = -1; sx <= 1; sx += 2)
                {
                    b.AddCylinderBetween(matRim, c + Vec3{sx * tireW * 0.27f, 0, 0} + pIn,
                                               c + Vec3{sx * tireW * 0.29f, 0, 0} + pOut, 0.011f, 0.008f, 6);
                }
            }
        }
        // Drilled wave rotors (front dual 320/330mm, rear single 220/245mm) + radial calipers
        if (isFront)
        {
            for (int sx = -1; sx <= 1; sx += 2)
            {
                b.AddCylinderX(matDisc, c + Vec3{sx * (tireW * 0.50f), 0, 0}, rimR * 0.76f, 0.008f, 20);
                b.AddCylinderX(matRim,  c + Vec3{sx * (tireW * 0.51f), 0, 0}, rimR * 0.47f, 0.009f, 14);
                b.AddBox(matCaliper,    c + Vec3{sx * (tireW * 0.55f), 0.028f, rimR * 0.56f}, {0.040f, 0.088f, 0.058f}, 0, Core::DegToRad(-16.0f));
            }
        }
        else
        {
            b.AddCylinderX(matDisc, c + Vec3{ tireW * 0.47f, 0, 0}, rimR * 0.74f, 0.009f, 20);
            b.AddBox(matCaliper,    c + Vec3{ tireW * 0.52f, rimR * 0.56f, 0.028f}, {0.040f, 0.070f, 0.072f});
        }
    };
    buildWheel({0, frontR, frontZ}, frontR, 0.115f, true);   // 120-section front
    buildWheel({0, rearR,  rearZ }, rearR,  0.190f, false);  // 180/190-section rear

    // --- Steering head + twin-spar frame ---
    const float steerHeadY = frontR + 0.335f;
    const float steerHeadZ = frontZ + 0.115f;
    // Twin spars (R1 silver alu / ZX-10R black / MT-09 black alu)
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderBetween(matFrame, {s * 0.052f, steerHeadY - 0.02f, steerHeadZ},
                                      {s * 0.062f, 0.62f, rearZ - 0.42f}, 0.052f, 0.062f, 10);
        b.AddCylinderBetween(matFrame, {s * 0.066f, 0.60f, rearZ - 0.40f},
                                      {s * 0.070f, 0.34f, rearZ - 0.05f}, 0.036f, 0.030f, 8);
    }

    // --- Inline-4 / CP3 engine block + crankcase + airbox ---
    b.AddBox(matEngine, {0, 0.335f, frontZ + 0.52f}, {0.24f, 0.20f, 0.42f}, 0, 0.0f);   // engine mass
    b.AddBox(matEngine, {0, 0.245f, frontZ + 0.55f}, {0.28f, 0.09f, 0.30f}, 0, 0.0f);   // crankcase sump
    b.AddBox(matEngine, {0, 0.415f, frontZ + 0.46f}, {0.20f, 0.075f, 0.26f}, 0, 0.0f);  // head cover
    for (int i = 0; i < 4; ++i) // cam covers / throttle trumpets hint (inline-4) — MT-09 gets 3
    {
        const int cyl = naked ? 3 : 4;
        if (i < cyl) b.AddCylinderBetween(matChrome, {0, 0.452f + 0.0f, frontZ + 0.395f + i * 0.050f},
                                          {0, 0.472f, frontZ + 0.395f + i * 0.050f}, 0.020f, 0.016f, 8);
    }
    b.AddBox(matRad, {0, 0.315f, frontZ + 0.155f}, {0.175f, 0.225f, 0.035f}, 0, 0.0f);  // radiator core

    // --- Inverted USD front forks (gold R1 / black ZX-10R / black MT-09) ---
    for (int s = -1; s <= 1; s += 2)
    {
        const float fx = s * 0.098f;
        b.AddCylinderBetween(matFork,   {fx, frontR + 0.185f, frontZ + 0.035f}, {fx, frontR + 0.52f, -frontZ * 0.62f}, 0.023f, 0.024f, 12);
        b.AddCylinderBetween(matChrome, {fx, frontR + 0.02f, frontZ}, {fx, frontR + 0.20f, frontZ + 0.04f}, 0.016f, 0.016f, 10);
        b.AddBox(matBlack, {fx, frontR + 0.15f, frontZ + 0.02f}, {0.042f, 0.21f, 0.078f}, 0, Core::DegToRad(-24.0f));
    }
    // Triple clamp + clip-ons
    b.AddBox(matFork, {0, frontR + 0.485f, -frontZ * 0.60f}, {0.235f, 0.030f, 0.075f}, 0, 0.0f);
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderBetween(matBlack, {s * 0.115f, frontR + 0.485f, -frontZ * 0.60f},
                                      {s * 0.235f, frontR + 0.455f, -frontZ * 0.60f + 0.135f}, 0.013f, 0.013f, 8);
        b.AddCylinderX(matChrome, {s * 0.245f, frontR + 0.452f, -frontZ * 0.60f + 0.145f}, 0.017f, 0.012f, 8); // bar-end weight
    }

    // --- Steering stops / frame head gusset ---
    b.AddCylinderBetween(matFrame, {0, steerHeadY, steerHeadZ}, {0, steerHeadY + 0.085f, steerHeadZ - 0.045f}, 0.035f, 0.030f, 10);

    // --- Fuel tank (sculpted) — R1: sharp knee scoops; ZX-10R: angular; MT-09: big shoulders ---
    if (naked)
    {
        b.AddSphere(matPaint, {0, 0.665f, frontZ + 0.78f}, 0.175f, 0.135f, 0.29f, 12, 18);   // MT-09 tank shoulders
        b.AddSphere(matAccent,{0, 0.655f, frontZ + 0.78f}, 0.182f, 0.045f, 0.245f, 8, 14);   // side fairing plates (belly)
        b.AddSphere(matCarbon,{0, 0.770f, frontZ + 0.66f}, 0.082f, 0.022f, 0.085f, 8, 12);   // tank protector pad
    }
    else
    {
        b.AddSphere(matPaint, {0, 0.645f, frontZ + 0.70f}, 0.155f, 0.115f, 0.26f, 12, 18);   // tank core
        b.AddBox(matPaint,    {0, 0.605f, frontZ + 0.46f}, {0.30f, 0.16f, 0.30f}, 0, 0.0f);  // shoulder line into frame
        b.AddSphere(matCarbon,{0, 0.755f, frontZ + 0.60f}, 0.075f, 0.020f, 0.078f, 8, 12);   // carbon filler cover
    }

    // --- Seat (stepped rider + pillion) ---
    const float seatY = naked ? 0.800f : 0.815f;
    b.AddBox(matSeat, {0, seatY, frontZ + 1.235f}, {0.235f, 0.038f, 0.330f}, 0, Core::DegToRad(1.2f)); // rider saddle
    b.AddBox(matSeat, {0, seatY + 0.040f, frontZ + 1.585f}, {0.195f, 0.030f, 0.230f}, 0, Core::DegToRad(4.0f)); // pillion step

    // --- Swingarm (braced aluminium, right side offset) + chain ---
    b.AddCylinderBetween(matFrame, {0.055f, 0.315f, rearZ - 0.40f}, {0.062f, rearR, rearZ}, 0.042f, 0.034f, 8);
    b.AddCylinderBetween(matFrame, {-0.055f, 0.315f, rearZ - 0.40f}, {-0.062f, rearR, rearZ}, 0.042f, 0.034f, 8);
    b.AddTorusX(matRim, {0.062f, rearR, rearZ}, 0.055f, 0.012f, 12, 6);   // rear sprocket
    b.AddCylinderBetween(matBlack, {0.075f, rearR + 0.005f, rearZ}, {0.078f, 0.345f, rearZ - 0.42f}, 0.008f, 0.008f, 6); // chain run

    // --- Exhaust: R1 4-into-2 short titanium can right; ZX-10R under-belly + can; MT-09 side can ---
    if (isZX10R)
    {
        b.AddBox(matCarbon, {0, 0.135f, frontZ + 0.62f}, {0.185f, 0.075f, 0.46f}, 0, 0.0f);   // belly collector
        b.AddCylinderBetween(matChrome, {0.155f, 0.155f, frontZ + 0.60f}, {0.155f, 0.300f, rearZ - 0.26f}, 0.030f, 0.034f, 10);
        b.AddCylinderBetween(matChrome, {0.155f, 0.300f, rearZ - 0.26f}, {0.155f, 0.335f, rearZ - 0.10f}, 0.040f, 0.044f, 12);
    }
    else if (naked)
    {
        b.AddCylinderBetween(matEngine, {0, 0.195f, frontZ + 0.52f}, {0.10f, 0.185f, frontZ + 0.90f}, 0.048f, 0.044f, 10);
        b.AddCylinderBetween(matChrome, {0.115f, 0.185f, frontZ + 0.88f}, {0.175f, 0.235f, rearZ - 0.42f}, 0.038f, 0.046f, 12);
    }
    else // R1
    {
        b.AddCylinderBetween(matChrome, {0.0f, 0.150f, frontZ + 0.50f}, {0.0f, 0.150f, frontZ + 0.82f}, 0.046f, 0.043f, 10);
        b.AddCylinderBetween(matChrome, {0.075f, 0.175f, frontZ + 0.80f}, {0.135f, 0.255f, rearZ - 0.30f}, 0.032f, 0.038f, 10);
        b.AddCylinderBetween(matCarbon, {0.135f, 0.255f, rearZ - 0.30f}, {0.145f, 0.295f, rearZ - 0.13f}, 0.042f, 0.047f, 12);
    }

    // --- Radiator + oil cooler guards ---
    b.AddBox(matBlack, {0, 0.315f, frontZ + 0.128f}, {0.19f, 0.20f, 0.02f}, 0, 0.0f);

    if (!naked)
    {
        // --- Full aero bodywork: nose cone + side fairings + belly pan (SmoothLoft rings) ---
        auto noseRing = [&](float z, float yOff, float w, float hTop, float hBot)
        {
            std::vector<Vec3> rg;
            constexpr int S = 10;
            rg.reserve(S);
            for (int i = 0; i < S; ++i)
            {
                const float a = (static_cast<float>(i) / S) * Core::kTwoPi;
                const float cx = std::sin(a) * w * (std::cos(a) > 0.0f ? 1.0f : 0.82f);
                const float cy = yOff + std::cos(a) * (std::cos(a) > 0.0f ? hTop : hBot);
                rg.push_back({cx, cy, z});
            }
            return rg;
        };
        const float noseZ = frontZ - 0.045f;
        std::vector<std::vector<Vec3>> rings = {
            noseRing(noseZ,        0.545f, 0.030f, 0.055f, 0.075f),
            noseRing(noseZ + 0.09f,0.560f, 0.085f, 0.095f, 0.110f),
            noseRing(noseZ + 0.20f,0.575f, 0.135f, 0.125f, 0.135f),
            noseRing(noseZ + 0.33f,0.590f, 0.165f, 0.150f, 0.150f),
            noseRing(noseZ + 0.48f,0.600f, 0.175f, 0.170f, 0.160f),
        };
        b.AddSmoothLoft(matPaint, rings, true);
        // Side fairing sweeps (knee scoops)
        for (int s = -1; s <= 1; s += 2)
        {
            b.AddBox(matPaint, {s * 0.155f, 0.470f, frontZ + 0.50f}, {0.085f, 0.235f, 0.62f}, 0, Core::DegToRad(4.0f), s * Core::DegToRad(-7.0f));
            b.AddBox(matPaint, {s * 0.150f, 0.330f, frontZ + 0.62f}, {0.075f, 0.115f, 0.55f}, 0, Core::DegToRad(-2.0f), s * Core::DegToRad(-5.0f)); // belly sweep
            // Aero winglets (R1 & ZX-10R signature devices!)
            if (isR1 || isZX10R)
            {
                const Vec3 wl{s * 0.205f, 0.630f, noseZ + 0.165f};
                b.AddBox(matCarbon, wl, {0.030f, 0.022f, 0.135f}, s * Core::DegToRad(-19.0f), Core::DegToRad(6.0f));
                b.AddBox(matCarbon, wl + Vec3{s * 0.028f, 0.035f, 0.012f}, {0.026f, 0.016f, 0.115f}, s * Core::DegToRad(-19.0f), Core::DegToRad(10.0f));
            }
        }
        b.AddBox(matCarbon, {0, 0.215f, frontZ + 0.58f}, {0.235f, 0.055f, 0.66f}, 0, 0.0f); // belly pan
        // Nose air intake (ram-air mouth)
        b.AddBox(matBlack, {0, 0.520f, noseZ + 0.012f}, {0.075f, 0.055f, 0.03f}, 0, 0.0f);
        // Windscreen bubble
        b.AddBox(matGlass, {0, 0.775f, noseZ + 0.345f}, {0.155f, 0.115f, 0.028f}, 0, Core::DegToRad(-26.0f));
        // Tail unit + upswept rear cowl
        b.AddFrustumBox(matPaint, {0, seatY + 0.024f, frontZ + 1.70f}, 0.190f, 0.30f,
                        {0, seatY + 0.085f, frontZ + 1.78f}, 0.115f, 0.17f);
        b.AddBox(matPaint, {0, seatY + 0.020f, frontZ + 1.865f}, {0.105f, 0.045f, 0.075f}, 0, Core::DegToRad(11.0f)); // tail tip
        // Headlights: R1 = twin projector "angry eyes"; ZX-10R = dual L-shaped DRL strips
        if (isR1)
        {
            for (int s = -1; s <= 1; s += 2)
            {
                b.AddBox(matLED, {s * 0.072f, 0.615f, noseZ + 0.025f}, {0.052f, 0.018f, 0.022f}, s * Core::DegToRad(-14.0f), Core::DegToRad(-9.0f));
            }
        }
        else // ZX-10R
        {
            for (int s = -1; s <= 1; s += 2)
            {
                b.AddBox(matLED, {s * 0.066f, 0.640f, noseZ + 0.028f}, {0.036f, 0.034f, 0.020f}, s * Core::DegToRad(-21.0f));
                b.AddBox(matLED, {s * 0.095f, 0.585f, noseZ + 0.028f}, {0.020f, 0.052f, 0.018f}, s * Core::DegToRad(-21.0f));
            }
        }
    }
    else
    {
        // --- Naked (MT-09): round LED projector + minimal cowl + trellis accents ---
        b.AddCylinderX(matBlack, {0, 0.640f, frontZ + 0.115f}, 0.030f, 0.055f, 12);
        b.AddSphere(matLED, {0, 0.640f, frontZ + 0.082f}, 0.052f, 0.042f, 0.028f, 8, 12);    // round LED eye
        b.AddSphere(matBlack,{0, 0.698f, frontZ + 0.135f}, 0.075f, 0.020f, 0.055f, 6, 10);  // glare hood
        for (int s = -1; s <= 1; s += 2)
        {
            // Exposed trellis frame accents (MT-09 signature-ish alu twin-spar already present)
            b.AddBox(matAccent, {s * 0.088f, 0.490f, frontZ + 0.52f}, {0.028f, 0.20f, 0.40f}, 0, Core::DegToRad(3.0f), s * Core::DegToRad(-4.0f));
        }
        // Compact belly tray
        b.AddBox(matCarbon, {0, 0.225f, frontZ + 0.55f}, {0.225f, 0.045f, 0.52f}, 0, 0.0f);
        // Short tail tidy
        b.AddFrustumBox(matPaint, {0, seatY + 0.024f, frontZ + 1.66f}, 0.175f, 0.24f,
                        {0, seatY + 0.070f, frontZ + 1.74f}, 0.100f, 0.135f);
        b.AddBox(matPaint, {0, seatY + 0.045f, frontZ + 1.80f}, {0.088f, 0.032f, 0.062f}, 0, Core::DegToRad(9.0f));
        // Riser bar (MT-09 upright ergonomics) instead of clip-ons
        for (int s = -1; s <= 1; s += 2)
        {
            b.AddCylinderBetween(matBlack, {s * 0.095f, frontR + 0.49f, -frontZ * 0.60f}, {s * 0.135f, frontR + 0.575f, -frontZ * 0.60f + 0.02f}, 0.012f, 0.012f, 8);
        }
        b.AddCylinderBetween(matBlack, {-0.145f, frontR + 0.585f, -frontZ * 0.60f + 0.03f}, {0.145f, frontR + 0.585f, -frontZ * 0.60f + 0.03f}, 0.012f, 0.012f, 8);
    }

    // --- LED tail light (all variants) ---
    b.AddBox(matTail, {0, seatY + 0.015f, frontZ + (naked ? 1.835f : 1.905f)}, {0.068f, 0.016f, 0.018f}, 0, 0.0f);

    // --- TFT dash (angled, always on) ---
    b.AddBox(matTFT, {0, frontR + 0.435f, -frontZ * 0.60f + 0.052f}, {0.075f, 0.042f, 0.012f}, 0, Core::DegToRad(-32.0f));

    // --- Mirrors (stalk + head) ---
    if (!naked)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            b.AddCylinderBetween(matBlack, {s * 0.145f, frontR + 0.475f, -frontZ * 0.60f + 0.03f},
                                          {s * 0.205f, frontR + 0.565f, -frontZ * 0.60f + 0.085f}, 0.006f, 0.007f, 6);
            b.AddBox(matBlack, {s * 0.215f, frontR + 0.575f, -frontZ * 0.60f + 0.095f}, {0.055f, 0.028f, 0.018f});
        }
    }

    // --- Front fender hugging the tire arc (painted!) ---
    for (int k = 0; k < 4; ++k)
    {
        const float ang = Core::DegToRad(-48.0f + static_cast<float>(k) * 26.0f);
        const Vec3 fp{0, frontR + std::cos(ang) * 0.285f, frontZ + std::sin(ang) * 0.285f};
        b.AddBox(matPaint, fp, {0.145f, 0.020f, 0.125f}, 0, -ang);
    }

    // --- Rear Hugger / chain guard ---
    b.AddBox(matBlack, {0.06f, rearR + 0.155f, rearZ - 0.22f}, {0.075f, 0.015f, 0.30f}, 0, Core::DegToRad(-8.0f));

    // --- Radiator side shrouds / frame sliders (superbike) ---
    if (!naked)
    {
        for (int s = -1; s <= 1; s += 2)
        {
            b.AddCylinderX(matCarbon, {s * 0.145f, 0.435f, frontZ + 0.42f}, 0.022f, 0.030f, 10); // frame slider puck
        }
    }

    // --- Algerian 2023 rear plate (class 9 motorcycle) ---
    b.AddBox(matPlateY, {0, seatY - 0.055f, frontZ + (naked ? 1.870f : 1.940f)}, {0.105f, 0.075f, 0.008f}, 0, Core::DegToRad(8.0f));

    return m;
}

} // namespace ElBahdja::AssetForge
