#include "stdafx.h"
#include "Render/RmlUi/RmlTouchScroller.h"

#include "Render/RmlUi/RmlScrollTarget.h"

#include <RmlUi/Core/Element.h>

#include <algorithm>
#include <cmath>

namespace Render::RmlUi
{
namespace
{
using Core::Input::Touch::ScrollAxis;

// How far apart the two points are that measure a panel's scale.
constexpr float ScaleProbeUnits = 100.0f;
// Scales outside this range are taken for a failed measurement.
constexpr float MinimumScale = 0.05f;
constexpr float MaximumScale = 20.0f;

// The element's own pixels per window unit along the axis at `at`, through its transforms.
float ElementScaleAt(Rml::Element& element, Rml::Vector2f at, ScrollAxis axis)
{
    Rml::Vector2f origin = at;
    Rml::Vector2f probe = at;
    if (axis == ScrollAxis::Vertical)
        probe.y += ScaleProbeUnits;
    else
        probe.x += ScaleProbeUnits;
    if (!element.Project(origin) || !element.Project(probe))
        return 1.0f;
    const float scale = (probe - origin).Magnitude() / ScaleProbeUnits;
    return scale >= MinimumScale && scale <= MaximumScale ? scale : 1.0f;
}

float ScrollPosition(Rml::Element& box, ScrollAxis axis)
{
    return axis == ScrollAxis::Vertical ? box.GetScrollTop() : box.GetScrollLeft();
}

float ScrollRange(Rml::Element& box, ScrollAxis axis)
{
    const float range = axis == ScrollAxis::Vertical ? box.GetScrollHeight() - box.GetClientHeight()
                                                     : box.GetScrollWidth() - box.GetClientWidth();
    return std::max(0.0f, range);
}

// The distance from one row to the next: the second row's top less the first's, or the first row's
// height in a list of one.
float RowPitch(Rml::Element& list)
{
    Rml::Element* first = list.GetFirstChild();
    if (first == nullptr)
        return 0.0f;
    Rml::Element* second = first->GetNextSibling();
    if (second != nullptr)
    {
        const float pitch = second->GetOffsetTop() - first->GetOffsetTop();
        if (pitch > 0.0f)
            return pitch;
    }
    return first->GetOffsetHeight();
}
} // namespace

bool TouchScroller::Begin(Rml::Element* hover, Rml::Vector2f at, ScrollAxis axis)
{
    End();
    const ScrollTarget target = FindScrollTarget(hover, axis);
    if (target.element == nullptr)
        return false;
    m_target = target.element->GetObserverPtr();
    m_axis = axis;
    m_rows = target.rows;
    m_scale = ElementScaleAt(*target.element, at, axis);
    m_position = m_rows ? 0.0f : ScrollPosition(*target.element, axis);
    m_rowCarry.Reset();
    return true;
}

float TouchScroller::ScrollBy(float distance)
{
    Rml::Element* target = m_target.get();
    if (target == nullptr || distance == 0.0f)
        return 0.0f;
    return m_rows ? ScrollRowsBy(*target, distance) : ScrollBoxBy(*target, distance);
}

void TouchScroller::End()
{
    m_target.reset();
    m_rowCarry.Reset();
}

float TouchScroller::ScrollBoxBy(Rml::Element& box, float distance)
{
    // The box was scrolled meanwhile (new chat lines, a key): carry on from where it is now. It holds
    // whole pixels, so within one pixel it is where this left it.
    const float current = ScrollPosition(box, m_axis);
    if (std::fabs(current - m_position) >= 1.0f)
        m_position = current;

    // The content follows the finger: a finger moving down shows what is above, a smaller position.
    const float wanted = std::clamp(m_position - distance * m_scale, 0.0f, ScrollRange(box, m_axis));
    const float moved = m_position - wanted;
    m_position = wanted;
    if (m_axis == ScrollAxis::Vertical)
        box.SetScrollTop(wanted);
    else
        box.SetScrollLeft(wanted);
    return moved / m_scale;
}

float TouchScroller::ScrollRowsBy(Rml::Element& list, float distance)
{
    // A finger moving up brings the rows further down into view.
    const int rows = -m_rowCarry.Add(distance * m_scale, RowPitch(list));
    if (rows == 0)
        return distance;

    Rml::Dictionary parameters;
    parameters[TouchRowsParameter] = rows;
    const bool scrolled = !list.DispatchEvent(TouchRowsEvent, parameters);
    if (scrolled)
        return distance;
    // At the list's end: nothing more to carry that way.
    m_rowCarry.Reset();
    return 0.0f;
}
} // namespace Render::RmlUi
