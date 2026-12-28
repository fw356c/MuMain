#include "stdafx.h"
#include "UI/HUD/Touch/TouchCombo.h"

#include "Character/CharacterManager.h"
#include "Core/Utilities/StringUtils.h"
#include "Data/GameConfig/TouchComboSetting.h"
#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/Skills/SkillManager.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/SkillList.h"

#include <string>

namespace UI::Touch::Combo
{
namespace
{
using GameLogic::Automation::ComboSetup;

constexpr float MillisecondsPerSecond = 1000.f;
constexpr int TextLength = 64;

// What the character chose, as saved; Setup() fills the gaps for the skills they have now.
ComboSetup g_chosen;
std::wstring g_owner;

bool HeroHasSkill(ActionSkillType skill)
{
    return gSkillManager.FindHeroSkill(skill);
}

ComboSetup& Chosen()
{
    if (g_owner != CharacterAttribute->Name)
    {
        g_owner = CharacterAttribute->Name;
        g_chosen = GameConfigTouch::LoadCombo(g_owner);
    }
    return g_chosen;
}

void Change(const ComboSetup& setup)
{
    if (Chosen() == setup)
        return;
    Chosen() = setup;
    GameConfigTouch::SaveCombo(g_owner, setup);
}

template <typename... Values> Rml::String Text(const wchar_t* format, Values... values)
{
    wchar_t text[TextLength]{};
    mu_swprintf(text, format, values...);
    return StringUtils::WideToNarrow(text);
}
} // namespace

bool IsAvailable()
{
    return Hero != nullptr && Hero->byExtensionSkill != 0 &&
           gCharacterManager.GetBaseClass(Hero->Class) == CLASS_KNIGHT;
}

ComboSetup Setup()
{
    return GameLogic::Automation::CompleteCombo(Chosen(), HeroHasSkill);
}

void ChooseSkill(int step, int skill)
{
    Change(GameLogic::Automation::WithComboSkill(Setup(), step, static_cast<ActionSkillType>(skill)));
}

void ChangeDelay(int delay, int tenths)
{
    Change(GameLogic::Automation::WithComboDelay(Setup(), delay, tenths));
}

std::vector<ComboChoice> Choices(int step)
{
    std::vector<ComboChoice> choices;
    const ComboSetup setup = Setup();
    for (const ActionSkillType skill : GameLogic::Automation::ComboSkillsForStep(step))
    {
        if (!HeroHasSkill(skill))
            continue;
        const int slot = gSkillManager.FindSkillIndex(skill);
        choices.push_back({static_cast<int>(skill), g_pSkillList->GetSkillIconDecorator(slot), setup.skills[step] == skill});
    }
    return choices;
}

Rml::String DelayText(int delay)
{
    const int milliseconds = Setup().delaysMs[delay];
    if (milliseconds == 0)
        return StringUtils::WideToNarrow(I18N::Game::TouchComboDelayAuto);
    return Text(I18N::Game::TouchComboDelaySeconds, milliseconds / MillisecondsPerSecond);
}

Rml::String StepLabel(int step)
{
    return Text(I18N::Game::TouchComboStep, step + 1);
}

Rml::String DelayLabel(int delay)
{
    return Text(I18N::Game::TouchComboDelay, delay + 1, delay + 2);
}
} // namespace UI::Touch::Combo
