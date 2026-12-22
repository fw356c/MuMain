// The touch HUD's joystick, as geometry: where its base sits, where its knob follows the thumb and
// which way it points. The base appears where the thumb lands (a dynamic stick); while no thumb
// holds it the theme shows it at rest. Free of game state so it can be unit-tested.
#pragma once

#include <optional>

namespace UI::Touch
{
struct StickPoint
{
    float x = 0.f;
    float y = 0.f;
};

class VirtualStick
{
public:
    // In the units of the points it gets (window points for the touch HUD): how far the knob goes
    // from the base, and how far the thumb must go before the stick points anywhere.
    struct Settings
    {
        float radius = 1.f;
        float deadZone = 0.f;
    };

    void SetSettings(Settings settings);

    // A thumb landed at `at`: the base moves there.
    void Press(StickPoint at);
    // The thumb moved; the knob follows it, kept within the radius.
    void Move(StickPoint at);
    // The thumb lifted.
    void Release();

    [[nodiscard]] bool IsHeld() const
    {
        return m_held;
    }
    [[nodiscard]] StickPoint Base() const
    {
        return m_base;
    }
    [[nodiscard]] StickPoint Knob() const;
    // The direction the stick points, of unit length (x right, y down), once the thumb is past the
    // dead zone; nothing otherwise.
    [[nodiscard]] std::optional<StickPoint> Direction() const;

private:
    Settings m_settings;
    StickPoint m_base;
    StickPoint m_thumb;
    bool m_held = false;
};
} // namespace UI::Touch
