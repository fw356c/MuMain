// Walking with the touch joystick (GameLogic/Automation/StickSteering.h): a direction on the screen
// becomes a ground direction through the camera's view, then a tile a few steps ahead.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "stick_steering"

#include "doctest.h"

#include "GameLogic/Automation/StickSteering.h"

#include <cmath>

using namespace GameLogic::Automation;

namespace
{
constexpr float Tolerance = 1e-4f;
constexpr float Pi = 3.14159265f;

// The view of a camera that looks straight down with its yaw turned by `degrees`: one ground unit
// along x moves `scale` pixels along the screen's rotated x, and y along its rotated y, mirrored
// so ground y grows up the screen when the yaw is 0.
void TopDownView(float degrees, float scale, PlaneVector& perX, PlaneVector& perY)
{
    const float radians = degrees * Pi / 180.f;
    perX = {std::cos(radians) * scale, std::sin(radians) * scale};
    perY = {std::sin(radians) * scale, -std::cos(radians) * scale};
}
} // namespace

TEST_CASE("Up on the screen walks away from an unturned top-down camera")
{
    PlaneVector perX, perY;
    TopDownView(0.f, 2.f, perX, perY);
    const auto up = GroundDirectionFor({0.f, -1.f}, perX, perY);
    REQUIRE(up.has_value());
    CHECK(up->x == doctest::Approx(0.f).epsilon(Tolerance));
    CHECK(up->y == doctest::Approx(1.f).epsilon(Tolerance));

    const auto right = GroundDirectionFor({5.f, 0.f}, perX, perY);
    REQUIRE(right.has_value());
    CHECK(right->x == doctest::Approx(1.f).epsilon(Tolerance));
    CHECK(right->y == doctest::Approx(0.f).epsilon(Tolerance));
}

TEST_CASE("A turned camera turns the ground direction with it")
{
    // MU's default camera looks along the diagonal: screen up is a ground diagonal.
    PlaneVector perX, perY;
    TopDownView(-45.f, 1.f, perX, perY);
    const auto up = GroundDirectionFor({0.f, -1.f}, perX, perY);
    REQUIRE(up.has_value());
    CHECK(std::hypot(up->x, up->y) == doctest::Approx(1.f).epsilon(Tolerance));
    // Projecting the result back gives the screen direction again.
    const PlaneVector back{up->x * perX.x + up->y * perY.x, up->x * perX.y + up->y * perY.y};
    CHECK(back.x == doctest::Approx(0.f).epsilon(Tolerance));
    CHECK(back.y < 0.f);
}

TEST_CASE("A tilted camera foreshortens the ground but keeps the direction on screen")
{
    // Looking at the ground at a slant: ground y shows at a third of its length.
    const PlaneVector perX{3.f, 0.f};
    const PlaneVector perY{0.f, -1.f};
    const auto diagonal = GroundDirectionFor({1.f, -1.f}, perX, perY);
    REQUIRE(diagonal.has_value());
    // A screen diagonal is mostly along the foreshortened ground y.
    CHECK(diagonal->y > diagonal->x);
    const PlaneVector back{diagonal->x * perX.x + diagonal->y * perY.x, diagonal->x * perX.y + diagonal->y * perY.y};
    CHECK(back.x == doctest::Approx(-back.y).epsilon(Tolerance));
}

TEST_CASE("No ground direction for a still stick or a ground seen edge-on")
{
    PlaneVector perX, perY;
    TopDownView(30.f, 1.f, perX, perY);
    CHECK_FALSE(GroundDirectionFor({0.f, 0.f}, perX, perY).has_value());
    CHECK_FALSE(GroundDirectionFor({1.f, 0.f}, {1.f, 0.f}, {2.f, 0.f}).has_value());
}

TEST_CASE("The tile ahead rounds each axis and is never the hero's own")
{
    CHECK(TilesAhead({1.f, 0.f}, 4.f) == TileStep{4, 0});
    CHECK(TilesAhead({0.f, -1.f}, 4.f) == TileStep{0, -4});
    const float diagonal = std::sqrt(0.5f);
    CHECK(TilesAhead({diagonal, diagonal}, 4.f) == TileStep{3, 3});
    CHECK(TilesAhead({0.2f, 0.1f}, 1.f) == TileStep{1, 0});
    CHECK(TilesAhead({-0.1f, -0.3f}, 1.f) == TileStep{0, -1});
}

TEST_CASE("A stick walk keeps its tile while the stick holds its way and the tile is far")
{
    const PlaneVector east{1.f, 0.f};
    const PlaneVector northEast{std::sqrt(0.5f), std::sqrt(0.5f)};
    const PlaneVector nearlyEast{0.98f, 0.199f};
    CHECK(KeepsStickTarget(east, nearlyEast, {StickRefreshTiles + 1, 0}));
    CHECK_FALSE(KeepsStickTarget(east, northEast, {StickRefreshTiles + 1, 0}));
    CHECK_FALSE(KeepsStickTarget(east, east, {StickRefreshTiles, 0}));
    CHECK_FALSE(KeepsStickTarget(east, east, {0, 0}));
}
