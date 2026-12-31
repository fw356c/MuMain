#pragma once

#include <RmlUi/Core/Types.h>

#include <vector>

namespace UI::Notices
{
// One notice row: its text and its colour class. An empty row keeps its place in the stack.
struct NoticeLineEntry
{
    Rml::String text;
    Rml::String kind; // "gold", "gold-dim" (the blink's half-alpha phase), "green", or "" when empty

    bool operator==(const NoticeLineEntry& other) const = default;
};

struct NoticesRmlModel
{
    // The native bold text size and line height, physical px.
    float textPx = 0.f;
    float lineHeightPx = 0.f;
    std::vector<NoticeLineEntry> lines;
    // The touch controls' notices: the last ones, the newest last; `lines` is then empty.
    std::vector<NoticeLineEntry> touchLines;
    // The duel's score stands where the touch controls' notices do: they move under it.
    bool duel = false;
};
} // namespace UI::Notices
