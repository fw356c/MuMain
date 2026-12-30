#include "stdafx.h"

#include "UI/Character/StatLineFormats.h"

#include "I18N/All.h"

namespace UI::Character
{
StatLineFormats GetStatLineFormats(bool touch)
{
    using namespace I18N;
    if (touch)
    {
        return {.damageRate = Game::TouchStatDamageRate,
                .damage = Game::TouchStatDamage,
                .hit = Game::TouchStatHit,
                .hitPlus = Game::TouchStatHitPlus,
                .defenseRatePlus = Game::TouchStatDefenseRatePlus,
                .defenseRate = Game::TouchStatDefenseRate,
                .defenseBonus = Game::TouchStatDefenseRate,
                .defense = Game::TouchStatDefense,
                .attackSpeed = Game::TouchStatSpeed,
                .block = Game::TouchStatBlock,
                .blockPlus = Game::TouchStatBlockPlus,
                .life = Game::TouchStatLife,
                .mana = Game::TouchStatMana,
                .wizardryPlus = Game::TouchStatWizardryPlus,
                .wizardry = Game::TouchStatWizardry,
                .skillDamage = Game::TouchStatSkillDamage};
    }
    return {.damageRate = Game::DmgRateDDD,
            .damage = Game::DmgDD,
            .hit = Game::AttackRateD,
            .hitPlus = Game::AttackRateDD,
            .defenseRatePlus = Game::DefenseRateDDD,
            .defenseRate = Game::DefenseRateDD,
            .defenseBonus = Game::DefenseDD,
            .defense = Game::DefenseD,
            .attackSpeed = Game::AttackSpeedD,
            .block = Game::DefenseRateD,
            .blockPlus = Game::DefenseRateDD2110,
            .life = Game::HPDD,
            .mana = Game::ManaDD,
            .wizardryPlus = Game::WizardryDmgDDD,
            .wizardry = Game::WizardryDmgDD216,
            .skillDamage = Game::SkillDamageD};
}
} // namespace UI::Character
