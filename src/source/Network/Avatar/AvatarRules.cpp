#include "Network/Avatar/AvatarRules.h"

#include <cstdint>
#include <cstdio>

namespace Network::Avatar
{
namespace
{
constexpr std::string_view HttpScheme = "http://";
constexpr std::string_view HttpsScheme = "https://";
constexpr std::string_view AvatarPath = "/api/avatar/";
constexpr std::string_view Whitespace = " \t\r\n";
constexpr char HexDigits[] = "0123456789ABCDEF";

constexpr int StatusOk = 200;
constexpr int StatusNotModified = 304;
constexpr int StatusNotFound = 404;

// FNV-1a, 32 bits: short, stable on every platform.
constexpr std::uint32_t FnvOffsetBasis = 2166136261u;
constexpr std::uint32_t FnvPrime = 16777619u;

// The first and last printable ASCII characters; a header holds nothing else.
constexpr char FirstPrintable = 0x21;
constexpr char LastPrintable = 0x7E;

bool IsAsciiAlphanumeric(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

bool IsUnreserved(char c)
{
    return IsAsciiAlphanumeric(c) || c == '-' || c == '.' || c == '_' || c == '~';
}

char AsciiLower(char c)
{
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

std::string_view Trimmed(std::string_view text)
{
    const std::size_t first = text.find_first_not_of(Whitespace);
    if (first == std::string_view::npos)
        return {};
    const std::size_t last = text.find_last_not_of(Whitespace);
    return text.substr(first, last - first + 1);
}

bool HasHttpScheme(std::string_view url)
{
    for (const std::string_view scheme : {HttpScheme, HttpsScheme})
    {
        if (url.size() > scheme.size() && url.substr(0, scheme.size()) == scheme)
            return true;
    }
    return false;
}

std::uint32_t Fnv1a(std::string_view text)
{
    std::uint32_t hash = FnvOffsetBasis;
    for (const char c : text)
    {
        hash ^= static_cast<std::uint8_t>(c);
        hash *= FnvPrime;
    }
    return hash;
}
} // namespace

std::string EffectiveBaseUrl(const std::optional<std::string>& configured, std::string_view serverHost, int defaultPort)
{
    std::string base;
    if (configured)
        base = Trimmed(*configured);
    else if (!Trimmed(serverHost).empty())
        base = std::string(HttpScheme) + std::string(Trimmed(serverHost)) + ":" + std::to_string(defaultPort);
    while (!base.empty() && base.back() == '/')
        base.pop_back();
    return HasHttpScheme(base) ? base : std::string();
}

std::string PercentEncode(std::string_view text)
{
    std::string encoded;
    for (const char c : text)
    {
        if (IsUnreserved(c))
        {
            encoded.push_back(c);
            continue;
        }
        const auto byte = static_cast<std::uint8_t>(c);
        encoded.push_back('%');
        encoded.push_back(HexDigits[byte >> 4]);
        encoded.push_back(HexDigits[byte & 0x0F]);
    }
    return encoded;
}

std::string AvatarUrl(std::string_view baseUrl, std::string_view characterName)
{
    if (baseUrl.empty() || characterName.empty())
        return {};
    return std::string(baseUrl) + std::string(AvatarPath) + PercentEncode(characterName);
}

std::string CacheKey(std::string_view characterName)
{
    std::string key;
    for (const char c : characterName)
    {
        if (IsAsciiAlphanumeric(c))
            key.push_back(AsciiLower(c));
    }
    char hash[16] = {};
    std::snprintf(hash, sizeof(hash), "%08x", static_cast<unsigned>(Fnv1a(characterName)));
    return key + "-" + hash;
}

std::string NormalizeEtag(std::string_view etag)
{
    const std::string_view trimmed = Trimmed(etag);
    for (const char c : trimmed)
    {
        if ((c < FirstPrintable || c > LastPrintable) && c != ' ')
            return {};
    }
    return std::string(trimmed);
}

std::string RevalidationTag(bool hasCachedPicture, std::string_view cachedEtag)
{
    return hasCachedPicture ? NormalizeEtag(cachedEtag) : std::string();
}

ResponseAction DecideResponse(int status, bool hasBody)
{
    switch (status)
    {
    case StatusOk:
        return hasBody ? ResponseAction::ShowNew : ResponseAction::KeepAsIs;
    case StatusNotModified:
        return ResponseAction::KeepCached;
    case StatusNotFound:
        return ResponseAction::Remove;
    default:
        return ResponseAction::KeepAsIs;
    }
}

bool IsRefreshDue(std::chrono::steady_clock::duration sinceLastCheck, bool characterWindowOpened)
{
    if (sinceLastCheck >= RefreshInterval)
        return true;
    return characterWindowOpened && sinceLastCheck >= WindowRefreshInterval;
}
} // namespace Network::Avatar
