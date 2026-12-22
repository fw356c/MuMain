#include "stdafx.h"
#include "Data/GameConfig/TouchControlsSetting.h"

#include "Data/GameConfig/GameConfig.h"
#include "Core/Platform/WinCompat.h"
#include "Core/Platform/WinIni.h" // private-profile (.ini) API

#include <cstdlib>
#include <string>

namespace GameConfigTouch
{
namespace
{
constexpr const wchar_t* SectionTouch = L"Touch";
constexpr const wchar_t* KeyControls = L"Controls";
constexpr const char* EnvironmentOverride = "MU_TOUCH_CONTROLS";
// GetPrivateProfileInt's answer when the key is missing.
constexpr int Unset = -1;

#if defined(__ANDROID__)
constexpr bool PlatformDefault = true;
#else
constexpr bool PlatformDefault = false;
#endif
} // namespace

bool TouchControlsEnabled()
{
    if (const char* overrideValue = std::getenv(EnvironmentOverride);
        overrideValue != nullptr && overrideValue[0] != '\0')
        return overrideValue[0] != '0';

    const std::wstring configPath = GameConfig::GetInstance().GetConfigPath().wstring();
    const int configured =
        static_cast<int>(GetPrivateProfileIntW(SectionTouch, KeyControls, Unset, configPath.c_str()));
    if (configured == Unset)
        return PlatformDefault;
    return configured != 0;
}
} // namespace GameConfigTouch
