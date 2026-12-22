#include "stdafx.h"
#include "UI/HUD/Touch/TouchJoystick.h"

#include "GameLogic/Automation/StickWalk.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlSyncField.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/ElementDocument.h>

namespace UI::Touch
{
namespace
{
// The stick at rest, whose ring the theme sizes: the knob travels to its edge.
constexpr const char* RestRingId = "stick_rest";
// Without the theme's ring: the knob's travel in dp.
constexpr float FallbackRadiusDp = 50.f;
// The thumb must go this share of the travel before the hero walks.
constexpr float DeadZoneShare = 0.2f;
} // namespace

void TouchJoystick::ApplyThemeSize(Rml::ElementDocument* document)
{
    float radius = FallbackRadiusDp;
    if (document != nullptr && document->GetContext() != nullptr)
        radius *= document->GetContext()->GetDensityIndependentPixelRatio();
    Rml::Element* ring = document != nullptr ? document->GetElementById(RestRingId) : nullptr;
    Rml::Vector2f offset, size;
    if (ring != nullptr && UI::RmlBridge::DrawnBox(*ring, Rml::BoxArea::Border, offset, size) && size.x > 0.f)
        radius = size.x / 2.f;
    m_stick.SetSettings({radius, radius * DeadZoneShare});
}

void TouchJoystick::Touch(float x, float y, Rml::ElementDocument* document)
{
    if (m_stick.IsHeld())
    {
        m_stick.Move({x, y});
        return;
    }
    ApplyThemeSize(document);
    m_stick.Press({x, y});
}

void TouchJoystick::Release()
{
    if (!m_stick.IsHeld())
        return;
    m_stick.Release();
    GameLogic::Automation::StopSteering();
}

void TouchJoystick::Tick()
{
    if (!m_stick.IsHeld())
        return;
    // Back in the dead zone the hero stops, as when the thumb lifts.
    if (const std::optional<StickPoint> direction = m_stick.Direction())
        GameLogic::Automation::SteerAlongScreen(direction->x, direction->y);
    else
        GameLogic::Automation::StopSteering();
}

void TouchJoystick::Sync(RmlModelBinder<TouchHudModel>& binder) const
{
    const StickPoint base = m_stick.Base();
    const StickPoint knob = m_stick.Knob();
    SyncField(binder, &TouchHudModel::stickHeld, "stick_held", m_stick.IsHeld());
    SyncField(binder, &TouchHudModel::stickBaseX, "stick_base_x", base.x);
    SyncField(binder, &TouchHudModel::stickBaseY, "stick_base_y", base.y);
    SyncField(binder, &TouchHudModel::stickKnobX, "stick_knob_x", knob.x);
    SyncField(binder, &TouchHudModel::stickKnobY, "stick_knob_y", knob.y);
}
} // namespace UI::Touch
