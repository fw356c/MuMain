#include "UI/HUD/MessageToasts.h"

#include <algorithm>
#include <utility>

namespace UI::Hud
{
MessageToasts::MessageToasts(int maxLines, Clock::duration lifetime)
    : m_maxLines(maxLines > 0 ? maxLines : 1), m_lifetime(lifetime)
{
}

void MessageToasts::Add(std::wstring_view text, int kind, Clock::time_point now)
{
    if (text.empty())
        return;
    const auto shown =
        std::ranges::find_if(m_lines, [&](const ToastLine& line)
                             { return line.counter == NoCounter && line.kind == kind && line.text == text; });
    if (shown != m_lines.end())
    {
        ++shown->repeats;
        shown->shownAt = now;
        return;
    }
    Append({.text = std::wstring(text), .kind = kind, .shownAt = now});
}

void MessageToasts::AddAmount(int counter, std::uint64_t amount,
                              const std::function<std::wstring(std::uint64_t)>& textOf, int kind, Clock::time_point now)
{
    const auto shown = std::ranges::find(m_lines, counter, &ToastLine::counter);
    if (shown != m_lines.end())
    {
        shown->total += amount;
        shown->text = textOf(shown->total);
        shown->shownAt = now;
        return;
    }
    Append({.text = textOf(amount), .kind = kind, .counter = counter, .total = amount, .shownAt = now});
}

void MessageToasts::Append(ToastLine line)
{
    m_lines.push_back(std::move(line));
    while (static_cast<int>(m_lines.size()) > m_maxLines)
        m_lines.pop_front();
}

bool MessageToasts::Expire(Clock::time_point now)
{
    bool expired = false;
    // A repeated line shown again can be newer than the ones before it, so each line is checked.
    for (auto line = m_lines.begin(); line != m_lines.end();)
    {
        if (now - line->shownAt >= m_lifetime)
        {
            line = m_lines.erase(line);
            expired = true;
        }
        else
        {
            ++line;
        }
    }
    return expired;
}

void MessageToasts::Clear()
{
    m_lines.clear();
}
} // namespace UI::Hud
