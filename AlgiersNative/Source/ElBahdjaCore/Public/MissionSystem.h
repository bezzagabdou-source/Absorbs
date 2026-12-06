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
// MissionSystem.h — Algiers Story & Street Missions + Collectibles + Shop Economy
// Starts cleanly with the iconic Dzair-style objective: "اجمع 4000 دج · Collect 4000 DZD"!
// Supports full deterministic save/load snapshot for Android SharedPreferences.
// ============================================================================

enum class MissionType : uint8_t
{
    CollectDinar = 0,    // Mission 0: اجمع 4000 دج (Collect 4000 DZD around Riadh El Feth!)
    TeaDelivery,         // Mission 1: توصيل شاي بالنعناع من مقهى البهجة إلى مقام الشهيد
    TaxiRun,             // Mission 2: توصيلة طاكسي سريعة إلى شارع بلوزداد
    MosquePrayer,        // Mission 3: زيارة المسجد وإتمام صلاة واحدة
    CityExplore,         // Mission 4: جولة بالمركبة إلى ساحة كتشاوة وباب الوادي
    SablettesSprint      // Mission 5: سباق الكورنيش نحو ميناء الجزائر والصابلات
};

struct MissionDef
{
    int id = 0;
    MissionType type = MissionType::CollectDinar;
    const char* titleAr = "";
    const char* titleEn = "";
    float targetX = 0.0f;
    float targetZ = 0.0f;
    float triggerRadiusM = 7.5f;
    int targetDinar = 4000;
    int rewardDinar = 2500;
    bool hasWaypoint = false;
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
    int dinar = 3000;            // Matches iconic starting screenshot (3,000 DZD -> collect 4,000 DZD!)
    int currentMissionIdx = 0;
    int completedMissions = 0;
    int turboLevel = 0;          // 0..3
    int tmaxTuneLevel = 0;       // 0..3
    int unlockedOutfitsMask = 1; // Bitmask for Lacoste outfits
    uint32_t collectedPickupsMask = 0;
};

class AlgiersMissionSystem
{
public:
    void Initialize()
    {
        missions_ = {
            { 0, MissionType::CollectDinar, "اجمع 4000 دج", "Collect 4000 DZD",
              -22.0f, 32.0f, 8.0f, 4000, 1500, true },
            { 1, MissionType::TeaDelivery,  "زُر مقهى البهجة الشعبي", "Visit Grand Chaabi Cafe",
              -56.0f, 24.0f, 9.0f, 0, 2200, true },
            { 2, MissionType::MosquePrayer, "ادخل المسجد وصلِّ ركعتين", "Enter Mosque & Complete Prayer",
              -136.0f, 82.0f, 14.0f, 0, 3000, true },
            { 3, MissionType::TaxiRun,      "توصيلة سريعة إلى بلوزداد", "Express Taxi to Belouizdad",
              -108.0f, -195.0f, 15.0f, 0, 4500, true },
            { 4, MissionType::CityExplore,  "استكشف مسجد كتشاوة التاريخي", "Explore Ketchaoua Mosque",
              -165.0f, -214.0f, 14.0f, 0, 5000, true },
            { 5, MissionType::SablettesSprint, "جولة الكورنيش والصابلات", "Bay of Algiers Corniche Run",
              288.0f, -248.0f, 18.0f, 0, 7500, true },
        };

        // 12 crisp sunlit DZD cash pickup envelopes across Algiers plazas & sidewalks
        pickups_ = {
            {  0,  -16.0f,   49.0f,  500, false, 0.0f },
            {  1,   16.0f,   49.0f,  500, false, 0.7f },
            {  2,  -42.0f,   28.0f, 1000, false, 1.4f },
            {  3,   42.0f,   24.0f, 1000, false, 2.1f },
            {  4,    0.0f,   72.0f,  750, false, 2.8f },
            {  5,  -78.0f,   -6.0f, 1000, false, 3.5f },
            {  6,   78.0f,   -6.0f, 1000, false, 4.2f },
            {  7, -112.0f,   66.0f, 1250, false, 4.9f },
            {  8,  -95.0f, -168.0f, 1500, false, 5.6f },
            {  9, -155.0f, -212.0f, 1500, false, 0.4f },
            { 10,  148.0f, -145.0f, 1500, false, 1.1f },
            { 11,    0.0f, -322.0f, 2000, false, 1.8f },
        };

        save_ = EconomySaveData{};
        justCompletedMissionId_ = -1;
        justPickedAmount_ = 0;
        missionBannerTimerS_ = 0.0f;
    }

