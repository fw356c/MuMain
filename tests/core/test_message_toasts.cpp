// The touch HUD's system message toasts (UI/HUD/MessageToasts.h): few lines, gone after a while,
// repeats counted on one line.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "message_toasts"

#include "doctest.h"

#include "UI/HUD/MessageToasts.h"

using UI::Hud::MessageToasts;
using namespace std::chrono_literals;

TEST_CASE("Toasts keep the newest lines only")
{
    MessageToasts toasts(2, 5s);
    const auto now = MessageToasts::Clock::now();
    toasts.Add(L"one", 0, now);
    toasts.Add(L"two", 0, now);
    toasts.Add(L"three", 1, now);
    REQUIRE(toasts.Lines().size() == 2);
    CHECK(toasts.Lines().front().text == L"two");
    CHECK(toasts.Lines().back().text == L"three");
    toasts.Add(L"", 0, now);
    CHECK(toasts.Lines().size() == 2);
}

TEST_CASE("A repeated message counts on its line and shows it again")
{
    MessageToasts toasts(3, 5s);
    const auto start = MessageToasts::Clock::now();
    toasts.Add(L"max level", 0, start);
    toasts.Add(L"max level", 0, start + 4s);
    toasts.Add(L"max level", 0, start + 8s);
    REQUIRE(toasts.Lines().size() == 1);
    CHECK(toasts.Lines().back().repeats == 3);
    CHECK_FALSE(toasts.Expire(start + 12s));
    CHECK(toasts.Expire(start + 13s));
    CHECK(toasts.Lines().empty());
}

TEST_CASE("Two messages that take turns keep a line each")
{
    MessageToasts toasts(3, 5s);
    const auto now = MessageToasts::Clock::now();
    for (int i = 0; i < 2; ++i)
    {
        toasts.Add(L"A", 0, now + i * 1s);
        toasts.Add(L"B", 0, now + i * 1s);
    }
    REQUIRE(toasts.Lines().size() == 2);
    CHECK(toasts.Lines().front().text == L"A");
    CHECK(toasts.Lines().front().repeats == 2);
    CHECK(toasts.Lines().back().repeats == 2);
}

TEST_CASE("Amounts add up on their own line until it goes")
{
    MessageToasts toasts(3, 5s);
    const auto start = MessageToasts::Clock::now();
    const auto textOf = [](std::uint64_t total) { return std::to_wstring(total); };
    toasts.AddAmount(1, 100, textOf, 0, start);
    toasts.Add(L"other", 0, start);
    toasts.AddAmount(1, 50, textOf, 0, start + 1s);
    toasts.AddAmount(2, 7, textOf, 0, start + 1s);
    REQUIRE(toasts.Lines().size() == 3);
    CHECK(toasts.Lines()[0].text == L"150");
    CHECK(toasts.Lines()[2].text == L"7");
    toasts.Expire(start + 6s);
    toasts.AddAmount(1, 30, textOf, 0, start + 7s);
    CHECK(toasts.Lines().back().text == L"30");
}

TEST_CASE("The same text of another kind takes its own line")
{
    MessageToasts toasts(3, 5s);
    const auto now = MessageToasts::Clock::now();
    toasts.Add(L"same", 0, now);
    toasts.Add(L"same", 1, now);
    CHECK(toasts.Lines().size() == 2);
}

TEST_CASE("Lines go when their time is up, newer ones stay")
{
    MessageToasts toasts(3, 5s);
    const auto start = MessageToasts::Clock::now();
    toasts.Add(L"old", 0, start);
    toasts.Add(L"new", 0, start + 3s);
    CHECK(toasts.Expire(start + 5s));
    REQUIRE(toasts.Lines().size() == 1);
    CHECK(toasts.Lines().front().text == L"new");
    toasts.Clear();
    CHECK(toasts.Lines().empty());
}
