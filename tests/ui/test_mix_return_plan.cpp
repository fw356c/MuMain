#include "stdafx.h"

#include <doctest.h>

#include "UI/Inventory/Touch/MixReturnPlan.h"

#include <string>

using namespace UI::Inventory::Touch;

namespace
{
// The inventory's cells: '#' holds an item.
std::vector<bool> Cells(const std::vector<std::string>& rows)
{
    std::vector<bool> cells;
    for (const std::string& row : rows)
        for (const char cell : row)
            cells.push_back(cell == '#');
    return cells;
}

// Whether every place is inside the grid, free, and no other item's.
bool AreFreeAndApart(const std::vector<std::string>& rows, const std::vector<ReturnItem>& items,
                     const std::vector<ReturnPlace>& places)
{
    std::vector<bool> taken = Cells(rows);
    const int columns = static_cast<int>(rows.front().size());
    if (places.size() != items.size())
        return false;
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        for (int y = places[i].row; y < places[i].row + items[i].height; ++y)
        {
            for (int x = places[i].column; x < places[i].column + items[i].width; ++x)
            {
                if (x >= columns || y >= static_cast<int>(rows.size()) || taken[y * columns + x])
                    return false;
                taken[y * columns + x] = true;
            }
        }
    }
    return true;
}
} // namespace

TEST_CASE("PlanReturn finds a place for every item of the machine [ui][touch]")
{
    const std::vector<std::string> bag = {"##......", "##......", "........", "........"};
    const std::vector<ReturnItem> items = {{1, 1}, {2, 3}, {4, 3}, {1, 1}};
    const auto places = PlanReturn(8, 4, Cells(bag), items);
    REQUIRE(places);
    CHECK(AreFreeAndApart(bag, items, *places));
}

TEST_CASE("PlanReturn gives no place at all when one item doesn't fit [ui][touch]")
{
    // A jewel fits, the wings beside it don't.
    const std::vector<std::string> bag = {"########", "#######.", "########", "########"};
    CHECK(PlanReturn(8, 4, Cells(bag), {{1, 1}}));
    CHECK_FALSE(PlanReturn(8, 4, Cells(bag), {{1, 1}, {4, 3}}));
    CHECK_FALSE(PlanReturn(8, 4, Cells(bag), {{1, 1}, {1, 1}}));
}

TEST_CASE("PlanReturn needs the free cells together, not only enough of them [ui][touch]")
{
    const std::vector<std::string> bag = {".#.#", "#.#.", ".#.#", "#.#."};
    CHECK_FALSE(PlanReturn(4, 4, Cells(bag), {{2, 2}}));
}

TEST_CASE("PlanReturn tries other places when the first free ones leave no room for the rest [ui][touch]")
{
    // The 2x2 in the first free place would take the only column the 1x4 fits in.
    const std::vector<std::string> bag = {"..#.", "....", ".#..", ".###"};
    const std::vector<ReturnItem> items = {{2, 2}, {1, 4}};
    const auto places = PlanReturn(4, 4, Cells(bag), items);
    REQUIRE(places);
    CHECK(AreFreeAndApart(bag, items, *places));
}

TEST_CASE("PlanReturn of an empty machine has nothing to place, even with a full inventory [ui][touch]")
{
    const auto places = PlanReturn(8, 8, std::vector<bool>(64, true), {});
    REQUIRE(places);
    CHECK(places->empty());
}

TEST_CASE("PlanReturn gives up in time on a crowded inventory [ui][touch]")
{
    std::vector<bool> bag(64, false);
    bag[63] = true;
    CHECK_FALSE(PlanReturn(8, 8, bag, std::vector<ReturnItem>(32, {1, 2})));
}
