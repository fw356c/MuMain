// Whether the touch controls (Core/Input/TouchInput.h, the touch HUD) are on. On by default on
// Android only; config.ini can turn them on elsewhere (a desktop with a touch screen) or off:
//
//     [Touch]
//     Controls=1        ; 1 on, 0 off, missing: the platform's default
//
// The environment variable MU_TOUCH_CONTROLS=1/0 overrides config.ini, for a quick try.
#pragma once

namespace GameConfigTouch
{
[[nodiscard]] bool TouchControlsEnabled();
} // namespace GameConfigTouch
