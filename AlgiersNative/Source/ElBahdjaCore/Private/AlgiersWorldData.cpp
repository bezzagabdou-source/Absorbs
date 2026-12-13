#include "AlgiersWorldData.h"
#include <cstdio>

namespace ElBahdja::Core
{

AlgiersWorldData::AlgiersWorldData()
{
    BuildLandmarks();
    BuildRoadNetwork();
    BuildSpeedBumpsAndStairs();
    BuildNeighborhoods();
}

float AlgiersWorldData::SampleTerrainHeight(float x, float z) const noexcept
{
    // Authentic Algiers topographic profile compressed smoothly into 1.6km x 1.6km core:
    // - Maqam Echahid / Riadh El Feth plateau at (0, 0): ~42.0 m local (118 m ASL real-world)
    // - Steep cliff / terraced Belouizdad & Jardin d'Essai descent going North (-Z) toward Algiers Bay (0.0 m)
    // - Gently rolling El Madania / Diar El Mahcoul ridge going South-West (+Z, -X)
    // - Casbah stepped hillside to the North-West (-X, -Z)
    // - Bois des Arcades pine ridge to the East (+X)

    const float distFromCenter = std::sqrt(x * x + z * z);

    // 1. Broad coastal amphitheater drop toward Algiers Bay in the North (-Z)
    // At z = 0 -> ~38m, at z = -340 -> ~2.0m waterfront, at z < -420 -> bay water (-1.5m)
    const float coastalFactor = Smoothstep(-360.0f, 90.0f, z);
    float h = Lerp(1.2f, 40.0f, coastalFactor);

    // 2. El Madania central promontory supporting Maqam Echahid (flat terraced esplanade r <= 68m)
    const float esplanadeBlend = 1.0f - Smoothstep(58.0f, 165.0f, distFromCenter);
    const float elMadaniaPlateau = 42.0f;
    h = Lerp(h, elMadaniaPlateau, esplanadeBlend);

    // 3. Undulating hillside ridges of Telemly / Diar El Mahcoul / Bois des Arcades
    const float ridgeAmp = (1.0f - esplanadeBlend) * Smoothstep(-320.0f, -60.0f, z);
    const float ridgeWave =
        4.2f * std::sin(x * 0.011f + 0.4f) * std::cos(z * 0.009f) +
        2.1f * std::sin(x * 0.023f - z * 0.019f);
    h += ridgeWave * ridgeAmp;

    // 4. Casbah hillside shoulder in the North-West (-220, -140)
    const float dxC = x + 220.0f;
    const float dzC = z + 140.0f;
    const float casbahDist = std::sqrt(dxC * dxC + dzC * dzC);
    h += 9.5f * (1.0f - Smoothstep(40.0f, 180.0f, casbahDist));

    // 5. Lower Ketchaoua flat square at (-165, -230)
    const float dxK = x + 165.0f;
    const float dzK = z + 230.0f;
    const float ketchaouaBlend = 1.0f - Smoothstep(24.0f, 52.0f, std::sqrt(dxK * dxK + dzK * dzK));
    h = Lerp(h, 11.5f, ketchaouaBlend);

    // 5B. Bordj El Kiffan / Plage du Lido — low Mediterranean beach shelf (Lido ~2-4 m ASL),
    //     rising gently through the fort hill (~8 m) toward Dergana inland plateaus
    if (x > 415.0f && z < 95.0f)
    {
        const float eastBlend  = Smoothstep(415.0f, 545.0f, x);
        const float coastBlend = 1.0f - Smoothstep(-60.0f, 92.0f, z); // 1 = waterline, 0 = inland
        const float target     = Lerp(9.5f, 2.6f, coastBlend);
        h = Lerp(h, target, eastBlend * 0.94f);
    }

    // 6. Bay of Algiers water basin far north (z < -395)
    if (z < -370.0f)
    {
        const float seaT = Smoothstep(-370.0f, -430.0f, z);
        h = Lerp(h, -2.5f, seaT);
    }

    // 6B. Walkable public sea-access ramp through the existing central seawall opening.
    // Keep it narrow enough to preserve the coastal road/barriers on both sides, and
    // blend the terrain down to the waterline so the player never drops off a hard ledge.
    if (std::abs(x) < 14.0f && z < -326.0f)
    {
        const float across = 1.0f - Smoothstep(7.0f, 14.0f, std::abs(x));
        const float shore = 1.0f - Smoothstep(-396.0f, -326.0f, z);
        const float rampBlend = across * shore;
        h = Lerp(h, -0.25f, rampBlend);
    }

    // 7. Add Algiers speedbump ("dodane") micro-elevation
    h += SampleSpeedBumpOffset(x, z);

    return h;
}

Vec3 AlgiersWorldData::SampleTerrainNormal(float x, float z) const noexcept
{
    constexpr float eps = 0.6f;
    const float hL = SampleTerrainHeight(x - eps, z);
    const float hR = SampleTerrainHeight(x + eps, z);
    const float hD = SampleTerrainHeight(x, z - eps);
    const float hU = SampleTerrainHeight(x, z + eps);
    return Vec3{hL - hR, 2.0f * eps, hD - hU}.Normalized();
}

float AlgiersWorldData::SampleSpeedBumpOffset(float x, float z) const noexcept
{
    float maxBump = 0.0f;
    for (const auto& b : speedBumps_)
    {
        const float dx = x - b.center.x;
        const float dz = z - b.center.z;
        const float along = dx * b.dirXZ.x + dz * b.dirXZ.y;
        const float halfL = b.lengthM * 0.5f;
        if (std::abs(along) > halfL) continue;

        const float perpX = -b.dirXZ.y;
        const float perpZ =  b.dirXZ.x;
        const float across = dx * perpX + dz * perpZ;
        if (std::abs(across) > b.widthM * 0.5f) continue;

        const float u = along / halfL; // [-1..1]
        const float profile = std::cos(u * kHalfPi);
        const float lift = b.heightM * profile * profile;
        if (lift > maxBump) maxBump = lift;
    }
    return maxBump;
}

bool AlgiersWorldData::SampleStaircase(float x, float z, float& outHeight, float& outPitchRad) const noexcept
{
    for (const auto& st : staircases_)
    {
        const float dx = x - st.bottomCenter.x;
        const float dz = z - st.bottomCenter.z;
        const float along = dx * st.forwardXZ.x + dz * st.forwardXZ.y;
        const float totalRun = static_cast<float>(st.stepCount) * st.stepRunM;
        if (along < 0.0f || along > totalRun) continue;

        const float perpX = -st.forwardXZ.y;
        const float perpZ =  st.forwardXZ.x;
        const float across = dx * perpX + dz * perpZ;
        if (std::abs(across) > st.widthM * 0.5f) continue;

        const float frac = along / totalRun;
        outHeight = st.bottomCenter.y + frac * (static_cast<float>(st.stepCount) * st.stepRiseM);
        outPitchRad = std::atan2(st.stepRiseM, st.stepRunM);
        return true;
    }
    return false;
}

SurfaceType AlgiersWorldData::SampleSurfaceType(float x, float z) const noexcept
{
    if (z < -398.0f || (std::abs(x) < 9.0f && z < -360.0f)) return SurfaceType::BayWater;
    if (SampleSpeedBumpOffset(x, z) > 0.01f) return SurfaceType::SpeedBumpRubber;

    const float distCenter = std::sqrt(x * x + z * z);
    if (distCenter <= 56.0f) return SurfaceType::PlazaMarble;

    // Check distance to road splines
    for (const auto& road : roads_)
    {
        const size_t n = road.waypoints.size();
        const size_t segs = road.closedLoop ? n : (n > 0 ? n - 1 : 0);
        for (size_t i = 0; i < segs; ++i)
        {
            const auto& a = road.waypoints[i];
            const auto& b = road.waypoints[(i + 1) % n];
            const Vec2 ab{b.pos.x - a.pos.x, b.pos.z - a.pos.z};
            const float lenSq = ab.LengthSq();
            if (lenSq < 1e-4f) continue;
            const Vec2 ap{x - a.pos.x, z - a.pos.z};
            const float t = Clamp(ap.Dot(ab) / lenSq, 0.0f, 1.0f);
            const Vec2 closest = Vec2{a.pos.x, a.pos.z} + ab * t;
            const float d = (Vec2{x, z} - closest).Length();
            const float hw = Lerp(a.halfWidthM, b.halfWidthM, t);
            if (d <= hw) return SurfaceType::Asphalt;
            if (d <= hw + 2.4f) return SurfaceType::ConcreteSidewalk;
        }
    }

    if (QueryDistrict(x, z) == AlgiersDistrict::CasbahLowerStairs)
        return SurfaceType::CasbahLimestone;

    if (QueryDistrict(x, z) == AlgiersDistrict::BoisDesArcades ||
        QueryDistrict(x, z) == AlgiersDistrict::ElHammaGarden)
        return SurfaceType::GardenSoil;

    return SurfaceType::ConcreteSidewalk;
}

float AlgiersWorldData::GetSurfaceFriction(SurfaceType surface) const noexcept
{
    switch (surface)
    {
    case SurfaceType::Asphalt:          return 1.08f;
    case SurfaceType::PlazaMarble:      return 0.88f;
    case SurfaceType::CasbahLimestone:  return 0.84f;
    case SurfaceType::ConcreteSidewalk: return 0.98f;
    case SurfaceType::GardenSoil:       return 0.72f;
    case SurfaceType::SpeedBumpRubber:  return 1.02f;
    case SurfaceType::BayWater:         return 0.25f;
    }
    return 1.0f;
}

AlgiersDistrict AlgiersWorldData::QueryDistrict(float x, float z) const noexcept
{
    const float r = std::sqrt(x * x + z * z);
    if (r < 78.0f) return AlgiersDistrict::RiadhElFeth;
    if (z < -342.0f) return AlgiersDistrict::AlgiersBayHorizon;

    // v20.2.0 NEW GREATER ALGIERS ZONES (checked FIRST so they take precedence)
    if (x >= 475.0f && z < 85.0f)                                   return AlgiersDistrict::BordjElKiffan;  // 24 الكورنيش والليدو
    if (x > 560.0f && z >= 85.0f && z < 250.0f)                     return AlgiersDistrict::OuedSmar;        // 31 وادي السمار
    if (x >= 330.0f && x < 575.0f && z >= 250.0f && z < 382.0f)     return AlgiersDistrict::Bachdjarah;      // 26 باش جراح
    if (x >= -95.0f && x <= 25.0f && z >= -165.0f && z < -60.0f)    return AlgiersDistrict::SidiMhamed;      // 25 سيدي أمحمد
    if (x >= 20.0f && x <= 140.0f && z >= 150.0f && z < 305.0f)     return AlgiersDistrict::ElMouradia;      // 27 المرادية (قصر الشعب heights)
    if (x >= -280.0f && x < -45.0f && z >= 330.0f)                  return AlgiersDistrict::BenAknoun;       // 28 بن عكنون
    if (x >= -20.0f && x <= 280.0f && z >= 412.0f)                  return AlgiersDistrict::ElAchour;        // 29 العاشور
    if (x < -280.0f && z >= 180.0f)                                 return AlgiersDistrict::Draria;          // 30 الدرارية

    // Preserve exact Casbah lower stairs coordinates around (-165, -230)
    if (std::hypot(x + 165.0f, z + 230.0f) < 52.0f) return AlgiersDistrict::CasbahLowerStairs;

    // 12 New v7.0.0 outer & narrow-alleyway Algiers quarters (clean nearest/zoned coverage)
    if (x > -46.0f && x < 48.0f && z >= 96.0f && z < 176.0f)   return AlgiersDistrict::OuledGensMauvais;
    if (x < -355.0f && z < -60.0f)                              return AlgiersDistrict::ClimatDeFrance;
    if (x < -215.0f && x >= -355.0f && z < -110.0f && z > -185.0f) return AlgiersDistrict::CasbahHaute;
    if (x > 385.0f && z < -90.0f)                               return AlgiersDistrict::ElHarrach;
    if (x > 365.0f && z >= -90.0f && z < 145.0f)                return AlgiersDistrict::HusseinDey;
    if (x > 165.0f && x <= 300.0f && z >= -75.0f && z < 95.0f)  return AlgiersDistrict::Ruisseau;
    if (x < -125.0f && x >= -240.0f && z > 105.0f && z < 218.0f) return AlgiersDistrict::Telemly;
    if (x >= -90.0f && x <= 110.0f && z >= 330.0f && z < 430.0f) return AlgiersDistrict::BirMouradRais;
    if (x > 110.0f && z >= 295.0f)                              return AlgiersDistrict::Birkhadem;
    if (x < -335.0f && z >= -60.0f && z < 185.0f)               return AlgiersDistrict::Bouzareah;
    if (x < -280.0f && z >= 185.0f)                             return AlgiersDistrict::Cheraga;
    if (x >= -280.0f && x < -90.0f && z >= 325.0f)              return AlgiersDistrict::OuledFayet;
    if (x > 310.0f && z >= 145.0f)                              return AlgiersDistrict::Birkhadem;

    if (x < -255.0f && z < -90.0f) return AlgiersDistrict::BabElOued;
    if (x < -125.0f && z < -60.0f) return AlgiersDistrict::CasbahLowerStairs;
    if (x > 205.0f && z < -180.0f) return AlgiersDistrict::PortSablettes;
    if (x > 215.0f && z >= -180.0f) return AlgiersDistrict::KoubaHusseinDey;
    if (x < -145.0f && z >= -60.0f && z <= 190.0f) return AlgiersDistrict::DidoucheMourad;
    if (z > 195.0f) return AlgiersDistrict::HydraElBiar;
    if (x > 125.0f && z > -140.0f) return AlgiersDistrict::BoisDesArcades;
    if (x > -20.0f && z < -135.0f) return AlgiersDistrict::ElHammaGarden;
    if (z < -70.0f) return AlgiersDistrict::BelouizdadBelcourt;
    return AlgiersDistrict::ElMadania;
}

const std::vector<DistrictSpawnInfo>& AlgiersWorldData::GetDistrictSpawns()
{
    static const std::vector<DistrictSpawnInfo> kSpawns = {
        { AlgiersDistrict::RiadhElFeth,        "رياض الفتح — مقام الشهيد",    "Riadh El Feth · Maqam",       0.0f,   46.5f,    0.0f, false },
        { AlgiersDistrict::OuledGensMauvais,   "أولاد عباد عيانين (أزقة)",    "Ouled Gens Mauvais Alley",    0.0f,  136.0f,    0.0f, true  },
        { AlgiersDistrict::ElMadania,          "المدنية — مقهى البهجة",       "El Madania · Grand Cafe",   -56.0f,   32.0f,    0.0f, false },
        { AlgiersDistrict::BelouizdadBelcourt, "بلوزداد — بلكور الشعبي",      "Belouizdad · Belcourt",    -108.0f, -195.0f,   35.0f, false },
        { AlgiersDistrict::CasbahLowerStairs,  "القصبة السفلى — ساحة الدروج", "Lower Casbah Steps",       -150.0f, -206.0f,    0.0f, true  },
        { AlgiersDistrict::CasbahHaute,        "القصبة العليا — أزقة ضيقة",   "Upper Casbah Alleys",      -258.0f, -148.0f,  -40.0f, true  },
        { AlgiersDistrict::ElHammaGarden,      "الحامة — حديقة التجارب",      "Jardin d'Essai Hamma",      148.0f, -145.0f,    0.0f, false },
        { AlgiersDistrict::BoisDesArcades,     "غابة الأقواس — مقر الأمن",    "Bois des Arcades · DGSN",    30.0f,   18.0f,  -85.0f, false },
        { AlgiersDistrict::AlgiersBayHorizon,  "خليج الجزائر — الواجهة",      "Bay of Algiers Waterfront",   0.0f, -328.0f,    0.0f, false },
        { AlgiersDistrict::DidoucheMourad,     "ديدوش مراد — ساحة أودان",     "Didouche Mourad · Audin",  -228.5f,   62.0f,   12.0f, false },
        { AlgiersDistrict::BabElOued,          "باب الوادي — الكورنيش",       "Bab El Oued Seafront",     -308.0f, -195.0f,  180.0f, true  },
        { AlgiersDistrict::ClimatDeFrance,     "كليما دو فرانس (أزقة)",       "Climat de France Alleys",  -415.0f, -135.0f,   90.0f, true  },
        { AlgiersDistrict::HydraElBiar,        "حيدرة — الأبيار",             "Hydra · El Biar Heights",   -15.0f,  265.0f,    0.0f, false },
        { AlgiersDistrict::KoubaHusseinDey,    "القبة — الشارع الرئيسي",      "Kouba Boulevard",           295.0f,   85.0f,  -85.0f, false },
        { AlgiersDistrict::PortSablettes,      "ميناء الجزائر — الصابلات",    "Port d'Alger · Sablettes",  288.0f, -248.0f,  -25.0f, false },
        { AlgiersDistrict::ElHarrach,          "الحراش — السوق والأزقة",      "El Harrach Quarter",        438.0f, -172.0f, -120.0f, true  },
        { AlgiersDistrict::HusseinDey,         "حسين داي — شارع طرابلس",      "Hussein Dey Avenue",        422.0f,   32.0f,  175.0f, false },
        { AlgiersDistrict::Ruisseau,           "رويسو — المنحدر التجاري",     "Ruisseau Commercial Hub",   218.0f,   18.0f,  -15.0f, false },
        { AlgiersDistrict::Telemly,            "تيليملي — طريق المنحدرات",    "Telemly Panoramic Ridge",  -185.0f,  158.0f,   45.0f, true  },
        { AlgiersDistrict::BirMouradRais,      "بئر مراد رايس — الساحة",      "Bir Mourad Rais Square",     10.0f,  378.0f,    0.0f, false },
        { AlgiersDistrict::Birkhadem,          "بئر خادم — الحي الجنوبي",     "Birkhadem South Quarter",   248.0f,  358.0f,  -45.0f, true  },
        { AlgiersDistrict::Bouzareah,          "بوزريعة — المرتفعات",         "Bouzareah Mountain Crest", -418.5f,   68.0f,   85.0f, false },
        { AlgiersDistrict::Cheraga,            "الشراقة — الشارع الغربي",     "Cheraga West Strip",       -375.0f,  295.0f,   35.0f, false },
        { AlgiersDistrict::OuledFayet,         "أولاد فايت — حي الشباب",      "Ouled Fayet Avenue",       -190.0f,  388.0f,   10.0f, false },
        { AlgiersDistrict::BordjElKiffan,       "برج الكيفان — الكورنيش والليدو", "Bordj El Kiffan · Lido",  612.0f,  -96.0f,  -90.0f, false },
        { AlgiersDistrict::SidiMhamed,          "سيدي أمحمد — ساحة الشهداء",      "Sidi M'Hamed · Martyrs",   -12.0f,  -95.0f,    0.0f, false },
        { AlgiersDistrict::Bachdjarah,          "باش جراح — سوق الحي الشعبي",     "Bachdjarah Souq",           452.0f,  292.0f,  -30.0f, true  },
        { AlgiersDistrict::ElMouradia,          "المرادية — تلة قصر الشعب",       "El Mouradia Heights",        48.0f,  228.0f,   20.0f, false },
        { AlgiersDistrict::BenAknoun,           "بن عكنون — المرصد الوطني",       "Ben Aknoun Observatory",   -160.0f,  415.0f,   15.0f, false },
        { AlgiersDistrict::ElAchour,            "العاشور — الطريق الوطني",        "El Achour RN31",            135.0f,  470.0f,    0.0f, false },
        { AlgiersDistrict::Draria,              "الدرارية — حي السلام",           "Draria New Town",          -490.0f,  320.0f,   45.0f, false },
        { AlgiersDistrict::OuedSmar,            "وادي السمار — المدينة الجديدة",  "Oued Smar New City",        645.0f,  140.0f,   90.0f, false },
    };
    return kSpawns;
}

std::string AlgiersWorldData::GetDistrictNameAr(AlgiersDistrict d) const
{
    for (const auto& sp : GetDistrictSpawns())
        if (sp.id == d) return sp.nameAr;
    return "الجزائر العاصمة — ولاية 16";
}

std::string AlgiersWorldData::GetDistrictNameEn(AlgiersDistrict d) const
{
    for (const auto& sp : GetDistrictSpawns())
        if (sp.id == d) return sp.nameEn;
    return "ALGIERS · DZ16";
}

Vec3 AlgiersWorldData::SweepAndSlideStaticCollisionsXZ(const Vec3& start, const Vec3& displacement,
                                                               float radius, Vec3& outContactNormal,
                                                               bool& outCollided) const noexcept
{
    Vec3 position = start;
    Vec3 remaining{displacement.x, 0.0f, displacement.z};
    outContactNormal = {};
    outCollided = false;
    if (!std::isfinite(start.x) || !std::isfinite(start.y) || !std::isfinite(start.z) ||
        !std::isfinite(remaining.x) || !std::isfinite(remaining.z) ||
        !std::isfinite(radius) || radius <= 0.0f)
        return position;

    constexpr int kMaxSlideContacts = 3;
    constexpr float kSkinM = 0.0015f;
    for (int iteration = 0; iteration < kMaxSlideContacts; ++iteration)
    {
        const float remainingLength = std::hypot(remaining.x, remaining.z);
        if (remainingLength <= 1.0e-5f) break;

        float earliest = 2.0f;
        Vec3 hitNormal{};
        for (const auto& box : staticColliders_)
        {
            if (position.y > box.max.y + 0.5f || position.y + 1.95f < box.min.y) continue;
            const SweepHitXZ hit = SweepCircleAabbXZ(position, remaining, radius, box);
            if (hit.hit && hit.fraction < earliest)
            {
                earliest = hit.fraction;
                hitNormal = hit.normal;
            }
        }
        if (earliest > 1.0f)
        {
            position += remaining;
            remaining = {};
            break;
        }

        outCollided = true;
        if (outContactNormal.LengthSq() <= 1.0e-10f) outContactNormal = hitNormal;
        const float backoff = std::min(earliest, kSkinM / remainingLength);
        const float safeFraction = std::max(0.0f, earliest - backoff);
        position += remaining * safeFraction;
        position.x += hitNormal.x * kSkinM;
        position.z += hitNormal.z * kSkinM;

        remaining *= (1.0f - earliest);
        const float intoWall = remaining.Dot(hitNormal);
        if (intoWall < 0.0f) remaining -= hitNormal * intoWall;
    }
    // Exhausting the contact budget stops at the last safe position, never tunneling onward.
    return position;
}

Vec3 AlgiersWorldData::ResolveStaticCollisionsXZ(const Vec3& pos, float radius, bool& outCollided,
                                                 bool allowSeaAccess) const noexcept
{
    Vec3 resolved = pos;
    outCollided = false;
    // v15.0.0: Recover immediately from any non-finite coordinates
    if (!std::isfinite(resolved.x) || !std::isfinite(resolved.y) || !std::isfinite(resolved.z))
    {
        resolved = {0.0f, SampleTerrainHeight(0.0f, 46.5f), 46.5f};
        outCollided = true;
        return resolved;
    }
    // v15.0.0: Up to 5-pass Gauss-Seidel corner-safe iterative solver with early-exit!
    // Early-exit cuts open-street CPU cost by ~3x while eliminating narrow-alley corner wedging/tunneling.
    for (int pass = 0; pass < 5; ++pass)
    {
        bool hitPass = false;
        for (const auto& box : staticColliders_)
        {
            if (resolved.y > box.max.y + 0.5f || resolved.y + 1.95f < box.min.y) continue;
            bool hit = false;
            const Vec3 push = box.ResolveCircleXZ(resolved, radius, hit);
            if (hit)
            {
                resolved += push;
                hitPass = true;
                outCollided = true;
            }
        }
        if (!hitPass) break;
    }
    // Preserve the closed coastline except for the on-foot player's narrow Corniche gate.
    const bool seaGate = allowSeaAccess && std::abs(resolved.x) <= 8.0f;
    const float minZ = seaGate ? -418.0f : -342.0f;
    const float clampedX = (allowSeaAccess && resolved.z < -342.0f)
        ? Clamp(resolved.x, -8.0f, 8.0f)
        : Clamp(resolved.x, -700.0f, 756.0f);
    const float clampedZ = Clamp(resolved.z, minZ, 628.0f);
    if (clampedX != resolved.x || clampedZ != resolved.z) outCollided = true;
    resolved.x = clampedX;
    resolved.z = clampedZ;
    return resolved;
}

AlgerianLicensePlate AlgiersWorldData::GenerateWilayaPlate(DeterministicRng& rng, uint8_t vehicleClass, uint8_t wilaya)
{
    AlgerianLicensePlate plate;
    plate.serial5 = static_cast<uint32_t>(rng.RangeInt(100, 99999));
    plate.vehicleClass = vehicleClass;
    // Mix of modern Algerian registration years (14..26)
    plate.yearTwoDigit = static_cast<uint8_t>(rng.RangeInt(16, 26));
    plate.wilayaCode = wilaya;

    char buf[32];
    // Official January 2023 Algerian standard: spaces (no hyphens) between the 3 digit groups
    std::snprintf(buf, sizeof(buf), "%05u %u%02u %02u",
                  plate.serial5,
                  static_cast<unsigned>(plate.vehicleClass),
                  static_cast<unsigned>(plate.yearTwoDigit),
                  static_cast<unsigned>(plate.wilayaCode));
    plate.formatted = buf;
    return plate;
}

void AlgiersWorldData::BuildLandmarks()
{
    landmarks_ = {
        {
            "maqam_echahid", "مقام الشهيد", "Maqam Echahid",
            AlgiersDistrict::RiadhElFeth,
            {36.74583, 3.06972, 118.0},
            {0.0f, 42.0f, 0.0f}, 32.0f, kMaqamTotalHeightM
        },
        {
            "mosque_el_madania", "مسجد النور — المدنية", "Mosquee El Madania",
            AlgiersDistrict::ElMadania,
            {36.74390, 3.06680, 115.0},
            {-88.0f, SampleTerrainHeight(-88.0f, 44.0f), 44.0f}, 22.0f, 34.0f
        },
        {
            "mosque_ketchaoua", "جامع كتشاوة", "Mosquee Ketchaoua",
            AlgiersDistrict::CasbahLowerStairs,
            {36.78510, 3.06060, 26.0},
            {-165.0f, SampleTerrainHeight(-165.0f, -230.0f), -230.0f}, 28.0f, 42.0f
        },
        {
            "cafe_el_bahdja", "مقهى البهجة — بلكور", "Cafe El Bahdja (Belouizdad)",
            AlgiersDistrict::BelouizdadBelcourt,
            {36.74950, 3.06720, 74.0},
            {-54.0f, SampleTerrainHeight(-54.0f, -112.0f), -112.0f}, 14.0f, 15.0f
        },
        {
            "jardin_dessai", "حديقة التجارب الحامة", "Jardin d'Essai du Hamma",
            AlgiersDistrict::ElHammaGarden,
            {36.74780, 3.07620, 22.0},
            {95.0f, SampleTerrainHeight(95.0f, -210.0f), -210.0f}, 65.0f, 18.0f
        },
        {
            "djamaa_el_djazair", "جامع الجزائر الأعظم (المحمدية)", "Djamaa el Djazair (Mohammadia)",
            AlgiersDistrict::AlgiersBayHorizon,
            {36.73583, 3.13806, 12.0},
            {520.0f, 2.0f, -520.0f}, 120.0f, kDjamaaMinaretHeightM
        },
        {
            "grand_cafe_chaabi", "مقهى البهجة الشعبي الكبير", "Grand Cafe Chaabi El Bahdja",
            AlgiersDistrict::RiadhElFeth,
            {36.74620, 3.07090, 118.0},
            {-54.0f, SampleTerrainHeight(-54.0f, 52.0f), 52.0f}, 18.0f, 7.5f
        },
        {
            "didouche_audin", "شارع ديدوش مراد — ساحة أودان", "Rue Didouche Mourad & Grande Poste",
            AlgiersDistrict::DidoucheMourad,
            {36.77120, 3.05890, 62.0},
            {-225.0f, SampleTerrainHeight(-225.0f, 55.0f), 55.0f}, 42.0f, 24.0f
        },
        {
            "bab_el_oued", "ساحة باب الوادي — الكورنيش", "Bab El Oued & Kitani Promenade",
            AlgiersDistrict::BabElOued,
            {36.79110, 3.04980, 18.0},
            {-315.0f, SampleTerrainHeight(-315.0f, -210.0f), -210.0f}, 48.0f, 22.0f
        },
        {
            "hydra_el_biar", "حيدرة — الأبيار", "Hydra - El Biar Heights",
            AlgiersDistrict::HydraElBiar,
            {36.74450, 3.04320, 142.0},
            {-15.0f, SampleTerrainHeight(-15.0f, 265.0f), 265.0f}, 50.0f, 18.0f
        },
        {
            "port_sablettes", "ميناء الجزائر — منتزه الصابلات", "Port d'Alger & Sablettes",
            AlgiersDistrict::PortSablettes,
            {36.74180, 3.09620, 6.0},
            {295.0f, SampleTerrainHeight(295.0f, -255.0f), -255.0f}, 60.0f, 16.0f
        },
        {
            "kouba_hussein_dey", "القبة — حسين داي", "Kouba - Hussein Dey",
            AlgiersDistrict::KoubaHusseinDey,
            {36.72790, 3.08850, 95.0},
            {285.0f, SampleTerrainHeight(285.0f, 45.0f), 45.0f}, 55.0f, 22.0f
        }
    };

    // Add 3 sturdy monument foot plinth colliders (leaving the eternal flame center open to walk inside!)
    for (int i = 0; i < 3; ++i)
    {
        const float angle = DegToRad(static_cast<float>(i) * 120.0f - 90.0f);
        const float rx = std::cos(angle) * 18.5f;
        const float rz = std::sin(angle) * 18.5f;
        staticColliders_.push_back({
            {rx - 3.2f, 41.0f, rz - 3.2f},
            {rx + 3.2f, 52.0f, rz + 3.2f}
        });
    }
}

void AlgiersWorldData::BuildRoadNetwork()
{
    auto wp = [&](float x, float z, float hw, float limit, bool light = false) -> RoadWaypoint
    {
        return {{x, SampleTerrainHeight(x, z), z}, hw, limit, light};
    };

    // 1. Ring Boulevard around Maqam Echahid / Riadh El Feth (closed loop)
    RoadSpline ring;
    ring.id = "boulevard_riadh_el_feth";
    ring.nameAr = "طريق رياض الفتح الدائري";
    ring.nameFr = "Boulevard Riadh El Feth";
    ring.closedLoop = true;
    constexpr int ringPts = 16;
    for (int i = 0; i < ringPts; ++i)
    {
        const float a = (static_cast<float>(i) / ringPts) * kTwoPi;
        const float rx = std::cos(a) * 92.0f;
        const float rz = std::sin(a) * 86.0f;
        ring.waypoints.push_back(wp(rx, rz, 6.2f, 60.0f, (i % 4 == 0)));
    }
    roads_.push_back(std::move(ring));

    // 2. Winding cliffside descent from El Madania to Belouizdad / Mohamed Belouizdad Avenue
    RoadSpline descent;
    descent.id = "chemin_el_madania_belcourt";
    descent.nameAr = "منحدر المدنية — شارع محمد بلوزداد";
    descent.nameFr = "Rampe El Madania - Rue Mohamed Belouizdad";
    descent.closedLoop = true;
    descent.waypoints = {
        wp(   0.0f,  -86.0f, 6.0f, 55.0f, true),
        wp( -68.0f, -118.0f, 5.8f, 50.0f, false),
        wp(-128.0f, -152.0f, 5.6f, 45.0f, false),
        wp(-108.0f, -215.0f, 6.0f, 55.0f, true),
        wp( -25.0f, -268.0f, 6.5f, 65.0f, false),
        wp(  72.0f, -310.0f, 7.2f, 80.0f, true),
        wp( 185.0f, -280.0f, 6.8f, 75.0f, false),
        wp( 190.0f, -165.0f, 6.0f, 60.0f, false),
        wp( 142.0f,  -85.0f, 5.8f, 55.0f, true),
        wp(  92.0f,    0.0f, 6.2f, 60.0f, false),
        wp(  65.0f,  -62.0f, 6.0f, 55.0f, false)
    };
    roads_.push_back(std::move(descent));

    // 3. Southern Diar El Mahcoul <-> Bois des Arcades Grand Boulevard
    RoadSpline southLoop;
    southLoop.id = "avenue_diar_el_mahcoul";
    southLoop.nameAr = "شارع ديار المحصول — غابة الأقواس";
    southLoop.nameFr = "Avenue Diar El Mahcoul";
    southLoop.closedLoop = true;
    southLoop.waypoints = {
        wp(-195.0f,   55.0f, 6.0f, 60.0f, true),
        wp(-120.0f,  155.0f, 6.2f, 65.0f, false),
        wp(   0.0f,  195.0f, 6.8f, 70.0f, true),
        wp( 135.0f,  168.0f, 6.4f, 65.0f, false),
        wp( 215.0f,   65.0f, 6.0f, 60.0f, true),
        wp( 155.0f,  -10.0f, 5.8f, 55.0f, false),
        wp(  92.0f,   45.0f, 5.8f, 50.0f, false),
        wp(   0.0f,   86.0f, 6.2f, 55.0f, true),
        wp( -92.0f,   40.0f, 5.8f, 50.0f, false)
    };
    roads_.push_back(std::move(southLoop));

    // 4. Rue Didouche Mourad -> Place des Martyrs -> Bab El Oued Western Grand Artery
    RoadSpline westArtery;
    westArtery.id = "boulevard_didouche_bab_el_oued";
    westArtery.nameAr = "شارع ديدوش مراد — باب الوادي";
    westArtery.nameFr = "Rue Didouche Mourad - Bab El Oued";
    westArtery.closedLoop = true;
    westArtery.waypoints = {
        wp(-195.0f,   55.0f, 6.5f, 65.0f, true),
        wp(-248.0f,   12.0f, 6.4f, 60.0f, false),
        wp(-288.0f,  -85.0f, 6.4f, 60.0f, true),
        wp(-332.0f, -195.0f, 6.8f, 70.0f, true),
        wp(-275.0f, -278.0f, 7.0f, 80.0f, false),
        wp(-165.0f, -292.0f, 7.2f, 80.0f, true),
        wp(-108.0f, -215.0f, 6.0f, 55.0f, false),
        wp(-128.0f, -152.0f, 5.8f, 50.0f, false),
        wp(-165.0f,  -45.0f, 6.0f, 55.0f, true)
    };
    roads_.push_back(std::move(westArtery));

    // 5. RN11 Coastal Corniche -> Port d'Alger -> Sablettes -> Kouba/Hussein Dey Eastern Ring
    RoadSpline eastCorniche;
    eastCorniche.id = "rn11_sablettes_kouba";
    eastCorniche.nameAr = "الطريق الساحلي RN11 — الصابلات — القبة";
    eastCorniche.nameFr = "Rocade Nord - Sablettes - Kouba";
    eastCorniche.closedLoop = true;
    eastCorniche.waypoints = {
        wp(  72.0f, -310.0f, 7.6f, 95.0f, true),
        wp( 195.0f, -305.0f, 7.8f, 100.0f, false),
        wp( 335.0f, -268.0f, 7.8f, 100.0f, true),
        wp( 365.0f, -135.0f, 7.2f, 85.0f, false),
        wp( 335.0f,   15.0f, 6.8f, 75.0f, true),
        wp( 275.0f,  155.0f, 6.6f, 70.0f, false),
        wp( 195.0f,  195.0f, 6.5f, 70.0f, true),
        wp( 215.0f,   65.0f, 6.2f, 60.0f, false),
        wp( 190.0f, -165.0f, 6.2f, 65.0f, false)
    };
    roads_.push_back(std::move(eastCorniche));

    // 6. Grand Southern Rocade: Hydra <-> El Biar <-> Kouba connector ring!
    RoadSpline hydraRing;
    hydraRing.id = "rocade_hydra_el_biar";
    hydraRing.nameAr = "الطريق الدائري الجنوبي — حيدرة والأبيار";
    hydraRing.nameFr = "Boulevard Hydra - El Biar";
    hydraRing.closedLoop = false;
    hydraRing.waypoints = {
        wp(-248.0f,   12.0f, 6.4f, 65.0f, false),
        wp(-265.0f,  175.0f, 6.8f, 75.0f, true),
        wp(-145.0f,  282.0f, 7.2f, 85.0f, false),
        wp(   0.0f,  308.0f, 7.4f, 90.0f, true),
        wp( 148.0f,  278.0f, 7.2f, 85.0f, false),
        wp( 275.0f,  155.0f, 6.8f, 75.0f, true)
    };
    roads_.push_back(std::move(hydraRing));

    // 7. v7.0.0 — Iconic Narrow Sunlit Alley: Ouled Gens Mauvais (أولاد عباد عيانين, matches Dzair refs!)
    RoadSpline ouledAlley;
    ouledAlley.id = "zankat_ouled_gens_mauvais";
    ouledAlley.nameAr = "شارع بلدية أولاد عباد عيانين";
    ouledAlley.nameFr = "Rue Ouled Gens Mauvais";
    ouledAlley.closedLoop = false;
    ouledAlley.waypoints = {
        wp(  0.0f,   86.0f, 3.6f, 40.0f, false),
        wp(  0.0f,  136.0f, 3.4f, 35.0f, false),
        wp(  0.0f,  195.0f, 3.6f, 40.0f, false),
        wp(  0.0f,  260.0f, 4.0f, 45.0f, false),
        wp(  0.0f,  308.0f, 4.5f, 50.0f, false),
    };
    roads_.push_back(std::move(ouledAlley));

    // 8. v7.0.0 — Outer Grand Southern Beltway: Bir Mourad Rais <-> Birkhadem <-> Ouled Fayet <-> Cheraga!
    RoadSpline southOuter;
    southOuter.id = "rocade_sud_alger";
    southOuter.nameAr = "الطريق الجنوبي — بئر مراد رايس — بئر خادم — الشراقة";
    southOuter.nameFr = "Rocade Sud - Birkhadem - Ouled Fayet - Cheraga";
    southOuter.closedLoop = false;
    southOuter.waypoints = {
        wp(-265.0f,  175.0f, 6.2f, 70.0f, false),
        wp(-385.0f,  295.0f, 6.4f, 75.0f, true),
        wp(-195.0f,  395.0f, 6.6f, 80.0f, false),
        wp(   8.0f,  392.0f, 6.8f, 80.0f, true),
        wp( 245.0f,  368.0f, 6.4f, 75.0f, true),
        wp( 365.0f,  220.0f, 6.2f, 70.0f, false),
        wp( 275.0f,  155.0f, 6.2f, 70.0f, false),
    };
    roads_.push_back(std::move(southOuter));

    // 9. v7.0.0 — Western Crest & Narrow Alleys: Climat de France <-> Bouzareah <-> Cheraga!
    RoadSpline westCrest;
    westCrest.id = "bouzareah_climat_de_france";
    westCrest.nameAr = "بوزريعة — كليما دو فرانس";
    westCrest.nameFr = "Boulevard Bouzareah - Climat de France";
    westCrest.closedLoop = false;
    westCrest.waypoints = {
        wp(-332.0f, -195.0f, 5.2f, 55.0f, false),
        wp(-425.0f, -135.0f, 3.8f, 40.0f, false), // Narrow Climat de France alley!
        wp(-422.0f,   55.0f, 5.4f, 60.0f, true),  // Bouzareah crest
        wp(-385.0f,  295.0f, 6.0f, 65.0f, false),
    };
    roads_.push_back(std::move(westCrest));

    // 10. v7.0.0 — Eastern Industrial & Market Corridor: Sablettes <-> El Harrach <-> Hussein Dey!
    RoadSpline eastHarrach;
    eastHarrach.id = "el_harrach_hussein_dey";
    eastHarrach.nameAr = "الحراش — حسين داي";
    eastHarrach.nameFr = "Avenue El Harrach - Hussein Dey";
    eastHarrach.closedLoop = false;
    eastHarrach.waypoints = {
        wp( 335.0f, -268.0f, 6.2f, 75.0f, false),
        wp( 445.0f, -172.0f, 4.2f, 45.0f, true),  // Tight bustling El Harrach strip
        wp( 435.0f,   32.0f, 5.8f, 65.0f, true),  // Hussein Dey Ave de Tripoli
        wp( 365.0f,  220.0f, 6.0f, 70.0f, false),
    };
    roads_.push_back(std::move(eastHarrach));

    // 11. v7.0.0 — Narrow Historic Upper Casbah Alley connecting Didouche <-> Bab El Oued!
    RoadSpline casbahAlley;
    casbahAlley.id = "zankat_casbah_haute";
    casbahAlley.nameAr = "زنقة القصبة العليا";
    casbahAlley.nameFr = "Ruelle Casbah Haute";
    casbahAlley.closedLoop = false;
    casbahAlley.waypoints = {
        wp(-195.0f,  -95.0f, 3.3f, 30.0f, false),
        wp(-258.0f, -148.0f, 3.2f, 30.0f, false),
        wp(-332.0f, -195.0f, 3.6f, 35.0f, false),
    };
    roads_.push_back(std::move(casbahAlley));

    // 12. v7.0.0 — Ruisseau & Telemly Cross-Links (fast direct shortcuts between districts!)
    RoadSpline crossTelemly;
    crossTelemly.id = "telemly_ruisseau_link";
    crossTelemly.nameAr = "طريق تيليملي — رويسو";
    crossTelemly.nameFr = "Boulevard Telemly";
    crossTelemly.closedLoop = false;
    crossTelemly.waypoints = {
        wp(-195.0f,   55.0f, 4.4f, 45.0f, false),
        wp(-185.0f,  158.0f, 3.9f, 40.0f, false),
        wp(-145.0f,  282.0f, 4.6f, 50.0f, false),
    };
    roads_.push_back(std::move(crossTelemly));

    // 13. v20.2.0 — Bordj El Kiffan Corniche: Sablettes RN11 -> Dergana coast highway (Plage du Lido!)
    RoadSpline bekCorniche;
    bekCorniche.id = "rn24_bordj_el_kiffan_corniche";
    bekCorniche.nameAr = "الكورنيش — برج الكيفان — الشاطئ";
    bekCorniche.nameFr = "Corniche Bordj El Kiffan - Plage du Lido";
    bekCorniche.closedLoop = false;
    bekCorniche.waypoints = {
        wp( 335.0f, -268.0f, 7.4f, 95.0f, true),
        wp( 432.0f, -250.0f, 7.4f, 95.0f, false),
        wp( 522.0f, -213.0f, 7.6f, 95.0f, true),
        wp( 600.0f, -172.0f, 7.6f, 95.0f, true),
        wp( 668.0f, -118.0f, 7.2f, 90.0f, false),
        wp( 706.0f,  -52.0f, 6.8f, 85.0f, true),
    };
    roads_.push_back(std::move(bekCorniche));

    // 14. v20.2.0 — Bordj El Kiffan town spine (Cité Clair Matin -> Ottoman fort -> Dergana)
    RoadSpline bekSpine;
    bekSpine.id = "bek_traite_dartigues";
    bekSpine.nameAr = "شارع برج الكيفان — عين البنيان";
    bekSpine.nameFr = "Boulevard Mohamed V - Bordj El Kiffan";
    bekSpine.closedLoop = false;
    bekSpine.waypoints = {
        wp( 478.0f,  -18.0f, 5.8f, 60.0f, true),
        wp( 556.0f,    6.0f, 5.8f, 60.0f, false),
        wp( 628.0f,   -2.0f, 6.0f, 60.0f, true),
        wp( 700.0f,   55.0f, 6.0f, 65.0f, false),
        wp( 715.0f,  122.0f, 5.6f, 60.0f, false),
    };
    roads_.push_back(std::move(bekSpine));

    // 15. v20.2.0 — Sidi M'Hamed downtown spine (Martyrs Square -> Belcourt ring)
    RoadSpline sidiMhamed;
    sidiMhamed.id = "bek_sidi_mhamed_boulevard";
    sidiMhamed.nameAr = "جادة سيدي أمحمد — ساحة الشهداء";
    sidiMhamed.nameFr = "Boulevard Sidi M'Hamed - Place des Martyrs";
    sidiMhamed.closedLoop = false;
    sidiMhamed.waypoints = {
        wp(  -8.0f,  -62.0f, 5.6f, 55.0f, true),
        wp(   0.0f, -100.0f, 5.4f, 50.0f, false),
        wp(   6.0f, -132.0f, 5.2f, 50.0f, true),
        wp(  18.0f, -168.0f, 5.6f, 55.0f, false),
        wp(  36.0f, -205.0f, 6.0f, 60.0f, true),
    };
    roads_.push_back(std::move(sidiMhamed));

    // 16. v20.2.0 — Draria -> Ben Aknoun southern expressway link (new-town connector)
    RoadSpline drariaLink;
    drariaLink.id = "draria_benaknoun_link";
    drariaLink.nameAr = "الطريق الرابط بين الدرارية وبن عكنون";
    drariaLink.nameFr = "Rocade Draria - Ben Aknoun";
    drariaLink.closedLoop = false;
    drariaLink.waypoints = {
        wp(-278.0f,  192.0f, 6.4f, 75.0f, true),
        wp(-375.0f,  246.0f, 6.6f, 80.0f, false),
        wp(-475.0f,  310.0f, 6.8f, 85.0f, true),
        wp(-556.0f,  384.0f, 7.0f, 90.0f, false),
    };
    roads_.push_back(std::move(drariaLink));

    // v22.0.0 — Sunny Sablettes seafront spur: a short new coastal access road,
    // branching east from RN11 toward the open waterfront promenade.
    RoadSpline sablettesSpur;
    sablettesSpur.id = "sablettes_summer_coast_spur";
    sablettesSpur.nameAr = "طريق الصابلات الصيفي إلى الواجهة البحرية";
    sablettesSpur.nameFr = "Accès estival à la promenade des Sablettes";
    sablettesSpur.closedLoop = false;
    sablettesSpur.waypoints = {
        wp( 198.0f, -305.0f, 6.2f, 60.0f, false),
        wp( 244.0f, -325.0f, 6.2f, 55.0f, false),
        wp( 296.0f, -339.0f, 6.0f, 50.0f, true),
        wp( 350.0f, -347.0f, 5.8f, 45.0f, false),
        wp( 404.0f, -351.0f, 5.6f, 40.0f, false),
    };
    roads_.push_back(std::move(sablettesSpur));
}

void AlgiersWorldData::BuildSpeedBumpsAndStairs()
{
    auto addBump = [&](float x, float z, float dx, float dz, float width)
    {
        const Vec2 dir = Vec2{dx, dz}.Normalized();
        speedBumps_.push_back({{x, 0.0f, z}, dir, width, 0.90f, 0.085f});
    };

    // Authentic yellow/black Algerian "dodanes" near Maqam Echahid plaza, mosque & Cafe El Bahdja
    addBump(  0.0f,  -86.0f,  1.0f,  0.0f, 11.5f);
    addBump(  0.0f,   86.0f,  1.0f,  0.0f, 11.5f);
    addBump(-68.0f, -118.0f, -0.8f, -0.6f, 10.5f);
    addBump(-92.0f,   24.0f,  0.0f,  1.0f, 10.5f);
    addBump( 92.0f,  -24.0f,  0.0f,  1.0f, 10.5f);
    addBump( -25.0f, -268.0f, 0.9f, -0.4f, 12.0f);

    // Authentic Algiers stepped staircases (droudj):
    // 1. Ketchaoua Mosque 23-step monumental entrance staircase (exact Wikipedia count!)
    {
        StaircaseDef s;
        s.bottomCenter = {-165.0f, SampleTerrainHeight(-165.0f, -214.0f), -214.0f};
        s.forwardXZ = {0.0f, -1.0f};
        s.widthM = 9.5f;
        s.stepCount = 23;
        s.stepRiseM = 0.165f;
        s.stepRunM = 0.34f;
        staircases_.push_back(s);
    }
    // 2. Casbah stepped narrow alley (Zankat El Bahdja)
    {
        StaircaseDef s;
        s.bottomCenter = {-192.0f, SampleTerrainHeight(-192.0f, -178.0f), -178.0f};
        s.forwardXZ = Vec2{-0.35f, 0.93f}.Normalized();
        s.widthM = 3.4f;
        s.stepCount = 34;
        s.stepRiseM = 0.17f;
        s.stepRunM = 0.31f;
        staircases_.push_back(s);
    }
    // 3. Riadh El Feth grand steps approaching Maqam Echahid esplanade from the South
    {
        StaircaseDef s;
        s.bottomCenter = {0.0f, SampleTerrainHeight(0.0f, 64.0f), 64.0f};
        s.forwardXZ = {0.0f, -1.0f};
        s.widthM = 18.0f;
        s.stepCount = 12;
        s.stepRiseM = 0.15f;
        s.stepRunM = 0.42f;
        staircases_.push_back(s);
    }
    // 4. Belouizdad shortcut staircase linking upper El Madania down to Cafe El Bahdja
    {
        StaircaseDef s;
        s.bottomCenter = {-42.0f, SampleTerrainHeight(-42.0f, -104.0f), -104.0f};
        s.forwardXZ = Vec2{0.35f, 0.93f}.Normalized();
        s.widthM = 3.8f;
        s.stepCount = 28;
        s.stepRiseM = 0.165f;
        s.stepRunM = 0.32f;
        staircases_.push_back(s);
    }
}

void AlgiersWorldData::BuildNeighborhoods()
{
    DeterministicRng rng(0x16A16E45ULL, 16ULL);

    const ColorRGBA shutterPalette[] = {
        ColorRGBA::FromSRGB8(14, 108, 198),  // Iconic Algiers cobalt blue shutters
        ColorRGBA::FromSRGB8(18, 148, 168),  // Mediterranean turquoise
        ColorRGBA::FromSRGB8(16, 134, 86),   // Algerian emerald green
        ColorRGBA::FromSRGB8(28, 76, 152),   // Deep navy balcony iron
    };

    const ColorRGBA facadePalette[] = {
        ColorRGBA::FromSRGB8(248, 246, 240), // Sunlit El Bahdja pure whitewash
        ColorRGBA::FromSRGB8(246, 236, 214), // Warm Algiers cream plaster
        ColorRGBA::FromSRGB8(242, 224, 192), // Soft sunlit ochre limestone
        ColorRGBA::FromSRGB8(236, 242, 246), // Crisp coastal white-blue lime
    };

    auto isSiteClear = [&](float x, float z, float bRad, bool isLandmark) -> bool
    {
        // Keep away from Maqam Echahid monument terrace (r=44m), Grand Cafe (-56, 20), DGSN HQ (56, 18)
        if (std::hypot(x, z) < 46.0f + bRad) return false;
        if (std::hypot(x - (-56.0f), z - 20.0f) < 16.0f + bRad) return false;
        if (std::hypot(x -   56.0f,  z - 18.0f) < 15.0f + bRad) return false;

        // Keep strictly clear of ALL 6 road arteries (every road lane + sidewalk margin!)
        const float roadMargin = isLandmark ? 4.5f : 2.8f;
        for (const auto& r : roads_)
        {
            const size_t n = r.waypoints.size();
            if (n < 2) continue;
            const size_t segCount = r.closedLoop ? n : (n - 1);
            for (size_t i = 0; i < segCount; ++i)
            {
                const auto& a = r.waypoints[i];
                const auto& c = r.waypoints[(i + 1) % n];
                const float dx = c.pos.x - a.pos.x;
                const float dz = c.pos.z - a.pos.z;
                const float l2 = dx * dx + dz * dz;
                const float t = (l2 > 1e-5f)
                    ? Clamp(((x - a.pos.x) * dx + (z - a.pos.z) * dz) / l2, 0.0f, 1.0f)
                    : 0.0f;
                const float d = std::hypot(x - (a.pos.x + dx * t), z - (a.pos.z + dz * t));
                const float hw = std::max(a.halfWidthM, c.halfWidthM);
                if (d < bRad + hw + roadMargin) return false;
            }
        }

        // Keep strictly clear of EVERY previously placed building (zero fused/overlapping walls!)
        for (const auto& other : buildings_)
        {
            const float oRad = 0.5f * std::max(other.sizeM.x, other.sizeM.z);
            const float gap = (other.archetype == BuildingArchetype::NeighborhoodMosque ||
                               other.archetype == BuildingArchetype::KetchaouaLandmarkMosque) ? 6.0f : 3.2f;
            if (std::hypot(x - other.position.x, z - other.position.z) < bRad + oRad + gap)
                return false;
        }
        return true;
    };

    auto pushBuilding = [&](const std::string& id, BuildingArchetype arch, float x, float z,
                            float yaw, Vec3 size, int floors, bool cafe, bool graffiti)
    {
        const bool isMosque = (arch == BuildingArchetype::NeighborhoodMosque ||
                               arch == BuildingArchetype::KetchaouaLandmarkMosque);
        const float bRad = 0.5f * std::max(size.x, size.z);
        if (!isSiteClear(x, z, bRad, isMosque))
        {
            bool found = false;
            for (int ring = 1; ring <= 14 && !found; ++ring)
            {
                const float rad = ring * 4.5f;
                for (int k = 0; k < 16; ++k)
                {
                    const float ang = k * (kTwoPi / 16.0f);
                    const float tx = x + std::cos(ang) * rad;
                    const float tz = z + std::sin(ang) * rad;
                    if (tz < -325.0f) continue; // Keep out of the Mediterranean Sea!
                    if (isSiteClear(tx, tz, bRad, isMosque))
                    {
                        x = tx;
                        z = tz;
                        found = true;
                        break;
                    }
                }
            }
            if (!found && !isMosque) return; // Never spawn a building overlapping a road or mosque!
        }

        const float y = SampleTerrainHeight(x, z);
        BuildingPlacement b;
        b.id = id;
        b.archetype = arch;
        b.district = QueryDistrict(x, z);
        b.position = {x, y, z};
        b.yawRad = yaw;
        b.sizeM = size;
        b.floors = floors;
        b.acUnitCount = isMosque ? 0 : rng.RangeInt(floors, floors * 3);
        b.balconyCount = floors * 2;
        b.hasCafeAwning = cafe;
        b.hasGraffitiWall = graffiti;
        b.graffitiVariant = rng.RangeInt(0, 2);
        b.facadeTint = facadePalette[rng.RangeInt(0, 3)];
        b.shutterColor = shutterPalette[rng.RangeInt(0, 3)];

        // Conservative rotated AABB on XZ
        const float c = std::abs(std::cos(yaw));
        const float s = std::abs(std::sin(yaw));
        const float hx = 0.5f * (size.x * c + size.z * s);
        const float hz = 0.5f * (size.x * s + size.z * c);
        b.bounds = {{x - hx, y - 2.5f, z - hz}, {x + hx, y + size.y, z + hz}};
        // Walkable mosques use hollow 4-wall perimeter OBB colliders so players can freely enter the prayer hall!
        if (!isMosque)
        {
            staticColliders_.push_back(b.bounds);
        }
        buildings_.push_back(std::move(b));
    };

    // v7.0.0: Mosques completely closed & replaced with authentic weathered Algerian blocks when kMosquesVisible == false!
    if constexpr (kMosquesVisible)
    {
        pushBuilding("mosque_el_madania_main", BuildingArchetype::NeighborhoodMosque,
                     -136.0f, 82.0f, DegToRad(15.0f), {22.0f, 16.0f, 20.0f}, 2, false, false);
        pushBuilding("mosque_ketchaoua_casbah", BuildingArchetype::KetchaouaLandmarkMosque,
                     -165.0f, -238.0f, 0.0f, {26.0f, 21.0f, 30.0f}, 2, false, false);
        pushBuilding("mosque_belouizdad_east", BuildingArchetype::NeighborhoodMosque,
                     128.0f, -155.0f, DegToRad(-28.0f), {20.0f, 15.0f, 18.0f}, 2, false, false);
    }
    else
    {
        pushBuilding("el_madania_plaza_apt", BuildingArchetype::HaussmannApartment,
                     -136.0f, 82.0f, DegToRad(15.0f), {15.5f, 16.5f, 12.5f}, 4, true, false);
        pushBuilding("casbah_steps_arcade", BuildingArchetype::CasbahTerracedHouse,
                     -165.0f, -242.0f, 0.0f, {14.5f, 14.0f, 12.0f}, 4, true, true);
        pushBuilding("belouizdad_east_hanout", BuildingArchetype::HanoutGroceryBlock,
                     128.0f, -155.0f, DegToRad(-28.0f), {15.0f, 15.0f, 12.0f}, 4, true, true);
    }

    // Signature Cafe El Bahdja corner & neighborhood hanout
    pushBuilding("cafe_el_bahdja_flagship", BuildingArchetype::CafeElBahdjaCorner,
                 -34.0f, -142.0f, DegToRad(26.0f), {16.0f, 15.5f, 12.5f}, 4, true, true);
    pushBuilding("hanout_el_madania_01", BuildingArchetype::HanoutGroceryBlock,
                 -34.0f, 118.0f, DegToRad(4.0f), {15.0f, 16.0f, 12.0f}, 4, true, true);
    pushBuilding("hanout_belcourt_02", BuildingArchetype::HanoutGroceryBlock,
                 46.0f, -118.0f, DegToRad(-20.0f), {15.5f, 18.0f, 12.0f}, 5, true, true);

    // Dense Haussmannian / Neo-Moorish Algiers avenue blocks framing Riadh El Feth & El Madania
    constexpr int numRingBlocks = 14;
    for (int i = 0; i < numRingBlocks; ++i)
    {
        const float a = (static_cast<float>(i) / numRingBlocks) * kTwoPi + 0.14f;
        const float dist = 128.0f + rng.Range(-8.0f, 18.0f);
        const float bx = std::cos(a) * dist;
        const float bz = std::sin(a) * dist;
        // Skip overlaps near mosques or key roads
        if (std::hypot(bx + 118.0f, bz - 38.0f) < 34.0f) continue;
        if (SampleSurfaceType(bx, bz) == SurfaceType::Asphalt) continue;

        const int fl = rng.RangeInt(3, 6);
        const float w = rng.Range(13.0f, 19.0f);
        const float d = rng.Range(11.0f, 14.5f);
        const bool isCafe = (i % 3 == 0);
        const bool isGraf = (i % 2 == 0);
        pushBuilding("haussmann_ring_" + std::to_string(i),
                     isCafe ? BuildingArchetype::CafeElBahdjaCorner : BuildingArchetype::HaussmannApartment,
                     bx, bz, -a + kHalfPi, {w, fl * 3.55f + 1.8f, d}, fl, isCafe, isGraf);
    }

    // Authentic stepped Casbah terraced houses flanking Zankat El Bahdja (north-west)
    for (int row = 0; row < 4; ++row)
    {
        for (int side = -1; side <= 1; side += 2)
        {
            const float cx = -212.0f + side * 14.5f + row * 4.5f;
            const float cz = -125.0f - row * 19.0f;
            if (SampleSurfaceType(cx, cz) == SurfaceType::Asphalt) continue;
            const int fl = rng.RangeInt(2, 4);
            pushBuilding("casbah_house_" + std::to_string(row) + "_" + (side < 0 ? "L" : "R"),
                         BuildingArchetype::CasbahTerracedHouse,
                         cx, cz, DegToRad(side < 0 ? 18.0f : -162.0f),
                         {10.5f, fl * 3.1f + 1.2f, 11.0f}, fl, (row == 1), true);
        }
    }

    // Belouizdad / Belcourt vibrant commercial strip with murals & cafes
    for (int i = 0; i < 10; ++i)
    {
        const float bx = -135.0f + i * 28.0f;
        const float bz = -190.0f - (i % 2) * 38.0f;
        if (std::hypot(bx + 165.0f, bz + 238.0f) < 38.0f) continue;
        if (SampleSurfaceType(bx, bz) == SurfaceType::Asphalt) continue;
        const int fl = rng.RangeInt(4, 6);
        pushBuilding("belcourt_block_" + std::to_string(i),
                     (i % 2 == 0) ? BuildingArchetype::HanoutGroceryBlock : BuildingArchetype::HaussmannApartment,
                     bx, bz, DegToRad(rng.Range(-14.0f, 14.0f)),
                     {14.5f, fl * 3.5f + 1.6f, 12.0f}, fl, (i % 3 == 1), true);
    }

    // Street Kiosks (tabac/journaux/café express) symmetrically framing the north plaza
    pushBuilding("kiosk_riadh_west", BuildingArchetype::KioskNewsstand,
                 -68.0f, -14.0f, DegToRad(40.0f), {3.8f, 2.9f, 2.8f}, 1, true, false);
    pushBuilding("kiosk_riadh_east", BuildingArchetype::KioskNewsstand,
                 68.0f, -14.0f, DegToRad(-40.0f), {3.8f, 2.9f, 2.8f}, 1, true, false);

    // =========================================================================
    // FULL ALGIERS CAPITAL CITY EXPANSION: Didouche Mourad, Bab El Oued, Hydra, Kouba & Sablettes!
    // =========================================================================
    // Didouche Mourad & Place Audin Haussmann boulevard
    for (int i = 0; i < 8; ++i)
    {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        const float bx = -222.0f + side * 24.0f - (i / 2) * 10.0f;
        const float bz =  105.0f - (i / 2) * 44.0f;
        if (SampleSurfaceType(bx, bz) == SurfaceType::Asphalt) continue;
        const int fl = rng.RangeInt(4, 6);
        pushBuilding("didouche_" + std::to_string(i),
                     (i % 3 == 0) ? BuildingArchetype::CafeElBahdjaCorner : BuildingArchetype::HaussmannApartment,
                     bx, bz, DegToRad(side < 0 ? 78.0f : -102.0f),
                     {16.0f, fl * 3.6f + 2.0f, 12.5f}, fl, (i % 3 == 0), (i % 2 == 1));
    }
    // Bab El Oued popular coastal quarter (mosques closed & hidden when kMosquesVisible == false!)
    if constexpr (kMosquesVisible)
    {
        pushBuilding("mosque_bab_el_oued", BuildingArchetype::NeighborhoodMosque,
                     -302.0f, -215.0f, DegToRad(12.0f), {21.0f, 16.0f, 19.0f}, 2, false, false);
    }
    else
    {
        pushBuilding("babeloued_corner_cafe", BuildingArchetype::CafeElBahdjaCorner,
                     -302.0f, -215.0f, DegToRad(12.0f), {14.5f, 15.5f, 12.0f}, 4, true, true);
    }
    for (int i = 0; i < 10; ++i)
    {
        const float bx = -362.0f + (i % 5) * 32.0f;
        const float bz = -152.0f - (i / 5) * 98.0f;
        if (std::hypot(bx + 302.0f, bz + 215.0f) < 34.0f) continue;
        if (SampleSurfaceType(bx, bz) == SurfaceType::Asphalt) continue;
        const int fl = rng.RangeInt(3, 5);
        pushBuilding("babeloued_" + std::to_string(i),
                     (i % 3 == 0) ? BuildingArchetype::CasbahTerracedHouse : BuildingArchetype::HanoutGroceryBlock,
                     bx, bz, DegToRad(rng.Range(-15.0f, 15.0f)),
                     {13.5f, fl * 3.4f + 1.5f, 11.5f}, fl, (i % 2 == 0), true);
    }
    // Hydra & El Biar elevated southern residential avenue blocks
    for (int i = 0; i < 10; ++i)
    {
        const float bx = -195.0f + i * 44.0f;
        const float bz =  242.0f + ((i % 2 == 0) ? -14.0f : 28.0f);
        if (SampleSurfaceType(bx, bz) == SurfaceType::Asphalt) continue;
        const int fl = rng.RangeInt(3, 5);
        pushBuilding("hydra_elbiar_" + std::to_string(i),
                     (i % 2 == 0) ? BuildingArchetype::HaussmannApartment : BuildingArchetype::CafeElBahdjaCorner,
                     bx, bz, DegToRad(rng.Range(-12.0f, 12.0f)),
                     {15.5f, fl * 3.5f + 1.8f, 12.5f}, fl, (i % 4 == 0), false);
    }
    // Kouba, Hussein Dey & Sablettes eastern waterfront quarter
    for (int i = 0; i < 10; ++i)
    {
        const float bx = 252.0f + (i % 2) * 56.0f;
        const float bz = 115.0f - (i / 2) * 82.0f;
        if (SampleSurfaceType(bx, bz) == SurfaceType::Asphalt) continue;
        const int fl = rng.RangeInt(4, 6);
        pushBuilding("kouba_sablettes_" + std::to_string(i),
                     (i % 3 == 0) ? BuildingArchetype::HanoutGroceryBlock : BuildingArchetype::HaussmannApartment,
                     bx, bz, DegToRad(i % 2 == 0 ? -85.0f : 95.0f),
                     {15.8f, fl * 3.55f + 1.8f, 12.2f}, fl, (i % 3 == 1), (i % 2 == 0));
    }

    // =========================================================================
    // v7.0.0 — 12 NEW DRIVABLE DISTRICTS + INTIMATE NARROW SUNLIT ALLEYWAYS!
    // =========================================================================
    // A. Ouled Gens Mauvais (أولاد عباد عيانين) — tight Dzair-style sunlit ochre alley (z=108..178)
    for (int row = 0; row < 4; ++row)
    {
        for (int side = -1; side <= 1; side += 2)
        {
            const float ax = side * 12.4f;
            const float az = 108.0f + row * 19.5f;
            const int fl = (row % 2 == 0) ? 4 : 3;
            pushBuilding("ouled_alley_" + std::to_string(row) + (side < 0 ? "_L" : "_R"),
                         (row % 2 == 0) ? BuildingArchetype::HanoutGroceryBlock : BuildingArchetype::CasbahTerracedHouse,
                         ax, az, DegToRad(side < 0 ? 90.0f : -90.0f),
                         {9.6f, fl * 3.35f + 1.2f, 11.2f}, fl, (row == 1), true);
        }
    }
    // B. Climat de France & Bouzareah tight western stepped quarters
    for (int i = 0; i < 8; ++i)
    {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        const float bx = -424.0f + side * 14.8f;
        const float bz = -168.0f + (i / 2) * 34.0f;
        const int fl = rng.RangeInt(3, 5);
        pushBuilding("climat_france_" + std::to_string(i),
                     (i % 2 == 0) ? BuildingArchetype::CasbahTerracedHouse : BuildingArchetype::HanoutGroceryBlock,
                     bx, bz, DegToRad(side < 0 ? 90.0f : -90.0f),
                     {10.8f, fl * 3.3f + 1.4f, 11.4f}, fl, (i == 2 || i == 5), true);
    }
    for (int i = 0; i < 6; ++i)
    {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        const float bx = -422.0f + side * 20.0f;
        const float bz = 18.0f + (i / 2) * 48.0f;
        const int fl = rng.RangeInt(3, 5);
        pushBuilding("bouzareah_" + std::to_string(i),
                     BuildingArchetype::HaussmannApartment,
                     bx, bz, DegToRad(side < 0 ? 85.0f : -95.0f),
                     {13.5f, fl * 3.4f + 1.6f, 11.5f}, fl, (i % 3 == 0), false);
    }
    // C. El Harrach & Hussein Dey dense eastern market & tight alleyways
    for (int i = 0; i < 8; ++i)
    {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        const float bx = 442.0f + side * 16.5f;
        const float bz = -205.0f + (i / 2) * 42.0f;
        const int fl = rng.RangeInt(3, 5);
        pushBuilding("elharrach_" + std::to_string(i),
                     (i % 3 == 0) ? BuildingArchetype::CafeElBahdjaCorner : BuildingArchetype::HanoutGroceryBlock,
                     bx, bz, DegToRad(side < 0 ? 90.0f : -90.0f),
                     {11.5f, fl * 3.35f + 1.4f, 11.5f}, fl, (i % 3 == 0), true);
    }
    for (int i = 0; i < 6; ++i)
    {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        const float bx = 432.0f + side * 20.0f;
        const float bz = -10.0f + (i / 2) * 52.0f;
        const int fl = rng.RangeInt(4, 6);
        pushBuilding("husseindey_" + std::to_string(i),
                     (i % 2 == 0) ? BuildingArchetype::HaussmannApartment : BuildingArchetype::HanoutGroceryBlock,
                     bx, bz, DegToRad(side < 0 ? 90.0f : -90.0f),
                     {13.8f, fl * 3.5f + 1.6f, 11.8f}, fl, (i == 1), true);
    }
    // D. Cheraga, Ouled Fayet, Bir Mourad Rais & Birkhadem grand southern beltway quarters!
    for (int i = 0; i < 6; ++i)
    {
        const float bx = -428.0f + (i % 3) * 46.0f;
        const float bz = 328.0f + (i / 3) * 44.0f;
        const int fl = rng.RangeInt(3, 5);
        pushBuilding("cheraga_" + std::to_string(i),
                     (i % 2 == 0) ? BuildingArchetype::CafeElBahdjaCorner : BuildingArchetype::HaussmannApartment,
                     bx, bz, DegToRad(rng.Range(-15.0f, 15.0f)),
                     {14.0f, fl * 3.45f + 1.5f, 12.0f}, fl, (i % 2 == 0), false);
    }
    for (int i = 0; i < 6; ++i)
    {
        const float bx = -245.0f + (i % 3) * 48.0f;
        const float bz = 428.0f + (i / 3) * 38.0f;
        const int fl = rng.RangeInt(4, 5);
        pushBuilding("ouledfayet_" + std::to_string(i),
                     BuildingArchetype::HaussmannApartment,
                     bx, bz, DegToRad(rng.Range(-10.0f, 10.0f)),
                     {14.0f, fl * 3.45f + 1.6f, 11.8f}, fl, (i == 0), true);
    }
    for (int i = 0; i < 6; ++i)
    {
        const float bx = -48.0f + (i % 3) * 48.0f;
        const float bz = 425.0f + (i / 3) * 38.0f;
        const int fl = rng.RangeInt(4, 6);
        pushBuilding("birmourad_" + std::to_string(i),
                     (i % 3 == 1) ? BuildingArchetype::CafeElBahdjaCorner : BuildingArchetype::HanoutGroceryBlock,
                     bx, bz, DegToRad(rng.Range(-12.0f, 12.0f)),
                     {14.2f, fl * 3.5f + 1.6f, 12.0f}, fl, (i == 1), true);
    }
    for (int i = 0; i < 6; ++i)
    {
        const float bx = 195.0f + (i % 3) * 46.0f;
        const float bz = 408.0f + (i / 3) * 38.0f;
        const int fl = rng.RangeInt(3, 5);
        pushBuilding("birkhadem_" + std::to_string(i),
                     (i % 2 == 0) ? BuildingArchetype::CasbahTerracedHouse : BuildingArchetype::HanoutGroceryBlock,
                     bx, bz, DegToRad(rng.Range(-15.0f, 15.0f)),
                     {13.0f, fl * 3.35f + 1.4f, 11.5f}, fl, (i == 2), true);
    }
    // E. Upper Casbah & Telemly narrow hillside houses
    for (int i = 0; i < 6; ++i)
    {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        const float bx = -245.0f - (i / 2) * 20.0f + side * 12.0f;
        const float bz = -126.0f - (i / 2) * 18.0f - side * 9.0f;
        const int fl = rng.RangeInt(2, 4);
        pushBuilding("casbah_haute_" + std::to_string(i),
                     BuildingArchetype::CasbahTerracedHouse,
                     bx, bz, DegToRad(side < 0 ? 40.0f : -140.0f),
                     {9.5f, fl * 3.2f + 1.2f, 9.8f}, fl, (i == 3), true);
    }
    for (int i = 0; i < 4; ++i)
    {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        const float bx = -182.0f + side * 16.5f;
        const float bz = 142.0f + (i / 2) * 36.0f;
        const int fl = rng.RangeInt(3, 5);
        pushBuilding("telemly_" + std::to_string(i),
                     BuildingArchetype::HanoutGroceryBlock,
                     bx, bz, DegToRad(side < 0 ? 80.0f : -100.0f),
                     {11.5f, fl * 3.4f + 1.4f, 11.0f}, fl, (i == 0), true);
    }

    // v20.2.0: Bordj El Kiffan — colonial Lido villas, beach hanout, Ottoman garden house & Dergana blocks
    pushBuilding("bek_villa_lido_01", BuildingArchetype::HaussmannApartment,
                 520.0f, -150.0f, DegToRad(8.0f), {14.5f, 3 * 3.45f + 1.5f, 12.0f}, 3, false, true);
    pushBuilding("bek_villa_lido_02", BuildingArchetype::HaussmannApartment,
                 585.0f, -128.0f, DegToRad(-6.0f), {13.5f, 3 * 3.5f + 1.5f, 11.5f}, 3, false, false);
    pushBuilding("bek_hanout_lido", BuildingArchetype::HanoutGroceryBlock,
                 548.0f, -84.0f, DegToRad(2.0f), {12.5f, 3 * 3.3f + 1.3f, 11.0f}, 3, true, true);
    pushBuilding("bek_casa_ottoman_01", BuildingArchetype::CasbahTerracedHouse,
                 640.0f,  10.0f, DegToRad(-12.0f), {11.5f, 3 * 3.35f + 1.3f, 10.5f}, 3, true, true);
    pushBuilding("bek_cafe_lido", BuildingArchetype::CafeElBahdjaCorner,
                 655.0f, -152.0f, DegToRad(0.0f), {13.0f, 3 * 3.5f + 1.6f, 11.5f}, 3, true, true);
    pushBuilding("bek_apartments_dergana", BuildingArchetype::HaussmannApartment,
                 668.0f, 128.0f, DegToRad(14.0f), {15.0f, 5 * 3.5f + 1.7f, 12.5f}, 5, true, false);
    // v20.2.0: New-town & downtown infill (Sidi M'Hamed, Mouradia, Draria, El Achour)
    pushBuilding("sidimhamed_colonial_01", BuildingArchetype::HaussmannApartment,
                 -38.0f, -88.0f, DegToRad(-10.0f), {15.0f, 4 * 3.55f + 1.7f, 12.0f}, 4, true, true);
    pushBuilding("mouradia_residence_01", BuildingArchetype::HaussmannApartment,
                 78.0f, 252.0f, DegToRad(20.0f), {14.5f, 3 * 3.5f + 1.5f, 12.5f}, 3, false, false);
    pushBuilding("draria_hillside_hanout", BuildingArchetype::HanoutGroceryBlock,
                 -462.0f, 352.0f, DegToRad(35.0f), {12.0f, 3 * 3.3f + 1.3f, 10.5f}, 3, true, true);
    pushBuilding("achour_market_01", BuildingArchetype::CafeElBahdjaCorner,
                 118.0f, 430.0f, DegToRad(-8.0f), {13.5f, 4 * 3.5f + 1.6f, 11.5f}, 4, true, true);
}

} // namespace ElBahdja::Core
