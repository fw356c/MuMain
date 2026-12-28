// The data model of touch_item_popover.rml (UI::Inventory::Touch::ItemPopover): the tapped item's information, as
// its tooltip shows it, its actions, and the bar that shows while an item moves.
#pragma once

#include <RmlUi/Core/Types.h>

#include <vector>

namespace UI::Inventory::Touch
{
struct ItemPopoverLine
{
    Rml::String text;
    // The tooltip's colour of the line ("white", "blue", "gold"...), a class of the theme.
    Rml::String tone;
    bool bold = false;
    // A blank line between the tooltip's groups.
    bool spacer = false;

    bool operator==(const ItemPopoverLine&) const = default;
};

struct ItemPopoverButton
{
    // ItemTouchActions.h's ActionName().
    Rml::String action;
    Rml::String label;
    // A slot to put the item on: its place (0 the first) and the item it holds now, on a second line.
    int slot = -1;
    Rml::String detail;
    // Drop: set apart, in red.
    bool danger = false;

    bool operator==(const ItemPopoverButton&) const = default;
};

struct ItemPopoverModel
{
    bool open = false;
    // The popover's top-left, in px of the window, next to the item.
    float left = -2000.f;
    float top = 0.f;
    std::vector<ItemPopoverLine> lines;
    std::vector<ItemPopoverButton> buttons;
    Rml::String closeLabel;

    // An item is picked up to move, or a jewel to apply: the bar asking where, and its cancel.
    bool moving = false;
    Rml::String movingText;
    Rml::String cancelLabel;
    // The item windows stand side by side in the workspace's item stage: the bar goes to the popover's column
    // beside them, off the grids.
    bool besideItems = false;
};
} // namespace UI::Inventory::Touch
