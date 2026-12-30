#include "UI/Inventory/ItemModelScale.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace UI::Items
{
float ModelScaleForCell(float cellPitch, float windowHeight)
{
    if (cellPitch <= 0.f || windowHeight <= 0.f)
        return 1.f;
    const float originalPitch = ReferenceCellPitch * windowHeight / ReferenceScreenHeight;
    return cellPitch / originalPitch;
}

float FieldOfViewForModelScale(float fieldOfView, float modelScale)
{
    if (modelScale <= 0.f || modelScale == 1.f)
        return fieldOfView;
    constexpr float RadiansPerDegree = std::numbers::pi_v<float> / 180.f;
    const float halfTangent = std::tan(fieldOfView * 0.5f * RadiansPerDegree) / modelScale;
    return 2.f * std::atan(halfTangent) / RadiansPerDegree;
}

ItemSlot CentreItemInBox(float boxWidth, float boxHeight, int columns, int rows, float largestPitch)
{
    const auto wide = static_cast<float>(std::max(columns, 1));
    const auto high = static_cast<float>(std::max(rows, 1));
    const float pitch = std::min({boxWidth / wide, boxHeight / high, largestPitch});
    const float width = wide * pitch;
    const float height = high * pitch;
    return {(boxWidth - width) / 2.f, (boxHeight - height) / 2.f, width, height, pitch};
}
} // namespace UI::Items
