#include "Core/Utilities/Log/TargetLogSinks.h"

#include <spdlog/sinks/android_sink.h>

namespace mu::log
{
// Android's log, read with `adb logcat -s MuMain`, besides the log file in the app's private folder.
std::vector<spdlog::sink_ptr> TargetLogSinks()
{
    return {std::make_shared<spdlog::sinks::android_sink_mt>("MuMain")};
}
} // namespace mu::log
