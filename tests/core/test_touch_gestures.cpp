// The touch gesture recognizer (Core/Input/TouchGestures.h) against a recording host: which mouse
// and camera input each finger gesture turns into, frame by frame.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "touch_gestures"

#include "doctest.h"

#include "Core/Input/TouchGestures.h"

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

using namespace Core::Input::Touch;

namespace
{
class RecordingHost : public IGestureHost
{
public:
    std::vector<std::string> log;
    bool overUi = false;
    bool overCharacter = false;
    bool overPlayer = false;
    int playerMenus = 0;
    bool holdRightClicks = true;
    bool holdInspects = true;
    ScrollAxes scrollAxes;
    // The content a drag scrolls: its offset follows the finger (positive when moved down or right)
    // between the two ends, as a list's scroll position does, inverted.
    float contentOffset = 0.0f;
    float contentMin = -10000.0f;
    float contentMax = 10000.0f;
    std::optional<ScrollAxis> scrollingAxis;
    bool acceptsScroll = true;
    int contentScrollsBegun = 0;
    int contentScrollsEnded = 0;
    int zoomSteps = 0;
    float yaw = 0.0f;
    float pitch = 0.0f;
    int notches = 0;
    int resets = 0;
    // Where TapTargetNear() sends a finger that lands on a window; none: nowhere.
    std::optional<Point> tapTarget;
    mutable float askedRadius = 0.0f;
    // Where the pointer went, in order.
    std::vector<Point> moves;

    void MovePointer(Point at) override
    {
        log.push_back("move");
        moves.push_back(at);
    }
    void PressButton(PointerButton button) override
    {
        log.push_back(button == PointerButton::Left ? "press-left" : "press-right");
    }
    void ReleaseButton(PointerButton button) override
    {
        log.push_back(button == PointerButton::Left ? "release-left" : "release-right");
    }
    void LeavePointer() override
    {
        log.push_back("leave");
    }
    void Scroll(Point, int count) override
    {
        notches += count;
    }
    void Zoom(int steps) override
    {
        zoomSteps += steps;
    }
    void Orbit(float yawDegrees, float pitchDegrees) override
    {
        yaw += yawDegrees;
        pitch += pitchDegrees;
    }
    void ResetCamera() override
    {
        ++resets;
    }
    bool IsPointerOverUi() const override
    {
        return overUi;
    }
    bool IsPointerOverCharacter() const override
    {
        return overCharacter;
    }
    bool IsPointerOverPlayer() const override
    {
        return overPlayer;
    }
    void HoldOnPlayer() override
    {
        ++playerMenus;
        log.push_back("player-menu");
    }
    ScrollAxes ScrollableAxesUnderPointer() const override
    {
        return scrollAxes;
    }
    bool HoldRightClicksUnderPointer() const override
    {
        return holdRightClicks;
    }
    bool HoldInspectsUnderPointer() const override
    {
        return holdInspects;
    }
    std::optional<Point> TapTargetNear(Point, float radius) const override
    {
        askedRadius = radius;
        return tapTarget;
    }
    bool BeginContentScroll(Point, ScrollAxis axis) override
    {
        if (!acceptsScroll)
            return false;
        scrollingAxis = axis;
        ++contentScrollsBegun;
        return true;
    }
    float ScrollContent(float distance) override
    {
        const float before = contentOffset;
        contentOffset = std::clamp(contentOffset + distance, contentMin, contentMax);
        return contentOffset - before;
    }
    void EndContentScroll() override
    {
        scrollingAxis.reset();
        ++contentScrollsEnded;
    }

    // The log without the pointer moves, which every gesture has many of.
    std::vector<std::string> Buttons() const
    {
        std::vector<std::string> buttons;
        for (const std::string& entry : log)
        {
            if (entry != "move")
                buttons.push_back(entry);
        }
        return buttons;
    }
};

constexpr FingerId First = 1;
constexpr FingerId Second = 2;
constexpr double FrameMs = 16.0;

// Runs frames until `untilMs`, one Update per frame, and returns the time reached.
double RunFrames(GestureRecognizer& recognizer, double fromMs, double untilMs)
{
    double now = fromMs;
    while (now < untilMs)
    {
        now += FrameMs;
        recognizer.Update(now);
    }
    return now;
}

using Log = std::vector<std::string>;
} // namespace

