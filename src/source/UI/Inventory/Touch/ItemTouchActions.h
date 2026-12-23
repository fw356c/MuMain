// Which actions the touch controls' item popover offers for an item (docs/touch-controls.md, Items): decided from
// plain facts about the item and the open windows, free of game state so the rules can be unit-tested. Each action is
// one the mouse already has (a right click, a click, a pick-up and a drop); the popover only puts it under a finger.
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace UI::Inventory::Touch
{
enum class ItemAction : std::uint8_t
{
    // The right click uses it (a potion, a scroll, a ticket...).
    Use,
    // It is used by dropping it on another item (a jewel, a refining stone): picked up, then tapped onto the item.
    Apply,
    Equip,
    Unequip,
    Buy,
    Sell,
    // Into the open jewel bank.
    Deposit,
    // Picked up, then tapped where it goes.
    Move,
    // At the hero's feet, after asking.
    Drop,
    Count,
};

// Where the tapped item lies.
enum class ItemPlace : std::uint8_t
{
    Inventory,
    Equipment,
    Storage,
    NpcShop,
    // Another player's personal shop.
    PersonalShop,
    // The hero's own personal shop being set up.
    MyShop,
    TradeOwn,
    TradeOther,
    Mix,
};

struct ItemFacts
{
    ItemPlace place = ItemPlace::Inventory;
    // The right click knows how to use it.
    bool usable = false;
    // It acts on another item it is dropped on.
    bool appliesToItems = false;
    // It has an equipment slot.
    bool equippable = false;
    // The right click acts on the inventory (no shop, vault, trade or mix window takes it instead).
    bool rightClickFree = false;
    bool npcShopOpen = false;
    // The open jewel bank keeps this item.
    bool jewelBankKeeps = false;
    // Dropping is allowed here (no other window is open, the hero is alive).
    bool dropAllowed = false;
};

// The actions for the item, in the order the popover lists them.
[[nodiscard]] std::vector<ItemAction> ActionsFor(const ItemFacts& facts);

// The name of an action in the popover's buttons (its data-action), and back.
[[nodiscard]] std::string_view ActionName(ItemAction action);
[[nodiscard]] bool ActionFromName(std::string_view name, ItemAction& action);
} // namespace UI::Inventory::Touch
