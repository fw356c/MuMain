#include "stdafx.h"
#include "GameLogic/Automation/Movement.h"

#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/PlayerActionState.h"
#include "Engine/Object/ZzzInterface.h"

#include <cstdlib>
#include <mutex>

// Movement globals are defined in ZzzInterface.cpp.
extern int TargetX;
extern int TargetY;

namespace GameLogic::Automation
{
namespace
{
// A walk with this many tiles or fewer left is about to end: a held stick plans the next one.
constexpr int EndingWalkTiles = 2;
// How far, in tiles, the character's drawn position may trail its logical tile when a new path
// starts from that tile, as the mouse's ground click allows (ZzzInterface's MoveHero).
constexpr int MaximumTrailTiles = 2;
// A walk of one step: the tile it leaves and the tile it reaches.
constexpr int TilesOfOneStep = 2;

int TilesLeft(const PATH_t& path)
{
    return path.PathNum - 1 - path.CurrentPath;
}

bool CanStartWalk(CHARACTER& character)
{
    OBJECT& object = character.Object;
    if (character.Dead != 0 || !object.Live)
        return false;
    if (g_isCharacterBuff((&object), eDeBuff_Stun) || g_isCharacterBuff((&object), eDeBuff_Sleep))
        return false;
    if (object.Teleport == TELEPORT_BEGIN || object.Teleport == TELEPORT)
        return false;
    return !Engine::Object::IsSwingAction(object.CurrentAction);
}

// The drawn position is near the logical tile, so a path from that tile doesn't jump the character.
bool IsOnLogicalTile(const CHARACTER& character)
{
    const int drawnX = static_cast<int>(character.Object.Position[0] / TERRAIN_SCALE);
    const int drawnY = static_cast<int>(character.Object.Position[1] / TERRAIN_SCALE);
    return std::abs(character.PositionX - drawnX) < MaximumTrailTiles &&
           std::abs(character.PositionY - drawnY) < MaximumTrailTiles;
}
} // namespace

bool IsWalkInProgress()
{
    return Hero != nullptr && Hero->Movement && Hero->Path.PathNum > 1 &&
           Hero->Path.CurrentPath < Hero->Path.PathNum - 1;
}

MoveResult WalkTo(int tileX, int tileY)
{
    if (IsWalkInProgress())
        return MoveResult::Walking;

    // The arrival test and the path finder both read the target globals, so
    // they are set first; the movement mode follows only when a walk is
    // actually starting, so a refused call leaves the character's current
    // behaviour alone.
    TargetX = tileX;
    TargetY = tileY;

    if (CheckTile(Hero, &Hero->Object, ArrivalTolerance))
    {
        return MoveResult::Arrived;
    }

    if (!PathFinding2(Hero->PositionX, Hero->PositionY, TargetX, TargetY, &Hero->Path))
    {
        return MoveResult::NoPath;
    }

    Hero->MovementType = MOVEMENT_MOVE;
    SendMove(Hero, &Hero->Object);
    return MoveResult::Walking;
}

MoveResult SteerTowards(int tileX, int tileY)
{
    if (Hero == nullptr || !CanStartWalk(*Hero))
        return MoveResult::NoPath;
    const bool walking = Hero->Movement && TilesLeft(Hero->Path) > 0;
    const bool sameTarget = TargetX == tileX && TargetY == tileY;
    if (walking && (!IsOnLogicalTile(*Hero) || (sameTarget && TilesLeft(Hero->Path) > EndingWalkTiles)))
        return MoveResult::Walking;
    if (Hero->PositionX == tileX && Hero->PositionY == tileY)
        return MoveResult::Arrived;

    if (!PathFinding2(Hero->PositionX, Hero->PositionY, tileX, tileY, &Hero->Path))
        return MoveResult::NoPath;
    TargetX = tileX;
    TargetY = tileY;
    Hero->MovementType = MOVEMENT_MOVE;
    SendMove(Hero, &Hero->Object);
    return MoveResult::Walking;
}

void StopWalking()
{
    if (Hero == nullptr || !Hero->Movement)
        return;
    BYTE lastStepX[TilesOfOneStep]{};
    BYTE lastStepY[TilesOfOneStep]{};
    {
        PATH_t& path = Hero->Path;
        std::lock_guard<SpinLock> guard(path.Lock);
        // The tile being stepped onto (Hero->PositionX) becomes the walk's last.
        const int lastTile = path.CurrentPath + 1;
        if (lastTile >= path.PathNum - 1)
            return; // it ends there anyway, as the server knows
        path.PathNum = lastTile + 1;
        for (int i = 0; i < TilesOfOneStep; ++i)
        {
            lastStepX[i] = path.PathX[path.CurrentPath + i];
            lastStepY[i] = path.PathY[path.CurrentPath + i];
        }
    }
    TargetX = lastStepX[TilesOfOneStep - 1];
    TargetY = lastStepY[TilesOfOneStep - 1];
    SendCharacterMove(Hero->Key, Hero->Object.Angle[2], TilesOfOneStep, lastStepX, lastStepY, TargetX, TargetY);
}
} // namespace GameLogic::Automation
