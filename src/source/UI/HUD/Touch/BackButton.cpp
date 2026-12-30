#include "stdafx.h"
#include "UI/HUD/Touch/BackButton.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

namespace UI::Touch
{
namespace
{
bool CoversScreen(Rml::Element& element, const Rml::Context& context)
{
    const Rml::Vector2f size = element.GetBox().GetSize(Rml::BoxArea::Border);
    const Rml::Vector2i screen = context.GetDimensions();
    return size.x >= static_cast<float>(screen.x) && size.y >= static_cast<float>(screen.y);
}
} // namespace

bool IsPressedThroughBackdrop(Rml::Element& button, Rml::Vector2f point)
{
    if (!button.IsVisible(true) || !button.IsPointWithinElement(point))
        return false;
    Rml::Context& context = *button.GetContext();
    Rml::Element* top = context.GetElementAtPoint(point);
    // Under a modal document the context finds only that document's elements.
    if (top == nullptr || top == context.GetRootElement())
        return true;
    return top->GetOwnerDocument() != button.GetOwnerDocument() && CoversScreen(*top, context);
}
} // namespace UI::Touch
