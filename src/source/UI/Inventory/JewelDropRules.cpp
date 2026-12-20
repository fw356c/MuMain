// The drop rules the inventory's drop preview and its release share (#1158).

#include "stdafx.h"

#include "UI/Inventory/JewelDropRules.h"

#include "GameLogic/Items/ItemCategories.h"
#include "Network/Server/SocketSystem.h"
#include "UI/Core/UIManager.h"
#include "UI/Inventory/UIJewelHarmony.h"

namespace
{
// The lucky item potions, dropped like a jewel: +160 needs durability left on a lucky item, +161 no refinement.
constexpr int LuckyItemDurabilityPotion = ITEM_POTION + 160;
constexpr int LuckyItemRefinePotion = ITEM_POTION + 161;
// Bless and Soul raise an item's level only below these.
constexpr int BlessMaxTargetLevel = 6;
constexpr int SoulMaxTargetLevel = 9;
constexpr int FenrirFullDurability = 255;
// The custom jewels of the Season 2 server (14/180 to 14/186: level, skill, luck, additional, excellent, ancient,
// full). The server decides whether one improves the item; the jewel of level stops at +15.
constexpr int FirstCustomJewel = ITEM_POTION + 180;
constexpr int LastCustomJewel = ITEM_POTION + 187;
constexpr int CustomJewelOfLevel = FirstCustomJewel;
// Gives wings of the second and third tier and capes their excellent wing options.
constexpr int CustomJewelOfWing = FirstCustomJewel + 7;
constexpr int CustomJewelMaxTargetLevel = 15;

bool IsCustomJewel(const ITEM* pJewel)
{
    return pJewel->Type >= FirstCustomJewel && pJewel->Type <= LastCustomJewel;
}

bool IsJewelType(const ITEM* pJewel)
{
    return pJewel->Type == ITEM_JEWEL_OF_BLESS || pJewel->Type == ITEM_JEWEL_OF_SOUL ||
           pJewel->Type == ITEM_JEWEL_OF_LIFE || pJewel->Type == ITEM_JEWEL_OF_HARMONY ||
           GameLogic::Items::IsRefineStone(pJewel) || pJewel->Type == LuckyItemDurabilityPotion ||
           pJewel->Type == LuckyItemRefinePotion || IsCustomJewel(pJewel);
}

bool HarmonyAppliesTo(const ITEM* pItem)
{
    if (g_SocketItemMgr.IsSocketItem(pItem) || pItem->Jewel_Of_Harmony_Option != 0)
    {
        return false;
    }
    return g_pUIJewelHarmonyinfo->GetItemType(static_cast<int>(pItem->Type)) != SI_None;
}

bool RefineStoneAppliesTo(const ITEM* pItem)
{
    return !g_SocketItemMgr.IsSocketItem(pItem) && pItem->Jewel_Of_Harmony_Option != 0;
}

// The lucky item potions act on lucky items alone.
bool IsLuckyItemPotion(const ITEM* pJewel)
{
    return pJewel->Type == LuckyItemDurabilityPotion || pJewel->Type == LuckyItemRefinePotion;
}

// On a lucky item only the two lucky item potions act.
bool LuckyItemPotionAppliesTo(const ITEM* pJewel, const ITEM* pItem)
{
    if (pJewel->Type == LuckyItemRefinePotion)
    {
        return pItem->Jewel_Of_Harmony_Option == 0;
    }
    if (pJewel->Type == LuckyItemDurabilityPotion)
    {
        return pItem->Durability > 0;
    }
    return false;
}

bool IsJewelTarget(const ITEM* pItem)
{
    if (pItem->Type > ITEM_WINGS_OF_DARKNESS && !GameLogic::Items::IsWingItem(pItem))
    {
        return false;
    }
    return !GameLogic::Items::IsAmmunitionType(pItem->Type);
}

} // namespace

bool UI::Inventory::IsFenrirHornRepair(const ITEM* pJewel, const ITEM* pItem)
{
    return pJewel->Type == ITEM_JEWEL_OF_BLESS && pItem->Type == ITEM_HORN_OF_FENRIR &&
           pItem->Durability != FenrirFullDurability;
}

bool UI::Inventory::JewelAppliesTo(const ITEM* pJewel, const ITEM* pItem)
{
    if (!IsJewelType(pJewel))
    {
        return false;
    }
    if (UI::Inventory::IsFenrirHornRepair(pJewel, pItem))
    {
        return true;
    }
    if (GameLogic::Items::IsLuckyItemType(pItem->Type))
    {
        return LuckyItemPotionAppliesTo(pJewel, pItem);
    }
    if (IsLuckyItemPotion(pJewel))
    {
        return false;
    }
    if (pJewel->Type == CustomJewelOfWing)
    {
        return GameLogic::Items::IsSecondOrThirdTierWing(pItem);
    }
    if (!IsJewelTarget(pItem))
    {
        return false;
    }
    if ((pJewel->Type == ITEM_JEWEL_OF_BLESS && pItem->Level >= BlessMaxTargetLevel) ||
        (pJewel->Type == ITEM_JEWEL_OF_SOUL && pItem->Level >= SoulMaxTargetLevel) ||
        (pJewel->Type == CustomJewelOfLevel && pItem->Level >= CustomJewelMaxTargetLevel))
    {
        return false;
    }
    if (pJewel->Type == ITEM_JEWEL_OF_HARMONY)
    {
        return HarmonyAppliesTo(pItem);
    }
    if (GameLogic::Items::IsRefineStone(pJewel))
    {
        return RefineStoneAppliesTo(pItem);
    }
    return true;
}

const char* UI::Inventory::DropPreviewClass(const DropCell& cell)
{
    if (cell.boxOffGrid)
    {
        return "drop-invalid";
    }
    if (cell.occupied)
    {
        return cell.dropActsOnIt ? "drop-valid" : "drop-invalid";
    }
    return cell.gridRefuses ? "drop-blocked" : "drop-free";
}
