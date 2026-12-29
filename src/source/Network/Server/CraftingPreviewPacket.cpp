#include "Network/Server/CraftingPreviewPacket.h"

namespace Network::Packets::CraftingPreview
{
namespace
{
constexpr std::uint8_t C1 = 0xC1;
constexpr std::size_t MixIdOffset = 3;
constexpr std::size_t SuccessRateOffset = 4;
constexpr std::size_t PriceOffset = 8;

std::uint32_t ReadU32(std::span<const std::uint8_t> packet, std::size_t offset)
{
    return static_cast<std::uint32_t>(packet[offset]) | (static_cast<std::uint32_t>(packet[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(packet[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(packet[offset + 3]) << 24);
}
} // namespace

std::optional<GameLogic::Crafting::CraftingPreview> Parse(std::span<const std::uint8_t> packet)
{
    if (packet.size() != PacketSize || packet[0] != C1 || packet[1] != PacketSize || packet[2] != HeadCode)
        return std::nullopt;

    GameLogic::Crafting::CraftingPreview preview;
    preview.mixId = packet[MixIdOffset];
    preview.successRate = packet[SuccessRateOffset];
    preview.price = ReadU32(packet, PriceOffset);
    return preview;
}
} // namespace Network::Packets::CraftingPreview
