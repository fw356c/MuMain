#include "stdafx.h"
#include "UI/Inventory/Touch/ItemTransfer.h"

#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/ChatLogWindow.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Inventory/MixInventory.h"
#include "UI/Inventory/MyInventory.h"
#include "UI/Inventory/MyShopInventory.h"
#include "UI/Inventory/StorageInventory.h"
#include "UI/Inventory/StorageInventoryExt.h"
#include "UI/Inventory/Trade.h"

namespace UI::Inventory::Touch
{
namespace
{
using mu::ui::window::CInventoryCtrl;

bool IsOpen(DWORD window)
{
    return g_pNewUISystem != nullptr && g_pNewUISystem->IsVisible(window);
}

bool GridHasRoom(CInventoryCtrl* grid, const ITEM& item)
{
    const ITEM_ATTRIBUTE& attribute = ItemAttribute[item.Type];
    return grid != nullptr && grid->FindEmptySlot(attribute.Width, attribute.Height) >= 0;
}

bool HasRoom(TransferTarget to, ITEM& item)
{
    using namespace mu::ui::window;
    switch (to)
    {
    case TransferTarget::Inventory:
        return g_pMyInventory->FindEmptySlotIncludingExtensions(&item) >= 0;
    case TransferTarget::Vault:
        return g_pStorageInventory->FindEmptySlot(&item) >= 0 ||
               (IsOpen(INTERFACE_STORAGE_EXT) && g_pStorageInventoryExt->FindEmptySlot(&item) >= 0);
    case TransferTarget::Trade:
        return GridHasRoom(g_pTrade->GetMyInvenCtrl(), item);
    case TransferTarget::Mix:
        return GridHasRoom(g_pMixInventory->GetInventoryCtrl(), item);
    case TransferTarget::None:
        break;
    }
    return false;
}

// The right click's moves find their item under the pointer: it rests on the item while one runs, as the PC's
// pointer would, then goes back to the popover's button.
class PointerOnItem
{
public:
    PointerOnItem(float x, float y) : m_x(g_fWindowMouseX), m_y(g_fWindowMouseY)
    {
        g_fWindowMouseX = x;
        g_fWindowMouseY = y;
    }
    ~PointerOnItem()
    {
        g_fWindowMouseX = m_x;
        g_fWindowMouseY = m_y;
    }
    PointerOnItem(const PointerOnItem&) = delete;
    PointerOnItem& operator=(const PointerOnItem&) = delete;

private:
    float m_x;
    float m_y;
};

bool ToInventory(const ItemTarget& target)
{
    switch (target.place)
    {
    case ItemPlace::Storage:
        if (target.grid == g_pStorageInventory->GetInventoryCtrl())
            return g_pStorageInventory->ProcessStorageItemAutoMove();
        return g_pStorageInventoryExt->ProcessStorageItemAutoMove();
    case ItemPlace::TradeOwn:
        return g_pTrade->ProcessMyTradeItemAutoMoveToInventory();
    case ItemPlace::Mix:
        return g_pMixInventory->ProcessMixItemAutoMoveToInventory();
    case ItemPlace::MyShop:
        return g_pMyShopInventory->TakeItemOutAtPointer();
    default:
        return false;
    }
}

bool FromInventory(const ItemTarget& target, TransferTarget to)
{
    using namespace mu::ui::window;
    switch (to)
    {
    case TransferTarget::Vault:
        return g_pStorageInventory->ProcessMyInvenItemAutoMove(target.grid) ||
               (IsOpen(INTERFACE_STORAGE_EXT) && g_pStorageInventoryExt->ProcessMyInvenItemAutoMove(target.grid));
    case TransferTarget::Trade:
        return g_pTrade->ProcessMyInvenItemAutoMove(target.grid);
    case TransferTarget::Mix:
        return g_pMixInventory->ProcessMyInvenItemAutoMove(target.grid);
    default:
        return false;
    }
}
} // namespace

bool TransferItem(const ItemTarget& target, ITEM& item, TransferTarget to)
{
    if (to == TransferTarget::None || target.IsEquipment() || CInventoryCtrl::GetPickedItem() != nullptr)
        return false;
    if (!HasRoom(to, item))
    {
        g_pSystemLogBox->AddText(to == TransferTarget::Inventory ? I18N::Game::RouletteInventoryFull
                                                                 : I18N::Game::TouchItemNoRoom,
                                 mu::ui::window::TYPE_ERROR_MESSAGE);
        return false;
    }

    float x = 0.f, y = 0.f, width = 0.f, height = 0.f;
    if (!TargetBox(target, x, y, width, height))
        return false;
    const PointerOnItem pointer(x + width / 2.f, y + height / 2.f);
    return to == TransferTarget::Inventory ? ToInventory(target) : FromInventory(target, to);
}
} // namespace UI::Inventory::Touch
