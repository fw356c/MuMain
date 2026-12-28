// The data model of touch_controls.rml (UI::Touch::TouchHud): what its buttons, the hero's status
// frame, the potion strip, the experience bar, the skill list and the joystick show.
#pragma once

#include "UI/Events/InvasionStatusWindow.h"
#include "UI/HUD/SkillList.h"
#include "UI/HUD/Touch/TouchCombo.h"
#include "UI/HUD/Touch/TouchQuickCommands.h"

#include <RmlUi/Core/Types.h>

#include <vector>

namespace UI::Touch
{
// A pet's life in the hero's status frame.
struct PetLifeEntry
{
    Rml::String name;
    float fraction = 0.f;

    bool operator==(const PetLifeEntry&) const = default;
};

struct TouchHudModel
{
    // The fight buttons.
    Rml::String attackIcon = "none";
    float attackCooldown = 0.0f;
    // In a safe zone near a talkable NPC the attack button talks (Falar): the NPC's name, empty while
    // it attacks.
    Rml::String talkName;
    Rml::String skill1Icon = "none", skill2Icon = "none", skill3Icon = "none", skill4Icon = "none", skill5Icon = "none";
    bool skill1Selected = false, skill2Selected = false, skill3Selected = false, skill4Selected = false,
         skill5Selected = false;
    // Each hotkey's place on the arc round the attack button, the ones with a skill closing up;
    // -1 for a hotkey without one (its button hides).
    int skill1Arc = -1, skill2Arc = -1, skill3Arc = -1, skill4Arc = -1, skill5Arc = -1;
    // The arc's next free place, where a "+" opens the skill list; -1 with all five taken or no skill to put there.
    int freeSkillArc = -1;
    bool helperActive = false;
    // The item names: shown at all, and only the notable and near ones (the default) rather than all.
    bool namesOn = false;
    // An invasion runs (the Invasions button's lamp).
    bool invasionActive = false;
    // The PvP button is on.
    bool pvpOn = false;
    // The Combo button, for a knight past the combo quest, and its popover while open: the skills to choose from at
    // each step and the waits between them.
    bool comboAvailable = false;
    bool comboOpen = false;
    std::vector<ComboChoice> comboStep1, comboStep2, comboStep3;
    Rml::String comboDelay1, comboDelay2;
    Rml::String labelComboStep1, labelComboStep2, labelComboStep3, labelComboDelay1, labelComboDelay2;
    bool moreOpen = false;
    // The quick commands popover, while open: the server's commands it offers.
    bool quickOpen = false;
    std::vector<QuickCommandRow> quickRows;
    // The Invasions popover under the button, while open: the invasions panel's rows.
    bool invasionsOpen = false;
    std::vector<mu::ui::window::InvasionStatusRowEntry> invasionRows;
    // The bar's alerts: a quest to take (Character), a letter or chat (Friends, in More).
    bool characterAlert = false;
    bool friendAlert = false;

    // The list of every learned skill and the pet's commands, while open.
    bool skillsOpen = false;
    std::vector<mu::ui::window::SkillCellEntry> skillCells;
    std::vector<mu::ui::window::SkillCellEntry> petCells;
    // A skill was tapped in the open list: the next tap on one of its five shortcuts puts it there.
    bool assigningSkill = false;

    // The hero's status frame: the class (its emblem), the name, the level line and the gauges, each
    // as a fill fraction and "current / max".
    Rml::String heroClass = "wizard";
    // The source of the hero's own avatar (HeroAvatar.h), shown instead of the emblem; empty for none.
    Rml::String heroAvatar;
    Rml::String heroName, heroLevel, heroLevelNumber;
    // The map and the hero's tile, under the frame ("Lorencia 146, 127").
    Rml::String heroPlace;
    float hpFraction = 0.f, mpFraction = 0.f, agFraction = 0.f, sdFraction = 0.f;
    Rml::String hpText, mpText, agText, sdText;
    bool poisoned = false;
    // The pets' lives, a bar each under the gauges.
    std::vector<PetLifeEntry> pets;

    // The experience bar along the bottom edge: progress through the level and its percentage.
    float expFraction = 0.f;
    Rml::String expText;

    // The potion strip (the Q/W/E/R slots): whether each slot holds an item, and its stack count.
    bool potion1Bound = false, potion2Bound = false, potion3Bound = false, potion4Bound = false;
    // The slots that drink by themselves.
    bool potion1Auto = false, potion2Auto = false, potion3Auto = false, potion4Auto = false;
    Rml::String potion1Count, potion2Count, potion3Count, potion4Count;

    // The joystick while a thumb holds it: its base and knob, in the document's px.
    bool stickHeld = false;
    float stickBaseX = 0.f, stickBaseY = 0.f, stickKnobX = 0.f, stickKnobY = 0.f;

    Rml::String labelInventory, labelCharacter, labelChat, labelHelper, labelAuto, labelNames, labelMore, labelMap,
        labelMove, labelParty, labelGuild, labelFriends, labelQuests, labelHelperConfig, labelChatCommands,
        labelRoulette, labelJewelBank, labelShop, labelInvasions, labelInvasionsTitle, labelInvasionsNone, labelCamera,
        labelMenu, labelPick, labelSkills, labelBack, labelQuick, labelQuickNone, labelTalk, labelPvp, labelCombo,
        labelComboConfig, labelComboTitle, labelAssignSkill, labelGroupWorld, labelGroupSocial, labelGroupAccount,
        labelGroupSettings;
};
} // namespace UI::Touch
