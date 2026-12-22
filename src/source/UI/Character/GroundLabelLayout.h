// Ground item labels laid out so they don't cover each other (the touch HUD's item names): each
// label keeps its place or moves up by whole lines until it is clear of the labels placed before
// it. Free of game state so it can be unit-tested.
#pragma once

#include <span>

namespace UI::Character::GroundLabels
{
struct LabelBox
{
    // The label's centre, its top where it wants to be, and its width; the units are the caller's.
    float centerX = 0.f;
    float top = 0.f;
    float width = 0.f;
};

struct LabelPlace
{
    float top = 0.f;
    // False when the label found no room within the lines it may move.
    bool shown = false;
};

// Places `wanted` in order (the first ones win their place), each `lineHeight` tall and moved up by
// at most `maxLines` lines; `places` gets one entry per label. Labels that touch only at an edge
// don't overlap.
void Place(std::span<const LabelBox> wanted, float lineHeight, int maxLines, std::span<LabelPlace> places);
} // namespace UI::Character::GroundLabels
