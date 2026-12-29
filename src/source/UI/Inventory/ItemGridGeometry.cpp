#include "ItemGridGeometry.h"

#include <algorithm>
#include <cmath>

namespace UI::Items
{
GridGeometry::GridGeometry(float left, float top, float pitchX, float pitchY, int columns, int rows)
    : m_Left(left), m_Top(top), m_PitchX(pitchX > 0.f ? pitchX : DefaultPitch),
      m_PitchY(pitchY > 0.f ? pitchY : DefaultPitch), m_Columns(columns), m_Rows(rows), m_ShownRows(rows)
{
}

GridGeometry GridGeometry::ShowingRows(int firstRow, int shownRows) const
{
    GridGeometry paged = *this;
    paged.m_ShownRows = std::clamp(shownRows, 0, m_Rows);
    paged.m_FirstRow = std::clamp(firstRow, 0, m_Rows - paged.m_ShownRows);
    return paged;
}

bool GridGeometry::ShowsAnyOf(int row, int height) const
{
    return row < m_FirstRow + m_ShownRows && row + height > m_FirstRow;
}

bool GridGeometry::Contains(float x, float y) const
{
    const GridRect box = Bounds();
    return x >= box.x && x < box.x + box.width && y >= box.y && y < box.y + box.height;
}

bool GridGeometry::CellAt(float x, float y, int& column, int& row) const
{
    if (!Contains(x, y))
        return false;
    column = static_cast<int>((x - m_Left) / m_PitchX);
    row = m_FirstRow + static_cast<int>((y - m_Top) / m_PitchY);
    if (column >= m_Columns)
        column = m_Columns - 1;
    if (row >= m_FirstRow + m_ShownRows)
        row = m_FirstRow + m_ShownRows - 1;
    return true;
}

void GridGeometry::CellOf(float x, float y, int& column, int& row) const
{
    if (CellAt(x, y, column, row))
        return;
    const float dx = x - m_Left;
    const float dy = y - m_Top;
    column = static_cast<int>(dx / m_PitchX) - (dx < 0.f ? 1 : 0);
    row = m_FirstRow + static_cast<int>(dy / m_PitchY) - (dy < 0.f ? 1 : 0);
}

bool GridGeometry::HasCell(int column, int row) const
{
    return column >= 0 && column < m_Columns && row >= 0 && row < m_Rows;
}

bool GridGeometry::ItemCellAt(float left, float top, int& column, int& row) const
{
    ItemCellOf(left, top, column, row);
    return HasCell(column, row);
}

void GridGeometry::ItemCellOf(float left, float top, int& column, int& row) const
{
    CellOf(left + m_PitchX / 2.f, top + m_PitchY / 2.f, column, row);
}

GridRect GridGeometry::CellsRect(int column, int row, int width, int height) const
{
    return {m_Left + column * m_PitchX, m_Top + (row - m_FirstRow) * m_PitchY, width * m_PitchX, height * m_PitchY};
}

void AnchoredTopLeft(float pointerX, float pointerY, const PickupAnchor& anchor, float pitchX, float pitchY,
                     int& left, int& top)
{
    left = static_cast<int>(std::lround(pointerX - anchor.column * pitchX));
    top = static_cast<int>(std::lround(pointerY - anchor.row * pitchY));
}

HeldItemPlace PlaceHeldItem(const GridGeometry& grid, float pointerX, float pointerY, const PickupAnchor& anchor)
{
    HeldItemPlace place;
    AnchoredTopLeft(pointerX, pointerY, anchor, grid.PitchX(), grid.PitchY(), place.left, place.top);
    grid.ItemCellOf(static_cast<float>(place.left), static_cast<float>(place.top), place.column, place.row);
    return place;
}

HeldItemPlace KeepInGrid(const GridGeometry& grid, float pointerX, float pointerY, int width, int height,
                         HeldItemPlace place)
{
    if (!grid.Contains(pointerX, pointerY) || width > grid.Columns() || height > grid.Rows())
        return place;

    const int column = std::clamp(place.column, 0, grid.Columns() - width);
    const int row = std::clamp(place.row, 0, grid.Rows() - height);
    if (column == place.column && row == place.row)
        return place;

    const GridRect box = grid.CellsRect(column, row, width, height);
    return {static_cast<int>(std::lround(box.x)), static_cast<int>(std::lround(box.y)), column, row};
}

namespace Paging
{
int ShownRows(float drawnHeight, float pitchY, int rows)
{
    if (rows <= 0 || pitchY <= 0.f || drawnHeight <= 0.f)
        return rows;
    // Rounded, so a box a fraction of a pixel short of its rows still shows them all.
    const int shown = static_cast<int>(std::lround(drawnHeight / pitchY));
    return std::clamp(shown, 1, rows);
}

int PageCount(int rows, int shownRows)
{
    if (shownRows <= 1 || shownRows >= rows)
        return 1;
    const int step = shownRows - 1;
    const int hiddenRows = rows - shownRows;
    return 1 + (hiddenRows + step - 1) / step;
}

int FirstRowOf(int page, int rows, int shownRows)
{
    const int last = PageCount(rows, shownRows) - 1;
    if (last == 0)
        return 0;
    const int clampedPage = std::clamp(page, 0, last);
    return std::min(clampedPage * (shownRows - 1), rows - shownRows);
}
} // namespace Paging
} // namespace UI::Items
