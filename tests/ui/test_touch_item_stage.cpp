// The touch HUD's item windows side by side (docs/touch-controls.md, Items): the scale a contain slot draws its
// window at (UI/Placement/ContainFit.h), how large the items are drawn to fill the larger cells
// (UI/Inventory/ItemModelScale.h), and where the item popover stands beside the windows
// (UI/Inventory/Touch/PopoverPlacement.h).
//
// Run: ctest --test-dir <build directory> --build-config Release -R "touch_item_stage"

#include "doctest.h"

#include "UI/Inventory/ItemModelScale.h"
#include "UI/Inventory/Touch/PopoverPlacement.h"
#include "UI/Options/DropdownPlacement.h"
#include "UI/Placement/ContainFit.h"

#include <cmath>
#include <numbers>

using UI::Inventory::Touch::PopoverLeftBeside;
using UI::Inventory::Touch::PopoverRoom;
using UI::Inventory::Touch::Span;

TEST_CASE("A contain slot draws its window at the largest scale that fits it whole")
{
    // The inventory's two panes (380 x 275) in a phone's stage: the height decides.
    CHECK(UI::Placement::ContainScale(1000.f, 560.f, 380.f, 275.f) == doctest::Approx(560.f / 275.f));
    // The vault (190 x 429) in half of it: the height again.
    CHECK(UI::Placement::ContainScale(500.f, 560.f, 190.f, 429.f) == doctest::Approx(560.f / 429.f));
    // A wide, low room: the width decides.
    CHECK(UI::Placement::ContainScale(380.f, 900.f, 190.f, 275.f) == doctest::Approx(2.f));
    CHECK(UI::Placement::ContainScale(0.f, 560.f, 190.f, 275.f) == 0.f);
    CHECK(UI::Placement::ContainScale(500.f, 560.f, 0.f, 275.f) == 0.f);
}

TEST_CASE("Items fill their cells at the size the window draws them")
{
    // The original: 20-unit cells on a 480-unit-high screen need no change, at any window height.
    CHECK(UI::Items::ModelScaleForCell(20.f, 480.f) == doctest::Approx(1.f));
    CHECK(UI::Items::ModelScaleForCell(28.f, 672.f) == doctest::Approx(1.f));
    // Cells twice the original's share of the screen: items twice as large.
    CHECK(UI::Items::ModelScaleForCell(56.f, 672.f) == doctest::Approx(2.f));
    // Unknown sizes change nothing.
    CHECK(UI::Items::ModelScaleForCell(0.f, 672.f) == 1.f);
    CHECK(UI::Items::ModelScaleForCell(40.f, 0.f) == 1.f);
}

TEST_CASE("A narrower field of view draws the items as many times larger")
{
    constexpr float RadiansPerDegree = std::numbers::pi_v<float> / 180.f;
    const auto halfTangent = [&](float degrees) { return std::tan(degrees * 0.5f * RadiansPerDegree); };
    CHECK(UI::Items::FieldOfViewForModelScale(1.f, 1.f) == 1.f);
    CHECK(UI::Items::FieldOfViewForModelScale(1.f, 0.f) == 1.f);
    for (const float scale : {0.5f, 1.6f, 2.f, 3.f})
    {
        CAPTURE(scale);
        const float fieldOfView = UI::Items::FieldOfViewForModelScale(1.f, scale);
        // An item's size on the screen goes as 1 / tan(fov / 2).
        CHECK(halfTangent(1.f) / halfTangent(fieldOfView) == doctest::Approx(scale));
        CHECK(halfTangent(2.f) / halfTangent(UI::Items::FieldOfViewForModelScale(2.f, scale)) == doctest::Approx(scale));
    }
}

TEST_CASE("The popover stands beside the windows, on the preferred side when it fits there")
{
    const PopoverRoom room{1450.f, 8.f, 6.f};
    // The item stage leaves its column on the right: the popover goes there.
    CHECK(PopoverLeftBeside(Span{200.f, 1030.f}, 390.f, false, room) == doctest::Approx(1038.f));
    // Preferred on the left but no room there: the other side.
    CHECK(PopoverLeftBeside(Span{200.f, 1030.f}, 390.f, true, room) == doctest::Approx(1038.f));
    // A grid docked on the right: on its left, as preferred.
    CHECK(PopoverLeftBeside(Span{1190.f, 1440.f}, 390.f, true, room) == doctest::Approx(792.f));
    // Preferred on the right, no room there: its left.
    CHECK(PopoverLeftBeside(Span{1190.f, 1440.f}, 390.f, false, room) == doctest::Approx(792.f));
    // No room on either side: the preferred one, which the caller keeps on the screen.
    CHECK(PopoverLeftBeside(Span{100.f, 1350.f}, 390.f, false, room) == doctest::Approx(1358.f));
    CHECK(PopoverLeftBeside(Span{100.f, 1350.f}, 390.f, true, room) == doctest::Approx(-298.f));
}

TEST_CASE("an item stands in the middle of a box larger than its cells [ui][touch]")
{
    // One cell in a shop box: no larger than asked.
    const UI::Items::ItemSlot seal = UI::Items::CentreItemInBox(234.f, 189.f, 1, 1, 90.f);
    CHECK(seal.pitch == doctest::Approx(90.f));
    CHECK(seal.left == doctest::Approx(72.f));
    CHECK(seal.top == doctest::Approx(49.5f));
    // Two by three: the height decides.
    const UI::Items::ItemSlot tall = UI::Items::CentreItemInBox(234.f, 189.f, 2, 3, 90.f);
    CHECK(tall.pitch == doctest::Approx(63.f));
    CHECK(tall.height == doctest::Approx(189.f));
    CHECK(tall.left == doctest::Approx(54.f));
}

TEST_CASE("an options list opens where it fits, and never past the rows' area [ui][touch]")
{
    using UI::Options::PlaceDropdown;
    const UI::Options::VerticalSpan area{110.f, 396.f};
    // The first row: under it.
    const auto first = PlaceDropdown(area, {114.f, 152.f}, 176.f);
    CHECK_FALSE(first.upwards);
    CHECK(first.height == doctest::Approx(176.f));
    // The frame limit's row, the fourth: no room under it.
    const auto fourth = PlaceDropdown(area, {252.f, 290.f}, 176.f);
    CHECK(fourth.upwards);
    CHECK(fourth.height == doctest::Approx(142.f));
    // A row in the middle: neither side is tall enough; the taller one, cut to its room.
    const auto middle = PlaceDropdown(area, {230.f, 268.f}, 176.f);
    CHECK_FALSE(middle.upwards);
    CHECK(middle.height == doctest::Approx(128.f));
    // A short list stays under its row.
    CHECK_FALSE(PlaceDropdown(area, {252.f, 290.f}, 90.f).upwards);
}
