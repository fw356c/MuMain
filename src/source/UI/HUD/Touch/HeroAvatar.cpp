#include "stdafx.h"
#include "UI/HUD/Touch/HeroAvatar.h"

#include "Core/Utilities/StringUtils.h"
#include "Data/GameConfig/GameConfig.h"
#include "Data/GameConfig/GameConfigConstants.h"
#include "Network/Avatar/AvatarFetcher.h"
#include "Network/Avatar/AvatarRules.h"

#include <optional>

namespace UI::Touch
{
namespace
{
using Network::Avatar::AvatarUpdate;

// config.ini's AvatarBaseUrl, else the admin panel on the connect server's host; empty when avatars are off.
std::string ConfiguredBaseUrl()
{
    const GameConfig& config = GameConfig::GetInstance();
    std::optional<std::string> configured;
    if (const std::optional<std::wstring>& url = config.GetAvatarBaseUrl())
        configured = StringUtils::WideToNarrow(url->c_str());
    const std::string host = StringUtils::WideToNarrow(config.GetServerIP().c_str());
    return Network::Avatar::EffectiveBaseUrl(configured, host, CfgDefaults::CfgDefaultAvatarPort);
}
} // namespace

const Rml::String& HeroAvatar::Update(const std::string& heroName, bool characterWindowOpen)
{
    if (!m_baseUrlRead)
    {
        m_baseUrl = ConfiguredBaseUrl();
        m_baseUrlRead = true;
    }
    if (m_baseUrl.empty())
        return m_texture.Source();

    const Clock::time_point now = Clock::now();
    const bool windowOpened = characterWindowOpen && !m_characterWindowWasOpen;
    m_characterWindowWasOpen = characterWindowOpen;
    if (heroName != m_heroName)
        SwitchTo(heroName, now);
    else if (!m_heroName.empty() && Network::Avatar::IsRefreshDue(now - m_lastCheck, windowOpened))
    {
        Network::Avatar::AvatarFetcher::Instance().Request(Network::Avatar::AvatarUrl(m_baseUrl, m_heroName),
                                                           m_heroName, false);
        m_lastCheck = now;
    }
    ApplyUpdates();
    return m_texture.Source();
}

// Another hero (a login, a character change): its emblem until its own cached picture or the server's arrives.
void HeroAvatar::SwitchTo(const std::string& heroName, Clock::time_point now)
{
    m_heroName = heroName;
    m_textureName = "avatar-" + Network::Avatar::CacheKey(heroName);
    m_texture.Clear();
    m_lastCheck = now;
    if (!heroName.empty())
        Network::Avatar::AvatarFetcher::Instance().Request(Network::Avatar::AvatarUrl(m_baseUrl, heroName), heroName,
                                                           true);
}

void HeroAvatar::ApplyUpdates()
{
    for (AvatarUpdate& update : Network::Avatar::AvatarFetcher::Instance().TakeUpdates())
    {
        // A late answer for the hero before.
        if (update.characterName != m_heroName)
            continue;
        if (update.kind == AvatarUpdate::Kind::Remove)
        {
            m_texture.Clear();
            continue;
        }
        m_texture.Set(m_textureName, update.picture.rgba, update.picture.width, update.picture.height);
    }
}
} // namespace UI::Touch
