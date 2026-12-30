#pragma once

#include <algorithm>

// Where a drop-down list of the touch options window opens, inside the area its rows scroll in.
namespace UI::Options
{
// A stretch of the screen from top to bottom, in px.
struct VerticalSpan
{
    float top = 0.f;
    float bottom = 0.f;
};

struct DropdownPlacement
{
    bool upwards = false;
    float height = 0.f;
};

// Under its control when the whole list fits there, else over it when it fits there, else on the side with more room,
// as tall as that room: the list scrolls to its last option.
[[nodiscard]] inline DropdownPlacement PlaceDropdown(VerticalSpan view, VerticalSpan control, float listHeight)
{
    const float below = std::max(view.bottom - control.bottom, 0.f);
    const float above = std::max(control.top - view.top, 0.f);
    const bool upwards = listHeight > below && above > below;
    return {upwards, std::min(listHeight, upwards ? above : below)};
}
} // namespace UI::Options
