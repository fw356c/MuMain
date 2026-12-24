// The veil behind the touch HUD's item windows (docs/touch-controls.md, Items). While the workspace shows the item
// windows side by side in its item stage (UI::Placement's contain slots), the world behind them dims and takes no
// fingers: a tap there is the Back key, as a phone's sheets close by a tap beside them. The touch item popover asks
// it about each press (ItemPopover.h), so a tap that only closes the popover closes nothing else.
#pragma once

#include "UI/RmlBridge/RmlThemedView.h"

namespace UI::Inventory::Touch
{
class ItemWindowVeil
{
public:
    static constexpr const char* DocumentName = "touch_item_veil.rml";

    // Once a frame: shown while an item window is in the item stage of the world (`inWorld`).
    void Sync(bool inWorld);
    // Whether the pointer is on the veil itself: on no item window, popover, dialog or other window over it.
    [[nodiscard]] bool IsPointerOnVeil() const;
    void Release();

private:
    UI::RmlBridge::ThemedView<> m_view{{{"Data/Interface/RmlUi/touch_item_veil.rml"}}};
};
} // namespace UI::Inventory::Touch
