#include "Network/Server/CraftingBonusPacket.h"

namespace Network::Packets::CraftingBonus
{
namespace
{
constexpr std::uint8_t C1 = 0xC1;
constexpr std::size_t CastleOffset = 4;
constexpr std::size_t CrywolfOffset = 6;
constexpr std::size_t TotalOffset = 8;

std::int16_t ReadI16(std::span<const std::uint8_t> packet, std::size_t offset)
{
    const auto bits = static_cast<std::uint16_t>(packet[offset] | (packet[offset + 1] << 8));
    return static_cast<std::int16_t>(bits);
}
} // namespace

std::optional<GameLogic::Crafting::CraftingBonus> Parse(std::span<const std::uint8_t> packet)
{
    if (packet.size() != PacketSize || packet[0] != C1 || packet[1] != PacketSize || packet[2] != HeadCode ||
        packet[3] != SubCode)
        return std::nullopt;

    GameLogic::Crafting::CraftingBonus bonus;
    bonus.castle = ReadI16(packet, CastleOffset);
    bonus.crywolf = ReadI16(packet, CrywolfOffset);
    bonus.total = ReadI16(packet, TotalOffset);
    return bonus;
}
} // namespace Network::Packets::CraftingBonus
