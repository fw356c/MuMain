// The touch controls' item popover (UI/Inventory/Touch/ItemTouchActions.h): which actions it offers for an item,
// and the inventory sort plan (InventorySortPlan.h) behind its Organizar button.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "item_touch_actions"

#include "doctest.h"

#include "UI/Inventory/Touch/InventorySortPlan.h"
#include "UI/Inventory/Touch/ItemTouchActions.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>
#include <vector>

using namespace UI::Inventory::Touch;

namespace
{
using Actions = std::vector<ItemAction>;

ItemFacts InventoryItem()
{
    ItemFacts facts;
    facts.place = ItemPlace::Inventory;
    facts.rightClickFree = true;
    facts.dropAllowed = true;
    return facts;
}

// Replays the moves on a grid, checking each lands on free cells, and returns where every item ends up.
std::map<std::uint32_t, std::pair<int, int>> Replay(int columns, int rows, std::vector<SortItem> items,
                                                    const std::vector<SortMove>& moves)
{
    for (const SortMove& move : moves)
    {
        SortItem* moved = nullptr;
        for (SortItem& item : items)
        {
            if (item.id == move.id)
                moved = &item;
        }
        REQUIRE(moved != nullptr);
        REQUIRE(move.column + moved->width <= columns);
        REQUIRE(move.row + moved->height <= rows);
        for (const SortItem& other : items)
        {
            if (&other == moved)
                continue;
            const bool overlaps = move.column < other.column + other.width &&
                                  other.column < move.column + moved->width && move.row < other.row + other.height &&
                                  other.row < move.row + moved->height;
            REQUIRE_FALSE(overlaps);
        }
        moved->column = move.column;
        moved->row = move.row;
    }
    std::map<std::uint32_t, std::pair<int, int>> places;
    for (const SortItem& item : items)
        places[item.id] = {item.column, item.row};
    return places;
}
} // namespace

TEST_CASE("A potion in the inventory can be used, moved and dropped")
{
    ItemFacts facts = InventoryItem();
    facts.usable = true;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Use, ItemAction::Move, ItemAction::Drop});
}

TEST_CASE("A sword in the inventory can be equipped, and sold while an NPC shop is open")
{
    ItemFacts facts = InventoryItem();
    facts.equippable = true;
    facts.npcShopOpen = true;
    facts.rightClickFree = false;
    facts.dropAllowed = false;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Sell, ItemAction::Move});
}

TEST_CASE("A jewel is applied to an item, and deposited while the jewel bank keeps it")
{
    ItemFacts facts = InventoryItem();
    facts.appliesToItems = true;
    facts.jewelBankKeeps = true;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Apply, ItemAction::Deposit, ItemAction::Move, ItemAction::Drop});
}

TEST_CASE("An equipped item is taken off or moved, but not taken off while an NPC shop is open")
{
    ItemFacts facts;
    facts.place = ItemPlace::Equipment;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Unequip, ItemAction::Move});
    facts.npcShopOpen = true;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Move});
}

TEST_CASE("Shops offer to buy, the other player's trade offer only shows")
{
    ItemFacts facts;
    facts.place = ItemPlace::NpcShop;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Buy});
    facts.place = ItemPlace::PersonalShop;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Buy});
    facts.place = ItemPlace::TradeOther;
    CHECK(ActionsFor(facts).empty());
    facts.place = ItemPlace::Storage;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Move});
}

TEST_CASE("An item of the lucky items window is only moved")
{
    ItemFacts facts;
    facts.place = ItemPlace::LuckyItem;
    facts.inventoryOpen = true;
    CHECK(ActionsFor(facts) == Actions{ItemAction::Move});
    CHECK(TransferTargetFor(facts) == TransferTarget::None);
}

