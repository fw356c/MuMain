// The rules of the heroes' avatars, free of game state and of the network so they can be unit-tested: where an avatar
// is downloaded from, the name of its cached copy, and what each answer of the server does to that copy.
//
// The server (OpenMU's admin panel) answers GET <base>/api/avatar/<character name> with the PNG and its ETag, 304
// when the If-None-Match tag still matches, and 404 when the character has no avatar.
#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace Network::Avatar
{
// How often the shown avatar is checked again while the hero plays, and how soon after the last check opening the
// character window checks it again.
inline constexpr std::chrono::minutes RefreshInterval{10};
inline constexpr std::chrono::seconds WindowRefreshInterval{30};

// What an answer of the server does to the avatar shown and its cached copy.
enum class ResponseAction
{
    // A new picture: shown and cached with its tag.
    ShowNew,
    // 304: the cached copy is still the current one.
    KeepCached,
    // 404: the character has no avatar (any more); the cached copy goes and the class emblem shows.
    Remove,
    // No answer, or one that says nothing (a server error): everything stays as it is until the next check.
    KeepAsIs,
};

// The address avatars are downloaded from: config.ini's AvatarBaseUrl when it is there (empty turns avatars off),
// else the admin panel on the connect server's host (http://<host>:<defaultPort>). Empty when avatars are off or the
// address is no http:// or https:// one.
[[nodiscard]] std::string EffectiveBaseUrl(const std::optional<std::string>& configured, std::string_view serverHost,
                                           int defaultPort);

// <base>/api/avatar/<name>, the name UTF-8 and percent-encoded; empty without a base or a name.
[[nodiscard]] std::string AvatarUrl(std::string_view baseUrl, std::string_view characterName);

// The name's bytes outside A-Z a-z 0-9 - . _ ~ as %XX.
[[nodiscard]] std::string PercentEncode(std::string_view text);

// The file name (without extension) of a character's cached avatar: the name in lower case with anything but letters
// and digits left out, and a hash of the exact name, so names differing only in case or in other characters get
// files of their own also where the file system ignores case ("Dark_Lord" -> "darklord-1b2c3d4e").
[[nodiscard]] std::string CacheKey(std::string_view characterName);

// A tag as read from the cache or the answer, spaces and line ends trimmed; empty when it holds anything else that
// cannot go into a header.
[[nodiscard]] std::string NormalizeEtag(std::string_view etag);

// The If-None-Match to send: the cached tag, only while the cached picture itself is there too (a 304 must have a
// picture to keep).
[[nodiscard]] std::string RevalidationTag(bool hasCachedPicture, std::string_view cachedEtag);

[[nodiscard]] ResponseAction DecideResponse(int status, bool hasBody);

// Whether the avatar shown is checked again now, `sinceLastCheck` after the last check; `characterWindowOpened` when
// the hero has just opened the character window.
[[nodiscard]] bool IsRefreshDue(std::chrono::steady_clock::duration sinceLastCheck, bool characterWindowOpened);
} // namespace Network::Avatar
