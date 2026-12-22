#include "UI/Character/GroundLabelLayout.h"

#include <cstddef>

namespace UI::Character::GroundLabels
{
namespace
{
bool Overlaps(const LabelBox& label, float top, const LabelBox& other, float otherTop, float lineHeight)
{
    const float halfWidths = (label.width + other.width) / 2.f;
    const float apartX = label.centerX > other.centerX ? label.centerX - other.centerX : other.centerX - label.centerX;
    const float apartY = top > otherTop ? top - otherTop : otherTop - top;
    return apartX < halfWidths && apartY < lineHeight;
}

bool IsClear(std::span<const LabelBox> wanted, std::span<const LabelPlace> places, std::size_t index, float top,
             float lineHeight)
{
    for (std::size_t other = 0; other < index; ++other)
    {
        if (places[other].shown && Overlaps(wanted[index], top, wanted[other], places[other].top, lineHeight))
            return false;
    }
    return true;
}
} // namespace

void Place(std::span<const LabelBox> wanted, float lineHeight, int maxLines, std::span<LabelPlace> places)
{
    const std::size_t count = wanted.size() < places.size() ? wanted.size() : places.size();
    for (std::size_t index = 0; index < count; ++index)
    {
        places[index] = {};
        for (int line = 0; line <= maxLines; ++line)
        {
            const float top = wanted[index].top - static_cast<float>(line) * lineHeight;
            if (IsClear(wanted, places, index, top, lineHeight))
            {
                places[index] = {top, true};
                break;
            }
        }
    }
}
} // namespace UI::Character::GroundLabels
