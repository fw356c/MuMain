#include "doctest.h"

#include "GameLogic/Items/WingTalismans.h"

using GameLogic::Items::FirstWingsMix;
using GameLogic::Items::SecondWingsMix;
using GameLogic::Items::ThirdWingsMix;
using GameLogic::Items::WingTalismanMix;

TEST_CASE("Each talisman of the wings goes into the mix of its wings, as the server takes them")
{
    for (const int number : {83, 84, 85})
        CHECK(WingTalismanMix(number) == FirstWingsMix);
    for (const int number : {88, 89, 90, 92})
        CHECK(WingTalismanMix(number) == SecondWingsMix);
    for (const int number : {87, 200, 201, 202, 203})
        CHECK(WingTalismanMix(number) == ThirdWingsMix);
}

TEST_CASE("Other helper items are no talismans of the wings")
{
    // 86 and 91 are the talismans of the summoner's wings, which the Season 2 server does not have; 14 is Loch's
    // feather, 187 the Jewel of Wing's number in group 14.
    for (const int number : {0, 14, 82, 86, 91, 93, 187, 199, 204})
        CHECK(WingTalismanMix(number) == 0);
}
