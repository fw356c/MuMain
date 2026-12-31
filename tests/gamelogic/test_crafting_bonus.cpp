#include "GameLogic/Items/CraftingBonus.h"

#include "doctest.h"

#include <vector>

namespace
{
using namespace GameLogic::Crafting;
using Kind = CraftingBonusPart::Kind;

std::vector<CraftingBonusPart> Describe(int successRate, CraftingBonus bonus)
{
    return DescribeCraftingBonus(successRate, bonus, L"CS", L"Crywolf");
}
} // namespace

TEST_CASE("The crafting bonus follows the server's rules")
{
    CHECK(ApplyCraftingBonus(50, 0) == 50);
    CHECK(ApplyCraftingBonus(50, 10) == 60);
    CHECK(ApplyCraftingBonus(50, -10) == 40);
    CHECK(ApplyCraftingBonus(95, 10) == 100);
    CHECK(ApplyCraftingBonus(5, -10) == 1);
    CHECK(ApplyCraftingBonus(0, 50) == 0);
    CHECK(ApplyCraftingBonus(100, -50) == 100);
}

TEST_CASE("Without a bonus the window shows only the success rate")
{
    CHECK(Describe(60, {}).empty());
}

TEST_CASE("The castle bonus is shown with the resulting rate")
{
    const std::vector<CraftingBonusPart> expected{{L"+5% CS", Kind::Positive}, {L"= 65%", Kind::Total}};
    CHECK(Describe(60, {5, 0, 5}) == expected);
}

TEST_CASE("A Crywolf penalty is shown negative next to the castle bonus")
{
    const std::vector<CraftingBonusPart> expected{
        {L"+5% CS", Kind::Positive}, {L"-10% Crywolf", Kind::Negative}, {L"= 55%", Kind::Total}};
    CHECK(Describe(60, {5, -10, -5}) == expected);
}

TEST_CASE("The resulting rate is the server's total, kept between 1 and 100 percent")
{
    CHECK(Describe(3, {0, -10, -10}).back().text == L"= 1%");
    CHECK(Describe(98, {5, 0, 5}).back().text == L"= 100%");
    CHECK(Describe(100, {0, -10, -10}).back().text == L"= 100%");
    // A bonus of another source is in the total only.
    CHECK(Describe(50, {5, 0, 8}).back().text == L"= 58%");
}

TEST_CASE("The last crafting bonus the server sent is kept")
{
    SetCurrentCraftingBonus({5, -10, -5});
    CHECK(CurrentCraftingBonus() == CraftingBonus{5, -10, -5});
    SetCurrentCraftingBonus({});
    CHECK_FALSE(CurrentCraftingBonus().Any());
}

TEST_CASE("Only the Chaos Goblin's machine is taxed, and not for the castle's owners")
{
    constexpr int CastleRate = 3;
    CHECK(ChargedTaxRate(CastleRate, true, {}) == CastleRate);
    CHECK(ChargedTaxRate(CastleRate, true, {.crywolf = -10, .total = -10}) == CastleRate);
    CHECK(ChargedTaxRate(CastleRate, true, {.castle = 40, .total = 40}) == 0);
    CHECK(ChargedTaxRate(CastleRate, false, {}) == 0);
}
