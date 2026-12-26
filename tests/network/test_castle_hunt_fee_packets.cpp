#include "Network/Server/CastleHuntFeePackets.h"

#include "doctest.h"

#include <cstdint>
#include <span>
#include <vector>

namespace
{
using namespace Network::Packets::CastleFee;
using GameLogic::Castle::FeeCoin;
using GameLogic::Castle::HuntFee;

void PutU32(std::vector<std::uint8_t>& packet, std::uint32_t value)
{
    for (int i = 0; i < 4; ++i)
        packet.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}

// Sets a C2 packet's size bytes (big-endian, as every C2 header).
std::vector<std::uint8_t> FinishC2(std::vector<std::uint8_t> packet)
{
    packet[1] = static_cast<std::uint8_t>(packet.size() >> 8);
    packet[2] = static_cast<std::uint8_t>(packet.size() & 0xFF);
    return packet;
}

// C2 F4 01 as the server lays it out: the fixed part, a block of four fee items, then the allowed items.
std::vector<std::uint8_t> InfoPacket()
{
    std::vector<std::uint8_t> packet{0xC2, 0, 0, 0xF4, 0x01, 1, 0, 1}; // owner guild master, not exempt, open
    PutU32(packet, 7);                                                 // fee version
    packet.push_back(0x03);                                            // Zen and WCoin (C)
    for (const std::uint32_t amount : {100000u, 50u, 0u, 0u, 300000u, 1000u, 0u, 0u})
        PutU32(packet, amount);
    REQUIRE(packet.size() == 45);
    packet.push_back(1);                              // one fee item counts
    for (const std::uint8_t byte : {14, 13, 0, 0, 2}) // 2x Jewel of Bless (14, 13)
        packet.push_back(byte);
    for (int i = 0; i < 15; ++i) // the block's three unused entries
        packet.push_back(0);
    REQUIRE(packet.size() == 66);
    packet.push_back(2); // two allowed items
    for (const std::uint8_t byte : {14, 13, 0, 0, 10, 14, 14, 0, 0, 5})
        packet.push_back(byte);
    return FinishC2(std::move(packet));
}
} // namespace

TEST_CASE("CastleHuntFee: the fee information reads every field")
{
    const auto info = ParseInfo(InfoPacket());
    REQUIRE(info.has_value());
    CHECK(info->isOwnerGuildMaster);
    CHECK_FALSE(info->isExempt);
    CHECK(info->openToOthers);
    CHECK(info->feeVersion == 7);
    CHECK(info->IsCoinEnabled(FeeCoin::Zen));
    CHECK(info->IsCoinEnabled(FeeCoin::WCoinC));
    CHECK_FALSE(info->IsCoinEnabled(FeeCoin::GoblinPoints));
    CHECK(info->fee.Coin(FeeCoin::Zen) == 100000);
    CHECK(info->fee.Coin(FeeCoin::WCoinC) == 50);
    CHECK(info->maximumCoins[0] == 300000);
    CHECK(info->maximumCoins[1] == 1000);
    REQUIRE(info->fee.items.size() == 1);
    CHECK(info->fee.items[0] == GameLogic::Castle::FeeItem{14, 13, 0, 2});
    REQUIRE(info->allowedItems.size() == 2);
    CHECK(info->allowedItems[1] == GameLogic::Castle::AllowedFeeItem{14, 14, 0, 5});
}

TEST_CASE("CastleHuntFee: a fee information cut short keeps its fixed part and the whole entries")
{
    std::vector<std::uint8_t> packet = InfoPacket();
    packet.resize(packet.size() - 3);
    packet = FinishC2(std::move(packet));
    const auto info = ParseInfo(packet);
    REQUIRE(info.has_value());
    CHECK(info->fee.items.size() == 1);
    CHECK(info->allowedItems.size() == 1);

    packet.resize(60); // inside the block of fee items
    CHECK_FALSE(ParseInfo(FinishC2(packet)).has_value());
}

TEST_CASE("CastleHuntFee: other packets are not read as the fee information")
{
    std::vector<std::uint8_t> packet = InfoPacket();
    packet[4] = 0x02;
    CHECK_FALSE(ParseInfo(packet).has_value());
    packet[4] = 0x01;
    packet[3] = 0xF3;
    CHECK_FALSE(ParseInfo(packet).has_value());
}

