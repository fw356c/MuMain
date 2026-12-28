#include "stdafx.h"
#include "UI/HUD/Touch/TouchHudStatus.h"

#include "Character/CharacterManager.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "I18N/All.h"
#include "Network/Server/WSclient.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/HeroGauges.h"
#include "UI/HUD/MainFrameWindow.h"
#include "UI/HUD/Touch/HeroAvatar.h"
#include "UI/HUD/Touch/TouchControl.h"
#include "UI/Inventory/ItemEnduranceInfo.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "World/MapInfra/MapManager.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace UI::Touch::Status
{
namespace
{
using Model = TouchHudModel;

constexpr double PercentPerUnit = 100.0;

HeroAvatar g_heroAvatar;

// The class key touch_controls.rcss picks the emblem by (.class-<key>): the base class, so a
// second or third class keeps its emblem.
const char* ClassKeyOf(CLASS_TYPE heroClass)
{
    switch (gCharacterManager.GetBaseClass(heroClass))
    {
    case CLASS_KNIGHT:
        return "knight";
    case CLASS_ELF:
        return "elf";
    case CLASS_DARK:
        return "gladiator";
    case CLASS_DARK_LORD:
        return "lord";
    case CLASS_SUMMONER:
        return "summoner";
    case CLASS_RAGEFIGHTER:
        return "fighter";
    default:
        return "wizard";
    }
}

Rml::String Narrow(const wchar_t* text)
{
    return StringUtils::WideToNarrow(text);
}

// The level alone, for the plate under the portrait: "350".
Rml::String LevelNumber()
{
    return std::to_string(static_cast<int>(CharacterAttribute->Level));
}

// Beside the name: the master level and the resets when the hero has them ("NM 12 · R 774"); empty otherwise.
Rml::String LevelLine()
{
    wchar_t text[64] = {};
    Rml::String line;
    if (gCharacterManager.IsMasterLevel(Hero->Class) && Master_Level_Data.nMLevel > 0)
    {
        mu_swprintf(text, I18N::Game::TouchMasterLevel, static_cast<int>(Master_Level_Data.nMLevel));
        line += Narrow(text);
    }
    if (CharacterAttribute->Resets > 0)
    {
        mu_swprintf(text, I18N::Game::TouchResets, static_cast<int>(CharacterAttribute->Resets));
        line += (line.empty() ? "" : " \xC2\xB7 ") + Narrow(text);
    }
    return line;
}

// The map and the hero's tile: "Lorencia 146, 127".
Rml::String PlaceLine()
{
    wchar_t text[96] = {};
    mu_swprintf(text, L"%ls  %d, %d", gMapManager.GetMapName(gMapManager.WorldActive),
                static_cast<int>(Hero->PositionX), static_cast<int>(Hero->PositionY));
    return Narrow(text);
}

Rml::String GaugeText(const UI::Hud::Gauge& gauge)
{
    return std::to_string(gauge.current) + " / " + std::to_string(gauge.maximum);
}

void SyncHero(RmlModelBinder<Model>& binder)
{
    SyncField(binder, &Model::heroClass, "hero_class", Rml::String(ClassKeyOf(Hero->Class)));
    const Rml::String heroName = Narrow(Hero->ID);
    SyncField(binder, &Model::heroName, "hero_name", heroName);
    const bool characterWindowOpen =
        g_pNewUISystem != nullptr && g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_CHARACTER);
    SyncField(binder, &Model::heroAvatar, "hero_avatar", g_heroAvatar.Update(heroName, characterWindowOpen));
    SyncField(binder, &Model::heroLevel, "hero_level", LevelLine());
    SyncField(binder, &Model::heroLevelNumber, "hero_level_number", LevelNumber());
    SyncField(binder, &Model::heroPlace, "hero_place", PlaceLine());

    const UI::Hud::HeroGauges gauges = UI::Hud::ReadHeroGauges();
    SyncField(binder, &Model::hpFraction, "hp_fraction", gauges.life.Fraction());
    SyncField(binder, &Model::mpFraction, "mp_fraction", gauges.mana.Fraction());
    SyncField(binder, &Model::agFraction, "ag_fraction", gauges.ag.Fraction());
    SyncField(binder, &Model::sdFraction, "sd_fraction", gauges.sd.Fraction());
    SyncField(binder, &Model::hpText, "hp_text", GaugeText(gauges.life));
    SyncField(binder, &Model::mpText, "mp_text", GaugeText(gauges.mana));
    SyncField(binder, &Model::agText, "ag_text", GaugeText(gauges.ag));
    SyncField(binder, &Model::sdText, "sd_text", GaugeText(gauges.sd));
    const bool poisoned = g_isCharacterBuff((&Hero->Object), eDeBuff_Poison);
    SyncField(binder, &Model::poisoned, "poisoned", poisoned);

    std::vector<PetLifeEntry> pets;
    for (const UI::ItemEndurance::PetLife& pet : UI::ItemEndurance::ReadPetLives())
        pets.push_back({Narrow(pet.name.c_str()), std::clamp(pet.fraction, 0.f, 1.f)});
    SyncField(binder, &Model::pets, "pets", std::move(pets));
}

void SyncExperience(RmlModelBinder<Model>& binder)
{
    const UI::Hud::ExperienceProgress progress = UI::Hud::ReadExperienceProgress();
    // At the last level the bar stays full and says so; a master class shows its master experience.
    const double fraction = progress.atMaximum ? 1.0 : progress.levelFraction;
    SyncField(binder, &Model::expFraction, "exp_fraction", static_cast<float>(fraction));
    wchar_t text[32] = {};
    if (progress.atMaximum)
        mu_swprintf(text, L"%ls", I18N::Game::TouchExperienceMax);
    else
        mu_swprintf(text, progress.master ? I18N::Game::TouchMasterExperience : I18N::Game::TouchExperience,
                    fraction * PercentPerUnit);
    SyncField(binder, &Model::expText, "exp_text", Narrow(text));
}

void SyncPotions(RmlModelBinder<Model>& binder, mu::ui::window::CMainFrameWindow& mainFrame)
{
    struct PotionFields
    {
        bool Model::*bound;
        const char* boundName;
        Rml::String Model::*count;
        const char* countName;
        bool Model::*automatic;
        const char* automaticName;
    };
    static constexpr PotionFields Fields[PotionControlCount] = {
        {&Model::potion1Bound, "potion_1_bound", &Model::potion1Count, "potion_1_count",
         &Model::potion1Auto, "potion_1_auto"},
        {&Model::potion2Bound, "potion_2_bound", &Model::potion2Count, "potion_2_count",
         &Model::potion2Auto, "potion_2_auto"},
        {&Model::potion3Bound, "potion_3_bound", &Model::potion3Count, "potion_3_count",
         &Model::potion3Auto, "potion_3_auto"},
        {&Model::potion4Bound, "potion_4_bound", &Model::potion4Count, "potion_4_count",
         &Model::potion4Auto, "potion_4_auto"},
    };
    for (int slot = 0; slot < PotionControlCount; ++slot)
    {
        const int count = mainFrame.GetItemHotKeyCount(slot);
        const bool bound = mainFrame.GetItemHotKey(slot) != -1;
        SyncField(binder, Fields[slot].automatic, Fields[slot].automaticName,
                  mainFrame.IsItemHotKeyAutoUseOn(slot));
        SyncField(binder, Fields[slot].bound, Fields[slot].boundName, bound);
        SyncField(binder, Fields[slot].count, Fields[slot].countName,
                  count > 0 ? std::to_string(count) : Rml::String());
    }
}
} // namespace

void Sync(RmlModelBinder<Model>& binder)
{
    if (Hero == nullptr || CharacterAttribute == nullptr)
        return;
    SyncHero(binder);
    SyncExperience(binder);
    mu::ui::window::CMainFrameWindow* mainFrame = g_pMainFrame;
    if (mainFrame == nullptr)
        return;
    SyncPotions(binder, *mainFrame);
    SyncField(binder, &Model::characterAlert, "character_alert", mainFrame->HasCharacterAlert());
    SyncField(binder, &Model::friendAlert, "friend_alert", mainFrame->HasFriendAlert());
}
} // namespace UI::Touch::Status
