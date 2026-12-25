#include "stdafx.h"
#include "UI/Inventory/ItemGridModel.h"

#include "I18N/All.h"

#include <RmlUi/Core/DataModelHandle.h>

#include <utility>

void UI::Items::RegisterItemGridCells(Rml::DataModelConstructor& c)
{
    if (auto cell = c.RegisterStruct<ItemGridCell>())
    {
        cell.RegisterMember("tint", &ItemGridCell::tint);
        cell.RegisterMember("drop", &ItemGridCell::drop);
        cell.RegisterMember("count", &ItemGridCell::count);
    }
    c.RegisterArray<ItemGridCells>();
}

void UI::Items::BindItemGridPage(Rml::DataModelConstructor& c, ItemGridPage& page, std::function<void(int)> turn)
{
    if (auto pageStruct = c.RegisterStruct<ItemGridPage>())
    {
        pageStruct.RegisterMember("page", &ItemGridPage::page);
        pageStruct.RegisterMember("pages", &ItemGridPage::pages);
        pageStruct.RegisterMember("before", &ItemGridPage::before);
        pageStruct.RegisterMember("after", &ItemGridPage::after);
    }
    c.Bind("grid_page", &page);
    c.BindEventCallback("grid_page_turn",
                        [turn = std::move(turn)](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (!args.empty())
                                turn(args[0].Get<int>());
                        });
}

std::wstring UI::Items::PagedTitle(const std::wstring& title, const ItemGridPage& page)
{
    if (page.pages <= 1)
        return title;
    wchar_t pageText[64] = {};
    mu_swprintf(pageText, I18N::Game::TouchGridPage, page.page, page.pages);
    return title + L" \u00b7 " + pageText;
}
