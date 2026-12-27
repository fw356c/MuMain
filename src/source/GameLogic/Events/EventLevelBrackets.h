#pragma once

#include <span>

namespace GameLogic::Events
{
// The events whose entry the client offers by the character's level.
enum class LevelEvent
{
    BloodCastle,
    DevilSquare,
    ChaosCastle,
};

// The character levels of one bracket of an event, both included.
struct LevelBracket
{
    int minimumLevel;
    int maximumLevel;
};

// The brackets of the event, from the first level (index 0 is Blood Castle 1) to the last one, as the server's data of
// Season 2 defines them. The special classes (Magic Gladiator, Dark Lord and their third classes) have brackets of
// lower levels. A character of the third class has the brackets of its base class: there is no bracket of the master
// level (Blood Castle 8, Devil Square 7, Chaos Castle 7), which isn't content of Season 2, and on a reset server a
// character of the third class can have any level.
[[nodiscard]] std::span<const LevelBracket> LevelBrackets(LevelEvent event, bool specialClass);

// The index of the bracket of the event which the level is in (0 for the first level of the event), or -1 when the
// level is below the first bracket.
[[nodiscard]] int FindLevelBracket(LevelEvent event, bool specialClass, int level);
} // namespace GameLogic::Events
