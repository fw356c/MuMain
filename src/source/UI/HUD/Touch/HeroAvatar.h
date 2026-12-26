// The hero's own avatar in the touch HUD's round portrait, in place of the class emblem: uploaded on the server's
// website, downloaded and cached by Network::Avatar::AvatarFetcher. The cached picture shows at once when a hero
// enters the world and is checked with the server then, every ten minutes, and when the character window opens.
#pragma once

#include "UI/RmlBridge/RmlMemoryTexture.h"

#include <RmlUi/Core/Types.h>

#include <chrono>
#include <string>

namespace UI::Touch
{
class HeroAvatar
{
public:
    // Once a frame while the HUD shows: the source of the hero's avatar for the portrait's <img>, empty for the
    // class emblem.
    const Rml::String& Update(const std::string& heroName, bool characterWindowOpen);

private:
    using Clock = std::chrono::steady_clock;

    void SwitchTo(const std::string& heroName, Clock::time_point now);
    void ApplyUpdates();

    UI::RmlBridge::MemoryTexture m_texture;
    std::string m_baseUrl;
    bool m_baseUrlRead = false;
    std::string m_heroName;
    std::string m_textureName;
    Clock::time_point m_lastCheck{};
    bool m_characterWindowWasOpen = false;
};
} // namespace UI::Touch