TEST_CASE("A tap on a window clicks once the pointer has rested on it")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    CHECK(host.Buttons().empty());
    recognizer.FingerUp(First, {101, 100}, 5);
    // Lifted before the hover frames: the press waits for them.
    CHECK(host.Buttons().empty());
    RunFrames(recognizer, 5, 5 + FrameMs * 4);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
    CHECK(recognizer.IsIdle());
}

TEST_CASE("A tap beside a small button on a window presses the button")
{
    RecordingHost host;
    host.overUi = true;
    host.tapTarget = Point{110, 96};
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    CHECK(host.askedRadius == GestureSettings{}.tapTargetRadius);
    recognizer.FingerUp(First, {101, 100}, 5);
    RunFrames(recognizer, 5, 5 + FrameMs * 4);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
    REQUIRE(host.moves.size() == 2);
    // The press went down where the pointer last moved: on the button.
    CHECK(host.moves.back().x == 110.0f);
    CHECK(host.moves.back().y == 96.0f);
}

TEST_CASE("A drag that starts beside a button starts where the finger landed")
{
    RecordingHost host;
    host.overUi = true;
    host.tapTarget = Point{110, 96};
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {100, 160}, now);
    CHECK(host.Buttons() == Log{"press-left"});
    // Back to the finger before the press: the drag is the finger's, not the button's.
    REQUIRE(host.moves.size() >= 3);
    CHECK(host.moves[2].x == 100.0f);
    CHECK(host.moves[2].y == 100.0f);
}

TEST_CASE("A tap on the world is never moved to a window's button")
{
    RecordingHost host;
    host.tapTarget = Point{110, 96};
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    CHECK(host.askedRadius == 0.0f);
    REQUIRE(host.moves.size() == 1);
    CHECK(host.moves[0].x == 100.0f);
}

TEST_CASE("The press and release of a tap fall in different frames")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerUp(First, {100, 100}, now);
    // Lifted between two frames: the press waits for the next frame, which the game then sees it held in. Pressed
    // at once, the next frame would let it go before the game read its input.
    CHECK(host.Buttons().empty());
    recognizer.Update(now + FrameMs);
    CHECK(host.Buttons() == Log{"press-left"});
    recognizer.Update(now + FrameMs * 2);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
}

TEST_CASE("A tap on a window is reported once, in the frame of its press, where the press went")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 120}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    CHECK_FALSE(recognizer.TakeUiTap());
    // The finger slid a little: still a tap, at the point where it landed.
    recognizer.FingerUp(First, {104, 123}, now);
    CHECK_FALSE(recognizer.TakeUiTap());
    now += FrameMs;
    recognizer.Update(now);
    REQUIRE(host.Buttons() == Log{"press-left"});
    const std::optional<Point> tap = recognizer.TakeUiTap();
    REQUIRE(tap);
    CHECK(tap->x == 100.0f);
    CHECK(tap->y == 120.0f);
    CHECK_FALSE(recognizer.TakeUiTap());
}

TEST_CASE("A quick tap on a window is reported in the frame its owed press goes down")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    recognizer.FingerUp(First, {100, 100}, 5);
    double now = 5;
    while (host.Buttons().empty() && now < 200)
    {
        CHECK_FALSE(recognizer.TakeUiTap());
        now += FrameMs;
        recognizer.Update(now);
    }
    CHECK(host.Buttons() == Log{"press-left"});
    CHECK(recognizer.TakeUiTap());
}

TEST_CASE("A tap beside a small button is reported at the button")
{
    RecordingHost host;
    host.overUi = true;
    host.tapTarget = Point{110, 96};
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerUp(First, {100, 100}, now);
    recognizer.Update(now + FrameMs);
    const std::optional<Point> tap = recognizer.TakeUiTap();
    REQUIRE(tap);
    CHECK(tap->x == 110.0f);
    CHECK(tap->y == 96.0f);
}

