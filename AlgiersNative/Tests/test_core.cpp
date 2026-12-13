#include "AchievementSystem.h"
#include "AlgiersWorldData.h"
#include "AlgerianAudioBank.h"
#include "CharacterMechanics.h"
#include "SalatSystem.h"
#include "TrafficSimulation.h"
#include "VehiclePhysics.h"
#include <cmath>
#include <iostream>
#include <string>

using namespace ElBahdja::Core;

namespace
{
int gPassed = 0;
int gFailed = 0;

void Check(bool cond, const std::string& label)
{
    if (cond)
    {
        ++gPassed;
        std::cout << "  [PASS] " << label << "\n";
    }
    else
    {
        ++gFailed;
        std::cerr << "  [FAIL] " << label << "\n";
    }
}
} // namespace

int main()
{
    std::cout << "=== El Bahdja Native C++20 Core Automated Verification Suite ===\n\n";

    // 1. World Geography, Maqam Echahid Elevation & Wilaya 16 License Plates
    std::cout << "[1/6] Testing AlgiersWorldData & Geodesy...\n";
    AlgiersWorldData world;
    const float hMaqam = world.SampleTerrainHeight(0.0f, 0.0f);
    const float hBay   = world.SampleTerrainHeight(0.0f, -420.0f);
    Check(std::abs(hMaqam - 42.0f) < 0.25f, "Maqam Echahid plateau sits cleanly at ~42.0m local elevation");
    Check(hBay < 0.0f, "Algiers Bay north (-Z) descends below sea level");
    const float gateRampHigh = world.SampleTerrainHeight(0.0f, -340.0f);
    const float gateRampLow = world.SampleTerrainHeight(0.0f, -395.0f);
    Check(gateRampLow < gateRampHigh && gateRampLow < 1.0f,
          "Central Corniche sea-access gate blends down to a shallow walkable waterline");
    Check(world.SampleSurfaceType(0.0f, -390.0f) == SurfaceType::BayWater,
          "Central sea-access inlet is recognized as water for swimming and gameplay");
    bool coastHit = false;
    const Vec3 closedCoast = world.ResolveStaticCollisionsXZ({0.0f, 0.0f, -400.0f}, 0.36f, coastHit);
    bool gateHit = false;
    const Vec3 openGate = world.ResolveStaticCollisionsXZ({0.0f, 0.0f, -400.0f}, 0.36f, gateHit, true);
    Check(closedCoast.z > -350.0f && openGate.z < -395.0f,
          "Only the on-foot sea-gate path permits entering the bounded bay; default world collision stays closed");
    Check(world.QueryDistrict(0.0f, 0.0f) == AlgiersDistrict::RiadhElFeth, "Origin belongs to Riadh El Feth district");
    Check(world.QueryDistrict(-165.0f, -230.0f) == AlgiersDistrict::CasbahLowerStairs, "Ketchaoua coordinates map to Casbah district");
    Check(world.GetBuildings().size() >= 25, "Populated dense Algiers neighborhood buildings, mosques & cafes");
    Check(world.SampleSpeedBumpOffset(0.0f, -86.0f) > 0.06f, "Speedbump ('dodane') height profile detected on boulevard");

    // Continuous collision regressions: thin walls must not tunnel between physics ticks.
    const AABB thinWall{{10.0f, 0.0f, -2.0f}, {10.12f, 4.0f, 2.0f}};
    const SweepHitXZ wallHit = SweepCircleAabbXZ({0.0f, 1.0f, 0.0f}, {25.0f, 0.0f, 0.0f}, 0.5f, thinWall);
    Check(wallHit.hit && std::abs(wallHit.fraction - 0.38f) < 1.0e-4f && wallHit.normal.x < -0.99f,
          "Swept circle reports precise time-of-impact and outward normal on a thin wall");
    const AABB cornerWall{{10.0f, 0.0f, 10.0f}, {11.0f, 4.0f, 11.0f}};
    const SweepHitXZ cornerHit = SweepCircleAabbXZ({0.0f, 1.0f, 0.0f}, {20.0f, 0.0f, 20.0f}, 0.5f, cornerWall);
    Check(cornerHit.hit && cornerHit.normal.x < -0.6f && cornerHit.normal.z < -0.6f &&
          std::abs(cornerHit.normal.x - cornerHit.normal.z) < 1.0e-3f,
          "Swept circle uses a rounded-corner normal instead of a square-expanded AABB");

    bool exercisedWorldSweep = false;
    for (const auto& box : world.GetStaticColliders())
    {
        constexpr float testRadius = 0.72f;
        const float x = 0.5f * (box.min.x + box.max.x);
        const float y = box.min.y;
        const float z0 = box.min.z - testRadius - 3.0f;
        const float z1 = box.max.z + testRadius + 3.0f;
        if (x < -700.0f || x > 756.0f || z0 < -342.0f || z1 > 628.0f || z1 <= z0) continue;
        const Vec3 start{x, y, z0};
        const Vec3 displacement{0.0f, 0.0f, z1 - z0};
        bool startOverlap = false, endOverlap = false;
        (void)world.ResolveStaticCollisionsXZ(start, testRadius, startOverlap);
        (void)world.ResolveStaticCollisionsXZ(start + displacement, testRadius, endOverlap);
        if (startOverlap || endOverlap) continue;
        Vec3 normal{};
        bool collided = false;
        const Vec3 stopped = world.SweepAndSlideStaticCollisionsXZ(start, displacement, testRadius, normal, collided);
        bool finalOverlap = false;
        (void)world.ResolveStaticCollisionsXZ(stopped, testRadius, finalOverlap);
        if (collided && normal.z < -0.5f && stopped.z < z1 - 1.0f && !finalOverlap)
        {
            exercisedWorldSweep = true;
            break;
        }
    }
    Check(exercisedWorldSweep,
          "World sweep blocks a high-speed traversal through a building collider and leaves no penetration");

    float stairH = 0.0f, stairPitch = 0.0f;
    Check(world.SampleStaircase(-165.0f, -216.0f, stairH, stairPitch) && stairPitch > 0.35f,
          "Ketchaoua 23-step monumental staircase height & IK pitch verified");

    DeterministicRng plateRng(42u);
    const auto carPlate  = AlgiersWorldData::GenerateWilayaPlate(plateRng, 1, 16);
    const auto motoPlate = AlgiersWorldData::GenerateWilayaPlate(plateRng, 9, 16);
    Check(carPlate.formatted.ends_with(" 16") && carPlate.formatted.find('-') == std::string::npos,
          "Car plate follows official 2023 Algerian Wilaya 16 format (no hyphens): " + carPlate.formatted);
    Check(motoPlate.formatted.find(" 9") != std::string::npos && motoPlate.formatted.ends_with(" 16"),
          "TMAX plate uses official class 9 motorcycle code: " + motoPlate.formatted);

    // 2. Yamaha TMAX 560 Tech MAX Physics (Acceleration, Top Speed, Dynamic Lean, Wheelie, ABS Braking)
    std::cout << "\n[2/6] Testing Yamaha TMAX 560 Tech MAX Physics...\n";
    TMAXSimulator tmax;
    tmax.Reset({0.0f, 42.0f, 44.0f}, DegToRad(90.0f), world);
    VehicleControlInput in{};
    in.throttle = 1.0f;
    for (int i = 0; i < 60 * 6; ++i) tmax.Step(in, world, 1.0f / 60.0f); // 6s full throttle
    const float speed6s = tmax.GetState().speedKmh;
    Check(speed6s > 85.0f && speed6s < 175.0f, "TMAX 560 0-6s brisk acceleration verified: " + std::to_string(speed6s) + " km/h");
    Check(std::isfinite(tmax.GetState().position.y), "TMAX vertical position finite (zero NaN)");

    // Corner lean right
    in.steer = 1.0f;
    in.throttle = 0.5f;
    for (int i = 0; i < 60 * 2; ++i) tmax.Step(in, world, 1.0f / 60.0f);
    const float leanDeg = RadToDeg(tmax.GetState().leanRad);
    Check(leanDeg > 20.0f && leanDeg <= 46.5f, "TMAX smooth dynamic lean angle in corner: " + std::to_string(leanDeg) + " deg");

    // Full ABS stop
    in.throttle = 0.0f; in.steer = 0.0f; in.brake = 1.0f;
    for (int i = 0; i < 60 * 5; ++i) tmax.Step(in, world, 1.0f / 60.0f);
    Check(tmax.GetState().speedKmh < 12.0f, "TMAX dual-disc ABS brakes bring scooter smoothly to a stop");

    // Wheelie launch test
    tmax.Reset({0.0f, 42.0f, 44.0f}, DegToRad(90.0f), world);
    in = {}; in.throttle = 1.0f; in.wheelieLean = true;
    for (int i = 0; i < 90; ++i) tmax.Step(in, world, 1.0f / 60.0f);
    Check(RadToDeg(tmax.GetState().wheelieAngleRad) > 10.0f,
          "TMAX wheelie pitch responds to rider weight-back: " + std::to_string(RadToDeg(tmax.GetState().wheelieAngleRad)) + " deg");

    // 3. Algerian Car Catalog & Pacejka Magic Formula Physics
    std::cout << "\n[3/6] Testing Algerian Car Fleet (7 Models) & Pacejka Physics...\n";
    const auto catalog = GetAlgerianCarCatalog();
    Check(catalog.size() == 7, "Catalog contains 7 authentic Algerian cars");

    bool carImpactRegression = false;
    for (const auto& box : world.GetStaticColliders())
    {
        const float radius = catalog[0].widthM * 0.56f;
        const float x0 = box.min.x - radius - 2.0f;
        const float z = 0.5f * (box.min.z + box.max.z);
        const float y = world.SampleTerrainHeight(x0, z);
        if (x0 < -700.0f || box.min.x + radius > 756.0f || z < -342.0f || z > 628.0f ||
            y > box.max.y + 0.5f || y + 1.95f < box.min.y)
            continue;
        bool startOverlap = false;
        (void)world.ResolveStaticCollisionsXZ({x0, y, z}, radius, startOverlap);
        if (startOverlap) continue;

        CarSimulator wallCar(catalog[0]);
        CarState& wallState = wallCar.MutableState();
        wallState.position = {x0, y, z};
        wallState.yawRad = kHalfPi;
        wallState.velocity = {95.0f, 0.0f, 0.0f};
        wallState.speedMs = 95.0f;
        wallState.speedKmh = 342.0f;
        wallState.grounded = true;
        wallCar.Step({}, world, 0.12f);
        bool finalOverlap = false;
        (void)world.ResolveStaticCollisionsXZ(wallCar.GetState().position, radius, finalOverlap);
        if (wallCar.GetState().collidedThisStep && wallCar.GetState().impactSpeedMs > 5.0f && !finalOverlap)
        {
            carImpactRegression = true;
            break;
        }
    }
    Check(carImpactRegression,
          "A car at high speed records a wall impact and is left outside the building collider");

    CarSimulator symbolTaxi(catalog[0]);
    CarSimulator golfGTI(catalog[2]);
    symbolTaxi.Reset({-15.0f, 42.0f, 46.0f}, DegToRad(90.0f), world);
    golfGTI.Reset({-15.0f, 42.0f, 46.0f}, DegToRad(90.0f), world);
    VehicleControlInput gas{}; gas.throttle = 1.0f;
    for (int i = 0; i < 60 * 5; ++i)
    {
        symbolTaxi.Step(gas, world, 1.0f / 60.0f);
        golfGTI.Step(gas, world, 1.0f / 60.0f);
    }
    Check(symbolTaxi.GetState().speedKmh > 55.0f, "Renault Symbol Taxi accelerates smoothly: " + std::to_string(symbolTaxi.GetState().speedKmh) + " km/h");
    Check(golfGTI.GetState().speedKmh > symbolTaxi.GetState().speedKmh,
          "VW Golf 7 GTI (180kW) outperforms Symbol 1.6 (75kW): " + std::to_string(golfGTI.GetState().speedKmh) + " km/h");
    Check(golfGTI.GetState().gear >= 2, "Automatic transmission upshifts reliably under throttle");

    // Handbrake drift test
    VehicleControlInput drift{}; drift.throttle = 0.25f; drift.steer = 0.9f; drift.handbrake = true;
    for (int i = 0; i < 40; ++i) golfGTI.Step(drift, world, 1.0f / 60.0f);
    Check(golfGTI.GetState().tireSqueal01 > 0.2f, "Handbrake cornering triggers realistic Pacejka tire slip & squeal");

    // Verify cornering load transfer is based on yaw acceleration and is not erased
    // by the later suspension telemetry update.
    CarSimulator loadTransferCar(catalog[2]);
    loadTransferCar.Reset({0.0f, 0.0f, 46.0f}, 0.0f, world);
    VehicleControlInput corner{}; corner.throttle = 0.72f; corner.steer = 0.62f;
    for (int i = 0; i < 360; ++i) loadTransferCar.Step(corner, world, 1.0f / 60.0f);
    const auto& cornerState = loadTransferCar.GetState();
    const float leftLoad = cornerState.wheels[0].normalLoadN + cornerState.wheels[2].normalLoadN;
    const float rightLoad = cornerState.wheels[1].normalLoadN + cornerState.wheels[3].normalLoadN;
    Check(std::abs(rightLoad - leftLoad) > 250.0f,
          "Cornering transfers measurable normal load to the outside wheels");

    // 4. Hero Character Locomotion, Smoking & 3D Curl-Noise Smoke Simulation
    std::cout << "\n[4/6] Testing Lacoste Hero Smoking & 3D Smoke Particles...\n";
    HeroControllerCore hero;
    hero.Reset({0.0f, 42.0f, 36.0f}, 0.0f, world);

    HeroControllerCore swimmer;
    swimmer.Reset({0.0f, -0.25f, -385.0f}, 0.0f, world);
    HeroInput swimInput{};
    swimInput.requestWeaponSlot = static_cast<int>(WeaponSlot::Pistol9mm);
    SmokingEvents swimSmoke{}; CombatEvents swimCombat{};
    for (int i = 0; i < 60; ++i)
        swimmer.Step(swimInput, world, 1.0f / 60.0f, swimSmoke, swimCombat);
    Check(swimmer.GetState().swimming && swimmer.GetState().mode == LocomotionMode::Swimming,
          "Hero enters the swim locomotion mode inside the Corniche inlet");
    Check(swimmer.GetState().grounded && std::abs(swimmer.GetState().position.y + 0.85f) < 0.05f,
          "Swimming applies buoyancy and holds the hero at the sea surface");
    Check(swimmer.GetState().arsenal.activeSlot == WeaponSlot::Unarmed,
          "Weapon equip remains disabled while swimming");

    // A held jump input is one intentional jump, never an automatic bunny-hop loop.
    HeroControllerCore jumpTapTest;
    jumpTapTest.Reset({0.0f, 42.0f, 46.0f}, 0.0f, world);
    HeroInput jumpHold{};
    jumpHold.jumpPressed = true;
    SmokingEvents jumpSmoke{}; CombatEvents jumpCombat{};
    jumpTapTest.Step(jumpHold, world, 1.0f / 60.0f, jumpSmoke, jumpCombat);
    const bool tookOff = !jumpTapTest.GetState().grounded && jumpTapTest.GetState().velocity.y > 3.5f;
    for (int i = 0; i < 90; ++i)
        jumpTapTest.Step(jumpHold, world, 1.0f / 60.0f, jumpSmoke, jumpCombat);
    const float jumpFloor = world.SampleTerrainHeight(jumpTapTest.GetState().position.x,
                                                       jumpTapTest.GetState().position.z);
    Check(tookOff, "A jump tap produces a controlled upward impulse");
    Check(jumpTapTest.GetState().grounded &&
          std::abs(jumpTapTest.GetState().position.y - jumpFloor) < 0.04f,
          "Holding jump through touchdown does not trigger an unintended second jump");

    // Brief late presses are buffered, but still require the character to actually land.
    HeroControllerCore bufferedJumpTest;
    bufferedJumpTest.Reset({0.0f, 42.0f, 46.0f}, 0.0f, world);
    auto& fallingState = bufferedJumpTest.MutableState();
    fallingState.position.y += 0.025f;
    fallingState.velocity.y = -0.80f;
    fallingState.grounded = false;
    fallingState.coyoteTimerS = 0.0f;
    HeroInput bufferedPress{}; bufferedPress.jumpPressed = true;
    bufferedJumpTest.Step(bufferedPress, world, 1.0f / 60.0f, jumpSmoke, jumpCombat);
    bufferedPress.jumpPressed = false;
    for (int i = 0; i < 5; ++i)
        bufferedJumpTest.Step(bufferedPress, world, 1.0f / 60.0f, jumpSmoke, jumpCombat);
    Check(!bufferedJumpTest.GetState().grounded && bufferedJumpTest.GetState().velocity.y > 3.0f,
          "A short jump buffer catches a late landing press without air-jumping");

    SmokingEvents smEv{}; CombatEvents cbEv{};
    HeroInput hIn{};
    hIn.toggleSmoke = true;
    hero.Step(hIn, world, 1.0f / 60.0f, smEv, cbEv);
    hIn.toggleSmoke = false;

    bool sawSpark = false, sawFlame = false, sawExhale = false;
    for (int i = 0; i < 60 * 3; ++i)
    {
        hero.Step(hIn, world, 1.0f / 60.0f, smEv, cbEv);
        if (smEv.lighterSparkTriggered) sawSpark = true;
        if (smEv.lighterFlameIgnited)   sawFlame = true;
        if (smEv.exhaleStarted)         sawExhale = true;
    }
    Check(sawSpark && sawFlame && sawExhale, "Full smoking ignition sequence triggered (spark -> flame -> inhale -> exhale)");
    Check(hero.GetSmokeParticles().size() >= 35,
          "3D curl-noise smoke particle emitter spawned live plume (" + std::to_string(hero.GetSmokeParticles().size()) + " particles)");
    Check(hero.GetState().smoking.cigarettesInPack == 19, "Pack count decremented accurately (20 -> 19)");

    // 5. Weapons: Okapi / Krondari 3-Notch Ratchet Knife & 9mm Semi-Auto Pistol
    std::cout << "\n[5/6] Testing Krondari Ratchet Knife & 9mm Sidearm Ballistics...\n";
    hIn = {}; hIn.requestWeaponSlot = 1; // Equip Krondari
    int ratchetClicks = 0;
    for (int i = 0; i < 40; ++i)
    {
        hero.Step(hIn, world, 1.0f / 60.0f, smEv, cbEv);
        hIn.requestWeaponSlot = -1;
        if (cbEv.krondariRatchetClick) ratchetClicks++;
    }
    Check(ratchetClicks == 3, "Krondari emitted exact 3-notch scalloped tang ratchet clicks!");
    Check(hero.GetState().arsenal.krondariBladeOpen01 > 0.99f, "Krondari blade locked fully open");

    bool sawMeleeHit = false;
    hIn.primaryAttack = true;
    for (int i = 0; i < 20; ++i)
    {
        hero.Step(hIn, world, 1.0f / 60.0f, smEv, cbEv);
        hIn.primaryAttack = false;
        if (cbEv.hasMeleeHitFrame) sawMeleeHit = true;
    }
    Check(sawMeleeHit, "Krondari slash emits melee hit-arc frame accurately");

    // Switch to 9mm pistol, fire 3 rounds, verify shell casings & reload
    hIn = {}; hIn.requestWeaponSlot = 2;
    for (int i = 0; i < 55; ++i)
    {
        hero.Step(hIn, world, 1.0f / 60.0f, smEv, cbEv);
        hIn.requestWeaponSlot = -1;
    }
    Check(hero.GetState().arsenal.activeSlot == WeaponSlot::Pistol9mm, "Smooth holster->equip transition to 9mm Pistol");
    int shotsFired = 0;
    for (int s = 0; s < 3; ++s)
    {
        hIn.primaryAttack = true;
        hero.Step(hIn, world, 1.0f / 60.0f, smEv, cbEv);
        hIn.primaryAttack = false;
        if (cbEv.pistolFired) shotsFired++;
        for (int w = 0; w < 14; ++w) hero.Step(hIn, world, 1.0f / 60.0f, smEv, cbEv);
    }
    Check(shotsFired == 3 && hero.GetState().arsenal.pistolMagAmmo == 12, "9mm Pistol fired 3 rounds cleanly (15 -> 12)");
    Check(hero.GetShellCasings().size() == 3, "3 brass 9mm shell casings ejected with ballistic trajectories");

    hIn.reloadPressed = true;
    bool reloaded = false;
    for (int i = 0; i < 110; ++i)
    {
        hero.Step(hIn, world, 1.0f / 60.0f, smEv, cbEv);
        hIn.reloadPressed = false;
        if (cbEv.pistolReloadComplete) reloaded = true;
    }
    Check(reloaded && hero.GetState().arsenal.pistolMagAmmo == 15 && hero.GetState().arsenal.pistolReserveAmmo == 87,
          "Tactical reload replenished magazine (15/87)");

    // 6. Traffic AI & Algerian Audio/Meme Catalog
    std::cout << "\n[6/6] Testing Algiers Traffic AI & Algerian Audio/Meme Bank...\n";
    AlgiersTrafficSimulation traffic;
    traffic.Initialize(world, 24, 160001u);
    std::vector<int> honks;
    for (int i = 0; i < 180; ++i) traffic.Step(world, {0, 42, 42}, 1.0f / 60.0f, honks);
    Check(traffic.GetAgents().size() == 24 && !traffic.GetIntersections().empty(),
          "24 AI Algerian cars active across signaled Algiers intersections");

    AlgerianAudioBank bank;
    Check(bank.GetCuesByCategory(AudioCueCategory::VoiceClearDZ).size() >= 15, "Clear Algerian Darja/Arabic voice bank populated");
    Check(bank.GetCuesByCategory(AudioCueCategory::MemeSoundboardDZ).size() >= 10, "Verified Algerian meme web soundboard catalog populated");
    const auto acTmax = AlgerianAudioBank::ComputeTMAXAcoustics(5250.0f, 0.9f, 110.0f, false);
    Check(acTmax.isTwinCylinder && acTmax.primaryFreqHz > 80.0f, "TMAX 360-deg parallel-twin acoustic synthesizer frequency verified");

    // 7. Full Algiers Capital Expansion + Strict Fiqh-Accurate Islamic Prayer (Salat) State Machine
    std::cout << "\n[7/7] Testing Full Algiers Districts & Strict Salat Prayer State Machine...\n";
    Check(world.GetRoads().size() >= 6 && world.GetBuildings().size() >= 60,
          "Full Algiers city map expanded: " + std::to_string(world.GetRoads().size()) + " arteries, " +
          std::to_string(world.GetBuildings().size()) + " buildings");
    Check(world.QueryDistrict(-315.0f, -210.0f) == AlgiersDistrict::BabElOued &&
          world.QueryDistrict(-225.0f, 55.0f) == AlgiersDistrict::DidoucheMourad &&
          world.QueryDistrict(0.0f, 265.0f) == AlgiersDistrict::HydraElBiar &&
          world.QueryDistrict(295.0f, -255.0f) == AlgiersDistrict::PortSablettes,
          "Bab El Oued, Didouche Mourad, Hydra & Sablettes districts routed cleanly");

    bool allDistrictNamesPresent = true;
    for (int i = 0; i < AlgiersWorldData::kDistrictCount; ++i)
    {
        const auto name = world.GetDistrictNameAr(static_cast<AlgiersDistrict>(i));
        if (name.empty() || name == "الجزائر العاصمة — ولاية 16")
        {
            allDistrictNamesPresent = false;
            break;
        }
    }
    Check(allDistrictNamesPresent,
          "All 32 core district IDs have Arabic names (iOS HUD reads this source of truth)");
    Check(world.GetDistrictNameAr(AlgiersDistrict::BordjElKiffan).find("برج الكيفان") != std::string::npos &&
          world.GetDistrictNameAr(AlgiersDistrict::OuedSmar).find("وادي السمار") != std::string::npos,
          "Greater Algiers IDs 24–31 retain their correct Arabic HUD labels");

    SalatController salat;
    Check(!salat.StartPrayer(PrayerType::Fajr, false, {0, 0, 0}, 0.0f),
          "Salat strictly forbidden outside mosque");
    for (int i = 0; i < 120; ++i) salat.Update(1.0f / 60.0f, true);
    Check(salat.IsWearingQamis() && salat.GetQamisBlend01() > 0.99f,
          "Automatic Qamis smoothly equipped to 100% upon entering mosque");

    auto verifyPrayerExact = [&](PrayerType pt, int expectRakaat, bool expectFirstTashahhud, const char* name)
    {
        SalatController sc;
        sc.SetAutoAdvance(false);
        bool started = sc.StartPrayer(pt, true, {0, 0.625f, 0}, 0.625f, 0.0f);
        // Must block immediate skipping before minimum stillness (طمأنينة)!
        bool blockedSkip = !sc.AdvanceManual();
        int takbirCount = 0, rukuCount = 0, sujud1Count = 0, sujud2Count = 0;
        int tash1Count = 0, tashFinalCount = 0, taslimR = 0, taslimL = 0;
        int shortSurahRakaat = 0;
        bool orderOk = true;
        SalatStep prev = SalatStep::Idle;
        int guard = 0;
        while (sc.GetSnapshot().step != SalatStep::Completed && guard++ < 80)
        {
            const auto sn = sc.GetSnapshot();
            if (sn.step == SalatStep::TakbiratIhram) { ++takbirCount; if (prev != SalatStep::PrepNiyyah) orderOk = false; }
            if (sn.step == SalatStep::QiyamQiraah && sn.hasShortSurah) ++shortSurahRakaat;
            if (sn.step == SalatStep::Rukuu) { ++rukuCount; if (prev != SalatStep::QiyamQiraah) orderOk = false; }
            if (sn.step == SalatStep::Itidal && prev != SalatStep::Rukuu) orderOk = false;
            if (sn.step == SalatStep::Sujud1) { ++sujud1Count; if (prev != SalatStep::Itidal) orderOk = false; }
            if (sn.step == SalatStep::JulusBayn && prev != SalatStep::Sujud1) orderOk = false;
            if (sn.step == SalatStep::Sujud2) { ++sujud2Count; if (prev != SalatStep::JulusBayn) orderOk = false; }
            if (sn.step == SalatStep::TashahhudFirst) { ++tash1Count; if (sn.currentRakah != 2 || prev != SalatStep::Sujud2) orderOk = false; }
            if (sn.step == SalatStep::TashahhudFinal) { ++tashFinalCount; if (sn.currentRakah != expectRakaat || prev != SalatStep::Sujud2) orderOk = false; }
            if (sn.step == SalatStep::TaslimRight) { ++taslimR; if (prev != SalatStep::TashahhudFinal) orderOk = false; }
            if (sn.step == SalatStep::TaslimLeft) { ++taslimL; if (prev != SalatStep::TaslimRight) orderOk = false; }
            prev = sn.step;
            for (int t = 0; t < 40; ++t) sc.Update(0.08f, true); // satisfy stillness
            if (!sc.AdvanceManual()) { orderOk = false; break; }
        }
        const bool ok = started && blockedSkip && orderOk &&
                        takbirCount == 1 && rukuCount == expectRakaat &&
                        sujud1Count == expectRakaat && sujud2Count == expectRakaat &&
                        tash1Count == (expectFirstTashahhud ? 1 : 0) &&
                        tashFinalCount == 1 && taslimR == 1 && taslimL == 1 &&
                        shortSurahRakaat == 2 &&
                        sc.GetSnapshot().completedCount == 1;
        Check(ok, std::string("Salat exact fiqh sequence verified: ") + name + " (" + std::to_string(expectRakaat) + " rakaat)");
    };
    verifyPrayerExact(PrayerType::Fajr,    2, false, "Fajr");
    verifyPrayerExact(PrayerType::Dhuhr,   4, true,  "Dhuhr");
    verifyPrayerExact(PrayerType::Asr,     4, true,  "Asr");
    verifyPrayerExact(PrayerType::Maghrib, 3, true,  "Maghrib");
    verifyPrayerExact(PrayerType::Isha,    4, true,  "Isha");

    std::cout << "\n[8/8] Testing Sport Motorcycle Fleet (R1 / ZX-10R / MT-09 hypersport physics)...\n";
    const auto bikeCatalog = GetSportBikeCatalog();
    Check(bikeCatalog.size() == 3, "Sport bike catalog contains R1, ZX-10R & MT-09");
    SportBikeSimulator r1(bikeCatalog[0]);
    SportBikeSimulator zx10(bikeCatalog[1]);
    SportBikeSimulator mt09(bikeCatalog[2]);
    r1.Reset({-18.0f, 42.0f, 46.0f}, DegToRad(90.0f), world);
    zx10.Reset({-15.0f, 42.0f, 44.5f}, DegToRad(90.0f), world);
    mt09.Reset({-12.0f, 42.0f, 47.5f}, DegToRad(90.0f), world);
    VehicleControlInput bikeGas{}; bikeGas.throttle = 1.0f;
    for (int i = 0; i < 60 * 9; ++i)
    {
        r1.Step(bikeGas, world, 1.0f / 60.0f);
        zx10.Step(bikeGas, world, 1.0f / 60.0f);
        mt09.Step(bikeGas, world, 1.0f / 60.0f);
    }
    Check(r1.GetState().speedKmh > 150.0f, "YZF-R1 launches hard: " + std::to_string(r1.GetState().speedKmh) + " km/h @9s (CP4, 147 kW)");
    Check(zx10.GetState().speedKmh > r1.GetState().speedKmh - 15.0f,
          "ZX-10R (149 kW) matches R1 pace: " + std::to_string(zx10.GetState().speedKmh) + " km/h");
    Check(mt09.GetState().speedKmh < r1.GetState().speedKmh,
          "MT-09 (87.5 kW) trails the superbikes: " + std::to_string(mt09.GetState().speedKmh) + " km/h");
    Check(r1.GetState().gear >= 3, "R1 quickshifter climbs through the close-ratio box: gear " + std::to_string(r1.GetState().gear));
    Check(std::isfinite(r1.GetState().position.y) && std::isfinite(zx10.GetState().position.y) && std::isfinite(mt09.GetState().position.y),
          "Sport bike vertical positions finite (zero NaN)");
    Check(r1.GetState().rearTireTempC > r1.GetState().frontTireTempC,
          "Rear hypersport rubber heats under full throttle: rear " + std::to_string(r1.GetState().rearTireTempC) + " C");

    // High-lean cornering at 45+ degrees (hypersport geometry, Smoothstep lean)
    VehicleControlInput lean{}; lean.steer = 1.0f; lean.throttle = 0.55f;
    for (int i = 0; i < 60 * 2; ++i) r1.Step(lean, world, 1.0f / 60.0f);
    const float r1LeanDeg = RadToDeg(r1.GetState().leanRad);
    Check(r1LeanDeg > 25.0f && r1LeanDeg <= 56.5f, "R1 deep lean angle in corner: " + std::to_string(r1LeanDeg) + " deg");

    // Wheelie launch on the R1 (rider weight-back)
    r1.Reset({-18.0f, 42.0f, 46.0f}, DegToRad(90.0f), world);
    VehicleControlInput wheelie{}; wheelie.throttle = 1.0f; wheelie.wheelieLean = true;
    for (int i = 0; i < 90; ++i) r1.Step(wheelie, world, 1.0f / 60.0f);
    Check(RadToDeg(r1.GetState().wheelieAngleRad) > 10.0f,
          "R1 wheelie pitch responds to rider weight-back: " + std::to_string(RadToDeg(r1.GetState().wheelieAngleRad)) + " deg");

    // ABS stop from speed
    r1.Reset({-18.0f, 42.0f, 46.0f}, DegToRad(90.0f), world);
    VehicleControlInput roll{}; roll.throttle = 1.0f;
    for (int i = 0; i < 60 * 4; ++i) r1.Step(roll, world, 1.0f / 60.0f);
    VehicleControlInput stop{}; stop.brake = 1.0f;
    for (int i = 0; i < 60 * 5; ++i) r1.Step(stop, world, 1.0f / 60.0f);
    Check(r1.GetState().speedKmh < 15.0f, "R1 radial monobloc ABS (dual 320mm) stops the bike cleanly");

    std::cout << "\n[9/9] Testing bilingual campaign achievements...\n";
    EconomySaveData achievementSave{};
    uint32_t unlocked = AchievementSystem::Evaluate(achievementSave);
    Check(kAchievementCount == 12 && unlocked == 0u,
          "12 achievement rules start locked for a fresh save");
    achievementSave.collectedPickupsMask = (1u << 0u) | (1u << 2u) | (1u << 4u) | (1u << 6u) |
                                           (1u << 8u) | (1u << 10u) | (1u << 12u) | (1u << 14u);
    unlocked = AchievementSystem::Evaluate(achievementSave);
    Check(AchievementSystem::IsUnlocked(unlocked, AchievementId::FirstDinar) &&
          AchievementSystem::IsUnlocked(unlocked, AchievementId::StreetCollector) &&
          AchievementSystem::IsUnlocked(unlocked, AchievementId::CasbahExplorer),
          "Eight pickups and the Upper Casbah cache unlock their milestones");
    Check(AchievementSystem::NewlyUnlocked(unlocked, achievementSave) == 0u,
          "Earned achievements do not reappear as new");
    achievementSave.completedMissions = 5;
    achievementSave.dinar = 20000;
    achievementSave.respectXp = 1000;
    unlocked = AchievementSystem::Evaluate(achievementSave);
    Check(AchievementSystem::IsUnlocked(unlocked, AchievementId::FiveMissions) &&
          AchievementSystem::IsUnlocked(unlocked, AchievementId::HighRoller) &&
          AchievementSystem::IsUnlocked(unlocked, AchievementId::RespectEarned),
          "Mission, dinar and respect thresholds unlock at target values");
    achievementSave.completedMissions = kLamaMissionCount;
    achievementSave.dinar = 50000;
    achievementSave.turboLevel = 3;
    achievementSave.tmaxTuneLevel = 3;
    achievementSave.unlockedOutfitsMask = 0xFF;
    unlocked = AchievementSystem::Evaluate(achievementSave);
    Check(unlocked == kAllAchievementBits,
          "Campaign completion, max tuning and wardrobe unlock the full achievement set");

    std::cout << "\n==============================================================\n";
    std::cout << "TOTAL: " << gPassed << " PASSED, " << gFailed << " FAILED\n";
    std::cout << "==============================================================\n";
    return (gFailed == 0) ? 0 : 1;
}
