#include "stdafx.h"
#include "GameLogic/Automation/QuickAttack.h"

#include "GameLogic/Automation/Attack.h"
#include "GameLogic/Automation/Skill.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"

#include <cmath>

extern int SelectedCharacter;
extern int HeroKey;

namespace GameLogic::Automation
{
namespace
{
// How far beyond its reach the path finder may search, as for the control socket's attacks.
constexpr int HuntingDistance = 10;

bool IsLivingMonster(CHARACTER& character)
{
    return character.Object.Live && character.Dead == 0 && IsMonster(&character);
}

float TilesFromHero(const CHARACTER& character)
{
    const float dx = static_cast<float>(character.PositionX - Hero->PositionX);
    const float dy = static_cast<float>(character.PositionY - Hero->PositionY);
    return std::hypot(dx, dy);
}

int NearestMonsterKey(float reachTiles)
{
    int nearestKey = -1;
    float nearestTiles = reachTiles;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
    {
        CHARACTER& character = CharactersClient[i];
        if (!IsLivingMonster(character))
            continue;
        const float tiles = TilesFromHero(character);
        if (tiles <= nearestTiles)
        {
            nearestTiles = tiles;
            nearestKey = character.Key;
        }
    }
    return nearestKey;
}

QuickAttackResult FromAttack(AttackResult result)
{
    switch (result)
    {
    case AttackResult::Attacked:
        return QuickAttackResult::Acted;
    case AttackResult::Approaching:
    case AttackResult::Busy:
        return QuickAttackResult::Working;
    case AttackResult::NoTarget:
    case AttackResult::NotInView:
    case AttackResult::NotAttackable:
        return QuickAttackResult::NoTarget;
    case AttackResult::NoPath:
    case AttackResult::Blocked:
    case AttackResult::NoArrows:
    case AttackResult::SafeZone:
        return QuickAttackResult::Refused;
    }
    return QuickAttackResult::Refused;
}

// Results after which a plain attack is tried instead of the skill.
bool SkillCannotBeCast(SkillResult result)
{
    return result == SkillResult::Refused || result == SkillResult::NotReady;
}

QuickAttackResult FromSkill(SkillResult result)
{
    switch (result)
    {
    case SkillResult::Cast:
        return QuickAttackResult::Acted;
    case SkillResult::Approaching:
    case SkillResult::Busy:
    case SkillResult::NotReady:
        return QuickAttackResult::Working;
    case SkillResult::NoTarget:
    case SkillResult::NotInView:
    case SkillResult::NotAttackable:
        return QuickAttackResult::NoTarget;
    case SkillResult::NoPath:
    case SkillResult::Blocked:
    case SkillResult::Refused:
        return QuickAttackResult::Refused;
    }
    return QuickAttackResult::Refused;
}

bool IsKnownSkill(ActionSkillType skill)
{
    return skill > AT_SKILL_UNDEFINED && g_SkillDatabase.Find(skill) != nullptr;
}
} // namespace

int QuickAttackTarget(float reachTiles)
{
    if (Hero == nullptr)
        return -1;
    if (SelectedCharacter >= 0 && SelectedCharacter < MAX_CHARACTERS_CLIENT)
    {
        CHARACTER& selected = CharactersClient[SelectedCharacter];
        if (IsLivingMonster(selected))
            return selected.Key;
    }
    return NearestMonsterKey(reachTiles);
}

QuickAttackResult QuickAttackStep(ActionSkillType skill)
{
    const int target = QuickAttackTarget();
    if (target < 0)
        return QuickAttackResult::NoTarget;

    if (IsKnownSkill(skill))
    {
        const SkillResult cast = CastSkill(skill, true, target, false, HuntingDistance);
        if (!SkillCannotBeCast(cast))
            return FromSkill(cast);
    }
    return FromAttack(AttackObject(target, false, HuntingDistance));
}

QuickAttackResult CastAtSelf(ActionSkillType skill)
{
    if (Hero == nullptr || !IsKnownSkill(skill))
        return QuickAttackResult::Refused;
    // Players allowed: the hero is one.
    return FromSkill(CastSkill(skill, true, HeroKey, true, HuntingDistance));
}
} // namespace GameLogic::Automation
