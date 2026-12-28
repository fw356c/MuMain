#include "Core/Platform/DeviceLocale.h"

#include <algorithm>
#include <array>
#include <utility>

namespace Core::Platform
{
namespace
{
// The codes the device and the game write differently.
constexpr std::array<std::pair<std::string_view, std::string_view>, 2> Aliases = {{{"fil", "tl"}, {"in", "id"}}};
// Where Chinese is written in its traditional script.
constexpr std::array<std::string_view, 3> TraditionalChineseCountries = {"TW", "HK", "MO"};

std::string_view GameLanguage(std::string_view language)
{
    for (const auto& [device, game] : Aliases)
    {
        if (device == language)
            return game;
    }
    return language;
}

bool Has(std::span<const char* const> available, std::string_view locale)
{
    return std::ranges::any_of(available, [locale](const char* known) { return locale == known; });
}
} // namespace

std::string PickLocale(std::span<const PreferredLanguage> preferred, std::span<const char* const> available,
                       std::string_view fallback)
{
    for (const PreferredLanguage& wanted : preferred)
    {
        const std::string language(GameLanguage(wanted.language));
        if (language == "zh")
        {
            const bool traditional =
                std::ranges::find(TraditionalChineseCountries, wanted.country) != TraditionalChineseCountries.end();
            const std::string chinese = traditional ? "zh-TW" : "zh-CN";
            if (Has(available, chinese))
                return chinese;
        }
        const std::string withCountry = language + "-" + wanted.country;
        if (Has(available, withCountry))
            return withCountry;
        if (Has(available, language))
            return language;
    }
    return std::string(fallback);
}
} // namespace Core::Platform
