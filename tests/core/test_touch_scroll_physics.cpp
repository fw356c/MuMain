// The pieces of a touch scroll that are plain arithmetic (Core/Input/TouchScrollAxis.h,
// TouchVelocityTracker.h, TouchFling.h, TouchRowAccumulator.h): which axis a drag locks to, how fast
// a finger lifted, how a list glides on after a flick, and how travel turns into whole rows.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "touch_scroll_physics"

#include "doctest.h"

#include "Core/Input/TouchFling.h"
#include "Core/Input/TouchRowAccumulator.h"
#include "Core/Input/TouchScrollAxis.h"
#include "Core/Input/TouchVelocityTracker.h"

#include <cmath>

using namespace Core::Input::Touch;

namespace
{
constexpr ScrollAxes VerticalOnly{true, false};
constexpr ScrollAxes HorizontalOnly{false, true};
constexpr ScrollAxes BothAxes{true, true};
constexpr double FrameMs = 16.0;
} // namespace

TEST_CASE("A drag locks to the axis its content scrolls along")
{
    CHECK(LockScrollAxis(3.0f, 20.0f, VerticalOnly) == ScrollAxis::Vertical);
    CHECK(LockScrollAxis(-20.0f, 2.0f, HorizontalOnly) == ScrollAxis::Horizontal);
    CHECK_FALSE(LockScrollAxis(10.0f, 10.0f, ScrollAxes{}).has_value());
}

TEST_CASE("A drag clearly along the other axis scrolls nothing")
{
    CHECK_FALSE(LockScrollAxis(40.0f, 5.0f, VerticalOnly).has_value());
    CHECK_FALSE(LockScrollAxis(5.0f, -40.0f, HorizontalOnly).has_value());
    // Slanted, but not clearly sideways: it still scrolls.
    CHECK(LockScrollAxis(18.0f, 15.0f, VerticalOnly) == ScrollAxis::Vertical);
}

TEST_CASE("Over content that scrolls both ways the dominant axis wins")
{
    CHECK(LockScrollAxis(5.0f, -30.0f, BothAxes) == ScrollAxis::Vertical);
    CHECK(LockScrollAxis(30.0f, 5.0f, BothAxes) == ScrollAxis::Horizontal);
    CHECK(AlongAxis(3.0f, 7.0f, ScrollAxis::Vertical) == 7.0f);
    CHECK(AlongAxis(3.0f, 7.0f, ScrollAxis::Horizontal) == 3.0f);
}

TEST_CASE("A steady movement gives its speed")
{
    VelocityTracker tracker;
    for (int step = 0; step <= 6; ++step)
        tracker.Add(step * 8.0, 100.0f - 16.0f * static_cast<float>(step));
    CHECK(tracker.VelocityAt(48.0) == doctest::Approx(-2.0f));
}

TEST_CASE("Only the last moments of a movement count for its speed")
{
    VelocityTracker tracker;
    // Slow for a long while, then fast just before lifting.
    for (int step = 0; step < 20; ++step)
        tracker.Add(step * 10.0, static_cast<float>(step));
    for (int step = 1; step <= 4; ++step)
        tracker.Add(190.0 + step * 10.0, 19.0f + 20.0f * static_cast<float>(step));
    // Two units a millisecond at the end: the speed is mostly that, where a plain fit over the last
    // 100 ms gives under half of it.
    CHECK(tracker.VelocityAt(230.0) > 1.2f);
}

TEST_CASE("A finger that rested before lifting has no speed")
{
    VelocityTracker tracker;
    tracker.Add(0.0, 0.0f);
    tracker.Add(8.0, 20.0f);
    tracker.Add(16.0, 40.0f);
    CHECK(tracker.VelocityAt(16.0) > 0.0f);
    CHECK(tracker.VelocityAt(200.0) == 0.0f);
    tracker.Reset();
    CHECK(tracker.VelocityAt(16.0) == 0.0f);
}

TEST_CASE("A slow lift does not fling")
{
    Fling fling;
    const FlingSettings settings;
    CHECK_FALSE(fling.Start(settings.minimumVelocity / 2.0f, 0.0, settings));
    CHECK_FALSE(fling.IsActive());
    CHECK(fling.Step(FrameMs) == 0.0f);
}

TEST_CASE("A fling travels its speed times the friction's time and ends")
{
    Fling fling;
    const FlingSettings settings;
    REQUIRE(fling.Start(-2.0f, 0.0, settings));
    float travelled = 0.0f;
    float lastStep = 0.0f;
    float firstStep = 0.0f;
    double now = 0.0;
    while (fling.IsActive() && now < 10000.0)
    {
        now += FrameMs;
        lastStep = fling.Step(now);
        if (firstStep == 0.0f)
            firstStep = lastStep;
        travelled += lastStep;
    }
    CHECK_FALSE(fling.IsActive());
    CHECK(firstStep < 0.0f);
    CHECK(std::fabs(lastStep) < std::fabs(firstStep));
    const float expected = -2.0f * static_cast<float>(settings.decayMs);
    CHECK(travelled < 0.0f);
    CHECK(std::fabs(travelled - expected) < std::fabs(expected) * 0.02f);
}

TEST_CASE("A fling travels the same whatever the frame rate")
{
    const FlingSettings settings;
    Fling fast;
    Fling slow;
    REQUIRE(fast.Start(1.5f, 0.0, settings));
    REQUIRE(slow.Start(1.5f, 0.0, settings));
    float fastTravel = 0.0f;
    for (double now = 8.0; now <= 400.0; now += 8.0)
        fastTravel += fast.Step(now);
    float slowTravel = 0.0f;
    for (double now = 40.0; now <= 400.0; now += 40.0)
        slowTravel += slow.Step(now);
    CHECK(fastTravel == doctest::Approx(slowTravel).epsilon(0.001));
}

TEST_CASE("A hard flick starts no faster than the maximum")
{
    Fling fling;
    const FlingSettings settings;
    REQUIRE(fling.Start(settings.maximumVelocity * 10.0f, 0.0, settings));
    CHECK(fling.VelocityAt(0.0) == doctest::Approx(settings.maximumVelocity));
    fling.Stop();
    CHECK(fling.VelocityAt(0.0) == 0.0f);
}

TEST_CASE("Travel turns into whole rows and keeps the rest of a row")
{
    RowAccumulator rows;
    CHECK(rows.Add(10.0f, 24.0f) == 0);
    CHECK(rows.Add(10.0f, 24.0f) == 0);
    CHECK(rows.Add(10.0f, 24.0f) == 1);
    CHECK(rows.Carry() == doctest::Approx(6.0f));
    CHECK(rows.Add(-60.0f, 24.0f) == -2);
    CHECK(rows.Carry() == doctest::Approx(-6.0f));
    rows.Reset();
    CHECK(rows.Carry() == 0.0f);
    CHECK(rows.Add(100.0f, 0.0f) == 0);
}
