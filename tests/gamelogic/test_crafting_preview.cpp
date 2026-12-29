#include "GameLogic/Items/CraftingBonus.h"
#include "GameLogic/Items/CraftingPreview.h"

#include "doctest.h"

using namespace GameLogic::Crafting;

TEST_CASE("The rate before the bonus is the server's rate without a bonus")
{
    CHECK(RateBeforeCraftingBonus(65, 0, 75) == 65);
    CHECK(RateBeforeCraftingBonus(100, 0, 80) == 100);
    CHECK(RateBeforeCraftingBonus(0, 5, 80) == 0);
}

TEST_CASE("The bonus is taken out of the server's rate")
{
    CHECK(RateBeforeCraftingBonus(70, 5, 75) == 65);
    CHECK(RateBeforeCraftingBonus(55, -10, 75) == 65);
}

TEST_CASE("At a limit the rate closest to the client's own is taken")
{
    CHECK(RateBeforeCraftingBonus(100, 10, 95) == 95);
    CHECK(RateBeforeCraftingBonus(100, 10, 60) == 90);
    CHECK(RateBeforeCraftingBonus(100, -10, 60) == 100);
    CHECK(RateBeforeCraftingBonus(1, -10, 8) == 8);
    CHECK(RateBeforeCraftingBonus(1, -10, 60) == 11);
}

TEST_CASE("Adding the bonus again always gives the server's rate")
{
    for (int bonus = -100; bonus <= 100; ++bonus)
        for (int before = 0; before <= 100; ++before)
            for (const int local : {0, 1, 50, 100})
            {
                const int serverRate = ApplyCraftingBonus(before, bonus);
                CHECK(ApplyCraftingBonus(RateBeforeCraftingBonus(serverRate, bonus, local), bonus) == serverRate);
            }
}

TEST_CASE("The preview only counts for the mix it was sent for")
{
    SetCurrentCraftingPreview({3, 65, 2000000});
    REQUIRE(CurrentCraftingPreview(3) != nullptr);
    CHECK(*CurrentCraftingPreview(3) == CraftingPreview{3, 65, 2000000});
    CHECK(CurrentCraftingPreview(4) == nullptr);

    SetCurrentCraftingPreview({});
    CHECK(CurrentCraftingPreview(0) == nullptr);

    SetCurrentCraftingPreview({3, 65, 2000000});
    ClearCurrentCraftingPreview();
    CHECK(CurrentCraftingPreview(3) == nullptr);
}
