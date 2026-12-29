#pragma once

#include "GameLogic/Items/CraftingPreview.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

// The server's preview of a mix, C1 88 (OpenMU's ItemCraftingPreviewExtended), sent whenever the items of the mix
// window changed: the number of the mix, its success rate and its price (32-bit little-endian).
namespace Network::Packets::CraftingPreview
{
inline constexpr std::uint8_t HeadCode = 0x88;
inline constexpr std::size_t PacketSize = 12;

// The preview, when the packet is a C1 88 of exactly PacketSize bytes.
[[nodiscard]] std::optional<GameLogic::Crafting::CraftingPreview> Parse(std::span<const std::uint8_t> packet);
} // namespace Network::Packets::CraftingPreview
