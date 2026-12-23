// The inventory's Organizar button on touch (docs/touch-controls.md, Items): sorts the inventory's grid (never the
// equipment, never the extensions) by the plan of InventorySortPlan.h, one ordinary item move at a time, each sent
// only once the server answered the one before, and stops at the first move that didn't land.
#pragma once

#include "UI/Inventory/Touch/InventorySortPlan.h"

#include <chrono>
#include <vector>

namespace UI::Inventory::Touch
{
class InventorySorter
{
public:
    // Plans the sort and starts it; tells the player when there's nothing to do or no room to do it.
    void Start();
    void Stop();
    [[nodiscard]] bool IsRunning() const
    {
        return m_running;
    }
    // Once a frame: sends the next move, or checks the one sent.
    void Tick();

private:
    using Clock = std::chrono::steady_clock;

    // An item being sorted: where it lies now, and what it is, to know it again after each move.
    struct Tracked
    {
        int column = 0;
        int row = 0;
        int type = 0;
        int level = 0;
    };

    bool SendNext();
    void CheckSent();
    void Finish(const wchar_t* message, bool error);

    std::vector<Tracked> m_items;
    std::vector<SortMove> m_moves;
    std::size_t m_next = 0;
    bool m_running = false;
    bool m_waiting = false;
    Clock::time_point m_sentAt{};
};
} // namespace UI::Inventory::Touch
