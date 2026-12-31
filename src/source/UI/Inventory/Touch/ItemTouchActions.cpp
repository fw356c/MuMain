#include "UI/Inventory/Touch/ItemTouchActions.h"

#include <array>

namespace UI::Inventory::Touch
{
namespace
{
constexpr std::array<std::string_view, static_cast<std::size_t>(ItemAction::Count)> ActionNames = {
    "use",  "shortcut", "shortcut_slot", "shortcut_back", "apply",    "equip",        "unequip",      "buy",
    "sell", "deposit",  "move",          "drop",          "transfer", "transfer_all", "change_price",
};

void AddInventoryActions(const ItemFacts& facts, std::vector<ItemAction>& actions)
{
    if (facts.usable && facts.rightClickFree)
        actions.push_back(ItemAction::Use);
    if (facts.shortcutable && facts.rightClickFree)
        actions.push_back(ItemAction::Shortcut);
    if (facts.appliesToItems && facts.rightClickFree)
        actions.push_back(ItemAction::Apply);
    if (facts.equippable && facts.rightClickFree)
        actions.push_back(ItemAction::Equip);
    if (facts.npcShopOpen)
        actions.push_back(ItemAction::Sell);
    if (facts.jewelBankKeeps)
        actions.push_back(ItemAction::Deposit);
    if (TransferTargetFor(facts) != TransferTarget::None)
        actions.push_back(ItemAction::Transfer);
    if (TransferTargetFor(facts) == TransferTarget::Mix && facts.mixTakesAll)
        actions.push_back(ItemAction::TransferAll);
    actions.push_back(ItemAction::Move);
    if (facts.dropAllowed)
        actions.push_back(ItemAction::Drop);
}
} // namespace

std::vector<ItemAction> ActionsFor(const ItemFacts& facts)
{
    std::vector<ItemAction> actions;
    switch (facts.place)
    {
    case ItemPlace::Inventory:
        AddInventoryActions(facts, actions);
        break;
    case ItemPlace::Equipment:
        // The right click takes nothing off while an NPC shop is open.
        if (!facts.npcShopOpen)
            actions.push_back(ItemAction::Unequip);
        actions.push_back(ItemAction::Move);
        break;
    case ItemPlace::NpcShop:
    case ItemPlace::PersonalShop:
        actions.push_back(ItemAction::Buy);
        break;
    case ItemPlace::Storage:
    case ItemPlace::TradeOwn:
    case ItemPlace::Mix:
        if (TransferTargetFor(facts) != TransferTarget::None)
            actions.push_back(ItemAction::Transfer);
        actions.push_back(ItemAction::Move);
        break;
    case ItemPlace::MyShop:
        actions.push_back(ItemAction::ChangePrice);
        if (TransferTargetFor(facts) != TransferTarget::None)
            actions.push_back(ItemAction::Transfer);
        actions.push_back(ItemAction::Move);
        break;
    case ItemPlace::LuckyItem:
        actions.push_back(ItemAction::Move);
        break;
    case ItemPlace::TradeOther:
        // The other player's offer is only looked at.
        break;
    }
    return actions;
}

TransferTarget TransferTargetFor(const ItemFacts& facts)
{
    switch (facts.place)
    {
    case ItemPlace::Inventory:
        // One window at a time takes the inventory's items, in the right click's order.
        if (facts.npcShopOpen)
            return TransferTarget::None;
        if (facts.vaultOpen)
            return TransferTarget::Vault;
        if (facts.mixOpen)
            return facts.mixTakes ? TransferTarget::Mix : TransferTarget::None;
        if (facts.tradeOpen)
            return facts.tradeTakes ? TransferTarget::Trade : TransferTarget::None;
        return TransferTarget::None;
    case ItemPlace::Storage:
    case ItemPlace::TradeOwn:
    case ItemPlace::Mix:
    case ItemPlace::MyShop:
        return facts.inventoryOpen ? TransferTarget::Inventory : TransferTarget::None;
    case ItemPlace::Equipment:
    case ItemPlace::NpcShop:
    case ItemPlace::PersonalShop:
    case ItemPlace::TradeOther:
    case ItemPlace::LuckyItem:
        break;
    }
    return TransferTarget::None;
}

std::string_view ActionName(ItemAction action)
{
    const auto index = static_cast<std::size_t>(action);
    return index < ActionNames.size() ? ActionNames[index] : std::string_view();
}

bool ActionFromName(std::string_view name, ItemAction& action)
{
    for (std::size_t index = 0; index < ActionNames.size(); ++index)
    {
        if (ActionNames[index] == name)
        {
            action = static_cast<ItemAction>(index);
            return true;
        }
    }
    return false;
}
} // namespace UI::Inventory::Touch
