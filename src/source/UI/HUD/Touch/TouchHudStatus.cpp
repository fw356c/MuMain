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
#include "UI/HUD/Touch/TouchControl.h"
#include "UI/RmlBridge/RmlSyncField.h"

#include <string>

namespace UI::Touch::Status
{
namespace
{
using Model = TouchHudModel;

constexpr double PercentPerUnit = 100.0;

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

// "Lv 350", then the master level and the resets when the hero has them.
Rml::String LevelLine()
{
    wchar_t text[64] = {};
    mu_swprintf(text, I18N::Game::TouchLevel, static_cast<int>(CharacterAttribute->Level));
    Rml::String line = Narrow(text);
    if (gCharacterManager.IsMasterLevel(Hero->Class) && Master_Level_Data.nMLevel > 0)
    {
        mu_swprintf(text, I18N::Game::TouchMasterLevel, static_cast<int>(Master_Level_Data.nMLevel));
        line += " " + Narrow(text);
    }
    if (CharacterAttribute->Resets > 0)
    {
        mu_swprintf(text, I18N::Game::TouchResets, static_cast<int>(CharacterAttribute->Resets));
        line += " " + Narrow(text);
    }
    return line;
}

Rml::String GaugeText(const UI::Hud::Gauge& gauge)
{
    return std::to_string(gauge.current) + " / " + std::to_string(gauge.maximum);
}

void SyncHero(RmlModelBinder<Model>& binder)
{
    SyncField(binder, &Model::heroClass, "hero_class", Rml::String(ClassKeyOf(Hero->Class)));
    SyncField(binder, &Model::heroName, "hero_name", Narrow(Hero->ID));
    SyncField(binder, &Model::heroLevel, "hero_level", LevelLine());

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
}

void SyncExperience(RmlModelBinder<Model>& binder)
{
    const UI::Hud::ExperienceProgress progress = UI::Hud::ReadExperienceProgress();
    SyncField(binder, &Model::expFraction, "exp_fraction", static_cast<float>(progress.levelFraction));
    wchar_t text[32] = {};
    mu_swprintf(text, I18N::Game::TouchExperience, progress.levelFraction * PercentPerUnit);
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
    };
    static constexpr PotionFields Fields[PotionControlCount] = {
        {&Model::potion1Bound, "potion_1_bound", &Model::potion1Count, "potion_1_count"},
        {&Model::potion2Bound, "potion_2_bound", &Model::potion2Count, "potion_2_count"},
        {&Model::potion3Bound, "potion_3_bound", &Model::potion3Count, "potion_3_count"},
        {&Model::potion4Bound, "potion_4_bound", &Model::potion4Count, "potion_4_count"},
    };
    for (int slot = 0; slot < PotionControlCount; ++slot)
    {
        const int count = mainFrame.GetItemHotKeyCount(slot);
        const bool bound = mainFrame.GetItemHotKey(slot) != -1;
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