TEST_CASE("A tap nobody took is gone in the next frame")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerUp(First, {100, 100}, now);
    now += FrameMs;
    recognizer.Update(now);
    recognizer.Update(now + FrameMs);
    CHECK_FALSE(recognizer.TakeUiTap());
}

TEST_CASE("A tap on the world, a drag, a hold or a scroll on a window reports no tap on a window")
{
    SUBCASE("a tap on the world")
    {
        RecordingHost host;
        GestureRecognizer recognizer(host);
        recognizer.FingerDown(First, {100, 100}, 0);
        recognizer.FingerUp(First, {100, 100}, 5);
        for (double now = 5; now < 200; now += FrameMs)
        {
            recognizer.Update(now);
            CHECK_FALSE(recognizer.TakeUiTap());
        }
        CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
    }
    SUBCASE("a drag on a window")
    {
        RecordingHost host;
        host.overUi = true;
        GestureRecognizer recognizer(host);
        recognizer.FingerDown(First, {100, 100}, 0);
        double now = RunFrames(recognizer, 0, FrameMs * 3);
        recognizer.FingerMove(First, {100, 160}, now);
        for (int frame = 0; frame < 4; ++frame)
        {
            now += FrameMs;
            recognizer.Update(now);
            CHECK_FALSE(recognizer.TakeUiTap());
        }
        recognizer.FingerUp(First, {100, 160}, now);
        RunFrames(recognizer, now, now + FrameMs * 4);
        CHECK_FALSE(recognizer.TakeUiTap());
    }
    SUBCASE("a hold on a window")
    {
        RecordingHost host;
        host.overUi = true;
        GestureRecognizer recognizer(host);
        recognizer.FingerDown(First, {100, 100}, 0);
        const double now = RunFrames(recognizer, 0, 600);
        recognizer.FingerUp(First, {100, 100}, now);
        for (double at = now; at < now + 100; at += FrameMs)
        {
            recognizer.Update(at);
            CHECK_FALSE(recognizer.TakeUiTap());
        }
    }
    SUBCASE("a scroll of a list")
    {
        RecordingHost host;
        host.overUi = true;
        host.scrollAxes.vertical = true;
        GestureRecognizer recognizer(host);
        recognizer.FingerDown(First, {100, 100}, 0);
        double now = RunFrames(recognizer, 0, FrameMs * 3);
        recognizer.FingerMove(First, {100, 160}, now);
        recognizer.FingerUp(First, {100, 160}, now + FrameMs);
        for (int frame = 0; frame < 4; ++frame)
        {
            now += FrameMs;
            recognizer.Update(now);
            CHECK_FALSE(recognizer.TakeUiTap());
        }
    }
}

TEST_CASE("Holding a finger on the world keeps the left button down until it lifts")
{
    RecordingHost host;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    CHECK(host.Buttons() == Log{"press-left"});
    // Walking towards the finger as it slides.
    recognizer.FingerMove(First, {400, 320}, now);
    now = RunFrames(recognizer, now, 2000);
    CHECK(host.Buttons() == Log{"press-left"});
    recognizer.FingerUp(First, {400, 320}, now);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
}

TEST_CASE("Holding still on a character turns the left button into the right one")
{
    RecordingHost host;
    host.overCharacter = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    double now = RunFrames(recognizer, 0, 600);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "press-right"});
    recognizer.FingerUp(First, {300, 300}, now);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "press-right", "release-right", "leave"});
}

TEST_CASE("A long hold on the world casts at a character, opens a player's menu, and only walks on the ground")
{
    CHECK(WorldHoldActionFor(WorldHoldTarget::Character) == WorldHoldAction::SkillAtCharacter);
    CHECK(WorldHoldActionFor(WorldHoldTarget::Player) == WorldHoldAction::PlayerMenu);
    CHECK(WorldHoldActionFor(WorldHoldTarget::Nothing) == WorldHoldAction::None);
}

