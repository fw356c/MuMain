#pragma once

#include <algorithm>

// A theme's data-fit="contain" slot (UI::Placement): the theme sizes the slot, and the window is drawn at the
// largest scale at which its panel fits in it whole.
namespace UI::Placement
{
// The scale at which a `width` x `height` panel fits in a `roomWidth` x `roomHeight` slot; 0 when either has no
// size.
[[nodiscard]] inline float ContainScale(float roomWidth, float roomHeight, float width, float height)
{
    if (roomWidth <= 0.f || roomHeight <= 0.f || width <= 0.f || height <= 0.f)
        return 0.f;
    return std::min(roomWidth / width, roomHeight / height);
}
} // namespace UI::Placement
