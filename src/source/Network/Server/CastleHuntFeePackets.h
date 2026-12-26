#pragma once

#include "GameLogic/NPCs/CastleHuntFee.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// The packets F4 of the castle hunt fee extension of the server (GameLogic/NPCs/CastleHuntFee.h): integers
// little-endian, as the other custom packets (FA jewel bank, FB roulette); a fee item is group, number (u16),
// level and quantity. The fee information and the chest's contents come as C2 packets (they can outgrow a C1
// packet), every other packet as C1; the reader takes either header.
namespace Network::Packets::CastleFee
{
inline constexpr std::uint8_t HeadCode = 0xF4;

enum class SubCode : std::uint8_t
{
    Info = 0x01,
    Set = 0x02,
    Enter = 0x03,
    ChestOpen = 0x10,
    ChestTakeItem = 0x11,
    ChestTakeCoins = 0x12,
};

// The size of a packet F4 03 from the game server. The connect server's F4 03 (a game server's address) is larger,
// and the two are told apart by it.
inline constexpr std::size_t EnterResultSize = 5;

// The packet's sub code when it is one of this extension's (head code F4, C1/C3 or C2/C4 header).
[[nodiscard]] std::optional<SubCode> SubCodeOf(std::span<const std::uint8_t> packet);

[[nodiscard]] std::optional<GameLogic::Castle::HuntFeeInfo> ParseInfo(std::span<const std::uint8_t> packet);
// The result byte of F4 02, F4 03 or F4 11.
[[nodiscard]] std::optional<std::uint8_t> ParseResult(std::span<const std::uint8_t> packet, SubCode subCode);
// Each item is its slot, the length of its data and its data (the variable-length item format of the inventory).
[[nodiscard]] std::optional<GameLogic::Castle::ChestContents> ParseChestContents(std::span<const std::uint8_t> packet);

// The client's packets, complete with their C1 header.
[[nodiscard]] std::vector<std::uint8_t> EncodeInfoRequest();
[[nodiscard]] std::vector<std::uint8_t> EncodeSet(const GameLogic::Castle::HuntFee& fee, bool openToOthers);
[[nodiscard]] std::vector<std::uint8_t> EncodeEnter(std::uint32_t feeVersion);
[[nodiscard]] std::vector<std::uint8_t> EncodeChestOpen();
[[nodiscard]] std::vector<std::uint8_t> EncodeChestTakeItem(std::uint16_t slot);
[[nodiscard]] std::vector<std::uint8_t> EncodeChestTakeCoins(GameLogic::Castle::FeeCoin coin, std::uint32_t amount);
} // namespace Network::Packets::CastleFee