TEST_CASE("CastleHuntFee: results read their byte and tell the connect server's F4 03 apart by size")
{
    const std::vector<std::uint8_t> enter{0xC1, 0x05, 0xF4, 0x03, 0x05};
    CHECK(ParseResult(enter, SubCode::Enter) == std::uint8_t{5});
    CHECK(enter.size() == EnterResultSize);
    CHECK_FALSE(ParseResult(enter, SubCode::Set).has_value());
    const std::vector<std::uint8_t> chest{0xC1, 0x05, 0xF4, 0x11, 0x02};
    CHECK(ParseResult(chest, SubCode::ChestTakeItem) == std::uint8_t{2});
    CHECK(SubCodeOf(chest) == SubCode::ChestTakeItem);
    CHECK(SubCodeOf(InfoPacket()) == SubCode::Info);
}

TEST_CASE("CastleHuntFee: the chest contents read the coins and items of their given lengths")
{
    std::vector<std::uint8_t> packet{0xC2, 0, 0, 0xF4, 0x10, 1};
    for (const std::uint32_t amount : {10u, 0u, 300u}) // WCoin (C), WCoin (P), Goblin Points
        PutU32(packet, amount);
    REQUIRE(packet.size() == 18);
    for (const std::uint8_t byte : {2, 0,                                           // two items
                                    3, 0, 5, 0xE0, 0x0D, 0, 1, 0,                   // slot 3: Jewel of Bless, 5 bytes
                                    0x10, 0x01, 6, 0x00, 0x01, 7, 255, 0x01, 0x23}) // slot 272: a sword +7, 6 bytes
        packet.push_back(byte);
    packet = FinishC2(std::move(packet));

    const auto contents = ParseChestContents(packet);
    REQUIRE(contents.has_value());
    CHECK(contents->isOwnerGuildMaster);
    CHECK(contents->coins[0] == 0);
    CHECK(contents->coins[1] == 10);
    CHECK(contents->coins[2] == 0);
    CHECK(contents->coins[3] == 300);
    REQUIRE(contents->items.size() == 2);
    CHECK(contents->items[0].slot == 3);
    CHECK(contents->items[0].data == std::vector<std::uint8_t>{0xE0, 0x0D, 0, 1, 0});
    CHECK(contents->items[1].slot == 272);
    CHECK(contents->items[1].data == std::vector<std::uint8_t>{0x00, 0x01, 7, 255, 0x01, 0x23});

    // An entry longer than the packet ends the list there.
    packet.resize(packet.size() - 1);
    const auto cut = ParseChestContents(FinishC2(packet));
    REQUIRE(cut.has_value());
    CHECK(cut->items.size() == 1);
}

TEST_CASE("CastleHuntFee: the client's packets are C1 with little-endian fields")
{
    CHECK(EncodeInfoRequest() == std::vector<std::uint8_t>{0xC1, 0x04, 0xF4, 0x01});
    CHECK(EncodeChestOpen() == std::vector<std::uint8_t>{0xC1, 0x04, 0xF4, 0x10});
    CHECK(EncodeEnter(0x01020304) == std::vector<std::uint8_t>{0xC1, 0x08, 0xF4, 0x03, 4, 3, 2, 1});
    CHECK(EncodeChestTakeItem(0x0110) == std::vector<std::uint8_t>{0xC1, 0x06, 0xF4, 0x11, 0x10, 0x01});
    CHECK(EncodeChestTakeCoins(FeeCoin::GoblinPoints, 300) ==
          std::vector<std::uint8_t>{0xC1, 0x09, 0xF4, 0x12, 3, 0x2C, 0x01, 0, 0});

    HuntFee fee;
    fee.coins = {100000, 50, 0, 1};
    fee.items = {{14, 13, 0, 2}, {14, 0x0E, 1, 1}};
    const std::vector<std::uint8_t> expected{0xC1, 32, 0xF4, 0x02, 0xA0, 0x86, 0x01, 0x00, 50, 0, 0, 0,  0,    0, 0, 0,
                                             1,    0,  0,    0,    1,    2,    14,   13,   0,  0, 2, 14, 0x0E, 0, 1, 1};
    CHECK(EncodeSet(fee, true) == expected);
}

TEST_CASE("CastleHuntFee: a fee is sent with at most four items")
{
    HuntFee fee;
    fee.items.assign(6, {14, 13, 0, 1});
    const std::vector<std::uint8_t> packet = EncodeSet(fee, false);
    CHECK(packet[21] == 4);
    CHECK(packet.size() == 22 + 4 * 5);
    CHECK(packet[1] == packet.size());
}
