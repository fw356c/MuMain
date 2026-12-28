// The interface language of a player who never chose one: the device's, where the game has it.
#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Core::Platform
{
// A language the device's user prefers: its ISO 639 code and, if given, the ISO 3166 country ("pt", "BR").
struct PreferredLanguage
{
    std::string language;
    std::string country;
};

// The first of `preferred` that `available` has ("pt-BR" is "pt", Chinese goes by its script's countries); `fallback`
// when it has none. Free of the platform so it can be unit-tested.
[[nodiscard]] std::string PickLocale(std::span<const PreferredLanguage> preferred,
                                     std::span<const char* const> available, std::string_view fallback);

// The device's languages, the most preferred first; empty when it doesn't tell.
[[nodiscard]] std::vector<PreferredLanguage> DeviceLanguages();
} // namespace Core::Platform
