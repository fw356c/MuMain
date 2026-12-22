// What the touch HUD shows of the hero instead of the PC bar: the status frame (class emblem,
// name, level, life, mana, AG and SD), the experience bar, the Q/W/E/R potion strip and the bar's
// alerts. Read once a frame into its model (TouchHudModel.h).
#pragma once

#include "UI/HUD/Touch/TouchHudModel.h"
#include "UI/RmlBridge/RmlModelBinder.h"

namespace UI::Touch::Status
{
// The hero, the potions and the alerts now. Needs the hero and the window system.
void Sync(RmlModelBinder<TouchHudModel>& binder);
} // namespace UI::Touch::Status
