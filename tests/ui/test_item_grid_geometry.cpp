#include "doctest.h"
#include "UI/Inventory/ItemGridGeometry.h"

#include <cmath>
#include <initializer_list>

using UI::Items::AnchoredTopLeft;
using UI::Items::GridGeometry;
using UI::Items::HeldItemPlace;
using UI::Items::PickupAnchor;
using UI::Items::PlaceHeldItem;

TEST_CASE("an item grid finds the cell under a point at the original pitch")
{
    const GridGeometry grid{100.f, 200.f, 20.f, 20.f, 8, 4};
    int column = -1;
    int row = -1;

    REQUIRE(grid.CellAt(100.f, 200.f, column, row));
    CHECK(column == 0);
    CHECK(row == 0);
    REQUIRE(grid.CellAt(119.f, 219.f, column, row));
    CHECK(column == 0);
    CHECK(row == 0);
    REQUIRE(grid.CellAt(120.f, 220.f, column, row));
    CHECK(column == 1);
    CHECK(row == 1);
    REQUIRE(grid.CellAt(259.f, 279.f, column, row));
    CHECK(column == 7);
    CHECK(row == 3);

    CHECK_FALSE(grid.CellAt(260.f, 210.f, column, row));
    CHECK_FALSE(grid.CellAt(99.f, 210.f, column, row));
    CHECK_FALSE(grid.CellAt(110.f, 280.f, column, row));
}

TEST_CASE("an item grid counts cells off its edges as the original did")
{
    const GridGeometry grid{100.f, 200.f, 20.f, 20.f, 8, 4};
    // For every offset the original's (d / 20) - (d < 0 ? 1 : 0), in integer arithmetic.
    for (int d = -45; d <= 200; ++d)
    {
        int column = 0;
        int row = 0;
        grid.CellOf(100.f + d, 200.f + d, column, row);
        const int expected = d / 20 - (d < 0 ? 1 : 0);
        CHECK(column == (d >= 0 && d < 160 ? d / 20 : expected));
        CHECK(row == (d >= 0 && d < 80 ? d / 20 : expected));
    }
}

TEST_CASE("an item grid follows the theme's pitch")
{
    const GridGeometry grid{10.f, 10.f, 24.f, 26.f, 8, 8};
    int column = -1;
    int row = -1;
    REQUIRE(grid.CellAt(10.f + 24.f * 3 + 23.f, 10.f + 26.f * 5, column, row));
    CHECK(column == 3);
    CHECK(row == 5);

    const auto box = grid.CellsRect(2, 1, 2, 3);
    CHECK(box.x == doctest::Approx(58.f));
    CHECK(box.y == doctest::Approx(36.f));
    CHECK(box.width == doctest::Approx(48.f));
    CHECK(box.height == doctest::Approx(78.f));

    const auto bounds = grid.Bounds();
    CHECK(bounds.width == doctest::Approx(192.f));
    CHECK(bounds.height == doctest::Approx(208.f));
}

TEST_CASE("an item grid without a laid-out pitch keeps the original's")
{
    const GridGeometry grid{0.f, 0.f, 0.f, -1.f, 8, 8};
    CHECK(grid.PitchX() == GridGeometry::DefaultPitch);
    CHECK(grid.PitchY() == GridGeometry::DefaultPitch);
}

TEST_CASE("a dragged item keeps its hold across grid pitches")
{
    // Held 37 x 13 px into a 2 x 2 item on a 20 pitch.
    const PickupAnchor anchor{37.f / 20.f, 13.f / 20.f};
    int left = 0;
    int top = 0;

    AnchoredTopLeft(500.f, 300.f, anchor, 20.f, 20.f, left, top);
    CHECK(left == 463);
    CHECK(top == 287);

    // The same point of the item on a 40 pitch: 74 x 26 in.
    AnchoredTopLeft(500.f, 300.f, anchor, 40.f, 40.f, left, top);
    CHECK(left == 426);
    CHECK(top == 274);

    // Every whole-pixel hold on a 20 pitch round-trips exactly.
    for (int offset = 0; offset < 80; ++offset)
    {
        const PickupAnchor hold{offset / 20.f, offset / 20.f};
        AnchoredTopLeft(1000.f, 1000.f, hold, 20.f, 20.f, left, top);
        CHECK(left == 1000 - offset);
        CHECK(top == 1000 - offset);
    }
}

