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
// A glide that moves the content less than this per frame has reached the content's end.
constexpr float StalledScrollUnits = 0.01f;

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

WorldHoldAction WorldHoldActionFor(WorldHoldTarget target)
{
    switch (target)
    {
    case WorldHoldTarget::Character:
        return WorldHoldAction::SkillAtCharacter;
    case WorldHoldTarget::Player:
        return WorldHoldAction::PlayerMenu;
    case WorldHoldTarget::Nothing:
        break;
    }
    return WorldHoldAction::None;
}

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

void GestureRecognizer::FingerMove(FingerId finger, Point at, double nowMs)
{
    if (m_mode == Mode::Pointer && m_pointer.fingerDown && finger == m_pointer.finger)
    {
        MovePointerFinger(at, nowMs);
        return;
    }
    if (m_mode == Mode::TwoFinger && (finger == m_pair.first || finger == m_pair.second))
        MoveTwoFinger(finger, at);
}

void GestureRecognizer::FingerUp(FingerId finger, Point at, double nowMs)
{
    if (m_mode == Mode::Pointer && m_pointer.fingerDown && finger == m_pointer.finger)
    {
        LiftPointerFinger(at, nowMs);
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
        StopContentScroll();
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
    // A tap on a window is reported for the frame its press is in, and no longer.
    m_uiTap.reset();
    UpdateFling(nowMs);
    if (m_mode == Mode::Pointer)
        UpdatePointer(nowMs);
}

void GestureRecognizer::Reset()
{
    StopContentScroll();
    if (m_mode == Mode::Pointer)
    {
        ReleaseHeld();
        FinishPointer();
    }
    m_mode = Mode::Idle;
}

std::optional<Point> GestureRecognizer::TakeUiTap()
{
    const std::optional<Point> tap = m_uiTap;
    m_uiTap.reset();
    return tap;
}

bool GestureRecognizer::IsInspecting() const
{
    return m_mode == Mode::Pointer && m_pointer.fingerDown && m_pointer.inspecting && !m_pointer.held;
}

void GestureRecognizer::BeginPointer(FingerId finger, Point at, double nowMs)
{
    // A finger landing on a gliding list stops it there.
    const bool caughtFling = m_fling.IsActive();
    StopContentScroll();

    m_pointer = {};
    m_pointer.caughtFling = caughtFling;
    m_pointer.finger = finger;
    m_pointer.start = at;
    m_pointer.current = at;
    m_pointer.downMs = nowMs;
    m_pointer.fingerDown = true;
    m_mode = Mode::Pointer;
    AimPointer(at);
    m_pointer.overUi = m_host.IsPointerOverUi();
    if (!m_pointer.overUi)
        return;
    m_pointer.scrollAxes = m_host.ScrollableAxesUnderPointer();
    AimAtTapTarget(at);
}

void GestureRecognizer::AimAtTapTarget(Point at)
{
    const std::optional<Point> target = m_host.TapTargetNear(at, m_settings.tapTargetRadius);
    if (!target)
        return;
    m_pointer.onTapTarget = true;
    AimPointer(*target);
}

void GestureRecognizer::BeginTwoFinger(FingerId second, Point at, double nowMs)
{
    // Whatever the first finger was doing ends without a click; a list it dragged stops.
    StopContentScroll();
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

void GestureRecognizer::MovePointerFinger(Point at, double nowMs)
{
    m_pointer.current = at;
    if (m_pointer.scrollAxis)
    {
        ScrollWithFinger(at, nowMs);
        return;
    }
    if (!m_pointer.moved && HasMovedBeyondSlop(at))
    {
        m_pointer.moved = true;
        // A drag is the finger's own: it starts where the finger landed, not on the button beside it.
        if (m_pointer.onTapTarget)
        {
            m_pointer.onTapTarget = false;
            AimPointer(m_pointer.start);
        }
        if (TryBeginContentScroll(at, nowMs))
            return;
    }

    // On the world the pointer follows the finger: the hero walks towards it, a held skill aims at it.
    if (!m_pointer.overUi)
    {
        AimPointer(at);
        return;
    }
    // A window drag's pointer stays where the press went down until the press settled there.
    if (m_pointer.held)
    {
        if (IsDragSettled())
            AimPointer(at);
        return;
    }
    if (!m_pointer.moved)
        return;

    // A drag on a window: the press goes down where the finger landed; the pointer follows it once
    // the press settled (UpdatePointer).
    if (!CanPress())
    {
        m_pointer.dragOwed = true;
        return;
    }
    Press(PointerButton::Left);
}

void GestureRecognizer::LiftPointerFinger(Point at, double nowMs)
{
    // A quick drag can lift before the button went down, away from its last move: the lift is its last move.
    if (m_pointer.overUi && !m_pointer.held && !m_pointer.scrollAxis && !m_pointer.holdHandled)
        MovePointerFinger(at, nowMs);
    m_pointer.fingerDown = false;
    if (m_pointer.held)
    {
        if (IsWindowDrag())
        {
            m_pointer.current = at;
            if (IsDragSettled())
                AimPointer(at);
        }
        // A button pressed this frame is released on the next, so the game sees it down once.
        if (IsReleaseDue())
        {
            ReleaseHeld();
            FinishPointer();
        }
        return;
    }
    // A drag that scrolled a list ends without clicking it; the list glides on.
    if (m_pointer.scrollAxis)
    {
        ReleaseContentScroll(at, nowMs);
        FinishPointer();
        return;
    }
    // A tap that stopped a gliding list only stopped it.
    if (m_pointer.caughtFling && !m_pointer.moved)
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
    // The hold opened a player's menu and let the button go: lifting clicks nothing.
    if (m_pointer.holdHandled)
    {
        FinishPointer();
        return;
    }
    // A tap: on a window where the finger landed, on the world where it was lifted. A drag on a window presses there
    // too, and the pointer follows to where the finger lifted (UpdatePointer).
    if (!m_pointer.overUi)
    {
        m_pointer.current = at;
        AimPointer(at);
    }
    // The press waits for the next frame's Update, right before the game reads its input, and goes up on the one
    // after: pressed here, between two frames, the next Update would let it go before the game saw it held.
    m_pointer.tapOwed = true;
    m_pointer.dragOwed = false;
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

bool GestureRecognizer::TryBeginContentScroll(Point at, double nowMs)
{
    if (!m_pointer.overUi || m_pointer.held || !m_pointer.scrollAxes.Any())
        return false;
    const std::optional<ScrollAxis> axis =
        LockScrollAxis(at.x - m_pointer.start.x, at.y - m_pointer.start.y, m_pointer.scrollAxes);
    if (!axis || !m_host.BeginContentScroll(m_pointer.start, *axis))
        return false;

    m_contentScrollOpen = true;
    m_pointer.scrollAxis = axis;
    m_pointer.dragOwed = false;
    // The content follows the finger from here on: the slop it travelled first moves nothing, so the
    // list does not jump when it starts.
    m_pointer.lastScrollAt = at;
    m_scrollVelocity.Reset();
    m_scrollVelocity.Add(nowMs, AlongAxis(at.x, at.y, *axis));
    return true;
}

void GestureRecognizer::ScrollWithFinger(Point at, double nowMs)
{
    const ScrollAxis axis = *m_pointer.scrollAxis;
    const float distance = AlongAxis(at.x - m_pointer.lastScrollAt.x, at.y - m_pointer.lastScrollAt.y, axis);
    m_pointer.lastScrollAt = at;
    // A finger at rest adds nothing: a lift long after the last move then flings nothing.
    if (distance == 0.0f)
        return;
    m_scrollVelocity.Add(nowMs, AlongAxis(at.x, at.y, axis));
    // The pointer stays where the finger landed; the content moves under it, as far as the finger did.
    m_host.ScrollContent(distance);
}

void GestureRecognizer::ReleaseContentScroll(Point at, double nowMs)
{
    ScrollWithFinger(at, nowMs);
    const float velocity = m_scrollVelocity.VelocityAt(nowMs);
    if (!m_fling.Start(velocity, nowMs, m_settings.fling))
        StopContentScroll();
}

void GestureRecognizer::UpdateFling(double nowMs)
{
    if (!m_fling.IsActive())
        return;
    const float distance = m_fling.Step(nowMs);
    const float moved = m_host.ScrollContent(distance);
    // The glide ends when it is slow enough, or at the content's end.
    const bool stalled = std::fabs(distance) > StalledScrollUnits && std::fabs(moved) < StalledScrollUnits;
    if (stalled || !m_fling.IsActive())
        StopContentScroll();
}

void GestureRecognizer::StopContentScroll()
{
    m_fling.Stop();
    if (!m_contentScrollOpen)
        return;
    m_contentScrollOpen = false;
    m_host.EndContentScroll();
}

void GestureRecognizer::UpdatePointer(double nowMs)
{
    ++m_pointer.framesSinceDown;
    if (m_pointer.held)
        ++m_pointer.framesSincePress;
    // The press of a window drag settled where the finger landed: the pointer catches up with it.
    if (IsWindowDrag() && m_pointer.framesSincePress == m_settings.dragSettleFrames)
        AimPointer(m_pointer.current);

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
                PressTap();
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

// A finger holding still on the world: on a character long enough, the skill at it or a player's menu.
void GestureRecognizer::UpdateWorldHold(double heldMs)
{
    if (m_host.IsPointerOverCharacter())
        m_pointer.heldOver = m_host.IsPointerOverPlayer() ? WorldHoldTarget::Player : WorldHoldTarget::Character;
    if (m_pointer.held != PointerButton::Left || heldMs < m_settings.worldRightClickMs)
        return;
    switch (WorldHoldActionFor(m_pointer.heldOver))
    {
    case WorldHoldAction::SkillAtCharacter:
        m_pointer.holdHandled = true;
        ReleaseHeld();
        Press(PointerButton::Right);
        break;
    case WorldHoldAction::PlayerMenu:
        m_pointer.holdHandled = true;
        ReleaseHeld();
        m_host.HoldOnPlayer();
        break;
    case WorldHoldAction::None:
        break;
    }
}

void GestureRecognizer::UpdatePointerHold(double nowMs)
{
    if (m_pointer.moved || m_pointer.holdHandled)
        return;
    const double heldMs = nowMs - m_pointer.downMs;

    if (!m_pointer.overUi)
    {
        UpdateWorldHold(heldMs);
        return;
    }

    if (m_pointer.held)
        return;
    if (heldMs >= m_settings.uiRightClickMs && CanPress() && m_host.HoldRightClicksUnderPointer())
    {
        m_pointer.holdHandled = true;
        Press(PointerButton::Right);
        return;
    }
    if (heldMs >= m_settings.inspectMs && m_host.HoldInspectsUnderPointer())
        m_pointer.inspecting = true;
}

void GestureRecognizer::PressTap()
{
    Press(PointerButton::Left);
    if (m_pointer.overUi && !m_pointer.moved)
        m_uiTap = m_pointer.aim;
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

void GestureRecognizer::AimPointer(Point at)
{
    m_pointer.aim = at;
    m_host.MovePointer(at);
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
