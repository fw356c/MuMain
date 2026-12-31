#include "GameLogic/Items/CraftingBonus.h"

#include <algorithm>
#include <cstdlib>

namespace GameLogic::Crafting
{
namespace
{
constexpr int MinimumSuccessRate = 1;
constexpr int MaximumSuccessRate = 100;

CraftingBonusPart DescribePart(int bonus, std::wstring_view label)
{
    const bool negative = bonus < 0;
    std::wstring text(1, negative ? L'-' : L'+');
    text += std::to_wstring(std::abs(bonus));
    text += L"% ";
    text += label;
    return {std::move(text), negative ? CraftingBonusPart::Kind::Negative : CraftingBonusPart::Kind::Positive};
}

CraftingBonus& Current()
{
    static CraftingBonus bonus;
    return bonus;
}
} // namespace

int ApplyCraftingBonus(int successRate, int bonus)
{
    if (successRate <= 0 || successRate >= MaximumSuccessRate || bonus == 0)
        return successRate;
    return std::clamp(successRate + bonus, MinimumSuccessRate, MaximumSuccessRate);
}

std::vector<CraftingBonusPart> DescribeCraftingBonus(int successRate, const CraftingBonus& bonus,
                                                     std::wstring_view castleLabel, std::wstring_view crywolfLabel)
{
    std::vector<CraftingBonusPart> parts;
    if (!bonus.Any())
        return parts;

    if (bonus.castle != 0)
        parts.push_back(DescribePart(bonus.castle, castleLabel));
    if (bonus.crywolf != 0)
        parts.push_back(DescribePart(bonus.crywolf, crywolfLabel));
    const int resultingRate = ApplyCraftingBonus(successRate, bonus.total);
    parts.push_back({L"= " + std::to_wstring(resultingRate) + L"%", CraftingBonusPart::Kind::Total});
    return parts;
}

int ChargedTaxRate(int castleTaxRate, bool chaosGoblin, const CraftingBonus& bonus)
{
    return chaosGoblin && bonus.castle == 0 ? castleTaxRate : 0;
}

const CraftingBonus& CurrentCraftingBonus()
{
    return Current();
}

void SetCurrentCraftingBonus(const CraftingBonus& bonus)
{
    Current() = bonus;
}
} // namespace GameLogic::Crafting
