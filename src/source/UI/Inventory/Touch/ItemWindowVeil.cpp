#include "stdafx.h"
#include "UI/Inventory/Touch/ItemWindowVeil.h"

#include "Core/Input/TouchInput.h"
#include "UI/Placement/WindowPlacement.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>

namespace UI::Inventory::Touch
{
void ItemWindowVeil::Sync(bool inWorld)
{
    const bool shown = inWorld && Core::Input::Touch::IsEnabled() && UI::Placement::AnyContainSlotOpen();
    if (shown)
        m_view.Ensure();
    // Without taking the focus: a field the player types in (the vault's zen) keeps it.
    UI::RmlBridge::SyncDocumentVisibilityBehind(m_view.Document(), shown);
}

bool ItemWindowVeil::IsPointerOnVeil() const
{
    Rml::ElementDocument* document = m_view.Document();
    if (document == nullptr || !document->IsVisible())
        return false;
    // The item windows' grids take no pointer events (their clicks are native), so the veil is under the pointer
    // there too: the windows' own boxes tell them apart.
    const Rml::Element* hovered = document->GetContext()->GetHoverElement();
    return hovered != nullptr && hovered->GetOwnerDocument() == document &&
           !UI::Placement::ContainSlotAt(g_fWindowMouseX, g_fWindowMouseY);
}

void ItemWindowVeil::Release()
{
    m_view.Release();
}
} // namespace UI::Inventory::Touch
