#include "stdafx.h"
#include "GameLogic/Skills/SkillRoles.h"

// Moved from CMuHelperSkillPicker, unchanged: the helper's skill picker and the touch HUD both ask.
namespace GameLogic::Skills::Roles
{
bool IsAttack(int iSkillType)
{
    return !IsBuff(iSkillType) && !IsDefense(iSkillType) && !IsHealing(iSkillType);
}

bool IsBuff(int iSkillType)
{
    switch (iSkillType)
    {
    // BK
    case AT_SKILL_SWELL_LIFE:
    case AT_SKILL_SWELL_LIFE_STR:
    case AT_SKILL_SWELL_LIFE_PROFICIENCY:
    // Elf
    case AT_SKILL_INFINITY_ARROW:
    case AT_SKILL_INFINITY_ARROW_STR:
    case AT_SKILL_DEFENSE:
    case AT_SKILL_DEFENSE_STR:
    case AT_SKILL_DEFENSE_MASTERY:
    case AT_SKILL_ATTACK:
    case AT_SKILL_ATTACK_STR:
    case AT_SKILL_ATTACK_MASTERY:
    // DW
    case AT_SKILL_SOUL_BARRIER:
    case AT_SKILL_SOUL_BARRIER_STR:
    case AT_SKILL_SOUL_BARRIER_PROFICIENCY:
    case AT_SKILL_EXPANSION_OF_WIZARDRY:
    case AT_SKILL_EXPANSION_OF_WIZARDRY_STR:
    case AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY:
    // DL
    case AT_SKILL_ADD_CRITICAL:
    case AT_SKILL_ADD_CRITICAL_STR1:
    case AT_SKILL_ADD_CRITICAL_STR2:
    case AT_SKILL_ADD_CRITICAL_STR3:
    // Summoner
    case AT_SKILL_ALICE_BERSERKER:
    case AT_SKILL_ALICE_BERSERKER_STR:
    case AT_SKILL_BerserkerProficiency:
    case AT_SKILL_ALICE_THORNS:
    // RF
    case AT_SKILL_ATT_UP_OURFORCES:
    case AT_SKILL_HP_UP_OURFORCES:
    case AT_SKILL_DEF_UP_OURFORCES:
    case AT_SKILL_HP_UP_OURFORCES_STR:
    case AT_SKILL_DEF_UP_OURFORCES_MASTERY:
    case AT_SKILL_DEF_UP_OURFORCES_STR:
        return true;
    }
    return false;
}

bool IsHealing(int iSkillType)
{
    switch (iSkillType)
    {
    case AT_SKILL_HEALING:
    case AT_SKILL_HEALING_STR:
    case AT_SKILL_ALICE_DRAINLIFE:
    case AT_SKILL_ALICE_DRAINLIFE_STR:
        return true;
    }
    return false;
}

bool IsDefense(int iSkillType)
{
    switch (iSkillType)
    {
    case AT_SKILL_DEFENSE:
    case AT_SKILL_DEFENSE_STR:
        return true;
    }
    return false;
}

bool NeedsNoTarget(int iSkillType)
{
    // Goblin, Stone Golem, Assassin, Elite Yeti, Dark Knight, Bali and Soldier.
    constexpr int ElfSummonCount = 7;
    const bool elfSummon = iSkillType >= AT_SKILL_SUMMON && iSkillType < AT_SKILL_SUMMON + ElfSummonCount;
    // Blocking is the shield's defence: the hero raises the shield, whoever is near.
    return !IsAttack(iSkillType) || elfSummon || iSkillType == AT_SKILL_RECOVER ||
           iSkillType == AT_SKILL_PARTY_TELEPORT || iSkillType == AT_SKILL_BLOCKING;
}
} // namespace GameLogic::Skills::Roles
