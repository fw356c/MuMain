#include "UI/HUD/Touch/VirtualStick.h"

#include <algorithm>
#include <cmath>

namespace UI::Touch
{
namespace
{
float DistanceOf(StickPoint offset)
{
    return std::hypot(offset.x, offset.y);
}
} // namespace

void VirtualStick::SetSettings(Settings settings)
{
    m_settings = settings;
}

void VirtualStick::Press(StickPoint at)
{
    m_held = true;
    m_base = at;
    m_thumb = at;
}

void VirtualStick::Move(StickPoint at)
{
    if (m_held)
        m_thumb = at;
}

void VirtualStick::Release()
{
    m_held = false;
}

StickPoint VirtualStick::Knob() const
{
    if (!m_held)
        return m_base;
    const StickPoint offset{m_thumb.x - m_base.x, m_thumb.y - m_base.y};
    const float distance = DistanceOf(offset);
    if (distance <= m_settings.radius || distance <= 0.f)
        return m_thumb;
    const float scale = m_settings.radius / distance;
    return {m_base.x + offset.x * scale, m_base.y + offset.y * scale};
}

std::optional<StickPoint> VirtualStick::Direction() const
{
    if (!m_held)
        return std::nullopt;
    const StickPoint offset{m_thumb.x - m_base.x, m_thumb.y - m_base.y};
    const float distance = DistanceOf(offset);
    if (distance <= std::max(m_settings.deadZone, 0.f) || distance <= 0.f)
        return std::nullopt;
    return StickPoint{offset.x / distance, offset.y / distance};
}
} // namespace UI::Touch
