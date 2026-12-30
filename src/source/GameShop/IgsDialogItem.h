#pragma once

#include "Core/Platform/WinCompat.h"

namespace Rml
{
class ElementDocument;
}
namespace UI::Items
{
class ItemCameraTarget;
}

// The live 3D item of the cash shop's purchase dialogs (CMsgBoxIGSBuyPackageItem, CMsgBoxIGSBuySelectItem), drawn into
// #igs_item at the theme's #igs_item_box.
namespace GameShop
{
// Once a frame, before the drawing: the target's place and, with the touch controls on, the item's size in its box.
void SyncDialogItem(UI::Items::ItemCameraTarget& target, Rml::ElementDocument* document, DWORD itemCode);
// The target's drawer, in window pixels.
void RenderDialogItem(Rml::ElementDocument* document, DWORD itemCode, int itemLevel);
} // namespace GameShop
