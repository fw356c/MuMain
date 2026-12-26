#pragma once

#include "GameLogic/NPCs/CastleHuntFee.h"

#include <array>
#include <cstdint>
#include <functional>
#include <string>

namespace GameLogic::Castle
{
// The words a fee is written with, in the player's language.
struct FeeTextWords
{
    // The coins' names, indexed by FeeCoin ("Zen", "WCoin (C)", ...).
    std::array<std::wstring, FeeCoinCount> coinNames;
    // What a fee of nothing reads ("Free").
    std::wstring free;
    // Between an amount and what it counts; a no-break space keeps a part on one line where the text wraps.
    std::wstring partSpace = L" ";
};

using FormatAmount = std::function<std::wstring(std::uint32_t amount)>;
using NameItem = std::function<std::wstring(const FeeItem& item)>;

// The fee in one line, e.g. "100,000 Zen + 50 WCoin (C) + 2x Jewel of Bless": each coin with an amount, then each
// item, joined by " + "; `words.free` when it asks for nothing. Amounts are written by formatAmount (the client's
// digit grouping), item names by nameItem.
[[nodiscard]] std::wstring FormatFee(const HuntFee& fee, const FeeTextWords& words, const FormatAmount& formatAmount,
                                     const NameItem& nameItem);
} // namespace GameLogic::Castle
