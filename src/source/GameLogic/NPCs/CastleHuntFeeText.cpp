#include "GameLogic/NPCs/CastleHuntFeeText.h"

namespace GameLogic::Castle
{
std::wstring FormatFee(const HuntFee& fee, const FeeTextWords& words, const FormatAmount& formatAmount,
                       const NameItem& nameItem)
{
    if (fee.IsFree())
        return words.free;

    std::wstring text;
    auto append = [&text](const std::wstring& part)
    {
        if (!text.empty())
            text += L" + ";
        text += part;
    };

    for (std::size_t coin = 0; coin < FeeCoinCount; ++coin)
    {
        if (fee.coins[coin] > 0)
            append(formatAmount(fee.coins[coin]) + words.partSpace + words.coinNames[coin]);
    }

    for (const FeeItem& item : fee.items)
    {
        if (item.quantity > 0)
            append(std::to_wstring(item.quantity) + L"x" + words.partSpace + nameItem(item));
    }
    return text;
}
} // namespace GameLogic::Castle
