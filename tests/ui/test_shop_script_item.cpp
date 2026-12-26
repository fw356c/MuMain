// Tests of how the cash shop reads the item of a script entry: its code and, after a '+', its level.

#include "doctest.h"

#include "GameShop/ShopScriptItem.h"

using GameShop::ParseScriptItem;

TEST_CASE("a cash shop script item without a level is the code at level 0 [ui][cash-shop]")
{
    const GameShop::ScriptItem item = ParseScriptItem(L"7179");
    CHECK(item.code == 7179);
    CHECK(item.level == 0);
}

TEST_CASE("a cash shop script item carries its level after a '+' [ui][cash-shop]")
{
    // Box of Kundun +1 to +5 is Box of Luck (14/11) +8 to +12.
    const GameShop::ScriptItem first = ParseScriptItem(L"7179+8");
    CHECK(first.code == 7179);
    CHECK(first.level == 8);
    CHECK(ParseScriptItem(L"7179+12").level == 12);
}

TEST_CASE("a cash shop script item's code is what a plain number reader gets [ui][cash-shop]")
{
    // Old clients read the field with _wtoi, which stops at the '+'.
    CHECK(ParseScriptItem(L"7179+8").code == static_cast<int>(std::wcstol(L"7179+8", nullptr, 10)));
}

TEST_CASE("a cash shop script item ignores a level that is no item level [ui][cash-shop]")
{
    CHECK(ParseScriptItem(L"7179+16").level == 0);
    CHECK(ParseScriptItem(L"7179+-1").level == 0);
    CHECK(ParseScriptItem(L"7179+").level == 0);
    CHECK(ParseScriptItem(L"7179+x").level == 0);
    CHECK(ParseScriptItem(L"7179+16").code == 7179);
}

TEST_CASE("an empty or missing cash shop script item is code 0 at level 0 [ui][cash-shop]")
{
    CHECK(ParseScriptItem(L"").code == 0);
    CHECK(ParseScriptItem(L"").level == 0);
    CHECK(ParseScriptItem(nullptr).code == 0);
}
