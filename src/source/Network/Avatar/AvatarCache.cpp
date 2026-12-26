#include "stdafx.h"
#include "Network/Avatar/AvatarCache.h"

#include "Core/Platform/UserFolder.h"

#include <filesystem>
#include <fstream>
#include <iterator>

namespace Network::Avatar
{
namespace
{
constexpr char CacheFolderName[] = "avatars";
constexpr char PictureExtension[] = ".png";
constexpr char TagExtension[] = ".etag";
constexpr char PartialExtension[] = ".part";

std::filesystem::path CacheFile(std::string_view key, const char* extension)
{
    return Core::Platform::UserFolder() / CacheFolderName / (std::string(key) + extension);
}

std::optional<std::vector<std::uint8_t>> ReadWholeFile(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    if (!stream)
        return std::nullopt;
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    if (stream.bad())
        return std::nullopt;
    return bytes;
}

// Written beside the file and renamed over it, so a crash halfway never leaves half a picture behind.
bool WriteWholeFile(const std::filesystem::path& file, const void* data, std::size_t size)
{
    std::filesystem::path partial = file;
    partial += PartialExtension;
    {
        std::ofstream stream(partial, std::ios::binary | std::ios::trunc);
        stream.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
        stream.close();
        if (stream.fail())
            return false;
    }
    std::error_code error;
    std::filesystem::rename(partial, file, error);
    if (error)
        std::filesystem::remove(partial, error);
    return !error;
}

void RemoveFiles(std::string_view key)
{
    std::error_code ignored;
    std::filesystem::remove(CacheFile(key, PictureExtension), ignored);
    std::filesystem::remove(CacheFile(key, TagExtension), ignored);
}
} // namespace

std::optional<CachedAvatar> ReadCachedAvatar(std::string_view key)
{
    std::optional<std::vector<std::uint8_t>> png = ReadWholeFile(CacheFile(key, PictureExtension));
    if (!png || png->empty())
        return std::nullopt;
    CachedAvatar cached{std::move(*png), {}};
    if (const std::optional<std::vector<std::uint8_t>> tag = ReadWholeFile(CacheFile(key, TagExtension)))
        cached.etag.assign(tag->begin(), tag->end());
    return cached;
}

bool WriteCachedAvatar(std::string_view key, const std::vector<std::uint8_t>& png, std::string_view etag)
{
    std::error_code error;
    std::filesystem::create_directories(Core::Platform::UserFolder() / CacheFolderName, error);
    // The old files go first, so a picture never stands beside the tag of another one.
    RemoveFiles(key);
    const bool written = WriteWholeFile(CacheFile(key, PictureExtension), png.data(), png.size()) &&
                         WriteWholeFile(CacheFile(key, TagExtension), etag.data(), etag.size());
    if (!written)
        RemoveFiles(key);
    Core::Platform::UserFilesChanged();
    return written;
}

void RemoveCachedAvatar(std::string_view key)
{
    RemoveFiles(key);
    Core::Platform::UserFilesChanged();
}
} // namespace Network::Avatar
