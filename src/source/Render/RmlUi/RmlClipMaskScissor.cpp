#include "Render/RmlUi/RmlClipMaskScissor.h"

#include <RmlUi/Core/Math.h>
#include <RmlUi/Core/Vector4.h>
#include <array>
#include <cmath>

namespace Render::RmlUi
{
namespace
{
// How far, in pixels, the corners of a transformed rectangle may stray from a rectangle of their own
// and still count as one: a scale and a translation leave them exactly on it, a rotation does not.
constexpr float AxisAlignedTolerance = 0.01f;
// How far the homogeneous coordinate may stray from 1, which no transform but a perspective moves.
constexpr float AffineTolerance = 0.0001f;

bool NearlyEqual(float a, float b, float tolerance)
{
    return std::fabs(a - b) <= tolerance;
}

// Rounded outwards: the stencil keeps the exact edge, and the scissor must never cut into it.
Rml::Rectanglei OutwardToPixels(Rml::Rectanglef rect)
{
    const Rml::Vector2i topLeft{static_cast<int>(std::floor(rect.p0.x)), static_cast<int>(std::floor(rect.p0.y))};
    const Rml::Vector2i bottomRight{static_cast<int>(std::ceil(rect.p1.x)), static_cast<int>(std::ceil(rect.p1.y))};
    return Rml::Rectanglei::FromCorners(topLeft, bottomRight);
}
} // namespace

void ClipMaskScissor::SetTransform(const Rml::Matrix4f* transform)
{
    m_Transform = transform ? *transform : Rml::Matrix4f::Identity();
}

void ClipMaskScissor::EnableMask(bool enable)
{
    m_MaskEnabled = enable;
    m_MaskBounded = false;
}

ClipMaskScissor::Scissor ClipMaskScissor::MaskDrawScissor(Rml::ClipMaskOperation operation) const
{
    // An Intersect only ever narrows the mask in force, so its bounds stand while it is drawn.
    return Combine(operation == Rml::ClipMaskOperation::Intersect);
}

void ClipMaskScissor::AddMask(Rml::ClipMaskOperation operation, Rml::Rectanglef geometryBounds,
                              Rml::Vector2f translation)
{
    const Rml::Rectanglef placed =
        Rml::Rectanglef::FromCorners(geometryBounds.p0 + translation, geometryBounds.p1 + translation);
    Rml::Rectanglei onScreen;
    const bool bounded = (operation != Rml::ClipMaskOperation::SetInverse) && BoundsOnScreen(placed, onScreen);

    if (operation != Rml::ClipMaskOperation::Intersect)
    {
        // Set and SetInverse replace the mask. Everything but a shape is no bound at all.
        m_MaskBounded = bounded;
        m_MaskBounds = onScreen;
        return;
    }

    if (!bounded)
        return;

    m_MaskBounds = m_MaskBounded ? m_MaskBounds.Intersect(onScreen) : onScreen;
    m_MaskBounded = true;
}

ClipMaskScissor::Scissor ClipMaskScissor::Effective() const
{
    return Combine(true);
}

bool ClipMaskScissor::BoundsOnScreen(Rml::Rectanglef bounds, Rml::Rectanglei& out) const
{
    if (!bounds.Valid())
        return false;

    // The corners in the order top-left, top-right, bottom-left, bottom-right.
    const std::array<Rml::Vector2f, 4> corners = {bounds.p0, Rml::Vector2f{bounds.p1.x, bounds.p0.y},
                                                  Rml::Vector2f{bounds.p0.x, bounds.p1.y}, bounds.p1};
    std::array<Rml::Vector2f, 4> projected;
    for (size_t i = 0; i < corners.size(); ++i)
    {
        const Rml::Vector4f point = m_Transform * Rml::Vector4f(corners[i].x, corners[i].y, 0.f, 1.f);
        if (!NearlyEqual(point.w, 1.f, AffineTolerance))
            return false;
        projected[i] = {point.x, point.y};
    }

    const bool axisAligned = NearlyEqual(projected[0].y, projected[1].y, AxisAlignedTolerance) &&
                             NearlyEqual(projected[2].y, projected[3].y, AxisAlignedTolerance) &&
                             NearlyEqual(projected[0].x, projected[2].x, AxisAlignedTolerance) &&
                             NearlyEqual(projected[1].x, projected[3].x, AxisAlignedTolerance);
    if (!axisAligned)
        return false;

    Rml::Rectanglef screen = Rml::Rectanglef::FromPosition(projected[0]);
    for (const Rml::Vector2f& point : projected)
        screen = screen.Join(point);
    out = OutwardToPixels(screen);
    return true;
}

ClipMaskScissor::Scissor ClipMaskScissor::Combine(bool withMask) const
{
    const bool maskApplies = withMask && m_MaskEnabled && m_MaskBounded;
    if (!maskApplies)
        return {m_RmlScissorEnabled, m_RmlScissor};
    if (!m_RmlScissorEnabled)
        return {true, m_MaskBounds};
    return {true, m_RmlScissor.Intersect(m_MaskBounds)};
}
} // namespace Render::RmlUi
