#include "Core/Input/TouchVelocityTracker.h"

#include <cmath>

namespace Core::Input::Touch
{
namespace
{
// Only the positions of this last stretch of the movement count, as Android's VelocityTracker does.
constexpr double HorizonMs = 100.0;
// Within it, a position this much older weighs a third as much: the speed is the movement's at its
// end, so a slow start does not hold back a quick flick.
constexpr double WeightDecayMs = 20.0;
// A finger that rested this long before lifting flings nothing.
constexpr double RestMs = 40.0;
// The samples must span at least this long to give a speed; a single event's jitter is not one.
constexpr double MinimumSpanMs = 4.0;
} // namespace

void VelocityTracker::Reset()
{
    m_count = 0;
    m_next = 0;
}

void VelocityTracker::Add(double timeMs, float position)
{
    m_samples[m_next] = {timeMs, position};
    m_next = (m_next + 1) % Capacity;
    if (m_count < Capacity)
        ++m_count;
}

float VelocityTracker::VelocityAt(double nowMs) const
{
    if (m_count < 2)
        return 0.0f;
    const Sample& newest = m_samples[(m_next + Capacity - 1) % Capacity];
    if (nowMs - newest.timeMs > RestMs)
        return 0.0f;

    // Weighted least-squares slope of position over time, relative to the newest sample to keep the
    // sums small.
    double sumW = 0.0;
    double sumT = 0.0;
    double sumX = 0.0;
    double sumTT = 0.0;
    double sumTX = 0.0;
    double oldestT = 0.0;
    int used = 0;
    for (std::size_t i = 0; i < m_count; ++i)
    {
        const Sample& sample = m_samples[(m_next + Capacity - 1 - i) % Capacity];
        const double t = sample.timeMs - newest.timeMs;
        if (-t > HorizonMs)
            break;
        const double x = static_cast<double>(sample.position - newest.position);
        const double w = std::exp(t / WeightDecayMs);
        sumW += w;
        sumT += w * t;
        sumX += w * x;
        sumTT += w * t * t;
        sumTX += w * t * x;
        oldestT = t;
        ++used;
    }
    if (used < 2 || -oldestT < MinimumSpanMs)
        return 0.0f;

    const double denominator = sumW * sumTT - sumT * sumT;
    if (denominator <= 0.0)
        return 0.0f;
    return static_cast<float>((sumW * sumTX - sumT * sumX) / denominator);
}
} // namespace Core::Input::Touch
