#include "UI/Inventory/Touch/InventorySortPlan.h"

#include <algorithm>
#include <cstddef>

namespace UI::Inventory::Touch
{
namespace
{
// Whose item lies on each cell (an index into the items), or none.
class Occupancy
{
public:
    static constexpr int Free = -1;

    Occupancy(int columns, int rows)
        : m_columns(columns), m_rows(rows), m_cells(static_cast<std::size_t>(columns * rows), Free)
    {
    }

    [[nodiscard]] bool Fits(int column, int row, int width, int height, int ignoring = Free) const
    {
        if (column < 0 || row < 0 || column + width > m_columns || row + height > m_rows)
            return false;
        for (int y = row; y < row + height; ++y)
        {
            for (int x = column; x < column + width; ++x)
            {
                const int owner = At(x, y);
                if (owner != Free && owner != ignoring)
                    return false;
            }
        }
        return true;
    }

    void Fill(int column, int row, int width, int height, int owner)
    {
        for (int y = row; y < row + height; ++y)
        {
            for (int x = column; x < column + width; ++x)
                m_cells[static_cast<std::size_t>(y * m_columns + x)] = owner;
        }
    }

    [[nodiscard]] int At(int column, int row) const
    {
        return m_cells[static_cast<std::size_t>(row * m_columns + column)];
    }

    [[nodiscard]] int Columns() const
    {
        return m_columns;
    }
    [[nodiscard]] int Rows() const
    {
        return m_rows;
    }

private:
    int m_columns;
    int m_rows;
    std::vector<int> m_cells;
};

bool ComesFirst(const SortItem& a, const SortItem& b)
{
    const int areaA = a.width * a.height;
    const int areaB = b.width * b.height;
    if (areaA != areaB)
        return areaA > areaB;
    if (a.height != b.height)
        return a.height > b.height;
    if (a.kind != b.kind)
        return a.kind < b.kind;
    if (a.level != b.level)
        return a.level > b.level;
    return a.id < b.id;
}

bool Overlaps(const SortMove& place, const SortItem& placeItem, int column, int row, int width, int height)
{
    return place.column < column + width && column < place.column + placeItem.width && place.row < row + height &&
           row < place.row + placeItem.height;
}

// The state the moves are planned on: where each item lies now and where it goes.
struct Planning
{
    std::vector<SortItem> items;
    std::vector<SortMove> targets; // same order as items
    Occupancy cells;
    std::vector<SortMove> moves;

    [[nodiscard]] bool Placed(std::size_t i) const
    {
        return items[i].column == targets[i].column && items[i].row == targets[i].row;
    }

    [[nodiscard]] bool AllPlaced() const
    {
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            if (!Placed(i))
                return false;
        }
        return true;
    }

    void MoveTo(std::size_t i, int column, int row)
    {
        SortItem& item = items[i];
        cells.Fill(item.column, item.row, item.width, item.height, Occupancy::Free);
        item.column = column;
        item.row = row;
        cells.Fill(column, row, item.width, item.height, static_cast<int>(i));
        moves.push_back({item.id, column, row});
    }

    // Moves an unplaced item whose sorted place is free now; false when there is none.
    bool PlaceOne()
    {
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            const SortItem& item = items[i];
            if (!Placed(i) &&
                cells.Fits(targets[i].column, targets[i].row, item.width, item.height, static_cast<int>(i)))
            {
                MoveTo(i, targets[i].column, targets[i].row);
                return true;
            }
        }
        return false;
    }

    // Whether the cells are free now and no unplaced item but `except` waits for them.
    [[nodiscard]] bool IsParking(int column, int row, int width, int height, std::size_t except) const
    {
        if (!cells.Fits(column, row, width, height))
            return false;
        for (std::size_t j = 0; j < items.size(); ++j)
        {
            if (j != except && !Placed(j) && Overlaps(targets[j], items[j], column, row, width, height))
                return false;
        }
        return true;
    }

    // Moves an item that is in the way of the first unplaced item's sorted place to cells no one waits for.
    bool ClearOne()
    {
        for (std::size_t waiting = 0; waiting < items.size(); ++waiting)
        {
            if (Placed(waiting))
                continue;
            const SortMove& place = targets[waiting];
            const SortItem& waitingItem = items[waiting];
            for (std::size_t blocker = 0; blocker < items.size(); ++blocker)
            {
                const SortItem& b = items[blocker];
                if (blocker == waiting || !Overlaps(place, waitingItem, b.column, b.row, b.width, b.height))
                    continue;
                if (ParkSomewhere(blocker))
                    return true;
            }
        }
        return false;
    }

    bool ParkSomewhere(std::size_t i)
    {
        const SortItem& item = items[i];
        for (int row = cells.Rows() - item.height; row >= 0; --row)
        {
            for (int column = cells.Columns() - item.width; column >= 0; --column)
            {
                if (IsParking(column, row, item.width, item.height, i))
                {
                    MoveTo(i, column, row);
                    return true;
                }
            }
        }
        return false;
    }
};
} // namespace

std::optional<std::vector<SortMove>> SortedPlaces(int columns, int rows, const std::vector<SortItem>& items)
{
    std::vector<std::size_t> order(items.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::stable_sort(order.begin(), order.end(),
                     [&items](std::size_t a, std::size_t b) { return ComesFirst(items[a], items[b]); });

    Occupancy cells(columns, rows);
    std::vector<SortMove> places(items.size());
    for (const std::size_t i : order)
    {
        const SortItem& item = items[i];
        bool placed = false;
        for (int row = 0; row < rows && !placed; ++row)
        {
            for (int column = 0; column < columns && !placed; ++column)
            {
                if (!cells.Fits(column, row, item.width, item.height))
                    continue;
                cells.Fill(column, row, item.width, item.height, static_cast<int>(i));
                places[i] = {item.id, column, row};
                placed = true;
            }
        }
        if (!placed)
            return std::nullopt;
    }
    return places;
}

std::optional<std::vector<SortMove>> PlanSort(int columns, int rows, const std::vector<SortItem>& items)
{
    std::optional<std::vector<SortMove>> targets = SortedPlaces(columns, rows, items);
    if (!targets)
        return std::nullopt;

    Planning planning{items, *targets, Occupancy(columns, rows), {}};
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const SortItem& item = items[i];
        if (!planning.cells.Fits(item.column, item.row, item.width, item.height))
            return std::nullopt; // overlapping items: not a grid we know
        planning.cells.Fill(item.column, item.row, item.width, item.height, static_cast<int>(i));
    }

    // Every item reaches its place at most once, and is parked at most once per item placed before it.
    const std::size_t stepLimit = 4 * items.size() * items.size() + 1;
    while (planning.moves.size() < stepLimit)
    {
        if (planning.AllPlaced())
            return planning.moves;
        if (!planning.PlaceOne() && !planning.ClearOne())
            return std::nullopt;
    }
    return std::nullopt;
}
} // namespace UI::Inventory::Touch
