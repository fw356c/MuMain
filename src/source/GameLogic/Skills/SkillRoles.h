// What a skill is for, as the MU Helper sorts them: attacks, buffs, healing and defence.
#pragma once

namespace GameLogic::Skills::Roles
{
// Anything that is not a buff, healing or defence skill.
[[nodiscard]] bool IsAttack(int iSkillType);
[[nodiscard]] bool IsBuff(int iSkillType);
[[nodiscard]] bool IsHealing(int iSkillType);
[[nodiscard]] bool IsDefense(int iSkillType);
} // namespace GameLogic::Skills::Roles
