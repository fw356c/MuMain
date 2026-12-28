#include "stdafx.h"
#include "Data/GameConfig/TouchComboSetting.h"

#include "Core/Platform/WinCompat.h"
#include "Core/Platform/WinIni.h" // private-profile (.ini) API
#include "Data/GameConfig/GameConfig.h"

#include <array>
#include <cwchar>

namespace GameConfigTouch
{
namespace
{
using GameLogic::Automation::ComboDelayCount;
using GameLogic::Automation::ComboSetup;
using GameLogic::Automation::ComboStepCount;

constexpr const wchar_t* SectionCombo = L"TouchCombo";
constexpr int FieldCount = ComboStepCount + ComboDelayCount;
constexpr int LineLength = 64;

std::wstring ConfigPath()
{
    return GameConfig::GetInstance().GetConfigPath().wstring();
}
} // namespace

ComboSetup LoadCombo(const std::wstring& character)
{
    ComboSetup setup;
    if (character.empty())
        return setup;
    std::array<wchar_t, LineLength> line{};
    GetPrivateProfileStringW(SectionCombo, character.c_str(), L"", line.data(), static_cast<DWORD>(line.size()),
                             ConfigPath().c_str());

    std::array<int, FieldCount> fields{};
    const wchar_t* text = line.data();
    for (int field = 0; field < FieldCount; ++field)
    {
        wchar_t* end = nullptr;
        fields[field] = static_cast<int>(std::wcstol(text, &end, 10));
        const bool isLast = field == FieldCount - 1;
        if (end == text || (!isLast && *end != L','))
            return setup;
        text = end + 1;
    }
    for (int step = 0; step < ComboStepCount; ++step)
        setup.skills[step] = static_cast<ActionSkillType>(fields[step]);
    // Through the setter, which keeps an edited line within the limits.
    for (int delay = 0; delay < ComboDelayCount; ++delay)
        setup = GameLogic::Automation::WithComboDelay(setup, delay,
                                                      fields[ComboStepCount + delay] / GameLogic::Automation::ComboDelayStepMs);
    return setup;
}

void SaveCombo(const std::wstring& character, const ComboSetup& setup)
{
    if (character.empty())
        return;
    std::wstring line;
    for (const ActionSkillType skill : setup.skills)
        line += std::to_wstring(static_cast<int>(skill)) + L",";
    line += std::to_wstring(setup.delaysMs[0]) + L"," + std::to_wstring(setup.delaysMs[1]);
    WritePrivateProfileStringW(SectionCombo, character.c_str(), line.c_str(), ConfigPath().c_str());
}
} // namespace GameConfigTouch
