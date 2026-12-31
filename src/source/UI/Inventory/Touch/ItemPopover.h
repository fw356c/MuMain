// The touch controls' item popover (docs/touch-controls.md, Items). With the touch controls on, a tap on an item in
// an item window (inventory, vault, shops, trade, mix, lucky items, the equipment) no longer picks it up: it selects it
// and opens a small framed popover next to it with what the item's tooltip says and buttons for what can be done with
// it (ItemTouchActions.h). Each button does what the mouse does: the right click's use, equip and drop, the click that
// buys, the pick-up and drop that move. Move (and Apply, for a jewel) picks the item up and marks where it can go;
// the next tap there drops it as a click would, and Back or a tap off the windows puts it back.
//
// A UI extension: the windows' mouse input of a frame that taps an item is its, so no window acts on it
// (UiExtension::TakesWindowMouseInput). Without the touch controls it takes nothing and shows nothing.
#pragma once

#include "UI/Core/UiExtension.h"
#include "UI/Inventory/Touch/InventorySorter.h"
#include "UI/Inventory/Touch/ItemPopoverModel.h"
#include "UI/Inventory/Touch/ItemTapDecision.h"
#include "UI/Inventory/Touch/ItemTargets.h"
#include "UI/Inventory/Touch/ItemWindowVeil.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <optional>

namespace UI::Inventory::Touch
{
// Closes the popover, or puts back the item being moved, or stops sorting; false when none of them was going on
// (Escape and the phone's Back key, which then go on to the windows).
bool ClosePopover();
// Whether a long hold where the pointer is would be a right click: not over an item, whose actions a tap offers, nor
// while an item is being moved.
bool HoldRightClicksAtPointer();
// Whether a finger held still shows what is under it, its lift then clicking nothing: not while an item is being
// moved, whose drop is the finger's lift however long it rested on the cell.
bool HoldInspectsAtPointer();
// The inventory's Organizar button.
void SortInventory();
// Whether the item windows leave out their items' tooltips: with the touch controls on, a tap or a hold on an item
// opens the popover, which says what the tooltip says (the repair cost still shows as on a PC).
[[nodiscard]] bool HidesItemTooltips();
// Whether the popover shows an item, or one is being moved: the item's own tooltip, drawn where the finger rests as
// on a PC, is then left out (the popover already says it).
[[nodiscard]] bool ShowsItem();

class ItemPopover final : public mu::ui::UiExtension
{
public:
    // UiExtension
    [[nodiscard]] std::span<const UI::RmlBridge::DocumentPlacement> DocumentPlacements() const override;
    void OnContextReleasing(Rml::Context& context) override;
    void OnWindowSystemReleased() override;
    [[nodiscard]] bool TakesWindowMouseInput() override;

    bool Close();
    void Sort();
    [[nodiscard]] bool ShowsItem() const
    {
        return m_target.has_value() || m_moving;
    }
    [[nodiscard]] bool IsMoving() const
    {
        return m_moving;
    }

private:
    using Model = ItemPopoverModel;

    void BindModel(Rml::DataModelConstructor& constructor, Model& model);
    bool HandleTap();
    bool TakeTapAtPointer();
    PressFacts FactsAtPointer(const std::optional<ItemTarget>& here);
    bool SwallowUntilUp();
    void HandleHold();
    bool HandleMoving();
    void Open(const ItemTarget& target);
    void Hide();
    void EndMoving(bool putBack);
    void Sync();
    void SyncContent(const ITEM& item);
    [[nodiscard]] std::vector<ItemPopoverButton> ActionButtons(const ITEM& item) const;
    [[nodiscard]] std::vector<ItemPopoverButton> SlotButtons() const;
    void Place();
    void Perform(ItemAction action, int slot);
    void PickUp(ITEM& item, bool applying);
    void AskToDrop(ITEM& item);
    void Release();

    UI::RmlBridge::ThemedView<Model> m_view{"touch_item_popover",
                                            [this](Rml::DataModelConstructor& constructor, Model& model)
                                            { BindModel(constructor, model); },
                                            {{"Data/Interface/RmlUi/touch_item_popover.rml"}}};
    // The item the popover shows; none while it is closed.
    std::optional<ItemTarget> m_target;
    // The popover took a press: the windows get nothing of it until the button is up again.
    bool m_swallowing = false;
    // A button tapped, done in the next frame's input (RmlUi reports it while it handles the event).
    std::optional<ItemAction> m_pendingAction;
    // The slot of a tapped ShortcutSlot button.
    int m_pendingSlot = -1;
    // The popover asks which slot takes the item, in place of its actions.
    bool m_choosingSlot = false;
    bool m_pendingClose = false;
    bool m_pendingCancel = false;
    // A tap on the veil, sent as the Back key in the next frame's input.
    bool m_pendingBack = false;
    bool m_moving = false;
    // A dialog has this frame's taps.
    bool m_dialogOpen = false;
    // A dialog was open, until the tap that closed it is over: the tap is the dialog's, not the item's behind it.
    bool m_dialogTap = false;
    // A finger holding still on an item opened its popover: once per hold.
    bool m_holdOpened = false;
    InventorySorter m_sorter;
    ItemWindowVeil m_veil;
};
} // namespace UI::Inventory::Touch
