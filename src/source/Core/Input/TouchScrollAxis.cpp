#include "Core/Input/TouchScrollAxis.h"

#include <cmath>

namespace Core::Input::Touch
{
namespace
{
// How much longer the other axis' travel must be before a drag over content that scrolls along one
// axis only stops scrolling it: about 56 degrees off the scrolling axis.
constexpr float OffAxisDominance = 1.5f;
} // namespace

std::optional<ScrollAxis> LockScrollAxis(float dx, float dy, ScrollAxes available)
{
    const float alongX = std::fabs(dx);
    const float alongY = std::fabs(dy);
    if (available.vertical && available.horizontal)
        return alongY >= alongX ? ScrollAxis::Vertical : ScrollAxis::Horizontal;
    if (available.vertical)
    {
        if (alongX > alongY * OffAxisDominance)
            return std::nullopt;
        return ScrollAxis::Vertical;
    }
    if (available.horizontal)
    {
        if (alongY > alongX * OffAxisDominance)
            return std::nullopt;
        return ScrollAxis::Horizontal;
    }
    return std::nullopt;
}

float AlongAxis(float dx, float dy, ScrollAxis axis)
{
    return axis == ScrollAxis::Vertical ? dy : dx;
}
} // namespace Core::Input::Touch
