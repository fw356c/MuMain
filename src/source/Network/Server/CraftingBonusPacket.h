#pragma once

#include "GameLogic/Items/CraftingBonus.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

// The server's crafting bonus, C1 F4 20 (OpenMU's CraftingBonusInformation): the castle's, the Crywolf
// fortress's and the total bonus, each a signed 16-bit little-endian integer. The head code F4 is shared with the
// connect server and the castle hunt fee packets (CastleHuntFeePackets.h), so the packet is told apart by its sub
// code and its exact size.
namespace Network::Packets::CraftingBonus
{
inline constexpr std::uint8_t HeadCode = 0xF4;
inline constexpr std::uint8_t SubCode = 0x20;
inline constexpr std::size_t PacketSize = 10;

// The bonus, when the packet is a C1 F4 20 of exactly PacketSize bytes.
[[nodiscard]] std::optional<GameLogic::Crafting::CraftingBonus> Parse(std::span<const std::uint8_t> packet);
} // namespace Network::Packets::CraftingBonus
