// Notices a hero who stays on one spot although the stick tells it to walk, for the phone log (StickWalk.cpp).
#pragma once

#include <chrono>

namespace GameLogic::Automation
{
class StuckWatch
{
public:
    using Clock = std::chrono::steady_clock;

    // Call it every frame while the stick is held, with where the hero is drawn. True when it is time to write a line:
    // after StuckTime without a move, then once every RepeatTime.
    bool IsReportDue(float x, float y, Clock::time_point now)
    {
        if (!m_active || x != m_x || y != m_y)
        {
            m_active = true;
            m_x = x;
            m_y = y;
            m_since = now;
            m_nextReport = now + StuckTime;
            return false;
        }
        if (now < m_nextReport)
            return false;
        m_nextReport = now + RepeatTime;
        return true;
    }

    void Reset()
    {
        m_active = false;
    }

    [[nodiscard]] std::chrono::milliseconds StandingFor(Clock::time_point now) const
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(now - m_since);
    }

private:
    static constexpr auto StuckTime = std::chrono::milliseconds(1500);
    static constexpr auto RepeatTime = std::chrono::seconds(5);

    bool m_active = false;
    float m_x = 0.f;
    float m_y = 0.f;
    Clock::time_point m_since{};
    Clock::time_point m_nextReport{};
};
} // namespace GameLogic::Automation
