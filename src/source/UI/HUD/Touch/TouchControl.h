// The touch HUD's controls (touch_controls.rml): each button names one in its data-touch
// attribute, and a tap on it does what the control stands for (TouchActions.cpp). Free of game
// state so the table can be unit-tested.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace UI::Touch
{
enum class TouchControl : std::uint8_t
{
    Attack,
    Skill1,
    Skill2,
    Skill3,
    Skill4,
    Skill5,
    PotionQ,
    PotionW,
    PotionE,
    PotionR,
    Pick,
    Inventory,
    Character,
    Chat,
    Helper,
    Names,
    More,
    Map,
    Move,
    Party,
    Guild,
    Friends,
    Quests,
    HelperConfig,
    Camera,
    Menu,
    Count,
};

inline constexpr int SkillControlCount = 5;
inline constexpr int PotionControlCount = 4;

// The data-touch name of a control, and back; empty for an unknown name.
[[nodiscard]] std::string_view ControlName(TouchControl control);
[[nodiscard]] std::optional<TouchControl> ControlFromName(std::string_view name);

// Whether holding the control repeats its action until the finger lifts (the attack and skill
// buttons), rather than acting once on the press.
[[nodiscard]] bool RepeatsWhileHeld(TouchControl control);

// The skill hotkey (1-5) of a skill control, or -1.
[[nodiscard]] int SkillHotKeyOf(TouchControl control);
// The Q/W/E/R slot (0-3) of a potion control, or -1.
[[nodiscard]] int PotionSlotOf(TouchControl control);
} // namespace UI::Touch
