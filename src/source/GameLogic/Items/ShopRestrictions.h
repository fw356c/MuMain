#pragma once

typedef struct tagITEM ITEM;

namespace GameLogic::Items
{
    bool IsPersonalShopBan(const ITEM* pItem);
    bool IsSellingBan(const ITEM* pItem);

    // A merchant takes a time-limited item, like the start items, for a token price only. It has to match the
    // server's price. Items which are only sellable once their rental time ran out keep their own price.
    constexpr int kTimeLimitedItemSellingPrice = 1;
    bool IsSoldForTokenPrice(const ITEM* pItem);

    // Whether the player has to confirm the sale: a valuable item, or a time-limited one which still works.
    bool NeedsSaleConfirmation(const ITEM* pItem);
    bool IsRepairBan(const ITEM* pItem);
}
