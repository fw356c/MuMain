#include "Network/Server/CraftingPreviewPacket.h"

#include "doctest.h"

#include <cstdint>
#include <vector>

namespace
{
using GameLogic::Crafting::CraftingPreview;
using Network::Packets::CraftingPreview::Parse;

// C1 88 as the server sends it: mix 3, 65 percent, 2,000,000 zen.
std::vector<std::uint8_t> Packet()
{
    return {0xC1, 12, 0x88, 3, 65, 0, 0, 0, 0x80, 0x84, 0x1E, 0x00};
}
} // namespace

TEST_CASE("The crafting preview packet is decoded")
{
    const auto preview = Parse(Packet());
    REQUIRE(preview.has_value());
    CHECK(*preview == CraftingPreview{3, 65, 2000000});
}

TEST_CASE("Packets of another kind or size are not taken for the crafting preview")
{
    auto otherHead = Packet();
    otherHead[2] = 0x86;
    CHECK_FALSE(Parse(otherHead).has_value());

    auto longer = Packet();
    longer.push_back(0);
    longer[1] = 13;
    CHECK_FALSE(Parse(longer).has_value());

    auto c3 = Packet();
    c3[0] = 0xC3;
    CHECK_FALSE(Parse(c3).has_value());
    CHECK_FALSE(Parse(std::vector<std::uint8_t>{}).has_value());
}