TEST_CASE("a dropped item lands on the cell under the centre of its first cell")
{
    // A scaled theme: a fractional left edge and pitch.
    const GridGeometry grid{100.4f, 200.4f, 23.6f, 23.6f, 8, 4};
    int column = -1;
    int row = -1;

    // Column 3, row 2 start at 171.2 and 247.6; the rounded box starts a fraction before.
    const auto cell = grid.CellsRect(3, 2, 1, 1);
    REQUIRE(grid.CellAt(171.f, 247.f, column, row));
    CHECK(column == 2);
    CHECK(row == 1);
    REQUIRE(grid.ItemCellAt(171.f, 247.f, column, row));
    CHECK(column == 3);
    CHECK(row == 2);

    // Up to just under half a cell off either way still lands there.
    const float halfPitch = grid.PitchX() / 2.f;
    REQUIRE(grid.ItemCellAt(cell.x - halfPitch + 0.1f, cell.y + halfPitch - 0.1f, column, row));
    CHECK(column == 3);
    CHECK(row == 2);
}

TEST_CASE("a dropped item a few pixels off the grid's edge lands on its first cell")
{
    const GridGeometry grid{100.f, 200.f, 20.f, 20.f, 8, 4};
    int column = -1;
    int row = -1;

    REQUIRE(grid.ItemCellAt(97.f, 196.f, column, row));
    CHECK(column == 0);
    CHECK(row == 0);

    // More than half a cell off is outside, and counted one further out as the original did.
    CHECK_FALSE(grid.ItemCellAt(89.f, 200.f, column, row));
    grid.ItemCellOf(89.f, 200.f, column, row);
    CHECK(column == -1);
    CHECK(row == 0);
}

TEST_CASE("a dropped item lands by each axis's own pitch in a grid of non-square cells")
{
    const GridGeometry grid{0.f, 0.f, 24.f, 30.f, 8, 4};
    int column = -1;
    int row = -1;

    // Column 2 starts at 48 and row 1 at 30: a box up to just under half a cell before or after lands there.
    const float halfX = grid.PitchX() / 2.f;
    const float halfY = grid.PitchY() / 2.f;
    for (const float dx : {-halfX + 0.1f, halfX - 0.1f})
    {
        for (const float dy : {-halfY + 0.1f, halfY - 0.1f})
        {
            REQUIRE(grid.ItemCellAt(48.f + dx, 30.f + dy, column, row));
            CHECK(column == 2);
            CHECK(row == 1);
        }
    }

    // 13 px right and down is under half a row (15) but over half a column (12): only the column moves on.
    REQUIRE(grid.ItemCellAt(48.f + 13.f, 30.f + 13.f, column, row));
    CHECK(column == 3);
    CHECK(row == 1);
}

TEST_CASE("an item picked up on a scaled grid and not moved lands back on its own cell")
{
    // #922: a fractional left edge and pitch, as at a scaled theme.
    const GridGeometry grid{100.4f, 200.4f, 23.6f, 23.6f, 8, 4};
    constexpr int itemColumn = 3;
    constexpr int itemRow = 2;
    const auto cell = grid.CellsRect(itemColumn, itemRow, 1, 1);
    const int drawnLeft = static_cast<int>(std::lround(cell.x));
    const int drawnTop = static_cast<int>(std::lround(cell.y));
    // The item's drawn size: a hold is clamped inside it.
    const int heldWidth = static_cast<int>(std::lround(grid.PitchX()));
    const int heldHeight = static_cast<int>(std::lround(grid.PitchY()));

    // Every whole-pixel hold in the item, stored in a PickupAnchor as the pickup stores it, with the pointer left
    // where it was.
    for (int dx = 0; dx < heldWidth; ++dx)
    {
        for (int dy = 0; dy < heldHeight; ++dy)
        {
            const PickupAnchor hold{dx / grid.PitchX(), dy / grid.PitchY()};
            const HeldItemPlace place =
                PlaceHeldItem(grid, static_cast<float>(drawnLeft + dx), static_cast<float>(drawnTop + dy), hold);
            CHECK(place.left == drawnLeft);
            CHECK(place.top == drawnTop);
            CHECK(place.column == itemColumn);
            CHECK(place.row == itemRow);
        }
    }
}

