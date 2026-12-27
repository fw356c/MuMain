#pragma once

#include <cstdint>

typedef struct tagITEM ITEM;

namespace GameLogic::Items
{
// Maps where the character must keep flight equipment on. Only Icarus: the
// server requires it there (OpenMU: CanFly), not in the Kanturu event map.
bool RequiresFlight(int world);

// Whether the item in `equipmentSlot` may be taken off in `world`. Where the
// map requires flight, the last flight equipment (see HasFlightEquipment)
// cannot be taken off. The server has to enforce this as well; the client
// check only spares the player the fall.
bool CanTakeOff(int equipmentSlot, int world, const ITEM* pItemHelper, const ITEM* pItemWing);

// What the other hand holds against wearing an item in a hand slot.
enum class HandConflict : std::uint8_t
{
    None,
    // A two-handed weapon needs the left hand empty (or holding ammunition).
    OtherHandHoldsItem,
    // Nothing but ammunition goes in the left hand next to a two-handed weapon.
    TwoHandedWeaponWorn,
};

// Whether the other hand keeps `item` out of the hand slot `equipmentSlot` (EQUIPMENT_WEAPON_RIGHT or _LEFT), the rule
// the server enforces (OpenMU: ItemExtensions.ConflictsWithEquippedHands). `rightHand` and `leftHand` are the items
// worn in the hands (Type -1 for an empty hand). The server refuses such a move, so the client refuses it first, with
// a message, instead of sending it.
HandConflict FindHandConflict(const ITEM& item, int equipmentSlot, const ITEM& rightHand, const ITEM& leftHand);
} // namespace GameLogic::Items
