// The touch HUD's quick commands (docs/touch-controls.md, More): the server's chat commands a player uses often,
// on buttons so nothing needs typing. Only the ones the server offers this player show (its list of chat commands,
// GameLogic/Commands/ChatCommandCatalog.h); each sends the command line a typed one would.
#pragma once

#include <RmlUi/Core/Types.h>

#include <string_view>
#include <vector>

namespace UI::Touch
{
// One button of the quick commands popover.
struct QuickCommandRow
{
    // What touch_quick_pick() is called with.
    Rml::String id;
    Rml::String label;

    bool operator==(const QuickCommandRow&) const = default;
};
} // namespace UI::Touch

namespace UI::Touch::QuickCommands
{
// The quick commands the server offers, in the popover's order.
[[nodiscard]] std::vector<QuickCommandRow> Available();
// Runs a quick command: sends it, asks first (reset, the offline store, the offline leveling), or opens the chat
// commands window on it (the automatic points, which need a stat and a target).
void Run(std::string_view id);
} // namespace UI::Touch::QuickCommands
