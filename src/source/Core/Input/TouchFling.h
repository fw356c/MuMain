// The glide of a list after a finger flicked it and lifted: it goes on at the finger's speed and
// slows down with exponential friction, as a phone's lists do (Android's OverScroller, iOS' scroll
// views). Free of SDL and of the UI so it can be unit-tested; TouchGestures.cpp runs it per frame.
#pragma once

namespace Core::Input::Touch
{
// Speeds are window units per millisecond, times milliseconds. TouchInput.cpp scales the speeds to
// the window, as it does the gesture distances.
struct FlingSettings
{
    // A finger lifted slower than this only stops the list.
    float minimumVelocity = 0.12f;
    // The fastest a fling starts, however hard the flick.
    float maximumVelocity = 6.0f;
    // The glide ends once it is this slow (well under a unit a frame).
    float stopVelocity = 0.015f;
    // The friction's time constant: the speed falls to about a third in this time, and a fling
    // travels its starting speed times this in all.
    double decayMs = 400.0;
};

class Fling
{
public:
    // Starts gliding at `velocity` (signed, units per millisecond); false, and nothing glides, when
    // it is slower than the settings' minimum.
    bool Start(float velocity, double nowMs, const FlingSettings& settings);
    void Stop();
    [[nodiscard]] bool IsActive() const
    {
        return m_active;
    }
    // The distance travelled since the last step (or the start), signed as the velocity. Ends the
    // glide once it slowed below the settings' stop speed.
    [[nodiscard]] float Step(double nowMs);
    // The speed now, signed; zero once it ended.
    [[nodiscard]] float VelocityAt(double nowMs) const;

private:
    [[nodiscard]] float TravelAt(double elapsedMs) const;

    FlingSettings m_settings;
    float m_startVelocity = 0.0f;
    double m_startMs = 0.0;
    float m_travelled = 0.0f;
    bool m_active = false;
};
} // namespace Core::Input::Touch
