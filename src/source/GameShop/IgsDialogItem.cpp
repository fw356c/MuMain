#include "stdafx.h"
#include "GameShop/IgsDialogItem.h"

#include "Core/Input/TouchInput.h"
#include "Engine/Object/ZzzInventory.h"
#include "UI/Inventory/ItemCameraTarget.h"
#include "UI/Inventory/ItemModelScale.h"
#include "UI/RmlBridge/RmlElementBox.h"

#include <RmlUi/Core/ElementDocument.h>

namespace GameShop
{
namespace
{
constexpr DWORD NoItem = 65535;
// On a phone: how much of the box an item takes at most, and the most its cells grow, in the original's cells there.
constexpr float TouchBoxShare = 0.85f;
constexpr float TouchLargestCell = 2.f;

bool ItemBox(Rml::ElementDocument* document, Rml::Vector2f& offset, Rml::Vector2f& size)
{
    Rml::Element* box = document != nullptr ? document->GetElementById("igs_item_box") : nullptr;
    return box != nullptr && UI::RmlBridge::DrawnBox(*box, Rml::BoxArea::Border, offset, size);
}

UI::Items::ItemSlot TouchSlot(const Rml::Vector2f& size, DWORD itemCode)
{
    const ITEM_ATTRIBUTE& attribute = ItemAttribute[itemCode];
    const float originalPitch =
        UI::Items::ReferenceCellPitch * static_cast<float>(WindowHeight) / UI::Items::ReferenceScreenHeight;
    UI::Items::ItemSlot slot =
        UI::Items::CentreItemInBox(size.x * TouchBoxShare, size.y * TouchBoxShare, attribute.Width, attribute.Height,
                                   originalPitch * TouchLargestCell);
    slot.left += size.x * (1.f - TouchBoxShare) / 2.f;
    slot.top += size.y * (1.f - TouchBoxShare) / 2.f;
    return slot;
}
} // namespace

void SyncDialogItem(UI::Items::ItemCameraTarget& target, Rml::ElementDocument* document, DWORD itemCode)
{
    Rml::Vector2f offset;
    Rml::Vector2f size;
    if (Core::Input::Touch::IsEnabled() && itemCode < MAX_ITEM && ItemBox(document, offset, size))
        target.SetTouchCellPitch(TouchSlot(size, itemCode).pitch);
    target.Sync(document != nullptr ? document->GetElementById("igs_item") : nullptr, true);
}

void RenderDialogItem(Rml::ElementDocument* document, DWORD itemCode, int itemLevel)
{
    Rml::Vector2f offset;
    Rml::Vector2f size;
    if (itemCode == NoItem || !ItemBox(document, offset, size))
        return;
    if (Core::Input::Touch::IsEnabled() && itemCode < MAX_ITEM)
    {
        const UI::Items::ItemSlot slot = TouchSlot(size, itemCode);
        offset += Rml::Vector2f(slot.left, slot.top);
        size = {slot.width, slot.height};
    }
    RenderItem3D(offset.x, offset.y, size.x, size.y, itemCode, itemLevel, 0, 0, true);
}
} // namespace GameShop
