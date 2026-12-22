// The names of the items on the ground as the touch HUD shows them: laid out so they don't cover
// each other (GroundLabelLayout.h), and in its default mode only the notable drops
// (IsNotableGroundItem) and the ones near the hero. Drawn with the text renderer in the original's
// 640x480 screen, as RenderItemName() draws them.
#pragma once

namespace UI::Character::GroundItemNames
{
enum class Filter
{
    // Notable drops anywhere, the rest within a few tiles of the hero.
    NotableAndNear,
    All,
};

// Every visible drop's name the filter keeps, but the selected one (drawn at the pointer).
void Render(Filter filter, int selectedItem);
} // namespace UI::Character::GroundItemNames
