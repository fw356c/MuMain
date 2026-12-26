// Turns fingers on a touch screen into the mouse and camera input the game understands, free of
// SDL and of game state so it can be unit-tested. TouchInput.cpp feeds it SDL's finger events and
// carries out what it asks of its host (docs/touch-controls.md describes the gestures).
//
// One finger is the mouse pointer. On a window (the UI) a tap is a left click, a drag presses at the
// start and moves (on a list that scrolls, the list follows the finger instead and glides on after a
// flick), holding still shows what the pointer is over (an item's tooltip) and holding longer is a
// right click. On the world the left
// button goes down at once and stays down while the finger does (MU walks towards a held pointer),
// and holding still on a character turns it into the right button (the selected skill at that
// character), except on another player, where it opens the player's menu instead. A second finger turns the pair into a
// camera gesture (pinch zooms, a twist orbits, a tap of both resets the view) or, when the first finger started on a
// window, into scrolling.
#pragma once

#include "Core/Input/TouchFling.h"
#include "Core/Input/TouchScrollAxis.h"
#include "Core/Input/TouchVelocityTracker.h"

#include <cstdint>
#include <optional>

namespace Core::Input::Touch
{
struct Point
{
    float x = 0.0f;
    float y = 0.0f;
};

enum class PointerButton : std::uint8_t
{
    Left,
    Right,
};

using FingerId = std::uint64_t;

// What a finger holding still on the world was last over.
enum class WorldHoldTarget : std::uint8_t
{
    Nothing,
    // A monster, an NPC: anything the right button casts the skill at.
    Character,
    // Another player, whose commands a hold offers (IGestureHost::IsPointerOverPlayer).
    Player,
};

// What a long hold on the world does.
enum class WorldHoldAction : std::uint8_t
{
    // Nothing more: the hero keeps walking towards the finger.
    None,
    // The left button turns into the right one: the selected skill, again and again.
    SkillAtCharacter,
    // The left button goes up and the player's menu opens (IGestureHost::HoldOnPlayer).
    PlayerMenu,
};

[[nodiscard]] WorldHoldAction WorldHoldActionFor(WorldHoldTarget target);

// What the recognizer asks for. Positions are in window coordinates.
class IGestureHost
{
public:
    virtual ~IGestureHost() = default;

    virtual void MovePointer(Point at) = 0;
    virtual void PressButton(PointerButton button) = 0;
    virtual void ReleaseButton(PointerButton button) = 0;
    // The pointer leaves: nothing stays hovered once the finger is gone.
    virtual void LeavePointer() = 0;
    // Wheel notches at a point; positive scrolls up, as a wheel turned away from the player does.
    virtual void Scroll(Point at, int notches) = 0;
    // Zoom steps; positive zooms in.
    virtual void Zoom(int steps) = 0;
    // Degrees to turn the camera around the hero, and to tilt it.
    virtual void Orbit(float yawDegrees, float pitchDegrees) = 0;
    virtual void ResetCamera() = 0;

    // Asked right after MovePointer: whether the pointer is over a window rather than the world.
    [[nodiscard]] virtual bool IsPointerOverUi() const = 0;
    // Whether the pointer is over a character the right button would aim the skill at.
    [[nodiscard]] virtual bool IsPointerOverCharacter() const = 0;
    // Asked with IsPointerOverCharacter: whether that character is another player, on whom a hold
    // opens the player's menu rather than casting the skill.
    [[nodiscard]] virtual bool IsPointerOverPlayer() const
    {
        return false;
    }
    // A finger held still on another player (WorldHoldAction::PlayerMenu); its left button is up.
    virtual void HoldOnPlayer() {}
    // Asked right after MovePointer on a window: the axes along which a list or box under the
    // pointer scrolls, so that one finger dragging there scrolls it instead of pressing and dragging.
    [[nodiscard]] virtual ScrollAxes ScrollableAxesUnderPointer() const = 0;
    // Asked while a finger holds still on a window: whether a long hold there is a right click. Over an item, whose
    // actions a tap offers, a hold only shows what it is.
    [[nodiscard]] virtual bool HoldRightClicksUnderPointer() const
    {
        return true;
    }
    // Asked while a finger holds still on a window: whether the hold shows what is under the pointer (and the lift
    // that follows clicks nothing). False while an item is being placed: a finger resting on the cell it goes to
    // still drops it there when lifted, however long it rested.
    [[nodiscard]] virtual bool HoldInspectsUnderPointer() const
    {
        return true;
    }
    // Asked when a finger lands on a window but on nothing that takes a tap there (the space between
    // a window's buttons): the point inside the nearest thing that does, within `radius` window units,
    // which the finger's tap then presses. None: the tap goes where the finger is.
    [[nodiscard]] virtual std::optional<Point> TapTargetNear(Point /*at*/, float /*radius*/) const
    {
        return std::nullopt;
    }

