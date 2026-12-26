#include "Network/Server/CraftingBonusPacket.h"

#include "doctest.h"

#include <cstdint>
#include <vector>

namespace
{
using GameLogic::Crafting::CraftingBonus;
using Network::Packets::CraftingBonus::Parse;

// C1 F4 20 as the server sends it: +5 castle, -10 Crywolf, -5 in total.
std::vector<std::uint8_t> Packet()
{
    return {0xC1, 10, 0xF4, 0x20, 5, 0, 0xF6, 0xFF, 0xFB, 0xFF};
}
} // namespace

TEST_CASE("The crafting bonus packet is decoded with signed values")
{
    const auto bonus = Parse(Packet());
    REQUIRE(bonus.has_value());
    CHECK(*bonus == CraftingBonus{5, -10, -5});
}

TEST_CASE("Other F4 packets are not taken for the crafting bonus")
{
    auto otherSubCode = Packet();
    otherSubCode[3] = 0x03;
    CHECK_FALSE(Parse(otherSubCode).has_value());

    auto longer = Packet();
    longer.push_back(0);
    longer[1] = 11;
    CHECK_FALSE(Parse(longer).has_value());

    auto c3 = Packet();
    c3[0] = 0xC3;
    CHECK_FALSE(Parse(c3).has_value());

    // The castle hunt fee's results are 5 bytes.
    CHECK_FALSE(Parse(std::vector<std::uint8_t>{0xC1, 5, 0xF4, 0x20, 0}).has_value());
    CHECK_FALSE(Parse(std::vector<std::uint8_t>{}).has_value());
}
