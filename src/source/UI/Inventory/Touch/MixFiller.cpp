#include "stdafx.h"
#include "UI/Inventory/Touch/MixFiller.h"

#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/MixMgr.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Inventory/HeldItemPlacement.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Inventory/MixInventory.h"
#include "UI/Inventory/MyInventory.h"

namespace UI::Inventory::Touch
{
namespace
{
using mu::ui::window::CInventoryCtrl;

// How long a move may wait for the server's answer.
constexpr auto AnswerTimeout = std::chrono::seconds(5);

// The next item of the kind that the machine takes.
ITEM* NextItem(CInventoryCtrl& inventory, int itemType)
{
    for (std::size_t i = 0; i < inventory.GetNumberOfItems(); ++i)
    {
        ITEM* item = inventory.GetItem(static_cast<int>(i));
        if (item->Type == itemType && g_pMixInventory->TakesItem(item))
            return item;
    }
    return nullptr;
}
} // namespace

void MixFiller::Start(int itemType)
{
    m_running = true;
    m_waiting = false;
    m_itemType = itemType;
}

void MixFiller::Stop()
{
    m_running = false;
    m_waiting = false;
}

bool MixFiller::Tick()
{
    if (!m_running)
        return false;
    if (CInventoryCtrl::GetPickedItem() != nullptr || EquipmentItem)
    {
        if (!m_waiting || Clock::now() - m_sentAt <= AnswerTimeout)
            return false;
        Stop();
        return true;
    }
    if (m_waiting && g_pMixInventory->GetInventoryCtrl()->GetNumberOfItems() <= m_itemsBefore)
    {
        // Answered, and the item lies in the inventory again.
        Stop();
        return true;
    }
    SendNext();
    return false;
}

void MixFiller::SendNext()
{
    CInventoryCtrl* inventory = g_pMyInventory->GetInventoryCtrl();
    CInventoryCtrl* machine = g_pMixInventory->GetInventoryCtrl();
    m_itemsBefore = machine->GetNumberOfItems();
    m_waiting = UI::Items::Placement::AutoMoveItem(inventory, STORAGE_TYPE::INVENTORY,
                                                   NextItem(*inventory, m_itemType), machine,
                                                   g_MixRecipeMgr.GetMixInventoryEquipmentIndex());
    m_sentAt = Clock::now();
    if (!m_waiting)
        Stop();
}
} // namespace UI::Inventory::Touch
