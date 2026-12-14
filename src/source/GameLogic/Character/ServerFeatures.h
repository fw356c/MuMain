#pragma once

// Features of later seasons which the Season 2 server of this fork doesn't have. Their windows, hotkeys and
// menu rows stay hidden, so that a player doesn't open a window which has nothing to show.
namespace GameLogic::Character::ServerFeatures
{
// The master skill tree (A, the button of the character window): there is no master level.
inline constexpr bool HasMasterSkillTree = false;

// Gens (B, the row of the window menu): the Gens feature is inactive.
inline constexpr bool HasGens = false;
} // namespace GameLogic::Character::ServerFeatures