    // A one-finger drag scrolls, along `axis`, the innermost list or box under `at` (where the finger
    // landed and the pointer still is) that scrolls that way; false when there is none after all.
    virtual bool BeginContentScroll(Point at, ScrollAxis axis) = 0;
    // Moves that content with the finger by `distance` window units along the axis (positive: the
    // finger moved down or right, so the content does too) and returns how far it really moved: less,
    // or nothing, at its end.
    virtual float ScrollContent(float distance) = 0;
    // The drag and its glide are over.
    virtual void EndContentScroll() = 0;
};

// Distances are window units, times milliseconds. TouchInput.cpp scales the distances to the
// window, so a gesture takes the same finger travel on every screen.
struct GestureSettings
{
    // Frames the pointer rests on its target before a press: an item grid picks up only an item it
    // saw hovered, as with a real mouse (SyntheticInput.cpp waits as long).
    int hoverFrames = 2;
    // Frames a drag on a window keeps the pressed pointer where the finger landed before it follows
    // the finger: a window that acts on the press (an item grid picking up an item) sees it there,
    // as with a mouse pressed and then moved.
    int dragSettleFrames = 2;
    // Travel under which a finger still counts as held still.
    float slop = 14.0f;
    // How far from a small button (a window's close mark, a pager arrow) a finger that landed beside it
    // still taps it (IGestureHost::TapTargetNear): the hit area a finger needs, around what the art
    // draws smaller.
    float tapTargetRadius = 12.0f;
    // Holding still on a window this long shows what the pointer is over, and the release that
    // follows clicks nothing.
    double inspectMs = 450.0;
    // Holding still on a window this long is a right click (not over an item: HoldRightClicksUnderPointer).
    double uiRightClickMs = 1000.0;
    // Holding still on a character this long turns the left button into the right one, or on
    // another player opens the player's menu.
    double worldRightClickMs = 450.0;
    // Two fingers lifted within this time of the second landing, without moving, are a tap.
    double twoFingerTapMs = 300.0;
    // How far apart the fingers move, as a fraction of where they started, for one zoom step.
    float zoomStepFraction = 0.18f;
    // Twist, in degrees, before the camera starts to orbit; avoids orbiting on every pinch.
    float orbitStartDegrees = 12.0f;
    // Degrees the camera tilts per window unit the fingers move up or down together.
    float pitchDegreesPerUnit = 0.25f;
    // Travel of both fingers for one wheel notch when scrolling a window.
    float scrollUnitsPerNotch = 24.0f;
    // How a list glides on after a flick.
    FlingSettings fling;
};

class GestureRecognizer
{
public:
    explicit GestureRecognizer(IGestureHost& host, GestureSettings settings = {});

    void SetSettings(const GestureSettings& settings)
    {
        m_settings = settings;
    }

    void FingerDown(FingerId finger, Point at, double nowMs);
    void FingerMove(FingerId finger, Point at, double nowMs);
    void FingerUp(FingerId finger, Point at, double nowMs);
    // The system took the finger away (a notification shade, a call): no click, buttons released.
    void FingerCancel(FingerId finger);
    // Once a rendered frame, before the game reads its input.
    void Update(double nowMs);
    // Releases whatever is held and forgets every finger.
    void Reset();

    // Whether a finger holds still on a window to look at what it is over.
    [[nodiscard]] bool IsInspecting() const;
    // A tap on a window, in the frame its left press is in (Update pressed it): where the press went (where the
    // finger landed, or the button beside it). Once; none in any other frame, after a drag, a hold or on the world.
    [[nodiscard]] std::optional<Point> TakeUiTap();
    // Whether no finger is down and nothing is waiting for a frame (a list gliding is).
    [[nodiscard]] bool IsIdle() const
    {
        return m_mode == Mode::Idle && !m_fling.IsActive();
    }

private:
    enum class Mode : std::uint8_t
    {
        Idle,
        // One finger is the mouse.
        Pointer,
        // Two fingers zoom, orbit or scroll.
        TwoFinger,
        // A two-finger gesture ended with one finger still down; it is ignored until lifted.
        Draining,
    };

