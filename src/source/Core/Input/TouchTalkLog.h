// A trail of how a tap on an NPC turns into its window, written to MuError.log while the touch controls are
// on: where the finger went (a HUD control or the world, and what was under it), the talk request, the
// server's answer and what closed the window. A phone test reads it to see where a talk stops
// (docs/build/android/TEST-SCRIPT.md). Without the touch controls it writes nothing.
#pragma once

#include "Core/Input/TouchInput.h"
#include "Core/Utilities/Log/MuLogger.h"

#include <utility>

namespace Core::Input::Touch
{
template <class... Args> void LogNpcTalk(spdlog::format_string_t<Args...> format, Args&&... args)
{
    if (!IsEnabled())
        return;
    mu::log::Get("touch")->info(format, std::forward<Args>(args)...);
}
} // namespace Core::Input::Touch
