#pragma once

#include <cstdint>

// The server's own success rate and price of the mix whose items are in the mix window. The client also calculates
// both from the recipes of mix.bmd, but the server's rules differ from them and can be changed by its owner, so the
// window shows the server's values whenever it sent them for the mix the client recognizes (docs/crafting-preview.md).
namespace GameLogic::Crafting
{
struct CraftingPreview
{
    // The number of the mix, the same the client sends to start it; 0 when the items match no mix.
    int mixId = 0;
    // In percent, the crafting bonus (CraftingBonus.h) included.
    int successRate = 0;
    // In zen, without the tax of the chaos machine.
    std::uint32_t price = 0;

    bool operator==(const CraftingPreview&) const = default;
};

// The rate before the crafting bonus `bonus`, of which the server made `serverRate`. The server keeps its rate between
// 1 and 100 percent, so several rates lead to these limits: there it's the one closest to the client's own `localRate`.
[[nodiscard]] int RateBeforeCraftingBonus(int serverRate, int bonus, int localRate);

// The preview the server sent last for the mix `mixId`; nullptr when it sent none, or one of another mix.
[[nodiscard]] const CraftingPreview* CurrentCraftingPreview(int mixId);
void SetCurrentCraftingPreview(const CraftingPreview& preview);
void ClearCurrentCraftingPreview();
} // namespace GameLogic::Crafting
