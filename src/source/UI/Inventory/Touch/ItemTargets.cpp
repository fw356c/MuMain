#include "stdafx.h"
#include "UI/Inventory/Touch/ItemTargets.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/ItemCategories.h"
#include "GameLogic/Items/TradeRestrictions.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Inventory/InventoryActionController.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Inventory/InventoryExtension.h"
#include "UI/Inventory/ItemBankWindow.h"
#include "UI/Inventory/LuckyItemWnd.h"
#include "UI/Inventory/MixInventory.h"
#include "UI/Inventory/MyInventory.h"
#include "UI/Inventory/MyShopInventory.h"
#include "UI/Inventory/PurchaseShopInventory.h"
#include "UI/Inventory/StorageInventory.h"
#include "UI/Inventory/StorageInventoryExt.h"
#include "UI/Inventory/Trade.h"
#include "UI/NPCs/NPCShop.h"

#include <algorithm>

namespace UI::Inventory::Touch
{
namespace
{
using mu::ui::window::CInventoryCtrl;

bool IsOpen(DWORD window)
{
    return g_pNewUISystem != nullptr && g_pNewUISystem->IsVisible(window);
}

void AddGrid(std::vector<OpenGrid>& grids, CInventoryCtrl* grid, ItemPlace place)
{
    if (grid != nullptr && grid->IsVisible())
        grids.push_back({grid, place});
}

void AddInventoryGrids(std::vector<OpenGrid>& grids)
{
    using namespace mu::ui::window;
    if (IsOpen(INTERFACE_INVENTORY))
        AddGrid(grids, g_pMyInventory->GetInventoryCtrl(), ItemPlace::Inventory);
    if (IsOpen(INTERFACE_INVENTORY_EXT))
    {
        for (int page = 0; page < MAX_INVENTORY_EXT_COUNT; ++page)
            AddGrid(grids, g_pMyInventoryExt->GetExtension(page), ItemPlace::Inventory);
    }
}

// The right click acts on the inventory itself (CInventoryActionController::HandleRightClick()'s last case).
bool IsRightClickFree()
{
    using namespace mu::ui::window;
    return IsOpen(INTERFACE_INVENTORY) && !IsOpen(INTERFACE_NPCSHOP) && !IsOpen(INTERFACE_TRADE) &&
           !IsOpen(INTERFACE_DEVILSQUARE) && !IsOpen(INTERFACE_BLOODCASTLE) && !IsOpen(INTERFACE_LUCKYITEMWND) &&
           !IsOpen(INTERFACE_MIXINVENTORY) && !IsOpen(INTERFACE_MYSHOP_INVENTORY) && !IsOpen(INTERFACE_STORAGE);
}

bool IsEquippable(const ITEM& item)
{
    const int slot = ItemAttribute[item.Type].m_byItemSlot;
    return slot >= 0 && slot < MAX_EQUIPMENT_INDEX;
}

int PointedEquipmentSlot()
{
    using namespace mu::ui::window;
    if (!IsOpen(INTERFACE_INVENTORY) || g_pMyInventory == nullptr)
        return -1;
    return g_pMyInventory->GetPointedEquipmentSlot();
}
} // namespace

std::vector<OpenGrid> OpenGrids()
{
    using namespace mu::ui::window;
    std::vector<OpenGrid> grids;
    if (g_pNewUISystem == nullptr)
        return grids;
    AddInventoryGrids(grids);
    if (IsOpen(INTERFACE_STORAGE))
        AddGrid(grids, g_pStorageInventory->GetInventoryCtrl(), ItemPlace::Storage);
    if (IsOpen(INTERFACE_STORAGE_EXT))
        AddGrid(grids, g_pStorageInventoryExt->GetInventoryCtrl(), ItemPlace::Storage);
    if (IsOpen(INTERFACE_NPCSHOP))
        AddGrid(grids, g_pNPCShop->GetInventoryCtrl(), ItemPlace::NpcShop);
    if (IsOpen(INTERFACE_PURCHASESHOP_INVENTORY))
        AddGrid(grids, g_pPurchaseShopInventory->GetInventoryCtrl(), ItemPlace::PersonalShop);
    if (IsOpen(INTERFACE_MYSHOP_INVENTORY))
        AddGrid(grids, g_pMyShopInventory->GetInventoryCtrl(), ItemPlace::MyShop);
    if (IsOpen(INTERFACE_TRADE))
    {
        AddGrid(grids, g_pTrade->GetMyInvenCtrl(), ItemPlace::TradeOwn);
        AddGrid(grids, g_pTrade->GetYourInvenCtrl(), ItemPlace::TradeOther);
    }
    if (IsOpen(INTERFACE_MIXINVENTORY))
        AddGrid(grids, g_pMixInventory->GetInventoryCtrl(), ItemPlace::Mix);
    if (IsOpen(INTERFACE_LUCKYITEMWND))
        AddGrid(grids, g_pLuckyItemWnd->GetInventoryCtrl(), ItemPlace::LuckyItem);
    return grids;
}

std::optional<ItemTarget> ItemAtPointer()
{
    for (const OpenGrid& open : OpenGrids())
    {
        if (ITEM* item = open.grid->FindItemAtPointer())
            return ItemTarget{open.grid, -1, open.place, item->Key};
    }
    const int slot = PointedEquipmentSlot();
    if (slot >= 0 && CharacterMachine->Equipment[slot].Type >= 0)
        return ItemTarget{nullptr, slot, ItemPlace::Equipment, CharacterMachine->Equipment[slot].Key};
    return std::nullopt;
}

bool IsPointerOverItemCells()
{
    for (const OpenGrid& open : OpenGrids())
    {
        if (open.grid->ContainsPointer())
            return true;
    }
    return PointedEquipmentSlot() >= 0;
}

ITEM* Resolve(const ItemTarget& target)
{
    if (target.IsEquipment())
    {
        if (target.equipmentSlot < 0 || target.equipmentSlot >= MAX_EQUIPMENT_INDEX)
            return nullptr;
        ITEM* item = &CharacterMachine->Equipment[target.equipmentSlot];
        return item->Type >= 0 && item->Key == target.key ? item : nullptr;
    }
    for (const OpenGrid& open : OpenGrids())
    {
        if (open.grid == target.grid)
            return open.grid->FindItemByKey(target.key);
    }
    return nullptr;
}

bool TargetBox(const ItemTarget& target, float& x, float& y, float& width, float& height)
{
    if (target.IsEquipment())
        return g_pMyInventory != nullptr &&
               g_pMyInventory->GetEquipmentSlotBox(target.equipmentSlot, x, y, width, height);

    const ITEM* item = Resolve(target);
    if (item == nullptr)
        return false;
    const ITEM_ATTRIBUTE& attribute = ItemAttribute[item->Type];
    const UI::Items::GridGeometry& geometry = target.grid->Geometry();
    const UI::Items::GridRect box = geometry.CellsRect(item->x, item->y, attribute.Width, attribute.Height);
    // The part on the page the grid shows (an item across a page's edge).
    const UI::Items::GridRect shown = geometry.Bounds();
    const float top = std::max(box.y, shown.y);
    const float bottom = std::min(box.y + box.height, shown.y + shown.height);
    x = box.x;
    y = top;
    width = box.width;
    height = std::max(0.f, bottom - top);
    return true;
}

bool TargetGridSpan(const ItemTarget& target, float& left, float& right)
{
    CInventoryCtrl* grid =
        target.IsEquipment() && g_pMyInventory != nullptr ? g_pMyInventory->GetInventoryCtrl() : target.grid;
    if (grid == nullptr)
        return false;
    const UI::Items::GridRect span = grid->Geometry().CellsRect(0, 0, grid->GetNumberOfColumn(), 1);
    left = span.x;
    right = span.x + span.width;
    return span.width > 0.f;
}

ItemFacts FactsFor(const ItemTarget& target, const ITEM& item)
{
    using namespace mu::ui::window;
    ItemFacts facts;
    facts.place = target.place;
    facts.usable = CInventoryActionController::KnowsUse(&item);
    facts.shortcutable = CMyInventory::CanRegisterItemHotKey(item.Type);
    // The item data doesn't tag the Jewel of Harmony as a jewel, but it is dropped on an item like one.
    facts.appliesToItems = GameLogic::Items::IsJewelItem(&item) || GameLogic::Items::IsRefineStone(&item) ||
                           item.Type == ITEM_JEWEL_OF_HARMONY;
    facts.equippable = IsEquippable(item);
    facts.rightClickFree = IsRightClickFree();
    facts.npcShopOpen = IsOpen(INTERFACE_NPCSHOP);
    facts.jewelBankKeeps =
        IsOpen(INTERFACE_ITEM_BANK) && g_pItemBankWindow != nullptr && g_pItemBankWindow->BalanceOf(item) >= 0;
    facts.dropAllowed = facts.rightClickFree && Hero != nullptr && Hero->Dead == 0;
    facts.inventoryOpen = IsOpen(INTERFACE_INVENTORY);
    facts.vaultOpen = IsOpen(INTERFACE_STORAGE);
    facts.tradeOpen = IsOpen(INTERFACE_TRADE);
    facts.tradeTakes = facts.tradeOpen && !GameLogic::Items::IsTradeBan(&item);
    facts.mixOpen = IsOpen(INTERFACE_MIXINVENTORY);
    ITEM mixItem = item;
    facts.mixTakes = facts.mixOpen && g_pMixInventory->TakesItem(&mixItem);
    facts.mixTakesAll = facts.mixTakes && g_pMixInventory->TakesAllOf(&mixItem);
    return facts;
}
} // namespace UI::Inventory::Touch
