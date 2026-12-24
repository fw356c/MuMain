// The touch controls' one-tap move (ItemAction::Transfer, docs/touch-controls.md, Items): an item goes to the first
// free place of the window it is open with, as the right click moves it between two open windows on a PC (the vault
// and the inventory, the trade, the chaos machine), with that move's rules, packets and messages.
#pragma once

#include "UI/Inventory/Touch/ItemTargets.h"

namespace UI::Inventory::Touch
{
// Moves the item to `to`; false when nothing was asked of the server. With no room there, the system messages say so.
bool TransferItem(const ItemTarget& target, ITEM& item, TransferTarget to);
} // namespace UI::Inventory::Touch
