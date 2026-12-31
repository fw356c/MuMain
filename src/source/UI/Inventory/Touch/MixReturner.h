// Takes every item out of the chaos machine back to the inventory, for the touch layout's Voltar: one ordinary item
// move at a time, each sent only once the server answered the one before. Nothing moves unless all of them fit.
#pragma once

#include <chrono>
#include <cstddef>
#include <optional>

namespace UI::Inventory::Touch
{
class MixReturner
{
public:
    enum class Result
    {
        // The machine is empty.
        Done,
        // The items don't all fit into the inventory.
        NoRoom,
        // The server refused a move or didn't answer: the items left stay in the machine.
        Stopped,
    };

    void Start();
    void Stop();
    [[nodiscard]] bool IsRunning() const
    {
        return m_running;
    }
    // Once a frame: sends the next move or checks the one sent. The result in the frame it ends.
    std::optional<Result> Tick();

private:
    using Clock = std::chrono::steady_clock;

    std::optional<Result> SendNext();
    Result End(Result result);

    bool m_running = false;
    bool m_waiting = false;
    std::size_t m_itemsBefore = 0;
    Clock::time_point m_sentAt{};
};
} // namespace UI::Inventory::Touch
