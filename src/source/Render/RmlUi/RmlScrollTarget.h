#pragma once

#include "Core/Input/TouchScrollAxis.h"

namespace Rml
{
class Element;
}

namespace Render::RmlUi
{
// A list that shows a window of its rows instead of a box that scrolls (C++ keeps which rows show)
// carries this attribute; a finger dragging over it sends it TouchRowsEvent with the parameter
// TouchRowsParameter, the rows to scroll (positive: further down the list). Whoever keeps the rows
// stops the event's propagation when it scrolled, so a drag or glide at the list's end stops.
inline constexpr const char* TouchRowsAttribute = "data-touch-rows";
inline constexpr const char* TouchRowsEvent = "touchrows";
inline constexpr const char* TouchRowsParameter = "rows";

// What a finger's drag along an axis scrolls: a box whose content overflows, or a list of rows.
struct ScrollTarget
{
    Rml::Element* element = nullptr;
    bool rows = false;
};

// The axes along which a finger dragging on `element` scrolls the list or box it is in: those of its
// ancestors (or itself) whose content overflows and scrolls, or that are lists of rows, up to the
// first that takes the drag itself (a scroll bar, a slider, a text field, anything with RCSS
// `drag`). None for null.
[[nodiscard]] Core::Input::Touch::ScrollAxes ScrollableAxes(Rml::Element* element);

// The innermost of those that scrolls along `axis`, so a list inside a list scrolls first and a
// strip that scrolls sideways leaves an up and down drag to the list it is in. Null for none.
[[nodiscard]] ScrollTarget FindScrollTarget(Rml::Element* element, Core::Input::Touch::ScrollAxis axis);
} // namespace Render::RmlUi
