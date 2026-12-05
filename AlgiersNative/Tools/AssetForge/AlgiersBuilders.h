#pragma once

#include "MeshBuilder.h"
#include "AlgiersWorldData.h"
#include "VehicleSpecs.h"
#include <cmath>
#include <vector>

namespace ElBahdja::AssetForge
{

// ============================================================================
// 1. MAQAM ECHAHID (مقام الشهيد) — Exact 92m Algiers Landmark (1982)
//    3 soaring curved concrete palm leaves joining at 47m, central Islamic
//    turret (10m dia x 7.6m tall) at 14m + 6m dome, eternal flame sanctuary,
//    3 Marian Konieczny bronze soldier statues & stepped octagonal plaza.
// ============================================================================
inline SceneModel BuildMaqamEchahid()
{
    SceneModel m;
    m.name = "MaqamEchahid";
    MeshBuilder b(m);

    const int matConcrete     = m.AddMaterial({"Maqam_WarmConcrete",    ColorRGBA::FromSRGB8(232, 222, 198), 0.0f, 0.72f});
    const int matConcreteRib  = m.AddMaterial({"Maqam_ConcreteFlute",   ColorRGBA::FromSRGB8(208, 196, 170), 0.0f, 0.78f});
    const int matPlazaMarble  = m.AddMaterial({"Plaza_CreamMarble",     ColorRGBA::FromSRGB8(242, 236, 222), 0.0f, 0.42f});
    const int matPlazaBorder  = m.AddMaterial({"Plaza_OchreGranite",    ColorRGBA::FromSRGB8(186, 160, 124), 0.0f, 0.55f});
    const int matTurretStone  = m.AddMaterial({"Turret_CarvedLimestone",ColorRGBA::FromSRGB8(244, 236, 214), 0.0f, 0.58f});
    const int matZelligeTurq  = m.AddMaterial({"Turret_ZelligeTeal",    ColorRGBA::FromSRGB8(10, 146, 152),  0.1f, 0.25f});
    const int matBronze       = m.AddMaterial({"Statue_AgedBronze",     ColorRGBA::FromSRGB8(74, 62, 46),    0.82f, 0.36f});
    const int matGoldBrass    = m.AddMaterial({"Finial_PolishedBrass",  ColorRGBA::FromSRGB8(224, 182, 54),  0.94f, 0.18f});
    const int matFlame        = m.AddMaterial({"EternalFlame_Emissive", ColorRGBA::FromSRGB8(255, 138, 22),  0.0f, 0.10f, {1.0f, 0.42f, 0.05f}});
    const int matDarkRecess   = m.AddMaterial({"Arch_DarkRecess",       ColorRGBA::FromSRGB8(38, 42, 50),    0.0f, 0.90f});

    // Multi-tiered grand octagonal Riadh El Feth esplanade steps
    b.AddCylinderY(matPlazaBorder, {0, -0.6f, 0}, 35.0f, 34.4f, 0.6f, 12);
    b.AddCylinderY(matPlazaMarble, {0,  0.0f, 0}, 31.5f, 30.8f, 0.55f, 12);
    b.AddCylinderY(matPlazaBorder, {0,  0.55f, 0}, 27.5f, 26.9f, 0.50f, 12);
    b.AddCylinderY(matPlazaMarble, {0,  1.05f, 0}, 24.5f, 24.5f, 0.35f, 24);

    // Central Eternal Flame sanctuary basin (underneath the vault of the 3 palms)
    b.AddCylinderY(matPlazaBorder, {0, 1.40f, 0}, 5.6f, 5.2f, 0.55f, 24);
    b.AddCylinderY(matGoldBrass,   {0, 1.95f, 0}, 3.1f, 2.6f, 0.45f, 24);
    b.AddCylinderY(matBronze,      {0, 2.40f, 0}, 1.4f, 1.1f, 0.65f, 16);
    // Stylized sculpted eternal flame tongues
    b.AddCylinderY(matFlame, {0, 3.0f, 0}, 0.85f, 0.04f, 2.6f, 12);
    b.AddCylinderY(matFlame, {0.32f, 3.0f, 0.15f}, 0.42f, 0.02f, 1.8f, 10);
    b.AddCylinderY(matFlame, {-0.28f, 3.0f, -0.22f}, 0.38f, 0.02f, 1.65f, 10);

    // Three monumental curving reinforced-concrete palm leaves (height = 92.0 m, join near 47.0 m)
    constexpr int numFins = 3;
    constexpr int stacks  = 34;
    for (int f = 0; f < numFins; ++f)
    {
        const float angle = Core::DegToRad(f * 120.0f - 90.0f);
        const float ca = std::cos(angle);
        const float sa = std::sin(angle);
        const Vec3 radDir{ca, 0.0f, sa};
        const Vec3 tanDir{-sa, 0.0f, ca};

        std::vector<std::vector<Vec3>> rings;
        std::vector<std::vector<Vec3>> innerRibRings;
        rings.reserve(stacks + 1);
        innerRibRings.reserve(stacks + 1);

        for (int s = 0; s <= stacks; ++s)
        {
            const float t = static_cast<float>(s) / stacks; // 0 = ground, 1 = 92m apex
            const float y = 1.1f + t * (92.0f - 1.1f);

            // Real architectural curvature: starts wide out at r=21m, sweeps gracefully inward to r=5.4m at y=47m (t=0.51),
            // rises tightly paired upward while slightly flaring the outer spine to iconic tapered palm tips at 92m!
            float outerR = 0.0f;
            float innerR = 0.0f;
            if (t <= 0.52f)
            {
                const float u = t / 0.52f;
                const float curve = std::pow(1.0f - u, 1.85f);
                outerR = 7.4f + 16.5f * curve;
                innerR = 2.6f + 10.2f * std::pow(1.0f - u, 2.05f);
            }
            else
            {
                const float u = (t - 0.52f) / 0.48f;
                outerR = Core::Lerp(7.4f, 4.1f, std::pow(u, 0.85f)) + 0.55f * std::sin(u * Core::kPi);
                innerR = Core::Lerp(2.6f, 1.85f, u);
            }

            // Slightly thicker sculptural tapered blade width near base, crisp sword-edge profile upward
            const float halfThickOuter = Core::Lerp(1.65f, 0.48f, std::pow(t, 0.72f));
            const float halfThickMid   = Core::Lerp(2.25f, 0.78f, std::pow(t, 0.75f));
            const float halfThickInner = Core::Lerp(1.30f, 0.40f, t);
            const float midR = Core::Lerp(innerR, outerR, 0.46f);

            // Subtle slanted crown notch at top tip of each palm leaf
            const float tipDrop = (t > 0.92f) ? (t - 0.92f) * 32.0f : 0.0f;

            std::vector<Vec3> ring = {
                radDir * innerR + tanDir * (-halfThickInner) + Vec3{0, y, 0},
                radDir * midR   + tanDir * (-halfThickMid)   + Vec3{0, y - tipDrop * 0.2f, 0},
                radDir * outerR + tanDir * (-halfThickOuter) + Vec3{0, y - tipDrop, 0},
                radDir * outerR + tanDir * ( halfThickOuter) + Vec3{0, y - tipDrop, 0},
                radDir * midR   + tanDir * ( halfThickMid)   + Vec3{0, y - tipDrop * 0.2f, 0},
                radDir * innerR + tanDir * ( halfThickInner) + Vec3{0, y, 0},
            };
            rings.push_back(std::move(ring));

            // Vertical recessed flute accent rib running along spine
            const float ribOut = outerR + 0.28f;
            const float ribIn  = midR;
            const float rt     = halfThickOuter * 0.36f;
            innerRibRings.push_back({
                radDir * ribIn  + tanDir * (-rt) + Vec3{0, y, 0},
                radDir * ribOut + tanDir * (-rt) + Vec3{0, y - tipDrop, 0},
                radDir * ribOut + tanDir * ( rt) + Vec3{0, y - tipDrop, 0},
                radDir * ribIn  + tanDir * ( rt) + Vec3{0, y, 0},
            });
        }
        b.AddClosedLoft(matConcrete, rings, true);
        b.AddClosedLoft(matConcreteRib, innerRibRings, true);

        // Heroic stylized 6m bronze soldier statue & granite pedestal at the edge of each palm leaf (Marian Konieczny)
        const Vec3 baseP = radDir * 21.8f;
        b.AddBox(matPlazaBorder, baseP + Vec3{0, 2.3f, 0}, {3.6f, 2.6f, 3.6f}, -angle);
        // Sculpted heroic bronze figure (legs, torso, cape/cloak, rifle diagonal, head/helmet)
        b.AddBox(matBronze, baseP + Vec3{0, 5.1f, 0}, {1.35f, 3.0f, 1.05f}, -angle);
        b.AddBox(matBronze, baseP + Vec3{0, 7.3f, 0}, {1.65f, 2.2f, 1.15f}, -angle);
        b.AddSphere(matBronze, baseP + Vec3{0, 8.95f, 0}, 0.48f, 0.56f, 0.48f, 8, 12);
        b.AddCylinderBetween(matBronze,
            baseP + Vec3{0, 5.6f, 0} + tanDir * 0.8f,
            baseP + Vec3{0, 9.6f, 0} + tanDir * 0.3f + radDir * 0.65f, 0.14f, 0.10f, 8);
    }

    // Central suspended Islamic-style Turret crown (at y=47m junction + iconic 10m dia x 7.6m tall + 6m dome)
    // Positioned faithfully between the 3 joining fins right where viewers recognize the central cupola spire
    const float turretBaseY = 46.5f;
    b.AddCylinderY(matConcreteRib, {0, turretBaseY - 3.5f, 0}, 3.6f, 5.1f, 3.5f, 12);
    b.AddCylinderY(matTurretStone, {0, turretBaseY, 0}, 5.0f, 5.0f, 7.6f, 12);
    b.AddCylinderY(matZelligeTurq, {0, turretBaseY + 6.4f, 0}, 5.15f, 5.15f, 1.15f, 12);

    // 12 recessed Moorish turret arches around the lantern drum
    for (int a = 0; a < 12; ++a)
    {
        const float ang = (static_cast<float>(a) / 12.0f) * Core::kTwoPi;
        const Vec3 p{std::cos(ang) * 4.92f, turretBaseY + 3.4f, std::sin(ang) * 4.92f};
        b.AddBox(matDarkRecess, p, {0.45f, 3.8f, 1.15f}, -ang);
    }

    // Ribbed Islamic dome (6m tall) + central bronze/brass crescent spire rising near the apex
    b.AddRibbedDome(matTurretStone, {0, turretBaseY + 7.6f, 0}, 4.85f, 6.4f, 12, 10);
    b.AddCylinderY(matGoldBrass, {0, turretBaseY + 13.8f, 0}, 0.28f, 0.12f, 24.0f, 10);
    b.AddSphere(matGoldBrass, {0, turretBaseY + 18.0f, 0}, 0.72f, 0.72f, 0.72f, 8, 12);
    b.AddSphere(matGoldBrass, {0, turretBaseY + 21.0f, 0}, 0.55f, 0.55f, 0.55f, 8, 12);
    b.AddSphere(matGoldBrass, {0, turretBaseY + 23.4f, 0}, 0.42f, 0.42f, 0.42f, 8, 12);

    return m;
}

// ============================================================================
// 2. ALGIERS NEIGHBORHOOD MAGHREBI MOSQUE (مسجد جزائري أصيل بمئذنة مربعة وقبة)
// ============================================================================
inline SceneModel BuildAlgiersMosque()
{
    SceneModel m;
    m.name = "AlgiersMosque";
    MeshBuilder b(m);

    const int matWhite   = m.AddMaterial({"Mosque_Whitewash",    ColorRGBA::FromSRGB8(248, 246, 240), 0.0f, 0.65f});
    const int matCream   = m.AddMaterial({"Mosque_Limestone",    ColorRGBA::FromSRGB8(236, 224, 196), 0.0f, 0.68f});
    const int matZellige = m.AddMaterial({"Mosque_ZelligeTeal",  ColorRGBA::FromSRGB8(12, 152, 156),  0.12f, 0.22f});
    const int matEmerald = m.AddMaterial({"Mosque_TileEmerald",  ColorRGBA::FromSRGB8(10, 128, 72),   0.10f, 0.24f});
    const int matCobalt  = m.AddMaterial({"Mosque_TileCobalt",   ColorRGBA::FromSRGB8(18, 86, 198),   0.12f, 0.24f});
    const int matBrass   = m.AddMaterial({"Mosque_JamurBrass",   ColorRGBA::FromSRGB8(232, 188, 48),  0.94f, 0.18f});
    const int matWood    = m.AddMaterial({"Mosque_CedarDoor",    ColorRGBA::FromSRGB8(116, 68, 34),   0.05f, 0.58f});
    const int matRecess  = m.AddMaterial({"Mosque_ArchShadow",   ColorRGBA::FromSRGB8(32, 40, 52),    0.0f, 0.92f});

    // Raised marble plinth + 4 front entrance steps
    b.AddBox(matCream, {0, 0.4f, 0}, {22.0f, 0.8f, 20.0f});
    for (int s = 0; s < 4; ++s)
    {
        b.AddBox(matCream, {0, 0.1f + s * 0.2f, 10.6f - s * 0.35f}, {9.0f, 0.2f, 0.45f});
    }

    // Main prayer hall volume
    b.AddBox(matWhite, {0, 5.2f, -1.0f}, {20.4f, 8.8f, 16.5f});
    // Zellige geometric frieze band wrapping the upper facade
    b.AddBox(matZellige, {0, 8.85f, -1.0f}, {20.65f, 0.95f, 16.75f});
    b.AddBox(matEmerald, {0, 9.48f, -1.0f}, {20.72f, 0.28f, 16.82f});

    // Stepped Maghrebi merlon battlements (shurfat) along roofline
    for (int i = -9; i <= 9; ++i)
    {
        b.AddBox(matWhite, {i * 1.05f, 10.05f,  7.1f}, {0.62f, 0.85f, 0.38f});
        b.AddBox(matWhite, {i * 1.05f, 10.05f, -9.1f}, {0.62f, 0.85f, 0.38f});
    }
    for (int i = -7; i <= 7; ++i)
    {
        b.AddBox(matWhite, {-10.1f, 10.05f, -1.0f + i * 1.05f}, {0.38f, 0.85f, 0.62f});
        b.AddBox(matWhite, { 10.1f, 10.05f, -1.0f + i * 1.05f}, {0.38f, 0.85f, 0.62f});
    }

    // Front horseshoe-arched Riwaq portico & carved cedar entrance door
    b.AddBox(matWhite, {0, 4.9f, 8.2f}, {11.6f, 1.4f, 2.4f});
    b.AddBox(matCobalt, {0, 5.5f, 9.42f}, {11.2f, 0.45f, 0.14f});
    for (int c = -2; c <= 2; ++c)
    {
        const float cx = c * 2.65f;
        b.AddCylinderY(matCream, {cx, 0.8f, 9.1f}, 0.28f, 0.25f, 3.6f, 12);
        b.AddBox(matCream, {cx, 4.45f, 9.1f}, {0.66f, 0.36f, 0.66f}); // Capital
    }
    b.AddBox(matWood, {0, 2.75f, 7.28f}, {3.1f, 3.9f, 0.22f});
    b.AddSphere(matBrass, {-0.45f, 2.6f, 7.42f}, 0.14f, 0.14f, 0.08f, 6, 8);
    b.AddSphere(matBrass, { 0.45f, 2.6f, 7.42f}, 0.14f, 0.14f, 0.08f, 6, 8);

    // Side recessed arched windows
    for (int w = -2; w <= 2; ++w)
    {
        const float wz = -1.0f + w * 2.8f;
        b.AddBox(matRecess, {-10.22f, 5.1f, wz}, {0.18f, 2.4f, 1.05f});
        b.AddBox(matRecess, { 10.22f, 5.1f, wz}, {0.18f, 2.4f, 1.05f});
        b.AddBox(matZellige, {-10.20f, 6.45f, wz}, {0.22f, 0.38f, 1.32f});
        b.AddBox(matZellige, { 10.20f, 6.45f, wz}, {0.22f, 0.38f, 1.32f});
    }

    // Grand central octagonal drum & ribbed emerald-trimmed dome + brass crescent finial
    b.AddCylinderY(matWhite,   {0, 9.6f, -1.0f}, 6.1f, 6.1f, 2.1f, 8);
    b.AddCylinderY(matZellige, {0, 11.4f, -1.0f}, 6.22f, 6.22f, 0.55f, 8);
    b.AddRibbedDome(matEmerald, {0, 11.8f, -1.0f}, 5.85f, 5.6f, 16, 12);
    b.AddCylinderY(matBrass, {0, 17.3f, -1.0f}, 0.11f, 0.06f, 2.9f, 8);
    b.AddSphere(matBrass, {0, 18.2f, -1.0f}, 0.36f, 0.34f, 0.36f, 8, 10);
    b.AddSphere(matBrass, {0, 18.9f, -1.0f}, 0.25f, 0.24f, 0.25f, 8, 10);
    b.AddTorusX(matBrass, {0, 19.9f, -1.0f}, 0.45f, 0.08f, 14, 6);

    // 4 small flanking corner white domes
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sz = -1; sz <= 1; sz += 2)
        {
            const Vec3 dc{sx * 7.2f, 9.6f, -1.0f + sz * 5.6f};
            b.AddCylinderY(matWhite, dc, 2.1f, 2.1f, 0.8f, 8);
            b.AddRibbedDome(matWhite, dc + Vec3{0, 0.8f, 0}, 2.0f, 1.9f, 10, 8);
            b.AddCylinderY(matBrass, dc + Vec3{0, 2.7f, 0}, 0.05f, 0.03f, 0.9f, 6);
        }
    }

    // Iconic tall SQUARE Maghrebi Minaret (33m total height) with sebka panel relief, zellige crown, lantern & jamur!
    const Vec3 mPos{8.4f, 0.8f, 6.8f};
    b.AddBox(matWhite,   mPos + Vec3{0, 11.2f, 0}, {4.4f, 22.4f, 4.4f});
    b.AddBox(matCream,   mPos + Vec3{0, 11.0f, 0}, {4.52f, 13.5f, 3.1f}); // Decorative carved sebka recess panels
    b.AddBox(matCream,   mPos + Vec3{0, 11.0f, 0}, {3.1f, 13.5f, 4.52f});
    b.AddBox(matZellige, mPos + Vec3{0, 20.6f, 0}, {4.65f, 2.1f, 4.65f});
    b.AddBox(matCobalt,  mPos + Vec3{0, 21.85f, 0},{4.78f, 0.55f, 4.78f});
    // Blind twin horseshoe windows on all 4 minaret sides
    for (int side = 0; side < 4; ++side)
    {
        const float ang = side * Core::kHalfPi;
        const Vec3 dir{std::sin(ang), 0, std::cos(ang)};
        const Vec3 tan{std::cos(ang), 0, -std::sin(ang)};
        b.AddBox(matRecess, mPos + Vec3{0, 14.5f, 0} + dir * 2.28f - tan * 0.55f, {0.65f, 1.9f, 0.16f}, ang);
        b.AddBox(matRecess, mPos + Vec3{0, 14.5f, 0} + dir * 2.28f + tan * 0.55f, {0.65f, 1.9f, 0.16f}, ang);
    }
    // Minaret gallery parapet & merlons
    b.AddBox(matWhite, mPos + Vec3{0, 22.9f, 0}, {5.1f, 1.3f, 5.1f});
    // Upper square lantern (jawsaq) + green ribbed cupola + 3-sphere brass Jamur finial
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

    const int matStone  = m.AddMaterial({"Ketch_WarmStone",   ColorRGBA::FromSRGB8(244, 234, 210), 0.0f, 0.62f});
    const int matWhite  = m.AddMaterial({"Ketch_WhiteStucco", ColorRGBA::FromSRGB8(250, 248, 242), 0.0f, 0.66f});
    const int matMarble = m.AddMaterial({"Ketch_BlackMarble", ColorRGBA::FromSRGB8(46, 52, 60),    0.15f, 0.22f});
    const int matTile   = m.AddMaterial({"Ketch_Turquoise",   ColorRGBA::FromSRGB8(16, 142, 162),  0.12f, 0.24f});
    const int matBrass  = m.AddMaterial({"Ketch_GoldBrass",   ColorRGBA::FromSRGB8(230, 186, 50),  0.94f, 0.18f});
    const int matDark   = m.AddMaterial({"Ketch_ArchRecess",  ColorRGBA::FromSRGB8(34, 38, 46),    0.0f, 0.90f});

    // Vaulted terrace substructure compensating for Casbah slope
    b.AddBox(matStone, {0, 1.9f, 0}, {24.0f, 3.8f, 26.0f});

    // Exact 23-step monumental Ketchaoua entrance staircase
    for (int s = 0; s < 23; ++s)
    {
        const float y = (s + 0.5f) * (3.8f / 23.0f);
        const float z = 13.0f + (22 - s) * 0.34f;
        b.AddBox(matStone, {0, y, z}, {10.4f, 3.8f / 23.0f + 0.02f, 0.38f});
    }

    // Main nave basilical hall
    b.AddBox(matWhite, {0, 10.2f, -1.5f}, {22.0f, 12.8f, 22.0f});
    b.AddBox(matTile,  {0, 15.6f, -1.5f}, {22.3f, 0.85f, 22.3f});

    // 4 iconic black-veined marble portico columns at entrance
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

    // Twin symmetrical octagonal minarets (Mamluk/Moorish fusion!)
    for (int side = -1; side <= 1; side += 2)
    {
        const Vec3 mp{side * 8.4f, 3.8f, 9.2f};
        b.AddBox(matStone, mp + Vec3{0, 6.5f, 0}, {5.0f, 13.0f, 5.0f});
        b.AddCylinderY(matWhite, mp + Vec3{0, 13.0f, 0}, 2.45f, 2.35f, 11.0f, 8);
        b.AddCylinderY(matTile,  mp + Vec3{0, 22.8f, 0}, 2.58f, 2.58f, 1.1f, 8);
        b.AddCylinderY(matStone, mp + Vec3{0, 24.0f, 0}, 2.95f, 2.95f, 1.0f, 8); // Balcony
        b.AddCylinderY(matWhite, mp + Vec3{0, 25.0f, 0}, 1.75f, 1.65f, 5.2f, 8);
        b.AddRibbedDome(matStone, mp + Vec3{0, 30.2f, 0}, 1.70f, 2.9f, 8, 8);
        b.AddCylinderY(matBrass, mp + Vec3{0, 33.1f, 0}, 0.09f, 0.04f, 3.4f, 8);
        b.AddSphere(matBrass, mp + Vec3{0, 34.4f, 0}, 0.34f, 0.34f, 0.34f, 6, 8);
    }

    // Central grand octagonal dome
    b.AddCylinderY(matStone, {0, 16.6f, -2.5f}, 6.8f, 6.8f, 3.2f, 8);
    b.AddRibbedDome(matWhite, {0, 19.8f, -2.5f}, 6.6f, 7.2f, 16, 12);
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

    const int matTravertine = m.AddMaterial({"Djamaa_Travertine",  ColorRGBA::FromSRGB8(236, 224, 196), 0.0f, 0.62f});
    const int matDuctal     = m.AddMaterial({"Djamaa_Mashrabiya",  ColorRGBA::FromSRGB8(248, 245, 238), 0.0f, 0.54f});
    const int matGlass      = m.AddMaterial({"Djamaa_SummitGlass", ColorRGBA::FromSRGB8(48, 166, 226),  0.25f, 0.08f, {0.06f, 0.25f, 0.38f}});
    const int matGold       = m.AddMaterial({"Djamaa_GoldSpire",   ColorRGBA::FromSRGB8(236, 196, 62),  0.95f, 0.16f});

    // Prayer hall (45m roof) + 50m diameter dome reaching 70m apex
    b.AddBox(matTravertine, {0, 22.5f, 0}, {145.0f, 45.0f, 145.0f});
    b.AddCylinderY(matDuctal, {0, 45.0f, 0}, 26.0f, 25.5f, 4.0f, 24);
    b.AddRibbedDome(matDuctal, {0, 48.0f, 0}, 25.0f, 22.0f, 24, 12);

    // 265m tall, 26.8m wide square modern Maghrebi minaret with sky-lobby glass tiers
    const Vec3 mp{-98.0f, 0.0f, 0.0f};
    b.AddBox(matTravertine, mp + Vec3{0, 118.0f, 0}, {26.8f, 236.0f, 26.8f});
    for (int tier = 0; tier < 5; ++tier)
    {
        const float ty = 38.0f + tier * 42.0f;
        b.AddBox(matGlass, mp + Vec3{0, ty, 0}, {27.2f, 8.5f, 20.0f});
        b.AddBox(matGlass, mp + Vec3{0, ty, 0}, {20.0f, 8.5f, 27.2f});
        b.AddBox(matDuctal, mp + Vec3{0, ty + 14.0f, 0}, {27.5f, 2.2f, 27.5f});
    }
    // Glazed summit observatory lantern reaching 265m
    b.AddBox(matGlass,  mp + Vec3{0, 248.0f, 0}, {22.0f, 24.0f, 22.0f});
    b.AddBox(matDuctal, mp + Vec3{0, 262.0f, 0}, {24.0f, 6.0f, 24.0f});
    b.AddCylinderY(matGold, mp + Vec3{0, 265.0f, 0}, 0.55f, 0.15f, 14.0f, 8);
    return m;
}

