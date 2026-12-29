#include "Network/Server/TradeCoinsPacket.h"

#include "GameLogic/Items/PersonalShopCurrency.h"

namespace Network::Packets::TradeCoins
{
namespace
{
constexpr std::uint8_t C1 = 0xC1;
constexpr std::size_t IsOwnOffset = 3;
constexpr std::size_t AmountOffset = 4;
constexpr std::size_t CoinTypeOffset = 8;

template <typename T> T ReadLittleEndian(std::span<const std::uint8_t> packet, std::size_t offset)
{
    T value = 0;
    for (std::size_t i = 0; i < sizeof(T); ++i)
        value = static_cast<T>(value | (static_cast<T>(packet[offset + i]) << (8 * i)));
    return value;
}

template <typename T> void WriteLittleEndian(std::span<std::uint8_t> packet, std::size_t offset, T value)
{
    for (std::size_t i = 0; i < sizeof(T); ++i)
        packet[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
} // namespace

std::optional<Offer> Parse(std::span<const std::uint8_t> packet)
{
    if (packet.size() != PacketSize || packet[0] != C1 || packet[1] != PacketSize || packet[2] != HeadCode)
        return std::nullopt;

    Offer offer;
    offer.isOwn = packet[IsOwnOffset] != 0;
    offer.amount = ReadLittleEndian<std::uint32_t>(packet, AmountOffset);
    offer.coinType = ReadLittleEndian<std::uint16_t>(packet, CoinTypeOffset);
    if (!GameLogic::PersonalShop::IsAccountCoin(offer.coinType))
        return std::nullopt;
    return offer;
}

std::vector<std::uint8_t> Encode(std::uint32_t amount, std::uint16_t coinType)
{
    std::vector<std::uint8_t> packet(PacketSize);
    packet[0] = C1;
    packet[1] = static_cast<std::uint8_t>(PacketSize);
    packet[2] = HeadCode;
    WriteLittleEndian(packet, AmountOffset, amount);
    WriteLittleEndian(packet, CoinTypeOffset, coinType);
    return packet;
}
} // namespace Network::Packets::TradeCoins
