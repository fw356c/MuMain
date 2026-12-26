#include "stdafx.h"
#include "Network/Avatar/AvatarFetcher.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Dotnet/HttpGet.h"
#include "Network/Avatar/AvatarCache.h"
#include "Network/Avatar/AvatarRules.h"

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_surface.h>

#include <algorithm>
#include <cstring>
#include <memory>
#include <optional>
#include <thread>

namespace Network::Avatar
{
namespace
{
// The server sends 128x128; anything larger than this is no avatar.
constexpr int MaximumSide = 512;
constexpr int BytesPerPixel = 4;
constexpr int DownloadTimeoutMilliseconds = 8000;

struct SurfaceDeleter
{
    void operator()(SDL_Surface* surface) const
    {
        SDL_DestroySurface(surface);
    }
};
using SurfacePointer = std::unique_ptr<SDL_Surface, SurfaceDeleter>;

std::optional<AvatarPicture> DecodePng(const std::vector<std::uint8_t>& png)
{
    if (png.empty())
        return std::nullopt;
    SDL_IOStream* stream = SDL_IOFromConstMem(png.data(), png.size());
    const SurfacePointer loaded{stream != nullptr ? SDL_LoadPNG_IO(stream, true) : nullptr};
    if (!loaded || loaded->w <= 0 || loaded->h <= 0 || loaded->w > MaximumSide || loaded->h > MaximumSide)
        return std::nullopt;
    const SurfacePointer rgba{SDL_ConvertSurface(loaded.get(), SDL_PIXELFORMAT_RGBA32)};
    if (!rgba)
        return std::nullopt;
    AvatarPicture picture{rgba->w, rgba->h, {}};
    const std::size_t rowBytes = static_cast<std::size_t>(rgba->w) * BytesPerPixel;
    picture.rgba.resize(rowBytes * static_cast<std::size_t>(rgba->h));
    for (int row = 0; row < rgba->h; ++row)
    {
        std::memcpy(&picture.rgba[rowBytes * static_cast<std::size_t>(row)],
                    static_cast<const std::uint8_t*>(rgba->pixels) + static_cast<std::size_t>(row) * rgba->pitch,
                    rowBytes);
    }
    return picture;
}
} // namespace

AvatarFetcher& AvatarFetcher::Instance()
{
    static auto* const fetcher = new AvatarFetcher();
    return *fetcher;
}

AvatarFetcher::AvatarFetcher()
{
    std::thread([this] { Run(); }).detach();
}

void AvatarFetcher::Request(const std::string& url, const std::string& characterName, bool showCached)
{
    if (url.empty() || characterName.empty())
        return;
    {
        const std::lock_guard lock(m_mutex);
        const auto queued = std::find_if(m_jobs.begin(), m_jobs.end(), [&characterName](const Job& job)
                                         { return job.characterName == characterName; });
        if (queued != m_jobs.end())
        {
            queued->url = url;
            queued->showCached = queued->showCached || showCached;
            return;
        }
        m_jobs.push_back({url, characterName, showCached});
    }
    m_wake.notify_one();
}

std::vector<AvatarUpdate> AvatarFetcher::TakeUpdates()
{
    const std::lock_guard lock(m_mutex);
    std::vector<AvatarUpdate> updates;
    updates.swap(m_updates);
    return updates;
}

void AvatarFetcher::Run()
{
    for (;;)
    {
        Job job;
        {
            std::unique_lock lock(m_mutex);
            m_wake.wait(lock, [this] { return !m_jobs.empty(); });
            job = std::move(m_jobs.front());
            m_jobs.pop_front();
        }
        Process(job);
    }
}

void AvatarFetcher::Process(const Job& job)
{
    const std::string key = CacheKey(job.characterName);
    const std::optional<CachedAvatar> cached = ReadCachedAvatar(key);
    std::optional<AvatarPicture> cachedPicture = cached ? DecodePng(cached->png) : std::nullopt;
    const bool hasCachedPicture = cachedPicture.has_value();
    if (job.showCached && hasCachedPicture)
        Deliver({job.characterName, AvatarUpdate::Kind::Show, std::move(*cachedPicture)});

    const std::string tag = RevalidationTag(hasCachedPicture, cached ? cached->etag : std::string());
    DotNetBridge::HttpResponse response = DotNetBridge::HttpGet(job.url, tag, DownloadTimeoutMilliseconds);
    switch (DecideResponse(response.status, !response.body.empty()))
    {
    case ResponseAction::ShowNew:
        if (std::optional<AvatarPicture> picture = DecodePng(response.body))
        {
            WriteCachedAvatar(key, response.body, NormalizeEtag(response.etag));
            Deliver({job.characterName, AvatarUpdate::Kind::Show, std::move(*picture)});
            return;
        }
        mu::log::Get("network")->warn("Avatar of {}: the server sent no readable PNG", job.characterName);
        return;
    case ResponseAction::Remove:
        if (cached)
            RemoveCachedAvatar(key);
        Deliver({job.characterName, AvatarUpdate::Kind::Remove, {}});
        return;
    case ResponseAction::KeepCached:
    case ResponseAction::KeepAsIs:
        return;
    }
}

void AvatarFetcher::Deliver(AvatarUpdate update)
{
    const std::lock_guard lock(m_mutex);
    m_updates.push_back(std::move(update));
}
} // namespace Network::Avatar
