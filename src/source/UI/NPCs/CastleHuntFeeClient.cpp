#include "stdafx.h"

#include "UI/NPCs/CastleHuntFeeClient.h"

#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/NPCs/CastleHuntFeeText.h"
#include "I18N/All.h"
#include "Network/Server/CastleHuntFeePackets.h"
#include "Network/Server/WSclient.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/GenericConfirmDialog.h"
#include "UI/NPCs/CastleChestWindow.h"

#include <algorithm>
#include <optional>
#include <vector>

namespace UI::CastleFee
{
namespace
{
using GameLogic::Castle::ChestResult;
using GameLogic::Castle::FeeCoin;
using GameLogic::Castle::FeeSetResult;
using GameLogic::Castle::HuntFee;
using GameLogic::Castle::HuntFeeInfo;
using GameLogic::Castle::ZoneEnterResult;
namespace Packets = Network::Packets::CastleFee;

struct State
{
    std::optional<HuntFeeInfo> info;
    GameLogic::Castle::HuntFeeDraft draft;
    StatusLine feeStatus;
    std::uint32_t draftRevision = 0;
};

State& Current()
{
    static State state;
    return state;
}

void Send(const std::vector<std::uint8_t>& packet)
{
    if (SocketClient != nullptr)
        SocketClient->Send(packet.data(), static_cast<std::int32_t>(packet.size()));
}

constexpr wchar_t NoBreakSpace = L'\u00A0';

std::wstring KeptTogether(std::wstring text)
{
    std::replace(text.begin(), text.end(), L' ', NoBreakSpace);
    return text;
}

std::wstring Amount(std::uint32_t amount)
{
    wchar_t text[64]{};
    ConvertGold(static_cast<double>(amount), text);
    return text;
}

const wchar_t* SetResultText(FeeSetResult result)
{
    switch (result)
    {
    case FeeSetResult::Ok:
        return I18N::Game::CastleFeeSetOk;
    case FeeSetResult::NotOwnerGuildMaster:
        return I18N::Game::CastleFeeSetNotOwner;
    case FeeSetResult::ItemNotAllowed:
        return I18N::Game::CastleFeeSetItemNotAllowed;
    case FeeSetResult::FeatureDisabled:
        return I18N::Game::CastleFeeDisabled;
    case FeeSetResult::InvalidOrOverLimit:
    default:
        return I18N::Game::CastleFeeSetInvalid;
    }
}

const wchar_t* EnterResultText(ZoneEnterResult result)
{
    switch (result)
    {
    case ZoneEnterResult::ClosedToOthers:
        return I18N::Game::CastleFeeEnterClosed;
    case ZoneEnterResult::NotEnoughZen:
        return I18N::Game::CastleFeeEnterNoZen;
    case ZoneEnterResult::NotEnoughCoins:
        return I18N::Game::CastleFeeEnterNoCoins;
    case ZoneEnterResult::MissingItems:
        return I18N::Game::CastleFeeEnterNoItems;
    case ZoneEnterResult::FeeChanged:
        return I18N::Game::CastleFeeEnterChanged;
    case ZoneEnterResult::Other:
    default:
        return I18N::Game::CastleFeeEnterFailed;
    }
}

const wchar_t* ChestResultText(ChestResult result)
{
    switch (result)
    {
    case ChestResult::Ok:
        return I18N::Game::CastleChestOk;
    case ChestResult::NotOwnerGuildMaster:
        return I18N::Game::CastleChestNotOwner;
    case ChestResult::InventoryFull:
        return I18N::Game::CastleChestInventoryFull;
    case ChestResult::EmptyOrInvalid:
        return I18N::Game::CastleChestInvalid;
    case ChestResult::Failed:
    default:
        return I18N::Game::CastleChestFailed;
    }
}

void ReceiveInfo(std::span<const std::uint8_t> packet)
{
    std::optional<HuntFeeInfo> info = Packets::ParseInfo(packet);
    if (!info)
        return;

    State& state = Current();
    state.draft.Reset(*info);
    ++state.draftRevision;
    state.info = std::move(info);
}

void ReceiveSetResult(std::uint8_t result)
{
    const auto setResult = static_cast<FeeSetResult>(result);
    // After a change it took, the server sends the new fee (F4 01) on its own.
    Current().feeStatus = {SetResultText(setResult), setResult != FeeSetResult::Ok};
}

void ReceiveEnterResult(std::uint8_t result)
{
    const auto enterResult = static_cast<ZoneEnterResult>(result);
    if (enterResult == ZoneEnterResult::Ok)
    {
        g_pNewUISystem->Hide(mu::ui::window::INTERFACE_GATEKEEPER);
        return;
    }

    mu::ui::window::GenericDialogConfig dialog;
    dialog.lines = {{I18N::Game::EnteringIsNotAllowed, true}, {EnterResultText(enterResult), false}};
    mu::ui::window::g_pGenericConfirmDialog->Show(std::move(dialog));
    if (enterResult == ZoneEnterResult::FeeChanged)
        Send(Packets::EncodeInfoRequest());
}

void ReceiveChestContents(std::span<const std::uint8_t> packet)
{
    std::optional<GameLogic::Castle::ChestContents> contents = Packets::ParseChestContents(packet);
    if (contents && g_pCastleChestWindow != nullptr)
        g_pCastleChestWindow->SetContents(std::move(*contents));
}

void ReceiveChestResult(std::uint8_t result)
{
    const auto chestResult = static_cast<ChestResult>(result);
    if (g_pCastleChestWindow != nullptr)
        g_pCastleChestWindow->SetStatus({ChestResultText(chestResult), chestResult != ChestResult::Ok});
    // After a take it did, the server sends the chest's new contents (F4 10) on its own.
}
} // namespace

void RequestInfo()
{
    State& state = Current();
    state.info.reset();
    state.feeStatus = {};
    Send(Packets::EncodeInfoRequest());
}

const HuntFeeInfo* Info()
{
    const State& state = Current();
    return state.info ? &*state.info : nullptr;
}

GameLogic::Castle::HuntFeeDraft& Draft()
{
    return Current().draft;
}

std::uint32_t DraftRevision()
{
    return Current().draftRevision;
}

const StatusLine& FeeStatus()
{
    return Current().feeStatus;
}

void SendDraft()
{
    const State& state = Current();
    Send(Packets::EncodeSet(state.draft.Fee(), state.draft.OpenToOthers()));
}

void SendEnter()
{
    if (const HuntFeeInfo* info = Info())
        Send(Packets::EncodeEnter(info->feeVersion));
}

void RequestChest()
{
    Send(Packets::EncodeChestOpen());
}

void TakeChestItem(std::uint16_t slot)
{
    Send(Packets::EncodeChestTakeItem(slot));
}

void TakeChestCoins(FeeCoin coin, std::uint32_t amount)
{
    if (coin != FeeCoin::Zen && amount > 0)
        Send(Packets::EncodeChestTakeCoins(coin, amount));
}

const wchar_t* CoinName(FeeCoin coin)
{
    switch (coin)
    {
    case FeeCoin::WCoinC:
        return I18N::Game::RouletteWCoinC;
    case FeeCoin::WCoinP:
        return I18N::Game::RouletteWCoinP;
    case FeeCoin::GoblinPoints:
        return I18N::Game::GoblinPoints;
    case FeeCoin::Zen:
    default:
        return I18N::Game::Zen;
    }
}

std::wstring ItemName(std::uint8_t group, std::uint16_t number, std::uint8_t level)
{
    if (group >= MAX_ITEM_TYPE || number >= MAX_ITEM_INDEX)
        return {};
    return GetItemName(group * MAX_ITEM_INDEX + number, level);
}

std::wstring FeeText(const HuntFee& fee)
{
    // Each part of the fee stays on one line where the text wraps: only the " + " between them breaks.
    GameLogic::Castle::FeeTextWords words;
    for (std::size_t coin = 0; coin < GameLogic::Castle::FeeCoinCount; ++coin)
        words.coinNames[coin] = KeptTogether(CoinName(static_cast<FeeCoin>(coin)));
    words.free = I18N::Game::CastleFeeFree;
    words.partSpace = std::wstring(1, NoBreakSpace);
    return GameLogic::Castle::FormatFee(fee, words, &Amount, [](const GameLogic::Castle::FeeItem& item)
                                        { return KeptTogether(ItemName(item.group, item.number, item.level)); });
}

bool HandlePacket(std::span<const std::uint8_t> packet)
{
    const std::optional<Packets::SubCode> subCode = Packets::SubCodeOf(packet);
    if (!subCode)
        return false;

    switch (*subCode)
    {
    case Packets::SubCode::Info:
        ReceiveInfo(packet);
        return true;
    case Packets::SubCode::Set:
        if (const auto result = Packets::ParseResult(packet, Packets::SubCode::Set))
            ReceiveSetResult(*result);
        return true;
    case Packets::SubCode::Enter:
        // The connect server's F4 03, a game server's address, is larger.
        if (packet.size() != Packets::EnterResultSize)
            return false;
        if (const auto result = Packets::ParseResult(packet, Packets::SubCode::Enter))
            ReceiveEnterResult(*result);
        return true;
    case Packets::SubCode::ChestOpen:
        ReceiveChestContents(packet);
        return true;
    case Packets::SubCode::ChestTakeItem:
        if (const auto result = Packets::ParseResult(packet, Packets::SubCode::ChestTakeItem))
            ReceiveChestResult(*result);
        return true;
    default:
        return false;
    }
}
} // namespace UI::CastleFee
