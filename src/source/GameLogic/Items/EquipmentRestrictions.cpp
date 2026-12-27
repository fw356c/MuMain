#include "stdafx.h"
#include "GameLogic/Items/EquipmentRestrictions.h"

#include "Data/GameData/ItemData/ItemDatabase.h"
#include "GameLogic/Items/ItemCategories.h"
#include "World/MapInfra/MapManager.h"

namespace GameLogic::Items
{
bool RequiresFlight(int world)
{
    return world == WD_10HEAVEN;
}

bool CanTakeOff(int equipmentSlot, int world, const ITEM* pItemHelper, const ITEM* pItemWing)
{
    if (!RequiresFlight(world) || !HasFlightEquipment(pItemHelper, pItemWing))
        return true;

    ITEM empty{};
    empty.Type = -1;
    const ITEM* remainingHelper = equipmentSlot == EQUIPMENT_HELPER ? &empty : pItemHelper;
    const ITEM* remainingWing = equipmentSlot == EQUIPMENT_WING ? &empty : pItemWing;
    return HasFlightEquipment(remainingHelper, remainingWing);
}

namespace
{
bool IsWorn(const ITEM& item)
{
    return item.Type >= 0;
}

bool IsTwoHanded(int itemType)
{
    const Data::Items::ItemDefinition* definition = g_ItemDatabase.Find(itemType);
    return definition != nullptr && definition->twoHanded;
}

// A shield, or a weapon which goes in either hand: what the server keeps out of the left hand next to a two-handed
// weapon (ammunition, a bow or a book belong to the left hand only and are not affected).
bool GoesBesideAWeapon(int itemType)
{
    const bool oneHandedWeapon =
        g_ItemDatabase.GetSlot(itemType) == Data::Items::ItemSlot::MainHand && !IsTwoHanded(itemType);
    return IsShieldType(itemType) || oneHandedWeapon;
}
} // namespace

HandConflict FindHandConflict(const ITEM& item, int equipmentSlot, const ITEM& rightHand, const ITEM& leftHand)
{
    if (equipmentSlot == EQUIPMENT_WEAPON_RIGHT && IsTwoHanded(item.Type) && IsWorn(leftHand) &&
        !IsAmmunition(&leftHand))
        return HandConflict::OtherHandHoldsItem;

    if (equipmentSlot == EQUIPMENT_WEAPON_LEFT && GoesBesideAWeapon(item.Type) && IsWorn(rightHand) &&
        IsTwoHanded(rightHand.Type))
        return HandConflict::TwoHandedWeaponWorn;

    return HandConflict::None;
}
} // namespace GameLogic::Items
