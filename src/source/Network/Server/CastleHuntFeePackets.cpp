#include "Network/Server/CastleHuntFeePackets.h"

#include <algorithm>

namespace Network::Packets::CastleFee
{
namespace
{
using GameLogic::Castle::ChestContents;
using GameLogic::Castle::ChestItem;
using GameLogic::Castle::FeeCoin;
using GameLogic::Castle::FeeCoinCount;
using GameLogic::Castle::FeeItem;
using GameLogic::Castle::HuntFee;
using GameLogic::Castle::HuntFeeInfo;
using GameLogic::Castle::MaximumFeeItems;

constexpr std::uint8_t C1 = 0xC1;
constexpr std::uint8_t C2 = 0xC2;

// Reads the packet's fields from the first byte after its sub code; every read past the end fails the reader.
class Reader
{
public:
    explicit Reader(std::span<const std::uint8_t> payload) : m_Payload(payload) {}

    bool Failed() const
    {
        return m_Failed;
    }
    std::span<const std::uint8_t> Rest() const
    {
        return m_Failed ? std::span<const std::uint8_t>{} : m_Payload.subspan(m_Offset);
    }
    void Skip(std::size_t count)
    {
        if (Has(count))
            m_Offset += count;
    }

    std::uint8_t U8()
    {
        if (!Has(1))
            return 0;
        return m_Payload[m_Offset++];
    }
    std::uint16_t U16()
    {
        if (!Has(2))
            return 0;
        const auto value = static_cast<std::uint16_t>(m_Payload[m_Offset] | (m_Payload[m_Offset + 1] << 8));
        m_Offset += 2;
        return value;
    }
    std::uint32_t U32()
    {
        if (!Has(4))
            return 0;
        std::uint32_t value = 0;
        for (std::size_t i = 0; i < 4; ++i)
            value |= static_cast<std::uint32_t>(m_Payload[m_Offset + i]) << (8 * i);
        m_Offset += 4;
        return value;
    }

private:
    bool Has(std::size_t count)
    {
        if (m_Failed || m_Offset + count > m_Payload.size())
            m_Failed = true;
        return !m_Failed;
    }