TEST_CASE("a held item keeps each axis's own pitch in a grid of non-square cells")
{
    const GridGeometry grid{0.f, 0.f, 24.f, 30.f, 8, 4};
    // Held 20 px right and 25 px down into the item at column 2, row 1 (48, 30).
    const PickupAnchor hold{20.f / grid.PitchX(), 25.f / grid.PitchY()};

    const HeldItemPlace place = PlaceHeldItem(grid, 48.f + 20.f, 30.f + 25.f, hold);
    CHECK(place.left == 48);
    CHECK(place.top == 30);
    CHECK(place.column == 2);
    CHECK(place.row == 1);
}

TEST_CASE("an item held by its middle stays in the grid at a tap on an edge cell")
{
    using UI::Items::KeepInGrid;
    const GridGeometry grid{100.f, 200.f, 20.f, 20.f, 8, 4};
    const PickupAnchor middle{1.f, 1.5f}; // of a 2x3 item

    // A tap on the first cell, and one on the last.
    const HeldItemPlace first = KeepInGrid(grid, 105.f, 205.f, 2, 3, PlaceHeldItem(grid, 105.f, 205.f, middle));
    CHECK(first.column == 0);
    CHECK(first.row == 0);
    CHECK(first.left == 100);
    CHECK(first.top == 200);
    const HeldItemPlace last = KeepInGrid(grid, 255.f, 275.f, 2, 3, PlaceHeldItem(grid, 255.f, 275.f, middle));
    CHECK(last.column == 6);
    CHECK(last.row == 1);

    // Inside, the place is the finger's; outside of the grid, it isn't pulled in.
    const HeldItemPlace inside = PlaceHeldItem(grid, 180.f, 240.f, middle);
    CHECK(KeepInGrid(grid, 180.f, 240.f, 2, 3, inside).column == inside.column);
    const HeldItemPlace outside = PlaceHeldItem(grid, 60.f, 210.f, middle);
    CHECK(KeepInGrid(grid, 60.f, 210.f, 2, 3, outside).column == outside.column);
}

TEST_CASE("an 8x15 grid shown 8 rows at a time has two pages sharing a row")
{
    using namespace UI::Items::Paging;
    CHECK(PageCount(15, 8) == 2);
    CHECK(FirstRowOf(0, 15, 8) == 0);
    CHECK(FirstRowOf(1, 15, 8) == 7);
    // Out-of-range pages clamp to the pages there are.
    CHECK(FirstRowOf(5, 15, 8) == 7);
    CHECK(FirstRowOf(-1, 15, 8) == 0);
}

TEST_CASE("a grid whose rows all show has one page")
{
    using namespace UI::Items::Paging;
    CHECK(PageCount(15, 15) == 1);
    CHECK(PageCount(8, 8) == 1);
    CHECK(FirstRowOf(1, 15, 15) == 0);
    // Taller pages, and a page of one row (no shared row possible), never page.
    CHECK(PageCount(4, 9) == 1);
    CHECK(PageCount(15, 1) == 1);
}

