#include "stdafx.h"
#include "UI/Inventory/Touch/MixReturner.h"

#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/MixMgr.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Inventory/MixInventory.h"
#include "UI/Inventory/MyInventory.h"
#include "UI/Inventory/Touch/MixReturnPlan.h"

namespace UI::Inventory::Touch
{
namespace
{
using mu::ui::window::CInventoryCtrl;
using mu::ui::window::CPickedItem;

// How long a move may wait for the server's answer.
constexpr auto AnswerTimeout = std::chrono::seconds(5);

// Nothing on the cursor and no move waiting for the server.
bool IsHandFree()
{
    return CInventoryCtrl::GetPickedItem() == nullptr && !EquipmentItem;
}

std::optional<std::vector<ReturnPlace>> PlacesFor(CInventoryCtrl& machine, CInventoryCtrl& inventory)
{
    const int columns = inventory.GetNumberOfColumn();
    const int rows = inventory.GetNumberOfRow();
    std::vector<bool> taken;
    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
            taken.push_back(inventory.FindItem(column, row) != nullptr);

    std::vector<ReturnItem> items;
    for (std::size_t i = 0; i < machine.GetNumberOfItems(); ++i)
    {
        const ITEM_ATTRIBUTE& attribute = ItemAttribute[machine.GetItem(static_cast<int>(i))->Type];
        items.push_back({attribute.Width, attribute.Height});
    }
    return PlanReturn(columns, rows, std::move(taken), items);
}

// Picks the item up and asks the server to move it, as a drop on the inventory's cell does.
bool Send(CInventoryCtrl& machine, ITEM* item, int targetIndex)
{
    if (!CInventoryCtrl::CreatePickedItem(&machine, item))
        return false;
    machine.RemoveItem(item);
    CPickedItem* picked = CInventoryCtrl::GetPickedItem();
    picked->HidePickedItem();
    if (SendRequestEquipmentItem(g_MixRecipeMgr.GetMixInventoryEquipmentIndex(), picked->GetSourceLinealPos(),
                                 picked->GetItem(), STORAGE_TYPE::INVENTORY, targetIndex))
        return true;
    CInventoryCtrl::BackupPickedItem();
    return false;
}
} // namespace

void MixReturner::Start()
{
    m_running = true;
    m_waiting = false;
}

void MixReturner::Stop()
{
    m_running = false;
    m_waiting = false;
}

std::optional<MixReturner::Result> MixReturner::Tick()
{
    if (!m_running)
        return std::nullopt;
    if (!IsHandFree())
    {
        if (m_waiting && Clock::now() - m_sentAt > AnswerTimeout)
            return End(Result::Stopped);
        return std::nullopt;
    }
    if (m_waiting)
    {
        // Answered. A refused item lies in the machine again.
        m_waiting = false;
        if (g_pMixInventory->GetInventoryCtrl()->GetNumberOfItems() >= m_itemsBefore)
            return End(Result::Stopped);
    }
    return SendNext();
}

std::optional<MixReturner::Result> MixReturner::SendNext()
{
    CInventoryCtrl& machine = *g_pMixInventory->GetInventoryCtrl();
    CInventoryCtrl& inventory = *g_pMyInventory->GetInventoryCtrl();
    m_itemsBefore = machine.GetNumberOfItems();
    if (m_itemsBefore == 0)
        return End(Result::Done);
    // Planned anew for each move: the inventory can have changed since the last one (an item picked up).
    const auto places = PlacesFor(machine, inventory);
    if (!places)
        return End(Result::NoRoom);
    const ReturnPlace& place = places->front();
    if (!Send(machine, machine.GetItem(0), inventory.GetIndex(place.column, place.row)))
        return End(Result::Stopped);
    m_waiting = true;
    m_sentAt = Clock::now();
    return std::nullopt;
}

MixReturner::Result MixReturner::End(Result result)
{
    Stop();
    return result;
}
} // namespace UI::Inventory::Touch
