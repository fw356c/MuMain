#include "GameLogic/Events/EventLevelBrackets.h"

#include <array>

namespace GameLogic::Events
{
namespace
{
// The same values as the server's mini game definitions (OpenMU, Persistence/Initialization, the events' initializers).
constexpr std::array<LevelBracket, 7> BloodCastleBrackets = {{
    {15, 80},
    {81, 130},
    {131, 180},
    {181, 230},
    {231, 280},
    {281, 330},
    {331, 400},
}};
constexpr std::array<LevelBracket, 7> BloodCastleSpecialBrackets = {{
    {10, 60},
    {61, 110},
    {111, 160},
    {161, 210},
    {211, 260},
    {261, 310},
    {311, 400},
}};
constexpr std::array<LevelBracket, 6> DevilSquareBrackets = {{
    {15, 130},
    {131, 180},
    {181, 230},
    {231, 280},
    {281, 330},
    {331, 400},
}};
constexpr std::array<LevelBracket, 6> DevilSquareSpecialBrackets = {{
    {10, 110},
    {111, 160},
    {161, 210},
    {211, 260},
    {261, 310},
    {311, 400},
}};
constexpr std::array<LevelBracket, 6> ChaosCastleBrackets = {{
    {15, 49},
    {50, 119},
    {120, 179},
    {180, 239},
    {240, 299},
    {300, 400},
}};
constexpr std::array<LevelBracket, 6> ChaosCastleSpecialBrackets = {{
    {15, 29},
    {30, 99},
    {100, 159},
    {160, 219},
    {220, 279},
    {280, 400},
}};
} // namespace

std::span<const LevelBracket> LevelBrackets(LevelEvent event, bool specialClass)
{
    switch (event)
    {
    case LevelEvent::BloodCastle:
        return specialClass ? std::span<const LevelBracket>(BloodCastleSpecialBrackets) : BloodCastleBrackets;
    case LevelEvent::DevilSquare:
        return specialClass ? std::span<const LevelBracket>(DevilSquareSpecialBrackets) : DevilSquareBrackets;
    case LevelEvent::ChaosCastle:
        return specialClass ? std::span<const LevelBracket>(ChaosCastleSpecialBrackets) : ChaosCastleBrackets;
    }

    return {};
}

int FindLevelBracket(LevelEvent event, bool specialClass, int level)
{
    const std::span<const LevelBracket> brackets = LevelBrackets(event, specialClass);
    if (brackets.empty() || level < brackets.front().minimumLevel)
        return -1;

    for (std::size_t i = 0; i < brackets.size(); ++i)
    {
        if (level <= brackets[i].maximumLevel)
            return static_cast<int>(i);
    }

    // Above the last bracket's level (the maximum level is 400): the last bracket.
    return static_cast<int>(brackets.size()) - 1;
}
} // namespace GameLogic::Events
