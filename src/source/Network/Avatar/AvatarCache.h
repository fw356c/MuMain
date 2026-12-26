// The heroes' avatars kept in the user folder (Core/Platform/UserFolder.h), avatars/<key>.png with its ETag beside it
// in avatars/<key>.etag, so the avatar shows at once at the next login and is only checked again. Safe from any
// thread for different keys; the avatar fetcher is the only caller.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Network::Avatar
{
struct CachedAvatar
{
    std::vector<std::uint8_t> png;
    // As the server sent it; empty when the tag file is missing.
    std::string etag;
};

// The cached picture of `key` (AvatarRules.h's CacheKey); nullopt when there is none.
[[nodiscard]] std::optional<CachedAvatar> ReadCachedAvatar(std::string_view key);
// Replaces the cached picture and its tag; false when they could not be written (whatever was there is gone then).
bool WriteCachedAvatar(std::string_view key, const std::vector<std::uint8_t>& png, std::string_view etag);
void RemoveCachedAvatar(std::string_view key);
} // namespace Network::Avatar
