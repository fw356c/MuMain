#include "stdafx.h"
#include "Core/Platform/DeviceLocale.h"

#include <SDL3/SDL_locale.h>
#include <SDL3/SDL_stdinc.h>

namespace Core::Platform
{
std::vector<PreferredLanguage> DeviceLanguages()
{
    std::vector<PreferredLanguage> languages;
    int count = 0;
    SDL_Locale** locales = SDL_GetPreferredLocales(&count);
    if (locales == nullptr)
        return languages;
    for (int i = 0; i < count; ++i)
    {
        if (locales[i]->language != nullptr)
            languages.push_back({locales[i]->language, locales[i]->country != nullptr ? locales[i]->country : ""});
    }
    SDL_free(locales);
    return languages;
}
} // namespace Core::Platform
