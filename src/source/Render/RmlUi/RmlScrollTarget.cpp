#include "stdafx.h"
#include "Render/RmlUi/RmlScrollTarget.h"

#include <RmlUi/Core/ComputedValues.h>
#include <RmlUi/Core/Element.h>

#include <array>
#include <string_view>

namespace Render::RmlUi
{
namespace
{
using Core::Input::Touch::ScrollAxes;
using Core::Input::Touch::ScrollAxis;

// Content longer than its box by less than this many pixels does not count as scrolling.
constexpr float MinimumOverflowPx = 1.0f;

// The parts of a scroll bar or slider: a drag on them moves the bar.
constexpr std::array<std::string_view, 6> BarTags = {"scrollbarvertical", "scrollbarhorizontal", "slidertrack",
                                                     "sliderbar",         "sliderarrowdec",      "sliderarrowinc"};

bool TakesDragItself(const Rml::Element& element)
{
    const Rml::String& tag = element.GetTagName();
    for (std::string_view barTag : BarTags)
    {
        if (tag == barTag)
            return true;
    }
    if (tag == "input" || tag == "textarea")
        return true;
    // `drag: block` (every control, base.rcss) only keeps a press from dragging the window around it:
    // a drag that starts on a list's row still scrolls the list.
    const Rml::Style::Drag drag = element.GetComputedValues().drag();
    return drag != Rml::Style::Drag::None && drag != Rml::Style::Drag::Block;
}

bool IsScrollingOverflow(Rml::Style::Overflow overflow)
{
    return overflow == Rml::Style::Overflow::Auto || overflow == Rml::Style::Overflow::Scroll;
}

bool ScrollsAlong(Rml::Element& element, ScrollAxis axis)
{
    const Rml::ComputedValues& values = element.GetComputedValues();
    if (axis == ScrollAxis::Vertical)
        return IsScrollingOverflow(values.overflow_y()) &&
               element.GetScrollHeight() > element.GetClientHeight() + MinimumOverflowPx;
    return IsScrollingOverflow(values.overflow_x()) &&
           element.GetScrollWidth() > element.GetClientWidth() + MinimumOverflowPx;
}

bool IsRowList(const Rml::Element& element)
{
    return element.HasAttribute(TouchRowsAttribute);
}
} // namespace

ScrollAxes ScrollableAxes(Rml::Element* element)
{
    ScrollAxes axes;
    for (; element != nullptr; element = element->GetParentNode())
    {
        if (TakesDragItself(*element))
            break;
        axes.vertical = axes.vertical || IsRowList(*element) || ScrollsAlong(*element, ScrollAxis::Vertical);
        axes.horizontal = axes.horizontal || ScrollsAlong(*element, ScrollAxis::Horizontal);
    }
    return axes;
}

ScrollTarget FindScrollTarget(Rml::Element* element, ScrollAxis axis)
{
    for (; element != nullptr; element = element->GetParentNode())
    {
        if (TakesDragItself(*element))
            break;
        if (ScrollsAlong(*element, axis))
            return {element, false};
        if (axis == ScrollAxis::Vertical && IsRowList(*element))
            return {element, true};
    }
    return {};
}
} // namespace Render::RmlUi
