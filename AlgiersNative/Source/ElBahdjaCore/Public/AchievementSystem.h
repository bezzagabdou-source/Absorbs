#pragma once

#include "MissionSystem.h"

#include <array>
#include <cstdint>

namespace ElBahdja::Core
{

enum class AchievementId : uint8_t
{
    FirstDinar = 0, FirstMission, FiveMissions, FullCampaign,
    StreetCollector, CasbahExplorer, HighRoller, RespectEarned,
    FirstUpgrade, FullyTuned, FullWardrobe, CapitalLegend, Count
};

struct AchievementDef
{
    AchievementId id;
    const char* titleAr;
    const char* titleEn;
    const char* descriptionAr;
    const char* descriptionEn;
};

inline constexpr size_t kAchievementCount = static_cast<size_t>(AchievementId::Count);
inline constexpr uint32_t kAllAchievementBits = (1u << kAchievementCount) - 1u;
inline constexpr std::array<AchievementDef, kAchievementCount> kAchievementCatalog{{
    {AchievementId::FirstDinar, "أول دينار", "First Dinar", "اجمع أول ظرف دنانير", "Collect your first cash envelope"},
    {AchievementId::FirstMission, "بداية الحومة", "Getting Started", "أكمل أول مهمة", "Complete your first mission"},
    {AchievementId::FiveMissions, "وجه معروف", "Known Face", "أكمل خمس مهام", "Complete five missions"},
    {AchievementId::FullCampaign, "حملة كاملة", "Full Campaign", "أكمل 24 مهمة", "Complete the 24-mission campaign"},
    {AchievementId::StreetCollector, "لمّام الدنانير", "Street Collector", "اجمع 8 أظرفة", "Collect eight city cash envelopes"},
    {AchievementId::CasbahExplorer, "مستكشف القصبة", "Casbah Explorer", "اعثر على ظرف القصبة العليا", "Find the Upper Casbah envelope"},
    {AchievementId::HighRoller, "مول الملايين", "High Roller", "وصل رصيدك إلى 20,000 دج", "Reach 20,000 DZD"},
    {AchievementId::RespectEarned, "الهيبة", "Street Respect", "اجمع 1,000 نقطة احترام", "Earn 1,000 respect XP"},
    {AchievementId::FirstUpgrade, "أول تعديل", "First Upgrade", "اشترِ أول ترقية", "Purchase your first upgrade"},
    {AchievementId::FullyTuned, "معدّل للآخر", "Fully Tuned", "أوصل ترقيتي السيارة وTMAX للمستوى 3", "Max out car and TMAX upgrades"},
    {AchievementId::FullWardrobe, "ستايل البهجة", "Fresh Fit", "افتح حزمة الأزياء", "Unlock the outfit pack"},
    {AchievementId::CapitalLegend, "أسطورة العاصمة", "Capital Legend", "أكمل الحملة ومعك 50,000 دج", "Finish the campaign holding 50,000 DZD"},
}};

// Deterministic rules use the existing campaign save. Each platform persists
// the unlock history separately and displays only newly earned achievements.
class AchievementSystem final
{
public:
    static constexpr uint32_t Evaluate(const EconomySaveData& save) noexcept
    {
        const int missions = save.completedMissions < 0 ? 0 : save.completedMissions;
        const int dinar = save.dinar < 0 ? 0 : save.dinar;
        const int respect = save.respectXp < 0 ? 0 : save.respectXp;
        const uint32_t pickups = save.collectedPickupsMask & ((1u << 18u) - 1u);
        uint32_t mask = 0;
        const auto unlock = [&mask](AchievementId id, bool condition) constexpr {
            if (condition) mask |= 1u << static_cast<uint8_t>(id);
        };
        unlock(AchievementId::FirstDinar, pickups != 0u);
        unlock(AchievementId::FirstMission, missions >= 1);
        unlock(AchievementId::FiveMissions, missions >= 5);
        unlock(AchievementId::FullCampaign, missions >= kLamaMissionCount);
        unlock(AchievementId::StreetCollector, PopCount(pickups) >= 8);
        unlock(AchievementId::CasbahExplorer, (pickups & (1u << 10u)) != 0u);
        unlock(AchievementId::HighRoller, dinar >= 20000);
        unlock(AchievementId::RespectEarned, respect >= 1000);
        unlock(AchievementId::FirstUpgrade, save.turboLevel > 0 || save.tmaxTuneLevel > 0 || save.unlockedOutfitsMask != 1);
        unlock(AchievementId::FullyTuned, save.turboLevel >= 3 && save.tmaxTuneLevel >= 3);
        unlock(AchievementId::FullWardrobe, save.unlockedOutfitsMask != 1);
        unlock(AchievementId::CapitalLegend, missions >= kLamaMissionCount && dinar >= 50000);
        return mask & kAllAchievementBits;
    }

    static constexpr uint32_t NewlyUnlocked(uint32_t oldMask, const EconomySaveData& save) noexcept
    {
        return Evaluate(save) & ~oldMask & kAllAchievementBits;
    }

    static constexpr bool IsUnlocked(uint32_t mask, AchievementId id) noexcept
    {
        const auto index = static_cast<uint8_t>(id);
        return index < kAchievementCount && (mask & (1u << index)) != 0u;
    }

private:
    static constexpr int PopCount(uint32_t value) noexcept
    {
        int count = 0;
        while (value != 0u) { value &= value - 1u; ++count; }
        return count;
    }
};

} // namespace ElBahdja::Core
