// The heroes' avatars (Network/Avatar/AvatarRules.h): the download address, the cached copy's name and what each
// answer of the server does.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "avatar_rules"

#include "doctest.h"

#include "Network/Avatar/AvatarRules.h"

#include <chrono>
#include <set>
#include <string>

using namespace Network::Avatar;

namespace
{
constexpr int PanelPort = 8081;
} // namespace

TEST_CASE("The avatar address defaults to the admin panel on the server's host")
{
    CHECK(EffectiveBaseUrl(std::nullopt, "203.0.113.10", PanelPort) == "http://203.0.113.10:8081");
    CHECK(EffectiveBaseUrl(std::nullopt, " mu.example.com ", PanelPort) == "http://mu.example.com:8081");
    CHECK(EffectiveBaseUrl(std::nullopt, "", PanelPort).empty());
}

TEST_CASE("config.ini's avatar address wins, and an empty one turns avatars off")
{
    CHECK(EffectiveBaseUrl(std::string("https://mu.example.com/"), "203.0.113.10", PanelPort) ==
          "https://mu.example.com");
    CHECK(EffectiveBaseUrl(std::string("http://10.0.0.5:9000//"), "x", PanelPort) == "http://10.0.0.5:9000");
    CHECK(EffectiveBaseUrl(std::string(""), "203.0.113.10", PanelPort).empty());
    CHECK(EffectiveBaseUrl(std::string("   "), "203.0.113.10", PanelPort).empty());
    // Not an http(s) address.
    CHECK(EffectiveBaseUrl(std::string("ftp://mu.example.com"), "x", PanelPort).empty());
    CHECK(EffectiveBaseUrl(std::string("mu.example.com"), "x", PanelPort).empty());
    CHECK(EffectiveBaseUrl(std::string("http://"), "x", PanelPort).empty());
}

TEST_CASE("The character's name is percent-encoded into the address")
{
    CHECK(AvatarUrl("http://h:8080", "DarkLord") == "http://h:8080/api/avatar/DarkLord");
    CHECK(AvatarUrl("http://h:8080", "a b/c?d") == "http://h:8080/api/avatar/a%20b%2Fc%3Fd");
    CHECK(AvatarUrl("http://h:8080", "Max_-.~1") == "http://h:8080/api/avatar/Max_-.~1");
    // UTF-8 bytes, each encoded.
    CHECK(AvatarUrl("http://h", "J\xC3\xA3o") == "http://h/api/avatar/J%C3%A3o");
    CHECK(AvatarUrl("", "DarkLord").empty());
    CHECK(AvatarUrl("http://h", "").empty());
    CHECK(PercentEncode("%") == "%25");
}

TEST_CASE("Each name has a cache file of its own, also where the file system ignores case")
{
    const std::string key = CacheKey("Dark_Lord");
    CHECK(key.rfind("darklord-", 0) == 0);
    CHECK(key.size() == std::string("darklord-").size() + 8);
    CHECK(CacheKey("Dark_Lord") == key);
    const std::set<std::string> keys = {CacheKey("DarkLord"), CacheKey("darklord"), CacheKey("Dark_Lord"),
                                        CacheKey("Dark.Lord")};
    CHECK(keys.size() == 4);
    for (const char c : CacheKey("a/b\\c:d*?\"<>| \xC3\xA3"))
        CHECK(((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'));
}

TEST_CASE("A cached tag is sent only beside its picture")
{
    CHECK(RevalidationTag(true, "\"abc\"\n") == "\"abc\"");
    CHECK(RevalidationTag(false, "\"abc\"").empty());
    CHECK(RevalidationTag(true, "").empty());
    CHECK(NormalizeEtag("  W/\"x y\"  ") == "W/\"x y\"");
    // Something that would break the header.
    CHECK(NormalizeEtag("\"a\"\r\nX-Evil: 1").empty());
}

TEST_CASE("What each answer does to the avatar")
{
    CHECK(DecideResponse(200, true) == ResponseAction::ShowNew);
    CHECK(DecideResponse(200, false) == ResponseAction::KeepAsIs);
    CHECK(DecideResponse(304, false) == ResponseAction::KeepCached);
    CHECK(DecideResponse(404, false) == ResponseAction::Remove);
    CHECK(DecideResponse(0, false) == ResponseAction::KeepAsIs);
    CHECK(DecideResponse(500, true) == ResponseAction::KeepAsIs);
    CHECK(DecideResponse(403, false) == ResponseAction::KeepAsIs);
}

TEST_CASE("The avatar is checked again every ten minutes, and when the character window opens")
{
    using std::chrono::minutes;
    using std::chrono::seconds;
    CHECK_FALSE(IsRefreshDue(minutes(9), false));
    CHECK(IsRefreshDue(minutes(10), false));
    CHECK(IsRefreshDue(seconds(31), true));
    // Not again for every open and close in a row.
    CHECK_FALSE(IsRefreshDue(seconds(5), true));
}
