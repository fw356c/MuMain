#include "UI/Inventory/ItemModelScale.h"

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
} // namespace UI::Items
