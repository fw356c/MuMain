// Where the chaos machine's items go when the touch layout's Voltar takes them all back to the inventory
// (docs/touch-controls.md, The Chaos Machine): all of them or none. Free of game state so it can be unit-tested.
#pragma once

#include <optional>
#include <vector>

namespace UI::Inventory::Touch
{
struct ReturnItem
{
    int width = 1;
    int height = 1;
};

struct ReturnPlace
{
    int column = 0;
    int row = 0;
};

// A free place in the inventory for every item, in the items' order; none when they don't all fit. `taken` tells the
// inventory's cells, row by row, that hold an item.
[[nodiscard]] std::optional<std::vector<ReturnPlace>> PlanReturn(int columns, int rows, std::vector<bool> taken,
                                                                 const std::vector<ReturnItem>& items);
} // namespace UI::Inventory::Touch
