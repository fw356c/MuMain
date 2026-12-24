// Where the touch item popover stands across the screen (ItemPopover.h): beside the windows it must leave in view,
// never over them while there is room on a side.
#pragma once

namespace UI::Inventory::Touch
{
// A stretch of the screen across, in px of the window.
struct Span
{
    float left = 0.f;
    float right = 0.f;
};

struct PopoverRoom
{
    float screenWidth = 0.f;
    // Between the windows and the popover, and the popover's least distance from the screen's edges.
    float gap = 0.f;
    float margin = 0.f;
};

// The left edge of a popover `width` wide beside `keep` (the windows or the grid it must not cover): on the side
// `preferLeft` names when it fits there, else on the other side when it fits there, else on the preferred side
// anyway (the caller keeps it on the screen).
[[nodiscard]] float PopoverLeftBeside(Span keep, float width, bool preferLeft, const PopoverRoom& room);
} // namespace UI::Inventory::Touch
