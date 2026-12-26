#pragma once

#include <cwchar>

namespace GameShop
{
// The '+' between the item code and the level in the item field of the cash shop script.
inline constexpr wchar_t kScriptItemLevelSeparator = L'+';
// The highest item level; a level above it (or below zero) is not an item level and shows the base item.
inline constexpr long kScriptItemMaxLevel = 15;

// The item a cash shop script entry shows and sells: the InGamePackageID field of IBSPackage.txt and IBSProduct.txt.
// The original script has the item code alone (group * 512 + number); our server's export adds the item's level after
// a '+' when it has one, e.g. "7179+8" for Box of Kundun +1 (Box of Luck +8). Readers which take the field as a number
// (_wtoi) stop at the '+' and still get the code, so old clients keep working with the new script.
struct ScriptItem
{
    int code = 0;
    int level = 0;
};

[[nodiscard]] inline ScriptItem ParseScriptItem(const wchar_t* field)
{
    if (field == nullptr)
        return {};

    wchar_t* end = nullptr;
    ScriptItem item;
    item.code = static_cast<int>(std::wcstol(field, &end, 10));
    if (*end != kScriptItemLevelSeparator)
        return item;

    const long level = std::wcstol(end + 1, nullptr, 10);
    if (level < 0 || level > kScriptItemMaxLevel)
        return item;

    item.level = static_cast<int>(level);
    return item;
}
} // namespace GameShop
