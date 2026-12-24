#include "UI/Inventory/Touch/PopoverPlacement.h"

namespace UI::Inventory::Touch
{
float PopoverLeftBeside(Span keep, float width, bool preferLeft, const PopoverRoom& room)
{
    const float leftOfKeep = keep.left - room.gap - width;
    const float rightOfKeep = keep.right + room.gap;
    const bool fitsLeft = leftOfKeep >= room.margin;
    const bool fitsRight = rightOfKeep + width <= room.screenWidth - room.margin;
    if (preferLeft)
        return fitsLeft || !fitsRight ? leftOfKeep : rightOfKeep;
    return fitsRight || !fitsLeft ? rightOfKeep : leftOfKeep;
}
} // namespace UI::Inventory::Touch
