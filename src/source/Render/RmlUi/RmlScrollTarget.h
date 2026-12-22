#pragma once

namespace Rml
{
class Element;
}

namespace Render::RmlUi
{
// Whether a finger dragging on `element` should scroll the list or box it is in: one of its ancestors
// (or itself) has content that overflows and scrolls, and nothing on the way takes the drag itself (a
// scroll bar, a slider, a text field, anything with RCSS `drag`). False for null.
[[nodiscard]] bool IsInScrollableArea(Rml::Element* element);
} // namespace Render::RmlUi
