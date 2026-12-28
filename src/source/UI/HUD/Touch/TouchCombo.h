// The combo the hero set for the touch controls' Combo button: loaded for the character in the world, saved as it
// changes (Data/GameConfig/TouchComboSetting.h), and what its popover shows of it.
#pragma once

#include "GameLogic/Automation/ComboSequence.h"

#include <RmlUi/Core/Types.h>

#include <vector>

namespace UI::Touch
{
// A skill the hero can put at a step.
struct ComboChoice
{
    int skill = 0;
    Rml::String icon = "none";
    bool chosen = false;

    bool operator==(const ComboChoice&) const = default;
};

namespace Combo
{
// The hero learned to combine skills: a knight past the combo quest.
[[nodiscard]] bool IsAvailable();
// The hero's combo, with the steps they did not choose filled in.
[[nodiscard]] GameLogic::Automation::ComboSetup Setup();
void ChooseSkill(int step, int skill);
void ChangeDelay(int delay, int tenths);

// The hero's skills for a step (0-2).
[[nodiscard]] std::vector<ComboChoice> Choices(int step);
// "Automatica" or "0.3 s", and "Magia 1", "Espera 1 > 2".
[[nodiscard]] Rml::String DelayText(int delay);
[[nodiscard]] Rml::String StepLabel(int step);
[[nodiscard]] Rml::String DelayLabel(int delay);
} // namespace Combo
} // namespace UI::Touch