TEST_CASE("An item goes in one tap between the inventory and the vault, the trade or the chaos machine")
{
    ItemFacts facts;
    facts.place = ItemPlace::Storage;
    facts.inventoryOpen = true;
    facts.vaultOpen = true;
    CHECK(TransferTargetFor(facts) == TransferTarget::Inventory);
    CHECK(ActionsFor(facts) == Actions{ItemAction::Transfer, ItemAction::Move});

    facts.place = ItemPlace::Inventory;
    CHECK(TransferTargetFor(facts) == TransferTarget::Vault);
    CHECK(ActionsFor(facts) == Actions{ItemAction::Transfer, ItemAction::Move});

    facts.vaultOpen = false;
    facts.tradeOpen = true;
    // Some items can't be traded.
    CHECK(TransferTargetFor(facts) == TransferTarget::None);
    facts.tradeTakes = true;
    CHECK(TransferTargetFor(facts) == TransferTarget::Trade);
    facts.place = ItemPlace::TradeOwn;
    CHECK(TransferTargetFor(facts) == TransferTarget::Inventory);

    facts.tradeOpen = false;
    facts.mixOpen = true;
    facts.place = ItemPlace::Inventory;
    // The chaos machine doesn't take every item, a potion for one.
    CHECK(TransferTargetFor(facts) == TransferTarget::None);
    facts.mixTakes = true;
    CHECK(TransferTargetFor(facts) == TransferTarget::Mix);
    facts.place = ItemPlace::Mix;
    CHECK(TransferTargetFor(facts) == TransferTarget::Inventory);
}

TEST_CASE("No one-tap move with a shop, for equipment, or with nothing to move to")
{
    ItemFacts facts = InventoryItem();
    CHECK(TransferTargetFor(facts) == TransferTarget::None);
    facts.npcShopOpen = true;
    facts.vaultOpen = true;
    CHECK(TransferTargetFor(facts) == TransferTarget::None);

    facts = {};
    facts.place = ItemPlace::Equipment;
    facts.vaultOpen = true;
    facts.inventoryOpen = true;
    CHECK(TransferTargetFor(facts) == TransferTarget::None);
    facts.place = ItemPlace::MyShop;
    CHECK(TransferTargetFor(facts) == TransferTarget::Inventory);
    facts.place = ItemPlace::TradeOther;
    CHECK(TransferTargetFor(facts) == TransferTarget::None);
    facts.place = ItemPlace::Storage;
    facts.inventoryOpen = false;
    CHECK(TransferTargetFor(facts) == TransferTarget::None);
}

TEST_CASE("Only an item the potion strip takes, in the inventory, offers a shortcut")
{
    ItemFacts facts = InventoryItem();
    facts.usable = true;
    const auto offers = [&facts]
    {
        const Actions actions = ActionsFor(facts);
        return std::ranges::find(actions, ItemAction::Shortcut) != actions.end();
    };
    CHECK_FALSE(offers());
    facts.shortcutable = true;
    CHECK(offers());
    CHECK(ActionsFor(facts)[1] == ItemAction::Shortcut);
    facts.place = ItemPlace::Storage;
    CHECK_FALSE(offers());
}

TEST_CASE("Every action has a name that leads back to it")
{
    for (int i = 0; i < static_cast<int>(ItemAction::Count); ++i)
    {
        const auto action = static_cast<ItemAction>(i);
        ItemAction back = ItemAction::Count;
        CHECK(ActionFromName(ActionName(action), back));
        CHECK(back == action);
    }
    ItemAction unknown = ItemAction::Count;
    CHECK_FALSE(ActionFromName("fly", unknown));
}

TEST_CASE("Sorting packs the biggest items first, then equal kinds together")
{
    const std::vector<SortItem> items = {
        {1, 7, 7, 1, 1, 20, 0},
        {2, 0, 4, 2, 3, 5, 0},
        {3, 5, 0, 1, 1, 10, 0},
        {4, 3, 3, 1, 1, 20, 0},
    };
    const auto places = SortedPlaces(8, 8, items);
    REQUIRE(places);
    CHECK((*places)[1].column == 0); // the 2x3 item first, top left
    CHECK((*places)[1].row == 0);
    CHECK((*places)[2].column == 2); // then the 1x1 of kind 10
    CHECK((*places)[0].column == 3); // then the two of kind 20, side by side
    CHECK((*places)[3].column == 4);
}

