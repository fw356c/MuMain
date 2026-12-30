#include "stdafx.h"
#include "Core/Input/TouchInput.h"

#include "Core/Input/KeyState.h"
#include "Core/Input/TouchGestures.h"
#include "Core/Input/TouchPointer.h"
#include "Core/Input/TouchTalkLog.h"
#include "Core/Input/UiInputRouter.h"

#include <SDL3/SDL.h>

#include <array>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace Core::Input::Touch
{
namespace
{
// The gesture distances (GestureSettings) are tuned for a window this tall; they scale with the
// window so a gesture takes the same share of the screen everywhere.
constexpr float SettingsReferenceHeight = 480.0f;
constexpr double NanosecondsPerMillisecond = 1'000'000.0;
// Fingers that can hold on-screen controls at once.
constexpr std::size_t MaxControlFingers = 10;

struct ControlFinger
{
    SDL_FingerID finger = 0;
    int control = -1;
};

int VirtualKeyOf(PointerButton button)
{
    return button == PointerButton::Left ? VK_LBUTTON : VK_RBUTTON;
}

Uint8 SdlButtonOf(PointerButton button)
{
    return button == PointerButton::Left ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT;
}

class SdlGestureHost : public IGestureHost
{
public:
    SdlGestureHost(SDL_Window* window, const Platform& platform) : m_window(window), m_platform(platform) {}

    void MovePointer(Point at) override
    {
        SDL_Event event = MouseEvent(SDL_EVENT_MOUSE_MOTION);
        event.motion.x = at.x;
        event.motion.y = at.y;
        event.motion.xrel = at.x - m_at.x;
        event.motion.yrel = at.y - m_at.y;
        event.motion.state = HeldMask();
        m_at = at;
        SetOwnsPointer(true);
        Deliver(event);
    }

    void PressButton(PointerButton button) override
    {
        if (button == PointerButton::Left && m_platform.worldPressed && !IsMouseOverUI())
            m_platform.worldPressed();
        SetButtonHeld(VirtualKeyOf(button), true);
        Deliver(ButtonEvent(button, true));
    }

    void ReleaseButton(PointerButton button) override
    {
        SetButtonHeld(VirtualKeyOf(button), false);
        Deliver(ButtonEvent(button, false));
    }

    void LeavePointer() override
    {
        // Only the UI hears it: its hover ends. The game keeps the pointer where the finger left it.
        SDL_Event event{};
        event.type = SDL_EVENT_WINDOW_MOUSE_LEAVE;
        event.window.windowID = SDL_GetWindowID(m_window);
        event.window.timestamp = SDL_GetTicksNS();
        RouteToUi(event, m_window);
    }

    void Scroll(Point at, int notches) override
    {
        SDL_Event event = MouseEvent(SDL_EVENT_MOUSE_WHEEL);
        event.wheel.x = 0.0f;
        event.wheel.y = static_cast<float>(notches);
        event.wheel.integer_y = notches;
        event.wheel.direction = SDL_MOUSEWHEEL_NORMAL;
        event.wheel.mouse_x = at.x;
        event.wheel.mouse_y = at.y;
        Deliver(event);
    }

    void Zoom(int steps) override
    {
        if (m_platform.zoom)
            m_platform.zoom(steps);
    }

    void Orbit(float yawDegrees, float pitchDegrees) override
    {
        if (m_platform.orbit)
            m_platform.orbit(yawDegrees, pitchDegrees);
    }

    void ResetCamera() override
    {
        if (m_platform.resetCamera)
            m_platform.resetCamera();
    }

    bool IsPointerOverUi() const override
    {
        return IsMouseOverUI();
    }

    bool IsPointerOverCharacter() const override
    {
        return m_platform.pointerOverCharacter && m_platform.pointerOverCharacter();
    }

    bool IsPointerOverPlayer() const override
    {
        return m_platform.pointerOverPlayer && m_platform.pointerOverPlayer();
    }

    void HoldOnPlayer() override
    {
        if (m_platform.holdOnPlayer)
            m_platform.holdOnPlayer();
    }

    bool HoldRightClicksUnderPointer() const override
    {
        return m_platform.holdRightClicks == nullptr || m_platform.holdRightClicks();
    }

    bool HoldInspectsUnderPointer() const override
    {
        return m_platform.holdInspects == nullptr || m_platform.holdInspects();
    }

    ScrollAxes ScrollableAxesUnderPointer() const override
    {
        return PointerScrollAxesUi();
    }

    std::optional<Point> TapTargetNear(Point at, float radius) const override
    {
        float x = at.x;
        float y = at.y;
        if (!TapTargetNearUi(x, y, radius))
            return std::nullopt;
        return Point{x, y};
    }

    bool BeginContentScroll(Point at, ScrollAxis axis) override
    {
        return BeginPointerScrollUi(at.x, at.y, axis);
    }

    float ScrollContent(float distance) override
    {
        return ScrollPointerContentUi(distance);
    }

    void EndContentScroll() override
    {
        EndPointerScrollUi();
    }

    void Deliver(SDL_Event event) const
    {
        if (m_platform.deliver)
            m_platform.deliver(event);
    }

    [[nodiscard]] SDL_Window* Window() const
    {
        return m_window;
    }

private:
    SDL_Event MouseEvent(SDL_EventType type) const
    {
        SDL_Event event{};
        event.type = type;
        // motion, button and wheel share these leading members.
        event.motion.timestamp = SDL_GetTicksNS();
        event.motion.windowID = SDL_GetWindowID(m_window);
        event.motion.which = SDL_TOUCH_MOUSEID;
        return event;
    }

    SDL_Event ButtonEvent(PointerButton button, bool down) const
    {
        SDL_Event event = MouseEvent(down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP);
        event.button.button = SdlButtonOf(button);
        event.button.down = down;
        event.button.clicks = 1;
        event.button.x = m_at.x;
        event.button.y = m_at.y;
        return event;
    }

    static SDL_MouseButtonFlags HeldMask()
    {
        SDL_MouseButtonFlags mask = 0;
        if (IsButtonHeld(VK_LBUTTON))
            mask |= SDL_BUTTON_LMASK;
        if (IsButtonHeld(VK_RBUTTON))
            mask |= SDL_BUTTON_RMASK;
        return mask;
    }

    SDL_Window* m_window;
    Platform m_platform;
    Point m_at;
};

struct TouchState
{
    std::unique_ptr<SdlGestureHost> host;
    std::unique_ptr<GestureRecognizer> recognizer;
    IControlProvider* provider = nullptr;
    std::array<ControlFinger, MaxControlFingers> controlFingers{};
    int settingsHeight = 0;
    std::vector<int> nextFrameKeys;
};

TouchState g_touch;

double NowMs()
{
    return static_cast<double>(SDL_GetTicksNS()) / NanosecondsPerMillisecond;
}

double EventMs(const SDL_Event& event)
{
    return static_cast<double>(event.tfinger.timestamp) / NanosecondsPerMillisecond;
}

// Keeps the gesture distances in step with the window's height.
void RefreshSettings()
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSize(g_touch.host->Window(), &width, &height);
    if (height <= 0 || height == g_touch.settingsHeight)
        return;
    g_touch.settingsHeight = height;

    const float scale = static_cast<float>(height) / SettingsReferenceHeight;
    GestureSettings settings;
    settings.slop *= scale;
    settings.tapTargetRadius *= scale;
    settings.scrollUnitsPerNotch *= scale;
    settings.fling.minimumVelocity *= scale;
    settings.fling.maximumVelocity *= scale;
    settings.fling.stopVelocity *= scale;
    settings.pitchDegreesPerUnit /= scale;
    g_touch.recognizer->SetSettings(settings);
}

Point WindowPointOf(const SDL_Event& event)
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSize(g_touch.host->Window(), &width, &height);
    return {event.tfinger.x * static_cast<float>(width), event.tfinger.y * static_cast<float>(height)};
}

