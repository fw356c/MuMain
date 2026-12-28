// The interface language of a player who never chose one (Core/Platform/DeviceLocale.h).
//
// Run: ctest --test-dir <build directory> --build-config Release -R "device_locale"

#include "doctest.h"

#include "Core/Platform/DeviceLocale.h"

using Core::Platform::PickLocale;
using Core::Platform::PreferredLanguage;

namespace
{
constexpr const char* Available[] = {"en", "es", "id", "pt", "tl", "zh-CN", "zh-TW"};

std::string Pick(std::vector<PreferredLanguage> preferred)
{
    return PickLocale(preferred, Available, "en");
}
} // namespace

TEST_CASE("The device's language is taken where the game has it")
{
    CHECK(Pick({{"pt", "BR"}}) == "pt");
    CHECK(Pick({{"es", ""}}) == "es");
    CHECK(Pick({{"fil", "PH"}}) == "tl");
    CHECK(Pick({{"in", "ID"}}) == "id");
}

TEST_CASE("Chinese goes by the country's script")
{
    CHECK(Pick({{"zh", "TW"}}) == "zh-TW");
    CHECK(Pick({{"zh", "HK"}}) == "zh-TW");
    CHECK(Pick({{"zh", "CN"}}) == "zh-CN");
    CHECK(Pick({{"zh", ""}}) == "zh-CN");
}

TEST_CASE("A language the game lacks leaves it to the next one, then to English")
{
    CHECK(Pick({{"sv", "SE"}, {"pt", "PT"}}) == "pt");
    CHECK(Pick({{"sv", "SE"}}) == "en");
    CHECK(Pick({}) == "en");
}