TEST_CASE("The sort moves end with every item in its sorted place, each into free cells")
{
    const std::vector<SortItem> items = {
        {1, 6, 6, 2, 2, 7, 0}, {2, 0, 0, 1, 1, 14, 0}, {3, 1, 0, 1, 1, 13, 0},
        {4, 3, 2, 1, 2, 1, 0}, {5, 0, 5, 2, 3, 2, 0},  {6, 7, 0, 1, 1, 14, 0},
    };
    const auto targets = SortedPlaces(8, 8, items);
    const auto moves = PlanSort(8, 8, items);
    REQUIRE(targets);
    REQUIRE(moves);
    const auto places = Replay(8, 8, items, *moves);
    for (const SortMove& target : *targets)
        CHECK(places.at(target.id) == std::make_pair(target.column, target.row));
}

TEST_CASE("An inventory already sorted needs no move")
{
    const std::vector<SortItem> items = {{1, 0, 0, 2, 2, 3, 0}, {2, 2, 0, 1, 1, 4, 0}};
    const auto moves = PlanSort(8, 8, items);
    REQUIRE(moves);
    CHECK(moves->empty());
}

TEST_CASE("A swap in a full grid parks an item in the way first")
{
    // Two 1x1 items in a 3x1 grid, in the wrong order: one moves aside into the free cell.
    const std::vector<SortItem> items = {{1, 0, 0, 1, 1, 9, 0}, {2, 1, 0, 1, 1, 3, 0}};
    const auto moves = PlanSort(3, 1, items);
    REQUIRE(moves);
    const auto places = Replay(3, 1, items, *moves);
    CHECK(places.at(2) == std::make_pair(0, 0));
    CHECK(places.at(1) == std::make_pair(1, 0));
}

TEST_CASE("A grid with no room to move anything aside is left alone")
{
    const std::vector<SortItem> items = {{1, 0, 0, 1, 1, 9, 0}, {2, 1, 0, 1, 1, 3, 0}};
    CHECK_FALSE(PlanSort(2, 1, items));
}

TEST_CASE("Items that don't fit packed are left alone")
{
    // Two 2x2 items lie in a 4x2 grid; packed into a 3x3 one, the second finds no place.
    const std::vector<SortItem> items = {{1, 0, 0, 2, 2, 1, 0}, {2, 2, 0, 2, 2, 1, 0}};
    CHECK(SortedPlaces(4, 2, items));
    CHECK_FALSE(SortedPlaces(3, 3, items));
    CHECK_FALSE(PlanSort(3, 3, items));
}

TEST_CASE("The own shop's item offers a new price, the way out of the shop and a move")
{
    ItemFacts facts;
    facts.place = ItemPlace::MyShop;
    facts.inventoryOpen = true;
    CHECK(ActionsFor(facts) == std::vector{ItemAction::ChangePrice, ItemAction::Transfer, ItemAction::Move});
    facts.inventoryOpen = false;
    CHECK(ActionsFor(facts) == std::vector{ItemAction::ChangePrice, ItemAction::Move});
}

TEST_CASE("Apply is left out while an NPC's window takes the inventory's items")
{
    ItemFacts jewel = InventoryItem();
    jewel.appliesToItems = true;
    CHECK(ActionsFor(jewel) == Actions{ItemAction::Apply, ItemAction::Move, ItemAction::Drop});

    jewel.rightClickFree = false;
    jewel.dropAllowed = false;
    jewel.vaultOpen = true;
    CHECK(ActionsFor(jewel) == Actions{ItemAction::Transfer, ItemAction::Move});
}

TEST_CASE("A machine that refines each item by itself takes all of them at once")
{
    ItemFacts gemstone = InventoryItem();
    gemstone.rightClickFree = false;
    gemstone.dropAllowed = false;
    gemstone.mixOpen = true;
    gemstone.mixTakes = true;
    CHECK(ActionsFor(gemstone) == Actions{ItemAction::Transfer, ItemAction::Move});

    gemstone.mixTakesAll = true;
    CHECK(ActionsFor(gemstone) == Actions{ItemAction::Transfer, ItemAction::TransferAll, ItemAction::Move});

    gemstone.mixTakes = false;
    CHECK(ActionsFor(gemstone) == Actions{ItemAction::Move});
}
