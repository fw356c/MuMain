#include "GameLogic/Items/WingTalismans.h"

namespace GameLogic::Items
{
int WingTalismanMix(int helperNumber)
{
    switch (helperNumber)
    {
    case 83: // Wings of Satan
    case 84: // Wings of Heaven
    case 85: // Wings of Elf
        return FirstWingsMix;
    case 88: // Wings of Dragon
    case 89: // Wings of Soul
    case 90: // Wings of Spirits
    case 92: // Wings of Darkness
        return SecondWingsMix;
    case 87:  // Cape of Emperor
    case 200: // Wing of Storm
    case 201: // Wing of Eternal
    case 202: // Wing of Illusion
    case 203: // Wing of Ruin
        return ThirdWingsMix;
    default:
        return 0;
    }
}
} // namespace GameLogic::Items
