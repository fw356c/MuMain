// The touch HUD's joystick: a thumb that lands in its bottom-left area becomes the stick's base,
// dragging walks the hero that way (GameLogic/Automation/StickWalk.h), lifting stops it. The
// stick's geometry is VirtualStick's; this keeps the document's view of it in step.
#pragma once

#include "UI/HUD/Touch/TouchHudModel.h"
#include "UI/HUD/Touch/VirtualStick.h"
#include "UI/RmlBridge/RmlModelBinder.h"

namespace Rml
{
class ElementDocument;
}

namespace UI::Touch
{
class TouchJoystick
{
public:
    // A thumb on the stick's area at a window point: the first one presses it, then it follows.
    // `document` gives the theme's size of the stick.
    void Touch(float x, float y, Rml::ElementDocument* document);
    // The thumb lifted (or the HUD went away): the hero stops.
    void Release();
    [[nodiscard]] bool IsHeld() const
    {
        return m_stick.IsHeld();
    }

    // Once a frame: walks the hero the way the stick points, and stops it in the dead zone.
    void Tick();
    // The base and knob into the model, in the document's px (window points).
    void Sync(RmlModelBinder<TouchHudModel>& binder) const;

private:
    void ApplyThemeSize(Rml::ElementDocument* document);

    VirtualStick m_stick;
};
} // namespace UI::Touch
