#include "stdafx.h"
#include "UI/HUD/HeroGauges.h"

#include "Character/CharacterManager.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Network/Server/WSclient.h"

#include <algorithm>

namespace UI::Hud
{
namespace
{
constexpr double ExperienceTenths = 10.0;
constexpr int LastTenth = 9;
// The level formula's terms (CharacterMachine's experience table): (9 + L) * L * L * 10, and past
// level 255 another (9 + L') * L' * L' * 1000; a master level counts from level 400.
constexpr long long ExperienceFactor = 10;
constexpr long long OverLevelFactor = 1000;
constexpr long long OverLevelStart = 255;
constexpr long long MasterLevelOffset = 400;
constexpr long long MasterExperienceBase = 3892250000LL;

Gauge Clamped(int current, int maximum, int minimumMaximum)
{
    const int top = std::max(maximum, minimumMaximum);
    return {std::clamp(current, 0, std::max(top, 0)), top};
}

long long LevelTerm(long long level, long long factor)
{
    return (9 + level) * level * level * factor;
}

// The experience at which the level began.
long long LevelStartExperience(long long level, bool master)
{
    if (master)
    {
        const long long totalLevel = level + MasterLevelOffset;
        const long long overLevel = totalLevel - OverLevelStart;
        const long long total = LevelTerm(totalLevel, ExperienceFactor) + LevelTerm(overLevel, OverLevelFactor);
        return (total - MasterExperienceBase) / 2;
    }
    const long long priorLevel = level - 1;
    if (priorLevel <= 0)
        return 0;
    long long start = LevelTerm(priorLevel, ExperienceFactor);
    if (priorLevel > OverLevelStart)
        start += LevelTerm(priorLevel - OverLevelStart, OverLevelFactor);
    return start;
}
} // namespace

HeroGauges ReadHeroGauges()
{
    HeroGauges gauges;
    if (Hero == nullptr || CharacterAttribute == nullptr)
        return gauges;
    if (gCharacterManager.IsMasterLevel(Hero->Class))
    {
        gauges.life = Clamped(CharacterAttribute->Life, Master_Level_Data.wMaxLife, 0);
        gauges.mana = Clamped(CharacterAttribute->Mana, Master_Level_Data.wMaxMana, 0);
        gauges.ag = Clamped(CharacterAttribute->SkillMana, Master_Level_Data.wMaxBP, 1);
        gauges.sd = Clamped(CharacterAttribute->Shield, Master_Level_Data.wMaxShield, 1);
        return gauges;
    }
    gauges.life = Clamped(CharacterAttribute->Life, CharacterAttribute->LifeMax, 0);
    gauges.mana = Clamped(CharacterAttribute->Mana, CharacterAttribute->ManaMax, 0);
    gauges.ag = Clamped(CharacterAttribute->SkillMana, CharacterAttribute->SkillManaMax, 1);
    gauges.sd = Clamped(CharacterAttribute->Shield, CharacterAttribute->ShieldMax, 1);
    return gauges;
}

ExperienceProgress ReadExperienceProgress()
{
    ExperienceProgress progress;
    if (CharacterAttribute == nullptr)
        return progress;
    const bool master =
        gCharacterManager.IsMasterExperienceActive(CharacterAttribute->Class, CharacterAttribute->Level);
    long long level = CharacterAttribute->Level;
    if (master)
    {
        level = Master_Level_Data.nMLevel;
        progress.experience = static_cast<long long>(Master_Level_Data.lMasterLevel_Experince);
        progress.nextLevelExperience = static_cast<long long>(Master_Level_Data.lNext_MasterLevel_Experince);
    }
    else
    {
        progress.experience = static_cast<long long>(CharacterAttribute->Experience);
        progress.nextLevelExperience = static_cast<long long>(CharacterAttribute->NextExperience);
    }

    progress.master = master;
    const long long start = LevelStartExperience(level, master);
    const bool lastNormalLevel = !master && level >= CCharacterManager::MasterExperienceUnlockLevel;
    progress.atMaximum = lastNormalLevel || progress.nextLevelExperience <= start;
    const long long end = std::max(progress.nextLevelExperience, start);
    const double needed = static_cast<double>(end - start);
    const double reached =
        std::clamp(static_cast<double>(progress.experience), static_cast<double>(start), static_cast<double>(end)) -
        static_cast<double>(start);
    progress.levelFraction = needed > 0.0 ? std::clamp(reached / needed, 0.0, 1.0) : 0.0;

    const double tenths = progress.levelFraction * ExperienceTenths;
    progress.tenth = std::clamp(static_cast<int>(tenths), 0, LastTenth);
    progress.tenthFraction = std::clamp(tenths - static_cast<double>(static_cast<long long>(tenths)), 0.0, 1.0);
    if (progress.levelFraction >= 1.0)
    {
        progress.tenth = LastTenth;
        progress.tenthFraction = 1.0;
    }
    return progress;
}
} // namespace UI::Hud
