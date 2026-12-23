// The touch HUD's control table (UI/HUD/Touch/TouchControl.h): the names touch_controls.rml gives
// its buttons, and which buttons repeat while held.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "touch_controls"

#include "doctest.h"

#include "UI/HUD/Touch/TouchControl.h"

#include <string>

using namespace UI::Touch;

TEST_CASE("Every touch control's name leads back to it")
{
    for (int index = 0; index < static_cast<int>(TouchControl::Count); ++index)
    {
        const auto control = static_cast<TouchControl>(index);
        const std::string_view name = ControlName(control);
        CHECK_FALSE(name.empty());
        CHECK(ControlFromName(name) == control);
    }
    CHECK_FALSE(ControlFromName("not_a_control").has_value());
    CHECK_FALSE(ControlFromName("").has_value());
}

TEST_CASE("Only the attack and skill buttons repeat while held")
{
    CHECK(RepeatsWhileHeld(TouchControl::Attack));
    CHECK(RepeatsWhileHeld(TouchControl::Skill1));
    CHECK(RepeatsWhileHeld(TouchControl::Skill5));
    CHECK_FALSE(RepeatsWhileHeld(TouchControl::Pick));
    CHECK_FALSE(RepeatsWhileHeld(TouchControl::Inventory));
    CHECK_FALSE(RepeatsWhileHeld(TouchControl::Names));
}

TEST_CASE("Potion buttons map to the Q, W, E and R slots")
{
    CHECK(PotionSlotOf(TouchControl::Potion1) == 0);
    CHECK(PotionSlotOf(TouchControl::Potion4) == 3);
    CHECK(PotionSlotOf(TouchControl::Skill1) == -1);
    CHECK(PotionSlotOf(TouchControl::Joystick) == -1);
    CHECK_FALSE(RepeatsWhileHeld(TouchControl::Potion1));
    CHECK_FALSE(RepeatsWhileHeld(TouchControl::Joystick));
}

TEST_CASE("Skill buttons map to their hotkey")
{
    CHECK(SkillHotKeyOf(TouchControl::Skill1) == 1);
    CHECK(SkillHotKeyOf(TouchControl::Skill5) == 5);
    CHECK(SkillHotKeyOf(TouchControl::Attack) == -1);
    CHECK(SkillHotKeyOf(TouchControl::Pick) == -1);
}

TEST_CASE("Every button of touch_controls.rml names a known control")
{
    // The names the document uses, kept in step with it by hand: a renamed button fails here.
    for (const char* name : {"attack",  "skill_1",   "skill_2",   "skill_3",  "skill_4",  "skill_5",   "pick",
                             "auto",    "skills",    "potion_1",  "potion_2", "potion_3", "potion_4",  "joystick",
                             "back",    "inventory", "character", "chat",     "names",    "invasions", "more",
                             "map",     "move",      "party",     "guild",    "friends",  "quests",    "helper_config",
                             "command", "roulette",  "jewel_bank", "camera",    "menu",     "quick",    "dismiss"})
    {
        CHECK(ControlFromName(name).has_value());
    }
}