ControlFinger* FindControlFinger(SDL_FingerID finger)
{
    for (ControlFinger& entry : g_touch.controlFingers)
    {
        if (entry.control >= 0 && entry.finger == finger)
            return &entry;
    }
    return nullptr;
}

bool TakeControlFinger(SDL_FingerID finger, Point at)
{
    if (g_touch.provider == nullptr)
        return false;
    const int control = g_touch.provider->ControlAt(at.x, at.y);
    if (control < 0)
        return false;
    LogNpcTalk("Finger at ({:.0f}, {:.0f}) taken by HUD control {}", at.x, at.y, control);
    for (ControlFinger& entry : g_touch.controlFingers)
    {
        if (entry.control < 0)
        {
            entry = {finger, control};
            g_touch.provider->ControlPressed(control);
            g_touch.provider->ControlTouched(control, at.x, at.y);
            return true;
        }
    }
    // Every slot holds a control: the finger does nothing rather than click through.
    return true;
}

void TouchControlFinger(const ControlFinger& entry, Point at)
{
    if (g_touch.provider != nullptr)
        g_touch.provider->ControlTouched(entry.control, at.x, at.y);
}

void ReleaseControlFinger(ControlFinger& entry, bool cancelled)
{
    const int control = entry.control;
    entry = {};
    if (g_touch.provider != nullptr)
        g_touch.provider->ControlReleased(control, cancelled);
}

