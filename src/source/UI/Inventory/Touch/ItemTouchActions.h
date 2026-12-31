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
    // Onto one of the potion strip's four slots (a potion, a scroll...), chosen next in the popover: a slot, or back
    // to the actions.
    Shortcut,
    ShortcutSlot,
    ShortcutBack,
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
    // In one tap to the first free place of the window it is open with (ItemFacts::transferTo).
    Transfer,
    // The item and all others like it, into the open machine (gemstones at the Elpis).
    TransferAll,
    // Asks for a new price of an item in the hero's own personal shop.
    ChangePrice,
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
    // The lucky items window's grid (the items traded in or refined).
    LuckyItem,
};

// The window an item goes to in one tap, the right click's move between two open windows.
enum class TransferTarget : std::uint8_t
{
    None,
    Inventory,
    Vault,
    Trade,
    Mix,
};

struct ItemFacts
{
    ItemPlace place = ItemPlace::Inventory;
    // The right click knows how to use it.
    bool usable = false;
    // The potion strip's slots (the PC's Q/W/E/R) take it.
    bool shortcutable = false;
    // It acts on another item it is dropped on; only offered while the right click is free, as the server refuses it
    // while the player talks to an NPC.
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
    // The open windows, for TransferTargetFor().
    bool inventoryOpen = false;
    bool vaultOpen = false;
    bool tradeOpen = false;
    // The trade takes this item.
    bool tradeTakes = false;
    bool mixOpen = false;
    // The open chaos machine takes this item now.
    bool mixTakes = false;
    // It offers to take all items like this one at once.
    bool mixTakesAll = false;
};

// Where the item goes in one tap: from the vault, the own trade offer, the chaos machine or the own shop to the
// inventory; from the inventory to the vault, the trade or the chaos machine open with it. None for the others' shops
// (they buy and sell) and the equipment (Unequip).
[[nodiscard]] TransferTarget TransferTargetFor(const ItemFacts& facts);

// The actions for the item, in the order the popover lists them. ShortcutSlot and ShortcutBack are never among them:
// they are the popover's next step after Shortcut.
[[nodiscard]] std::vector<ItemAction> ActionsFor(const ItemFacts& facts);

// The name of an action in the popover's buttons (its data-action), and back.
[[nodiscard]] std::string_view ActionName(ItemAction action);
[[nodiscard]] bool ActionFromName(std::string_view name, ItemAction& action);
} // namespace UI::Inventory::Touch