// ============================================================================
// 5. ALGIERS HAUSSMANN / NEO-MOORISH BUILDING (بناية عاصمية: شرفات زرقاء، مكيفات، بارابول، جداريات)
// ============================================================================
inline SceneModel BuildAlgiersHaussmannBuilding(bool withCafeGround = false)
{
    SceneModel m;
    m.name = withCafeGround ? "AlgiersCafeElBahdja" : "AlgiersHaussmannBuilding";
    MeshBuilder b(m);

    const int matPlaster  = m.AddMaterial({"Algiers_WhitePlaster",  ColorRGBA::FromSRGB8(248, 244, 234), 0.0f, 0.72f});
    const int matCream    = m.AddMaterial({"Algiers_WarmTrim",      ColorRGBA::FromSRGB8(232, 218, 190), 0.0f, 0.68f});
    const int matBlueShut = m.AddMaterial({"Algiers_CobaltShutter", ColorRGBA::FromSRGB8(14, 118, 208),  0.05f, 0.45f});
    const int matIron     = m.AddMaterial({"Algiers_BalconyIron",   ColorRGBA::FromSRGB8(22, 62, 124),   0.78f, 0.38f});
    const int matGlass    = m.AddMaterial({"Algiers_WindowGlass",   ColorRGBA::FromSRGB8(38, 68, 98),    0.20f, 0.12f});
    const int matACBody   = m.AddMaterial({"AC_UnitWhite",          ColorRGBA::FromSRGB8(232, 236, 240), 0.25f, 0.42f});
    const int matACFan    = m.AddMaterial({"AC_FanGrille",          ColorRGBA::FromSRGB8(36, 40, 46),    0.45f, 0.60f});
    const int matTerra    = m.AddMaterial({"Roof_Terracotta",       ColorRGBA::FromSRGB8(198, 92, 46),   0.0f, 0.74f});
    const int matAwningG  = m.AddMaterial({"Cafe_AwningEmerald",    ColorRGBA::FromSRGB8(0, 148, 78),    0.0f, 0.68f});
    const int matAwningW  = m.AddMaterial({"Cafe_AwningWhite",      ColorRGBA::FromSRGB8(250, 250, 248), 0.0f, 0.68f});
    const int matGrafBase = m.AddMaterial({"Graffiti_WallPanel",    ColorRGBA::FromSRGB8(22, 134, 198),  0.0f, 0.62f});
    const int matGrafRed  = m.AddMaterial({"Graffiti_AccentRed",    ColorRGBA::FromSRGB8(224, 34, 46),   0.0f, 0.55f});
    const int matGrafGold = m.AddMaterial({"Graffiti_AccentGold",   ColorRGBA::FromSRGB8(246, 194, 24),  0.0f, 0.55f});
    const int matZellige  = m.AddMaterial({"Cafe_ZelligeBase",      ColorRGBA::FromSRGB8(14, 158, 164),  0.10f, 0.24f});

    const float W = 15.0f, D = 12.0f;
    const int floors = 4;
    const float floorH = 3.5f;
    const float groundH = 4.1f;
    const float totalH = groundH + (floors - 1) * floorH;

    // Core facade block + warm base wainscot + roof parapet + terracotta cornice
    b.AddBox(matPlaster, {0, totalH * 0.5f, 0}, {W, totalH, D});
    b.AddBox(withCafeGround ? matZellige : matCream, {0, 0.75f, 0}, {W + 0.14f, 1.5f, D + 0.14f});
    b.AddBox(matCream, {0, groundH, 0}, {W + 0.35f, 0.32f, D + 0.35f});
    b.AddBox(matTerra, {0, totalH + 0.22f, 0}, {W + 0.65f, 0.44f, D + 0.65f});
    b.AddBox(matPlaster, {0, totalH + 0.85f, 0}, {W + 0.12f, 0.82f, D + 0.12f});

    // Ground floor shopfronts / Cafe El Bahdja awning & outdoor bistro terrace
    for (int col = -1; col <= 1; ++col)
    {
        const float cx = col * 4.4f;
        b.AddBox(matGlass, {cx, 1.85f, D * 0.5f + 0.05f}, {2.8f, 3.1f, 0.14f});
        b.AddBox(matBlueShut, {cx - 1.6f, 1.85f, D * 0.5f + 0.12f}, {0.42f, 3.1f, 0.16f});
        b.AddBox(matBlueShut, {cx + 1.6f, 1.85f, D * 0.5f + 0.12f}, {0.42f, 3.1f, 0.16f});
    }

    if (withCafeGround)
    {
        // Classic Algiers green-and-white striped retractable cafe awning!
        for (int st = 0; st < 12; ++st)
        {
            const float sx = -6.05f + st * 1.1f;
            const int smat = (st % 2 == 0) ? matAwningG : matAwningW;
            b.AddBox(smat, {sx, 3.45f, D * 0.5f + 1.35f}, {1.1f, 0.09f, 2.75f}, 0.0f, Core::DegToRad(18.0f));
        }
        // Outdoor sidewalk cafe bistro tables & chairs
        for (int t = -1; t <= 1; ++t)
        {
            const float tx = t * 3.4f;
            const float tz = D * 0.5f + 2.0f;
            b.AddCylinderY(matIron, {tx, 0.0f, tz}, 0.22f, 0.05f, 0.74f, 8);
            b.AddCylinderY(matAwningW, {tx, 0.74f, tz}, 0.44f, 0.44f, 0.06f, 12);
            b.AddBox(matBlueShut, {tx - 0.68f, 0.44f, tz}, {0.42f, 0.06f, 0.42f});
            b.AddBox(matBlueShut, {tx + 0.68f, 0.44f, tz}, {0.42f, 0.06f, 0.42f});
        }
    }

    // Upper floor French windows, cobalt-blue shutters, wrought-iron balconies & EXTERIOR AC UNITS!
    for (int f = 1; f < floors; ++f)
    {
        const float fy = groundH + (f - 1) * floorH;
        for (int col = -2; col <= 2; ++col)
        {
            const float cx = col * 2.85f;
            const float fz = D * 0.5f;
            // Window & twin blue shutters
            b.AddBox(matGlass,    {cx, fy + 1.65f, fz + 0.04f}, {1.28f, 2.15f, 0.12f});
            b.AddBox(matBlueShut, {cx - 0.88f, fy + 1.65f, fz + 0.12f}, {0.46f, 2.15f, 0.10f});
            b.AddBox(matBlueShut, {cx + 0.88f, fy + 1.65f, fz + 0.12f}, {0.46f, 2.15f, 0.10f});

            // Projecting stone balcony slab + cobalt wrought-iron railing bars
            if ((col + f) % 2 == 0 || std::abs(col) == 2)
            {
                b.AddBox(matCream, {cx, fy + 0.42f, fz + 0.62f}, {2.25f, 0.18f, 1.22f});
                b.AddBox(matIron,  {cx, fy + 1.32f, fz + 1.18f}, {2.25f, 0.07f, 0.07f});
                b.AddBox(matIron,  {cx - 1.10f, fy + 1.32f, fz + 0.62f}, {0.07f, 0.07f, 1.18f});
                b.AddBox(matIron,  {cx + 1.10f, fy + 1.32f, fz + 0.62f}, {0.07f, 0.07f, 1.18f});
                for (int r = -4; r <= 4; ++r)
                {
                    b.AddBox(matIron, {cx + r * 0.25f, fy + 0.88f, fz + 1.18f}, {0.04f, 0.88f, 0.04f});
                }
            }

            // Iconic exterior Algiers split AC compressor units mounted beside windows!
            if ((col + f * 2) % 3 == 0)
            {
                const Vec3 acP{cx + 1.32f, fy + 0.92f, fz + 0.26f};
                b.AddBox(matACBody, acP, {0.78f, 0.56f, 0.34f});
                b.AddCylinderY(matACFan, acP + Vec3{-0.12f, -0.02f, 0.16f}, 0.20f, 0.20f, 0.04f, 10);
                b.AddBox(matACFan, acP + Vec3{-0.12f, 0.0f, 0.18f}, {0.38f, 0.38f, 0.04f});
            }
        }
    }

    // Vibrant stylized graffiti mural relief stripes on the side gable wall (also UV-mapped for T_Algiers_GraffitiMural_D.png!)
    const float sx = W * 0.5f + 0.06f;
    b.AddBox(matGrafBase, {sx, 2.2f, 0.0f},  {0.08f, 2.4f, 6.8f});
    b.AddBox(matGrafRed,  {sx + 0.02f, 2.65f, -1.2f}, {0.06f, 0.72f, 3.6f}, 0, 0.12f);
    b.AddBox(matGrafGold, {sx + 0.02f, 1.75f,  1.1f}, {0.06f, 0.58f, 3.2f}, 0, -0.10f);

    // Rooftop Algerian parabolic satellite dishes ("paraboles") & blue water cistern tank!
    for (int d = 0; d < 3; ++d)
    {
        const Vec3 dp{-4.5f + d * 4.2f, totalH + 1.25f, -2.5f + (d % 2) * 3.8f};
        b.AddCylinderY(matIron, dp, 0.06f, 0.05f, 1.15f, 6);
        b.AddSphere(matACBody, dp + Vec3{0.0f, 1.25f, 0.18f}, 0.62f, 0.56f, 0.16f, 6, 12);
    }
    b.AddCylinderY(matBlueShut, {4.6f, totalH + 1.2f, -3.4f}, 1.05f, 1.05f, 1.75f, 12);

    return m;
}

