#include "UI/Inventory/Touch/ItemTouchActions.h"

#include <array>

namespace UI::Inventory::Touch
{
namespace
{
constexpr std::array<std::string_view, static_cast<std::size_t>(ItemAction::Count)> ActionNames = {
    "use", "apply", "equip", "unequip", "buy", "sell", "deposit", "move", "drop",
};

void AddInventoryActions(const ItemFacts& facts, std::vector<ItemAction>& actions)
{
    if (facts.usable && facts.rightClickFree)
        actions.push_back(ItemAction::Use);
    if (facts.appliesToItems)
        actions.push_back(ItemAction::Apply);
    if (facts.equippable && facts.rightClickFree)
        actions.push_back(ItemAction::Equip);
    if (facts.npcShopOpen)
        actions.push_back(ItemAction::Sell);
    if (facts.jewelBankKeeps)
        actions.push_back(ItemAction::Deposit);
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
    case ItemPlace::MyShop:
    case ItemPlace::TradeOwn:
    case ItemPlace::Mix:
        actions.push_back(ItemAction::Move);
        break;
    case ItemPlace::TradeOther:
        // The other player's offer is only looked at.
        break;
    }
    return actions;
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
