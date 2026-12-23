#pragma once

#include <RmlUi/Core/Types.h>

namespace Rml
{
class Context;
class Element;
} // namespace Rml

namespace Render::RmlUi
{
// Whether a tap on `element` does something: a button, a text field or a list, or anything the
// markup gives a click (data-event-click and its kin).
[[nodiscard]] bool TakesTap(const Rml::Element& element);

// A finger landed at `at` (window coordinates) on a window, but on nothing that takes a tap there:
// the space beside a small close mark or between a window's buttons. Sets `target` to a point well
// inside the nearest element of that same window that takes a tap, if one lies within `radius`
// window units, and returns true; false when the finger is on one already, on no window, or none is
// near. A touch screen's finger then hits a button the art draws smaller than a fingertip.
[[nodiscard]] bool FindTapTarget(Rml::Context& context, Rml::Vector2f at, float radius, Rml::Vector2f& target);
} // namespace Render::RmlUi
