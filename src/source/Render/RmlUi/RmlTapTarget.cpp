#include "stdafx.h"
#include "Render/RmlUi/RmlTapTarget.h"

#include "UI/RmlBridge/RmlElementBox.h"

#include <RmlUi/Core/ComputedValues.h>
#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace Render::RmlUi
{
namespace
{
constexpr std::array<std::string_view, 4> TapTags = {"button", "input", "textarea", "select"};
constexpr std::array<std::string_view, 3> TapEvents = {"data-event-click", "data-event-mousedown",
                                                       "data-event-mouseup"};
// How far inside the target the pointer goes, in window units: off its very edge, where rounding the
// pointer to whole pixels could miss it.
constexpr float TargetInset = 3.0f;
// An item grid or an equipment slot: the game itself takes its taps (a cell to drop an item on).
constexpr const char* NativeTargetClass = "native-anchor";

struct Candidate
{
    float distance = 0.0f;
    Rml::Vector2f point;
};

bool TakesTapOrIsInOne(const Rml::Element* element)
{
    for (; element != nullptr; element = element->GetParentNode())
    {
        if (TakesTap(*element) || element->IsClassSet(NativeTargetClass))
            return true;
    }
    return false;
}

bool Contains(Rml::Vector2f offset, Rml::Vector2f size, Rml::Vector2f at)
{
    return at.x >= offset.x && at.x < offset.x + size.x && at.y >= offset.y && at.y < offset.y + size.y;
}

// An item grid or an equipment slot of a shown window is at `at`. They take no pointer events (the game hit-tests
// them itself), so the element under the pointer there is their window's panel or a document behind it.
bool IsOnNativeTarget(Rml::Element& element, Rml::Vector2f at)
{
    if (!element.IsVisible())
        return false;
    if (element.IsClassSet(NativeTargetClass))
    {
        Rml::Vector2f offset;
        Rml::Vector2f size;
        return UI::RmlBridge::DrawnBox(element, Rml::BoxArea::Border, offset, size) && Contains(offset, size, at);
    }
    for (int i = 0; i < element.GetNumChildren(); ++i)
    {
        if (Rml::Element* child = element.GetChild(i); child != nullptr && IsOnNativeTarget(*child, at))
            return true;
    }
    return false;
}

bool IsOnNativeTarget(Rml::Context& context, Rml::Vector2f at)
{
    for (int i = 0; i < context.GetNumDocuments(); ++i)
    {
        if (Rml::ElementDocument* document = context.GetDocument(i);
            document != nullptr && IsOnNativeTarget(*document, at))
            return true;
    }
    return false;
}

float Clamp(float value, float low, float high)
{
    return std::min(std::max(value, low), high);
}

// The point of `element`'s drawn box nearest `at`, kept TargetInset inside it, and its distance from `at`.
bool NearestPointOf(Rml::Element& element, Rml::Vector2f at, Candidate& candidate)
{
    Rml::Vector2f offset;
    Rml::Vector2f size;
    if (!UI::RmlBridge::DrawnBox(element, Rml::BoxArea::Border, offset, size))
        return false;
    const float insetX = std::min(TargetInset, size.x / 2.0f);
    const float insetY = std::min(TargetInset, size.y / 2.0f);
    candidate.point = {Clamp(at.x, offset.x + insetX, offset.x + size.x - insetX),
                       Clamp(at.y, offset.y + insetY, offset.y + size.y - insetY)};
    const float outsideX = std::max({offset.x - at.x, 0.0f, at.x - (offset.x + size.x)});
    const float outsideY = std::max({offset.y - at.y, 0.0f, at.y - (offset.y + size.y)});
    candidate.distance = std::hypot(outsideX, outsideY);
    return true;
}

// The pointer at `point` would hover `element` (nothing drawn over it there takes the tap instead).
bool HitsElement(Rml::Context& context, Rml::Element& element, Rml::Vector2f point)
{
    for (Rml::Element* hit = context.GetElementAtPoint(point); hit != nullptr; hit = hit->GetParentNode())
    {
        if (hit == &element)
            return true;
    }
    return false;
}

void FindNearest(Rml::Context& context, Rml::Element& element, Rml::Vector2f at, float radius, Candidate& best,
                 bool& found)
{
    if (!element.IsVisible())
        return;
    if (TakesTap(element) && element.GetComputedValues().pointer_events() != Rml::Style::PointerEvents::None)
    {
        Candidate candidate;
        if (NearestPointOf(element, at, candidate) && candidate.distance <= radius &&
            (!found || candidate.distance < best.distance) && HitsElement(context, element, candidate.point))
        {
            best = candidate;
            found = true;
        }
        // What lies inside a button is part of it.
        return;
    }
    for (int i = 0; i < element.GetNumChildren(); ++i)
    {
        if (Rml::Element* child = element.GetChild(i))
            FindNearest(context, *child, at, radius, best, found);
    }
}
} // namespace

bool TakesTap(const Rml::Element& element)
{
    const Rml::String& tag = element.GetTagName();
    for (std::string_view tapTag : TapTags)
    {
        if (tag == tapTag)
            return true;
    }
    for (std::string_view event : TapEvents)
    {
        if (element.HasAttribute(Rml::String(event)))
            return true;
    }
    return false;
}

bool FindTapTarget(Rml::Context& context, Rml::Vector2f at, float radius, Rml::Vector2f& target)
{
    Rml::Element* under = context.GetElementAtPoint(at);
    if (under == nullptr || TakesTapOrIsInOne(under))
        return false;
    Rml::ElementDocument* document = under->GetOwnerDocument();
    if (document == nullptr || under == document || IsOnNativeTarget(context, at))
        return false;

    Candidate best;
    bool found = false;
    FindNearest(context, *document, at, radius, best, found);
    if (!found)
        return false;
    target = best.point;
    return true;
}
} // namespace Render::RmlUi
