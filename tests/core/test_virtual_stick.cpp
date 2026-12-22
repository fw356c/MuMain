// The touch HUD's joystick geometry (UI/HUD/Touch/VirtualStick.h): the base appears under the
// thumb, the knob follows within its radius, and the dead zone points nowhere.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "virtual_stick"

#include "doctest.h"

#include "UI/HUD/Touch/VirtualStick.h"

using namespace UI::Touch;

namespace
{
VirtualStick MakeStick()
{
    VirtualStick stick;
    stick.SetSettings({50.f, 8.f});
    return stick;
}
} // namespace

TEST_CASE("The base appears where the thumb lands and the knob sits on it")
{
    VirtualStick stick = MakeStick();
    CHECK_FALSE(stick.IsHeld());
    CHECK_FALSE(stick.Direction().has_value());

    stick.Press({140.f, 280.f});
    CHECK(stick.IsHeld());
    CHECK(stick.Base().x == 140.f);
    CHECK(stick.Base().y == 280.f);
    CHECK(stick.Knob().x == 140.f);

    stick.Release();
    CHECK_FALSE(stick.IsHeld());
    CHECK_FALSE(stick.Direction().has_value());
}

TEST_CASE("The knob follows the thumb but stays within the radius")
{
    VirtualStick stick = MakeStick();
    stick.Press({200.f, 200.f});
    stick.Move({220.f, 200.f});
    CHECK(stick.Knob().x == doctest::Approx(220.f));
    stick.Move({200.f, 100.f});
    CHECK(stick.Knob().x == doctest::Approx(200.f));
    CHECK(stick.Knob().y == doctest::Approx(150.f));
}

TEST_CASE("The stick points only past its dead zone, at unit length")
{
    VirtualStick stick = MakeStick();
    stick.Press({200.f, 200.f});
    stick.Move({205.f, 200.f});
    CHECK_FALSE(stick.Direction().has_value());
    stick.Move({200.f, 300.f});
    const auto down = stick.Direction();
    REQUIRE(down.has_value());
    CHECK(down->x == doctest::Approx(0.f));
    CHECK(down->y == doctest::Approx(1.f));
    stick.Move({170.f, 160.f});
    const auto upLeft = stick.Direction();
    REQUIRE(upLeft.has_value());
    CHECK(upLeft->x == doctest::Approx(-0.6f));
    CHECK(upLeft->y == doctest::Approx(-0.8f));
}

TEST_CASE("A move without a thumb on the stick does nothing")
{
    VirtualStick stick = MakeStick();
    stick.Move({10.f, 10.f});
    CHECK_FALSE(stick.IsHeld());
    CHECK_FALSE(stick.Direction().has_value());
}
