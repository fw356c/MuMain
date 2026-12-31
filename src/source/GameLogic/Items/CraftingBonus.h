#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// The crafting bonus the server adds to the success rate of the chaos machine's mixes (OpenMU's
// Stats.CraftingBonusPercentage): the bonus of the alliance that owns the castle and the Crywolf fortress's bonus,
// negative while its penalty applies. The client calculates the success rate by itself, so the server sends the
// bonus (F4 20) and the mix window shows it next to that rate (docs/crafting-bonus.md).
namespace GameLogic::Crafting
{
struct CraftingBonus
{
    // In percentage points.
    std::int16_t castle = 0;
    std::int16_t crywolf = 0;
    // What the server adds, usually castle + crywolf.
    std::int16_t total = 0;

    [[nodiscard]] bool Any() const
    {
        return castle != 0 || crywolf != 0 || total != 0;
    }

    bool operator==(const CraftingBonus&) const = default;
};

// The success rate the server uses: a rate of 0 or 100 percent is kept (such mixes can't succeed or can't fail by
// design), any other rate plus the bonus stays between 1 and 100 percent.
[[nodiscard]] int ApplyCraftingBonus(int successRate, int bonus);

// One part of the bonus line the mix window shows after the success rate, e.g. "+5% CS".
struct CraftingBonusPart
{
    enum class Kind
    {
        Positive,
        Negative,
        Total,
    };

    std::wstring text;
    Kind kind = Kind::Positive;

    bool operator==(const CraftingBonusPart&) const = default;
};

// What the window shows next to a success rate of `successRate` percent: each non-zero bonus with its sign and label
// ("+5% CS", "-10% Crywolf"), then the success rate the server uses ("= 55%"). Nothing when there is no bonus.
[[nodiscard]] std::vector<CraftingBonusPart> DescribeCraftingBonus(int successRate, const CraftingBonus& bonus,
                                                                   std::wstring_view castleLabel,
                                                                   std::wstring_view crywolfLabel);

// The castle's tax the server adds to a combination's zen, in percent, out of the castle's rate: only the Chaos
// Goblin's machine is taxed, and the alliance that owns the castle, which the castle's bonus tells, pays none.
[[nodiscard]] int ChargedTaxRate(int castleTaxRate, bool chaosGoblin, const CraftingBonus& bonus);

// The bonus the server sent last; it sends it again whenever a mix window opens and whenever it changes.
[[nodiscard]] const CraftingBonus& CurrentCraftingBonus();
void SetCurrentCraftingBonus(const CraftingBonus& bonus);
} // namespace GameLogic::Crafting
