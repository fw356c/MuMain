#pragma once

#include "GameLogic/NPCs/CastleHuntFee.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace GameLogic::Castle
{
// The fee the castle owner's guild master is setting at the gate, before he confirms it: every amount within what the
// server allows (HuntFeeInfo's enabled coins and maximums, its allowed items and their maximum quantities).
class HuntFeeDraft
{
public:
    // One of the fee's item rows: the allowed item it asks for (-1: none) and how many.
    struct ItemRow
    {
        int allowedIndex = -1;
        std::uint8_t quantity = 0;

        bool operator==(const ItemRow&) const = default;
    };

    // Starts from the fee in force. An item the server no longer allows is left out.
    void Reset(const HuntFeeInfo& info);

    // The amount of a coin, at most its maximum; a coin the server doesn't allow stays 0.
    void SetCoin(FeeCoin coin, std::uint32_t amount);
    // The next (step 1) or previous (step -1) allowed item of the row, through "none".
    void CycleItem(std::size_t row, int step);
    // One more or fewer of the row's item, from 1 to its maximum.
    void StepQuantity(std::size_t row, int step);
    void SetOpenToOthers(bool open)
    {
        m_OpenToOthers = open;
    }

    [[nodiscard]] std::uint32_t Coin(FeeCoin coin) const
    {
        return m_Coins[static_cast<std::size_t>(coin)];
    }
    [[nodiscard]] const std::array<ItemRow, MaximumFeeItems>& Rows() const
    {
        return m_Rows;
    }
    [[nodiscard]] const AllowedFeeItem* AllowedItemOf(std::size_t row) const;
    [[nodiscard]] bool OpenToOthers() const
    {
        return m_OpenToOthers;
    }
    // The fee to send: the coins and the rows that ask for an item.
    [[nodiscard]] HuntFee Fee() const;

private:
    HuntFeeInfo m_Info;
    std::array<std::uint32_t, FeeCoinCount> m_Coins{};
    std::array<ItemRow, MaximumFeeItems> m_Rows{};
    bool m_OpenToOthers = false;
};
} // namespace GameLogic::Castle
