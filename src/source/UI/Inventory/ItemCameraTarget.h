#pragma once

#include <cstdint>
#include <functional>

#include <RmlUi/Core/Types.h>

#include "UI/RmlBridge/RmlRenderTarget.h"
#include "UI/Scaling/UITransform.h"

namespace Rml
{
class Element;
}

// Live 3D items shown through an <img>: the drawer runs under the item camera the original drew
// every UI item with (an identity view at a 1-degree field of view over the whole window), its
// projection cropped to the image's box, so each RenderItem3D() call lands in the target exactly
// where it would have landed on screen; native 2D the drawer draws (with the depth test off) maps
// the same way. The drawer's RenderItem3D() rectangles are in window pixels.
namespace UI::Items
{
class ItemCameraTarget
{
public:
    // Gets the image's box in window pixels, for a drawer that frames one item to fill it.
    using Drawer = std::function<void(const Rml::Vector2f& offset, const Rml::Vector2f& size)>;
    // The drawer's rectangles are in window pixels.
    explicit ItemCameraTarget(Drawer drawer);

    // Once a frame: sizes the target to `image`'s box, shows it there and points its src at the
    // target. Null or disabled stops the drawing; the image is invisible while it has no frame.
    void Sync(Rml::Element* image, bool enabled);
    void Disable() { m_target.SetEnabled(false); }
    // The camera's vertical field of view, in degrees: the item camera's 1 unless a window drew
    // its items through another.
    void SetFieldOfView(float degrees) { m_fieldOfView = degrees; }
    // With the touch controls on, the items fill their cells at the size the window draws them
    // (ItemModelScale.h): an item window's .item-view image follows its own scale by itself; a
    // target drawing items of another window's grid (the item on the cursor) gives that grid's
    // cell pitch, in window pixels, before each Sync(); 0 leaves it to the image.
    void SetTouchCellPitch(float pitch)
    {
        m_touchCellPitch = pitch;
    }

private:
    void Render(std::uint32_t width, std::uint32_t height);
    [[nodiscard]] float TouchModelScale(Rml::Element& image) const;

    Drawer m_drawer;
    float m_fieldOfView = 1.f;
    float m_touchCellPitch = 0.f;
    // How much larger than the camera draws them the items are drawn (touch only; 1 on a PC).
    float m_modelScale = 1.f;
    // The image's box in window pixels as of the last Sync().
    Rml::Vector2f m_offset{0.f, 0.f};
    Rml::Vector2f m_size{0.f, 0.f};
    UI::RmlBridge::RenderTarget m_target;
};
} // namespace UI::Items
