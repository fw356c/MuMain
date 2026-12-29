#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// Account coins offered in a trade, C1 FE in both directions (OpenMU's SetTradeCoins and TradeCoinsUpdate): the amount
// (u32) and the coin (u16, the price item type of an account coin in GameLogic/Items/PersonalShopCurrency.h), both
// little-endian. The server's packet also says whose offer it is.
namespace Network::Packets::TradeCoins
{
inline constexpr std::uint8_t HeadCode = 0xFE;
inline constexpr std::size_t PacketSize = 10;

struct Offer
{
    bool isOwn = false;
    std::uint32_t amount = 0; // 0: no coins are offered
    std::uint16_t coinType = 0;
    bool operator==(const Offer&) const = default;
};

// The offer, when the packet is a C1 FE of exactly PacketSize bytes with an account coin.
[[nodiscard]] std::optional<Offer> Parse(std::span<const std::uint8_t> packet);

// The client's packet, complete with its C1 header.
[[nodiscard]] std::vector<std::uint8_t> Encode(std::uint32_t amount, std::uint16_t coinType);
} // namespace Network::Packets::TradeCoins
