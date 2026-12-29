#include "GameLogic/Items/CraftingPreview.h"

#include <algorithm>

namespace GameLogic::Crafting
{
namespace
{
constexpr int MinimumBoostedRate = 1;
constexpr int MaximumRate = 100;

CraftingPreview& Current()
{
    static CraftingPreview preview;
    return preview;
}
} // namespace

int RateBeforeCraftingBonus(int serverRate, int bonus, int localRate)
{
    if (serverRate <= 0 || bonus == 0)
        return serverRate;
    if (serverRate >= MaximumRate)
    {
        // A rate of 100 percent is never changed by the bonus, so it's possible with a penalty, too.
        return bonus < 0 ? MaximumRate : std::clamp(localRate, std::max(MaximumRate - bonus, 1), MaximumRate);
    }
    if (serverRate == MinimumBoostedRate && bonus < 0)
        return std::clamp(localRate, MinimumBoostedRate, std::min(MinimumBoostedRate - bonus, MaximumRate - 1));
    return std::clamp(serverRate - bonus, 0, MaximumRate);
}

const CraftingPreview* CurrentCraftingPreview(int mixId)
{
    return mixId != 0 && Current().mixId == mixId ? &Current() : nullptr;
}

void SetCurrentCraftingPreview(const CraftingPreview& preview)
{
    Current() = preview;
}

void ClearCurrentCraftingPreview()
{
    Current() = {};
}
} // namespace GameLogic::Crafting
