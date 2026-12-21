#include "Core/Platform/UserFolder.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_system.h>

#include <string>

namespace Core::Platform
{

// The app's folder in the shared storage, Android/data/<package>/files/<name>/: a player reaches config.ini and the
// logs there from a PC over USB or with a file manager, which the app's private folder doesn't allow. It needs no
// permission. SDL's private per-user folder when the shared storage is not there.
std::filesystem::path TargetUserFolder(std::string_view clientName)
{
    if (const char* external = SDL_GetAndroidExternalStoragePath(); external != nullptr)
    {
        return std::filesystem::path(reinterpret_cast<const char8_t*>(external)) /
               std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(clientName.data()), clientName.size()));
    }
    char* folder = SDL_GetPrefPath("MuMain", std::string(clientName).c_str());
    if (folder == nullptr)
    {
        return {};
    }
    std::filesystem::path result(reinterpret_cast<const char8_t*>(folder));
    SDL_free(folder);
    return result;
}

} // namespace Core::Platform
