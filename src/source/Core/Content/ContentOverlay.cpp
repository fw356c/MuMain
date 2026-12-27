#include "Core/Content/ContentOverlay.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_storage.h>

#include <utility>
#include <vector>

namespace Content
{
namespace
{
constexpr const char* OverlayRootFolder = "root";
constexpr const char* HiddenListFile = "removed.txt";

struct Overlay
{
    SDL_Storage* overlay = nullptr;
    SDL_Storage* base = nullptr;
    HiddenPaths hidden;
};

std::string Join(const char* folder, std::string_view name)
{
    std::string path = (folder == nullptr) ? std::string() : std::string(folder);
    if (!path.empty() && path.back() != '/')
    {
        path += '/';
    }
    path += name;
    return path;
}

bool IsHidden(const Overlay& self, const char* path)
{
    return path != nullptr && self.hidden.contains(path);
}

std::vector<std::string> Names(SDL_Storage* storage, const char* path)
{
    std::vector<std::string> names;
    // A folder that one side lacks lists nothing there; that's no error for the other side.
    SDL_EnumerateStorageDirectory(
        storage, path,
        [](void* userdata, const char*, const char* name) -> SDL_EnumerationResult
        {
            static_cast<std::vector<std::string>*>(userdata)->emplace_back(name);
            return SDL_ENUM_CONTINUE;
        },
        &names);
    return names;
}

bool Close(void* userdata)
{
    auto* self = static_cast<Overlay*>(userdata);
    SDL_CloseStorage(self->overlay);
    SDL_CloseStorage(self->base);
    delete self;
    return true;
}

bool Ready(void* userdata)
{
    const auto& self = *static_cast<Overlay*>(userdata);
    return SDL_StorageReady(self.overlay) && SDL_StorageReady(self.base);
}

bool Enumerate(void* userdata, const char* path, SDL_EnumerateDirectoryCallback callback, void* callbackUserdata)
{
    const auto& self = *static_cast<Overlay*>(userdata);
    std::vector<std::string> names = Names(self.overlay, path);
    const std::unordered_set<std::string> fromOverlay(names.begin(), names.end());
    for (std::string& name : Names(self.base, path))
    {
        if (!fromOverlay.contains(name) && !self.hidden.contains(Join(path, name)))
        {
            names.push_back(std::move(name));
        }
    }
    const std::string folder = Join(path, "");
    for (const std::string& name : names)
    {
        if (callback(callbackUserdata, folder.c_str(), name.c_str()) != SDL_ENUM_CONTINUE)
        {
            break;
        }
    }
    return true;
}

bool Info(void* userdata, const char* path, SDL_PathInfo* info)
{
    const auto& self = *static_cast<Overlay*>(userdata);
    if (SDL_GetStoragePathInfo(self.overlay, path, info))
    {
        return true;
    }
    if (IsHidden(self, path))
    {
        return SDL_SetError("%s: removed by the content update", path);
    }
    return SDL_GetStoragePathInfo(self.base, path, info);
}

bool ReadFile(void* userdata, const char* path, void* destination, Uint64 length)
{
    const auto& self = *static_cast<Overlay*>(userdata);
    SDL_PathInfo info{};
    if (SDL_GetStoragePathInfo(self.overlay, path, &info) && info.type == SDL_PATHTYPE_FILE)
    {
        return SDL_ReadStorageFile(self.overlay, path, destination, length);
    }
    if (IsHidden(self, path))
    {
        return SDL_SetError("%s: removed by the content update", path);
    }
    return SDL_ReadStorageFile(self.base, path, destination, length);
}

const SDL_StorageInterface& Interface()
{
    static const SDL_StorageInterface iface = []
    {
        SDL_StorageInterface made;
        SDL_INIT_INTERFACE(&made);
        made.close = Close;
        made.ready = Ready;
        made.enumerate = Enumerate;
        made.info = Info;
        made.read_file = ReadFile;
        return made;
    }();
    return iface;
}

HiddenPaths ReadHiddenPaths(const std::string& folder)
{
    SDL_Storage* const storage = SDL_OpenFileStorage(folder.c_str());
    if (storage == nullptr)
    {
        return {};
    }
    HiddenPaths hidden;
    Uint64 size = 0;
    if (SDL_GetStorageFileSize(storage, HiddenListFile, &size) && size > 0)
    {
        std::string text(static_cast<std::size_t>(size), '\0');
        if (SDL_ReadStorageFile(storage, HiddenListFile, text.data(), size))
        {
            hidden = ParseHiddenPaths(text);
        }
    }
    SDL_CloseStorage(storage);
    return hidden;
}
} // namespace

SDL_Storage* OpenOverlay(SDL_Storage* overlay, SDL_Storage* base, HiddenPaths hidden)
{
    if (overlay == nullptr || base == nullptr)
    {
        SDL_CloseStorage(overlay);
        SDL_CloseStorage(base);
        return nullptr;
    }
    auto* self = new Overlay{overlay, base, std::move(hidden)};
    SDL_Storage* const storage = SDL_OpenStorage(&Interface(), self);
    if (storage == nullptr)
    {
        Close(self);
    }
    return storage;
}

HiddenPaths ParseHiddenPaths(std::string_view text)
{
    HiddenPaths hidden;
    while (!text.empty())
    {
        const std::size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        if (!line.empty() && line.back() == '\r')
        {
            line.remove_suffix(1);
        }
        if (!line.empty())
        {
            hidden.emplace(line);
        }
        text = (end == std::string_view::npos) ? std::string_view() : text.substr(end + 1);
    }
    return hidden;
}

SDL_Storage* WithOverlayFolder(SDL_Storage* base, const std::string& folder)
{
    const std::string root = Join(folder.c_str(), OverlayRootFolder);
    SDL_PathInfo info{};
    if (base == nullptr || !SDL_GetPathInfo(root.c_str(), &info) || info.type != SDL_PATHTYPE_DIRECTORY)
    {
        return base;
    }
    HiddenPaths hidden = ReadHiddenPaths(folder);
    SDL_Log("Content: the update's files in %s come first (%zu installed files removed)", root.c_str(), hidden.size());
    SDL_Storage* const overlay = SDL_OpenFileStorage(root.c_str());
    if (overlay == nullptr)
    {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Content: cannot open %s (%s); reading the installed content only",
                    root.c_str(), SDL_GetError());
        return base;
    }
    return OpenOverlay(overlay, base, std::move(hidden));
}
} // namespace Content
