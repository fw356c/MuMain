// The drop rules the inventory's drop preview shares with its release (#1158): the preview colours a cell green only
// where releasing the held item acts on the item there.

#include "stdafx.h"

#include "doctest.h"

#include "../data/ShippedItemsScope.h"
#include "UI/Inventory/JewelDropRules.h"

#include <string>

using UI::Inventory::DropCell;
using UI::Inventory::DropPreviewClass;
using UI::Inventory::JewelAppliesTo;

namespace
{
constexpr int LuckyHelm = ITEM_HELM + 62;
constexpr int LowerRefineStone = ITEM_POTION + 43;
constexpr int LuckyItemDurabilityPotion = ITEM_POTION + 160;
constexpr int LuckyItemRefinePotion = ITEM_POTION + 161;
constexpr int WornFenrirDurability = 200;
constexpr int FullFenrirDurability = 255;
constexpr int CustomJewelOfLevel = ITEM_POTION + 180;
constexpr int CustomJewelOfFull = ITEM_POTION + 186;
constexpr int CustomJewelOfWing = ITEM_POTION + 187;

ITEM Item(int type, int level = 0, int durability = 1)
{
    ITEM item{};
    item.Type = static_cast<short>(type);
    item.Level = level;
    item.Durability = static_cast<BYTE>(durability);
    return item;
}
} // namespace

TEST_CASE("A Jewel of Life acts on a normal weapon, so its drop shows green [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM life = Item(ITEM_JEWEL_OF_LIFE);
    const ITEM sword = Item(ITEM_SHORT_SWORD);
    CHECK(JewelAppliesTo(&life, &sword));

    // Arrows and items that aren't gear take no jewel.
    const ITEM arrows = Item(ITEM_ARROWS);
    const ITEM apple = Item(ITEM_APPLE);
    CHECK_FALSE(JewelAppliesTo(&life, &arrows));
    CHECK_FALSE(JewelAppliesTo(&life, &apple));
}

TEST_CASE("Bless acts below +6 and Soul below +9 [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM bless = Item(ITEM_JEWEL_OF_BLESS);
    const ITEM soul = Item(ITEM_JEWEL_OF_SOUL);
    const ITEM plusFive = Item(ITEM_SHORT_SWORD, 5);
    const ITEM plusSix = Item(ITEM_SHORT_SWORD, 6);
    const ITEM plusEight = Item(ITEM_SHORT_SWORD, 8);
    const ITEM plusNine = Item(ITEM_SHORT_SWORD, 9);

    CHECK(JewelAppliesTo(&bless, &plusFive));
    CHECK_FALSE(JewelAppliesTo(&bless, &plusSix));
    CHECK(JewelAppliesTo(&soul, &plusEight));
    CHECK_FALSE(JewelAppliesTo(&soul, &plusNine));
}

TEST_CASE("Bless repairs a worn Horn of Fenrir before the gear rules apply [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM bless = Item(ITEM_JEWEL_OF_BLESS);
    const ITEM wornHorn = Item(ITEM_HORN_OF_FENRIR, 0, WornFenrirDurability);
    const ITEM fullHorn = Item(ITEM_HORN_OF_FENRIR, 0, FullFenrirDurability);
    CHECK(UI::Inventory::IsFenrirHornRepair(&bless, &wornHorn));
    CHECK(JewelAppliesTo(&bless, &wornHorn));
    CHECK_FALSE(JewelAppliesTo(&bless, &fullHorn));
}

TEST_CASE("On a lucky item only the two lucky item potions act [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM helm = Item(LuckyHelm, 0, 1);
    const ITEM brokenHelm = Item(LuckyHelm, 0, 0);
    const ITEM bless = Item(ITEM_JEWEL_OF_BLESS);
    const ITEM durabilityPotion = Item(LuckyItemDurabilityPotion);
    const ITEM refinePotion = Item(LuckyItemRefinePotion);

    CHECK_FALSE(JewelAppliesTo(&bless, &helm));
    CHECK(JewelAppliesTo(&durabilityPotion, &helm));
    CHECK_FALSE(JewelAppliesTo(&durabilityPotion, &brokenHelm));
    CHECK(JewelAppliesTo(&refinePotion, &helm));

    // The lucky item potions act on nothing else.
    const ITEM sword = Item(ITEM_SHORT_SWORD);
    CHECK_FALSE(JewelAppliesTo(&durabilityPotion, &sword));
}

TEST_CASE("A refining stone acts only on an item with a harmony option [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM stone = Item(LowerRefineStone);
    ITEM sword = Item(ITEM_SHORT_SWORD);
    CHECK_FALSE(JewelAppliesTo(&stone, &sword));
    sword.Jewel_Of_Harmony_Option = 1;
    CHECK(JewelAppliesTo(&stone, &sword));
}

TEST_CASE("The custom jewels act on gear, the Jewel of Level below +15 [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM level = Item(CustomJewelOfLevel);
    const ITEM full = Item(CustomJewelOfFull);
    const ITEM plusFourteen = Item(ITEM_SHORT_SWORD, 14);
    const ITEM plusFifteen = Item(ITEM_SHORT_SWORD, 15);
    const ITEM apple = Item(ITEM_APPLE);
    CHECK(JewelAppliesTo(&level, &plusFourteen));
    CHECK_FALSE(JewelAppliesTo(&level, &plusFifteen));
    CHECK(JewelAppliesTo(&full, &plusFourteen));
    CHECK_FALSE(JewelAppliesTo(&full, &apple));
}

TEST_CASE("The Jewel of Wing acts only on wings of the second and third tier and capes [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM wingJewel = Item(CustomJewelOfWing);
    const ITEM wingsOfSoul = Item(ITEM_WING + 4);
    const ITEM wingOfStorm = Item(ITEM_WING + 36);
    const ITEM capeOfEmperor = Item(ITEM_WING + 40);
    const ITEM capeOfLord = Item(ITEM_HELPER + 30);
    const ITEM wingsOfElf = Item(ITEM_WINGS_OF_ELF);
    const ITEM sword = Item(ITEM_SHORT_SWORD);
    CHECK(JewelAppliesTo(&wingJewel, &wingsOfSoul));
    CHECK(JewelAppliesTo(&wingJewel, &wingOfStorm));
    CHECK(JewelAppliesTo(&wingJewel, &capeOfEmperor));
    CHECK(JewelAppliesTo(&wingJewel, &capeOfLord));
    CHECK_FALSE(JewelAppliesTo(&wingJewel, &wingsOfElf));
    CHECK_FALSE(JewelAppliesTo(&wingJewel, &sword));
}

TEST_CASE("The preview class of a cell under the held item [ui][inventory]")
{
    CHECK(std::string(DropPreviewClass(DropCell{false, false, false, false})) == "drop-free");
    CHECK(std::string(DropPreviewClass(DropCell{false, true, false, false})) == "drop-blocked");
    CHECK(std::string(DropPreviewClass(DropCell{false, false, true, true})) == "drop-valid");
    CHECK(std::string(DropPreviewClass(DropCell{false, false, true, false})) == "drop-invalid");
    CHECK(std::string(DropPreviewClass(DropCell{true, false, true, true})) == "drop-invalid");
    CHECK(std::string(DropPreviewClass(DropCell{true, false, false, false})) == "drop-invalid");
}
