#include "stdafx.h"
#include "UI/Character/GroundItemNames.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInventory.h"
#include "Engine/Object/ZzzObject.h"
#include "Render/Text/CUIRenderText.h"
#include "UI/Character/GroundLabelLayout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace UI::Character::GroundItemNames
{
namespace
{
// Plain drops show within this many tiles of the hero.
constexpr float NearTiles = 3.5f;
// How far a label is drawn above its drop, as RenderItemName() draws it.
constexpr int LabelRaise = 15;
// A label moves up at most this many lines to clear the ones placed before it; with no room it is
// left out, so a heap of drops shows a column of names, not a wall.
constexpr int MaxNudgeLines = 4;
// The gap between two stacked labels.
constexpr float LineGap = 1.f;

struct Candidate
{
    int item = 0;
    bool notable = false;
    float tilesAway = 0.f;
    GroundItemLabelLook look;
    float width = 0.f;
};

float TilesFromHero(const OBJECT& object)
{
    const float dx = object.Position[0] / TERRAIN_SCALE - static_cast<float>(Hero->PositionX);
    const float dy = object.Position[1] / TERRAIN_SCALE - static_cast<float>(Hero->PositionY);
    return std::hypot(dx, dy);
}

// The drops the filter keeps: notable ones first, then the nearest, so those win the places.
void Collect(Filter filter, int selectedItem, std::vector<Candidate>& candidates)
{
    candidates.clear();
    for (int i = 0; i < MAX_ITEMS; ++i)
    {
        const OBJECT& object = ::Items[i].Object;
        if (!object.Live || !object.Visible || i == selectedItem)
            continue;
        const bool notable = IsNotableGroundItem(&object, &::Items[i].Item);
        const float tiles = TilesFromHero(object);
        if (filter == Filter::NotableAndNear && !notable && tiles > NearTiles)
            continue;
        Candidate candidate;
        candidate.item = i;
        candidate.notable = notable;
        candidate.tilesAway = tiles;
        candidates.push_back(candidate);
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b)
              { return a.notable != b.notable ? a.notable : a.tilesAway < b.tilesAway; });
}
} // namespace

void Render(Filter filter, int selectedItem)
{
    if (Hero == nullptr)
        return;
    // Once a frame on the render thread: kept to reuse their memory.
    static std::vector<Candidate> candidates;
    static std::vector<GroundLabels::LabelBox> boxes;
    static std::vector<GroundLabels::LabelPlace> places;
    Collect(filter, selectedItem, candidates);

    boxes.clear();
    float lineHeight = 0.f;
    for (Candidate& candidate : candidates)
    {
        const OBJECT& object = ::Items[candidate.item].Object;
        DescribeGroundItemLabelLook(&object, &::Items[candidate.item].Item, candidate.look);
        ApplyGroundItemLabelLook(candidate.look);
        const SIZE size =
            g_pRenderText->MeasureText(candidate.look.text, static_cast<int>(wcslen(candidate.look.text)));
        candidate.width = static_cast<float>(size.cx);
        lineHeight = std::max(lineHeight, static_cast<float>(size.cy) + LineGap);
        boxes.push_back(
            {static_cast<float>(object.ScreenX), static_cast<float>(object.ScreenY - LabelRaise), candidate.width});
    }
    places.assign(boxes.size(), {});
    GroundLabels::Place(boxes, lineHeight, MaxNudgeLines, places);

    for (std::size_t index = 0; index < candidates.size(); ++index)
    {
        if (!places[index].shown)
            continue;
        ApplyGroundItemLabelLook(candidates[index].look);
        g_pRenderText->RenderText(static_cast<int>(boxes[index].centerX), static_cast<int>(places[index].top),
                                  candidates[index].look.text, 0, 0, RT3_WRITE_CENTER);
    }
    ResetGroundItemLabelLook();
}
} // namespace UI::Character::GroundItemNames
