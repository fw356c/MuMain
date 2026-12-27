// Mouse-free movement of the controlled character.
//
// Extracted from MUHelper/MuHelper.cpp so the auto-helper and the control
// socket walk through the same code the mouse does: the client's own path
// finder fills Hero->Path and the walk packet goes out unchanged.
#pragma once

#include <cstdint>
#include <string_view>

namespace GameLogic::Automation
{
// A logical tile advances before its interpolated walk finishes; replanning then skips ahead.
[[nodiscard]] bool IsWalkInProgress();

enum class MoveResult : std::uint8_t
{
    // Already standing on (or within a tile of) the target.
    Arrived,
    // A path was found and the walk packet was sent.
    Walking,
    // The path finder found no way there.
    NoPath,
};

// Distance, in tiles, at which the character counts as arrived. The value
// the auto-helper has always used for its own regroup move.
inline constexpr float ArrivalTolerance = 1.5f;

[[nodiscard]] constexpr std::string_view ResultName(MoveResult result)
{
    switch (result)
    {
    case MoveResult::Arrived:
        return "arrived";
    case MoveResult::Walking:
        return "walking";
    case MoveResult::NoPath:
        return "no_path";
    }
    return "unknown";
}

// Walks towards the map tile, one path per call, exactly as a click there
// would. Call again on later frames until it reports Arrived.
MoveResult WalkTo(int tileX, int tileY);

// Keeps the character walking towards the map tile while a stick holds it there, as a held left
// button walks towards the cursor: it plans a new path (and sends it) when the character stands,
// when the tile changed and the character is on its planned tile, or when its walk is about to end;
// otherwise the walk under way goes on. Nothing while the character cannot walk (it attacks, is
// stunned or asleep, teleports). Call it every frame or so while the stick is held.
MoveResult SteerTowards(int tileX, int tileY);

// Ends a walk at the tile the character is stepping onto (a released stick). The server gets that last
// step as a new walk: a stop, as a skill cast sends it, makes the character slide to the tile in its
// standing pose on the screens of the other players.
void StopWalking();
} // namespace GameLogic::Automation
