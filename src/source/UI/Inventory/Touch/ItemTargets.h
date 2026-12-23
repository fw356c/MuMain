// The items the touch controls' item popover works on: the grids of the open item windows (inventory, its
// extensions, vault, shops, trade, mix) and the equipped items, which of them lies under the pointer, and the facts
// about one that decide its actions (ItemTouchActions.h).
#pragma once

#include "UI/Inventory/Touch/ItemTouchActions.h"

#include <optional>
#include <vector>

typedef struct tagITEM ITEM;

namespace mu::ui::window
{
class CInventoryCtrl;
}

namespace UI::Inventory::Touch
{
// One item: in a grid (by the key the grid knows it by), or in an equipment slot.
struct ItemTarget
{
    mu::ui::window::CInventoryCtrl* grid = nullptr;
    int equipmentSlot = -1;
    ItemPlace place = ItemPlace::Inventory;
    unsigned long key = 0;

    [[nodiscard]] bool IsEquipment() const
    {
        return grid == nullptr;
    }
    bool operator==(const ItemTarget&) const = default;
};

struct OpenGrid
{
    mu::ui::window::CInventoryCtrl* grid = nullptr;
    ItemPlace place = ItemPlace::Inventory;
};

// The grids of the item windows open now.
[[nodiscard]] std::vector<OpenGrid> OpenGrids();

// The item under the pointer in an open item window, if any.
[[nodiscard]] std::optional<ItemTarget> ItemAtPointer();
// Whether the pointer is over a cell of an open grid or an equipment slot, item or not.
[[nodiscard]] bool IsPointerOverItemCells();

// The item a target names now; null once it is gone (moved, sold, used up, the window closed).
[[nodiscard]] ITEM* Resolve(const ItemTarget& target);
// Where the item is drawn, in window pixels.
[[nodiscard]] bool TargetBox(const ItemTarget& target, float& x, float& y, float& width, float& height);
// The left and right edges of the grid the item lies in (the inventory's for an equipped item), in window pixels: the
// popover stands beside them, so the grid stays in view.
[[nodiscard]] bool TargetGridSpan(const ItemTarget& target, float& left, float& right);
// The facts that decide what the popover offers for it.
[[nodiscard]] ItemFacts FactsFor(const ItemTarget& target, const ITEM& item);
} // namespace UI::Inventory::Touch
