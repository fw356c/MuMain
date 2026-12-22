// What the touch HUD's controls do in the game. Most send the key the PC player presses (V, C,
// Q/W/E/R, Space, ...), so every rule the key follows still holds (no inventory while a shop
// sells, no chat in Chaos Castle); the attack and skill buttons fight through the automation
// layer (GameLogic/Automation/QuickAttack.h) while held.
#pragma once

#include "UI/HUD/Touch/TouchControl.h"

namespace UI::Touch::Actions
{
void Press(TouchControl control);
void Release(TouchControl control);
// Once a frame: repeats the held attack or skill.
void Tick();
// Stops a held attack (the HUD hid, the scene changed).
void ReleaseAll();
} // namespace UI::Touch::Actions
