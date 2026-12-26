#include "GameLogic/NPCs/CastleHuntFeeDraft.h"
#include "GameLogic/NPCs/CastleHuntFeeText.h"

#include "doctest.h"

#include <string>

namespace
{
using namespace GameLogic::Castle;

FeeTextWords Words()
{
    return {{L"Zen", L"WCoin (C)", L"WCoin (P)", L"Goblin Points"}, L"Free"};
}

std::wstring Grouped(std::uint32_t amount)
{
    std::wstring digits = std::to_wstring(amount);
    for (int at = static_cast<int>(digits.size()) - 3; at > 0; at -= 3)
        digits.insert(static_cast<std::size_t>(at), L".");
    return digits;
}

std::wstring Name(const FeeItem& item)
{
    return item.number == 13 ? L"Jewel of Bless" : L"Jewel of Soul";
}

HuntFeeInfo Info()
{
    HuntFeeInfo info;
    info.enabledCoinMask = 0x07; // Zen, WCoin (C), WCoin (P)
    info.maximumCoins = {300000, 1000, 500, 100};
    info.allowedItems = {{14, 13, 0, 10}, {14, 14, 0, 5}};
    info.fee.coins = {100000, 50, 0, 0};
    info.fee.items = {{14, 13, 0, 2}};
    info.openToOthers = true;
    return info;
}
} // namespace

TEST_CASE("CastleHuntFeeText: the fee reads its coins, then its items, joined by plus signs")
{
    HuntFee fee;
    fee.coins = {100000, 50, 0, 0};
    fee.items = {{14, 13, 0, 2}};
    CHECK(FormatFee(fee, Words(), Grouped, Name) == L"100.000 Zen + 50 WCoin (C) + 2x Jewel of Bless");

    fee.coins = {0, 0, 0, 7};
    fee.items = {{14, 13, 0, 0}, {14, 14, 0, 1}};
    CHECK(FormatFee(fee, Words(), Grouped, Name) == L"7 Goblin Points + 1x Jewel of Soul");
}

TEST_CASE("CastleHuntFeeText: a fee of nothing reads as free")
{
    CHECK(FormatFee(HuntFee{}, Words(), Grouped, Name) == L"Free");
}

TEST_CASE("CastleHuntFeeDraft: it starts from the fee in force and keeps every amount within the limits")
{
    HuntFeeDraft draft;
    draft.Reset(Info());
    CHECK(draft.Coin(FeeCoin::Zen) == 100000);
    CHECK(draft.OpenToOthers());
    CHECK(draft.Rows()[0] == HuntFeeDraft::ItemRow{0, 2});

    draft.SetCoin(FeeCoin::Zen, 999999);
    CHECK(draft.Coin(FeeCoin::Zen) == 300000);
    draft.SetCoin(FeeCoin::GoblinPoints, 10);
    CHECK(draft.Coin(FeeCoin::GoblinPoints) == 0);

    draft.StepQuantity(0, 20);
    CHECK(draft.Rows()[0].quantity == 10);
    draft.StepQuantity(0, -20);
    CHECK(draft.Rows()[0].quantity == 1);
}

TEST_CASE("CastleHuntFeeDraft: an item row cycles through the allowed items and none")
{
    HuntFeeDraft draft;
    draft.Reset(Info());
    draft.CycleItem(1, 1);
    CHECK(draft.Rows()[1] == HuntFeeDraft::ItemRow{0, 1});
    draft.CycleItem(1, 1);
    CHECK(draft.Rows()[1].allowedIndex == 1);
    draft.CycleItem(1, 1);
    CHECK(draft.Rows()[1] == HuntFeeDraft::ItemRow{-1, 0});
    draft.CycleItem(1, -1);
    CHECK(draft.Rows()[1].allowedIndex == 1);

    const HuntFee fee = draft.Fee();
    REQUIRE(fee.items.size() == 2);
    CHECK(fee.items[1] == FeeItem{14, 14, 0, 1});
}

TEST_CASE("CastleHuntFeeDraft: an item the server no longer allows is left out")
{
    HuntFeeInfo info = Info();
    info.fee.items = {{12, 15, 0, 1}, {14, 14, 0, 9}};
    HuntFeeDraft draft;
    draft.Reset(info);
    CHECK(draft.Rows()[0] == HuntFeeDraft::ItemRow{1, 5});
    CHECK(draft.Rows()[1].allowedIndex == -1);
}

TEST_CASE("CastleHuntFeeText: the space inside a part is the one the words give")
{
    FeeTextWords words = Words();
    words.partSpace = L"\u00A0";
    HuntFee fee;
    fee.coins = {5, 0, 0, 0};
    fee.items = {{14, 13, 0, 3}};
    CHECK(FormatFee(fee, words, Grouped, Name) == L"5\u00A0Zen + 3x\u00A0Jewel of Bless");
}
