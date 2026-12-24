// The touch HUD's attack button as a talk button: in a safe zone, with a talkable NPC near the hero,
// it shows Falar and the NPC's name, and a tap walks to the NPC and talks to it as a click on it does
// (TalkToNpc). Which NPC is UI/HUD/Touch/TalkTargetPicker.h's choice; this feeds it the game's NPCs.
// Only the touch HUD asks, so a PC never sees it (docs/touch-controls.md).
#pragma once

#include <string>

namespace UI::Touch::Talk
{
// Once a frame while the HUD shows: the name of the NPC the attack button offers to talk to, or an
// empty name when it is the attack button.
std::string OfferedName();

// The attack button was pressed. True when it was the talk button (it talked, or did nothing while an
// NPC's window is open); false when it attacks as always.
bool Press();

// Back to the attack button (the HUD hid).
void Reset();
} // namespace UI::Touch::Talk
