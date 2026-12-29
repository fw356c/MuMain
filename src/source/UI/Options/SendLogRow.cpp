#include "stdafx.h"

#include "UI/Options/SendLogRow.h"

#if defined(__ANDROID__)
#include <string>

#include "Core/Platform/Android/AndroidScreen.h"
#include "Core/Platform/UserFolder.h"
#include "Core/Utilities/Log/MuLogger.h"
#endif

bool UI::Options::SendLog::Offered()
{
#if defined(__ANDROID__)
    return true;
#else
    return false;
#endif
}

void UI::Options::SendLog::Send()
{
#if defined(__ANDROID__)
    mu::log::Flush();
    const std::u8string folder = Core::Platform::UserFolder().u8string();
    Core::Platform::Android::SendLog(std::string(folder.begin(), folder.end()));
#endif
}
