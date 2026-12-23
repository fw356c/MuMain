#pragma once

#include <RmlUi/Core/RenderInterface.h>
#include <RmlUi/Core/Types.h>

namespace Render::RmlUi
{
// The scissor a frame draws with: RmlUi's own, narrowed to the bounds of the clip mask in force.
//
// RmlUi clips an element below a CSS transform with a clip mask alone, never with the scissor: every
// overflow: hidden under a scaled .stage is a stencil mask, the roulette's reel window among them.
// When the stencil does not hold (it is carried across render passes, and a pass ends whenever a
// layer is pushed or a mask has to clear it), the content runs out of its box across the screen.
// The mask's bounds on screen are known as it is drawn, so the scissor is narrowed to them: a
// rectangular mask under a scale or a translation then clips exactly without the stencil, and any
// other shape keeps its exact edge from the stencil within those bounds. A mask under a rotation,
// a skew or a perspective has no such bounds and leaves the scissor as RmlUi set it. Only drawing
// takes the narrower scissor; the layer operations keep RmlUi's own.
class ClipMaskScissor
{
public:
    struct Scissor
    {
        bool enabled = false;
        Rml::Rectanglei region = Rml::Rectanglei::FromSize({0, 0});
    };

    // RmlUi's own scissor, as it sets it.
    void EnableRmlScissor(bool enable)
    {
        m_RmlScissorEnabled = enable;
    }
    void SetRmlScissor(Rml::Rectanglei region)
    {
        m_RmlScissor = region;
    }

    // The transform the next mask is drawn with; null for none.
    void SetTransform(const Rml::Matrix4f* transform);

    // A mask is enabled before its geometry is drawn, and disabled when the elements no longer clip.
    void EnableMask(bool enable);
    // The scissor the mask's own geometry is drawn with: a mask that replaces the one in force is not
    // cut down to the old one's bounds.
    Scissor MaskDrawScissor(Rml::ClipMaskOperation operation) const;
    // Narrows the mask's bounds to the geometry just drawn into it (bounds before the transform).
    void AddMask(Rml::ClipMaskOperation operation, Rml::Rectanglef geometryBounds, Rml::Vector2f translation);

    // What the renderer is to scissor geometry with now.
    Scissor Effective() const;
    // RmlUi's scissor alone, for the layer operations: a layer is cleared, composited and saved over
    // the region RmlUi asked for, which also sizes the textures it records.
    Scissor RmlOnly() const
    {
        return Combine(false);
    }

private:
    bool BoundsOnScreen(Rml::Rectanglef bounds, Rml::Rectanglei& out) const;
    Scissor Combine(bool withMask) const;

    bool m_RmlScissorEnabled = false;
    Rml::Rectanglei m_RmlScissor = Rml::Rectanglei::FromSize({0, 0});
    Rml::Matrix4f m_Transform = Rml::Matrix4f::Identity();
    bool m_MaskEnabled = false;
    // Unbounded until a mask with bounds on screen is drawn.
    bool m_MaskBounded = false;
    Rml::Rectanglei m_MaskBounds = Rml::Rectanglei::FromSize({0, 0});
};
} // namespace Render::RmlUi