TEST_CASE("every row of a paged grid is on some page and the last page ends on the last row")
{
    using namespace UI::Items::Paging;
    for (int rows = 2; rows <= 30; ++rows)
    {
        for (int shown = 2; shown <= rows; ++shown)
        {
            const int pages = PageCount(rows, shown);
            CHECK(FirstRowOf(0, rows, shown) == 0);
            CHECK(FirstRowOf(pages - 1, rows, shown) + shown == rows);
            for (int page = 1; page < pages; ++page)
            {
                // Each page starts on or before the row the page before ended on: no row is skipped.
                CHECK(FirstRowOf(page, rows, shown) <= FirstRowOf(page - 1, rows, shown) + shown - 1);
                CHECK(FirstRowOf(page, rows, shown) > FirstRowOf(page - 1, rows, shown));
            }
        }
    }
}

TEST_CASE("a grid's drawn height tells how many of its rows show")
{
    using namespace UI::Items::Paging;
    CHECK(ShownRows(300.f, 20.f, 15) == 15);
    CHECK(ShownRows(160.f, 20.f, 15) == 8);
    // A fraction of a pixel short still shows the row.
    CHECK(ShownRows(159.6f, 20.f, 15) == 8);
    CHECK(ShownRows(400.f, 20.f, 15) == 15);
    // Not laid out yet: all of them.
    CHECK(ShownRows(0.f, 20.f, 15) == 15);
    CHECK(ShownRows(5.f, 20.f, 15) == 1);
}

TEST_CASE("a grid showing a page of its rows finds and places cells in the grid's own rows")
{
    const GridGeometry whole{100.f, 200.f, 20.f, 20.f, 8, 15};
    const GridGeometry page = whole.ShowingRows(7, 8);
    CHECK(page.FirstShownRow() == 7);
    CHECK(page.ShownRows() == 8);
    CHECK(page.Rows() == 15);

    int column = -1;
    int row = -1;
    // The page's top-left cell is row 7.
    REQUIRE(page.CellAt(100.f, 200.f, column, row));
    CHECK(column == 0);
    CHECK(row == 7);
    REQUIRE(page.CellAt(259.f, 359.f, column, row));
    CHECK(column == 7);
    CHECK(row == 14);
    // Only the shown rows are under the grid's box.
    CHECK_FALSE(page.CellAt(110.f, 360.f, column, row));
    CHECK(page.Bounds().height == doctest::Approx(160.f));

    // Boxes are drawn from the page's top.
    const auto box = page.CellsRect(2, 9, 1, 2);
    CHECK(box.x == doctest::Approx(140.f));
    CHECK(box.y == doctest::Approx(240.f));
    // An item standing above the page starts above its box.
    CHECK(page.CellsRect(0, 5, 1, 4).y == doctest::Approx(160.f));

    // A held item whose first cell is above the page lands on the hidden row it is over.
    REQUIRE(page.ItemCellAt(100.f, 180.f, column, row));
    CHECK(row == 6);
    // Off the grid entirely, above row 0, it is outside as before.
    const GridGeometry first = whole.ShowingRows(0, 8);
    CHECK_FALSE(first.ItemCellAt(100.f, 180.f, column, row));
    CHECK(row == -1);

    // Which items the page shows any of.
    CHECK(page.ShowsAnyOf(5, 3));
    CHECK_FALSE(page.ShowsAnyOf(5, 2));
    CHECK(page.ShowsAnyOf(14, 1));
    CHECK_FALSE(first.ShowsAnyOf(8, 4));
    CHECK(first.ShowsAnyOf(7, 4));
}

TEST_CASE("a page of rows stays inside the grid")
{
    const GridGeometry whole{0.f, 0.f, 20.f, 20.f, 8, 15};
    CHECK(whole.ShownRows() == 15);
    CHECK(whole.FirstShownRow() == 0);
    const GridGeometry tooLow = whole.ShowingRows(12, 8);
    CHECK(tooLow.FirstShownRow() == 7);
    const GridGeometry tooMany = whole.ShowingRows(3, 40);
    CHECK(tooMany.ShownRows() == 15);
    CHECK(tooMany.FirstShownRow() == 0);
}