    void ApplySave(const EconomySaveData& data) noexcept
    {
        save_.dinar = std::max(0, data.dinar);
        save_.currentMissionIdx = Clamp(data.currentMissionIdx, 0, std::max(0, static_cast<int>(missions_.size()) - 1));
        save_.completedMissions = std::max(0, data.completedMissions);
        save_.turboLevel = Clamp(data.turboLevel, 0, 3);
        save_.tmaxTuneLevel = Clamp(data.tmaxTuneLevel, 0, 3);
        save_.unlockedOutfitsMask = std::max(1, data.unlockedOutfitsMask);
        save_.collectedPickupsMask = data.collectedPickupsMask;
        for (size_t i = 0; i < pickups_.size() && i < 32; ++i)
        {
            pickups_[i].collected = ((save_.collectedPickupsMask & (1u << i)) != 0u);
        }
    }

    // Returns true if a pickup or mission state changed (triggers auto-save in Java SharedPreferences)
    bool Step(float dt, const Vec3& playerPos, bool inGrandCafe, int completedPrayersCount, int& ioEngineDinar) noexcept
    {
        bool dirty = false;
        justCompletedMissionId_ = -1;
        justPickedAmount_ = 0;
        missionBannerTimerS_ = std::max(0.0f, missionBannerTimerS_ - dt);

        // Keep save dinar synchronized with engine dinar
        save_.dinar = std::max(0, ioEngineDinar);

        // 1. Check floating golden DZD pickups
        for (size_t i = 0; i < pickups_.size(); ++i)
        {
            auto& pk = pickups_[i];
            if (pk.collected) continue;
            pk.bobPhase += dt * 2.6f;
            const float dSq = (playerPos.x - pk.x) * (playerPos.x - pk.x) + (playerPos.z - pk.z) * (playerPos.z - pk.z);
            if (dSq <= 3.1f * 3.1f)
            {
                pk.collected = true;
                if (i < 32) save_.collectedPickupsMask |= (1u << i);
                ioEngineDinar += pk.amountDzd;
                save_.dinar = ioEngineDinar;
                justPickedAmount_ = pk.amountDzd;
                dirty = true;
            }
        }

        // 2. Evaluate active mission completion
        if (missions_.empty()) return dirty;
        const int idx = save_.currentMissionIdx % static_cast<int>(missions_.size());
        const auto& m = missions_[static_cast<size_t>(idx)];
        bool complete = false;

        switch (m.type)
        {
            case MissionType::CollectDinar:
                complete = (save_.dinar >= m.targetDinar);
                break;
            case MissionType::TeaDelivery:
                complete = inGrandCafe || (std::hypot(playerPos.x - m.targetX, playerPos.z - m.targetZ) <= m.triggerRadiusM);
                break;
            case MissionType::MosquePrayer:
                complete = (completedPrayersCount > baselinePrayers_);
                break;
            case MissionType::TaxiRun:
            case MissionType::CityExplore:
            case MissionType::SablettesSprint:
                complete = (std::hypot(playerPos.x - m.targetX, playerPos.z - m.targetZ) <= m.triggerRadiusM);
                break;
        }

        if (complete)
        {
            ioEngineDinar += m.rewardDinar;
            save_.dinar = ioEngineDinar;
            save_.completedMissions += 1;
            justCompletedMissionId_ = m.id;
            missionBannerTimerS_ = 4.2f;
            save_.currentMissionIdx = (idx + 1) % static_cast<int>(missions_.size());
            baselinePrayers_ = completedPrayersCount;
            // Respawn street pickups once a full cycle finishes so economy stays rich
            if (save_.currentMissionIdx == 0)
            {
                save_.collectedPickupsMask = 0;
                for (auto& pk : pickups_) pk.collected = false;
            }
            dirty = true;
        }
        return dirty;
    }

    // Shop purchase actions (itemId: 1=Car Turbo Upgrade, 2=TMAX Sport Tune, 3=Lacoste Outfit Pack)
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

    float GetCarPowerMultiplier() const noexcept { return 1.0f + save_.turboLevel * 0.14f; }
    float GetTmaxPowerMultiplier() const noexcept { return 1.0f + save_.tmaxTuneLevel * 0.14f; }

    const MissionDef& GetActiveMission() const noexcept
    {
        return missions_[static_cast<size_t>(save_.currentMissionIdx % static_cast<int>(missions_.size()))];
    }
    const std::vector<DinarPickup>& GetPickups() const noexcept { return pickups_; }
    const EconomySaveData& GetSave() const noexcept { return save_; }
    int GetJustCompletedMissionId() const noexcept { return justCompletedMissionId_; }
    int GetJustPickedAmount() const noexcept { return justPickedAmount_; }
    float GetMissionBannerTimerS() const noexcept { return missionBannerTimerS_; }

private:
    std::vector<MissionDef> missions_;
    std::vector<DinarPickup> pickups_;
    EconomySaveData save_{};
    int baselinePrayers_ = 0;
    int justCompletedMissionId_ = -1;
    int justPickedAmount_ = 0;
    float missionBannerTimerS_ = 0.0f;
};

} // namespace ElBahdja::Core
