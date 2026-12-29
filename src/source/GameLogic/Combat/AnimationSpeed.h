#pragma once

#include <algorithm>

namespace GameLogic::Combat
{
// How much a character's speed adds to the PlaySpeed of its attack animations. More speed never makes them slower: the
// gain grows with it up to a top, where a swing is still long enough to be seen and to reach its impact frame.
inline float AttackAnimationGain(int attackSpeed)
{
    constexpr float GainPerPoint = 0.004f;
    constexpr int FastestSpeed = 508;
    return static_cast<float>(std::min(attackSpeed, FastestSpeed)) * GainPerPoint;
}

// The same for the magic animations, which gain half as much per point.
inline float MagicAnimationGain(int magicSpeed)
{
    constexpr float GainPerPoint = 0.002f;
    constexpr int FastestSpeed = 1350;
    return static_cast<float>(std::min(magicSpeed, FastestSpeed)) * GainPerPoint;
}
} // namespace GameLogic::Combat