TEST_CASE("Holding still on another player opens their menu instead of casting the skill")
{
    RecordingHost host;
    host.overCharacter = true;
    host.overPlayer = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    double now = RunFrames(recognizer, 0, 600);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "player-menu"});
    now = RunFrames(recognizer, now, 1500);
    CHECK(host.playerMenus == 1);
    recognizer.FingerUp(First, {300, 300}, now);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "player-menu", "leave"});
}

TEST_CASE("A player who walks away from under a held finger still gets the menu")
{
    RecordingHost host;
    host.overCharacter = true;
    host.overPlayer = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    double now = RunFrames(recognizer, 0, 200);
    host.overCharacter = false;
    host.overPlayer = false;
    RunFrames(recognizer, now, 600);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "player-menu"});
}

TEST_CASE("A monster that steps under a finger held on a player turns the hold into the skill")
{
    RecordingHost host;
    host.overCharacter = true;
    host.overPlayer = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    double now = RunFrames(recognizer, 0, 200);
    host.overPlayer = false;
    RunFrames(recognizer, now, 600);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "press-right"});
    CHECK(host.playerMenus == 0);
}

TEST_CASE("A tap on a player is a click, not their menu")
{
    RecordingHost host;
    host.overCharacter = true;
    host.overPlayer = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 4);
    recognizer.FingerUp(First, {300, 300}, now);
    RunFrames(recognizer, now, now + FrameMs * 4);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
    CHECK(host.playerMenus == 0);
}

TEST_CASE("Holding still on the bare ground only walks")
{
    RecordingHost host;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    RunFrames(recognizer, 0, 1500);
    CHECK(host.Buttons() == Log{"press-left"});
}

TEST_CASE("A finger that slides on a character keeps the left button")
{
    RecordingHost host;
    host.overCharacter = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {360, 300}, now);
    RunFrames(recognizer, now, 1000);
    CHECK(host.Buttons() == Log{"press-left"});
}

TEST_CASE("Holding still on a window inspects, and lifting then clicks nothing")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, 600);
    CHECK(recognizer.IsInspecting());
    recognizer.FingerUp(First, {100, 100}, now);
    CHECK(host.Buttons() == Log{"leave"});
    CHECK_FALSE(recognizer.IsInspecting());
}

TEST_CASE("Holding longer on a window is a right click")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, 1100);
    CHECK(host.Buttons() == Log{"press-right"});
    recognizer.FingerUp(First, {100, 100}, now);
    CHECK(host.Buttons() == Log{"press-right", "release-right", "leave"});
}

TEST_CASE("Holding long on an item only shows what it is, and lifting then clicks nothing")
{
    RecordingHost host;
    host.overUi = true;
    host.holdRightClicks = false;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, 1500);
    CHECK(recognizer.IsInspecting());
    recognizer.FingerUp(First, {100, 100}, now);
    CHECK(host.Buttons() == Log{"leave"});
}

TEST_CASE("While an item is placed, a finger resting on a window still taps where it lifts")
{
    RecordingHost host;
    host.overUi = true;
    host.holdRightClicks = false;
    host.holdInspects = false;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, 1500);
    CHECK_FALSE(recognizer.IsInspecting());
    CHECK(host.Buttons().empty());
    recognizer.FingerUp(First, {100, 100}, now);
    CHECK(host.Buttons().empty());
    recognizer.Update(now + FrameMs);
    CHECK(host.Buttons() == Log{"press-left"});
    RunFrames(recognizer, now + FrameMs, now + FrameMs * 3);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
}

TEST_CASE("A drag on a window presses where the finger landed and follows it")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    host.log.clear();
    recognizer.FingerMove(First, {160, 100}, now);
    CHECK(host.log == Log{"press-left"});
    // The press settles where the finger landed for two frames, then the pointer follows.
    recognizer.Update(now += FrameMs);
    CHECK(host.log == Log{"press-left"});
    recognizer.Update(now += FrameMs);
    CHECK(host.log == Log{"press-left", "move"});
    recognizer.FingerMove(First, {200, 100}, now);
    CHECK(host.log.back() == "move");
    now = RunFrames(recognizer, now, now + FrameMs);
    recognizer.FingerUp(First, {200, 100}, now);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
}

