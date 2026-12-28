// The system messages as short-lived toasts (the touch HUD's): a few lines, each gone a few seconds
// after it came, and a message that repeats a line still shown counted on it instead of taking a new
// line, so a server repeating itself ("You already reached maximum master Level.") doesn't flood the
// screen. Amounts that come in small steps (the experience of each kill) add up on one line. Free of
// game state so it can be unit-tested.
#pragma once

#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <string_view>

namespace UI::Hud
{
struct ToastLine
{
    std::wstring text;
    // The caller's kind of message (its colour).
    int kind = 0;
    // How many times the message came while its line was shown.
    int repeats = 1;
    // The running total's own number (AddAmount), NoCounter for a plain message, and the total so far.
    int counter = 0;
    std::uint64_t total = 0;
    std::chrono::steady_clock::time_point shownAt{};
};

class MessageToasts
{
public:
    using Clock = std::chrono::steady_clock;
    // A line that is no running total.
    static constexpr int NoCounter = 0;

    MessageToasts(int maxLines, Clock::duration lifetime);

    // A new message, newest last; the oldest line goes past `maxLines`. The same text and kind as
    // a line still shown counts on it, where it stands, and shows it a full lifetime again.
    void Add(std::wstring_view text, int kind, Clock::time_point now);
    // An amount of the running total `counter` (not NoCounter): the total since its line appeared, as `textOf`
    // words it, on one line shown a full lifetime again.
    void AddAmount(int counter, std::uint64_t amount, const std::function<std::wstring(std::uint64_t)>& textOf,
                   int kind, Clock::time_point now);
    // Drops the lines shown longer than the lifetime; true when any went.
    bool Expire(Clock::time_point now);
    void Clear();

    [[nodiscard]] const std::deque<ToastLine>& Lines() const
    {
        return m_lines;
    }
    [[nodiscard]] int MaxLines() const
    {
        return m_maxLines;
    }

private:
    void Append(ToastLine line);

    int m_maxLines;
    Clock::duration m_lifetime;
    std::deque<ToastLine> m_lines;
};
} // namespace UI::Hud
