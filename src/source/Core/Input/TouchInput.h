// The touch controls' input side: SDL's finger events become the mouse events, wheel notches and
// camera moves the game understands (TouchGestures.h), and fingers on an on-screen control go to
// whoever owns the controls (the touch HUD) instead. docs/touch-controls.md lists the gestures.
//
// When enabled, SDL's own finger-to-mouse emulation is off (SDL_HINT_TOUCH_MOUSE_EVENTS): it would
// press the button the moment a finger lands, before the pointer rested on its target, and it knows
// no long press or second finger. The events this sends carry SDL_TOUCH_MOUSEID as their mouse, so
// the game can tell them from a real mouse's, which takes the pointer back (OnPhysicalMouse).
#pragma once

#include <cstdint>

union SDL_Event;
struct SDL_Window;

namespace Core::Input::Touch
{
// What the game does for the touch controls; set once by the app when it enables them.
struct Platform
{
    // Routes a mouse, wheel or key event exactly as one from a device (Winmain's HandleClientEvent).
    void (*deliver)(SDL_Event& event) = nullptr;
    // Camera zoom steps (positive zooms in), an orbit in degrees, and a reset of the view.
    void (*zoom)(int steps) = nullptr;
    void (*orbit)(float yawDegrees, float pitchDegrees) = nullptr;
    void (*resetCamera)() = nullptr;
    // Whether the pointer is over a character the right button would cast the skill at.
    bool (*pointerOverCharacter)() = nullptr;
    // Whether that character is another player, whose menu a hold opens instead; unset: never.
    bool (*pointerOverPlayer)() = nullptr;
    // A finger held still on that player: open the player's menu.
    void (*holdOnPlayer)() = nullptr;
    // A finger pressed the left button on the world (not on a window), with the pointer resting there.
    void (*worldPressed)() = nullptr;
    // Whether a long hold where the pointer is would be a right click; unset: everywhere on the windows.
    bool (*holdRightClicks)() = nullptr;
    // Whether a finger held still on a window shows what is under it, its lift then clicking nothing; unset: always.
    bool (*holdInspects)() = nullptr;
};

// The on-screen controls (the touch HUD). A finger that lands on one belongs to it until lifted;
// several fingers can hold controls at once while another walks.
class IControlProvider
{
public:
    virtual ~IControlProvider() = default;
    // The control under a window point, or -1 for none.
    [[nodiscard]] virtual int ControlAt(float x, float y) = 0;
    virtual void ControlPressed(int control) = 0;
    // Where the finger holding a control is, in window points: right after the press, then at
    // every move (a control that follows the finger, as a stick does).
    virtual void ControlTouched(int /*control*/, float /*x*/, float /*y*/) {}
    // `cancelled`: the system took the finger away; the control should not act on the release.
    virtual void ControlReleased(int control, bool cancelled) = 0;
    // Once a rendered frame, before the game reads its input: controls held down act again.
    virtual void Tick() {}
};

void Enable(SDL_Window* window, const Platform& platform);
void Disable();
[[nodiscard]] bool IsEnabled();

// Not owned; nullptr removes it. Fingers already on a control are released first.
void SetControlProvider(IControlProvider* provider);

// SDL_EVENT_FINGER_DOWN / _MOTION / _UP / _CANCELED.
void HandleFingerEvent(const SDL_Event& event);
// Once a rendered frame, before the game reads its input.
void BeginFrame();
// A real mouse moved or clicked: it takes the pointer back.
void OnPhysicalMouse();
// Whether a finger holds still on a window to look at what it is over (hover hints show then).
[[nodiscard]] bool IsInspecting();
// A tap on a window in this frame, the frame its left press is in: true once, with the window point the press went
// down at (where the finger landed, or the button beside it). The pointer is there too. False after a drag, a hold,
// a tap on the world, or once taken.
[[nodiscard]] bool TakeUiTap(float& x, float& y);

// Sends one press and release of a key, as a keyboard would, through the same route as the
// touch controls' mouse events. A key the game reads by virtual-key code (VK_*, 'A'..'Z', '0'..'9').
void PressKey(int virtualKey);
// The same from the windows' own work: the keys were read for this frame already and are forgotten at its end, so
// the press waits for the next frame's BeginFrame().
void PressKeyNextFrame(int virtualKey);
} // namespace Core::Input::Touch