TEST_CASE("A drag on a window that starts at once hovers, presses where it landed, then follows")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    recognizer.FingerMove(First, {160, 100}, 1);
    recognizer.FingerMove(First, {220, 100}, 2);
    // Only the landing's hover so far.
    CHECK(host.log == Log{"move"});
    double now = 2;
    recognizer.Update(now += FrameMs);
    CHECK(host.log == Log{"move"});
    recognizer.Update(now += FrameMs);
    CHECK(host.log == Log{"move", "press-left"});
    recognizer.Update(now += FrameMs);
    CHECK(host.log == Log{"move", "press-left"});
    recognizer.Update(now += FrameMs);
    CHECK(host.log == Log{"move", "press-left", "move"});
    recognizer.FingerUp(First, {220, 100}, now);
    recognizer.Update(now + FrameMs);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
}

TEST_CASE("A quick drag on a window lifted before the press settled still ends where it was lifted")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {160, 100}, now);
    recognizer.FingerUp(First, {200, 100}, now);
    host.log.clear();
    now = RunFrames(recognizer, now, now + FrameMs * 6);
    // The pointer reaches where the finger lifted, and the button goes up the frame after.
    CHECK(host.log == Log{"move", "release-left", "leave"});
    CHECK(recognizer.IsIdle());
}

TEST_CASE("A drag on a window over before its press went down still goes from end to end")
{
    // With the finger's moves reported, and with only the place it lifted at.
    for (const bool reportsMove : {true, false})
    {
        CAPTURE(reportsMove);
        RecordingHost host;
        host.overUi = true;
        GestureRecognizer recognizer(host);

        recognizer.FingerDown(First, {100, 100}, 0);
        if (reportsMove)
            recognizer.FingerMove(First, {160, 100}, 1);
        recognizer.FingerUp(First, {200, 100}, 2);
        CHECK(host.log == Log{"move"});
        double now = 2;
        bool reportedTap = false;
        for (int frame = 0; frame < 8; ++frame)
        {
            recognizer.Update(now += FrameMs);
            reportedTap |= recognizer.TakeUiTap().has_value();
        }
        CHECK(host.log == Log{"move", "press-left", "move", "release-left", "leave"});
        CHECK(host.moves.front().x == 100.0f);
        CHECK(host.moves.back().x == 200.0f);
        CHECK_FALSE(reportedTap);
        CHECK(recognizer.IsIdle());
    }
}

TEST_CASE("A drag that starts before the hover frames presses once they passed")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    recognizer.FingerMove(First, {160, 100}, 1);
    CHECK(host.Buttons().empty());
    RunFrames(recognizer, 1, 1 + FrameMs * 3);
    CHECK(host.Buttons() == Log{"press-left"});
}

TEST_CASE("One finger dragging on a list that scrolls moves it with the finger without pressing")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    // Past the slop: the content starts following from here, without jumping by the slop.
    recognizer.FingerMove(First, {100, 130}, now);
    CHECK(host.scrollingAxis == ScrollAxis::Vertical);
    CHECK(host.contentOffset == doctest::Approx(0.0f));
    recognizer.FingerMove(First, {100, 160}, now + 1);
    CHECK(host.contentOffset == doctest::Approx(30.0f));
    recognizer.FingerMove(First, {103, 40}, now + 2);
    CHECK(host.contentOffset == doctest::Approx(-90.0f));
    // The finger rests before lifting: the list stops where it is.
    now = RunFrames(recognizer, now + 2, now + 2 + FrameMs * 4);
    recognizer.FingerUp(First, {103, 40}, now);
    RunFrames(recognizer, now, now + FrameMs * 3);
    CHECK(host.contentOffset == doctest::Approx(-90.0f));
    CHECK(host.Buttons() == Log{"leave"});
    CHECK(host.contentScrollsEnded == 1);
    CHECK(recognizer.IsIdle());
}

