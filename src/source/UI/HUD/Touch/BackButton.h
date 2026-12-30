// The touch HUD's back arrow under another document: an item window's veil covers the whole screen, and a modal
// dialog takes the pointer everywhere, so neither lets a finger reach the arrow that should close it.
#pragma once

#include <RmlUi/Core/Types.h>

namespace UI::Touch
{
// Whether a finger at `point` presses `button` although another document has the pointer there: only when nothing but
// a full-screen backdrop, or a modal document that isn't drawn at the point, is over it. A window over the button
// keeps the finger.
[[nodiscard]] bool IsPressedThroughBackdrop(Rml::Element& button, Rml::Vector2f point);
} // namespace UI::Touch