// ============================================================================
// 6. ALGIERS CASBAH TERRACED HOUSE & SABAT STRUTS (دار القصبة بالأعمدة الخشبية والدرج)
// ============================================================================
inline SceneModel BuildAlgiersCasbahHouse()
{
    SceneModel m;
    m.name = "AlgiersCasbahHouse";
    MeshBuilder b(m);

    const int matLime  = m.AddMaterial({"Casbah_LimeWhite",  ColorRGBA::FromSRGB8(250, 249, 245), 0.0f, 0.78f});
    const int matBase  = m.AddMaterial({"Casbah_BlueWash",   ColorRGBA::FromSRGB8(64, 152, 214),  0.0f, 0.72f});
    const int matCedar = m.AddMaterial({"Casbah_CedarStrut", ColorRGBA::FromSRGB8(102, 62, 32),   0.0f, 0.80f});
    const int matDoor  = m.AddMaterial({"Casbah_TurqDoor",   ColorRGBA::FromSRGB8(18, 138, 178),  0.05f, 0.48f});
    const int matStone = m.AddMaterial({"Casbah_StepStone",  ColorRGBA::FromSRGB8(218, 208, 188), 0.0f, 0.82f});

    // Narrow ground footprint with overhanging cantilevered upper floors (authentic Casbah architecture!)
    b.AddBox(matLime, {0, 1.9f, 0}, {9.4f, 3.8f, 9.6f});
    b.AddBox(matBase, {0, 0.6f, 0}, {9.52f, 1.2f, 9.72f});
    b.AddBox(matLime, {0, 5.4f, 0.65f}, {9.6f, 3.3f, 11.0f}); // Overhanging 2nd floor
    b.AddBox(matLime, {0, 8.6f, 0.95f}, {9.6f, 3.1f, 11.6f}); // Overhanging 3rd floor
    b.AddBox(matLime, {0, 10.6f, 0.95f},{9.7f, 0.95f, 11.7f});// Roof terrace parapet

    // Iconic diagonal cedar timber struts (khoukh / rondins de thuya) supporting the overhang!
    for (int i = -3; i <= 3; ++i)
    {
        const float x = i * 1.32f;
        b.AddCylinderBetween(matCedar, {x, 2.55f, 4.8f}, {x, 3.85f, 6.05f}, 0.09f, 0.08f, 8);
    }

    // Blue carved wooden arched door + small wrought-iron casement windows
    b.AddBox(matDoor, {-1.6f, 1.45f, 4.85f}, {1.65f, 2.55f, 0.16f});
    b.AddBox(matDoor, { 2.0f, 5.6f,  6.20f}, {0.95f, 1.25f, 0.12f});
    b.AddBox(matDoor, {-2.0f, 5.6f,  6.20f}, {0.95f, 1.25f, 0.12f});
    b.AddBox(matDoor, { 0.0f, 8.7f,  6.80f}, {1.15f, 1.30f, 0.12f});

    // Adjacent stepped limestone Casbah alley steps (droudj)
    for (int s = 0; s < 10; ++s)
    {
        b.AddBox(matStone, {6.2f, 0.12f + s * 0.22f, 5.0f - s * 0.62f}, {3.0f, 0.24f, 0.66f});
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
    MeshBuilder b(m);

    const int matSkin    = m.AddMaterial({"Hero_SkinMed",       ColorRGBA::FromSRGB8(212, 166, 132), 0.0f, 0.58f});
    const int matHair    = m.AddMaterial({"Hero_HairBeard",     ColorRGBA::FromSRGB8(24, 20, 18),    0.0f, 0.78f});
    const int matLacG    = m.AddMaterial({"Lacoste_Emerald",    ColorRGBA::FromSRGB8(0, 128, 72),    0.0f, 0.74f});
    const int matLacW    = m.AddMaterial({"Lacoste_CrispWhite", ColorRGBA::FromSRGB8(248, 250, 252), 0.0f, 0.72f});
    const int matLacNavy = m.AddMaterial({"Lacoste_NavyStripe", ColorRGBA::FromSRGB8(12, 36, 78),    0.0f, 0.74f});
    const int matCroc    = m.AddMaterial({"Lacoste_CrocBadge",  ColorRGBA::FromSRGB8(14, 188, 62),   0.08f, 0.45f});
    const int matShoe    = m.AddMaterial({"Sneaker_WhiteAir",   ColorRGBA::FromSRGB8(250, 252, 255), 0.05f, 0.35f});
    const int matSole    = m.AddMaterial({"Sneaker_AirSole",    ColorRGBA::FromSRGB8(32, 38, 46),    0.1f, 0.45f});
    const int matCap     = m.AddMaterial({"Hero_CapBlack",      ColorRGBA::FromSRGB8(22, 26, 32),    0.0f, 0.68f});
    const int matCig     = m.AddMaterial({"Cigarette_Paper",    ColorRGBA::FromSRGB8(248, 246, 240), 0.0f, 0.85f});
    const int matEmber   = m.AddMaterial({"Cigarette_Ember",    ColorRGBA::FromSRGB8(255, 86, 12),   0.0f, 0.12f, {1.0f, 0.28f, 0.02f}});
    const int matSmoke   = m.AddMaterial({"Cigarette_Smoke3D",  ColorRGBA::FromSRGB8(220, 232, 244, 145), 0.0f, 0.95f, {0,0,0}, false, true});

    // Crisp white street sneakers
    for (int s = -1; s <= 1; s += 2)
    {
        const float lx = s * 0.115f;
        b.AddBox(matSole, {lx, 0.025f, -0.03f}, {0.11f, 0.05f, 0.28f});
        b.AddBox(matShoe, {lx, 0.075f, -0.02f}, {0.105f, 0.07f, 0.26f});
        // Tapered Lacoste emerald track pants with crisp white side stripe
        b.AddCylinderBetween(matLacG, {lx, 0.11f, 0.0f}, {lx * 1.04f, 0.49f, -0.01f}, 0.062f, 0.078f, 12);
        b.AddCylinderBetween(matLacG, {lx * 1.04f, 0.49f, -0.01f}, {lx * 0.92f, 0.91f, 0.0f}, 0.080f, 0.098f, 12);
        b.AddBox(matLacW, {lx + s * 0.078f, 0.52f, 0.0f}, {0.018f, 0.74f, 0.032f});
    }

    // Pelvis & tailored Lacoste color-block tracksuit zip jacket
    b.AddBox(matLacG,    {0, 0.94f, 0}, {0.34f, 0.14f, 0.21f});
    b.AddFrustumBox(matLacG,    {0, 0.99f, 0}, 0.34f, 0.20f, {0, 1.24f, 0}, 0.40f, 0.23f);
    b.AddFrustumBox(matLacW,    {0, 1.24f, 0}, 0.40f, 0.235f,{0, 1.44f, 0}, 0.44f, 0.23f); // Signature white chest block!
    b.AddBox(matLacNavy, {0, 1.24f, -0.121f}, {0.41f, 0.045f, 0.014f});                    // Deep navy horizontal piping
    b.AddBox(matLacNavy, {0, 1.24f,  0.121f}, {0.41f, 0.045f, 0.014f});
    b.AddBox(matLacNavy, {0, 1.23f, -0.122f}, {0.018f, 0.44f, 0.012f});                    // Front zipper seam
    // Signature green crocodile emblem patch on left chest (-Z is forward!)
    b.AddBox(matCroc,    {0.105f, 1.35f, -0.124f}, {0.052f, 0.028f, 0.010f});
    // High sporty zip collar
    b.AddCylinderY(matLacG, {0, 1.44f, 0}, 0.092f, 0.088f, 0.07f, 12);

    // Arms: left relaxed, right raised smoothly holding a lit cigarette!
    b.AddSphere(matLacG, {-0.245f, 1.39f, 0}, 0.078f, 0.078f, 0.078f, 8, 10);
    b.AddCylinderBetween(matLacG, {-0.25f, 1.39f, 0}, {-0.29f, 1.11f, -0.02f}, 0.064f, 0.054f, 10);
    b.AddCylinderBetween(matLacW, {-0.29f, 1.11f, -0.02f}, {-0.28f, 0.87f, -0.08f}, 0.053f, 0.044f, 10);
    b.AddSphere(matSkin, {-0.28f, 0.84f, -0.09f}, 0.042f, 0.052f, 0.036f, 6, 8);

    b.AddSphere(matLacG, { 0.245f, 1.39f, 0}, 0.078f, 0.078f, 0.078f, 8, 10);
    b.AddCylinderBetween(matLacG, { 0.25f, 1.39f, 0}, { 0.30f, 1.15f, -0.08f}, 0.064f, 0.054f, 10);
    b.AddCylinderBetween(matLacW, { 0.30f, 1.15f, -0.08f}, { 0.21f, 1.34f, -0.25f}, 0.053f, 0.044f, 10);
    b.AddSphere(matSkin, { 0.20f, 1.36f, -0.27f}, 0.042f, 0.046f, 0.040f, 6, 8);

    // Lit cigarette + glowing orange ember + rising 3D billowing smoke wisps!
    b.AddCylinderBetween(matCig,   {0.19f, 1.37f, -0.28f}, {0.17f, 1.39f, -0.36f}, 0.006f, 0.006f, 8);
    b.AddSphere(matEmber, {0.168f, 1.392f, -0.366f}, 0.008f, 0.008f, 0.008f, 6, 8);
    for (int k = 0; k < 6; ++k)
    {
        const float u = static_cast<float>(k) / 5.0f;
        const Vec3 sp{0.17f + std::sin(u * 4.5f) * 0.045f + u * 0.08f, 1.43f + u * 0.36f, -0.37f - u * 0.06f};
        const float r = 0.018f + u * 0.048f;
        b.AddSphere(matSmoke, sp, r, r * 1.1f, r, 6, 8);
    }

    // Neck, sculpted head, trimmed Algerian beard & sporty cap
    b.AddCylinderY(matSkin, {0, 1.48f, 0}, 0.058f, 0.055f, 0.08f, 10);
    b.AddSphere(matSkin, {0, 1.64f, -0.01f}, 0.098f, 0.118f, 0.105f, 10, 14);
    b.AddSphere(matHair, {0, 1.585f, -0.035f}, 0.089f, 0.055f, 0.082f, 6, 10); // Clean short beard
    b.AddSphere(matCap,  {0, 1.69f, -0.005f}, 0.106f, 0.072f, 0.112f, 8, 12);
    b.AddBox(matCap,     {0, 1.685f, -0.125f}, {0.165f, 0.016f, 0.095f}, 0, Core::DegToRad(8.0f));
    b.AddBox(matCroc,    {0, 1.718f, -0.112f}, {0.036f, 0.018f, 0.008f}); // Small cap logo

    return m;
}

// ============================================================================
// 8. YAMAHA TMAX 560 TECH MAX (ياماها تيماكس 560 بدقة شديدة — طول 2.195 م)
// ============================================================================
inline SceneModel BuildYamahaTMAX560()
{
    SceneModel m;
    m.name = "YamahaTMAX560";
    MeshBuilder b(m);

    const int matBody    = m.AddMaterial({"TMAX_DarkMagmaGrey", ColorRGBA::FromSRGB8(68, 76, 88),   0.68f, 0.22f});
    const int matBoomer  = m.AddMaterial({"TMAX_SilverBoomer",  ColorRGBA::FromSRGB8(184, 192, 202),0.82f, 0.26f});
    const int matBlack   = m.AddMaterial({"TMAX_MatteCarbon",   ColorRGBA::FromSRGB8(24, 27, 32),   0.18f, 0.58f});
    const int matSeat    = m.AddMaterial({"TMAX_LeatherSeat",   ColorRGBA::FromSRGB8(34, 36, 40),   0.04f, 0.68f});
    const int matGold    = m.AddMaterial({"TMAX_KYBGoldFork",   ColorRGBA::FromSRGB8(218, 174, 42), 0.92f, 0.20f});
    const int matTire    = m.AddMaterial({"TMAX_RadialTire",    ColorRGBA::FromSRGB8(22, 24, 28),   0.0f, 0.84f});
    const int matRim     = m.AddMaterial({"TMAX_MachinedRim",   ColorRGBA::FromSRGB8(46, 52, 62),   0.85f, 0.24f});
    const int matDisc    = m.AddMaterial({"TMAX_BrakeDisc",     ColorRGBA::FromSRGB8(192, 198, 204),0.90f, 0.28f});
    const int matGlass   = m.AddMaterial({"TMAX_SmokedScreen",  ColorRGBA::FromSRGB8(24, 36, 52, 165), 0.1f, 0.06f, {0,0,0}, true, true});
    const int matLED     = m.AddMaterial({"TMAX_HeadlightLED",  ColorRGBA::FromSRGB8(235, 248, 255),0.0f, 0.05f, {0.85f, 0.94f, 1.0f}});
    const int matTail    = m.AddMaterial({"TMAX_TaillightT",    ColorRGBA::FromSRGB8(248, 22, 26),  0.0f, 0.08f, {0.95f, 0.08f, 0.08f}});
    const int matTitanium= m.AddMaterial({"TMAX_AkrapovicTi",   ColorRGBA::FromSRGB8(168, 162, 152),0.88f, 0.26f});
    const int matTFT     = m.AddMaterial({"TMAX_TFTDash",       ColorRGBA::FromSRGB8(24, 156, 245), 0.0f, 0.10f, {0.12f, 0.58f, 0.95f}});
    const int matPlateY  = m.AddMaterial({"DZ_RearPlateYellow", ColorRGBA::FromSRGB8(250, 204, 20), 0.10f, 0.32f});

    // Verified wheelbase = 1.575 m (-Z = front at -0.788, +Z = rear at +0.788)
    b.AddWheelAssembly(matTire, matRim, matDisc, matGold, {0, 0.274f, -0.788f}, 0.274f, 0.125f, true);  // 120/70R15
    b.AddWheelAssembly(matTire, matRim, matDisc, matGold, {0, 0.286f,  0.788f}, 0.286f, 0.165f, false); // 160/60R15

    // Inverted KYB 41mm gold telescopic front forks (raked 26 deg)
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderBetween(matGold,  {s * 0.105f, 0.274f, -0.788f}, {s * 0.105f, 0.92f, -0.49f}, 0.024f, 0.028f, 10);
        b.AddCylinderBetween(matBlack, {s * 0.105f, 0.274f, -0.788f}, {s * 0.105f, 0.44f, -0.71f}, 0.022f, 0.022f, 8);
    }
    // Front fender
    b.AddBox(matBody, {0, 0.56f, -0.78f}, {0.18f, 0.07f, 0.48f}, 0, Core::DegToRad(-12.0f));

    // Aggressive sharp twin-eye front cowl fairing
    b.AddFrustumBox(matBody, {0, 0.56f, -0.68f}, 0.54f, 0.58f, {0, 1.06f, -0.48f}, 0.58f, 0.44f);
    b.AddBox(matBlack, {0, 0.80f, -0.96f}, {0.42f, 0.16f, 0.10f}, 0, Core::DegToRad(22.0f));
    // Twin sharp LED eyes
    b.AddBox(matLED, {-0.145f, 0.85f, -0.95f}, {0.16f, 0.055f, 0.06f}, Core::DegToRad(16.0f), Core::DegToRad(16.0f));
    b.AddBox(matLED, { 0.145f, 0.85f, -0.95f}, {0.16f, 0.055f, 0.06f}, Core::DegToRad(-16.0f), Core::DegToRad(16.0f));

    // Electrically adjustable tinted smoked windscreen (1415-1525 mm)
    b.AddBox(matGlass, {0, 1.24f, -0.48f}, {0.44f, 0.44f, 0.022f}, 0, Core::DegToRad(-38.0f));

    // Handlebars, grips, mirrors & 7-inch illuminated TFT screen
    b.AddCylinderBetween(matBlack, {-0.38f, 1.04f, -0.34f}, {0.38f, 1.04f, -0.34f}, 0.018f, 0.018f, 10);
    b.AddCylinderX(matBlack, {-0.34f, 1.04f, -0.34f}, 0.025f, 0.13f, 10);
    b.AddCylinderX(matBlack, { 0.34f, 1.04f, -0.34f}, 0.025f, 0.13f, 10);
    b.AddBox(matTFT, {0, 1.06f, -0.46f}, {0.19f, 0.11f, 0.025f}, 0, Core::DegToRad(-42.0f));
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddCylinderBetween(matBlack, {s * 0.24f, 1.08f, -0.58f}, {s * 0.39f, 1.26f, -0.68f}, 0.012f, 0.010f, 6);
        b.AddBox(matBlack, {s * 0.41f, 1.27f, -0.69f}, {0.14f, 0.075f, 0.04f}, Core::DegToRad(s * -14.0f));
    }

    // Lower floorboard tunnel, engine belly pan & iconic TMAX brushed silver "boomerang" side panels!
    b.AddBox(matBlack, {0, 0.34f, 0.0f}, {0.42f, 0.28f, 1.18f});
    b.AddBox(matBody,  {0, 0.56f, -0.04f}, {0.26f, 0.24f, 0.78f}); // Central fuel spine (15L)
    for (int s = -1; s <= 1; s += 2)
    {
        b.AddBox(matBlack,  {s * 0.27f, 0.30f, -0.05f}, {0.15f, 0.05f, 0.92f}); // Footboards
        b.AddBox(matBoomer, {s * 0.26f, 0.68f,  0.18f}, {0.065f, 0.24f, 0.78f}, 0, Core::DegToRad(-18.0f));
        b.AddBox(matBody,   {s * 0.24f, 0.78f,  0.56f}, {0.09f, 0.26f, 0.86f}, 0, Core::DegToRad(-14.0f));
    }

    // Two-tier luxury heated rider + pillion seat (800 mm rider seat height!) with lumbar bolster
    b.AddBox(matSeat, {0, 0.77f, 0.08f}, {0.38f, 0.11f, 0.54f});
    b.AddBox(matSeat, {0, 0.85f, 0.33f}, {0.36f, 0.14f, 0.12f}, 0, Core::DegToRad(24.0f)); // Lumbar bolster
    b.AddBox(matSeat, {0, 0.89f, 0.62f}, {0.36f, 0.11f, 0.50f}, 0, Core::DegToRad(-8.0f));

    // Aluminum rear swingarm + iconic signature upturned Akrapovic-style right-side exhaust!
    b.AddBox(matRim, {-0.14f, 0.32f, 0.52f}, {0.06f, 0.10f, 0.64f});
    b.AddCylinderBetween(matTitanium, {0.19f, 0.30f, 0.14f}, {0.26f, 0.64f, 0.92f}, 0.048f, 0.072f, 12);
    b.AddCylinderBetween(matBlack,    {0.26f, 0.64f, 0.92f}, {0.27f, 0.69f, 1.03f}, 0.072f, 0.052f, 12);

    // Sharp tail cowl, iconic "T-shaped" LED taillight, rear mudguard & yellow Algerian Wilaya 16 plate!
    b.AddFrustumBox(matBody, {0, 0.82f, 0.86f}, 0.40f, 0.44f, {0, 0.97f, 0.94f}, 0.26f, 0.28f);
    b.AddBox(matTail,   {0, 0.90f, 1.09f}, {0.28f, 0.055f, 0.04f});
    b.AddBox(matTail,   {0, 0.84f, 1.09f}, {0.055f, 0.12f, 0.04f}); // Vertical bar of signature T-light
    b.AddBox(matBlack,  {0, 0.64f, 1.06f}, {0.14f, 0.34f, 0.04f}, 0, Core::DegToRad(28.0f));
    // Official Algerian 2-line motorcycle rear plate (275 x 200 mm, yellow!)
    b.AddBox(matPlateY, {0, 0.58f, 1.13f}, {0.275f, 0.200f, 0.016f}, 0, Core::DegToRad(28.0f));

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
// 13. FULL ASSEMBLED ALGIERS NEIGHBORHOOD CHUNK (El Madania + Maqam Echahid + Mosque + TMAX + Cars)
// ============================================================================
inline SceneModel BuildAlgiersDistrictShowcase()
{
    SceneModel scene;
    scene.name = "AlgiersDistrictChunk";
    MeshBuilder b(scene);

    const int matPlaza   = scene.AddMaterial({"Ground_Plaza",   ColorRGBA::FromSRGB8(236, 228, 208), 0.0f, 0.65f});
    const int matAsphalt = scene.AddMaterial({"Road_Asphalt",   ColorRGBA::FromSRGB8(48, 52, 58),    0.0f, 0.82f});
    const int matLine    = scene.AddMaterial({"Road_WhiteLine", ColorRGBA::FromSRGB8(246, 248, 250), 0.0f, 0.55f});
    const int matDodaneY = scene.AddMaterial({"Dodane_Yellow",  ColorRGBA::FromSRGB8(250, 202, 16),  0.0f, 0.45f});
    const int matGrass   = scene.AddMaterial({"Park_Grass",     ColorRGBA::FromSRGB8(38, 138, 54),   0.0f, 0.88f});
    const int matSea     = scene.AddMaterial({"Algiers_BaySea", ColorRGBA::FromSRGB8(12, 128, 218),  0.12f, 0.10f});
    const int matCurb    = scene.AddMaterial({"Sidewalk_Curb",  ColorRGBA::FromSRGB8(198, 192, 182), 0.0f, 0.78f});

    // Ground plaza, green park apron & Algiers Bay distant strip
    b.AddBox(matGrass,   {0, -0.55f, 0}, {260.0f, 1.0f, 260.0f});
    b.AddBox(matPlaza,   {0, -0.05f, 0}, {110.0f, 0.12f, 110.0f});
    b.AddBox(matSea,     {0, -6.0f, -210.0f}, {420.0f, 0.5f, 180.0f});

    // Main sunlit Algiers boulevard running past Maqam Echahid, Mosque & Cafe El Bahdja
    b.AddBox(matAsphalt, {0, 0.04f, 44.0f}, {220.0f, 0.08f, 12.0f});
    b.AddBox(matCurb,    {0, 0.14f, 37.5f}, {220.0f, 0.24f, 1.2f});
    b.AddBox(matCurb,    {0, 0.14f, 50.5f}, {220.0f, 0.24f, 1.2f});
    for (int d = -12; d <= 12; ++d)
    {
        b.AddBox(matLine, {d * 8.0f, 0.095f, 44.0f}, {3.8f, 0.02f, 0.18f});
    }
    // Authentic yellow/black Algerian "dodane" speedbump
    for (int s = 0; s < 10; ++s)
    {
        b.AddBox((s % 2 == 0) ? matDodaneY : matAsphalt,
                 {-12.0f, 0.11f, 38.8f + s * 1.15f}, {0.85f, 0.12f, 1.15f});
    }

    // Centerpiece: Maqam Echahid (92m scale!)
    b.AppendModel(BuildMaqamEchahid(), {{0, 0, -14.0f}, 0, 0, 0, {1, 1, 1}});

    // Authentic Maghrebi Mosque on the right overlooking the avenue
    b.AppendModel(BuildAlgiersMosque(), {{42.0f, 0, 20.0f}, Core::DegToRad(-18.0f), 0, 0, {1, 1, 1}});

    // Cafe El Bahdja & Haussmannian Algiers whitewashed apartment blocks with AC units & blue balconies
    auto cafe = BuildAlgiersHaussmannBuilding(true);
    auto bldg = BuildAlgiersHaussmannBuilding(false);
    auto casb = BuildAlgiersCasbahHouse();
    b.AppendModel(cafe, {{-34.0f, 0, 22.0f}, Core::DegToRad(12.0f), 0, 0, {1, 1, 1}});
    b.AppendModel(bldg, {{-54.0f, 0, 26.0f}, Core::DegToRad(6.0f),  0, 0, {1, 1, 1}});
    b.AppendModel(bldg, {{ 42.0f, 0, 62.0f}, Core::DegToRad(180.0f),0, 0, {1, 1, 1}});
    b.AppendModel(cafe, {{-42.0f, 0, 62.0f}, Core::DegToRad(180.0f),0, 0, {1, 1, 1}});
    b.AppendModel(casb, {{-44.0f, 0, -4.0f}, Core::DegToRad(28.0f), 0, 0, {1, 1, 1}});

    // Iconic vehicles & Lacoste Hero parked in the sunlit foreground
    const auto cars = Core::GetAlgerianCarCatalog();
    b.AppendModel(BuildHeroLacoste(),        {{ 1.2f, 0.08f, 41.2f}, Core::DegToRad(18.0f), 0, 0, {1, 1, 1}});
    b.AppendModel(BuildYamahaTMAX560(),      {{ 3.1f, 0.08f, 41.4f}, Core::DegToRad(-55.0f), 0, 0, {1, 1, 1}});
    b.AppendModel(BuildAlgerianCar(cars[0]), {{-4.5f, 0.08f, 41.6f}, Core::DegToRad(84.0f), 0, 0, {1, 1, 1}}); // Yellow Symbol Taxi
    b.AppendModel(BuildAlgerianCar(cars[2]), {{10.5f, 0.08f, 46.2f}, Core::DegToRad(-88.0f),0, 0, {1, 1, 1}}); // Lapiz Blue Golf 7 GTI
    b.AppendModel(BuildAlgerianCar(cars[3]), {{-18.0f,0.08f, 46.2f}, Core::DegToRad(90.0f), 0, 0, {1, 1, 1}}); // Flame Red Clio 4

    // Palms & Algiers green iron boulevard lamps
    auto palm = BuildPropPalmTree();
    auto lamp = BuildPropLamppost();
    const float palmCoords[][2] = {{-22, 34}, {22, 34}, {-42, 35}, {58, 34}, {-38, -26}, {36, -24}, {18, -32}};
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
