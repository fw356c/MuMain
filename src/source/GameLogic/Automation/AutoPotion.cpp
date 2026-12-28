#include "stdafx.h"
#include "GameLogic/Automation/AutoPotion.h"

#include <algorithm>

namespace GameLogic::Automation
{
namespace
{
// The server's half second between two potions (RecoverConsumeHandlerConfiguration.CooldownTime), and a little more
// for the way there: a potion that comes early is refused.
constexpr auto PotionInterval = std::chrono::milliseconds(550);

bool IsHotKey(int hotKey)
{
    return hotKey >= 0 && hotKey < PotionHotKeyCount;
}
} // namespace

void AutoPotion::Toggle(int hotKey)
{
    if (IsHotKey(hotKey))
        m_on[hotKey] = !m_on[hotKey];
}

void AutoPotion::Clear()
{
    m_on.fill(false);
}

bool AutoPotion::IsOn(int hotKey) const
{
    return IsHotKey(hotKey) && m_on[hotKey];
}

bool AutoPotion::IsAnyOn() const
{
    return std::ranges::count(m_on, true) > 0;
}

std::optional<int> AutoPotion::Due(const Needs& needs, Clock::time_point now) const
{
    if (m_drunkAt && now - *m_drunkAt < PotionInterval)
        return std::nullopt;
    for (int turn = 1; turn <= PotionHotKeyCount; ++turn)
    {
        const int hotKey = (m_last + turn) % PotionHotKeyCount;
        if (m_on[hotKey] && needs[hotKey])
            return hotKey;
    }
    return std::nullopt;
}

void AutoPotion::OnDrunk(int hotKey, Clock::time_point now)
{
    m_last = hotKey;
    m_drunkAt = now;
}
} // namespace GameLogic::Automation
