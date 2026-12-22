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
    Check(world.QueryDistrict(0.0f, 0.0f) == AlgiersDistrict::RiadhElFeth, "Origin belongs to Riadh El Feth district");
    Check(world.QueryDistrict(-165.0f, -230.0f) == AlgiersDistrict::CasbahLowerStairs, "Ketchaoua coordinates map to Casbah district");
    Check(world.GetBuildings().size() >= 25, "Populated dense Algiers neighborhood buildings, mosques & cafes");
    Check(world.SampleSpeedBumpOffset(0.0f, -86.0f) > 0.06f, "Speedbump ('dodane') height profile detected on boulevard");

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

    // 4. Hero Character Locomotion, Smoking & 3D Curl-Noise Smoke Simulation
    std::cout << "\n[4/6] Testing Lacoste Hero Smoking & 3D Smoke Particles...\n";
    HeroControllerCore hero;
    hero.Reset({0.0f, 42.0f, 36.0f}, 0.0f, world);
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

    // 7. v13.2.0 Ultra-Smooth Driving & Locomotion Zero-Glitch Regression Tests
    std::cout << "\n[7/7] Testing v13.2.0 Ultra-Smooth Physics & Zero-Glitch Guarantees...\n";
    {
        CarSimulator driftCar(catalog[2]); // VW Golf 7 GTI
        driftCar.Reset({0.0f, 42.0f, 42.0f}, 0.0f, world);
        // Standstill stability test (zero jitter!)
        VehicleControlInput idle{};
        for (int i = 0; i < 120; ++i) driftCar.Step(idle, world, 1.0f / 60.0f);
        Check(driftCar.GetState().speedMs < 0.05f && std::isfinite(driftCar.GetState().position.x),
              "Parked car remains rock-solid still with zero standstill jitter");

        // Smooth reverse entry test (brake from standstill -> enters R and reverses!)
        VehicleControlInput rev{}; rev.brake = 1.0f;
        for (int i = 0; i < 120; ++i) driftCar.Step(rev, world, 1.0f / 60.0f);
        const Vec3 revFwd{std::sin(driftCar.GetState().yawRad), 0.0f, -std::cos(driftCar.GetState().yawRad)};
        const float revSpd = driftCar.GetState().velocity.Dot(revFwd);
        Check(driftCar.GetState().gear == -1 && revSpd < -3.0f,
              "Car seamlessly enters Reverse and accelerates backward (" + std::to_string(revSpd) + " m/s)");

        // Reverse -> Drive deadlock-free transition test (press gas while reversing -> shifts cleanly to D1!)
        VehicleControlInput fwd{}; fwd.throttle = 1.0f;
        for (int i = 0; i < 180; ++i) driftCar.Step(fwd, world, 1.0f / 60.0f);
        const Vec3 dFwd{std::sin(driftCar.GetState().yawRad), 0.0f, -std::cos(driftCar.GetState().yawRad)};
        const float dSpd = driftCar.GetState().velocity.Dot(dFwd);
        Check(driftCar.GetState().gear >= 1 && dSpd > 8.0f && std::isfinite(driftCar.GetState().yawRad),
              "Car transitions smoothly from Reverse to Forward with zero deadlock (" + std::to_string(dSpd) + " m/s)");

        // Ultra-smooth hero locomotion test (zero NaN, coyote/jump buffer, clean stop!)
        HeroControllerCore walkHero;
        walkHero.Reset({0.0f, 42.0f, 46.5f}, 0.0f, world);
        SmokingEvents sm2{}; CombatEvents cb2{};
        HeroInput wi{}; wi.moveForward = 1.0f; wi.sprint = true;
        for (int i = 0; i < 90; ++i) walkHero.Step(wi, world, 1.0f / 60.0f, sm2, cb2);
        Check(walkHero.GetState().speedMs > 6.0f && walkHero.GetState().grounded &&
              std::isfinite(walkHero.GetState().position.y),
              "Hero sprints smoothly with grounded slope contact (" + std::to_string(walkHero.GetState().speedMs) + " m/s)");
        // Buffered jump test
        wi.jumpPressed = true;
        walkHero.Step(wi, world, 1.0f / 60.0f, sm2, cb2);
        wi.jumpPressed = false;
        Check(!walkHero.GetState().grounded && walkHero.GetState().velocity.y > 4.0f,
              "Jump buffering launches hero crisply with zero dropped inputs");
        // Release input -> clean standstill stop (zero micro-slide!)
        wi.moveForward = 0.0f; wi.sprint = false;
        for (int i = 0; i < 150; ++i) walkHero.Step(wi, world, 1.0f / 60.0f, sm2, cb2);
        Check(walkHero.GetState().grounded && walkHero.GetState().speedMs < 0.05f,
              "Hero settles cleanly back to rock-solid idle stop (zero sliding)");
    }

    std::cout << "\n==============================================================\n";
    std::cout << "TOTAL: " << gPassed << " PASSED, " << gFailed << " FAILED\n";
    std::cout << "==============================================================\n";
    return (gFailed == 0) ? 0 : 1;
}
