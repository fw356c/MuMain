#pragma once

#include "UI/Placement/PlacementParticipant.h"

#include <cstdint>
#include <functional>
#include <string_view>

namespace mu::ui::window
{
class CObject;
}

namespace UI::Scaling
{
struct Transform;
}

// Places windows where the active theme's workspace.rml puts their slots. Each theme lays out
// regions and slots in RML/RCSS; this lays the workspace out, reads back each open window's slot
// and places the window's document there.
namespace UI::Placement
{
void RegisterParticipant(std::string_view name, PlacementParticipant participant);
void UnregisterParticipant(std::string_view name);
// Marks placement stale; the next Update() re-places once (a theme reload, a measured size change).
void Invalidate();
// Last resolved slot rectangle in screen pixels; false for a closed or absent slot.
bool SlotBox(std::string_view name, PlacementParticipant::Box& box);

using GetWindow = std::function<mu::ui::window::CObject*()>;

// `slotName` is the slot's data-window value. `document` is the window's RML file (for example
// "character_info.rml"), whose #panel sizes a content slot; without one the slot takes the docked
// windows' size. A window with no slot in the workspace keeps the theme's own placement.
void RegisterWindow(std::uint32_t windowId, std::string_view slotName, GetWindow getWindow,
                    const char* document = nullptr);
// A window that can only be named in data-closes.
void RegisterName(std::uint32_t windowId, std::string_view name);

// Before a window opens: closes the open windows its slot lists in data-closes, the ones the
// theme gives no room beside it.
void CloseForOpening(std::uint32_t windowId);

// For a window that places itself: where the theme's slot puts a `width` x `height` box (screen
// pixels), as the window's first position. False when the theme has no such slot.
bool InitialPosition(std::string_view slotName, float width, float height, float& x, float& y);

// A HUD part the workspace places: its slot, sized width x height HUD units, puts its placed
// document's root (CObject::GetPlacedDocument()) there at the HUD's scale. Without a slot the theme's
// own placement for the document holds.
void RegisterHudWindow(std::string_view name, std::uint32_t windowId, GetWindow getWindow, float width, float height);

// Re-places every open component now. Call after a window opens or closes.
void Arrange();
// Once a frame: re-places windows when the screen size, UI scale or HUD position changed.
void Update();
// Edges, in screen pixels, of the world the open windows leave uncovered. An open slot in a region
// marked data-covers-world narrows it from the side of the screen the slot is on.
float UncoveredWorldLeft();
float UncoveredWorldRight();
// The same edges in `transform`'s units, for a widget that follows them in its own layout.
float UncoveredWorldLeftIn(const UI::Scaling::Transform& transform);
float UncoveredWorldRightIn(const UI::Scaling::Transform& transform);
// The theme's data-fit="contain" slots (the touch HUD's item windows side by side): whether one holds an open
// window, whether (x, y) (screen pixels) lies on such a window, and the left and right edges of all of them.
bool AnyContainSlotOpen();
bool ContainSlotAt(float x, float y);
bool ContainSlotsSpan(float& left, float& right);
// A layout mode of the whole workspace, which a theme's workspace.rcss styles as a class on its body (the touch
// controls' HUD sets "touch-hud": the chat and the messages move where the PC bar was; the chat input box sets
// "chat-typing" while it is open). Kept across theme reloads.
// A slot or region marked data-mode="m" in workspace.rml is there only in mode m, one marked data-not-mode="m"
// only outside it.
void SetWorkspaceMode(std::string_view mode, bool on);
void Release();
}
