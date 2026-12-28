#pragma once

#include "UI/Chat/MessageType.h"

#include <string_view>

namespace UI::Chat
{
void PostSystem(std::wstring_view text, mu::ui::window::MESSAGE_TYPE kind);
// The experience (or master experience) a kill gave.
void PostExperience(int experience, bool master);
void PostChat(std::wstring_view sender, std::wstring_view text,
              mu::ui::window::MESSAGE_TYPE kind,
              mu::ui::window::MESSAGE_TYPE errorKind = mu::ui::window::TYPE_ALL_MESSAGE);

// The player turned incoming whispers off in the chat input.
bool IsWhisperBlocked();
void ResetLogFilter();
}