TEST_CASE("A flick glides on after the finger lifted and slows down")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 300}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 2);
    // Upwards at 2 units a millisecond.
    float y = 300.0f;
    for (int step = 0; step < 6; ++step)
    {
        now += 8.0;
        y -= 16.0f;
        recognizer.FingerMove(First, {100, y}, now);
    }
    recognizer.FingerUp(First, {100, y}, now);
    const float atLift = host.contentOffset;
    CHECK(!recognizer.IsIdle());

    now = RunFrames(recognizer, now, now + FrameMs);
    const float firstFrame = atLift - host.contentOffset;
    CHECK(firstFrame > 20.0f);
    now = RunFrames(recognizer, now, now + 300.0);
    const float before = host.contentOffset;
    now = RunFrames(recognizer, now, now + FrameMs);
    CHECK(before - host.contentOffset < firstFrame);
    CHECK(before - host.contentOffset > 0.0f);

    RunFrames(recognizer, now, now + 5000.0);
    CHECK(recognizer.IsIdle());
    CHECK(host.contentScrollsEnded == 1);
    CHECK(host.Buttons() == Log{"leave"});
}

TEST_CASE("A glide stops at the end of the content")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    host.contentMin = -150.0f;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 300}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 2);
    float y = 300.0f;
    for (int step = 0; step < 6; ++step)
    {
        now += 8.0;
        y -= 16.0f;
        recognizer.FingerMove(First, {100, y}, now);
    }
    recognizer.FingerUp(First, {100, y}, now);
    RunFrames(recognizer, now, now + FrameMs * 20);
    CHECK(host.contentOffset == doctest::Approx(-150.0f));
    CHECK(recognizer.IsIdle());
}

TEST_CASE("A finger landing on a gliding list stops it, and its tap clicks nothing")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 300}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 2);
    float y = 300.0f;
    for (int step = 0; step < 6; ++step)
    {
        now += 8.0;
        y -= 16.0f;
        recognizer.FingerMove(First, {100, y}, now);
    }
    recognizer.FingerUp(First, {100, y}, now);
    now = RunFrames(recognizer, now, now + FrameMs * 3);

    recognizer.FingerDown(Second, {100, 200}, now);
    CHECK(host.contentScrollsEnded == 1);
    const float stoppedAt = host.contentOffset;
    now = RunFrames(recognizer, now, now + FrameMs * 3);
    recognizer.FingerUp(Second, {100, 200}, now);
    RunFrames(recognizer, now, now + FrameMs * 3);
    CHECK(host.contentOffset == doctest::Approx(stoppedAt));
    CHECK(host.Buttons() == Log{"leave", "leave"});

    // The next tap clicks again.
    host.log.clear();
    recognizer.FingerDown(First, {100, 200}, now + 100);
    recognizer.FingerUp(First, {100, 200}, now + 140);
    RunFrames(recognizer, now + 140, now + 140 + FrameMs * 4);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
}

TEST_CASE("A sideways drag over a list that scrolls only up and down presses and drags")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {160, 105}, now);
    CHECK(host.contentScrollsBegun == 0);
    CHECK(host.Buttons() == Log{"press-left"});
}

TEST_CASE("A slanted drag over a list that scrolls only up and down still scrolls it")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {120, 115}, now);
    CHECK(host.scrollingAxis == ScrollAxis::Vertical);
    CHECK(host.Buttons().empty());
}

TEST_CASE("Over content that scrolls both ways the drag locks to the axis it moved along")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes = {true, true};
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {130, 105}, now);
    CHECK(host.scrollingAxis == ScrollAxis::Horizontal);
    // Locked: moving up and down afterwards scrolls nothing.
    recognizer.FingerMove(First, {130, 200}, now + 1);
    CHECK(host.contentOffset == doctest::Approx(0.0f));
    recognizer.FingerMove(First, {170, 200}, now + 2);
    CHECK(host.contentOffset == doctest::Approx(40.0f));
}

