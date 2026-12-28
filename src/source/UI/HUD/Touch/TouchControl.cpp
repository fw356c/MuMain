#include "UI/HUD/Touch/TouchControl.h"

#include <array>

namespace UI::Touch
{
namespace
{
constexpr std::array<std::string_view, static_cast<std::size_t>(TouchControl::Count)> ControlNames = {
    "attack",    "skill_1",  "skill_2",  "skill_3",  "skill_4",       "skill_5",       "pick",     "auto",
    "pvp",       "combo",
    "skills",    "potion_1", "potion_2", "potion_3", "potion_4",      "joystick",      "back",     "inventory",
    "character", "portrait", "chat",     "names",    "invasions",     "more",          "map",      "move",
    "party",     "guild",    "friends",  "quests",   "helper_config", "chat_commands", "roulette", "jewel_bank",
    "shop",      "camera",   "menu",     "quick",    "combo_config",  "dismiss",
};

int OffsetWithin(TouchControl control, TouchControl first, int count)
{
    const int offset = static_cast<int>(control) - static_cast<int>(first);
    return offset >= 0 && offset < count ? offset : -1;
}
} // namespace

std::string_view ControlName(TouchControl control)
{
    const auto index = static_cast<std::size_t>(control);
    return index < ControlNames.size() ? ControlNames[index] : std::string_view();
}

std::optional<TouchControl> ControlFromName(std::string_view name)
{
    for (std::size_t index = 0; index < ControlNames.size(); ++index)
    {
        if (ControlNames[index] == name)
            return static_cast<TouchControl>(index);
    }
    return std::nullopt;
}

bool RepeatsWhileHeld(TouchControl control)
{
    return control == TouchControl::Attack || control == TouchControl::Combo || SkillHotKeyOf(control) > 0;
}

int SkillHotKeyOf(TouchControl control)
{
    const int offset = OffsetWithin(control, TouchControl::Skill1, SkillControlCount);
    return offset < 0 ? -1 : offset + 1;
}

int PotionSlotOf(TouchControl control)
{
    return OffsetWithin(control, TouchControl::Potion1, PotionControlCount);
}
} // namespace UI::Touch
