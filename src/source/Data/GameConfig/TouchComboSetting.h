// The combo a character set for the touch controls' Combo button, kept in config.ini on this device:
//
//     [TouchCombo]
//     <character>=23,43,41,0,300     ; the three skills, then the two waits in milliseconds
#pragma once

#include "GameLogic/Automation/ComboSequence.h"

#include <string>

namespace GameConfigTouch
{
// An empty setup when the character has none, or when the line can't be read.
[[nodiscard]] GameLogic::Automation::ComboSetup LoadCombo(const std::wstring& character);
void SaveCombo(const std::wstring& character, const GameLogic::Automation::ComboSetup& setup);
} // namespace GameConfigTouch
