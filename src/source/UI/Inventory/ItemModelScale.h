// How large an item window's 3D items are drawn. The original drew every UI item through one camera spanning the
// whole window (ItemCamera.h), so an item's size follows the window's height, sized to fill the 20-unit cells of a
// 480-unit-high screen. A window drawn at another scale than that (the touch HUD's larger item windows) keeps its
// items filling its cells by drawing them that much larger.
#pragma once

namespace UI::Items
{
// The original's cell and the screen height its items were sized for, in its units.
constexpr float ReferenceCellPitch = 20.f;
constexpr float ReferenceScreenHeight = 480.f;

// How many times larger than the camera draws them the items must be to fill cells `cellPitch` window pixels wide
// on a window `windowHeight` high; 1 when either is unknown.
[[nodiscard]] float ModelScaleForCell(float cellPitch, float windowHeight);
// The camera's vertical field of view, in degrees, that draws items `modelScale` times larger than
// `fieldOfView` does (the same point of the screen stays under each item's anchor).
[[nodiscard]] float FieldOfViewForModelScale(float fieldOfView, float modelScale);

// Where an item of `columns` x `rows` cells is drawn to stand in the middle of a box, in the box's units, and the
// pitch of its cells there: as large as fits, but no more than `largestPitch`. An item's anchor is made for a slot of
// its own cells; in a larger one it lies near the foot.
struct ItemSlot
{
    float left = 0.f;
    float top = 0.f;
    float width = 0.f;
    float height = 0.f;
    float pitch = 0.f;
};
[[nodiscard]] ItemSlot CentreItemInBox(float boxWidth, float boxHeight, int columns, int rows, float largestPitch);
} // namespace UI::Items