    struct PointerState
    {
        FingerId finger = 0;
        Point start;
        Point current;
        // Where the pointer was last sent (MovePointer): where a press goes down.
        Point aim;
        double downMs = 0.0;
        int framesSinceDown = 0;
        int framesSincePress = 0;
        bool fingerDown = false;
        bool overUi = false;
        bool moved = false;
        // The hold turned into the right button: nothing more happens until the finger lifts.
        bool holdHandled = false;
        // Held still on a window long enough to show what the pointer is over.
        bool inspecting = false;
        // The finger went up before the press could be sent: press and release still owed.
        bool tapOwed = false;
        // The finger moved off its start on a window before the press could be sent.
        bool dragOwed = false;
        // It landed beside a button, and the pointer went to the button (TapTargetNear): a drag goes
        // back to where the finger is.
        bool onTapTarget = false;
        // It landed on a window that scrolls along these axes: a drag along one scrolls it rather
        // than pressing.
        ScrollAxes scrollAxes;
        // The drag is scrolling along this axis; lifting then clicks nothing.
        std::optional<ScrollAxis> scrollAxis;
        Point lastScrollAt;
        // It landed while a list was gliding and stopped it: a tap there clicks nothing, as on a phone.
        bool caughtFling = false;
        // The character last under the finger while it held still on the world: the hold turns into
        // the skill at it even if an item took its place (the monster died and dropped it), or into
        // the menu of the player who walked off meanwhile.
        WorldHoldTarget heldOver = WorldHoldTarget::Nothing;
        std::optional<PointerButton> held;
    };

    struct TwoFingerState
    {
        FingerId first = 0;
        FingerId second = 0;
        Point firstAt;
        Point secondAt;
        double startMs = 0.0;
        float startDistance = 0.0f;
        float startAngle = 0.0f;
        float lastAngle = 0.0f;
        float lastMidY = 0.0f;
        Point startMid;
        // Where the wheel scrolls: the window the first finger landed on.
        Point scrollAnchor;
        int zoomStepsSent = 0;
        float scrollCarry = 0.0f;
        bool scrolls = false;
        bool moved = false;
        bool orbiting = false;
        // Lifted quickly without moving: a tap of both fingers once the second lifts too.
        bool tapCandidate = false;
    };

    void BeginPointer(FingerId finger, Point at, double nowMs);
    // A finger landed on a window beside a button: the pointer goes to the button, for a tap.
    void AimAtTapTarget(Point at);
    void BeginTwoFinger(FingerId second, Point at, double nowMs);
    void MovePointerFinger(Point at, double nowMs);
    void MoveTwoFinger(FingerId finger, Point at);
    void LiftPointerFinger(Point at, double nowMs);
    void LiftTwoFingerFinger(FingerId finger, double nowMs);
    void UpdatePointer(double nowMs);
    void UpdatePointerHold(double nowMs);
    void UpdateWorldHold(double heldMs);
    void ApplyZoom(float distance);
    void ApplyOrbit(float angle, float midY);
    void ApplyScroll(Point mid);
    // Starts scrolling the content under the finger once a drag passed the slop, if it scrolls that way.
    bool TryBeginContentScroll(Point at, double nowMs);
    void ScrollWithFinger(Point at, double nowMs);
    // The finger that scrolled lifted: the content glides on at its speed, or stops.
    void ReleaseContentScroll(Point at, double nowMs);
    void UpdateFling(double nowMs);
    // Ends the drag's or the glide's scrolling, if any.
    void StopContentScroll();
    // Sends the pointer to `at`, where the next press goes down.
    void AimPointer(Point at);
    // The left press of a tap, reported as a tap on a window when it is on one (TakeUiTap).
    void PressTap();
    void Press(PointerButton button);
    void ReleaseHeld();
    void FinishPointer();
    [[nodiscard]] bool CanPress() const;
    // A left press on a window that the finger moved from: a drag of a slider, a scroll bar or an item.
    [[nodiscard]] bool IsWindowDrag() const;
    // The pointer of a window drag follows the finger once the press settled where it landed.
    [[nodiscard]] bool IsDragSettled() const;
    // The held button can go up: the game saw it down, and a drag's pointer reached the finger.
    [[nodiscard]] bool IsReleaseDue() const;
    [[nodiscard]] bool HasMovedBeyondSlop(Point at) const;

    IGestureHost& m_host;
    GestureSettings m_settings;
    Mode m_mode = Mode::Idle;
    PointerState m_pointer;
    TwoFingerState m_pair;
    FingerId m_drainingFinger = 0;
    VelocityTracker m_scrollVelocity;
    Fling m_fling;
    // The host holds a content scroll open (a drag or its glide).
    bool m_contentScrollOpen = false;
    // The tap on a window whose press this frame holds (TakeUiTap).
    std::optional<Point> m_uiTap;
};
} // namespace Core::Input::Touch
