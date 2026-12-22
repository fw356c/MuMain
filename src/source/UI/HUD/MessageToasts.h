// The system messages as short-lived toasts (the touch HUD's): a few lines, each gone a few seconds
// after it came, and a message that repeats the newest line counted on it instead of taking a new
// line, so a server repeating itself ("You already reached maximum master Level.") doesn't flood the
// screen. Free of game state so it can be unit-tested.
#pragma once

#include <chrono>
#include <deque>
#include <string>
#include <string_view>

namespace UI::Hud
{
struct ToastLine
{
    std::wstring text;
    // The caller's kind of message (its colour).
    int kind = 0;
    // How many times the message came in a row.
    int repeats = 1;
    std::chrono::steady_clock::time_point shownAt{};
};

class MessageToasts
{
public:
    using Clock = std::chrono::steady_clock;

    MessageToasts(int maxLines, Clock::duration lifetime);

    // A new message, newest last; the oldest line goes past `maxLines`. The same text and kind as
    // the newest line counts on it and shows it a full lifetime again.
    void Add(std::wstring_view text, int kind, Clock::time_point now);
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
    int m_maxLines;
    Clock::duration m_lifetime;
    std::deque<ToastLine> m_lines;
};
} // namespace UI::Hud
