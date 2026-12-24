#pragma once

// Mouse picking: each frame this resolves what the cursor is over (monster,
// player, NPC, item, operable object) and updates the Selected* globals that
// the rest of the client reads. Extracted from ZzzInterface.cpp.
class OBJECT;

namespace Input::Selection
{
    void SelectObjects();

    // Whether the cursor may pick the character from the tile the hero stands on: in Devias one
    // inside a house (on its floor's tile) is not picked from outside it. The touch HUD's talk
    // button follows the same rule for the NPCs it offers.
    bool CanPickFromHeroTile(const OBJECT& object);
}
