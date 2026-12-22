#include "Core/Input/TouchFling.h"

#include <algorithm>
#include <cmath>

namespace Core::Input::Touch
{
bool Fling::Start(float velocity, double nowMs, const FlingSettings& settings)
{
    m_settings = settings;
    m_active = false;
    if (std::fabs(velocity) < settings.minimumVelocity || settings.decayMs <= 0.0)
        return false;
    m_startVelocity = std::clamp(velocity, -settings.maximumVelocity, settings.maximumVelocity);
    m_startMs = nowMs;
    m_travelled = 0.0f;
    m_active = true;
    return true;
}

void Fling::Stop()
{
    m_active = false;
}

float Fling::Step(double nowMs)
{
    if (!m_active)
        return 0.0f;
    const double elapsedMs = std::max(0.0, nowMs - m_startMs);
    const float travel = TravelAt(elapsedMs);
    const float delta = travel - m_travelled;
    m_travelled = travel;
    if (std::fabs(VelocityAt(nowMs)) < m_settings.stopVelocity)
        m_active = false;
    return delta;
}

float Fling::VelocityAt(double nowMs) const
{
    if (!m_active)
        return 0.0f;
    const double elapsedMs = std::max(0.0, nowMs - m_startMs);
    return m_startVelocity * static_cast<float>(std::exp(-elapsedMs / m_settings.decayMs));
}

float Fling::TravelAt(double elapsedMs) const
{
    // v(t) = v0 e^(-t/T), so the travel is its integral v0 T (1 - e^(-t/T)): exact whatever the frame rate.
    const double decay = m_settings.decayMs;
    return static_cast<float>(static_cast<double>(m_startVelocity) * decay * (1.0 - std::exp(-elapsedMs / decay)));
}
} // namespace Core::Input::Touch
