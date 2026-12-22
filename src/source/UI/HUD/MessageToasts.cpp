#include "UI/HUD/MessageToasts.h"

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
    if (!m_lines.empty() && m_lines.back().kind == kind && m_lines.back().text == text)
    {
        ++m_lines.back().repeats;
        m_lines.back().shownAt = now;
        return;
    }
    m_lines.push_back({std::wstring(text), kind, 1, now});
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
