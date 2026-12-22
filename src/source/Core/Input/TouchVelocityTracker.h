// How fast a finger moved along one axis at the moment it lifted, from its last positions: the speed
// a fling starts with. Free of SDL so it can be unit-tested.
#pragma once

#include <array>
#include <cstddef>

namespace Core::Input::Touch
{
class VelocityTracker
{
public:
    void Reset();
    // A position of the finger (window units) at a time (milliseconds), in time order.
    void Add(double timeMs, float position);
    // Units per millisecond at `nowMs`, the slope of the positions of the last moments of the
    // movement; zero when the finger rested before `nowMs` or there is too little to measure.
    [[nodiscard]] float VelocityAt(double nowMs) const;

private:
    struct Sample
    {
        double timeMs = 0.0;
        float position = 0.0f;
    };

    static constexpr std::size_t Capacity = 16;

    std::array<Sample, Capacity> m_samples{};
    std::size_t m_count = 0;
    // Where the next sample goes; the samples are a ring.
    std::size_t m_next = 0;
};
} // namespace Core::Input::Touch
