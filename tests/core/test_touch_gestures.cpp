// The touch gesture recognizer (Core/Input/TouchGestures.h) against a recording host: which mouse
// and camera input each finger gesture turns into, frame by frame.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "touch_gestures"

#include "doctest.h"

#include "Core/Input/TouchGestures.h"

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
    bool overScrollable = false;
    int zoomSteps = 0;
    float yaw = 0.0f;
    float pitch = 0.0f;
    int notches = 0;
    int resets = 0;

    void MovePointer(Point) override
    {
        log.push_back("move");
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
    bool IsPointerOverScrollable() const override
    {
        return overScrollable;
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

TEST_CASE("The press and release of a tap fall in different frames")
{
    RecordingHost host;
    host.overUi = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    const double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerUp(First, {100, 100}, now);
    CHECK(host.Buttons() == Log{"press-left"});
    recognizer.Update(now + FrameMs);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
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

TEST_CASE("One finger dragging on a list that scrolls scrolls it without pressing")
{
    RecordingHost host;
    host.overUi = true;
    host.overScrollable = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    double now = RunFrames(recognizer, 0, FrameMs * 3);
    recognizer.FingerMove(First, {100, 160}, now);
    CHECK(host.notches > 0);
    recognizer.FingerMove(First, {100, 40}, now);
    CHECK(host.notches < 0);
    now = RunFrames(recognizer, now, now + FrameMs * 3);
    recognizer.FingerUp(First, {100, 40}, now);
    RunFrames(recognizer, now, now + FrameMs * 3);
    CHECK(host.Buttons() == Log{"leave"});
    CHECK(recognizer.IsIdle());
}

TEST_CASE("A tap on a list that scrolls still clicks it")
{
    RecordingHost host;
    host.overUi = true;
    host.overScrollable = true;
    GestureRecognizer recognizer(host);

    recognizer.FingerDown(First, {100, 100}, 0);
    recognizer.FingerUp(First, {102, 101}, 40);
    RunFrames(recognizer, 40, 40 + FrameMs * 4);
    CHECK(host.Buttons() == Log{"press-left", "release-left", "leave"});
    CHECK(host.notches == 0);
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
