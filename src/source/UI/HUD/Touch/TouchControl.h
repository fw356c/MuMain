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
    Pick,
    // The MU Helper's start and stop (Home), the big round button by the attack button.
    Auto,
    // PvP: while on, the attack button also fights the player tapped last, as a held Ctrl does on a PC.
    Pvp,
    // The Blade Knight's combo: the three skills set in its popover, one after the other while held.
    Combo,
    // Opens the list of every learned skill and the pet's commands, to pick the current skill.
    Skills,
    // The Q/W/E/R item slots.
    Potion1,
    Potion2,
    Potion3,
    Potion4,
    // The bottom-left area a thumb walks the hero from (VirtualStick.h).
    Joystick,
    // Escape: closes the window on top, or opens the game menu.
    Back,
    Inventory,
    Character,
    // The status frame's round portrait: the character window, as the Character button.
    Portrait,
    Chat,
    Names,
    // The running invasions' monsters, in a popover under the button (the invasions panel's rows); a
    // lamp shows one runs.
    Invasions,
    More,
    Map,
    Move,
    Party,
    Guild,
    Friends,
    Quests,
    HelperConfig,
    // The chat commands window (O on a keyboard): the server's commands with their values.
    ChatCommands,
    Roulette,
    // The item and jewel bank (J on a keyboard).
    JewelBank,
    // The cash shop (X on a keyboard).
    Shop,
    Camera,
    Menu,
    // The server's chat commands a player uses often (reset, auto reset, ...), in a popover of their own.
    Quick,
    // Opens the combo's popover: its skills and the waits between them.
    ComboConfig,
    // The whole screen behind the More or Invasions popover or the skill list while one is open: a
    // tap there closes it.
    Dismiss,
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

// The item slot (0-3 for Q, W, E, R) of a potion control, or -1.
[[nodiscard]] int PotionSlotOf(TouchControl control);
} // namespace UI::Touch
