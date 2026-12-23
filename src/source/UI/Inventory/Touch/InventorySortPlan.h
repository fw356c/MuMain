// The plan behind the inventory's Organizar button on touch (docs/touch-controls.md, Items): where every item of the
// grid goes so they lie packed by size, then by kind, and the moves, one item at a time, that get them there through
// the game's ordinary item moves. Free of game state so it can be unit-tested.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace UI::Inventory::Touch
{
struct SortItem
{
    // The item's key, which identifies it from move to move.
    std::uint32_t id = 0;
    int column = 0;
    int row = 0;
    int width = 1;
    int height = 1;
    // The item's type (group * 512 + number): equal types end up side by side.
    int kind = 0;
    int level = 0;
};

struct SortMove
{
    std::uint32_t id = 0;
    int column = 0;
    int row = 0;
};

// Where each item goes: the biggest first (cells, then height), then by kind and level, each in the first free place
// reading the grid left to right, top to bottom. None when they don't all fit that way.
[[nodiscard]] std::optional<std::vector<SortMove>> SortedPlaces(int columns, int rows,
                                                                const std::vector<SortItem>& items);

// The moves that take the items from where they lie to their sorted places, each into cells free at that moment
// (an item in the way first moves to free cells that no item still waits for). Empty when they already lie sorted;
// none when it can't be done that way (too full a grid, or they don't fit packed).
[[nodiscard]] std::optional<std::vector<SortMove>> PlanSort(int columns, int rows, const std::vector<SortItem>& items);
} // namespace UI::Inventory::Touch
