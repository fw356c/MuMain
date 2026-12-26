#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

// The entrance fee of the castle's hunting zone (Land of Trials) and the castle chest it is paid into, a custom
// extension of the server (packets F4, docs/castle-hunt-fee.md). The castle owner's guild master sets the fee in
// Zen, the account coins the server allows and up to four items; whoever is not of the guild pays it to enter, and
// what they pay goes into the castle chest, which the guild master empties at the Senior NPC.
namespace GameLogic::Castle
{
// The coins a fee is paid in, numbered as on the wire.
enum class FeeCoin : std::uint8_t
{
    Zen = 0,
    WCoinC = 1,
    WCoinP = 2,
    GoblinPoints = 3,
};

inline constexpr std::size_t FeeCoinCount = 4;
inline constexpr std::size_t MaximumFeeItems = 4;
// The coins kept in the castle chest: every fee coin but Zen, which goes to the castle's treasury.
inline constexpr std::array<FeeCoin, 3> ChestCoins{FeeCoin::WCoinC, FeeCoin::WCoinP, FeeCoin::GoblinPoints};

// An item of the fee: that many of the item of this group, number and level.
struct FeeItem
{
    std::uint8_t group = 0;
    std::uint16_t number = 0;
    std::uint8_t level = 0;
    std::uint8_t quantity = 0;

    bool operator==(const FeeItem&) const = default;
};

// An item the server lets the fee ask for, and at most how many.
struct AllowedFeeItem
{
    std::uint8_t group = 0;
    std::uint16_t number = 0;
    std::uint8_t level = 0;
    std::uint8_t maximumQuantity = 0;

    bool operator==(const AllowedFeeItem&) const = default;
};

// What entering costs: an amount of each coin (indexed by FeeCoin) and the items.
struct HuntFee
{
    std::array<std::uint32_t, FeeCoinCount> coins{};
    std::vector<FeeItem> items;

    [[nodiscard]] std::uint32_t Coin(FeeCoin coin) const
    {
        return coins[static_cast<std::size_t>(coin)];
    }
    // Asks for no coin and no item.
    [[nodiscard]] bool IsFree() const
    {
        return std::all_of(coins.begin(), coins.end(), [](std::uint32_t amount) { return amount == 0; }) &&
               std::none_of(items.begin(), items.end(), [](const FeeItem& item) { return item.quantity > 0; });
    }

    bool operator==(const HuntFee&) const = default;
};

// The fee as the server describes it to the hero at the gate (F4 01).
struct HuntFeeInfo
{
    bool isOwnerGuildMaster = false;
    // A member of the owner guild: enters without paying.
    bool isExempt = false;
    bool openToOthers = false;
    // Changes whenever the fee changes; the hero enters for the fee of the version he saw.
    std::uint32_t feeVersion = 0;
    // One bit per FeeCoin the server's administrator allows in a fee.
    std::uint8_t enabledCoinMask = 0;
    HuntFee fee;
    std::array<std::uint32_t, FeeCoinCount> maximumCoins{};
    std::vector<AllowedFeeItem> allowedItems;

    [[nodiscard]] bool IsCoinEnabled(FeeCoin coin) const
    {
        return (enabledCoinMask & (1u << static_cast<unsigned>(coin))) != 0;
    }

    bool operator==(const HuntFeeInfo&) const = default;
};

// What the server answers to a new fee (F4 02).
enum class FeeSetResult : std::uint8_t
{
    Ok = 0,
    NotOwnerGuildMaster = 1,
    InvalidOrOverLimit = 2,
    ItemNotAllowed = 3,
    FeatureDisabled = 4,
};

// What the server answers to entering (F4 03).
enum class ZoneEnterResult : std::uint8_t
{
    Ok = 0,
    ClosedToOthers = 1,
    NotEnoughZen = 2,
    NotEnoughCoins = 3,
    MissingItems = 4,
    FeeChanged = 5,
    Other = 6,
};

// What the server answers to taking something out of the castle chest (F4 11).
enum class ChestResult : std::uint8_t
{
    Ok = 0,
    NotOwnerGuildMaster = 1,
    InventoryFull = 2,
    EmptyOrInvalid = 3,
    Failed = 4,
};

// An item in the castle chest: its slot, by which it is taken out, and its data in the item format the server sends
// for the inventory (ItemMng.cpp's ParseItemData).
struct ChestItem
{
    std::uint16_t slot = 0;
    std::vector<std::uint8_t> data;

    bool operator==(const ChestItem&) const = default;
};

// The castle chest's contents (F4 10): the coins (indexed by FeeCoin; Zen stays 0) and the items.
struct ChestContents
{
    bool isOwnerGuildMaster = false;
    std::array<std::uint32_t, FeeCoinCount> coins{};
    std::vector<ChestItem> items;

    bool operator==(const ChestContents&) const = default;
};
} // namespace GameLogic::Castle
