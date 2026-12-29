// What a skill is for, as the MU Helper sorts them: attacks, buffs, healing and defence.
#pragma once

namespace GameLogic::Skills::Roles
{
// Anything that is not a buff, healing or defence skill.
[[nodiscard]] bool IsAttack(int iSkillType);
[[nodiscard]] bool IsBuff(int iSkillType);
[[nodiscard]] bool IsHealing(int iSkillType);
[[nodiscard]] bool IsDefense(int iSkillType);
// A skill the hero casts on the spot, with nobody to aim at: a buff, healing or defence skill at the hero, a summon.
[[nodiscard]] bool NeedsNoTarget(int iSkillType);
} // namespace GameLogic::Skills::Roles
