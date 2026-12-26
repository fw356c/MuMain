#pragma once

#include "GameLogic/NPCs/CastleHuntFee.h"
#include "GameLogic/NPCs/CastleHuntFeeDraft.h"

#include <cstdint>
#include <span>
#include <string>

// The client side of the castle hunt fee extension of the server (GameLogic/NPCs/CastleHuntFee.h): what the gate's
// guard (CGatemanWindow) and the castle chest (CCastleChestWindow) show, and their requests. A server without the
// extension never answers F4 01, so the guard keeps its Zen-only pages.
namespace UI::CastleFee
{
// The result of the last request, as a line in the window that sent it.
struct StatusLine
{
    std::wstring text;
    bool failed = false;
};

// Forgets the fee of the last gate and asks the server for this one's; called when the guard's window opens.
void RequestInfo();
// The fee the server described for this gate, or null while it hasn't (an older server: the Zen-only pages).
const GameLogic::Castle::HuntFeeInfo* Info();
// The fee the castle owner's guild master is setting.
GameLogic::Castle::HuntFeeDraft& Draft();
// Counts the drafts started from the server's fee: a window showing the draft reloads it when this changes.
std::uint32_t DraftRevision();
const StatusLine& FeeStatus();

// Sends the draft (F4 02) and asks to enter for the fee shown (F4 03).
void SendDraft();
void SendEnter();

// Asks for the castle chest's contents (F4 10); its window opens when they arrive.
void RequestChest();
void TakeChestItem(std::uint16_t slot);
void TakeChestCoins(GameLogic::Castle::FeeCoin coin, std::uint32_t amount);

// The fee in one line, in the player's language ("100,000 Zen + 50 WCoin (C) + 2x Jewel of Bless").
std::wstring FeeText(const GameLogic::Castle::HuntFee& fee);
// The client's name of an item of the fee or the list of allowed items.
std::wstring ItemName(std::uint8_t group, std::uint16_t number, std::uint8_t level);
// A coin's name in the player's language.
const wchar_t* CoinName(GameLogic::Castle::FeeCoin coin);

// Handles a packet F4 of the extension; false for the connect server's F4 packets, which share the head code.
bool HandlePacket(std::span<const std::uint8_t> packet);
} // namespace UI::CastleFee
