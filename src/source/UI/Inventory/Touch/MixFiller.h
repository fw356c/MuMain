// Puts every item of one kind from the inventory into the machine, for the touch layout's Colocar todas: one ordinary
// item move at a time, each sent only once the server answered the one before.
#pragma once

#include <chrono>
#include <cstddef>

namespace UI::Inventory::Touch
{
class MixFiller
{
public:
    void Start(int itemType);
    void Stop();
    [[nodiscard]] bool IsRunning() const
    {
        return m_running;
    }
    // Once a frame: sends the next move or checks the one sent. True in the frame it breaks off because the server
    // refused a move or didn't answer; it ends quietly once no item of the kind is left or fits.
    bool Tick();

private:
    using Clock = std::chrono::steady_clock;

    void SendNext();

    bool m_running = false;
    bool m_waiting = false;
    int m_itemType = -1;
    std::size_t m_itemsBefore = 0;
    Clock::time_point m_sentAt{};
};
} // namespace UI::Inventory::Touch
