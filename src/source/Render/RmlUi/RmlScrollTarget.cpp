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
// Content taller than its box by less than this many pixels does not count as scrolling.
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
    return element.GetComputedValues().drag() != Rml::Style::Drag::None;
}

bool ScrollsVertically(Rml::Element& element)
{
    const Rml::Style::Overflow overflow = element.GetComputedValues().overflow_y();
    if (overflow != Rml::Style::Overflow::Auto && overflow != Rml::Style::Overflow::Scroll)
        return false;
    return element.GetScrollHeight() > element.GetClientHeight() + MinimumOverflowPx;
}
} // namespace

bool IsInScrollableArea(Rml::Element* element)
{
    for (; element != nullptr; element = element->GetParentNode())
    {
        if (TakesDragItself(*element))
            return false;
        if (ScrollsVertically(*element))
            return true;
    }
    return false;
}
} // namespace Render::RmlUi