void ReleaseAllControlFingers()
{
    for (ControlFinger& entry : g_touch.controlFingers)
    {
        if (entry.control >= 0)
            ReleaseControlFinger(entry, true);
    }
}

// Touch screens only: a laptop's touchpad also reports fingers, and those move the real mouse.
bool IsDirectTouch(const SDL_Event& event)
{
    return SDL_GetTouchDeviceType(event.tfinger.touchID) == SDL_TOUCH_DEVICE_DIRECT;
}
} // namespace

void Enable(SDL_Window* window, const Platform& platform)
{
    if (window == nullptr)
        return;
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    g_touch.host = std::make_unique<SdlGestureHost>(window, platform);
    g_touch.recognizer = std::make_unique<GestureRecognizer>(*g_touch.host);
    g_touch.settingsHeight = 0;
    RefreshSettings();
}

void Disable()
{
    if (!IsEnabled())
        return;
    ReleaseAllControlFingers();
    g_touch.recognizer.reset();
    g_touch.host.reset();
    ReleaseAllButtons();
    SetOwnsPointer(false);
    SDL_ResetHint(SDL_HINT_TOUCH_MOUSE_EVENTS);
}

bool IsEnabled()
{
    return g_touch.recognizer != nullptr;
}

void SetControlProvider(IControlProvider* provider)
{
    if (provider == g_touch.provider)
        return;
    ReleaseAllControlFingers();
    g_touch.provider = provider;
}

void HandleFingerEvent(const SDL_Event& event)
{
    if (!IsEnabled() || !IsDirectTouch(event))
        return;
    RefreshSettings();
    const SDL_FingerID finger = event.tfinger.fingerID;
    const Point at = WindowPointOf(event);
    GestureRecognizer& recognizer = *g_touch.recognizer;

    switch (event.type)
    {
    case SDL_EVENT_FINGER_DOWN:
        if (!TakeControlFinger(finger, at))
            recognizer.FingerDown(finger, at, EventMs(event));
        break;
    case SDL_EVENT_FINGER_MOTION:
        if (ControlFinger* entry = FindControlFinger(finger))
            TouchControlFinger(*entry, at);
        else
            recognizer.FingerMove(finger, at, EventMs(event));
        break;
    case SDL_EVENT_FINGER_UP:
        if (ControlFinger* entry = FindControlFinger(finger))
            ReleaseControlFinger(*entry, false);
        else
            recognizer.FingerUp(finger, at, EventMs(event));
        break;
    case SDL_EVENT_FINGER_CANCELED:
        if (ControlFinger* entry = FindControlFinger(finger))
            ReleaseControlFinger(*entry, true);
        else
            recognizer.FingerCancel(finger);
        break;
    default:
        break;
    }
}

void BeginFrame()
{
    if (!IsEnabled())
        return;
    for (const int key : std::exchange(g_touch.nextFrameKeys, {}))
        PressKey(key);
    g_touch.recognizer->Update(NowMs());
    if (g_touch.provider != nullptr)
        g_touch.provider->Tick();
}

void OnPhysicalMouse()
{
    if (!IsEnabled() || !OwnsPointer())
        return;
    g_touch.recognizer->Reset();
    SetOwnsPointer(false);
}

bool IsInspecting()
{
    return IsEnabled() && g_touch.recognizer->IsInspecting();
}

bool TakeUiTap(float& x, float& y)
{
    if (!IsEnabled())
        return false;
    const std::optional<Point> tap = g_touch.recognizer->TakeUiTap();
    if (!tap)
        return false;
    x = tap->x;
    y = tap->y;
    return true;
}

void PressKey(int virtualKey)
{
    if (!IsEnabled())
        return;
    const SDL_Scancode scancode = VkToScancode(virtualKey);
    if (scancode == SDL_SCANCODE_UNKNOWN)
        return;

    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.timestamp = SDL_GetTicksNS();
    event.key.windowID = SDL_GetWindowID(g_touch.host->Window());
    event.key.scancode = scancode;
    event.key.key = SDL_GetKeyFromScancode(scancode, SDL_KMOD_NONE, false);
    event.key.down = true;
    g_touch.host->Deliver(event);

    event.type = SDL_EVENT_KEY_UP;
    event.key.down = false;
    g_touch.host->Deliver(event);
}

void PressKeyNextFrame(int virtualKey)
{
    if (IsEnabled())
        g_touch.nextFrameKeys.push_back(virtualKey);
}
} // namespace Core::Input::Touch
