// Which way a one-finger drag scrolls: the axes the content under the finger can scroll along, and
// the one a drag locks to once it passed the touch slop. Free of SDL and of the UI so it can be
// unit-tested; TouchGestures.cpp asks it, the UI scrolls the content (docs/touch-controls.md).
#pragma once

#include <cstdint>
#include <optional>

namespace Core::Input::Touch
{
enum class ScrollAxis : std::uint8_t
{
    Vertical,
    Horizontal,
};

// The axes along which some list or box under the pointer scrolls (itself or one it is inside).
struct ScrollAxes
{
    bool vertical = false;
    bool horizontal = false;

    [[nodiscard]] bool Any() const
    {
        return vertical || horizontal;
    }
    [[nodiscard]] bool Has(ScrollAxis axis) const
    {
        return axis == ScrollAxis::Vertical ? vertical : horizontal;
    }
};

// The axis a drag that moved by (dx, dy) scrolls along, or none when it runs along an axis nothing
// there scrolls: the drag then presses and drags what is under it (an item out of a list). With both
// axes available the dominant one wins; with one, the drag scrolls unless it runs clearly along the
// other one, so a slightly slanted swipe still scrolls a list.
[[nodiscard]] std::optional<ScrollAxis> LockScrollAxis(float dx, float dy, ScrollAxes available);

// The component of a movement along an axis.
[[nodiscard]] float AlongAxis(float dx, float dy, ScrollAxis axis);
} // namespace Core::Input::Touch
