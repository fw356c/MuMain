// The touch HUD's item names laid out without overlapping (UI/Character/GroundLabelLayout.h).
//
// Run: ctest --test-dir <build directory> --build-config Release -R "ground_label_layout"

#include "doctest.h"

#include "UI/Character/GroundLabelLayout.h"

#include <array>

using namespace UI::Character::GroundLabels;

namespace
{
constexpr float Line = 12.f;
} // namespace

TEST_CASE("Labels apart keep their places")
{
    const std::array<LabelBox, 2> wanted{{{100.f, 200.f, 60.f}, {300.f, 200.f, 60.f}}};
    std::array<LabelPlace, 2> places{};
    Place(wanted, Line, 3, places);
    CHECK(places[0].shown);
    CHECK(places[1].shown);
    CHECK(places[0].top == 200.f);
    CHECK(places[1].top == 200.f);
}

TEST_CASE("An overlapping label moves up by whole lines, the first one keeps its place")
{
    const std::array<LabelBox, 3> wanted{{{100.f, 200.f, 80.f}, {120.f, 205.f, 80.f}, {110.f, 198.f, 80.f}}};
    std::array<LabelPlace, 3> places{};
    Place(wanted, Line, 4, places);
    CHECK(places[0].top == 200.f);
    CHECK(places[1].top == 205.f - 2 * Line);
    CHECK(places[2].top == 198.f - Line * 3);
    for (const LabelPlace& place : places)
        CHECK(place.shown);
}

TEST_CASE("A label with no room within its lines is left out")
{
    const std::array<LabelBox, 3> wanted{{{100.f, 200.f, 80.f}, {100.f, 200.f, 80.f}, {100.f, 200.f, 80.f}}};
    std::array<LabelPlace, 3> places{};
    Place(wanted, Line, 1, places);
    CHECK(places[0].shown);
    CHECK(places[1].shown);
    CHECK(places[1].top == 200.f - Line);
    CHECK_FALSE(places[2].shown);
}

TEST_CASE("Labels touching at an edge don't count as overlapping")
{
    const std::array<LabelBox, 2> wanted{{{100.f, 200.f, 40.f}, {140.f, 200.f, 40.f}}};
    std::array<LabelPlace, 2> places{};
    Place(wanted, Line, 0, places);
    CHECK(places[1].shown);
    CHECK(places[1].top == 200.f);
}
