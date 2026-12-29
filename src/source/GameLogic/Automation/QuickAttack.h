// One-button combat for the touch controls: attack the monster the player picked, or the player
// they tapped when the game lets the hero attack them, or else the nearest monster, with a skill,
// falling back to a plain attack. Each call is one step, as the
// auto-helper's are: it walks into range, casts or swings, and waits while a swing plays.
#pragma once

#include "Data/GameData/SkillData/SkillStructs.h"

#include <cstdint>

namespace GameLogic::Automation
{
enum class QuickAttackResult : std::uint8_t
{
    // A cast or a swing was issued this call.
    Acted,
    // Walking into range or waiting for a swing; call again on a later frame.
    Working,
    // No monster near enough.
    NoTarget,
    // Neither the skill nor a plain attack can be used on the target (a safe zone, a wall).
    Refused,
};

// How far, in tiles, a quick attack looks for a monster.
inline constexpr float QuickAttackReachTiles = 8.0f;

// The player a tap on the world picked last (their key), or -1 when the tap picked anything else.
// A quick attack aims at them while they are within reach and the game lets the hero attack them
// without Ctrl (CheckAttack: a duel's opponent, a hostile guild, a guild war, a murderer, a battle
// zone, Chaos Castle...); otherwise it hunts monsters as before.
void SetPickedPlayer(int key);

// The touch controls' PvP button, which stands in for a held Ctrl: while on, the game lets the hero attack the picked
// player whoever they are (IsForcedTarget), and only them. Off until the player turns it on.
void SetPlayerAttackMode(bool on);
[[nodiscard]] bool IsPlayerAttackMode();
// Whether the PvP button lets the hero attack this character; always false on a PC, whose player holds Ctrl.
[[nodiscard]] bool IsForcedTarget(int characterKey);

// The key of the character a quick attack aims at: the selected character when it is a living
// monster, else the picked player when they can be attacked (SetPickedPlayer), else the living
// monster nearest to the hero within `reachTiles`; -1 when there is none.
[[nodiscard]] int QuickAttackTarget(float reachTiles = QuickAttackReachTiles);

// Attacks the quick-attack target with `skill` (AT_SKILL_UNDEFINED: a plain attack). A skill
// the target refuses falls back to a plain attack.
QuickAttackResult QuickAttackStep(ActionSkillType skill);

// Casts `skill` at the quick-attack target, with no plain attack in its place: Refused when the target or the hero
// does not allow it (no mana, cooling down). For a combo, whose skills must come in their order.
QuickAttackResult QuickSkillStep(ActionSkillType skill);

// Casts a skill that aims at nobody (Roles::NeedsNoTarget) at the hero itself.
QuickAttackResult CastAtSelf(ActionSkillType skill);

// Nova charges from its start until its release; the server releases a full charge by itself.
void StartNova();
[[nodiscard]] bool IsChargingNova();
void ReleaseNova();

// Teleports the hero the way they face, to the farthest free tile the skill reaches: a finger has no cursor to point
// with. Working while a swing or a walk plays, which it waits for.
QuickAttackResult TeleportAhead();
} // namespace GameLogic::Automation
