#include "UI/HUD/Touch/TalkTargetPicker.h"

#include <algorithm>
#include <iterator>

namespace UI::Touch
{
namespace
{
bool NearerFirst(const TalkCandidate& left, const TalkCandidate& right)
{
    if (left.distance != right.distance)
        return left.distance < right.distance;
    return left.id < right.id;
}
} // namespace

TalkTargetPicker::TalkTargetPicker(Settings settings) : m_settings(settings) {}

std::optional<int> TalkTargetPicker::Update(std::span<const TalkCandidate> candidates, bool safeZone,
                                            Clock::time_point now)
{
    if (!safeZone)
    {
        Reset();
        return std::nullopt;
    }

    const bool offering = m_offered.has_value();
    const int reach = offering ? m_settings.leaveTiles : m_settings.enterTiles;
    m_inReach.clear();
    for (const TalkCandidate& candidate : candidates)
    {
        if (candidate.distance <= reach)
            m_inReach.push_back(candidate);
    }
    std::ranges::sort(m_inReach, NearerFirst);

    if (m_lastTalked && (now - m_lastTap > m_settings.cycleWindow || !InReach(*m_lastTalked)))
        m_lastTalked.reset();

    if (m_inReach.empty())
    {
        m_offered.reset();
        return std::nullopt;
    }

    // While a second tap would cycle, the button names the NPC the last tap talked to.
    if (m_lastTalked)
    {
        m_offered = m_lastTalked;
        return m_offered;
    }

    // The offered NPC stays until another is strictly nearer, so two at the same distance don't swap.
    const TalkCandidate& nearest = m_inReach.front();
    const auto current = std::ranges::find(m_inReach, m_offered.value_or(-1), &TalkCandidate::id);
    if (current == m_inReach.end() || current->distance > nearest.distance)
        m_offered = nearest.id;
    return m_offered;
}

std::optional<int> TalkTargetPicker::Tap(Clock::time_point now)
{
    if (!m_offered)
        return std::nullopt;

    const bool cycling = m_lastTalked && now - m_lastTap <= m_settings.cycleWindow;
    const int target = cycling ? NextAfter(*m_lastTalked).value_or(*m_offered) : *m_offered;
    m_lastTalked = target;
    m_lastTap = now;
    m_offered = target;
    return target;
}

void TalkTargetPicker::TalkAnswered()
{
    m_lastTalked.reset();
}

void TalkTargetPicker::Reset()
{
    m_inReach.clear();
    m_offered.reset();
    m_lastTalked.reset();
}

bool TalkTargetPicker::InReach(int id) const
{
    return std::ranges::find(m_inReach, id, &TalkCandidate::id) != m_inReach.end();
}

std::optional<int> TalkTargetPicker::NextAfter(int id) const
{
    const auto at = std::ranges::find(m_inReach, id, &TalkCandidate::id);
    if (at == m_inReach.end())
        return std::nullopt;
    const auto next = std::next(at);
    return next != m_inReach.end() ? next->id : m_inReach.front().id;
}
} // namespace UI::Touch
