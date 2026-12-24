// The touch HUD's talk button (UI/HUD/Touch/TalkTargetPicker.h): which NPC the attack button offers to
// talk to in a safe zone, the radius it keeps it in, and a second tap going on to the next nearest.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "talk_target_picker"

#include "doctest.h"

#include "UI/HUD/Touch/TalkTargetPicker.h"

#include <vector>

using namespace UI::Touch;
using Clock = TalkTargetPicker::Clock;
using namespace std::chrono_literals;

namespace
{
const Clock::time_point Start{};

std::optional<int> UpdateWith(TalkTargetPicker& picker, std::vector<TalkCandidate> candidates,
                              Clock::time_point now = Start, bool safeZone = true)
{
    return picker.Update(candidates, safeZone, now);
}
} // namespace

TEST_CASE("Talk button: the nearest NPC within six tiles, none outside a safe zone")
{
    TalkTargetPicker picker;
    CHECK_FALSE(UpdateWith(picker, {}).has_value());
    CHECK_FALSE(UpdateWith(picker, {{1, 7}}).has_value());
    CHECK(UpdateWith(picker, {{1, 6}, {2, 3}, {3, 5}}) == 2);
    CHECK_FALSE(UpdateWith(picker, {{2, 3}}, Start, false).has_value());
    CHECK_FALSE(picker.Tap(Start).has_value());
}

TEST_CASE("Talk button: enters at six tiles and leaves only past seven")
{
    TalkTargetPicker picker;
    CHECK_FALSE(UpdateWith(picker, {{4, 7}}).has_value());
    CHECK(UpdateWith(picker, {{4, 6}}) == 4);
    CHECK(UpdateWith(picker, {{4, 7}}) == 4);
    CHECK_FALSE(UpdateWith(picker, {{4, 8}}).has_value());
    CHECK_FALSE(UpdateWith(picker, {{4, 7}}).has_value());
}

TEST_CASE("Talk button: the offered NPC stays until another is strictly nearer")
{
    TalkTargetPicker picker;
    CHECK(UpdateWith(picker, {{5, 4}}) == 5);
    CHECK(UpdateWith(picker, {{5, 4}, {2, 4}}) == 5);
    CHECK(UpdateWith(picker, {{5, 4}, {2, 3}}) == 2);
    // The one offered moved away: the nearest of the others.
    CHECK(UpdateWith(picker, {{2, 9}, {5, 4}}) == 5);
}

TEST_CASE("Talk button: a tap talks to the offered NPC, a second one soon after to the next nearest")
{
    TalkTargetPicker picker;
    const std::vector<TalkCandidate> three = {{1, 2}, {2, 4}, {3, 5}};
    REQUIRE(UpdateWith(picker, three) == 1);
    CHECK(picker.Tap(Start) == 1);
    CHECK(UpdateWith(picker, three, Start + 500ms) == 1);
    CHECK(picker.Tap(Start + 1s) == 2);
    CHECK(UpdateWith(picker, three, Start + 1100ms) == 2);
    CHECK(picker.Tap(Start + 2s) == 3);
    // After the farthest, round again.
    CHECK(picker.Tap(Start + 3s) == 1);
}

TEST_CASE("Talk button: a tap after the cycle window or once an NPC window opened starts from the nearest")
{
    TalkTargetPicker picker;
    const std::vector<TalkCandidate> two = {{1, 2}, {2, 4}};
    REQUIRE(UpdateWith(picker, two) == 1);
    CHECK(picker.Tap(Start) == 1);
    CHECK(picker.Tap(Start + 1s) == 2);
    // Past the window the button names the nearest again.
    CHECK(UpdateWith(picker, two, Start + 4s) == 1);
    CHECK(picker.Tap(Start + 4s) == 1);

    picker.TalkAnswered();
    CHECK(UpdateWith(picker, two, Start + 4500ms) == 1);
    CHECK(picker.Tap(Start + 5s) == 1);
}

TEST_CASE("Talk button: leaving the safe zone forgets the cycle")
{
    TalkTargetPicker picker;
    const std::vector<TalkCandidate> two = {{1, 2}, {2, 4}};
    REQUIRE(UpdateWith(picker, two) == 1);
    CHECK(picker.Tap(Start) == 1);
    CHECK_FALSE(UpdateWith(picker, two, Start + 100ms, false).has_value());
    CHECK(UpdateWith(picker, two, Start + 200ms) == 1);
    CHECK(picker.Tap(Start + 300ms) == 1);
}