    std::span<const std::uint8_t> m_Payload;
    std::size_t m_Offset = 0;
    bool m_Failed = false;
};

// The bytes after the sub code, as far as the packet's declared size; empty when it is no packet of the extension.
std::optional<std::span<const std::uint8_t>> PayloadOf(std::span<const std::uint8_t> packet, SubCode subCode)
{
    if (packet.size() < 4)
        return std::nullopt;

    const bool isC1 = packet[0] % 2 == 1;
    const std::size_t headerSize = isC1 ? 4 : 5;
    if (packet.size() < headerSize)
        return std::nullopt;

    const std::size_t declared = isC1 ? packet[1] : static_cast<std::size_t>((packet[1] << 8) | packet[2]);
    const std::size_t codeOffset = isC1 ? 2 : 3;
    if (packet[codeOffset] != HeadCode || packet[codeOffset + 1] != static_cast<std::uint8_t>(subCode) ||
        declared < headerSize)
        return std::nullopt;

    const std::size_t size = std::min(declared, packet.size());
    return packet.subspan(headerSize, size - headerSize);
}

FeeItem ReadFeeItem(Reader& reader)
{
    FeeItem item;
    item.group = reader.U8();
    item.number = reader.U16();
    item.level = reader.U8();
    item.quantity = reader.U8();
    return item;
}

std::vector<std::uint8_t> Header(SubCode subCode)
{
    // The size byte is set by Finish().
    return {C1, 0, HeadCode, static_cast<std::uint8_t>(subCode)};
}

void PutU16(std::vector<std::uint8_t>& packet, std::uint16_t value)
{
    packet.push_back(static_cast<std::uint8_t>(value & 0xFF));
    packet.push_back(static_cast<std::uint8_t>(value >> 8));
}

void PutU32(std::vector<std::uint8_t>& packet, std::uint32_t value)
{
    for (std::size_t i = 0; i < 4; ++i)
        packet.push_back(static_cast<std::uint8_t>((value >> (8 * i)) & 0xFF));
}

std::vector<std::uint8_t> Finish(std::vector<std::uint8_t> packet)
{
    packet[1] = static_cast<std::uint8_t>(packet.size());
    return packet;
}
} // namespace

std::optional<SubCode> SubCodeOf(std::span<const std::uint8_t> packet)
{
    if (packet.size() < 5)
        return std::nullopt;
    const bool isC1 = packet[0] % 2 == 1;
    const std::size_t codeOffset = isC1 ? 2 : 3;
    if (packet[codeOffset] != HeadCode)
        return std::nullopt;
    return static_cast<SubCode>(packet[codeOffset + 1]);
}

std::optional<HuntFeeInfo> ParseInfo(std::span<const std::uint8_t> packet)
{
    const auto payload = PayloadOf(packet, SubCode::Info);
    if (!payload)
        return std::nullopt;

    Reader reader(*payload);
    HuntFeeInfo info;
    info.isOwnerGuildMaster = reader.U8() != 0;
    info.isExempt = reader.U8() != 0;
    info.openToOthers = reader.U8() != 0;
    info.feeVersion = reader.U32();
    info.enabledCoinMask = reader.U8();
    for (std::size_t i = 0; i < FeeCoinCount; ++i)
        info.fee.coins[i] = reader.U32();
    for (std::size_t i = 0; i < FeeCoinCount; ++i)
        info.maximumCoins[i] = reader.U32();
    if (reader.Failed())
        return std::nullopt;

    // The fee's items are a block of four entries, of which the first itemCount count.
    const std::size_t itemCount = std::min<std::size_t>(reader.U8(), MaximumFeeItems);
    for (std::size_t i = 0; i < MaximumFeeItems; ++i)
    {
        const FeeItem item = ReadFeeItem(reader);
        if (i < itemCount)
            info.fee.items.push_back(item);
    }
    if (reader.Failed())
        return std::nullopt;

    // The allowed items: a list cut short keeps the entries that are whole.
    const std::size_t allowedCount = reader.U8();
    for (std::size_t i = 0; i < allowedCount && !reader.Failed(); ++i)
    {
        GameLogic::Castle::AllowedFeeItem allowed;
        allowed.group = reader.U8();
        allowed.number = reader.U16();
        allowed.level = reader.U8();
        allowed.maximumQuantity = reader.U8();
        if (!reader.Failed())
            info.allowedItems.push_back(allowed);
    }
    return info;
}

std::optional<std::uint8_t> ParseResult(std::span<const std::uint8_t> packet, SubCode subCode)
{
    const auto payload = PayloadOf(packet, subCode);
    if (!payload || payload->empty())
        return std::nullopt;
    return (*payload)[0];
}

std::optional<ChestContents> ParseChestContents(std::span<const std::uint8_t> packet)
{
    const auto payload = PayloadOf(packet, SubCode::ChestOpen);
    if (!payload)
        return std::nullopt;

    Reader reader(*payload);
    ChestContents contents;
    contents.isOwnerGuildMaster = reader.U8() != 0;
    for (const FeeCoin coin : GameLogic::Castle::ChestCoins)
        contents.coins[static_cast<std::size_t>(coin)] = reader.U32();
    const std::size_t count = reader.U16();
    if (reader.Failed())
        return std::nullopt;

    for (std::size_t i = 0; i < count; ++i)
    {
        ChestItem item;
        item.slot = reader.U16();
        const std::size_t length = reader.U8();
        const std::span<const std::uint8_t> rest = reader.Rest();
        // An entry cut short ends the list.
        if (reader.Failed() || length == 0 || length > rest.size())
            break;
        item.data.assign(rest.begin(), rest.begin() + static_cast<std::ptrdiff_t>(length));
        reader.Skip(length);
        contents.items.push_back(std::move(item));
    }
    return contents;
}

std::vector<std::uint8_t> EncodeInfoRequest()
{
    return Finish(Header(SubCode::Info));
}

std::vector<std::uint8_t> EncodeSet(const HuntFee& fee, bool openToOthers)
{
    std::vector<std::uint8_t> packet = Header(SubCode::Set);
    for (const std::uint32_t amount : fee.coins)
        PutU32(packet, amount);
    packet.push_back(openToOthers ? 1 : 0);

    const std::size_t count = std::min(fee.items.size(), MaximumFeeItems);
    packet.push_back(static_cast<std::uint8_t>(count));
    for (std::size_t i = 0; i < count; ++i)
    {
        const FeeItem& item = fee.items[i];
        packet.push_back(item.group);
        PutU16(packet, item.number);
        packet.push_back(item.level);
        packet.push_back(item.quantity);
    }
    return Finish(std::move(packet));
}

std::vector<std::uint8_t> EncodeEnter(std::uint32_t feeVersion)
{
    std::vector<std::uint8_t> packet = Header(SubCode::Enter);
    PutU32(packet, feeVersion);
    return Finish(std::move(packet));
}

std::vector<std::uint8_t> EncodeChestOpen()
{
    return Finish(Header(SubCode::ChestOpen));
}

std::vector<std::uint8_t> EncodeChestTakeItem(std::uint16_t slot)
{
    std::vector<std::uint8_t> packet = Header(SubCode::ChestTakeItem);
    PutU16(packet, slot);
    return Finish(std::move(packet));
}

std::vector<std::uint8_t> EncodeChestTakeCoins(FeeCoin coin, std::uint32_t amount)
{
    std::vector<std::uint8_t> packet = Header(SubCode::ChestTakeCoins);
    packet.push_back(static_cast<std::uint8_t>(coin));
    PutU32(packet, amount);
    return Finish(std::move(packet));
}
} // namespace Network::Packets::CastleFee
