#include "stdafx.h"
#include "GameLogic/Automation/QuickAttack.h"

#include "GameLogic/Automation/Attack.h"
#include "GameLogic/Automation/Movement.h"
#include "GameLogic/Automation/Skill.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "GameLogic/Combat/CombatTarget.h"
#include "GameLogic/Combat/SkillExecution.h"
#include "GameLogic/Skills/SkillManager.h"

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

// The player SetPickedPlayer named; -1 for none.
int g_pickedPlayerKey = -1;
// SetPlayerAttackMode.
bool g_playerAttackMode = false;

// The game's own rule for attacking the selected character (CheckAttack reads the selection).
bool GameAllowsAttacking(int characterIndex)
{
    const int previousSelection = SelectedCharacter;
    SelectedCharacter = characterIndex;
    const bool allowed = CheckAttack();
    SelectedCharacter = previousSelection;
    return allowed;
}

// The picked player's key while they can be attacked within `reachTiles`; -1 otherwise.
int AttackablePickedPlayerKey(float reachTiles)
{
    if (g_pickedPlayerKey < 0)
        return -1;
    const int index = FindCharacterIndex(g_pickedPlayerKey);
    if (index < 0 || index >= MAX_CHARACTERS_CLIENT)
        return -1;
    CHARACTER& player = CharactersClient[index];
    const bool alive = player.Object.Live && player.Dead == 0;
    if (!alive || &player == Hero || player.Object.Kind != KIND_PLAYER || TilesFromHero(player) > reachTiles)
        return -1;
    return GameAllowsAttacking(index) ? player.Key : -1;
}

bool IsPlayerKey(int key)
{
    const int index = FindCharacterIndex(key);
    return index >= 0 && index < MAX_CHARACTERS_CLIENT && CharactersClient[index].Object.Kind == KIND_PLAYER;
}

// Whether the hero can teleport onto the tile: the walls the cast itself asks for (AttackWizard).
bool IsTeleportTile(int x, int y)
{
    constexpr int NoObstacle = TW_ACTION | TW_HEIGHT;
    if (x < 0 || y < 0 || x >= TERRAIN_SIZE || y >= TERRAIN_SIZE)
        return false;
    return (TerrainWall[TERRAIN_INDEX_REPEAT(x, y)] & ~NoObstacle) == 0 &&
           CheckWall(Hero->PositionX, Hero->PositionY, x, y);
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
    if (const int player = AttackablePickedPlayerKey(reachTiles); player >= 0)
        return player;
    return NearestMonsterKey(reachTiles);
}

void SetPickedPlayer(int key)
{
    g_pickedPlayerKey = key;
}

void SetPlayerAttackMode(bool on)
{
    if (g_playerAttackMode && !on)
        ReleaseAutoAttack();
    g_playerAttackMode = on;
}

bool IsPlayerAttackMode()
{
    return g_playerAttackMode;
}

bool IsForcedTarget(int characterKey)
{
    return g_playerAttackMode && characterKey >= 0 && characterKey == g_pickedPlayerKey;
}

QuickAttackResult QuickSkillStep(ActionSkillType skill)
{
    const int target = QuickAttackTarget();
    if (target < 0)
        return QuickAttackResult::NoTarget;
    if (!IsKnownSkill(skill))
        return QuickAttackResult::Refused;
    PauseAutoAttack();
    const SkillResult cast = CastSkill(skill, true, target, IsPlayerKey(target), HuntingDistance);
    return SkillCannotBeCast(cast) ? QuickAttackResult::Refused : FromSkill(cast);
}

QuickAttackResult QuickAttackStep(ActionSkillType skill)
{
    const int target = QuickAttackTarget();
    if (target < 0)
        return QuickAttackResult::NoTarget;

    // Only a player the game lets the hero attack is ever the target (QuickAttackTarget).
    const bool allowPlayers = IsPlayerKey(target);
    if (IsKnownSkill(skill))
    {
        PauseAutoAttack();
        const SkillResult cast = CastSkill(skill, true, target, allowPlayers, HuntingDistance);
        if (!SkillCannotBeCast(cast))
            return FromSkill(cast);
    }
    return FromAttack(AttackObject(target, allowPlayers, HuntingDistance));
}

QuickAttackResult CastAtSelf(ActionSkillType skill)
{
    if (Hero == nullptr || !IsKnownSkill(skill))
        return QuickAttackResult::Refused;
    // Players allowed: the hero is one.
    return FromSkill(CastSkill(skill, true, HeroKey, true, HuntingDistance));
}

void StartNova()
{
    PauseAutoAttack();
    CastAtSelf(AT_SKILL_NOVA_BEGIN);
}

bool IsChargingNova()
{
    return Hero != nullptr && Hero->Object.CurrentAction == PLAYER_SKILL_HELL_BEGIN;
}

QuickAttackResult TeleportAhead()
{
    if (Hero == nullptr || !IsKnownSkill(AT_SKILL_TELEPORT))
        return QuickAttackResult::Refused;
    if (IsSwingInProgress() || IsWalkInProgress() || !GameLogic::Combat::IsSkillActionReady(Hero))
        return QuickAttackResult::Working;

    constexpr float TileCenter = 0.5f;
    const float facing = Hero->Object.Angle[2] * Q_PI / 180.0f;
    const int reach = static_cast<int>(gSkillManager.GetSkillDistance(AT_SKILL_TELEPORT, Hero));
    for (int tiles = reach; tiles > 0; --tiles)
    {
        const int x = Hero->PositionX + static_cast<int>(std::lround(std::sin(facing) * tiles));
        const int y = Hero->PositionY - static_cast<int>(std::lround(std::cos(facing) * tiles));
        if (!IsTeleportTile(x, y))
            continue;
        const vec3_t ground = {(x + TileCenter) * TERRAIN_SCALE, (y + TileCenter) * TERRAIN_SCALE,
                               Hero->Object.Position[2]};
        PauseAutoAttack();
        const int previousSelection = SelectedCharacter;
        SelectedCharacter = -1;
        GameLogic::Combat::SetGroundAim(ground);
        GameLogic::Combat::ExecuteSkill(Hero, AT_SKILL_TELEPORT, static_cast<float>(reach));
        GameLogic::Combat::ClearGroundAim();
        SelectedCharacter = previousSelection;
        return QuickAttackResult::Acted;
    }
    return QuickAttackResult::Refused;
}

void ReleaseNova()
{
    // Not through CastSkill, which would wait for the charging pose to end.
    if (IsChargingNova())
        GameLogic::Combat::ExecuteSkill(Hero, AT_SKILL_NOVA, gSkillManager.GetSkillDistance(AT_SKILL_NOVA, Hero));
}
} // namespace GameLogic::Automation
