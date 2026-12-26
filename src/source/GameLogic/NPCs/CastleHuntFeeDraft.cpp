#include "GameLogic/NPCs/CastleHuntFeeDraft.h"

#include <algorithm>

namespace GameLogic::Castle
{
namespace
{
int AllowedIndexOf(const HuntFeeInfo& info, const FeeItem& item)
{
    for (std::size_t i = 0; i < info.allowedItems.size(); ++i)
    {
        const AllowedFeeItem& allowed = info.allowedItems[i];
        if (allowed.group == item.group && allowed.number == item.number && allowed.level == item.level)
            return static_cast<int>(i);
    }
    return -1;
}
} // namespace

void HuntFeeDraft::Reset(const HuntFeeInfo& info)
{
    m_Info = info;
    m_OpenToOthers = info.openToOthers;
    m_Coins = {};
    for (std::size_t coin = 0; coin < FeeCoinCount; ++coin)
        SetCoin(static_cast<FeeCoin>(coin), info.fee.coins[coin]);

    m_Rows = {};
    std::size_t row = 0;
    for (const FeeItem& item : info.fee.items)
    {
        const int index = AllowedIndexOf(info, item);
        if (index < 0 || item.quantity == 0 || row >= m_Rows.size())
            continue;
        m_Rows[row].allowedIndex = index;
        m_Rows[row].quantity = 1;
        StepQuantity(row, item.quantity - 1);
        ++row;
    }
}

void HuntFeeDraft::SetCoin(FeeCoin coin, std::uint32_t amount)
{
    const auto index = static_cast<std::size_t>(coin);
    if (index >= FeeCoinCount)
        return;
    m_Coins[index] = m_Info.IsCoinEnabled(coin) ? std::min(amount, m_Info.maximumCoins[index]) : 0;
}

void HuntFeeDraft::CycleItem(std::size_t row, int step)
{
    if (row >= m_Rows.size())
        return;

    // The choices are "none" (-1) and each allowed item, in a ring.
    const int choices = static_cast<int>(m_Info.allowedItems.size()) + 1;
    ItemRow& item = m_Rows[row];
    const int next = ((item.allowedIndex + 1 + step) % choices + choices) % choices - 1;
    item.allowedIndex = next;
    item.quantity = next < 0 ? 0 : 1;
}

void HuntFeeDraft::StepQuantity(std::size_t row, int step)
{
    const AllowedFeeItem* allowed = AllowedItemOf(row);
    if (allowed == nullptr)
        return;

    const int maximum = std::max<int>(allowed->maximumQuantity, 1);
    m_Rows[row].quantity = static_cast<std::uint8_t>(std::clamp(m_Rows[row].quantity + step, 1, maximum));
}

const AllowedFeeItem* HuntFeeDraft::AllowedItemOf(std::size_t row) const
{
    if (row >= m_Rows.size())
        return nullptr;
    const int index = m_Rows[row].allowedIndex;
    if (index < 0 || index >= static_cast<int>(m_Info.allowedItems.size()))
        return nullptr;
    return &m_Info.allowedItems[static_cast<std::size_t>(index)];
}

HuntFee HuntFeeDraft::Fee() const
{
    HuntFee fee;
    fee.coins = m_Coins;
    for (std::size_t row = 0; row < m_Rows.size(); ++row)
    {
        const AllowedFeeItem* allowed = AllowedItemOf(row);
        if (allowed == nullptr || m_Rows[row].quantity == 0)
            continue;
        fee.items.push_back({allowed->group, allowed->number, allowed->level, m_Rows[row].quantity});
    }
    return fee;
}
} // namespace GameLogic::Castle
