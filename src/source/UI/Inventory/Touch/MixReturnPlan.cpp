#include "stdafx.h"
#include "UI/Inventory/Touch/MixReturnPlan.h"

#include <algorithm>
#include <numeric>

namespace UI::Inventory::Touch
{
namespace
{
// The first free places of the biggest items can leave no room for the others, so other places are tried too; so many
// at most, as a frame waits for the answer.
constexpr int MaxTries = 20000;

class Packing
{
public:
    Packing(int columns, int rows, std::vector<bool> taken, const std::vector<ReturnItem>& items)
        : m_columns(columns), m_rows(rows), m_taken(std::move(taken)), m_items(items), m_order(items.size()),
          m_places(items.size())
    {
        std::iota(m_order.begin(), m_order.end(), std::size_t{0});
        std::ranges::stable_sort(m_order,
                                 [&items](std::size_t a, std::size_t b)
                                 {
                                     const int sizeA = items[a].width * items[a].height;
                                     const int sizeB = items[b].width * items[b].height;
                                     return sizeA != sizeB ? sizeA > sizeB : items[a].height > items[b].height;
                                 });
    }

    bool PlaceFrom(std::size_t next)
    {
        if (next == m_order.size())
            return true;
        const std::size_t index = m_order[next];
        const ReturnItem& item = m_items[index];
        for (int row = 0; row + item.height <= m_rows; ++row)
        {
            for (int column = 0; column + item.width <= m_columns; ++column)
            {
                if (!IsFree(column, row, item))
                    continue;
                if (++m_tries > MaxTries)
                    return false;
                Mark(column, row, item, true);
                m_places[index] = {column, row};
                if (PlaceFrom(next + 1))
                    return true;
                Mark(column, row, item, false);
            }
        }
        return false;
    }

    [[nodiscard]] const std::vector<ReturnPlace>& Places() const
    {
        return m_places;
    }

private:
    [[nodiscard]] bool IsFree(int column, int row, const ReturnItem& item) const
    {
        for (int y = row; y < row + item.height; ++y)
            for (int x = column; x < column + item.width; ++x)
                if (m_taken[static_cast<std::size_t>(y * m_columns + x)])
                    return false;
        return true;
    }

    void Mark(int column, int row, const ReturnItem& item, bool taken)
    {
        for (int y = row; y < row + item.height; ++y)
            for (int x = column; x < column + item.width; ++x)
                m_taken[static_cast<std::size_t>(y * m_columns + x)] = taken;
    }

    int m_columns;
    int m_rows;
    std::vector<bool> m_taken;
    const std::vector<ReturnItem>& m_items;
    std::vector<std::size_t> m_order;
    std::vector<ReturnPlace> m_places;
    int m_tries = 0;
};
} // namespace

std::optional<std::vector<ReturnPlace>> PlanReturn(int columns, int rows, std::vector<bool> taken,
                                                   const std::vector<ReturnItem>& items)
{
    if (columns <= 0 || rows <= 0 || taken.size() != static_cast<std::size_t>(columns * rows))
        return std::nullopt;
    Packing packing(columns, rows, std::move(taken), items);
    if (!packing.PlaceFrom(0))
        return std::nullopt;
    return packing.Places();
}
} // namespace UI::Inventory::Touch
