#include "Network/Server/TradeCoinsPacket.h"

#include "doctest.h"

#include <cstdint>
#include <vector>

namespace
{
using namespace Network::Packets::TradeCoins;

// C1 FE as the server sends it: my offer of 70,000 WCoin (C).
std::vector<std::uint8_t> Packet()
{
    return {0xC1, 10, 0xFE, 1, 0x70, 0x11, 0x01, 0x00, 0xF0, 0xFF};
}
} // namespace

TEST_CASE("The offered coins are decoded")
{
    CHECK(Parse(Packet()) == Offer{true, 70000, 0xFFF0});

    auto partner = Packet();
    partner[3] = 0;
    partner[8] = 0xF2;
    CHECK(Parse(partner) == Offer{false, 70000, 0xFFF2});
}

TEST_CASE("Packets of another kind, size or currency are not taken for offered coins")
{
    auto otherHead = Packet();
    otherHead[2] = 0x3B;
    CHECK_FALSE(Parse(otherHead).has_value());

    auto shorter = Packet();
    shorter.pop_back();
    CHECK_FALSE(Parse(shorter).has_value());

    auto jewel = Packet();
    jewel[9] = 0xE0;
    CHECK_FALSE(Parse(jewel).has_value());
    CHECK_FALSE(Parse(std::vector<std::uint8_t>{}).has_value());
}

TEST_CASE("The offer is encoded as the server reads it")
{
    CHECK(Encode(70000, 0xFFF1) == std::vector<std::uint8_t>{0xC1, 10, 0xFE, 0, 0x70, 0x11, 0x01, 0x00, 0xF1, 0xFF});
}
