#include "stdafx.h"
#include "UI/HUD/Touch/TouchFeedback.h"

#if defined(__ANDROID__)
#include "Core/Platform/Android/AndroidScreen.h"
#endif

namespace UI::Touch
{
void TapFeedback()
{
#if defined(__ANDROID__)
    Core::Platform::Android::TapFeedback();
#endif
}
} // namespace UI::Touch
