#pragma once

// Where an item grid's cells are, in window pixels: the theme's .item-grid box and
// .item-cell pitch (CInventoryCtrl::FollowGridPx()), or the original's 20-unit cells until the
// document has laid out. A theme may draw fewer rows than the grid has (the touch layouts of the
// 8x15 vault and shop): the grid then shows a page of its rows, and every point and box below is
// that page's, in the grid's own row numbers.
namespace UI::Items
{
struct GridRect
{
    float x = 0.f;
    float y = 0.f;
    float width = 0.f;
    float height = 0.f;
};

class GridGeometry
{
public:
    static constexpr float DefaultPitch = 20.f;

    GridGeometry() = default;
    // (left, top) is where the first shown row starts.
    GridGeometry(float left, float top, float pitchX, float pitchY, int columns, int rows);

    // The same grid showing `shownRows` rows from `firstRow` (clamped into the grid).
    GridGeometry ShowingRows(int firstRow, int shownRows) const;

    float Left() const { return m_Left; }
    float Top() const { return m_Top; }
    float PitchX() const { return m_PitchX; }
    float PitchY() const { return m_PitchY; }
    int Columns() const { return m_Columns; }
    int Rows() const { return m_Rows; }
    int FirstShownRow() const
    {
        return m_FirstRow;
    }
    int ShownRows() const
    {
        return m_ShownRows;
    }
    // Whether any of rows [row, row + height) is shown.
    bool ShowsAnyOf(int row, int height) const;
    // The shown rows' box.
    GridRect Bounds() const
    {
        return {m_Left, m_Top, m_Columns * m_PitchX, m_ShownRows * m_PitchY};
    }

    bool Contains(float x, float y) const;
    // The cell holding (x, y); false outside the grid.
    bool CellAt(float x, float y, int& column, int& row) const;
    // The cell (x, y) falls in, also outside the grid, one further out on the negative side as
    // the original counted it: where an item hanging off the grid starts.
    void CellOf(float x, float y, int& column, int& row) const;
    // Whether (column, row) is one of the grid's cells, shown or not.
    bool HasCell(int column, int row) const;
    // The cell an item whose box starts at (left, top) lands on, also outside the grid (see CellOf):
    // the one holding the centre of its first cell, as the original counted it. A box a few pixels
    // off a cell line, from rounding a fractional pitch or from the pointer's hold, still lands on
    // the nearest cell.
    void ItemCellOf(float left, float top, int& column, int& row) const;
    // ItemCellOf, and whether that cell is in the grid.
    bool ItemCellAt(float left, float top, int& column, int& row) const;
    // The box of `width` x `height` cells from (column, row).
    GridRect CellsRect(int column, int row, int width, int height) const;

    bool operator==(const GridGeometry&) const = default;

private:
    float m_Left = 0.f;
    float m_Top = 0.f;
    float m_PitchX = DefaultPitch;
    float m_PitchY = DefaultPitch;
    int m_Columns = 0;
    int m_Rows = 0;
    int m_FirstRow = 0;
    int m_ShownRows = 0;
};

// The pages of a grid that shows fewer rows than it has. Two pages in a row share one row, so an
// item standing on the line between them is whole on neither but seen on both, and the last page
// ends on the grid's last row: the 8x15 vault shown 8 rows at a time has two pages, rows 0-7 and
// 7-14.
namespace Paging
{
// How many rows of a grid of `rows` rows a box `drawnHeight` tall at `pitchY` shows: all of them
// unless the box is clearly shorter (at least one).
int ShownRows(float drawnHeight, float pitchY, int rows);
// How many pages it takes to show `rows` rows `shownRows` at a time (1 when they all show).
int PageCount(int rows, int shownRows);
// The first row of page `page` (from 0; clamped to the pages there are).
int FirstRowOf(int page, int rows, int shownRows);
} // namespace Paging

// Where the pointer holds a dragged item, in cells from its top-left, so a drag keeps its hold
// across grids of different pitches.
struct PickupAnchor
{
    float column = 0.f;
    float row = 0.f;
};

// The item's top-left under the pointer, in a grid of the given pitch.
void AnchoredTopLeft(float pointerX, float pointerY, const PickupAnchor& anchor, float pitchX, float pitchY,
                     int& left, int& top);

// Where a held item is in a grid: its whole-pixel top-left (AnchoredTopLeft) and the cell it lands on, the one
// under its first cell's centre (GridGeometry::ItemCellOf), also outside the grid.
struct HeldItemPlace
{
    int left = 0;
    int top = 0;
    int column = 0;
    int row = 0;
};

// The held item's place in `grid`, with the pointer at (pointerX, pointerY) there. The drop and the drop preview
// both use it.
HeldItemPlace PlaceHeldItem(const GridGeometry& grid, float pointerX, float pointerY, const PickupAnchor& anchor);

// Moves the place of an item of `width` x `height` cells fully into the grid, when the pointer is in the grid: a tap on
// a cell at its edge doesn't let the item hang over.
HeldItemPlace KeepInGrid(const GridGeometry& grid, float pointerX, float pointerY, int width, int height,
                         HeldItemPlace place);
} // namespace UI::Items
