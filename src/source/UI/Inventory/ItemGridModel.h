#pragma once

#include <RmlUi/Core/Types.h>

#include <functional>
#include <string>
#include <vector>

namespace Rml
{
class DataModelConstructor;
}

// A native item grid (CInventoryCtrl) as its document draws it: one entry per cell, in row order.
// The theme's item_grid.rcss styles the classes; the items themselves are 3D, drawn into the
// window's render target over the cells.
namespace UI::Items
{
struct ItemGridCell
{
    // Under an item: "tint-normal", "tint-durability-50", "-70", "-80", "-100", "tint-untradeable".
    Rml::String tint;
    // Under the item on the cursor: "drop-free" (an empty cell), "drop-blocked" (empty, but the
    // window refuses it), "drop-valid" (an item it acts on: a jewel, a stack), "drop-invalid".
    Rml::String drop;
    // An item's stack count, on its top-right cell.
    Rml::String count;

    bool operator==(const ItemGridCell&) const = default;
};
using ItemGridCells = std::vector<ItemGridCell>;

// Registers ItemGridCell and its array on a window's data model, once per constructor.
void RegisterItemGridCells(Rml::DataModelConstructor& c);

// The page of rows a grid shows when its theme draws fewer rows than it has (the touch layouts of
// the 8x15 vault and shop, UI::Items::Paging): the cells above are that page's. One page when the
// theme draws them all.
struct ItemGridPage
{
    int page = 1; // from 1
    int pages = 1;
    // The items none of whose cells the page shows, on the rows before it and after it.
    int before = 0;
    int after = 0;

    bool operator==(const ItemGridPage&) const = default;
};

// Binds `page` as "grid_page" (grid_page.page, .pages, .before, .after) and the document's
// grid_page_turn(step) to `turn` (-1 the page before, 1 the page after).
void BindItemGridPage(Rml::DataModelConstructor& c, ItemGridPage& page, std::function<void(int)> turn);

// The window's title with the page it shows ("Baú 1/2 (Aberto) · pág. 1/2"), or as it is with one page.
std::wstring PagedTitle(const std::wstring& title, const ItemGridPage& page);
} // namespace UI::Items
