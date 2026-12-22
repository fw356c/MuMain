#pragma once

#include "Core/Input/TouchRowAccumulator.h"
#include "Core/Input/TouchScrollAxis.h"

#include <RmlUi/Core/ObserverPtr.h>
#include <RmlUi/Core/Types.h>

namespace Rml
{
class Element;
}

namespace Render::RmlUi
{
// Moves the list or box a finger drags (and the glide after it) with the finger, pixel for pixel
// on the screen, whatever the panel's scale: the box's scroll position, or a list of rows by whole
// rows (RmlScrollTarget.h). The touch controls drive it through RmlUiRuntime.
class TouchScroller
{
public:
    // Starts moving the innermost list or box at `hover` that scrolls along `axis`; `at` is where the
    // finger landed, in context coordinates. False when there is none.
    bool Begin(Rml::Element* hover, Rml::Vector2f at, Core::Input::Touch::ScrollAxis axis);
    // Moves it by `distance` window units (positive: down or right, with the finger) and returns how
    // far it moved, in window units: less at its end, nothing once it is gone.
    float ScrollBy(float distance);
    void End();

private:
    float ScrollBoxBy(Rml::Element& box, float distance);
    float ScrollRowsBy(Rml::Element& list, float distance);

    Rml::ObserverPtr<Rml::Element> m_target;
    Core::Input::Touch::ScrollAxis m_axis = Core::Input::Touch::ScrollAxis::Vertical;
    bool m_rows = false;
    // The element's own pixels per window unit along the axis: a scaled panel lays out unscaled.
    float m_scale = 1.0f;
    // The scroll position with the fraction of a pixel the element rounds away.
    float m_position = 0.0f;
    Core::Input::Touch::RowAccumulator m_rowCarry;
};
} // namespace Render::RmlUi
