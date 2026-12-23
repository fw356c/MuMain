#include "stdafx.h"
#include "UI/Inventory/Touch/InventorySorter.h"

#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/ChatLogWindow.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Inventory/MyInventory.h"

namespace UI::Inventory::Touch
{
namespace
{
using mu::ui::window::CInventoryCtrl;
using mu::ui::window::CPickedItem;

// How long a move may wait for the server's answer before the sort gives up.
constexpr auto AnswerTimeout = std::chrono::seconds(5);

CInventoryCtrl* InventoryGrid()
{
    return g_pMyInventory != nullptr ? g_pMyInventory->GetInventoryCtrl() : nullptr;
}

// No move of the player's own is under way: nothing on the cursor, no move waiting for the server.
bool IsHandFree()
{
    return CInventoryCtrl::GetPickedItem() == nullptr && !EquipmentItem;
}
} // namespace

void InventorySorter::Start()
{
    CInventoryCtrl* grid = InventoryGrid();
    if (m_running || grid == nullptr || !IsHandFree())
        return;

    m_items.clear();
    std::vector<SortItem> items;
    for (std::size_t i = 0; i < grid->GetNumberOfItems(); ++i)
    {
        const ITEM* item = grid->GetItem(static_cast<int>(i));
        const ITEM_ATTRIBUTE& attribute = ItemAttribute[item->Type];
        const auto id = static_cast<std::uint32_t>(m_items.size());
        m_items.push_back({item->x, item->y, item->Type, item->Level});
        items.push_back({id, item->x, item->y, attribute.Width, attribute.Height, item->Type, item->Level});
    }

    std::optional<std::vector<SortMove>> moves = PlanSort(grid->GetNumberOfColumn(), grid->GetNumberOfRow(), items);
    if (!moves)
    {
        g_pSystemLogBox->AddText(I18N::Game::TouchSortNoRoom, mu::ui::window::TYPE_ERROR_MESSAGE);
        return;
    }
    if (moves->empty())
    {
        g_pSystemLogBox->AddText(I18N::Game::TouchSortNothing, mu::ui::window::TYPE_SYSTEM_MESSAGE);
        return;
    }
    m_moves = std::move(*moves);
    m_next = 0;
    m_waiting = false;
    m_running = true;
}

void InventorySorter::Stop()
{
    m_running = false;
    m_waiting = false;
    m_moves.clear();
}

void InventorySorter::Tick()
{
    if (!m_running)
        return;
    if (InventoryGrid() == nullptr || !g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_INVENTORY))
    {
        Stop();
        return;
    }
    if (m_waiting)
    {
        CheckSent();
        return;
    }
    if (m_next >= m_moves.size())
    {
        Finish(I18N::Game::TouchSortDone, false);
        return;
    }
    if (IsHandFree() && !SendNext())
        Finish(I18N::Game::TouchSortStopped, true);
}

// Picks the item up and asks the server to move it, as a drop on the cell does.
bool InventorySorter::SendNext()
{
    CInventoryCtrl* grid = InventoryGrid();
    const SortMove& move = m_moves[m_next];
    const Tracked& tracked = m_items[move.id];
    ITEM* item = grid->FindItem(tracked.column, tracked.row);
    if (item == nullptr || item->x != tracked.column || item->y != tracked.row || item->Type != tracked.type ||
        item->Level != tracked.level)
        return false;

    const int source = grid->GetIndexByItem(item);
    if (!CInventoryCtrl::CreatePickedItem(grid, item))
        return false;
    grid->RemoveItem(item);
    CPickedItem* picked = CInventoryCtrl::GetPickedItem();
    if (picked == nullptr || picked->GetItem() == nullptr)
    {
        CInventoryCtrl::BackupPickedItem();
        return false;
    }
    picked->HidePickedItem();
    if (!SendRequestEquipmentItem(STORAGE_TYPE::INVENTORY, source, picked->GetItem(), STORAGE_TYPE::INVENTORY,
                                  grid->GetIndex(move.column, move.row)))
    {
        CInventoryCtrl::BackupPickedItem();
        return false;
    }
    m_waiting = true;
    m_sentAt = Clock::now();
    return true;
}

// The server answered once nothing waits and nothing is held: the item lies at its new place, or the sort stops.
void InventorySorter::CheckSent()
{
    if (!IsHandFree())
    {
        if (Clock::now() - m_sentAt > AnswerTimeout)
            Finish(I18N::Game::TouchSortStopped, true);
        return;
    }
    m_waiting = false;
    const SortMove& move = m_moves[m_next];
    Tracked& tracked = m_items[move.id];
    const ITEM* item = InventoryGrid()->FindItem(move.column, move.row);
    if (item == nullptr || item->x != move.column || item->y != move.row || item->Type != tracked.type)
    {
        Finish(I18N::Game::TouchSortStopped, true);
        return;
    }
    tracked.column = move.column;
    tracked.row = move.row;
    ++m_next;
}

void InventorySorter::Finish(const wchar_t* message, bool error)
{
    Stop();
    g_pSystemLogBox->AddText(message, error ? mu::ui::window::TYPE_ERROR_MESSAGE : mu::ui::window::TYPE_SYSTEM_MESSAGE);
}
} // namespace UI::Inventory::Touch
