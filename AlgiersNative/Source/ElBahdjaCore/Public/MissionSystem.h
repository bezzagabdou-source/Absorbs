#pragma once

#include "CoreMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ElBahdja::Core
{

// ============================================================================
// MissionSystem.h — v7.0.0 ULTRA · "LAMA" 24-Mission GTA Algiers Gang Campaign
//
// Protagonist: LAMA (wears the iconic White/Cobalt-Blue/Black BledSport tracksuit)
// Every gang mission runs a true GTA 3-stage open-world loop:
//   Stage 0 (DriveToMeet)    -> Drive by car/TMAX to pulsing golden GPS beacon
//   Stage 1 (ParleyDialogue) -> Meet live 3D gang crew + neural AI Arabic voice
//                               + dual MSA Arabic & English cinematic subtitles
//   Stage 2 (ActionObjective)-> Execute thrilling heist/race/getaway/ambush/drop
//                               -> Reward DZD + Respect XP + completion voice!
// Mission 0 opens with the iconic "اجمع 4000 دج · Collect 4000 DZD" starter!
// Zero mosque missions (mosques closed per user directive).
// ============================================================================

inline constexpr int kLamaMissionCount = 24;

enum class MissionType : uint8_t
{
    CollectDinar = 0,   // Reach cash threshold (Mission 0: Collect 4000 DZD!)
    TeaDelivery,        // Meet crew at Grand Chaabi Cafe El Bahdja
    BriefcaseHeist,     // Drive to contact, recover leather briefcase & deliver
    TmaxCourier,        // High-speed alley dash through narrow Algiers quarters
    StreetRace,         // Timed adrenaline race across major boulevards
    AmbushDefense,      // Rival gang ambush — defeat armed rivals & secure turf
    EvadePolice,        // Trigger DGSN heat & escape to safe zone with 0 stars
    ConvoyIntercept,    // Intercept rival cargo drop before timer runs out
    VipEscort,          // Pick up gang ally & chauffeur smoothly to hideout
    TurfNegotiation,    // Summit between Algiers neighborhood leaders
    PortSmuggling,      // Dockside Sablettes & Bay contraband extraction
    FinaleHeist         // Grand Maqam-to-Port ultimate capital operation!
};

enum class MissionStage : uint8_t
{
    DriveToMeet    = 0, // Navigate to gang crew rendezvous point
    ParleyDialogue = 1, // Live meeting w/ AI Algerian Arabic voice + dual subtitles
    ActionObjective = 2 // Complete active mission objective
};

struct MissionDef
{
    int id = 0;
    MissionType type = MissionType::BriefcaseHeist;
    const char* titleAr = "";
    const char* titleEn = "";
    const char* bossName = "";
    const char* bossVoiceTag = "ismael"; // Neural AI voice speaker tag
    const char* districtAr = "";
    // Stage 0: Gang crew meeting coordinates
    float meetX = 0.0f;
    float meetZ = 0.0f;
    // Stage 2: Action target coordinates
    float targetX = 0.0f;
    float targetZ = 0.0f;
    float triggerRadiusM = 11.0f;
    int   targetDinar = 0;
    int   rewardDinar = 2500;
    int   rewardRespect = 120;
    int   rivalCount = 0;         // Armed rival gang bots spawned during ActionObjective
    int   actionWantedStars = 0;  // GTA police heat raised when action begins (0..4)
    float timeLimitS = 0.0f;      // 0 = untimed, >0 = sprint/race countdown
    bool  hasWaypoint = true;
    bool  skipMeetStage = false;  // Only true for Mission 0 starter collect
    float parleyDurationS = 7.5f;
};

struct DinarPickup
{
    int id = 0;
    float x = 0.0f;
    float z = 0.0f;
    int amountDzd = 1000;
    bool collected = false;
    float bobPhase = 0.0f;
};

struct EconomySaveData
{
    int dinar = 3000;             // Matches Dzair starting screenshot (3,000 -> collect 4,000 DZD!)
    int respectXp = 0;            // LAMA gang street respect
    int currentMissionIdx = 0;    // 0..23
    int completedMissions = 0;
    int turboLevel = 0;           // 0..3
    int tmaxTuneLevel = 0;        // 0..3
    int unlockedOutfitsMask = 1;  // BledSport presets
    uint32_t collectedPickupsMask = 0;
};

struct MissionAudioTrigger
{
    int  missionId = -1;
    bool isComplete = false; // false = meet/parley dialogue, true = mission complete line
};

class AlgiersMissionSystem
{
public:
    void Initialize()
    {
        missions_ = {
            // 0 — Iconic Dzair opener
            {  0, MissionType::CollectDinar,
               "اجمع 4000 دج", "Collect 4000 DZD",
               "LAMA", "ismael", "رياض الفتح",
               -16.0f, 49.0f, -16.0f, 49.0f, 8.5f, 4000, 1500, 80, 0, 0, 0.0f, true, true, 5.5f },

            // 1 — First crew introduction at Grand Chaabi Cafe
            {  1, MissionType::TeaDelivery,
               "لقاء القائد رضا في مقهى البهجة", "Meet Reda El-Kaid at Grand Cafe",
               "REDA EL-KAID", "ismael", "المدنية",
               -52.0f, 36.0f, 0.0f, 136.0f, 12.0f, 0, 2800, 140, 0, 0, 0.0f, true, false, 8.0f },

            // 2 — Narrow Alleyway drop in Ouled Gens Mauvais (IMG_2730!)
            {  2, MissionType::BriefcaseHeist,
               "حقيبة أزقة أولاد عباد عيانين", "Ouled Gens Mauvais Briefcase",
               "KARIM CASBAH", "hedi", "أولاد عباد عيانين",
               0.0f, 136.0f, -108.0f, -195.0f, 12.5f, 0, 3500, 160, 0, 1, 0.0f, true, false, 8.0f },

            // 3 — Belouizdad street truce & ambush defense
            {  3, MissionType::AmbushDefense,
               "كمين شارع محمد بلوزداد", "Belouizdad Backstreet Ambush",
               "REDA EL-KAID", "ismael", "بلوزداد — بلكور",
               -108.0f, -195.0f, -68.0f, -118.0f, 13.0f, 0, 4200, 190, 3, 1, 0.0f, true, false, 8.0f },

            // 4 — Upper Casbah tight alley TMAX courier dash
            {  4, MissionType::TmaxCourier,
               "طرد سريع عبر أزقة القصبة العليا", "Upper Casbah Alley Express",
               "KARIM CASBAH", "hedi", "القصبة العليا",
               -150.0f, -206.0f, -258.0f, -148.0f, 12.0f, 0, 4600, 200, 0, 0, 95.0f, true, false, 7.5f },

            // 5 — Bab El Oued seafront contraband handoff
            {  5, MissionType::PortSmuggling,
               "صفقة كورنيش باب الوادي", "Bab El Oued Seafront Deal",
               "NABIL BEO", "jamal", "باب الوادي",
               -308.0f, -195.0f, -275.0f, -278.0f, 14.0f, 0, 5000, 220, 2, 2, 0.0f, true, false, 8.0f },

            // 6 — Climat de France stepped alley extraction
            {  6, MissionType::VipEscort,
               "إخراج الشاهد من كليما دو فرانس", "Extract Witness from Climat de France",
               "YASMINE HYDRA", "amina", "كليما دو فرانس",
               -415.0f, -135.0f, -228.5f, 62.0f, 14.0f, 0, 5500, 240, 0, 2, 0.0f, true, false, 8.0f },

            // 7 — Didouche Mourad midnight-style turbo street race
            {  7, MissionType::StreetRace,
               "سباق شارع ديدوش مراد الناري", "Didouche Mourad Turbo Duel",
               "SOFIANE TELEMLY", "hamed", "ديدوش مراد",
               -228.5f, 62.0f, 0.0f, -328.0f, 16.0f, 0, 6200, 260, 0, 1, 90.0f, true, false, 7.5f },

            // 8 — Port d'Alger & Sablettes dock smuggling heist
            {  8, MissionType::PortSmuggling,
               "حاوية ميناء الجزائر السرية", "Port d'Alger Secret Container",
               "DJAMEL PORT", "jamal", "ميناء الصابلات",
               288.0f, -248.0f, 148.0f, -145.0f, 15.0f, 0, 6800, 280, 3, 2, 0.0f, true, false, 8.0f },

            // 9 — Jardin d'Essai palm grove secret intel swap
            {  9, MissionType::BriefcaseHeist,
               "ملف حديقة التجارب السري", "Jardin d'Essai Encrypted File",
               "YASMINE HYDRA", "amina", "الحامة",
               148.0f, -145.0f, 218.0f, 18.0f, 14.0f, 0, 7200, 300, 0, 0, 0.0f, true, false, 8.0f },

            // 10 — Ruisseau sloped intersection convoy intercept
            { 10, MissionType::ConvoyIntercept,
               "اعتراض قافلة رويسو", "Intercept the Ruisseau Convoy",
               "TARIK KOUBA", "ismael", "رويسو",
               218.0f, 18.0f, 295.0f, 85.0f, 14.0f, 0, 7800, 320, 3, 2, 100.0f, true, false, 8.0f },

            // 11 — Kouba upper boulevard turf summit
            { 11, MissionType::TurfNegotiation,
               "قمة عصابات القبة", "The Kouba Boulevard Summit",
               "TARIK KOUBA", "ismael", "القبة",
               295.0f, 85.0f, 422.0f, 32.0f, 14.0f, 0, 8200, 340, 0, 0, 0.0f, true, false, 8.0f },

            // 12 — El Harrach tight market rival raid
            { 12, MissionType::AmbushDefense,
               "مواجهة سوق الحراش الضيق", "El Harrach Market Showdown",
               "HICHEM HARRACH", "hedi", "الحراش",
               438.0f, -172.0f, 445.0f, -110.0f, 14.0f, 0, 8800, 370, 4, 2, 0.0f, true, false, 8.0f },

            // 13 — Hussein Dey Tripoli Ave police getaway
            { 13, MissionType::EvadePolice,
               "الهروب الكبير من حسين داي", "Hussein Dey High-Heat Escape",
               "HICHEM HARRACH", "hedi", "حسين داي",
               422.0f, 32.0f, 248.0f, 358.0f, 18.0f, 0, 9400, 400, 0, 3, 0.0f, true, false, 8.0f },

            // 14 — Hydra diplomatic villa luxury drive
            { 14, MissionType::VipEscort,
               "توصيل الضيف السري إلى حيدرة", "Hydra Hills VIP Escort",
               "YASMINE HYDRA", "amina", "حيدرة — الأبيار",
               -15.0f, 265.0f, -185.0f, 158.0f, 14.0f, 0, 9800, 420, 0, 1, 0.0f, true, false, 8.0f },

            // 15 — Telemly hairpin cliff drift race
            { 15, MissionType::StreetRace,
               "انجراف منحدرات تيليملي", "Telemly Cliffside Drift Run",
               "SOFIANE TELEMLY", "hamed", "تيليملي",
               -185.0f, 158.0f, -418.5f, 68.0f, 16.0f, 0, 10500, 450, 0, 0, 95.0f, true, false, 7.5f },

            // 16 — Bouzareah mountain radio relay briefcase
            { 16, MissionType::BriefcaseHeist,
               "شيفرة مرتفعات بوزريعة", "Bouzareah Crest Cipher Case",
               "NABIL BEO", "jamal", "بوزريعة",
               -418.5f, 68.0f, -375.0f, 295.0f, 15.0f, 0, 11200, 480, 3, 2, 0.0f, true, false, 8.0f },

            // 17 — Cheraga west strip rival ambush
            { 17, MissionType::AmbushDefense,
               "تصفية كمين الشراقة الغربي", "Cheraga West Strip Clash",
               "REDA EL-KAID", "ismael", "الشراقة",
               -375.0f, 295.0f, -190.0f, 388.0f, 15.0f, 0, 12000, 510, 4, 2, 0.0f, true, false, 8.0f },

            // 18 — Ouled Fayet midnight courier relay
            { 18, MissionType::TmaxCourier,
               "سباق البريد نحو أولاد فايت", "Ouled Fayet TMAX Relay",
               "SOFIANE TELEMLY", "hamed", "أولاد فايت",
               -190.0f, 388.0f, 10.0f, 378.0f, 15.0f, 0, 12600, 540, 0, 1, 85.0f, true, false, 7.5f },

            // 19 — Bir Mourad Rais roundabout armored drop
            { 19, MissionType::ConvoyIntercept,
               "شحنة ساحة بئر مراد رايس", "Bir Mourad Rais Armored Drop",
               "DJAMEL PORT", "jamal", "بئر مراد رايس",
               10.0f, 378.0f, 248.0f, 358.0f, 16.0f, 0, 13500, 580, 4, 3, 110.0f, true, false, 8.0f },

            // 20 — Birkhadem southern back-alley vault
            { 20, MissionType::BriefcaseHeist,
               "خزينة أزقة بئر خادم", "Birkhadem Back-Alley Vault",
               "TARIK KOUBA", "ismael", "بئر خادم",
               248.0f, 358.0f, 0.0f, 136.0f, 15.0f, 0, 14500, 620, 3, 2, 0.0f, true, false, 8.0f },

            // 21 — RN11 Bay of Algiers full-throttle cannonball
            { 21, MissionType::StreetRace,
               "سباق الكورنيش السريع RN11", "Algiers Bay RN11 Cannonball",
               "DJAMEL PORT", "jamal", "خليج الجزائر",
               0.0f, -328.0f, 335.0f, -268.0f, 18.0f, 0, 16000, 680, 0, 2, 78.0f, true, false, 7.5f },

            // 22 — DGSN Perimeter distraction & 3-star escape
            { 22, MissionType::EvadePolice,
               "تشتيت دوريات غابة الأقواس", "Bois des Arcades Heat Run",
               "YASMINE HYDRA", "amina", "غابة الأقواس",
               88.0f, 18.0f, -308.0f, -195.0f, 18.0f, 0, 18500, 760, 0, 4, 0.0f, true, false, 8.0f },

            // 23 — GRAND FINALE: LAMA unites ALL Algiers crews at Maqam Echahid!
            { 23, MissionType::FinaleHeist,
               "العملية الكبرى: تاج البهجة", "Grand Finale: Crown of El Bahdja",
               "REDA EL-KAID", "ismael", "مقام الشهيد",
               -52.0f, 36.0f, 288.0f, -248.0f, 18.0f, 0, 35000, 1500, 5, 4, 0.0f, true, false, 9.0f },
        };

        // 18 sunlit golden DZD cash pickups across core & new Algiers districts
        pickups_ = {
            {  0,  -16.0f,   49.0f,  500, false, 0.0f },
            {  1,   16.0f,   49.0f,  500, false, 0.7f },
            {  2,  -42.0f,   28.0f, 1000, false, 1.4f },
            {  3,   42.0f,   24.0f, 1000, false, 2.1f },
            {  4,    0.0f,   72.0f,  750, false, 2.8f },
            {  5,    0.0f,  136.0f, 1250, false, 3.2f }, // Ouled Gens Mauvais alley!
            {  6,  -78.0f,   -6.0f, 1000, false, 3.5f },
            {  7,   78.0f,   -6.0f, 1000, false, 4.2f },
            {  8, -112.0f,   66.0f, 1250, false, 4.9f },
            {  9,  -95.0f, -168.0f, 1500, false, 5.6f },
            { 10, -258.0f, -148.0f, 1500, false, 0.4f }, // Casbah Haute
            { 11,  148.0f, -145.0f, 1500, false, 1.1f },
            { 12,    0.0f, -322.0f, 2000, false, 1.8f },
            { 13, -415.0f, -135.0f, 2000, false, 2.4f }, // Climat de France
            { 14,  438.0f, -172.0f, 2200, false, 3.1f }, // El Harrach
            { 15,  422.0f,   32.0f, 2000, false, 3.9f }, // Hussein Dey
            { 16,   10.0f,  378.0f, 2500, false, 4.6f }, // Bir Mourad Rais
            { 17, -375.0f,  295.0f, 2500, false, 5.3f }, // Cheraga
        };

        save_ = EconomySaveData{};
        stage_ = MissionStage::ActionObjective; // Mission 0 skips meet stage
        parleyTimerS_ = 0.0f;
        actionTimerS_ = 0.0f;
        rivalsRemaining_ = 0;
        justCompletedMissionId_ = -1;
        justPickedAmount_ = 0;
        missionBannerTimerS_ = 0.0f;
        pendingAudio_ = {};
        justEnteredAction_ = false;
        SyncStageForCurrentMission();
    }

    void ApplySave(const EconomySaveData& data) noexcept
    {
        save_.dinar = std::max(0, data.dinar);
        save_.respectXp = std::max(0, data.respectXp);
        save_.currentMissionIdx = Clamp(data.currentMissionIdx, 0, std::max(0, static_cast<int>(missions_.size()) - 1));
        save_.completedMissions = std::max(0, data.completedMissions);
        save_.turboLevel = Clamp(data.turboLevel, 0, 3);
        save_.tmaxTuneLevel = Clamp(data.tmaxTuneLevel, 0, 3);
        save_.unlockedOutfitsMask = std::max(1, data.unlockedOutfitsMask);
        save_.collectedPickupsMask = data.collectedPickupsMask;
        for (size_t i = 0; i < pickups_.size() && i < 32; ++i)
            pickups_[i].collected = ((save_.collectedPickupsMask & (1u << i)) != 0u);
        SyncStageForCurrentMission();
    }

    void SelectMission(int missionIdx) noexcept
    {
        if (missions_.empty()) return;
        save_.currentMissionIdx = ((missionIdx % static_cast<int>(missions_.size())) + static_cast<int>(missions_.size()))
                                % static_cast<int>(missions_.size());
        SyncStageForCurrentMission();
    }

    void SkipParleyDialogue() noexcept
    {
        if (stage_ == MissionStage::ParleyDialogue)
        {
            BeginActionStage();
        }
    }

    void NotifyRivalDefeated() noexcept
    {
        if (stage_ == MissionStage::ActionObjective && rivalsRemaining_ > 0)
            --rivalsRemaining_;
    }

    // Legacy 5-argument Step overload (keeps existing tests 100% compatible!)
    bool Step(float dt, const Vec3& playerPos, bool inGrandCafe, int completedPrayersCount, int& ioEngineDinar) noexcept
    {
        (void)completedPrayersCount;
        return StepGang(dt, playerPos, inGrandCafe, 0, ioEngineDinar);
    }

    // Full v7.0.0 GTA 3-stage gang mission step
    bool StepGang(float dt, const Vec3& playerPos, bool inGrandCafe, int currentWantedStars, int& ioEngineDinar) noexcept
    {
        bool dirty = false;
        justCompletedMissionId_ = -1;
        justPickedAmount_ = 0;
        pendingAudio_ = {};
        justEnteredAction_ = false;
        missionBannerTimerS_ = std::max(0.0f, missionBannerTimerS_ - dt);

        save_.dinar = std::max(0, ioEngineDinar);

        // 1. Check floating golden DZD pickups
        for (size_t i = 0; i < pickups_.size(); ++i)
        {
            auto& pk = pickups_[i];
            if (pk.collected) continue;
            pk.bobPhase += dt * 2.6f;
            const float dSq = (playerPos.x - pk.x) * (playerPos.x - pk.x) + (playerPos.z - pk.z) * (playerPos.z - pk.z);
            if (dSq <= 3.6f * 3.6f)
            {
                pk.collected = true;
                if (i < 32) save_.collectedPickupsMask |= (1u << i);
                ioEngineDinar += pk.amountDzd;
                save_.dinar = ioEngineDinar;
                justPickedAmount_ = pk.amountDzd;
                dirty = true;
            }
        }

        if (missions_.empty()) return dirty;
        const int idx = save_.currentMissionIdx % static_cast<int>(missions_.size());
        const auto& m = missions_[static_cast<size_t>(idx)];

        // 2. Stage state machine
        if (stage_ == MissionStage::DriveToMeet)
        {
            const float dMeet = std::hypot(playerPos.x - m.meetX, playerPos.z - m.meetZ);
            if (dMeet <= 11.5f || (m.type == MissionType::TeaDelivery && inGrandCafe))
            {
                stage_ = MissionStage::ParleyDialogue;
                parleyTimerS_ = m.parleyDurationS;
                pendingAudio_ = { m.id, false }; // Trigger fluent AI Algerian Arabic parley voice + dual subtitles!
            }
            return dirty;
        }

        if (stage_ == MissionStage::ParleyDialogue)
        {
            parleyTimerS_ -= dt;
            if (parleyTimerS_ <= 0.0f)
            {
                BeginActionStage();
            }
            return dirty;
        }

        // Stage 2: ActionObjective
        if (m.timeLimitS > 0.0f && actionTimerS_ > 0.0f)
        {
            actionTimerS_ = std::max(0.0f, actionTimerS_ - dt);
            if (actionTimerS_ <= 0.0f)
            {
                // Generous retry: reset back to action start timer so player never gets stuck!
                actionTimerS_ = m.timeLimitS;
            }
        }

        bool complete = false;
        const float dTarget = std::hypot(playerPos.x - m.targetX, playerPos.z - m.targetZ);
        switch (m.type)
        {
            case MissionType::CollectDinar:
                complete = (save_.dinar >= m.targetDinar);
                break;
            case MissionType::AmbushDefense:
                complete = (rivalsRemaining_ <= 0 && dTarget <= m.triggerRadiusM + 14.0f) || (dTarget <= 7.5f && rivalsRemaining_ <= 0);
                break;
            case MissionType::EvadePolice:
                complete = (dTarget <= m.triggerRadiusM + 6.0f && currentWantedStars <= 1);
                break;
            case MissionType::FinaleHeist:
                complete = (dTarget <= m.triggerRadiusM + 6.0f && rivalsRemaining_ <= 0);
                break;
            default:
                complete = (dTarget <= m.triggerRadiusM);
                break;
        }

        if (complete)
        {
            ioEngineDinar += m.rewardDinar;
            save_.dinar = ioEngineDinar;
            save_.respectXp += m.rewardRespect;
            save_.completedMissions += 1;
            justCompletedMissionId_ = m.id;
            pendingAudio_ = { m.id, true }; // Trigger fluent AI completion voice!
            missionBannerTimerS_ = 4.6f;
            save_.currentMissionIdx = (idx + 1) % static_cast<int>(missions_.size());
            if (save_.currentMissionIdx == 0)
            {
                save_.collectedPickupsMask = 0;
                for (auto& pk : pickups_) pk.collected = false;
            }
            SyncStageForCurrentMission();
            dirty = true;
        }
        return dirty;
    }

    // Shop purchase actions (itemId: 1=Car Turbo Upgrade, 2=TMAX Sport Tune, 3=BledSport Outfit Pack)
    bool PurchaseUpgrade(int itemId, int& ioEngineDinar) noexcept
    {
        int cost = 0;
        if (itemId == 1)
        {
            if (save_.turboLevel >= 3) return false;
            cost = 2500 * (save_.turboLevel + 1);
            if (ioEngineDinar < cost) return false;
            ioEngineDinar -= cost;
            save_.turboLevel += 1;
        }
        else if (itemId == 2)
        {
            if (save_.tmaxTuneLevel >= 3) return false;
            cost = 2000 * (save_.tmaxTuneLevel + 1);
            if (ioEngineDinar < cost) return false;
            ioEngineDinar -= cost;
            save_.tmaxTuneLevel += 1;
        }
        else if (itemId == 3)
        {
            cost = 1500;
            if (ioEngineDinar < cost) return false;
            ioEngineDinar -= cost;
            save_.unlockedOutfitsMask = 0xFF;
        }
        else
        {
            return false;
        }
        save_.dinar = ioEngineDinar;
        return true;
    }

    float GetCarPowerMultiplier() const noexcept { return 1.0f + save_.turboLevel * 0.16f; }
    float GetTmaxPowerMultiplier() const noexcept { return 1.0f + save_.tmaxTuneLevel * 0.16f; }

    const MissionDef& GetActiveMission() const noexcept
    {
        return missions_[static_cast<size_t>(save_.currentMissionIdx % static_cast<int>(missions_.size()))];
    }
    const std::vector<MissionDef>& GetAllMissions() const noexcept { return missions_; }
    MissionStage GetStage() const noexcept { return stage_; }
    float GetParleyTimerS() const noexcept { return parleyTimerS_; }
    float GetActionTimerS() const noexcept { return actionTimerS_; }
    int   GetRivalsRemaining() const noexcept { return rivalsRemaining_; }
    bool  ConsumeJustEnteredAction() noexcept { const bool r = justEnteredAction_; justEnteredAction_ = false; return r; }
    MissionAudioTrigger ConsumeAudioTrigger() noexcept { const auto r = pendingAudio_; pendingAudio_ = {}; return r; }

    // Active GPS coordinates (points to Gang Crew in stage 0/1, then Action target in stage 2!)
    Vec2 GetActiveWaypointXZ() const noexcept
    {
        const auto& m = GetActiveMission();
        if (stage_ == MissionStage::DriveToMeet || stage_ == MissionStage::ParleyDialogue)
            return {m.meetX, m.meetZ};
        return {m.targetX, m.targetZ};
    }

    const std::vector<DinarPickup>& GetPickups() const noexcept { return pickups_; }
    const EconomySaveData& GetSave() const noexcept { return save_; }
    int   GetJustCompletedMissionId() const noexcept { return justCompletedMissionId_; }
    int   GetJustPickedAmount() const noexcept { return justPickedAmount_; }
    float GetMissionBannerTimerS() const noexcept { return missionBannerTimerS_; }

private:
    void SyncStageForCurrentMission() noexcept
    {
        const auto& m = GetActiveMission();
        stage_ = m.skipMeetStage ? MissionStage::ActionObjective : MissionStage::DriveToMeet;
        parleyTimerS_ = 0.0f;
        actionTimerS_ = m.skipMeetStage ? m.timeLimitS : 0.0f;
        rivalsRemaining_ = m.skipMeetStage ? m.rivalCount : 0;
    }

    void BeginActionStage() noexcept
    {
        const auto& m = GetActiveMission();
        stage_ = MissionStage::ActionObjective;
        parleyTimerS_ = 0.0f;
        actionTimerS_ = m.timeLimitS;
        rivalsRemaining_ = m.rivalCount;
        justEnteredAction_ = true;
    }

    std::vector<MissionDef> missions_;
    std::vector<DinarPickup> pickups_;
    EconomySaveData save_;
    MissionStage stage_ = MissionStage::ActionObjective;
    float parleyTimerS_ = 0.0f;
    float actionTimerS_ = 0.0f;
    int   rivalsRemaining_ = 0;
    int   justCompletedMissionId_ = -1;
    int   justPickedAmount_ = 0;
    float missionBannerTimerS_ = 0.0f;
    MissionAudioTrigger pendingAudio_{};
    bool  justEnteredAction_ = false;
};

} // namespace ElBahdja::Core
