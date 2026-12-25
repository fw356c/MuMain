#pragma once

#include <cstdint>

// What a press of the finger does in the item windows with the touch controls on, while no item is being moved
// (docs/touch-controls.md, Items). The touch controls press a window's button only when a tap's finger lifts (a
// drag presses where it landed), so the press is the tap: an item opens its popover at once, with nothing to wait
// for. Free of game state so it can be unit-tested; ItemPopover gathers the facts and carries the outcome out.
namespace UI::Inventory::Touch
{
struct PressFacts
{
    // An item is under the pointer (in a grid or an equipment slot).
    bool onItem = false;
    bool popoverOpen = false;
    // The pointer is over an item grid or an equipment slot (an empty cell, when not on an item).
    bool onItemCells = false;
    // The pointer is on the dimmed world around the item windows.
    bool onVeil = false;
    // The windows' own click decides (an item already on the cursor, the inventory's repair mode).
    bool windowDecides = false;
};

enum class PressOutcome : std::uint8_t
{
    // Not the popover's: the windows (or the world) get the press.
    PassOn,
    // Shows the item under the pointer in the popover (it stays open on a tap on the item it already shows); the
    // windows never see the press.
    OpenItem,
    // The popover closes; the windows never see the press (a tap on an empty cell or on the veil).
    Close,
    // The popover closes and the press goes on to what it pressed (a window's button beside the items).
    CloseAndPassOn,
    // A tap on the veil with no popover open: the Back key (the window on top closes).
    Back,
};

[[nodiscard]] PressOutcome DecidePress(const PressFacts& facts);
// Whether the windows still get nothing of the press until the finger's button is up again.
[[nodiscard]] bool SwallowsRelease(PressOutcome outcome);
} // namespace UI::Inventory::Touch
