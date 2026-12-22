#include "Core/Input/TouchGestures.h"

#include <cmath>
#include <numbers>

namespace Core::Input::Touch
{
namespace
{
constexpr float DegreesPerRadian = 180.0f / std::numbers::pi_v<float>;
constexpr float HalfTurnDegrees = 180.0f;
constexpr float FullTurnDegrees = 360.0f;
// Up or down travel of both fingers, in slops, that starts an orbit without a twist.
constexpr float PitchStartSlops = 3.0f;

float Distance(Point a, Point b)
{
    return std::hypot(b.x - a.x, b.y - a.y);
}

float AngleDegrees(Point from, Point to)
{
    return std::atan2(to.y - from.y, to.x - from.x) * DegreesPerRadian;
}

Point Midpoint(Point a, Point b)
{
    return {(a.x + b.x) / 2.0f, (a.y + b.y) / 2.0f};
}

// Whole wheel notches in `carry` window units of travel, taken out of it.
int TakeNotches(float& carry, float unitsPerNotch)
{
    const int notches = static_cast<int>(carry / unitsPerNotch);
    carry -= static_cast<float>(notches) * unitsPerNotch;
    return notches;
}

// The shortest turn from one angle to another, in [-180, 180].
float WrapDegrees(float degrees)
{
    while (degrees > HalfTurnDegrees)
        degrees -= FullTurnDegrees;
    while (degrees < -HalfTurnDegrees)
        degrees += FullTurnDegrees;
    return degrees;
}
} // namespace

GestureRecognizer::GestureRecognizer(IGestureHost& host, GestureSettings settings) : m_host(host), m_settings(settings)
{
}

void GestureRecognizer::FingerDown(FingerId finger, Point at, double nowMs)
{
    switch (m_mode)
    {
    case Mode::Idle:
        BeginPointer(finger, at, nowMs);
        return;
    case Mode::Pointer:
        if (m_pointer.fingerDown)
        {
            BeginTwoFinger(finger, at, nowMs);
            return;
        }
        // The last tap is still being delivered; the new finger takes over the pointer.
        ReleaseHeld();
        BeginPointer(finger, at, nowMs);
        return;
    case Mode::TwoFinger:
    case Mode::Draining:
        // A third finger, or one landing while a gesture winds down, does nothing.
        return;
    }
}

void GestureRecognizer::FingerMove(FingerId finger, Point at, double /*nowMs*/)
{
    if (m_mode == Mode::Pointer && m_pointer.fingerDown && finger == m_pointer.finger)
    {
        MovePointerFinger(at);
        return;
    }
    if (m_mode == Mode::TwoFinger && (finger == m_pair.first || finger == m_pair.second))
        MoveTwoFinger(finger, at);
}

void GestureRecognizer::FingerUp(FingerId finger, Point at, double nowMs)
{
    if (m_mode == Mode::Pointer && m_pointer.fingerDown && finger == m_pointer.finger)
    {
        LiftPointerFinger(at);
        return;
    }
    if (m_mode == Mode::TwoFinger && (finger == m_pair.first || finger == m_pair.second))
    {
        LiftTwoFingerFinger(finger, nowMs);
        return;
    }
    if (m_mode == Mode::Draining && finger == m_drainingFinger)
    {
        const bool tapped = m_pair.tapCandidate && nowMs - m_pair.startMs <= m_settings.twoFingerTapMs * 2.0;
        m_mode = Mode::Idle;
        if (tapped)
            m_host.ResetCamera();
    }
}

void GestureRecognizer::FingerCancel(FingerId finger)
{
    if (m_mode == Mode::Pointer && finger == m_pointer.finger)
    {
        ReleaseHeld();
        FinishPointer();
        return;
    }
    if (m_mode == Mode::TwoFinger && (finger == m_pair.first || finger == m_pair.second))
    {
        m_pair.tapCandidate = false;
        m_drainingFinger = finger == m_pair.first ? m_pair.second : m_pair.first;
        m_mode = Mode::Draining;
        return;
    }
    if (m_mode == Mode::Draining && finger == m_drainingFinger)
        m_mode = Mode::Idle;
}

void GestureRecognizer::Update(double nowMs)
{
    if (m_mode == Mode::Pointer)
        UpdatePointer(nowMs);
}

void GestureRecognizer::Reset()
{
    if (m_mode == Mode::Pointer)
    {
        ReleaseHeld();
        FinishPointer();
    }
    m_mode = Mode::Idle;
}

bool GestureRecognizer::IsInspecting() const
{
    return m_mode == Mode::Pointer && m_pointer.fingerDown && m_pointer.inspecting && !m_pointer.held;
}

void GestureRecognizer::BeginPointer(FingerId finger, Point at, double nowMs)
{
    m_pointer = {};
    m_pointer.finger = finger;
    m_pointer.start = at;
    m_pointer.current = at;
    m_pointer.downMs = nowMs;
    m_pointer.fingerDown = true;
    m_pointer.lastScrollY = at.y;
    m_mode = Mode::Pointer;
    m_host.MovePointer(at);
    m_pointer.overUi = m_host.IsPointerOverUi();
    m_pointer.scrollsOnDrag = m_pointer.overUi && m_host.IsPointerOverScrollable();
}

void GestureRecognizer::BeginTwoFinger(FingerId second, Point at, double nowMs)
{
    // Whatever the first finger was doing ends without a click.
    ReleaseHeld();

    m_pair = {};
    m_pair.first = m_pointer.finger;
    m_pair.second = second;
    m_pair.firstAt = m_pointer.current;
    m_pair.secondAt = at;
    m_pair.startMs = nowMs;
    m_pair.startDistance = Distance(m_pair.firstAt, at);
    m_pair.startAngle = AngleDegrees(m_pair.firstAt, at);
    m_pair.lastAngle = m_pair.startAngle;
    m_pair.startMid = Midpoint(m_pair.firstAt, at);
    m_pair.lastMidY = m_pair.startMid.y;
    m_pair.scrollAnchor = m_pointer.current;
    m_pair.scrolls = m_pointer.overUi;
    m_mode = Mode::TwoFinger;

    // Scrolling needs the pointer on the window it scrolls; a camera gesture leaves nothing hovered.
    if (!m_pair.scrolls)
        m_host.LeavePointer();
    m_pointer = {};
}

void GestureRecognizer::MovePointerFinger(Point at)
{
    m_pointer.current = at;
    if (!m_pointer.moved && HasMovedBeyondSlop(at))
        m_pointer.moved = true;

    // On the world the pointer follows the finger: the hero walks towards it, a held skill aims at it.
    if (!m_pointer.overUi)
    {
        m_host.MovePointer(at);
        return;
    }
    // A window drag's pointer stays where the press went down until the press settled there.
    if (m_pointer.held)
    {
        if (IsDragSettled())
            m_host.MovePointer(at);
        return;
    }
    if (!m_pointer.moved)
        return;
    if (m_pointer.scrollsOnDrag)
    {
        ScrollWithFinger(at);
        return;
    }

    // A drag on a window: the press goes down where the finger landed; the pointer follows it once
    // the press settled (UpdatePointer).
    if (!CanPress())
    {
        m_pointer.dragOwed = true;
        return;
    }
    Press(PointerButton::Left);
}

void GestureRecognizer::LiftPointerFinger(Point at)
{
    m_pointer.fingerDown = false;
    if (m_pointer.held)
    {
        if (IsWindowDrag())
        {
            m_pointer.current = at;
            if (IsDragSettled())
                m_host.MovePointer(at);
        }
        // A button pressed this frame is released on the next, so the game sees it down once.
        if (IsReleaseDue())
        {
            ReleaseHeld();
            FinishPointer();
        }
        return;
    }
    // A drag that scrolled a list ends without clicking it.
    if (m_pointer.scrolling)
    {
        FinishPointer();
        return;
    }
    // Holding still to look at an item ends without clicking it.
    if (m_pointer.overUi && m_pointer.inspecting && !m_pointer.moved)
    {
        FinishPointer();
        return;
    }
    // A tap: on a window where the finger landed, on the world where it was lifted.
    if (!m_pointer.overUi)
    {
        m_pointer.current = at;
        m_host.MovePointer(at);
    }
    m_pointer.tapOwed = true;
    m_pointer.dragOwed = false;
    if (CanPress())
        Press(PointerButton::Left);
}

void GestureRecognizer::LiftTwoFingerFinger(FingerId finger, double nowMs)
{
    const bool still = !m_pair.moved && !m_pair.scrolls;
    m_pair.tapCandidate = still && nowMs - m_pair.startMs <= m_settings.twoFingerTapMs;
    m_drainingFinger = finger == m_pair.first ? m_pair.second : m_pair.first;
    m_mode = Mode::Draining;
}

void GestureRecognizer::MoveTwoFinger(FingerId finger, Point at)
{
    if (finger == m_pair.first)
        m_pair.firstAt = at;
    else
        m_pair.secondAt = at;

    const float distance = Distance(m_pair.firstAt, m_pair.secondAt);
    const float angle = AngleDegrees(m_pair.firstAt, m_pair.secondAt);
    const Point mid = Midpoint(m_pair.firstAt, m_pair.secondAt);

    const bool spread = std::fabs(distance - m_pair.startDistance) > m_settings.slop;
    const bool slid = Distance(mid, m_pair.startMid) > m_settings.slop;
    const bool twisted = std::fabs(WrapDegrees(angle - m_pair.startAngle)) >= m_settings.orbitStartDegrees;
    if (spread || slid || twisted)
        m_pair.moved = true;

    if (m_pair.scrolls)
    {
        ApplyScroll(mid);
        return;
    }
    ApplyZoom(distance);
    ApplyOrbit(angle, mid.y);
}

void GestureRecognizer::ApplyZoom(float distance)
{
    if (m_pair.startDistance < 1.0f || distance < 1.0f || m_settings.zoomStepFraction <= 0.0f)
        return;
    const float ratio = distance / m_pair.startDistance;
    const int steps = static_cast<int>(std::lround(std::log(ratio) / std::log1p(m_settings.zoomStepFraction)));
    if (steps == m_pair.zoomStepsSent)
        return;
    m_host.Zoom(steps - m_pair.zoomStepsSent);
    m_pair.zoomStepsSent = steps;
}

void GestureRecognizer::ApplyOrbit(float angle, float midY)
{
    if (!m_pair.orbiting)
    {
        const bool twisted = std::fabs(WrapDegrees(angle - m_pair.startAngle)) >= m_settings.orbitStartDegrees;
        const bool tilted = std::fabs(midY - m_pair.startMid.y) >= m_settings.slop * PitchStartSlops;
        if (!twisted && !tilted)
            return;
        m_pair.orbiting = true;
        m_pair.lastAngle = angle;
        m_pair.lastMidY = midY;
        return;
    }

    const float yaw = WrapDegrees(angle - m_pair.lastAngle);
    const float pitch = (midY - m_pair.lastMidY) * m_settings.pitchDegreesPerUnit;
    m_pair.lastAngle = angle;
    m_pair.lastMidY = midY;
    if (yaw != 0.0f || pitch != 0.0f)
        m_host.Orbit(yaw, pitch);
}

void GestureRecognizer::ApplyScroll(Point mid)
{
    if (m_settings.scrollUnitsPerNotch <= 0.0f)
        return;
    m_pair.scrollCarry += mid.y - m_pair.lastMidY;
    m_pair.lastMidY = mid.y;
    // Fingers moving down pull the content down, as on a phone: the wheel turned away (up).
    const int notches = TakeNotches(m_pair.scrollCarry, m_settings.scrollUnitsPerNotch);
    if (notches != 0)
        m_host.Scroll(m_pair.scrollAnchor, notches);
}

void GestureRecognizer::ScrollWithFinger(Point at)
{
    m_pointer.scrolling = true;
    if (m_settings.scrollUnitsPerNotch <= 0.0f)
        return;
    m_pointer.scrollCarry += at.y - m_pointer.lastScrollY;
    m_pointer.lastScrollY = at.y;
    // The pointer stays where the finger landed, over the list the wheel scrolls.
    const int notches = TakeNotches(m_pointer.scrollCarry, m_settings.scrollUnitsPerNotch);
    if (notches != 0)
        m_host.Scroll(m_pointer.start, notches);
}

void GestureRecognizer::UpdatePointer(double nowMs)
{
    ++m_pointer.framesSinceDown;
    if (m_pointer.held)
        ++m_pointer.framesSincePress;
    // The press of a window drag settled where the finger landed: the pointer catches up with it.
    if (IsWindowDrag() && m_pointer.framesSincePress == m_settings.dragSettleFrames)
        m_host.MovePointer(m_pointer.current);

    if (!m_pointer.fingerDown)
    {
        if (m_pointer.held)
        {
            if (IsReleaseDue())
            {
                ReleaseHeld();
                FinishPointer();
            }
            return;
        }
        if (m_pointer.tapOwed)
        {
            if (CanPress())
                Press(PointerButton::Left);
            return;
        }
        FinishPointer();
        return;
    }

    if (m_pointer.dragOwed && CanPress())
    {
        m_pointer.dragOwed = false;
        Press(PointerButton::Left);
    }
    // On the world the button goes down once the pointer has rested, and stays down.
    if (!m_pointer.overUi && !m_pointer.held && !m_pointer.holdHandled && CanPress())
        Press(PointerButton::Left);

    UpdatePointerHold(nowMs);
}

void GestureRecognizer::UpdatePointerHold(double nowMs)
{
    if (m_pointer.moved || m_pointer.holdHandled)
        return;
    const double heldMs = nowMs - m_pointer.downMs;

    if (!m_pointer.overUi)
    {
        if (m_host.IsPointerOverCharacter())
            m_pointer.sawCharacter = true;
        if (m_pointer.held == PointerButton::Left && heldMs >= m_settings.worldRightClickMs && m_pointer.sawCharacter)
        {
            m_pointer.holdHandled = true;
            ReleaseHeld();
            Press(PointerButton::Right);
        }
        return;
    }

    if (m_pointer.held)
        return;
    if (heldMs >= m_settings.uiRightClickMs && CanPress())
    {
        m_pointer.holdHandled = true;
        Press(PointerButton::Right);
        return;
    }
    if (heldMs >= m_settings.inspectMs)
        m_pointer.inspecting = true;
}

void GestureRecognizer::Press(PointerButton button)
{
    m_host.PressButton(button);
    m_pointer.held = button;
    m_pointer.framesSincePress = 0;
    m_pointer.tapOwed = false;
}

void GestureRecognizer::ReleaseHeld()
{
    if (!m_pointer.held)
        return;
    const PointerButton button = *m_pointer.held;
    m_pointer.held.reset();
    m_host.ReleaseButton(button);
}

void GestureRecognizer::FinishPointer()
{
    m_pointer = {};
    m_mode = Mode::Idle;
    m_host.LeavePointer();
}

bool GestureRecognizer::CanPress() const
{
    return m_pointer.framesSinceDown >= m_settings.hoverFrames;
}

bool GestureRecognizer::IsWindowDrag() const
{
    return m_pointer.overUi && m_pointer.moved && m_pointer.held == PointerButton::Left;
}

bool GestureRecognizer::IsDragSettled() const
{
    return !IsWindowDrag() || m_pointer.framesSincePress >= m_settings.dragSettleFrames;
}

bool GestureRecognizer::IsReleaseDue() const
{
    // A drag's pointer reaches the finger on its settle frame; it goes up the frame after.
    const int framesDown = IsWindowDrag() ? m_settings.dragSettleFrames + 1 : 1;
    return m_pointer.framesSincePress >= framesDown;
}

bool GestureRecognizer::HasMovedBeyondSlop(Point at) const
{
    return Distance(m_pointer.start, at) > m_settings.slop;
}
} // namespace Core::Input::Touch