TEST_CASE("A drag over a list the host cannot scroll after all presses and drags")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    host.acceptsScroll = false;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {100, 160}, now);
    CHECK(host.Buttons() == Log{"press-left"});
}

TEST_CASE("A second finger stops the list the first one dragged")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {100, 160}, now);
    recognizer.FingerMove(First, {100, 190}, now + 8);
    recognizer.FingerDown(Second, {200, 100}, now + 16);
    CHECK(host.contentScrollsEnded == 1);
    recognizer.FingerUp(First, {100, 220}, now + 24);
    RunFrames(recognizer, now + 24, now + 24 + FrameMs * 10);
    CHECK(host.contentOffset == doctest::Approx(30.0f));
}

TEST_CASE("A tap on a list that scrolls still clicks it")
{
    RecordingHost host;
    host.overUi = true;
    host.scrollAxes.vertical = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    recognizer.FingerUp(First, {102, 101}, 40);
    RunFrames(recognizer, 40, 40 + FrameMs * 4);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
    CHECK(host.notches == 0);
    CHECK(host.contentScrollsBegun == 0);
}

TEST_CASE("Holding still where a character was turns into the right button after it is gone")
{
    RecordingHost host;
    host.overCharacter = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    double now = RunFrames(recognizer, 0, 200);
    // The monster died and an item lies where it stood.
    host.overCharacter = false;
    now = RunFrames(recognizer, now, 600);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "press-right"});
}

TEST_CASE("Spreading two fingers zooms in, pinching zooms out")
{
    RecordingHost host;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {400, 300}, 0);
    recognizer.FingerDown(Second, {500, 300}, 10);
    recognizer.FingerMove(Second, {600, 300}, 20);
    CHECK(host.zoomSteps > 0);
    const int spreadSteps = host.zoomSteps;
    recognizer.FingerMove(Second, {450, 300}, 30);
    CHECK(host.zoomSteps < spreadSteps);
    CHECK(host.zoomSteps < 0);
}

TEST_CASE("A second finger releases the first one's button without a click")
{
    RecordingHost host;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {400, 300}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerDown(Second, {500, 300}, now);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
    recognizer.FingerUp(First, {400, 300}, now + 500);
    recognizer.FingerUp(Second, {500, 300}, now + 510);
    CHECK(recognizer.IsIdle());
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
}

TEST_CASE("A twist orbits the camera once it passes its threshold")
{
    RecordingHost host;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {400, 300}, 0);
    recognizer.FingerDown(Second, {500, 300}, 10);
    // 5 degrees: under the threshold.
    recognizer.FingerMove(Second, {500, 309}, 20);
    CHECK(host.yaw == 0.0f);
    // Well past it, then further.
    recognizer.FingerMove(Second, {490, 350}, 30);
    recognizer.FingerMove(Second, {470, 380}, 40);
    CHECK(host.yaw > 0.0f);
}

TEST_CASE("A quick tap of two fingers resets the camera")
{
    RecordingHost host;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {400, 300}, 0);
    recognizer.FingerDown(Second, {500, 300}, 10);
    recognizer.FingerUp(First, {400, 300}, 100);
    recognizer.FingerUp(Second, {500, 300}, 120);
    CHECK(host.resets == 1);
    CHECK(recognizer.IsIdle());
}

TEST_CASE("Two fingers on a window scroll it")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    recognizer.FingerDown(Second, {150, 100}, 10);
    recognizer.FingerMove(First, {100, 160}, 20);
    recognizer.FingerMove(Second, {150, 160}, 20);
    CHECK(host.notches > 0);
    CHECK(host.zoomSteps == 0);
    recognizer.FingerUp(First, {100, 160}, 100);
    recognizer.FingerUp(Second, {150, 160}, 110);
    CHECK(host.resets == 0);
}

TEST_CASE("A cancelled finger releases its button without a click")
{
    RecordingHost host;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {300, 300}, 0);
    RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerCancel(First);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
    CHECK(recognizer.IsIdle());
}
