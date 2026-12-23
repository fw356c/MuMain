#include "Core/Utilities/Log/TargetLogSinks.h"

#include <memory>
#include <string>

#include <spdlog/sinks/android_sink.h>
#include <spdlog/sinks/ringbuffer_sink.h>

namespace mu::log
{
namespace
{
// The last warnings and errors, for an error message on the phone's screen: the log file in Android/data can't be
// opened with the phone's own file manager.
std::shared_ptr<spdlog::sinks::ringbuffer_sink_mt> RecentProblemsSink()
{
    static const auto sink = [] {
        auto made = std::make_shared<spdlog::sinks::ringbuffer_sink_mt>(12);
        made->set_level(spdlog::level::warn);
        made->set_pattern("[%n] %v");
        return made;
    }();
    return sink;
}
} // namespace

// Android's log, read with `adb logcat -s MuMain`, besides the log file in the app's private folder.
std::vector<spdlog::sink_ptr> TargetLogSinks()
{
    return {std::make_shared<spdlog::sinks::android_sink_mt>("MuMain"), RecentProblemsSink()};
}

// The last warnings and errors, one per line, oldest first.
std::string RecentProblems()
{
    std::string text;
    for (const std::string& line : RecentProblemsSink()->last_formatted())
        text += line;
    return text;
}
} // namespace mu::log
