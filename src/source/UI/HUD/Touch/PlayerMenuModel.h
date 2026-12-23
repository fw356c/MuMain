// The data model of touch_player_menu.rml (UI::Touch::PlayerMenu): the held player's name and guild, and a button per
// command the menu offers for them.
#pragma once

#include <RmlUi/Core/Types.h>

#include <vector>

namespace UI::Touch
{
struct PlayerMenuButton
{
    // PlayerCommands.h's CommandName().
    Rml::String command;
    Rml::String label;

    bool operator==(const PlayerMenuButton&) const = default;
};

struct PlayerMenuModel
{
    bool open = false;
    // The menu's top-left, in px of the window, next to the player.
    float left = -2000.f;
    float top = 0.f;
    Rml::String name;
    // The player's guild, empty when none is known.
    Rml::String guild;
    std::vector<PlayerMenuButton> buttons;
    Rml::String closeLabel;
};
} // namespace UI::Touch
